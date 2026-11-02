// Module purpose: This module loads a project-owned schema snapshot, builds its grouped Low-P-Code program and
// synthetic process state, then runs either batch oracle verification or the shared live-debugger adapter. Snapshot
// JSON remains at the RPC boundary; the emulator receives only generic VM instructions, registers, memory, and hooks.
export module recode.runtime.rpc.service.pcode_snapshot_rpc;

import recode.core;
import recode.core.contracts.virtual_machine;
import recode.runtime.api.project;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.service.pcode_emulator.machine;
import recode.service.pcode_emulator.debug_session;
import recode.service.test_snapshots.snapshot_json;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace api = recode::runtime::api;
namespace rpc = recode::runtime::rpc;
namespace snapshots = recode::services::test_snapshots;
namespace emulator = recode::services::pcode_emulator;
namespace telemetry = recode::observability::telemetry;
namespace debugger = recode::core::debugger;

/// Supplies project-owned instruction data and the existing debugger-session adoption path.
struct PcodeSnapshotRpcContext final {
    /// Project facade used to decode missing P-Code and resolve ABI register storage.
    std::shared_ptr<api::ProjectFacade> facade;
    /// Canonical root of the active ReCode project.
    std::filesystem::path project_root;
    /// Primary executable path used to validate module selectors.
    std::filesystem::path binary_path;
    /// Loaded image base used to relocate normalized code pointers and selectors.
    std::uint64_t preferred_image_base{};
    /// Canonical functions pinned by the current backend request lock.
    const std::vector<core::FunctionSnapshot>* functions{};
    /// Canonical decoded instructions pinned by the current backend request lock.
    const std::vector<core::Instruction>* instructions{};
    /// Live project query used to load only the selected function body when the bounded snapshot omits instructions.
    std::shared_ptr<const core::contracts::IProjectQuery> project_query;
    /// Whole-project function count used by the count-aware default source-path fallback.
    std::size_t function_layout_count{};
    /// Function-to-instruction index map matching the canonical query snapshots.
    const std::vector<std::vector<std::size_t>>* function_instruction_indices{};
    /// Shared debugger registry used to adopt VM sessions into the existing DAP lifecycle.
    recode::runtime::rpc::DebugSessionRegistry* debugger_registry{};
};

