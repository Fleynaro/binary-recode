// Module purpose: This module translates the portable schema-driven recorder format into the SDK runtime's bounded
// invocation model. It keeps recording-schema interpretation at the file boundary so the executable arena and mock
// dispatcher can continue to enforce one stable set of isolation rules for both historical and portable snapshots.
module;

#include <nlohmann/json.hpp>

export module recode.patch.snapshot_schema_adapter;

import std;

namespace recode::patch::snapshot_schema_detail {

using Json = nlohmann::json;

/// Describes one portable cell's owning allocation and packed element geometry.
struct CellLayout final {
    /// Numeric SDK arena object allocated for this cell's portable object identity.
    std::uint64_t object_id{};
    /// Offset of the first cell element from the portable object's logical base.
    std::uint64_t offset{};
    /// Byte width of one recorded element.
    std::uint64_t element_width{};
    /// Number of recorded elements in this cell.
    std::uint64_t count{};
    /// Distance between adjacent elements in the logical object.
    std::uint64_t stride{};
    /// Portable encoding that distinguishes raw bytes from normalized references.
    std::string encoding;
};

/// Stores the extra arena geometry required when a function argument points before or after a captured object.
struct ObjectGeometry final {
    /// Offset from the physical allocation base to the portable object's logical base.
    std::uint64_t logical_bias{};
    /// Physical offset at which the original target argument points into the allocation.
    std::uint64_t argument_offset{};
    /// Original portable object size before argument-root padding was added.
    std::uint64_t original_size{};
    /// Target argument index whose register roots this object, when one is proven.
    std::optional<std::size_t> argument_index;
    /// Signed logical-object displacement from that argument pointer.
    std::int64_t relative_base{};
    /// Whether schema roots provided one unambiguous argument-relative location.
    bool has_argument_root{};
};

/// Parses a required unsigned JSON field while rejecting negative and fractional values.
/// @param object JSON object that contains the field.
/// @param field Required field name.
/// @return Non-negative integer field value.
/// @throws std::runtime_error When the field is missing or is not an unsigned integer.
[[nodiscard]] std::uint64_t unsigned_field(const Json& object, std::string_view field) {
    const auto& value = object.at(field);
    if (!value.is_number_unsigned() && (!value.is_number_integer() || value.get<std::int64_t>() < 0))
        throw std::runtime_error{"Portable snapshot field '" + std::string{field} + "' must be a non-negative integer."};
    return value.get<std::uint64_t>();
}

/// Normalizes a DLL identity to a lowercase basename for qualified import-symbol validation.
/// @param module Recorded module path or basename from a portable identity.
/// @return Lowercase basename with directory components removed.
/// @throws std::runtime_error When the module identity is empty.
[[nodiscard]] std::string normalize_module_name(std::string_view module) {
    std::string name{module};
    std::ranges::replace(name, '\\', '/');
    if (const auto separator = name.find_last_of('/'); separator != std::string::npos)
        name.erase(0U, separator + 1U);
    if (name.empty())
        throw std::runtime_error{"Portable snapshot module identity is empty."};
    std::ranges::transform(name, name.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return name;
}

/// Maps Windows x64 source-level convention spellings to the runtime's single native ABI contract.
/// @param abi Portable snapshot ABI object from the source recording schema.
/// @return The canonical `windows-x64` runtime spelling.
/// @throws std::runtime_error When the recording does not use a supported Windows x64 convention.
[[nodiscard]] std::string normalize_calling_convention(const Json& abi) {
    const auto architecture = abi.at("architecture").get<std::string>();
    const auto pointer_bytes = unsigned_field(abi, "pointerBytes");
    const auto convention = abi.at("callingConvention").get<std::string>();
    const bool windows_x64 = pointer_bytes == 8U && architecture.starts_with("x86:LE:64:");
    if (!windows_x64)
        throw std::runtime_error{"Portable snapshot architecture is unsupported by this Windows x64 test runtime."};
    if (convention == "windows-x64" || convention == "default" || convention == "cdecl" ||
        convention == "__cdecl" || convention == "stdcall" || convention == "__stdcall" ||
        convention == "fastcall" || convention == "__fastcall" || convention == "thiscall" ||
        convention == "__thiscall")
        return "windows-x64";
    throw std::runtime_error{"Portable snapshot calling convention is unsupported by this Windows x64 test runtime."};
}

/// Decodes a hexadecimal byte string without accepting whitespace or a partial trailing byte.
/// @param hex Lower- or upper-case hexadecimal text from a portable snapshot.
/// @return The decoded bytes in recording order.
/// @throws std::runtime_error When the text is odd-sized or contains a non-hexadecimal character.
[[nodiscard]] std::vector<std::uint8_t> decode_hex(std::string_view hex) {
    if ((hex.size() & 1U) != 0U)
        throw std::runtime_error{"Portable snapshot contains a hexadecimal value with an odd number of digits."};
    const auto nibble = [](char character) -> std::uint8_t {
        if (character >= '0' && character <= '9')
            return static_cast<std::uint8_t>(character - '0');
        if (character >= 'a' && character <= 'f')
            return static_cast<std::uint8_t>(character - 'a' + 10);
        if (character >= 'A' && character <= 'F')
            return static_cast<std::uint8_t>(character - 'A' + 10);
        throw std::runtime_error{"Portable snapshot contains a non-hexadecimal byte value."};
    };
    std::vector<std::uint8_t> result;
    result.reserve(hex.size() / 2U);
    for (std::size_t index = 0U; index < hex.size(); index += 2U)
        result.push_back(static_cast<std::uint8_t>((nibble(hex[index]) << 4U) | nibble(hex[index + 1U])));
    return result;
}

/// Wraps a byte vector in the array representation consumed by the shared arena runtime.
/// @param bytes Canonical bytes already decoded from the portable little-endian encoding.
/// @return JSON array containing one unsigned value per byte.
[[nodiscard]] Json byte_array(std::span<const std::uint8_t> bytes) {
    Json result = Json::array();
    for (const auto byte : bytes)
        result.push_back(byte);
    return result;
}

/// Converts a schema route step to the equivalent bounded legacy arena traversal operation.
/// @param step Portable step object from a recording schema.
/// @return SDK memory-path step with the same address calculation.
/// @throws std::runtime_error When the portable step kind is unknown.
[[nodiscard]] Json convert_step(const Json& step) {
    const auto kind = step.at("kind").get<std::string>();
    if (kind == "add_offset")
        return Json{{"kind", "field_offset"}, {"displacement", step.at("offset")}};
    if (kind == "dereference_pointer")
        return Json{{"kind", "pointer_dereference"}};
    throw std::runtime_error{"Portable recording schema contains an unsupported address step."};
}

/// Converts all steps on a portable route while preserving their evaluation order.
/// @param source Portable route step array.
/// @return SDK memory-path step array.
[[nodiscard]] Json convert_steps(const Json& source) {
    if (!source.is_array())
        throw std::runtime_error{"Portable recording schema route steps must be an array."};
    Json result = Json::array();
    for (const auto& step : source)
        result.push_back(convert_step(step));
    return result;
}

/// Finds a schema by its stable identifier without relying on array order.
/// @param schemas Recording-schema array.
/// @param identifier Requested schema identifier.
/// @return Matching schema object.
/// @throws std::runtime_error When the sidecar does not define the requested schema.
[[nodiscard]] const Json& find_schema(const Json& schemas, std::string_view identifier) {
    const auto found = std::ranges::find_if(schemas, [identifier](const Json& schema) {
        return schema.is_object() && schema.value("id", std::string{}) == identifier;
    });
    if (found == schemas.end())
        throw std::runtime_error{"Portable snapshot references a schema absent from its recording-schema sidecar."};
    return *found;
}

/// Finds an object definition within a named schema.
/// @param schemas Recording-schema array.
/// @param schema_id Schema that owns the object definition.
/// @param object_id Object identifier from the route.
/// @return Object definition containing the portable memory root and extent.
/// @throws std::runtime_error When the schema or object is not present.
[[nodiscard]] const Json& find_schema_object(const Json& schemas, std::string_view schema_id,
                                             std::string_view object_id) {
    const auto& schema = find_schema(schemas, schema_id);
    const auto& objects = schema.at("objects");
    const auto found = std::ranges::find_if(objects, [object_id](const Json& object) {
        return object.is_object() && object.value("id", std::string{}) == object_id;
    });
    if (found == objects.end())
        throw std::runtime_error{"Portable recording schema references an absent bound object."};
    return *found;
}

/// Resolves a register name to its positional argument index in one schema's ABI bindings.
/// @param schema Schema whose bindings define the register locations.
/// @param register_name Register spelling used by an object base route.
/// @return Argument index when the register is an explicitly bound argument, otherwise no value.
[[nodiscard]] std::optional<std::size_t> argument_for_register(const Json& schema, std::string_view register_name) {
    for (const auto& binding : schema.at("bindings")) {
        if (binding.value("role", std::string{}) != "argument" || !binding.contains("argumentIndex") ||
            !binding.contains("location"))
            continue;
        const auto& location = binding.at("location");
        if (location.value("kind", std::string{}) == "register" &&
            location.value("register", std::string{}) == register_name)
            return static_cast<std::size_t>(unsigned_field(binding, "argumentIndex"));
    }
    return std::nullopt;
}

/// Converts one schema object base into a portable path, resolving bound-object aliases to their original route.
/// @param schemas Recording-schema definitions available to the snapshot.
/// @param schema_id Schema containing the requested object.
/// @param object_id Requested object within schema_id.
/// @param depth Current recursion depth used to reject malformed bound-object cycles.
/// @return Converted root and traversal steps; register roots carry a stable SDK argument index.
/// @throws std::runtime_error When a root cannot be represented safely or resolves in a cycle.
[[nodiscard]] Json resolve_object_route(const Json& schemas, std::string_view schema_id, std::string_view object_id,
                                        std::size_t depth = 0U) {
    if (depth > 64U)
        throw std::runtime_error{"Portable recording schema bound-object chain exceeds its safety limit."};
    const auto& schema = find_schema(schemas, schema_id);
    const auto& object = find_schema_object(schemas, schema_id, object_id);
    const auto& base = object.at("base");
    const auto& root = base.at("root");
    const auto kind = root.at("kind").get<std::string>();
    if (kind == "bound_object")
        return resolve_object_route(schemas, root.at("schemaId").get<std::string>(),
                                    root.at("objectId").get<std::string>(), depth + 1U);

    Json converted_root = Json::object();
    if (kind == "register") {
        const auto register_name = root.at("register").get<std::string>();
        const auto argument_index = argument_for_register(schema, register_name);
        if (argument_index) {
            converted_root = Json{{"kind", "function_argument"}, {"argumentIndex", *argument_index}};
        } else {
            converted_root = Json{{"kind", "unbound_register"}, {"register", register_name}};
        }
    } else if (kind == "module_symbol") {
        converted_root = Json{{"kind", "module_global"},
                              {"module", root.at("module")},
                              {"relativeAddress", root.at("relativeAddress")}};
    } else {
        throw std::runtime_error{"Portable recording schema contains an unsupported memory root."};
    }
    return Json{{"root", std::move(converted_root)}, {"steps", convert_steps(base.at("steps"))}};
}

/// Parses an address-free function reference into the stable module/RVA form used by SDK trampolines.
/// @param function_key Portable key in `module!0xRVA` form.
/// @return Stable target object containing a module basename and relative entry.
/// @throws std::runtime_error When the key omits a module or a numeric relative address.
[[nodiscard]] Json convert_function_key(std::string_view function_key) {
    const auto separator = function_key.rfind('!');
    if (separator == std::string_view::npos || separator == 0U || separator + 1U == function_key.size())
        throw std::runtime_error{"Portable function reference does not have a module-relative identity."};
    auto rva_text = function_key.substr(separator + 1U);
    if (rva_text.starts_with("0x") || rva_text.starts_with("0X"))
        rva_text.remove_prefix(2U);
    std::uint64_t rva{};
    for (const auto character : rva_text) {
        std::uint8_t digit{};
        if (character >= '0' && character <= '9')
            digit = static_cast<std::uint8_t>(character - '0');
        else if (character >= 'a' && character <= 'f')
            digit = static_cast<std::uint8_t>(character - 'a' + 10);
        else if (character >= 'A' && character <= 'F')
            digit = static_cast<std::uint8_t>(character - 'A' + 10);
        else
            throw std::runtime_error{"Portable function reference has a non-numeric relative entry."};
        if (rva > (std::numeric_limits<std::uint64_t>::max() - digit) / 16U)
            throw std::runtime_error{"Portable function reference relative entry overflows the supported width."};
        rva = rva * 16U + digit;
    }
    return Json{{"module", function_key.substr(0U, separator)}, {"relativeEntry", rva}};
}

/// Converts one portable byte or normalized reference value to the SDK runtime's value representation.
/// @param value Portable value object containing bytes or an address-free reference.
/// @param type_id Stable type label retained for scalar and floating-point ABI handling.
/// @param object_ids Portable object IDs mapped to invocation-local SDK IDs.
/// @param geometries Logical-object biases added when allocations include argument-root padding.
/// @return SDK scalar, null, object-pointer, or function-pointer value.
/// @throws std::runtime_error When the reference kind or object identity is invalid.
[[nodiscard]] Json convert_value(const Json& value, std::string_view type_id,
                                 const std::unordered_map<std::string, std::uint64_t>& object_ids,
                                 const std::unordered_map<std::uint64_t, ObjectGeometry>& geometries) {
    const auto kind = value.at("kind").get<std::string>();
    Json result{{"typeFingerprint", type_id}, {"bytes", Json::array()}, {"object", nullptr}};
    if (kind == "bytes") {
        const auto bytes = decode_hex(value.at("hex").get<std::string>());
        result["kind"] = "scalar";
        result["bytes"] = byte_array(bytes);
        return result;
    }
    if (kind == "null_reference") {
        result["kind"] = "null_pointer";
        return result;
    }
    if (kind == "object_reference") {
        const auto portable_id = value.at("objectId").get<std::string>();
        const auto found = object_ids.find(portable_id);
        if (found == object_ids.end())
            throw std::runtime_error{"Portable snapshot reference names an object absent from its layout."};
        const auto offset = unsigned_field(value, "offset");
        const auto geometry = geometries.find(found->second);
        const auto bias = geometry == geometries.end() ? 0U : geometry->second.logical_bias;
        if (offset > std::numeric_limits<std::uint64_t>::max() - bias)
            throw std::runtime_error{"Portable object reference offset overflows after arena rebasing."};
        result["kind"] = "object_pointer";
        result["object"] = Json{{"objectId", found->second}, {"offset", offset + bias}};
        return result;
    }
    if (kind == "function_reference") {
        result["kind"] = "function_pointer";
        result["functionTarget"] = convert_function_key(value.at("functionKey").get<std::string>());
        return result;
    }
    throw std::runtime_error{"Portable snapshot value has an unsupported normalized reference kind."};
}

/// Converts one positional binding to the legacy call-argument array after honoring its address-or-bytes policy.
/// @param value Portable binding value.
/// @param binding Schema binding that identifies argument position, location, type, and encoding.
/// @param object_ids Portable-to-SDK object map.
/// @param geometries Object padding and argument-root map.
/// @return Converted SDK value; a nonzero address-or-bytes input may become its isolated arena object pointer.
/// @throws std::runtime_error When the binding value cannot be safely normalized.
[[nodiscard]] Json convert_argument_value(const Json& value, const Json& binding,
                                          const std::unordered_map<std::string, std::uint64_t>& object_ids,
                                          const std::unordered_map<std::uint64_t, ObjectGeometry>& geometries,
                                          const std::unordered_map<std::size_t, std::uint64_t>& argument_objects) {
    const auto type_id = binding.value("typeId", std::string{"unknown"});
    if (value.at("kind") != "bytes" || binding.value("encoding", std::string{}) != "address_or_bytes")
        return convert_value(value, type_id, object_ids, geometries);

    const auto bytes = decode_hex(value.at("hex").get<std::string>());
    if (bytes.size() != sizeof(std::uintptr_t))
        throw std::runtime_error{"Portable address-or-bytes argument does not match the target pointer width."};
    const auto is_null = std::ranges::all_of(bytes, [](std::uint8_t byte) { return byte == 0U; });
    Json result{{"typeFingerprint", type_id}, {"bytes", byte_array(bytes)}, {"object", nullptr}};
    if (is_null) {
        result["kind"] = "null_pointer";
        return result;
    }
    const auto argument_index = static_cast<std::size_t>(unsigned_field(binding, "argumentIndex"));
    const auto object = argument_objects.find(argument_index);
    if (object != argument_objects.end()) {
        const auto geometry = geometries.find(object->second);
        const auto offset = geometry == geometries.end() ? 0U : geometry->second.argument_offset;
        result["kind"] = "object_pointer";
        result["object"] = Json{{"objectId", object->second}, {"offset", offset}};
        return result;
    }

    // An address-only argument still must not leak a trace process address into the generated test executable.
    // The runtime creates a private one-byte placeholder; it is used only for pointer identity or forwarding.
    result["kind"] = "opaque_address";
    result["object"] = Json{{"objectId", 0U}, {"offset", 0U}};
    return result;
}

/// Builds one direct arena path for a logical cell position.
/// @param object_id Numeric SDK allocation containing the portable cell.
/// @param offset Byte offset within that portable cell.
/// @param geometries Logical-object offsets introduced by argument-root padding.
/// @return Legacy path rooted in the bounded SDK allocation.
[[nodiscard]] Json arena_path(std::uint64_t object_id, std::uint64_t offset,
                              const std::unordered_map<std::uint64_t, ObjectGeometry>& geometries) {
    const auto geometry = geometries.find(object_id);
    const auto bias = geometry == geometries.end() ? 0U : geometry->second.logical_bias;
    if (offset > std::numeric_limits<std::uint64_t>::max() - bias)
        throw std::runtime_error{"Portable cell path overflows after arena rebasing."};
    return Json{{"root", Json{{"kind", "arena_object"}, {"objectId", object_id}}},
                {"steps", Json::array()},
                {"byteOffset", bias + offset}};
}

/// Looks up a portable layout cell by stable cell ID.
/// @param cells Cell map assembled from `layout.cells`.
/// @param cell_id Cell identity referenced by a snapshot boundary.
/// @return Cell layout metadata.
/// @throws std::runtime_error When the snapshot refers to a missing cell.
[[nodiscard]] const CellLayout& find_cell(const std::unordered_map<std::string, CellLayout>& cells,
                                          std::string_view cell_id) {
    const auto found = cells.find(std::string{cell_id});
    if (found == cells.end())
        throw std::runtime_error{"Portable snapshot boundary refers to an absent layout cell."};
    return found->second;
}

/// Adds one scalar cell value to an SDK memory-value list, splitting packed arrays by their declared stride.
/// @param output Destination `inputs`, strict comparison, effect, or final-output array.
/// @param cells Portable cell map.
/// @param cell_id Cell identity carried by the boundary value.
/// @param hex Packed element bytes from the portable snapshot.
/// @param geometries Object rebasing metadata.
/// @throws std::runtime_error When packed values do not fit their declared cell geometry.
void append_cell_bytes(Json& output, const std::unordered_map<std::string, CellLayout>& cells,
                       std::string_view cell_id, std::string_view hex,
                       const std::unordered_map<std::uint64_t, ObjectGeometry>& geometries) {
    const auto& cell = find_cell(cells, cell_id);
    const auto bytes = decode_hex(hex);
    if (cell.element_width == 0U || cell.stride < cell.element_width ||
        cell.count > std::numeric_limits<std::size_t>::max() / cell.element_width ||
        bytes.size() != cell.count * cell.element_width)
        throw std::runtime_error{"Portable cell bytes do not match its declared element count and width."};
    for (std::uint64_t index = 0U; index < cell.count; ++index) {
        const auto source_offset = static_cast<std::size_t>(index * cell.element_width);
        const auto logical_offset = cell.offset + index * cell.stride;
        if (logical_offset < cell.offset || logical_offset > std::numeric_limits<std::uint64_t>::max() - cell.element_width)
            throw std::runtime_error{"Portable cell element offset overflows its object address."};
        const auto element = std::span{bytes}.subspan(source_offset, static_cast<std::size_t>(cell.element_width));
        output.push_back(Json{{"path", arena_path(cell.object_id, logical_offset, geometries)},
                              {"bytes", byte_array(element)}});
    }
}

/// Converts one portable object or function reference stored at a cell element into an SDK fixup record.
/// @param cell Cell containing the reference.
/// @param element_index Zero-based element index in that cell.
/// @param value Portable reference value.
/// @param object_ids Portable-to-SDK object identity map.
/// @param geometries Object rebasing metadata.
/// @return Pointer edge for an object/null pointer or function relocation for a function pointer.
/// @throws std::runtime_error When a reference, cell slot, or target object is invalid.
[[nodiscard]] Json convert_cell_reference(const CellLayout& cell, std::uint64_t element_index, const Json& value,
                                          const std::unordered_map<std::string, std::uint64_t>& object_ids,
                                          const std::unordered_map<std::uint64_t, ObjectGeometry>& geometries) {
    if (element_index >= cell.count || cell.element_width != sizeof(std::uintptr_t))
        throw std::runtime_error{"Portable pointer cell element does not have a pointer-sized bounded slot."};
    const auto source_offset = cell.offset + element_index * cell.stride;
    if (source_offset < cell.offset)
        throw std::runtime_error{"Portable pointer cell element offset overflows its object address."};
    const auto converted = convert_value(value, "pointer", object_ids, geometries);
    const auto source_bias = geometries.contains(cell.object_id) ? geometries.at(cell.object_id).logical_bias : 0U;
    if (converted.at("kind") == "function_pointer") {
        return Json{{"kind", "function_pointer"},
                    {"sourceObjectId", cell.object_id},
                    {"sourceOffset", source_bias + source_offset},
                    {"target", converted.at("functionTarget")}};
    }
    Json target = nullptr;
    if (converted.at("kind") == "object_pointer")
        target = converted.at("object");
    return Json{{"kind", "data_pointer"},
                {"sourceObjectId", cell.object_id},
                {"sourceOffset", source_bias + source_offset},
                {"target", std::move(target)}};
}

/// Adds a portable cell's full normalized reference array to pointer-edge and function-pointer collections.
/// @param pointer_edges Destination memory pointer fixups or final pointer expectations.
/// @param function_pointers Destination executable-function trampoline relocations.
/// @param cells Portable cell map.
/// @param cell_id Cell identity carried by the boundary value.
/// @param references Ordered pointer reference values for the cell.
/// @param object_ids Portable-to-SDK object map.
/// @param geometries Object rebasing metadata.
/// @throws std::runtime_error When the cell encoding or reference count is invalid.
void append_cell_references(Json& pointer_edges, Json& function_pointers,
                            const std::unordered_map<std::string, CellLayout>& cells, std::string_view cell_id,
                            const Json& references, const std::unordered_map<std::string, std::uint64_t>& object_ids,
                            const std::unordered_map<std::uint64_t, ObjectGeometry>& geometries) {
    const auto& cell = find_cell(cells, cell_id);
    if (!references.is_array() || references.size() != cell.count)
        throw std::runtime_error{"Portable pointer values do not match their cell's declared element count."};
    for (std::size_t index = 0U; index < references.size(); ++index) {
        auto edge = convert_cell_reference(cell, index, references.at(index), object_ids, geometries);
        if (edge.at("kind") == "function_pointer") {
            edge.erase("kind");
            function_pointers.push_back(std::move(edge));
        } else {
            edge.erase("kind");
            pointer_edges.push_back(std::move(edge));
        }
    }
}

/// Converts a portable boundary's cell values into memory checks and normalized reference checks.
/// @param boundary Boundary object containing `values` and optional `writeCells`.
/// @param cells Portable cell layout.
/// @param object_ids Portable object map.
/// @param geometries Object rebasing metadata.
/// @param memory_values Destination byte-value paths.
/// @param pointer_edges Destination object-pointer checks or fixups.
/// @param function_pointers Destination code-pointer trampoline fixups.
/// @param allowed_cells Optional exact cell whitelist; an empty set accepts every boundary cell.
/// @throws std::runtime_error When a boundary value cannot be mapped to a declared cell.
void append_boundary_values(const Json& boundary, const std::unordered_map<std::string, CellLayout>& cells,
                            const std::unordered_map<std::string, std::uint64_t>& object_ids,
                            const std::unordered_map<std::uint64_t, ObjectGeometry>& geometries,
                            Json& memory_values, Json& pointer_edges, Json& function_pointers,
                            const std::unordered_set<std::string>* allowed_cells = nullptr,
                            bool skip_unmapped_cells = false) {
    for (const auto& value : boundary.at("values")) {
        const auto cell_id = value.at("cellId").get<std::string>();
        if (allowed_cells != nullptr && !allowed_cells->contains(cell_id))
            continue;
        if (skip_unmapped_cells && !cells.contains(cell_id))
            continue;
        if (value.contains("hex")) {
            append_cell_bytes(memory_values, cells, cell_id, value.at("hex").get<std::string>(), geometries);
        } else if (value.contains("references")) {
            append_cell_references(pointer_edges, function_pointers, cells, cell_id, value.at("references"),
                                   object_ids, geometries);
        } else {
            throw std::runtime_error{"Portable boundary value has neither bytes nor normalized references."};
        }
    }
}

/// Converts one sparse delta into SDK memory writes and pointer fixups.
/// @param delta Portable delta containing byte and reference changes.
/// @param cells Portable layout cell lookup.
/// @param object_ids Portable object map.
/// @param geometries Object rebasing metadata.
/// @param memory_values Destination effect or strict-comparison bytes.
/// @param pointer_edges Destination object pointer effects or expectations.
/// @param function_pointers Destination code-pointer effects.
/// @throws std::runtime_error When a delta points outside its declared cell.
void append_delta(const Json& delta, const std::unordered_map<std::string, CellLayout>& cells,
                  const std::unordered_map<std::string, std::uint64_t>& object_ids,
                  const std::unordered_map<std::uint64_t, ObjectGeometry>& geometries, Json& memory_values,
                  Json& pointer_edges, Json& function_pointers) {
    for (const auto& change : delta.at("byteChanges")) {
        const auto& cell = find_cell(cells, change.at("cellId").get<std::string>());
        const auto change_offset = unsigned_field(change, "offset");
        if (cell.element_width == 0U)
            throw std::runtime_error{"Portable byte delta refers to a zero-width cell."};
        const auto element_index = change_offset / cell.element_width;
        const auto element_remainder = change_offset % cell.element_width;
        const auto bytes = decode_hex(change.at("hex").get<std::string>());
        if (element_index >= cell.count || element_remainder + bytes.size() > cell.element_width)
            throw std::runtime_error{"Portable byte delta exceeds its declared cell element."};
        const auto logical_offset = cell.offset + element_index * cell.stride + element_remainder;
        if (logical_offset < cell.offset)
            throw std::runtime_error{"Portable byte delta offset overflows its object address."};
        memory_values.push_back(Json{{"path", arena_path(cell.object_id, logical_offset, geometries)},
                                     {"bytes", byte_array(bytes)}});
    }
    for (const auto& change : delta.at("referenceChanges")) {
        const auto& cell = find_cell(cells, change.at("cellId").get<std::string>());
        auto edge = convert_cell_reference(cell, unsigned_field(change, "index"), change.at("value"),
                                           object_ids, geometries);
        if (edge.at("kind") == "function_pointer") {
            edge.erase("kind");
            function_pointers.push_back(std::move(edge));
        } else {
            edge.erase("kind");
            pointer_edges.push_back(std::move(edge));
        }
    }
}

/// Finds one portable boundary binding by its stable ID.
/// @param bindings Ordered portable named values.
/// @param identifier Binding ID specified by the sidecar schema.
/// @return The matching named value.
/// @throws std::runtime_error When the recorded boundary omitted a schema-required binding.
[[nodiscard]] const Json& find_binding_value(const Json& bindings, std::string_view identifier) {
    const auto found = std::ranges::find_if(bindings, [identifier](const Json& binding) {
        return binding.value("id", std::string{}) == identifier;
    });
    if (found == bindings.end())
        throw std::runtime_error{"Portable snapshot boundary is missing a schema-required ABI binding."};
    return *found;
}

/// Converts a portable function snapshot and its linked recording schema into the runtime's isolated invocation JSON.
/// @param snapshot_text UTF-8 JSON document produced by the schema-driven recorder.
/// @param schema_text UTF-8 recording-schema sidecar referenced by the snapshot.
/// @param prototype_fingerprint Expected source prototype retained by the generated adapter for legacy compatibility.
/// @return Canonical internal JSON consumed by SnapshotTestRuntime.
/// @throws std::runtime_error When either document is malformed, unsupported, stale, or cannot be safely rebased.
[[nodiscard]] Json adapt(const Json& source, const Json& schema, std::string_view prototype_fingerprint) {
    if (source.value("format", std::string{}) != "recode.schema_function_snapshot" ||
        unsigned_field(source, "version") != 1U || schema.value("format", std::string{}) != "recode.snapshot_recording_schema" ||
        unsigned_field(schema, "version") != 1U)
        throw std::runtime_error{"SDK supports portable snapshot and recording-schema version one only."};
    if (source.at("completion") != "normal_return")
        throw std::runtime_error{"SDK snapshot replay currently requires a normal function return."};

    const auto& schemas = schema.at("schemas");
    const auto& target = schema.at("target");
    const auto& identity = target.at("identity");
    const auto& target_enter = find_schema(schemas, target.at("enterSchemaId").get<std::string>());
    const auto& target_leave = find_schema(schemas, target.at("leaveSchemaId").get<std::string>());

    std::unordered_map<std::string, std::uint64_t> object_ids;
    std::unordered_map<std::uint64_t, ObjectGeometry> geometries;
    Json objects = Json::array();
    std::uint64_t next_object_id = 1U;
    for (const auto& object : source.at("layout").at("objects")) {
        const auto portable_id = object.at("id").get<std::string>();
        if (portable_id.empty() || object_ids.contains(portable_id))
            throw std::runtime_error{"Portable snapshot object identities must be non-empty and unique."};
        const auto object_id = next_object_id++;
        const auto size = unsigned_field(object, "byteSize");
        const auto alignment = unsigned_field(object, "alignment");
        if (size == 0U || alignment == 0U || !std::has_single_bit(alignment))
            throw std::runtime_error{"Portable snapshot object size or alignment is invalid."};
        object_ids.emplace(portable_id, object_id);
        geometries.emplace(object_id, ObjectGeometry{.original_size = size});
        objects.push_back(Json{{"objectId", object_id}, {"byteSize", size}, {"alignment", alignment},
                               {"aliases", Json::array()}});
    }

    std::unordered_map<std::string, CellLayout> cells;
    for (const auto& cell : source.at("layout").at("cells")) {
        const auto cell_id = cell.at("id").get<std::string>();
        const auto portable_object_id = cell.at("objectId").get<std::string>();
        const auto object_id = object_ids.find(portable_object_id);
        if (cell_id.empty() || object_id == object_ids.end() || cells.contains(cell_id))
            throw std::runtime_error{"Portable snapshot cell identity or object reference is invalid."};
        CellLayout layout{.object_id = object_id->second,
                          .offset = unsigned_field(cell, "offset"),
                          .element_width = unsigned_field(cell, "elementWidth"),
                          .count = unsigned_field(cell, "count"),
                          .stride = unsigned_field(cell, "stride"),
                          .encoding = cell.at("encoding").get<std::string>()};
        const auto& geometry = geometries.at(layout.object_id);
        if (layout.element_width == 0U || layout.stride < layout.element_width || layout.count == 0U ||
            layout.count > (std::numeric_limits<std::uint64_t>::max() - layout.offset) / layout.stride ||
            layout.offset + layout.count * layout.stride > geometry.original_size + layout.stride)
            throw std::runtime_error{"Portable snapshot cell exceeds its bounded object extent."};
        cells.emplace(cell_id, std::move(layout));
    }

    // Argument-relative routes let a captured object begin inside a source parameter; pad the arena to preserve
    // the parameter's actual base address while keeping cells and aliases at their recorded logical offsets.
    for (const auto& alias : source.at("layout").at("aliases")) {
        const auto alias_id = alias.at("id").get<std::string>();
        const auto object_name = alias.at("objectId").get<std::string>();
        const auto object_id = object_ids.find(object_name);
        if (object_id == object_ids.end())
            throw std::runtime_error{"Portable alias references an object absent from the allocation layout."};
        const auto separator = alias_id.find('.');
        static_cast<void>(separator);
        for (const auto& candidate_schema : schemas) {
            const auto schema_id = candidate_schema.at("id").get<std::string>();
            const auto prefix = schema_id + ".";
            if (!alias_id.starts_with(prefix))
                continue;
            const auto candidate_object = alias_id.substr(prefix.size());
            const auto& object = find_schema_object(schemas, schema_id, candidate_object);
            const auto route = resolve_object_route(schemas, schema_id, candidate_object);
            const auto& root = route.at("root");
            if (schema_id != target_enter.at("id").get<std::string>() || root.value("kind", std::string{}) != "function_argument")
                break;
            const auto argument_index = static_cast<std::size_t>(unsigned_field(root, "argumentIndex"));
            std::int64_t relative{};
            for (const auto& step : route.at("steps")) {
                if (step.at("kind") != "field_offset")
                    throw std::runtime_error{"Target argument memory root needs pointer traversal that cannot be rebased."};
                const auto displacement = step.at("displacement").get<std::int64_t>();
                if ((displacement > 0 && relative > std::numeric_limits<std::int64_t>::max() - displacement) ||
                    (displacement < 0 && relative < std::numeric_limits<std::int64_t>::min() - displacement))
                    throw std::runtime_error{"Target argument memory root displacement overflows."};
                relative += displacement;
            }
            const auto alias_offset = unsigned_field(alias, "offset");
            if (alias_offset > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
                relative < std::numeric_limits<std::int64_t>::min() + static_cast<std::int64_t>(alias_offset))
                throw std::runtime_error{"Target argument alias offset cannot be represented by the SDK arena."};
            relative -= static_cast<std::int64_t>(alias_offset);
            auto& geometry = geometries.at(object_id->second);
            if (geometry.has_argument_root &&
                (geometry.argument_index != argument_index || geometry.relative_base != relative))
                throw std::runtime_error{"One portable arena object is rooted at conflicting target arguments."};
            geometry.argument_index = argument_index;
            geometry.relative_base = relative;
            geometry.has_argument_root = true;
            static_cast<void>(object);
            break;
        }
    }

    std::unordered_map<std::size_t, std::uint64_t> argument_objects;
    for (auto& [object_id, geometry] : geometries) {
        if (geometry.has_argument_root) {
            if (geometry.relative_base >= 0) {
                geometry.logical_bias = static_cast<std::uint64_t>(geometry.relative_base);
            } else {
                geometry.argument_offset = static_cast<std::uint64_t>(-(geometry.relative_base + 1)) + 1U;
            }
            const auto padding = std::max(geometry.logical_bias, geometry.argument_offset);
            if (geometry.original_size > std::numeric_limits<std::uint64_t>::max() - padding)
                throw std::runtime_error{"Padded portable object exceeds the SDK address width."};
            const auto padded_size = geometry.original_size + padding;
            for (auto& object : objects) {
                if (unsigned_field(object, "objectId") == object_id) {
                    object["byteSize"] = padded_size;
                    break;
                }
            }
            if (!argument_objects.emplace(*geometry.argument_index, object_id).second)
                throw std::runtime_error{"One target argument is mapped to multiple portable memory objects."};
        }
    }

    // Address-or-bytes arguments without a declared memory root still need a private pointer value if the edited
    // source declares them as pointers; a one-byte placeholder prevents the original trace address from escaping.
    for (const auto& binding : target_enter.at("bindings")) {
        if (binding.value("role", std::string{}) != "argument" || !binding.contains("argumentIndex") ||
            binding.value("encoding", std::string{}) != "address_or_bytes")
            continue;
        const auto index = static_cast<std::size_t>(unsigned_field(binding, "argumentIndex"));
        const auto& value = find_binding_value(source.at("arguments"), binding.at("id").get<std::string>()).at("value");
        if (value.at("kind") != "bytes" ||
            std::ranges::all_of(decode_hex(value.at("hex").get<std::string>()),
                                [](std::uint8_t byte) { return byte == 0U; }) ||
            argument_objects.contains(index))
            continue;
        const auto object_id = next_object_id++;
        geometries.emplace(object_id, ObjectGeometry{.original_size = 1U});
        objects.push_back(Json{{"objectId", object_id}, {"byteSize", 1U}, {"alignment", 1U},
                               {"aliases", Json::array()}});
        argument_objects.emplace(index, object_id);
    }

    std::unordered_map<std::string, CellLayout> unused_cell_map;
    static_cast<void>(unused_cell_map);
    for (const auto& alias : source.at("layout").at("aliases")) {
        const auto alias_id = alias.at("id").get<std::string>();
        const auto portable_object_id = alias.at("objectId").get<std::string>();
        const auto object_id = object_ids.at(portable_object_id);
        for (const auto& candidate_schema : schemas) {
            const auto schema_id = candidate_schema.at("id").get<std::string>();
            const auto prefix = schema_id + ".";
            if (!alias_id.starts_with(prefix))
                continue;
            const auto object_name = alias_id.substr(prefix.size());
            const auto route = resolve_object_route(schemas, schema_id, object_name);
            const auto& root = route.at("root");
            if (root.value("kind", std::string{}) == "module_global") {
                std::uint64_t relative_address = unsigned_field(root, "relativeAddress");
                bool direct = true;
                for (const auto& step : route.at("steps")) {
                    if (step.at("kind") != "field_offset") {
                        direct = false;
                        break;
                    }
                    const auto displacement = step.at("displacement").get<std::int64_t>();
                    if (displacement < 0 || static_cast<std::uint64_t>(displacement) >
                                                  std::numeric_limits<std::uint64_t>::max() - relative_address) {
                        direct = false;
                        break;
                    }
                    relative_address += static_cast<std::uint64_t>(displacement);
                }
                const auto alias_offset = unsigned_field(alias, "offset");
                const auto bias = geometries.at(object_id).logical_bias;
                if (direct && alias_offset <= std::numeric_limits<std::uint64_t>::max() - bias &&
                    relative_address >= alias_offset + bias) {
                    const auto byte_offset = alias_offset + bias;
                    auto object = std::ranges::find_if(objects, [object_id](const Json& candidate) {
                        return unsigned_field(candidate, "objectId") == object_id;
                    });
                    if (object == objects.end())
                        throw std::runtime_error{"SDK allocation table lost a portable alias object."};
                    object->at("aliases").push_back(Json{
                        {"root", Json{{"kind", "module_global"},
                                       {"module", root.at("module")},
                                       {"relativeAddress", relative_address - byte_offset}}},
                        {"steps", Json::array()},
                        {"byteOffset", byte_offset}});
                }
            }
            break;
        }
    }

    Json legacy_arguments = Json::array();
    std::map<std::size_t, Json> ordered_arguments;
    for (const auto& binding : target_enter.at("bindings")) {
        if (binding.value("role", std::string{}) != "argument" || !binding.contains("argumentIndex"))
            continue;
        const auto index = static_cast<std::size_t>(unsigned_field(binding, "argumentIndex"));
        const auto& value = find_binding_value(source.at("arguments"), binding.at("id").get<std::string>());
        ordered_arguments.emplace(index, convert_argument_value(value.at("value"), binding, object_ids, geometries,
                                                                 argument_objects));
    }
    for (const auto& [index, value] : ordered_arguments) {
        static_cast<void>(index);
        legacy_arguments.push_back(value);
    }

    Json inputs = Json::array();
    Json pointer_edges = Json::array();
    Json function_pointers = Json::array();
    for (const auto& value : source.at("base")) {
        const auto cell_id = value.at("cellId").get<std::string>();
        if (value.contains("hex"))
            append_cell_bytes(inputs, cells, cell_id, value.at("hex").get<std::string>(), geometries);
        else if (value.contains("references"))
            append_cell_references(pointer_edges, function_pointers, cells, cell_id, value.at("references"),
                                   object_ids, geometries);
        else
            throw std::runtime_error{"Portable base cell has neither bytes nor normalized references."};
    }

    Json mock_calls = Json::array();
    Json callsite_modes;
    for (const auto& site : schema.at("callSites"))
        callsite_modes[site.at("id").get<std::string>()] = site.at("mode");
    Json callees;
    for (const auto& callee : schema.at("callees"))
        callees[callee.at("key").get<std::string>()] = callee;
    std::unordered_set<std::string> function_pointer_slots;
    for (const auto& pointer : function_pointers)
        function_pointer_slots.insert(std::to_string(unsigned_field(pointer, "sourceObjectId")) + ":" +
                                      std::to_string(unsigned_field(pointer, "sourceOffset")));
    for (const auto& call : source.at("calls")) {
        const auto site_key = call.at("siteKey").get<std::string>();
        if (!callsite_modes.contains(site_key) || callsite_modes.at(site_key) != "mock")
            continue;
        const auto callee_key = call.at("calleeKey").get<std::string>();
        if (!callees.contains(callee_key))
            throw std::runtime_error{"Portable mock call has no stable callee identity in the recording schema."};
        const auto& callee = callees.at(callee_key);
        const auto& callee_enter = find_schema(schemas, callee.at("enterSchemaId").get<std::string>());
        const auto& identity = callee.at("identity");
        std::map<std::size_t, Json> ordered_call_arguments;
        for (const auto& binding : callee_enter.at("bindings")) {
            if (binding.value("role", std::string{}) != "argument" || !binding.contains("argumentIndex"))
                continue;
            const auto index = static_cast<std::size_t>(unsigned_field(binding, "argumentIndex"));
            const auto& value = find_binding_value(call.at("calleeEnter").at("bindings"),
                                                   binding.at("id").get<std::string>());
            ordered_call_arguments.emplace(index, convert_argument_value(
                                                        value.at("value"), binding, object_ids, geometries,
                                                        std::unordered_map<std::size_t, std::uint64_t>{}));
        }
        Json call_arguments = Json::array();
        Json argument_verification = Json::array();
        for (const auto& [index, value] : ordered_call_arguments) {
            static_cast<void>(index);
            call_arguments.push_back(value);
            argument_verification.push_back(true);
        }
        Json result = nullptr;
        const auto& callee_leave = find_schema(schemas, callee.at("leaveSchemaId").get<std::string>());
        for (const auto& binding : callee_leave.at("bindings")) {
            if (binding.value("role", std::string{}) == "result") {
                result = convert_value(find_binding_value(call.at("calleeLeave").at("bindings"),
                                                          binding.at("id").get<std::string>()).at("value"),
                                       binding.value("typeId", std::string{"unknown"}), object_ids, geometries);
                break;
            }
        }
        Json effects = Json::array();
        Json pointer_effects = Json::array();
        Json function_effects = Json::array();
        append_delta(call.at("effect"), cells, object_ids, geometries, effects, pointer_effects, function_effects);
        Json strict_caller_values = Json::array();
        Json strict_caller_references = Json::array();
        Json strict_caller_functions = Json::array();
        append_delta(call.at("callerDelta"), cells, object_ids, geometries, strict_caller_values,
                     strict_caller_references, strict_caller_functions);
        Json strict_callee_values = Json::array();
        Json strict_callee_references = Json::array();
        Json strict_callee_functions = Json::array();
        // Callee-only module memory is not part of this invocation's caller-owned arena. Compare callee state only
        // when the recorder rooted that cell in the target layout; unmapped helper-private globals cannot be read
        // from the isolated test executable and do not affect replay of the caller's recorded boundary.
        append_boundary_values(call.at("calleeEnter"), cells, object_ids, geometries, strict_callee_values,
                               strict_callee_references, strict_callee_functions, nullptr, true);
        for (const auto& post_call : source.at("postCalls")) {
            if (unsigned_field(post_call, "ordinal") != unsigned_field(call, "ordinal"))
                continue;
            Json post_functions = Json::array();
            append_boundary_values(post_call.at("state"), cells, object_ids, geometries, effects,
                                   pointer_effects, post_functions);
            for (auto& pointer : post_functions)
                function_effects.push_back(std::move(pointer));
        }
        for (const auto& pointer : function_effects) {
            const auto key = std::to_string(unsigned_field(pointer, "sourceObjectId")) + ":" +
                             std::to_string(unsigned_field(pointer, "sourceOffset"));
            function_pointer_slots.insert(key);
        }
        Json callee_identity{{"module", identity.at("module")}};
        if (identity.contains("relativeAddress")) {
            callee_identity["relativeEntry"] = identity.at("relativeAddress");
        } else if (identity.contains("symbol")) {
            // Imported calls have no image-relative code address; accept a qualified identity but dispatch by export name.
            auto symbol = identity.at("symbol").get<std::string>();
            if (const auto separator = symbol.rfind('!'); separator != std::string::npos) {
                if (normalize_module_name(std::string_view{symbol}.substr(0U, separator)) !=
                    normalize_module_name(identity.at("module").get<std::string>()))
                    throw std::runtime_error{"Portable imported symbol is qualified by a different module identity."};
                symbol.erase(0U, separator + 1U);
            }
            if (symbol.empty())
                throw std::runtime_error{"Portable external import identity has an empty symbol name."};
            callee_identity["symbol"] = std::move(symbol);
        } else {
            throw std::runtime_error{"Portable mock callee identity is neither an image entry nor an imported symbol."};
        }
        mock_calls.push_back(Json{{"callee", std::move(callee_identity)},
                                  {"callOrdinal", unsigned_field(call, "ordinal")},
                                  {"calleeOccurrence", mock_calls.size()},
                                  {"diagnosticCallsiteAddress", nullptr},
                                  {"arguments", std::move(call_arguments)},
                                  {"argumentVerification", std::move(argument_verification)},
                                  {"verifyArguments", true},
                                  {"result", std::move(result)},
                                  {"completion", "normal_return"},
                                  {"exceptionType", ""},
                                  {"effects", std::move(effects)},
                                  {"pointerEffects", std::move(pointer_effects)},
                                  {"functionPointerEffects", std::move(function_effects)},
                                  {"strictCallerValues", std::move(strict_caller_values)},
                                  {"strictCallerReferences", std::move(strict_caller_references)},
                                  {"strictCalleeValues", std::move(strict_callee_values)},
                                  {"strictCalleeReferences", std::move(strict_callee_references)}});
    }

    Json expected_outputs = Json::array();
    Json expected_pointer_edges = Json::array();
    Json ignored_function_outputs = Json::array();
    std::unordered_set<std::string> writable_cells;
    for (const auto& cell : source.at("leave").at("writeCells"))
        writable_cells.insert(cell.get<std::string>());
    append_boundary_values(source.at("leave"), cells, object_ids, geometries, expected_outputs,
                           expected_pointer_edges, ignored_function_outputs, &writable_cells);

    Json expected_return = nullptr;
    for (const auto& binding : target_leave.at("bindings")) {
        if (binding.value("role", std::string{}) != "result")
            continue;
        expected_return = convert_value(find_binding_value(source.at("leave").at("bindings"),
                                                            binding.at("id").get<std::string>()).at("value"),
                                        binding.value("typeId", std::string{"unknown"}), object_ids, geometries);
        break;
    }

    Json normalized_function_slots = Json::array();
    for (const auto& key : function_pointer_slots) {
        const auto separator = key.find(':');
        normalized_function_slots.push_back(Json{{"sourceObjectId", std::stoull(key.substr(0U, separator))},
                                                 {"sourceOffset", std::stoull(key.substr(separator + 1U))}});
    }
    for (const auto& pointer : function_pointers)
        normalized_function_slots.push_back(Json{{"sourceObjectId", pointer.at("sourceObjectId")},
                                                 {"sourceOffset", pointer.at("sourceOffset")}});

    const auto pointer_bytes = unsigned_field(source.at("abi"), "pointerBytes");
    const auto target_module = identity.at("module").get<std::string>();
    const auto target_entry = unsigned_field(identity, "relativeAddress");
    return Json{{"schemaVersion", Json{{"major", 1U}, {"minor", 0U}}},
                {"traceIdentity", source.value("targetKey", std::string{})},
                {"targetFunction", Json{{"module", target_module}, {"relativeEntry", target_entry}}},
                {"abi", Json{{"architecture", source.at("abi").at("architecture")},
                             {"pointerWidth", pointer_bytes * 8U},
                             {"byteOrder", "little_endian"},
                             {"callingConvention", normalize_calling_convention(source.at("abi"))},
                             {"prototypeFingerprint", prototype_fingerprint},
                             {"portableSchema", true}}},
                {"invocation", Json{{"completion", "normal_return"}, {"hermetic", true}}},
                {"arguments", std::move(legacy_arguments)},
                {"objects", std::move(objects)},
                {"pointerEdges", std::move(pointer_edges)},
                {"expectedPointerEdges", std::move(expected_pointer_edges)},
                {"functionPointers", std::move(function_pointers)},
                {"functionPointerSlots", std::move(normalized_function_slots)},
                {"inputs", std::move(inputs)},
                {"mockCalls", std::move(mock_calls)},
                {"expectedOutputs", std::move(expected_outputs)},
                {"expectedReturn", std::move(expected_return)},
                {"diagnostics", Json::array()}};
}

} // namespace recode::patch::snapshot_schema_detail

export namespace recode::patch {

/// Adapts a schema-driven function snapshot and its sidecar to the SDK's isolated test runtime format.
/// @param snapshot_json Portable snapshot JSON text read from the selected invocation file.
/// @param recording_schema_json Linked sidecar JSON text named by the snapshot's relative `schemaPath`.
/// @param prototype_fingerprint Generated source fingerprint retained for pre-portable snapshot compatibility.
/// @return Validated internal JSON text; call boundaries retain strict checks and final oracle values.
/// @throws std::runtime_error When the sidecar is invalid, unsupported, incomplete, or unsafe to materialize.
[[nodiscard]] std::string adapt_schema_function_snapshot(std::string_view snapshot_json,
                                                         std::string_view recording_schema_json,
                                                         std::string_view prototype_fingerprint) {
    using snapshot_schema_detail::Json;
    Json source;
    Json schema;
    try {
        source = Json::parse(snapshot_json);
        schema = Json::parse(recording_schema_json);
    } catch (const nlohmann::json::exception&) {
        throw std::runtime_error{"Portable snapshot or recording-schema JSON is malformed."};
    }
    if (!source.is_object() || !schema.is_object())
        throw std::runtime_error{"Portable snapshot and its recording schema must both be JSON objects."};
    return snapshot_schema_detail::adapt(source, schema, prototype_fingerprint).dump();
}

} // namespace recode::patch