namespace pcode_snapshot_detail {

/// Describes one object at its deterministic synthetic address in the VM process.
struct ObjectLocation final {
    /// Stable snapshot object identity used by normalized pointers.
    std::string id;
    /// Number of guest bytes in the captured object.
    std::size_t size{};
    /// Synthetic guest address selected for this isolated invocation.
    std::uint64_t address{};
    /// Whether the object occupies its real module-symbol address inside the guest image mapping.
    bool image_backed{};
};

/// Describes a tracked snapshot cell within its parent object.
struct CellLocation final {
    /// Stable cell identity used by snapshot deltas.
    std::string id;
    /// Parent object identity used to find synthetic memory.
    std::string object_id;
    /// Byte offset of the first element from the object base.
    std::uint64_t offset{};
    /// Bytes in each captured scalar element.
    std::uint32_t element_width{};
    /// Distance between element starts.
    std::uint32_t stride{};
};

/// Holds one prepared snapshot invocation and its immutable oracle values.
struct SnapshotFixture final {
    /// Canonical snapshot JSON retained for call, memory, and output oracle comparisons.
    rpc::JsonValue snapshot;
    /// Parsed and validated adjacent recording schema.
    core::SnapshotRecordingRequest recording_schema;
    /// Grouped engine-neutral instruction program passed to the VM factory.
    contracts::VmProgram program;
    /// Process, stack, register, and object state created from snapshot entry values.
    contracts::VmInitialState initial_state;
    /// Synthetic address and extent assigned to each normalized object identity.
    std::map<std::string, ObjectLocation, std::less<>> objects;
    /// Snapshot memory cells indexed by their stable schema IDs.
    std::map<std::string, CellLocation, std::less<>> cells;
    /// Initial stack pointer used for ABI bindings and result comparisons.
    std::uint64_t stack_pointer{};
};

/// Reads one required string field and rejects a missing or mistyped snapshot value.
[[nodiscard]] std::string required_string(const rpc::JsonValue& value, std::string_view field) {
    const auto* item = value.find(field);
    if (item == nullptr || !item->is_string() || item->string().empty())
        throw rpc::RpcError{-32602, "P-Code snapshot field '" + std::string{field} + "' must be a non-empty string"};
    return item->string();
}

/// Reads one required unsigned integer field without accepting negative or fractional values.
[[nodiscard]] std::uint64_t required_unsigned(const rpc::JsonValue& value, std::string_view field) {
    const auto* item = value.find(field);
    if (item == nullptr || !item->is_integer() || item->integer() < 0)
        throw rpc::RpcError{-32602, "P-Code snapshot field '" + std::string{field} + "' must be a nonnegative integer"};
    return static_cast<std::uint64_t>(item->integer());
}

/// Converts a validated hexadecimal string into exact raw bytes.
[[nodiscard]] std::vector<std::uint8_t> decode_hex(std::string_view text) {
    if (text.size() % 2U != 0U)
        throw rpc::RpcError{-32602, "Snapshot byte values must contain complete hexadecimal bytes"};
    const auto digit = [](char value) -> int {
        if (value >= '0' && value <= '9') return value - '0';
        if (value >= 'a' && value <= 'f') return value - 'a' + 10;
        if (value >= 'A' && value <= 'F') return value - 'A' + 10;
        return -1;
    };
    std::vector<std::uint8_t> bytes;
    bytes.reserve(text.size() / 2U);
    for (std::size_t index = 0; index < text.size(); index += 2U) {
        const auto high = digit(text[index]);
        const auto low = digit(text[index + 1U]);
        if (high < 0 || low < 0)
            throw rpc::RpcError{-32602, "Snapshot byte values must use hexadecimal characters only"};
        bytes.push_back(static_cast<std::uint8_t>((high << 4) | low));
    }
    return bytes;
}

/// Encodes an unsigned value in the selected little-endian guest width.
[[nodiscard]] std::vector<std::uint8_t> encode_unsigned(std::uint64_t value, std::uint32_t width) {
    if (width == 0U || width > sizeof(value))
        throw rpc::RpcError{-32602, "P-Code snapshot values wider than eight bytes are not supported"};
    std::vector<std::uint8_t> bytes(width);
    for (std::size_t index = 0; index < width; ++index)
        bytes[index] = static_cast<std::uint8_t>(value >> (index * 8U));
    return bytes;
}

/// Decodes one little-endian guest scalar no wider than its ABI pointer.
[[nodiscard]] std::uint64_t decode_unsigned(std::span<const std::uint8_t> bytes) {
    if (bytes.empty() || bytes.size() > sizeof(std::uint64_t))
        throw rpc::RpcError{-32602, "P-Code snapshot scalar widths must be between one and eight bytes"};
    std::uint64_t result{};
    for (std::size_t index = 0; index < bytes.size(); ++index)
        result |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
    return result;
}

/// Reads a bounded UTF-8 artifact without following paths outside its owner directory.
[[nodiscard]] std::string read_artifact(const std::filesystem::path& path) {
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    if (error || size > 4U * 1024U * 1024U)
        throw rpc::RpcError{-32602, "The selected P-Code snapshot or schema is unavailable or exceeds 4 MiB"};
    std::ifstream input{path, std::ios::binary};
    if (!input)
        throw rpc::RpcError{-32602, "The selected P-Code snapshot or schema could not be opened"};
    std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    if (input.bad())
        throw rpc::RpcError{-32602, "The selected P-Code snapshot or schema could not be read completely"};
    return contents;
}

/// Checks that a canonical path is a strict child of its intended owner.
[[nodiscard]] bool path_is_within(const std::filesystem::path& parent, const std::filesystem::path& candidate) {
    const auto relative = candidate.lexically_relative(parent);
    return !relative.empty() && !relative.is_absolute() &&
           std::ranges::none_of(relative, [](const auto& component) { return component == ".."; });
}

/// Resolves one direct-child snapshot path under the selected function's project catalog.
[[nodiscard]] std::filesystem::path validate_snapshot_path(const PcodeSnapshotRpcContext& context,
                                                           std::string_view function_id,
                                                           std::string_view snapshot_path) {
    if (context.project_root.empty() || function_id.empty() || snapshot_path.empty() ||
        !std::ranges::all_of(function_id, [](unsigned char value) {
            return std::isalnum(value) || value == '-' || value == '_';
        }))
        throw rpc::RpcError{-32602, "Select one JSON snapshot from the active function's snapshot directory"};
    const auto project_root = std::filesystem::canonical(context.project_root);
    if (context.functions == nullptr)
        throw rpc::RpcError{-32001, "The active project function index is unavailable"};
    const auto function = std::ranges::find_if(*context.functions, [&](const auto& item) {
        return item.key.entity.value() == function_id;
    });
    if (function == context.functions->end())
        throw rpc::RpcError{-32602, "The selected function is not present in the active project"};
    // Stable function IDs identify project entities, while generated folders use the canonical entry-address name.
    const core::GeneratedSourceFileMember source_member{core::GeneratedSourceEntityKind::function,
                                                        std::string{function_id},
                                                        core::GeneratedSourceEntityRole::definition};
    std::filesystem::path source_relative;
    if (context.project_query) {
        const auto owner = context.project_query->generated_source_file_for_member(
            source_member.entity_kind, source_member.entity_id, source_member.role);
        if (!owner)
            throw rpc::RpcError{-32001, "Unable to resolve the function snapshot directory: " + owner.error().message};
        if (owner->has_value()) source_relative = std::string{owner->value().relative_path};
    }
    if (source_relative.empty())
        source_relative = source::GeneratedSourceRepository::function_source_relative_path(
            *function, ".cpp", context.function_layout_count);
    const auto function_directory = source_relative.parent_path();
    const auto snapshot_root = project_root / "recode" / function_directory / "build" / "tests" / "snapshots";
    std::error_code error;
    const auto root_status = std::filesystem::symlink_status(snapshot_root, error);
    if (error || std::filesystem::is_symlink(root_status) || !std::filesystem::is_directory(root_status))
        throw rpc::RpcError{-32602, "The selected function has no regular build/tests/snapshots directory"};
    const auto canonical_root = std::filesystem::canonical(snapshot_root, error);
    if (error || !path_is_within(project_root, canonical_root))
        throw rpc::RpcError{-32602, "The function snapshot directory resolves outside the active project"};
    const auto requested = std::filesystem::u8path(snapshot_path.begin(), snapshot_path.end());
    auto candidate = requested.is_absolute() ? requested : project_root / requested;
    const auto candidate_status = std::filesystem::symlink_status(candidate, error);
    if (error || std::filesystem::is_symlink(candidate_status) ||
        !std::filesystem::is_regular_file(candidate_status))
        throw rpc::RpcError{-32602, "The selected snapshot must be a regular JSON file, not a symbolic link"};
    auto extension = candidate.extension().string();
    std::ranges::transform(extension, extension.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    const auto canonical_candidate = std::filesystem::canonical(candidate, error);
    if (extension != ".json" || error || canonical_candidate.parent_path() != canonical_root)
        throw rpc::RpcError{-32602, "Select a direct-child JSON snapshot from the active function's snapshots folder"};
    return canonical_candidate;
}

/// Resolves the adjacent direct-child recording schema named by a snapshot.
[[nodiscard]] std::filesystem::path validate_schema_path(const std::filesystem::path& snapshot_path,
                                                         const rpc::JsonValue& snapshot) {
    const auto schema_reference = std::filesystem::u8path(required_string(snapshot, "schemaPath"));
    if (schema_reference.is_absolute() || schema_reference.has_root_name() ||
        schema_reference.parent_path() != std::filesystem::path{"schemas"} ||
        schema_reference.filename().empty())
        throw rpc::RpcError{-32602, "A P-Code snapshot must link to a direct-child file in its schemas folder"};
    const auto schema_root = snapshot_path.parent_path() / "schemas";
    std::error_code error;
    const auto root_status = std::filesystem::symlink_status(schema_root, error);
    if (error || std::filesystem::is_symlink(root_status) || !std::filesystem::is_directory(root_status))
        throw rpc::RpcError{-32602, "The snapshot recording-schema folder is unavailable"};
    const auto schema_file = schema_root / schema_reference.filename();
    const auto file_status = std::filesystem::symlink_status(schema_file, error);
    if (error || std::filesystem::is_symlink(file_status) || !std::filesystem::is_regular_file(file_status))
        throw rpc::RpcError{-32602, "The linked recording schema must be a regular file"};
    const auto canonical_file = std::filesystem::canonical(schema_file, error);
    if (error || canonical_file.parent_path() != std::filesystem::canonical(schema_root))
        throw rpc::RpcError{-32602, "The linked recording schema resolves outside its schemas folder"};
    return canonical_file;
}

/// Finds a project function by the same stable identity stored in snapshot targetKey.
[[nodiscard]] const core::FunctionSnapshot& find_target_function(const PcodeSnapshotRpcContext& context,
                                                                  std::string_view function_id,
                                                                  std::string_view target_key) {
    if (context.functions == nullptr)
        throw rpc::RpcError{-32001, "The active project function index is unavailable"};
    const auto found = std::ranges::find_if(*context.functions, [&](const auto& function) {
        return function.key.entity.value() == function_id && function.key.entity.value() == target_key;
    });
    if (found == context.functions->end())
        throw rpc::RpcError{-32602, "The snapshot target identity does not match the selected analyzed function"};
    return *found;
}

/// Resolves a module-relative selector into the active image's preferred address space.
[[nodiscard]] std::uint64_t resolve_selector(const PcodeSnapshotRpcContext& context,
                                             const core::SnapshotAddressSelector& selector) {
    if (selector.module.empty() || selector.module != context.binary_path.filename().string())
        throw rpc::RpcError{-32602, "Snapshot selectors must target the active project executable"};
    if (selector.relative_address) {
        if (*selector.relative_address > std::numeric_limits<std::uint64_t>::max() -
                                            context.preferred_image_base)
            throw rpc::RpcError{-32602, "A snapshot code selector exceeds the guest address space"};
        return context.preferred_image_base + *selector.relative_address;
    }
    if (!selector.symbol.empty() && context.functions != nullptr) {
        const auto found = std::ranges::find_if(*context.functions, [&](const auto& function) {
            return function.name == selector.symbol;
        });
        if (found != context.functions->end())
            return found->key.entry.offset;
    }
    throw rpc::RpcError{-32602, "A snapshot symbol selector could not be resolved in the active project"};
}

/// Finds the typed schema that owns one ABI register or stack binding.
[[nodiscard]] const core::SnapshotCaptureSchema& find_schema(const SnapshotFixture& fixture,
                                                              std::string_view schema_id) {
    const auto found = std::ranges::find(fixture.recording_schema.schemas, schema_id,
                                         &core::SnapshotCaptureSchema::schema_id);
    if (found == fixture.recording_schema.schemas.end())
        throw rpc::RpcError{-32602, "The snapshot recording schema omits a required boundary"};
    return *found;
}

/// Resolves direct module-symbol objects to their original guest addresses instead of synthetic locations.
/// @param context Active project image and address metadata used to resolve module-relative selectors.
/// @param fixture Snapshot and recording schema declaring the object's entry-boundary address route.
/// @param object_id Stable identity of the object whose base address is being prepared.
/// @return Module address for a direct symbol root, or no value when synthetic placement remains necessary.
/// @throws RpcError If the schema's direct module selector does not belong to the active executable.
[[nodiscard]] std::optional<std::uint64_t> direct_module_object_address(
    const PcodeSnapshotRpcContext& context, const SnapshotFixture& fixture, std::string_view object_id) {
    const auto& entry_schema = find_schema(fixture, fixture.recording_schema.enter_schema_id);
    const auto object = std::ranges::find(entry_schema.objects, object_id, &core::SnapshotObjectSchema::object_id);
    // Only a fixed symbol root has a safe absolute address here; pointer routes retain their isolated synthetic base.
    if (object == entry_schema.objects.end() ||
        object->base.root.kind != core::SnapshotAddressRootKind::module_symbol || !object->base.steps.empty())
        return std::nullopt;
    const auto& root = object->base.root;
    return resolve_selector(context, core::SnapshotAddressSelector{root.module, root.symbol, root.relative_address});
}

/// Converts a normalized snapshot value into the selected guest's exact byte representation.
[[nodiscard]] std::vector<std::uint8_t> snapshot_value_bytes(
    const rpc::JsonValue& value, std::uint32_t width, std::uint8_t pointer_width,
    const std::map<std::string, ObjectLocation, std::less<>>& objects,
    const PcodeSnapshotRpcContext& context) {
    const auto kind = required_string(value, "kind");
    if (kind == "bytes") {
        auto bytes = decode_hex(required_string(value, "hex"));
        if (bytes.size() != width)
            throw rpc::RpcError{-32602, "A snapshot byte value does not match its schema width"};
        return bytes;
    }
    if (kind == "null_reference")
        return std::vector<std::uint8_t>(width, 0U);
    if (width != pointer_width)
        throw rpc::RpcError{-32602, "A normalized snapshot pointer does not match the guest pointer width"};
    if (kind == "object_reference") {
        const auto object_id = required_string(value, "objectId");
        const auto object = objects.find(object_id);
        const auto offset = required_unsigned(value, "offset");
        if (object == objects.end() || offset > object->second.size ||
            offset > std::numeric_limits<std::uint64_t>::max() - object->second.address)
            throw rpc::RpcError{-32602, "A normalized pointer references a missing or undersized snapshot object"};
        return encode_unsigned(object->second.address + offset, width);
    }
    if (kind == "function_reference") {
        const auto key = required_string(value, "functionKey");
        const auto separator = key.rfind('!');
        const auto relative = key.rfind("0x");
        if (separator != std::string::npos && relative != std::string::npos && relative > separator) {
            std::uint64_t offset{};
            const auto digits = std::string_view{key}.substr(relative + 2U);
            const auto parsed = std::from_chars(digits.data(), digits.data() + digits.size(), offset, 16);
            if (parsed.ec == std::errc{} && parsed.ptr == digits.data() + digits.size() &&
                offset <= std::numeric_limits<std::uint64_t>::max() - context.preferred_image_base)
                return encode_unsigned(context.preferred_image_base + offset, width);
        }
        throw rpc::RpcError{-32602, "A normalized function pointer could not be resolved from its module-relative key"};
    }
    throw rpc::RpcError{-32602, "The selected snapshot contains an unsupported value kind"};
}

/// Writes one byte range to a synthetic process mapping before VM construction.
void write_initial_memory(contracts::VmInitialState& state, core::Address address,
                          std::span<const std::uint8_t> bytes, bool initialized) {
    if (state.processes.empty())
        throw rpc::RpcError{-32602, "The P-Code snapshot has no process state"};
    auto& mappings = state.processes.front().memory;
    for (auto& mapping : mappings) {
        if (mapping.start.space != address.space || address.offset < mapping.start.offset)
            continue;
        const auto displacement = address.offset - mapping.start.offset;
        if (displacement > mapping.bytes.size() || bytes.size() > mapping.bytes.size() - displacement)
            continue;
        const auto start = static_cast<std::size_t>(displacement);
        std::ranges::copy(bytes, mapping.bytes.begin() + static_cast<std::ptrdiff_t>(start));
        std::fill_n(mapping.initialized.begin() + static_cast<std::ptrdiff_t>(start), bytes.size(), initialized);
        return;
    }
    throw rpc::RpcError{-32602, "A snapshot value lies outside the synthetic process mappings"};
}

/// Resolves one snapshot cell's synthetic memory address.
[[nodiscard]] core::Address cell_address(const SnapshotFixture& fixture, const CellLocation& cell,
                                         std::uint64_t relative_offset = 0U) {
    const auto object = fixture.objects.find(cell.object_id);
    if (object == fixture.objects.end() ||
        cell.offset > std::numeric_limits<std::uint64_t>::max() - object->second.address ||
        relative_offset > std::numeric_limits<std::uint64_t>::max() - object->second.address - cell.offset)
        throw rpc::RpcError{-32602, "A snapshot cell exceeds its synthetic object address"};
    return core::Address{core::AddressSpaceId{"ram"}, object->second.address + cell.offset + relative_offset};
}

/// Applies a full cell boundary to synthetic initial or expected object memory.
void apply_cell_state(const SnapshotFixture& fixture, const rpc::JsonValue& cell_value,
                      const PcodeSnapshotRpcContext& context, contracts::VmInitialState* initial,
                      std::map<std::string, std::vector<std::uint8_t>, std::less<>>* expected) {
    const auto id = required_string(cell_value, "cellId");
    const auto cell = fixture.cells.find(id);
    if (cell == fixture.cells.end())
        throw rpc::RpcError{-32602, "A snapshot boundary references an undeclared memory cell"};
    const auto& descriptor = cell->second;
    const auto object = fixture.objects.find(descriptor.object_id);
    if (object == fixture.objects.end())
        throw rpc::RpcError{-32602, "A snapshot memory cell references an unknown object"};
    const auto stride = descriptor.stride == 0U ? descriptor.element_width : descriptor.stride;
    std::vector<std::vector<std::uint8_t>> elements;
    if (const auto* hex = cell_value.find("hex")) {
        auto packed = decode_hex(hex->string());
        if (descriptor.element_width == 0U || packed.size() % descriptor.element_width != 0U)
            throw rpc::RpcError{-32602, "A captured cell's packed bytes do not match its element width"};
        for (std::size_t offset = 0; offset < packed.size(); offset += descriptor.element_width)
            elements.emplace_back(packed.begin() + static_cast<std::ptrdiff_t>(offset),
                                  packed.begin() + static_cast<std::ptrdiff_t>(offset + descriptor.element_width));
    } else if (const auto* references = cell_value.find("references")) {
        for (const auto& reference : references->array())
            elements.push_back(snapshot_value_bytes(reference, descriptor.element_width,
                                                    fixture.recording_schema.abi.pointer_bytes,
                                                    fixture.objects, context));
    } else {
        throw rpc::RpcError{-32602, "A snapshot memory cell requires hexadecimal bytes or normalized references"};
    }
    for (std::size_t index = 0; index < elements.size(); ++index) {
        const auto address = cell_address(fixture, descriptor, index * stride);
        if (initial != nullptr)
            write_initial_memory(*initial, address, elements[index], true);
        if (expected != nullptr) {
            auto& bytes = expected->at(descriptor.object_id);
            const auto displacement = descriptor.offset + index * stride;
            if (displacement > bytes.size() || elements[index].size() > bytes.size() - displacement)
                throw rpc::RpcError{-32602, "A captured cell exceeds its declared object size"};
            std::ranges::copy(elements[index], bytes.begin() + static_cast<std::ptrdiff_t>(displacement));
        }
    }
}

/// Applies byte and normalized-reference patches from one snapshot delta.
void apply_delta(const SnapshotFixture& fixture, const rpc::JsonValue& delta,
                 const PcodeSnapshotRpcContext& context, contracts::VmInitialState* initial,
                 std::map<std::string, std::vector<std::uint8_t>, std::less<>>* expected) {
    const auto* byte_changes = delta.find("byteChanges");
    if (byte_changes != nullptr)
        for (const auto& change : byte_changes->array()) {
            const auto id = required_string(change, "cellId");
            const auto cell = fixture.cells.find(id);
            if (cell == fixture.cells.end())
                throw rpc::RpcError{-32602, "A snapshot delta references an undeclared memory cell"};
            const auto offset = required_unsigned(change, "offset");
            auto bytes = decode_hex(required_string(change, "hex"));
            const auto address = cell_address(fixture, cell->second, offset);
            if (initial != nullptr)
                write_initial_memory(*initial, address, bytes, true);
            if (expected != nullptr) {
                auto& object = expected->at(cell->second.object_id);
                const auto displacement = cell->second.offset + offset;
                if (displacement > object.size() || bytes.size() > object.size() - displacement)
                    throw rpc::RpcError{-32602, "A snapshot byte patch exceeds its declared object"};
                std::ranges::copy(bytes, object.begin() + static_cast<std::ptrdiff_t>(displacement));
            }
        }
    const auto* reference_changes = delta.find("referenceChanges");
    if (reference_changes != nullptr)
        for (const auto& change : reference_changes->array()) {
            const auto id = required_string(change, "cellId");
            const auto cell = fixture.cells.find(id);
            if (cell == fixture.cells.end())
                throw rpc::RpcError{-32602, "A reference delta references an undeclared snapshot cell"};
            const auto index = required_unsigned(change, "index");
            const auto stride = cell->second.stride == 0U ? cell->second.element_width : cell->second.stride;
            auto bytes = snapshot_value_bytes(change.at("value"), cell->second.element_width,
                                              fixture.recording_schema.abi.pointer_bytes, fixture.objects, context);
            const auto address = cell_address(fixture, cell->second, index * stride);
            if (initial != nullptr)
                write_initial_memory(*initial, address, bytes, true);
            if (expected != nullptr) {
                auto& object = expected->at(cell->second.object_id);
                const auto displacement = cell->second.offset + index * stride;
                if (displacement > object.size() || bytes.size() > object.size() - displacement)
                    throw rpc::RpcError{-32602, "A snapshot reference patch exceeds its declared object"};
                std::ranges::copy(bytes, object.begin() + static_cast<std::ptrdiff_t>(displacement));
            }
        }
}

/// Converts one snapshot ABI boundary value into bytes validated by its typed schema binding.
[[nodiscard]] std::vector<std::uint8_t> binding_value_bytes(
    const SnapshotFixture& fixture, const core::SnapshotBindingSchema& binding,
    const rpc::JsonValue& boundary_value, const PcodeSnapshotRpcContext& context) {
    const auto id = required_string(boundary_value, "id");
    if (id != binding.binding_id)
        throw rpc::RpcError{-32602, "A snapshot ABI binding does not match its recording schema"};
    return snapshot_value_bytes(boundary_value.at("value"), binding.width,
                                fixture.recording_schema.abi.pointer_bytes, fixture.objects, context);
}

/// Resolves a register location for a typed schema binding.
/// @param context Active project facade exposing the selected processor register definitions.
/// @param name Register spelling persisted by the snapshot ABI schema.
/// @return Exact storage for the original or canonical uppercase Sleigh register name.
/// @remarks Snapshot ABI names can be lowercase (`rsp`) while the compiled x86-64 Sleigh specification declares
/// uppercase names (`RSP`); exact lookup remains preferred for processors with case-sensitive custom names.
[[nodiscard]] std::optional<core::StorageLocation> resolve_register_storage(
    const PcodeSnapshotRpcContext& context, std::string_view name) {
    if (auto storage = context.facade->register_storage(name))
        return storage;
    std::string canonical{name};
    std::ranges::transform(canonical, canonical.begin(), [](unsigned char character) {
        return static_cast<char>(std::toupper(character));
    });
    return canonical == name ? std::nullopt : context.facade->register_storage(canonical);
}

/// Resolves a register location for a typed schema binding.
/// @param context Active project facade used to map the ABI register into Sleigh storage.
/// @param binding Schema binding whose register slice is read from or written to the VM state.
/// @return Generic register operand for the binding's bounded byte slice.
/// @throws RpcError If the selected processor does not define a wide enough ABI register.
[[nodiscard]] contracts::VmOperand register_operand(const PcodeSnapshotRpcContext& context,
                                                    const core::SnapshotBindingSchema& binding) {
    const auto storage = resolve_register_storage(context, binding.register_name);
    if (!storage || binding.register_byte_offset > storage->size ||
        binding.width > storage->size - binding.register_byte_offset)
        throw rpc::RpcError{-32602, "The snapshot ABI register is absent or narrower than its binding"};
    return contracts::VmOperand{contracts::VmOperandKind::register_value, std::string{storage->space.name()},
                                storage->offset + binding.register_byte_offset, binding.width, {}};
}

/// Assigns a snapshot ABI byte slice into one existing synthetic register bank.
void write_register_slice(contracts::VmThreadState& thread, const PcodeSnapshotRpcContext& context,
                          const core::SnapshotBindingSchema& binding,
                          std::span<const std::uint8_t> bytes) {
    const auto location = register_operand(context, binding);
    for (auto& reg : thread.registers) {
        const auto bank = reg.storage_space.empty() ? std::string_view{"register"} : std::string_view{reg.storage_space};
        if (bank != location.space || location.offset < reg.storage_offset)
            continue;
        const auto displacement = location.offset - reg.storage_offset;
        if (displacement > reg.bytes.size() || bytes.size() > reg.bytes.size() - displacement)
            continue;
        std::ranges::copy(bytes, reg.bytes.begin() + static_cast<std::ptrdiff_t>(displacement));
        return;
    }
    throw rpc::RpcError{-32602, "The snapshot ABI register binding is not represented by the P-Code program"};
}

/// Resolves an exact Sleigh register view used by one decoded P-Code operand.
/// @param context Active project facade exposing the selected processor's compiled register definitions.
/// @param operand Register-valued VM operand whose storage must exist in that processor definition.
/// @return Canonical Sleigh register name for the operand's byte range.
/// @throws RpcError If the processor cannot name the decoded P-Code register range.
[[nodiscard]] std::string pcode_register_name(const PcodeSnapshotRpcContext& context,
                                              const contracts::VmOperand& operand) {
    auto name = context.facade->register_name(operand.space, operand.offset, operand.size);
    if (name.empty())
        throw rpc::RpcError{-32602, std::format("Sleigh cannot name P-Code register storage {}:0x{:X}/{} bytes",
                                                operand.space, operand.offset, operand.size)};
    return name;
}

/// Adds one register storage candidate and retains the largest overlapping bank view at its start.
/// @param context Active project facade used to resolve register names into storage ranges.
/// @param sizes Register-bank widths accumulated for the synthetic VM thread.
/// @param name Sleigh register name whose complete storage must be represented.
/// @param minimum_width Smallest byte width required by this operand, or zero for the name's natural width.
/// @throws RpcError If the selected processor does not define the requested register name.
void add_register_candidate(const PcodeSnapshotRpcContext& context,
                            std::map<std::pair<std::string, std::uint64_t>, std::uint32_t>& sizes,
                            std::string_view name, std::uint32_t minimum_width = 0U) {
    const auto storage = resolve_register_storage(context, name);
    if (!storage)
        throw rpc::RpcError{-32602, "The snapshot or P-Code program names unknown processor register '" +
                                        std::string{name} + "'"};
    auto& width = sizes[{std::string{storage->space.name()}, storage->offset}];
    width = std::max({width, storage->size, minimum_width});
}

/// Adds snapshot ABI bindings to the register set before its zeroed baseline is created.
void add_schema_registers(const PcodeSnapshotRpcContext& context,
                          std::map<std::pair<std::string, std::uint64_t>, std::uint32_t>& sizes,
                          const core::SnapshotCaptureSchema& schema) {
    for (const auto& binding : schema.bindings)
        if (!binding.register_name.empty())
            add_register_candidate(context, sizes, binding.register_name, binding.register_byte_offset + binding.width);
}

/// Builds one contiguous sequence of grouped instruction operations from the target function body.
[[nodiscard]] contracts::VmProgram build_program(const PcodeSnapshotRpcContext& context,
                                                 const core::FunctionSnapshot& function) {
    if (context.instructions == nullptr || context.functions == nullptr)
        throw rpc::RpcError{-32001, "The active project instruction index is unavailable"};
    std::vector<core::Instruction> owned_instructions;
    const std::vector<core::Instruction>* function_instructions = context.instructions;
    if (context.instructions->empty() && context.project_query && !function.body.empty()) {
        const auto query = context.project_query->pinned_snapshot();
        if (query) {
            owned_instructions = query->instructions_in(function.body);
            function_instructions = std::addressof(owned_instructions);
        }
    }
    const auto instruction_indices = core::instruction_indices_in_function(function, *function_instructions);
    std::vector<core::DecodedInstruction> decoded;
    decoded.reserve(instruction_indices.size());
    for (const auto index : instruction_indices) {
        if (index >= function_instructions->size())
            throw rpc::RpcError{-32001, "The selected function contains an invalid instruction index"};
        const auto& instruction = function_instructions->at(index);
        core::DecodedInstruction item;
        item.address = instruction.key.address.offset;
        item.length = instruction.length;
        const auto bytes = instruction.bytes.view();
        item.bytes.assign(bytes.begin(), bytes.end());
        item.mnemonic = instruction.assembly.empty() ? instruction.mnemonic : instruction.assembly;
        if (!instruction.pcode.operations.empty()) {
            item.pcode = instruction.pcode.operations;
        } else if (!item.bytes.empty()) {
            core::ProcessorContext processor_context;
            auto extension = context.binary_path.extension().string();
            std::ranges::transform(extension, extension.begin(),
                                   [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
            if (extension == ".exe")
                processor_context.values = {{"addrsize", 2U}, {"opsize", 1U}, {"rexprefix", 0U}, {"longMode", 1U}};
            const auto result = context.facade->decode_instruction(
                core::contracts::DecodeRequest{instruction.key.address, instruction.bytes, std::move(processor_context)});
            if (!result || result->pcode.empty())
                throw rpc::RpcError{-32602, "An instruction in the selected function has no executable Low P-Code"};
            item.pcode = result->pcode;
        } else {
            throw rpc::RpcError{-32602, "An instruction in the selected function has neither bytes nor Low P-Code"};
        }
        decoded.push_back(std::move(item));
    }
    auto program = emulator::vm_program_from_decoded(decoded, function.name);
    if (!program)
        throw rpc::RpcError{-32602, program.error().message};
    return std::move(*program);
}

/// Builds register banks from all decoded operands and schemas while leaving unmentioned values zero-initialized.
/// @param context Active project facade that resolves canonical Sleigh register names and storage.
/// @param fixture Prepared program and recording schema receiving its synthetic register state.
void initialize_registers(const PcodeSnapshotRpcContext& context, SnapshotFixture& fixture) {
    std::map<std::pair<std::string, std::uint64_t>, std::uint32_t> sizes;
    for (const auto& group : fixture.program.instructions)
        for (const auto& operation : group.operations) {
            if (operation.output && operation.output->kind == contracts::VmOperandKind::register_value)
                add_register_candidate(context, sizes, pcode_register_name(context, *operation.output),
                                       operation.output->size);
            for (const auto& operand : operation.inputs)
                if (operand.kind == contracts::VmOperandKind::register_value)
                    add_register_candidate(context, sizes, pcode_register_name(context, operand), operand.size);
        }
    for (const auto& schema : fixture.recording_schema.schemas)
        add_schema_registers(context, sizes, schema);
    add_register_candidate(context, sizes, fixture.recording_schema.abi.stack_pointer_register);
    auto& thread = fixture.initial_state.processes.front().threads.front();
    std::string stack_pointer_name = fixture.recording_schema.abi.stack_pointer_register;
    std::ranges::transform(stack_pointer_name, stack_pointer_name.begin(), [](unsigned char character) {
        return static_cast<char>(std::toupper(character));
    });
    for (const auto& [key, width] : sizes) {
        const auto name = context.facade->register_name(key.first, key.second, width);
        if (name.empty())
            throw rpc::RpcError{-32602, "Sleigh could not name one register bank used by the snapshot program"};
        std::string upper = name;
        std::ranges::transform(upper, upper.begin(), [](unsigned char value) {
            return static_cast<char>(std::toupper(value));
        });
        thread.registers.push_back(contracts::VmRegisterValue{
            name, key.first, key.second, std::vector<std::uint8_t>(width, 0U), true,
            upper == "RIP" || upper == "EIP" || upper == "PC",
            upper == stack_pointer_name, upper == "RBP" || upper == "EBP"});
    }
}

/// Applies captured target-entry register and stack arguments to the synthetic process state.
void initialize_arguments(const PcodeSnapshotRpcContext& context, SnapshotFixture& fixture) {
    const auto& enter_schema = find_schema(fixture, fixture.recording_schema.enter_schema_id);
    const auto& arguments = fixture.snapshot.at("arguments").array();
    auto& thread = fixture.initial_state.processes.front().threads.front();
    const auto stack = std::ranges::find_if(thread.registers, [](const auto& value) { return value.stack_pointer; });
    if (stack == thread.registers.end())
        throw rpc::RpcError{-32602, "The active ABI has no initialized stack-pointer register"};
    fixture.stack_pointer = thread.stack_pointer;
    for (const auto& binding : enter_schema.bindings) {
        const auto captured = std::ranges::find_if(arguments, [&](const auto& value) {
            const auto* id = value.find("id");
            return id != nullptr && id->is_string() && id->string() == binding.binding_id;
        });
        if (captured == arguments.end())
            continue;
        auto bytes = binding_value_bytes(fixture, binding, *captured, context);
        if (!binding.register_name.empty()) {
            write_register_slice(thread, context, binding, bytes);
        } else if (binding.stack_pointer_offset) {
            const auto address = static_cast<std::uint64_t>(
                static_cast<std::int64_t>(fixture.stack_pointer) + *binding.stack_pointer_offset);
            write_initial_memory(fixture.initial_state,
                                 core::Address{core::AddressSpaceId{"ram"}, address}, bytes, true);
        }
    }
    const auto sp_storage = resolve_register_storage(context, fixture.recording_schema.abi.stack_pointer_register);
    if (!sp_storage)
        throw rpc::RpcError{-32602, "The active ABI stack-pointer register could not be resolved"};
    const auto pointer = encode_unsigned(fixture.stack_pointer, fixture.recording_schema.abi.pointer_bytes);
    for (auto& reg : thread.registers) {
        const auto bank = reg.storage_space.empty() ? std::string_view{"register"} : std::string_view{reg.storage_space};
        if (bank == sp_storage->space.name() && sp_storage->offset >= reg.storage_offset &&
            sp_storage->offset - reg.storage_offset <= reg.bytes.size() &&
            pointer.size() <= reg.bytes.size() - (sp_storage->offset - reg.storage_offset)) {
            std::ranges::copy(pointer, reg.bytes.begin() +
                static_cast<std::ptrdiff_t>(sp_storage->offset - reg.storage_offset));
            return;
        }
    }
    throw rpc::RpcError{-32602, "The active ABI stack pointer does not fit its initialized register bank"};
}

/// Creates bounded synthetic process, object, image, and stack mappings for one snapshot invocation.
/// Original bytes are initialized only for the selected function's instruction groups, preserving unknown image
/// contents while allowing debugger memory reads and disassembly to show the code that produced each P-Code group.
/// @param context Active executable and project facts used to resolve direct module-symbol object roots.
/// @param fixture Parsed snapshot and schema receiving process, thread, and addressable object state.
/// @throws rpc::RpcError If instruction address arithmetic or a synthetic memory allocation exceeds its bounds.
void initialize_memory(const PcodeSnapshotRpcContext& context, SnapshotFixture& fixture) {
    contracts::VmProcessState process;
    process.id = "pcode-process-1";
    process.image = context.binary_path.filename().string();
    constexpr std::size_t image_mapping_size = 8U * 1024U * 1024U;
    std::optional<contracts::VmMemoryMapping> image_mapping;
    if (context.preferred_image_base != 0U)
        image_mapping.emplace(contracts::VmMemoryMapping{
            core::Address{core::AddressSpaceId{"ram"}, context.preferred_image_base},
            std::vector<std::uint8_t>(image_mapping_size, 0U),
            std::vector<bool>(image_mapping_size, false), true, true, true, "uninitialized-image"});
    std::vector<contracts::VmMemoryMapping> detached_code_mappings;
    for (const auto& instruction : fixture.program.instructions) {
        if (instruction.bytes.empty()) {
            // P-Code-only imports may omit original bytes; leave their absent machine code undefined in VM memory.
            continue;
        }
        bool copied_to_image{};
        // Keep the common in-image case inside the existing map so ordinary function code adds no extra mappings.
        if (image_mapping && instruction.address.space == image_mapping->start.space &&
            instruction.address.offset >= image_mapping->start.offset) {
            const auto displacement = instruction.address.offset - image_mapping->start.offset;
            if (displacement <= image_mapping->bytes.size() &&
                instruction.bytes.size() <= image_mapping->bytes.size() - displacement) {
                const auto start = static_cast<std::size_t>(displacement);
                std::ranges::copy(instruction.bytes,
                                  image_mapping->bytes.begin() + static_cast<std::ptrdiff_t>(start));
                // Mark only bytes supplied by real instructions as initialized; the surrounding image remains unknown.
                std::fill_n(image_mapping->initialized.begin() + static_cast<std::ptrdiff_t>(start),
                            instruction.bytes.size(), true);
                copied_to_image = true;
            }
        }
        if (copied_to_image)
            continue;
        if (instruction.bytes.size() > std::numeric_limits<std::uint64_t>::max() - instruction.address.offset)
            throw rpc::RpcError{-32602, "Original P-Code instruction bytes overflow their virtual address"};

        // Preserve code beyond the bounded image view with exact overlays instead of growing a large zero-filled map.
        // Consecutive original instructions share one mapping so body-range reads can cross instruction boundaries.
        auto adjacent = detached_code_mappings.end();
        if (!detached_code_mappings.empty()) {
            auto& previous = detached_code_mappings.back();
            if (previous.start.space == instruction.address.space &&
                previous.bytes.size() <= std::numeric_limits<std::uint64_t>::max() - previous.start.offset &&
                previous.start.offset + previous.bytes.size() == instruction.address.offset)
                adjacent = std::prev(detached_code_mappings.end());
        }
        if (adjacent != detached_code_mappings.end()) {
            auto& previous = *adjacent;
            previous.bytes.insert(previous.bytes.end(), instruction.bytes.begin(), instruction.bytes.end());
            previous.initialized.insert(previous.initialized.end(), instruction.bytes.size(), true);
        } else {
            detached_code_mappings.push_back(contracts::VmMemoryMapping{
                instruction.address, instruction.bytes, std::vector<bool>(instruction.bytes.size(), true),
                true, true, true, "snapshot-function-code"});
        }
    }
    std::uint64_t next_object_address = 0x50000000U;
    const auto& layout = fixture.snapshot.at("layout");
    for (const auto& object : layout.at("objects").array()) {
        const auto id = required_string(object, "id");
        const auto size = required_unsigned(object, "byteSize");
        const auto alignment = std::max<std::uint64_t>(1U, required_unsigned(object, "alignment"));
        if (size > 32U * 1024U * 1024U || alignment > 65536U ||
            next_object_address > std::numeric_limits<std::uint64_t>::max() - alignment)
            throw rpc::RpcError{-32602, "A snapshot object exceeds the bounded synthetic-memory policy"};
        next_object_address = (next_object_address + alignment - 1U) / alignment * alignment;
        const auto mapped_size = static_cast<std::size_t>(std::max<std::uint64_t>(size, 1U));
        const auto image_address = direct_module_object_address(context, fixture, id);
        const auto object_address = image_address.value_or(next_object_address);
        fixture.objects.emplace(id, ObjectLocation{id, static_cast<std::size_t>(size), object_address,
                                                    image_address.has_value()});
        // Place overlays before the broad image mapping so module-symbol LOAD/STORE operations hit tracked bytes.
        process.memory.push_back(contracts::VmMemoryMapping{
            core::Address{core::AddressSpaceId{"ram"}, object_address},
            std::vector<std::uint8_t>(mapped_size, 0U), std::vector<bool>(mapped_size, false),
            true, true, false, "snapshot-object"});
        if (!image_address) {
            if (mapped_size > std::numeric_limits<std::uint64_t>::max() - next_object_address)
                throw rpc::RpcError{-32602, "Synthetic snapshot object address overflowed"};
            next_object_address += mapped_size + 16U;
        }
    }
    // Append exact code overlays after object maps so captured data retains its more specific snapshot state.
    for (auto& mapping : detached_code_mappings)
        process.memory.push_back(std::move(mapping));
    // Keep the broad image view behind exact object and code overlays so snapshot-specific bytes take precedence.
    if (image_mapping)
        process.memory.push_back(std::move(*image_mapping));
    for (const auto& cell : layout.at("cells").array()) {
        const auto id = required_string(cell, "id");
        fixture.cells.emplace(id, CellLocation{id, required_string(cell, "objectId"),
            required_unsigned(cell, "offset"),
            static_cast<std::uint32_t>(required_unsigned(cell, "elementWidth")),
            static_cast<std::uint32_t>(required_unsigned(cell, "stride"))});
    }
    constexpr std::uint64_t stack_size = 64U * 1024U;
    constexpr std::uint64_t stack_base = 0x70000000U;
    process.memory.push_back(contracts::VmMemoryMapping{
        core::Address{core::AddressSpaceId{"ram"}, stack_base},
        std::vector<std::uint8_t>(static_cast<std::size_t>(stack_size), 0U),
        std::vector<bool>(static_cast<std::size_t>(stack_size), true), true, true, false, "thread-stack"});
    contracts::VmThreadState thread;
    thread.id = "pcode-thread-1";
    thread.name = "P-Code thread";
    thread.stack_base = stack_base;
    thread.stack_size = stack_size;
    thread.stack_pointer = stack_base + stack_size - fixture.recording_schema.abi.pointer_bytes;
    process.threads.push_back(std::move(thread));
    fixture.initial_state.processes.push_back(std::move(process));
    std::uint64_t memory_cursor = 0x50000000U;
    for (const auto& [id, object] : fixture.objects) {
        static_cast<void>(id);
        // Only synthetic allocations occupy the arena adjacent to the stack; module data keeps its real image VA.
        if (object.image_backed)
            continue;
        memory_cursor = std::max(memory_cursor, object.address + std::max<std::uint64_t>(object.size, 1U) + 16U);
    }
    if (memory_cursor > stack_base)
        throw rpc::RpcError{-32602, "Synthetic snapshot objects overlap the thread stack"};
    const auto& base_cells = fixture.snapshot.at("base").array();
    for (const auto& cell : base_cells)
        apply_cell_state(fixture, cell, context, &fixture.initial_state, nullptr);
}

/// Reconstructs the full target entry and output oracle state from ordered snapshot boundaries.
[[nodiscard]] std::map<std::string, std::vector<std::uint8_t>, std::less<>>
expected_object_bytes(const SnapshotFixture& fixture, const PcodeSnapshotRpcContext& context) {
    std::map<std::string, std::vector<std::uint8_t>, std::less<>> expected;
    for (const auto& [id, object] : fixture.objects)
        expected.emplace(id, std::vector<std::uint8_t>(std::max<std::size_t>(object.size, 1U), 0U));
    for (const auto& cell : fixture.snapshot.at("base").array())
        apply_cell_state(fixture, cell, context, nullptr, &expected);
    for (const auto& call : fixture.snapshot.at("calls").array()) {
        apply_delta(fixture, call.at("callerDelta"), context, nullptr, &expected);
        for (const auto& cell : call.at("calleeLeave").at("values").array())
            apply_cell_state(fixture, cell, context, nullptr, &expected);
        apply_delta(fixture, call.at("effect"), context, nullptr, &expected);
        const auto ordinal = required_unsigned(call, "ordinal");
        for (const auto& post_call : fixture.snapshot.at("postCalls").array())
            if (required_unsigned(post_call, "ordinal") == ordinal)
                for (const auto& cell : post_call.at("state").at("values").array())
                    apply_cell_state(fixture, cell, context, nullptr, &expected);
    }
    apply_delta(fixture, fixture.snapshot.at("finalDelta"), context, nullptr, &expected);
    for (const auto& cell : fixture.snapshot.at("leave").at("values").array())
        apply_cell_state(fixture, cell, context, nullptr, &expected);
    return expected;
}

/// Creates the prepared program, memory map, and register state from one validated selected snapshot.
[[nodiscard]] SnapshotFixture prepare_fixture(const PcodeSnapshotRpcContext& context,
                                              const rpc::JsonValue& params) {
    if (!context.facade || context.binary_path.empty())
        throw rpc::RpcError{-32001, "Load an analyzed project before running a P-Code snapshot"};
    const auto function_id = required_string(params, "functionId");
    const auto snapshot_path = validate_snapshot_path(
        context, function_id, required_string(params, "snapshotPath"));
    auto snapshot = rpc::JsonValue::parse(read_artifact(snapshot_path));
    if (required_string(snapshot, "format") != "recode.schema_function_snapshot" ||
        required_unsigned(snapshot, "version") != 1U)
        throw rpc::RpcError{-32602, "The selected file is not a version-one ReCode function snapshot"};
    const auto& function = find_target_function(context, function_id, required_string(snapshot, "targetKey"));
    const auto schema_path = validate_schema_path(snapshot_path, snapshot);
    auto parsed_schema = snapshots::parse_snapshot_recording_schema(read_artifact(schema_path));
    if (!parsed_schema)
        throw rpc::RpcError{-32602, parsed_schema.error().message};
    if (parsed_schema->target_key != function_id ||
        parsed_schema->enter_schema_id != required_string(snapshot, "schemaId"))
        throw rpc::RpcError{-32602, "The linked recording schema belongs to another snapshot target or boundary"};
    const auto& abi = snapshot.at("abi");
    if (required_string(abi, "byteOrder") != "little" ||
        required_unsigned(abi, "pointerBytes") != parsed_schema->abi.pointer_bytes)
        throw rpc::RpcError{-32602, "This P-Code snapshot adapter currently requires a little-endian ABI"};
    SnapshotFixture fixture;
    fixture.snapshot = std::move(snapshot);
    fixture.recording_schema = std::move(*parsed_schema);

    if (fixture.recording_schema.abi.byte_order != core::debugger::ByteOrder::little)
        throw rpc::RpcError{-32602, "This P-Code snapshot adapter currently requires a little-endian ABI"};
    fixture.program = build_program(context, function);
    initialize_memory(context, fixture);
    initialize_registers(context, fixture);
    initialize_arguments(context, fixture);
    return fixture;
}


/// Converts the memory effects from one delta into generic process writes.
[[nodiscard]] std::vector<contracts::VmMemoryWrite> delta_memory_writes(
    const SnapshotFixture& fixture, const rpc::JsonValue& delta,
    const PcodeSnapshotRpcContext& context) {
    std::vector<contracts::VmMemoryWrite> writes;
    if (const auto* byte_changes = delta.find("byteChanges"))
        for (const auto& change : byte_changes->array()) {
            const auto cell = fixture.cells.find(required_string(change, "cellId"));
            if (cell == fixture.cells.end())
                throw rpc::RpcError{-32602, "A snapshot delta references an undeclared memory cell"};
            writes.push_back(contracts::VmMemoryWrite{
                cell_address(fixture, cell->second, required_unsigned(change, "offset")),
                decode_hex(required_string(change, "hex"))});
        }
    if (const auto* reference_changes = delta.find("referenceChanges"))
        for (const auto& change : reference_changes->array()) {
            const auto cell = fixture.cells.find(required_string(change, "cellId"));
            if (cell == fixture.cells.end())
                throw rpc::RpcError{-32602, "A snapshot reference delta references an undeclared memory cell"};
            const auto stride = cell->second.stride == 0U ? cell->second.element_width : cell->second.stride;
            writes.push_back(contracts::VmMemoryWrite{
                cell_address(fixture, cell->second, required_unsigned(change, "index") * stride),
                snapshot_value_bytes(change.at("value"), cell->second.element_width,
                                     fixture.recording_schema.abi.pointer_bytes, fixture.objects, context)});
        }
    return writes;
}

/// Converts one captured cell state into memory writes while respecting its declared element stride.
[[nodiscard]] std::vector<contracts::VmMemoryWrite> cell_memory_writes(
    const SnapshotFixture& fixture, const rpc::JsonValue& cell_value,
    const PcodeSnapshotRpcContext& context) {
    const auto cell = fixture.cells.find(required_string(cell_value, "cellId"));
    if (cell == fixture.cells.end())
        throw rpc::RpcError{-32602, "A captured boundary references an undeclared memory cell"};
    const auto& descriptor = cell->second;
    const auto stride = descriptor.stride == 0U ? descriptor.element_width : descriptor.stride;
    std::vector<contracts::VmMemoryWrite> writes;
    if (const auto* encoded = cell_value.find("hex")) {
        const auto bytes = decode_hex(encoded->string());
        if (descriptor.element_width == 0U || bytes.size() % descriptor.element_width != 0U)
            throw rpc::RpcError{-32602, "A captured cell's packed bytes do not match its element width"};
        for (std::size_t offset = 0U; offset < bytes.size(); offset += descriptor.element_width)
            writes.push_back(contracts::VmMemoryWrite{
                cell_address(fixture, descriptor, (offset / descriptor.element_width) * stride),
                std::vector<std::uint8_t>(bytes.begin() + static_cast<std::ptrdiff_t>(offset),
                                          bytes.begin() + static_cast<std::ptrdiff_t>(offset + descriptor.element_width))});
    } else if (const auto* references = cell_value.find("references")) {
        for (std::size_t index = 0U; index < references->array().size(); ++index)
            writes.push_back(contracts::VmMemoryWrite{
                cell_address(fixture, descriptor, index * stride),
                snapshot_value_bytes(references->array()[index], descriptor.element_width,
                                     fixture.recording_schema.abi.pointer_bytes, fixture.objects, context)});
    } else {
        throw rpc::RpcError{-32602, "A snapshot boundary cell requires bytes or normalized references"};
    }
    return writes;
}

/// Resolves result bytes from one captured ABI binding into a VM register-bank write.
[[nodiscard]] std::optional<contracts::VmRegisterWrite> result_register_write(
    const SnapshotFixture& fixture, const core::SnapshotBindingSchema& binding,
    const rpc::JsonValue& encoded, const PcodeSnapshotRpcContext& context) {
    if (binding.register_name.empty())
        return std::nullopt;
    auto bytes = binding_value_bytes(fixture, binding, encoded, context);
    return contracts::VmRegisterWrite{binding.register_name, std::move(bytes), register_operand(context, binding)};
}

/// Builds the expected ABI result values retained by the target's final snapshot boundary.
[[nodiscard]] std::vector<std::pair<core::SnapshotBindingSchema, std::vector<std::uint8_t>>>
snapshot_result_bindings(const SnapshotFixture& fixture, const PcodeSnapshotRpcContext& context) {
    std::vector<std::pair<core::SnapshotBindingSchema, std::vector<std::uint8_t>>> result;
    const auto& leave_schema = find_schema(fixture, fixture.recording_schema.leave_schema_id);
    const auto& encoded_bindings = fixture.snapshot.at("leave").at("bindings").array();
    for (const auto& binding : leave_schema.bindings) {
        const auto encoded = std::ranges::find_if(encoded_bindings, [&](const auto& item) {
            const auto* id = item.find("id");
            return id != nullptr && id->is_string() && id->string() == binding.binding_id;
        });
        if (encoded != encoded_bindings.end())
            result.emplace_back(binding, binding_value_bytes(fixture, binding, *encoded, context));
    }
    return result;
}

/// Installs immutable recorded child-call outcomes and bounded external-call fallbacks.
void install_snapshot_call_hooks(const PcodeSnapshotRpcContext& context,
                                 const SnapshotFixture& fixture,
                                 const std::shared_ptr<contracts::IVirtualMachineSession>& vm) {
    std::set<std::uint64_t> hooked_sites;
    for (const auto& site : fixture.recording_schema.call_sites) {
        if (site.mode != core::SnapshotCallMode::mock)
            continue;
        const auto site_address = resolve_selector(context, site.instruction);
        const auto continuation = resolve_selector(context, site.continuation);
        hooked_sites.insert(site_address);
        std::vector<contracts::VmHookResult> outcomes;
        for (const auto& call : fixture.snapshot.at("calls").array()) {
            if (required_string(call, "siteKey") != site.site_key)
                continue;
            contracts::VmHookResult outcome;
            outcome.continuation = core::Address{core::AddressSpaceId{"ram"}, continuation};
            auto caller_writes = delta_memory_writes(fixture, call.at("callerDelta"), context);
            auto child_writes = std::vector<contracts::VmMemoryWrite>{};
            for (const auto& cell : call.at("calleeLeave").at("values").array()) {
                auto writes = cell_memory_writes(fixture, cell, context);
                child_writes.insert(child_writes.end(),
                                    std::make_move_iterator(writes.begin()),
                                    std::make_move_iterator(writes.end()));
            }
            auto effect_writes = delta_memory_writes(fixture, call.at("effect"), context);
            outcome.memory_writes.insert(outcome.memory_writes.end(),
                                         std::make_move_iterator(caller_writes.begin()),
                                         std::make_move_iterator(caller_writes.end()));
            outcome.memory_writes.insert(outcome.memory_writes.end(),
                                         std::make_move_iterator(child_writes.begin()),
                                         std::make_move_iterator(child_writes.end()));
            outcome.memory_writes.insert(outcome.memory_writes.end(),
                                         std::make_move_iterator(effect_writes.begin()),
                                         std::make_move_iterator(effect_writes.end()));
            const auto callee = std::ranges::find(fixture.recording_schema.callees,
                                                   required_string(call, "calleeKey"),
                                                   &core::SnapshotCalleeSchema::callee_key);
            if (callee != fixture.recording_schema.callees.end()) {
                const auto& leave_schema = find_schema(fixture, callee->leave_schema_id);
                const auto& leave_bindings = call.at("calleeLeave").at("bindings").array();
                for (const auto& binding : leave_schema.bindings) {
                    const auto encoded = std::ranges::find_if(leave_bindings, [&](const auto& item) {
                        const auto* id = item.find("id");
                        return id != nullptr && id->is_string() && id->string() == binding.binding_id;
                    });
                    if (encoded != leave_bindings.end())
                        if (auto write = result_register_write(fixture, binding, *encoded, context))
                            outcome.register_writes.push_back(std::move(*write));
                }
            }
            const auto ordinal = required_unsigned(call, "ordinal");
            for (const auto& post_call : fixture.snapshot.at("postCalls").array())
                if (required_unsigned(post_call, "ordinal") == ordinal)
                    for (const auto& cell : post_call.at("state").at("values").array()) {
                        auto writes = cell_memory_writes(fixture, cell, context);
                        outcome.memory_writes.insert(outcome.memory_writes.end(),
                                                     std::make_move_iterator(writes.begin()),
                                                     std::make_move_iterator(writes.end()));
                    }
            outcomes.push_back(std::move(outcome));
        }
        auto next = std::make_shared<std::atomic_size_t>(0U);
        contracts::VmCallHook hook;
        hook.call_site = core::Address{core::AddressSpaceId{"ram"}, site_address};
        hook.name = "snapshot:" + site.site_key;
        hook.invoke = [outcomes = std::move(outcomes), next, continuation](const auto&) mutable
            -> core::Result<contracts::VmHookResult> {
            const auto index = next->fetch_add(1U, std::memory_order_relaxed);
            if (index < outcomes.size())
                return outcomes[index];
            contracts::VmHookResult fallback;
            fallback.continuation = core::Address{core::AddressSpaceId{"ram"}, continuation};
            return fallback;
        };
        const auto installed = vm->add_call_hook(std::move(hook));
        if (!installed)
            throw rpc::RpcError{-32602, installed.error().message};
    }

    // Direct calls outside this target function have no local body; advance at the next instruction boundary.
    const auto program = vm->program();
    if (!program)
        throw rpc::RpcError{-32602, program.error().message};
    std::set<std::uint64_t> program_addresses;
    for (const auto& group : program->instructions)
        program_addresses.insert(group.address.offset);
    for (std::size_t index = 0U; index < program->instructions.size(); ++index) {
        const auto& group = program->instructions[index];
        if (hooked_sites.contains(group.address.offset))
            continue;
        const auto call_operation = std::ranges::find_if(group.operations, [](const auto& operation) {
            std::uint16_t opcode{};
            const auto parsed = std::from_chars(operation.opcode.data(),
                                                operation.opcode.data() + operation.opcode.size(), opcode);
            return parsed.ec == std::errc{} &&
                   (opcode == std::to_underlying(core::PcodeOpcode::call) ||
                    opcode == std::to_underlying(core::PcodeOpcode::call_ind));
        });
        if (call_operation == group.operations.end() || call_operation->inputs.empty() ||
            call_operation->inputs.front().kind != contracts::VmOperandKind::immediate)
            continue;
        const auto target = decode_unsigned(call_operation->inputs.front().immediate);
        if (program_addresses.contains(target))
            continue;
        const auto continuation = index + 1U < program->instructions.size()
                                      ? program->instructions[index + 1U].address
                                      : program->instructions.back().address.add(program->instructions.back().bytes.size())
                                            .value_or(program->instructions.back().address);
        contracts::VmCallHook hook;
        hook.call_site = group.address;
        hook.name = "external-zero-return";
        hook.invoke = [continuation](const auto&) -> core::Result<contracts::VmHookResult> {
            return contracts::VmHookResult{continuation, {}, {}, {}};
        };
        const auto installed = vm->add_call_hook(std::move(hook));
        if (!installed)
            throw rpc::RpcError{-32602, installed.error().message};
    }
}

/// Creates one VM and installs snapshot-owned call behavior before execution begins.
[[nodiscard]] std::shared_ptr<contracts::IVirtualMachineSession>
create_snapshot_vm(const PcodeSnapshotRpcContext& context, SnapshotFixture& fixture,
                   const contracts::VmExecutionObserver& observer = {}) {
    auto machine = emulator::create_pcode_machine();
    auto session = machine->create_session(std::move(fixture.program), std::move(fixture.initial_state), {}, observer);
    if (!session)
        throw rpc::RpcError{-32602, session.error().message};
    install_snapshot_call_hooks(context, fixture, *session);
    return std::move(*session);
}

/// Reads a VM register using the schema spelling first and the canonical uppercase spelling as an ABI fallback.
/// @param vm Active P-Code state whose initialized register banks are inspected.
/// @param name Register spelling declared by the snapshot ABI schema.
/// @return Full register bytes when that name is initialized, otherwise no value.
[[nodiscard]] std::optional<std::vector<std::uint8_t>> read_abi_register(
    const contracts::IVirtualMachineSession& vm, std::string_view name) {
    if (auto exact = vm.read_register(name))
        return std::move(*exact);
    std::string canonical{name};
    std::ranges::transform(canonical, canonical.begin(), [](unsigned char character) {
        return static_cast<char>(std::toupper(character));
    });
    if (canonical == name)
        return std::nullopt;
    auto upper = vm.read_register(canonical);
    if (!upper)
        return std::nullopt;
    return std::move(*upper);
}

/// Reads one captured ABI result from the current VM register or stack location.
/// @param vm Active P-Code state whose final ABI boundary is being compared.
/// @param fixture Snapshot schema and initial stack metadata used to resolve stack results.
/// @param binding Typed ABI result location and byte width declared by the recording schema.
/// @return Captured-width bytes, or no value when the VM does not expose the declared result location.
[[nodiscard]] std::optional<std::vector<std::uint8_t>> read_binding(
    const contracts::IVirtualMachineSession& vm, const SnapshotFixture& fixture,
    const core::SnapshotBindingSchema& binding) {
    if (!binding.register_name.empty()) {
        const auto full = read_abi_register(vm, binding.register_name);
        if (!full || binding.register_byte_offset > full->size() ||
            binding.width > full->size() - binding.register_byte_offset)
            return std::nullopt;
        return std::vector<std::uint8_t>(
            full->begin() + static_cast<std::ptrdiff_t>(binding.register_byte_offset),
            full->begin() + static_cast<std::ptrdiff_t>(binding.register_byte_offset + binding.width));
    }
    if (binding.stack_pointer_offset) {
        const auto pointer = read_abi_register(vm, fixture.recording_schema.abi.stack_pointer_register);
        if (!pointer || pointer->size() > sizeof(std::uint64_t))
            return std::nullopt;
        const auto address = static_cast<std::uint64_t>(
            static_cast<std::int64_t>(decode_unsigned(*pointer)) + *binding.stack_pointer_offset);
        auto memory = vm.read_memory(core::Address{core::AddressSpaceId{"ram"}, address}, binding.width);
        if (!memory)
            return std::nullopt;
        return memory->bytes;
    }
    return std::nullopt;
}

/// Compares final object memory and target result bindings with immutable snapshot expectations.
[[nodiscard]] std::vector<std::string> compare_snapshot(
    const contracts::IVirtualMachineSession& vm, const SnapshotFixture& fixture,
    const std::map<std::string, std::vector<std::uint8_t>, std::less<>>& expected_memory,
    const std::vector<std::pair<core::SnapshotBindingSchema, std::vector<std::uint8_t>>>& expected_results) {
    std::vector<std::string> mismatches;
    for (const auto& [id, object] : fixture.objects) {
        const auto expected = expected_memory.find(id);
        if (expected == expected_memory.end() || object.size == 0U)
            continue;
        auto actual = vm.read_memory(core::Address{core::AddressSpaceId{"ram"}, object.address},
                                     std::min(object.size, expected->second.size()));
        if (!actual) {
            mismatches.push_back("could not inspect captured object " + id);
            continue;
        }
        const auto count = std::min({object.size, expected->second.size(), actual->bytes.size()});
        const auto difference = std::mismatch(expected->second.begin(),
                                              expected->second.begin() + static_cast<std::ptrdiff_t>(count),
                                              actual->bytes.begin());
        if (difference.first != expected->second.begin() + static_cast<std::ptrdiff_t>(count))
            mismatches.push_back("memory object " + id + " differs at byte " +
                                 std::to_string(std::distance(expected->second.begin(), difference.first)));
    }
    for (const auto& [binding, expected] : expected_results) {
        const auto actual = read_binding(vm, fixture, binding);
        if (!actual)
            mismatches.push_back("result binding " + binding.binding_id + " could not be read");
        else if (*actual != expected)
            mismatches.push_back("result binding " + binding.binding_id + " differs");
    }
    return mismatches;
}

/// Produces a bounded JSON comparison response without disclosing captured binary contents.
[[nodiscard]] rpc::JsonValue comparison_json(const std::vector<std::string>& mismatches,
                                              std::uint64_t operations) {
    rpc::JsonValue::Array details;
    for (const auto& mismatch : mismatches)
        details.emplace_back(mismatch);
    return rpc::object({{"passed", mismatches.empty()},
                        {"mismatchCount", static_cast<std::int64_t>(mismatches.size())},
                        {"mismatches", std::move(details)},
                        {"operationsExecuted", static_cast<std::int64_t>(operations)}});
}

} // namespace pcode_snapshot_detail

/// Executes one validated snapshot in batch mode or adopts it into the existing live-debugger lifecycle.
class PcodeSnapshotRpcService final {
public:
    /// Binds current project facts and the shared debugger registry for one serialized RPC request.
    /// @param context Borrowed canonical project indexes and the existing live debugger registry.
    explicit PcodeSnapshotRpcService(PcodeSnapshotRpcContext context) : context_(std::move(context)) {}

    /// Runs a snapshot without creating or attaching a debugger session and compares final state to the oracle.
    /// @param params Active function identity and project-owned snapshot path selected by the user.
    /// @return Pass/fail, bounded mismatch descriptions, warning count, and executed operation count.
    [[nodiscard]] rpc::JsonValue test_snapshot(const rpc::JsonValue& params) {
        telemetry::Span span{"pcode_snapshot.test", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pcode_emulator"};
        auto fixture = pcode_snapshot_detail::prepare_fixture(context_, params);
        auto expected = pcode_snapshot_detail::expected_object_bytes(fixture, context_);
        const auto expected_results = pcode_snapshot_detail::snapshot_result_bindings(fixture, context_);
        auto observations = std::make_shared<emulator::VmObservationBuffer>();
        auto vm = pcode_snapshot_detail::create_snapshot_vm(
            context_, fixture, emulator::make_pcode_observer(observations));
        auto stopped = vm->continue_execution(core::contracts::OperationContext{});
        if (!stopped)
            throw rpc::RpcError{-32602, stopped.error().message};
        auto mismatches = pcode_snapshot_detail::compare_snapshot(*vm, fixture, expected, expected_results);
        if (stopped->kind != contracts::VmStopKind::completed)
            mismatches.insert(mismatches.begin(), "execution stopped before normal completion: " + stopped->description);
        const auto warnings = observations->drain();
        auto result = pcode_snapshot_detail::comparison_json(mismatches, stopped->operations_executed);
        result.object().emplace("warningCount", static_cast<std::int64_t>(std::ranges::count_if(
            warnings, [](const auto& event) { return event.kind == contracts::VmExecutionEventKind::warning; })));
        span.attribute("recode.pcode_snapshot.passed", mismatches.empty());
        span.attribute("recode.pcode_snapshot.mismatches", static_cast<std::int64_t>(mismatches.size()));
        span.attribute("recode.pcode_snapshot.operations", static_cast<std::int64_t>(stopped->operations_executed));
        span.result(mismatches.empty() ? "passed" : "mismatch");
        return result;
    }

    /// Starts a DAP-visible VM whose eventual snapshot mismatch is reported as output without interrupting execution.
    /// @param params Active function identity and project-owned snapshot path selected by the user.
    /// @return Existing debugger session and process DTOs consumed by the normal DAP launch handshake.
    [[nodiscard]] rpc::JsonValue launch_debugger(const rpc::JsonValue& params) {
        telemetry::Span span{"pcode_snapshot.debug_launch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pcode_emulator"};
        auto fixture = pcode_snapshot_detail::prepare_fixture(context_, params);
        auto expected = pcode_snapshot_detail::expected_object_bytes(fixture, context_);
        auto expected_results = pcode_snapshot_detail::snapshot_result_bindings(fixture, context_);
        auto shared_fixture = std::make_shared<pcode_snapshot_detail::SnapshotFixture>(std::move(fixture));
        auto machine = emulator::create_pcode_machine();
        auto observations = std::make_shared<emulator::VmObservationBuffer>();
        auto vm = machine->create_session(std::move(shared_fixture->program),
                                          std::move(shared_fixture->initial_state), {},
                                          emulator::make_pcode_observer(observations));
        if (!vm)
            throw rpc::RpcError{-32602, vm.error().message};
        pcode_snapshot_detail::install_snapshot_call_hooks(context_, *shared_fixture, *vm);
        auto completion_check = [shared_fixture, expected = std::move(expected),
                                 expected_results = std::move(expected_results)](
                                    const contracts::IVirtualMachineSession& session)
                                    -> std::optional<std::string> {
            auto mismatches = pcode_snapshot_detail::compare_snapshot(session, *shared_fixture, expected,
                                                                       expected_results);
            if (mismatches.empty())
                return std::nullopt;
            std::string summary = std::to_string(mismatches.size()) + " snapshot expectation(s) differ";
            summary += ": " + mismatches.front();
            return summary;
        };
        const auto image = context_.binary_path.filename().string();
        constexpr std::uint64_t image_mapping_size = 8U * 1024U * 1024U;
        const debugger::Module image_module{
            image, context_.binary_path.string(),
            core::Address{core::AddressSpaceId{"ram"}, context_.preferred_image_base},
            image_mapping_size, false};
        static std::atomic_uint64_t next_identity{1U};
        auto live = emulator::wrap_live_debug_session(
            debugger::SessionId{next_identity.fetch_add(1U, std::memory_order_relaxed)}, std::move(*vm), image, std::move(observations),
            std::move(completion_check), image_module);
        const auto adopted = context_.debugger_registry->adopt_live_session(std::move(live));
        span.result("started");
        return adopted;
    }

private:
    /// Request-scoped project facts remain valid until each synchronous runner finishes or creates a self-contained VM.
    PcodeSnapshotRpcContext context_;
};

} // namespace recode::runtime::rpc::service
