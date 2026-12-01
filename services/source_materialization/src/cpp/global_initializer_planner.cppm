// Module purpose: Turns one bounded global byte snapshot and its current type graph into a C++ initializer.
// Runtime resolves addresses and owns project I/O; this module performs deterministic, database-free lowering.
export module recode.services.source_materialization.global_initializer_planner;

import recode.core;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Plans one global's static initializer from its current declared type and mapped bytes.
class GlobalInitializerPlanner final {
public:
    /// Formats one bounded, NUL-terminated byte sequence as an exact C++ narrow string literal.
    /// Printable ASCII is emitted directly for readability; quotes, backslashes, and other bytes use escapes.
    [[nodiscard]] static std::optional<std::string>
    render_terminated_c_string_literal(std::span<const std::uint8_t> bytes) {
        if (bytes.empty() || bytes.back() != 0U)
            return std::nullopt;
        std::string literal{"\""};
        literal.reserve(2U + (bytes.size() - 1U) * 4U);
        for (std::size_t index{}; index + 1U < bytes.size(); ++index) {
            const auto byte = bytes[index];
            if (byte >= 0x20U && byte <= 0x7eU) {
                if (byte == static_cast<std::uint8_t>('"') || byte == static_cast<std::uint8_t>('\\'))
                    literal.push_back('\\');
                literal.push_back(static_cast<char>(byte));
                continue;
            }
            literal.push_back('\\');
            literal.push_back(static_cast<char>('0' + ((byte >> 6U) & 0x07U)));
            literal.push_back(static_cast<char>('0' + ((byte >> 3U) & 0x07U)));
            literal.push_back(static_cast<char>('0' + (byte & 0x07U)));
        }
        literal.push_back('"');
        return literal;
    }

    /// Infers a bounded storage width when an imported type omits its size (notably Ghidra void pointers).
    /// The target pointer width is used only for pointer descriptors; arrays and aggregates derive widths from their
    /// current element/field layout. Unknown, recursive by-value, or unbounded flexible layouts remain unresolved.
    [[nodiscard]] static std::optional<std::size_t> infer_storage_extent(
        std::string_view root_type_id, std::span<const core::DataTypeDescriptor> types,
        std::uint32_t target_pointer_size, std::size_t maximum_extent = 4U * 1024U * 1024U) {
        constexpr std::size_t maximum_nodes{65536U};
        constexpr std::size_t maximum_depth{64U};
        std::unordered_map<std::string_view, const core::DataTypeDescriptor*> by_id;
        by_id.reserve(types.size());
        for (const auto& type : types)
            by_id.emplace(type.id, std::addressof(type));
        std::unordered_set<std::string_view> active;
        std::size_t visited{};
        const auto infer = [&](auto&& self, std::string_view type_id) -> std::optional<std::size_t> {
            if (++visited > maximum_nodes || active.size() >= maximum_depth)
                return std::nullopt;
            const auto found = by_id.find(type_id);
            if (found == by_id.end())
                return std::nullopt;
            const auto& type = *found->second;
            if (type.size != 0U)
                return type.size <= maximum_extent ? std::optional<std::size_t>{type.size} : std::nullopt;
            if (type.kind == core::DataTypeKind::pointer)
                return target_pointer_size != 0U && target_pointer_size <= maximum_extent
                           ? std::optional<std::size_t>{target_pointer_size}
                           : std::nullopt;
            if (!active.emplace(type.id).second)
                return std::nullopt;
            struct Guard final {
                std::unordered_set<std::string_view>& active;
                std::string_view id;
                ~Guard() { active.erase(id); }
            } guard{active, type.id};
            if (type.kind == core::DataTypeKind::typedef_type)
                return self(self, type.element_type);
            if (type.kind == core::DataTypeKind::array) {
                if (type.element_count == 0U)
                    return std::nullopt;
                const auto stride = self(self, type.element_type);
                if (!stride || *stride == 0U || type.element_count > maximum_extent / *stride)
                    return std::nullopt;
                return static_cast<std::size_t>(type.element_count) * *stride;
            }
            if (type.kind != core::DataTypeKind::structure && type.kind != core::DataTypeKind::union_type)
                return std::nullopt;
            std::size_t extent{};
            for (const auto& field : type.fields) {
                const auto field_extent = field.length != 0U ? std::optional<std::size_t>{field.length}
                                                              : self(self, field.type_id);
                if (!field_extent)
                    continue;
                const auto offset = type.kind == core::DataTypeKind::union_type ? 0U
                                                                                 : static_cast<std::size_t>(field.offset);
                if (offset > maximum_extent || *field_extent > maximum_extent - offset)
                    return std::nullopt;
                extent = std::max(extent, offset + *field_extent);
            }
            return extent == 0U ? std::nullopt : std::optional<std::size_t>{extent};
        };
        return infer(infer, root_type_id);
    }

    /// Finds pointer-typed storage locations by walking one global's current by-value type layout.
    /// Pointer pointees are not traversed, so recursive linked structures terminate at the pointer field.
    [[nodiscard]] static std::vector<core::SourceMaterializationPointerSlot> collect_pointer_slots(
        std::string_view root_type_id, std::size_t object_extent,
        std::span<const core::DataTypeDescriptor> types, std::uint32_t target_pointer_size,
        std::size_t maximum_slots = 65536U) {
        std::unordered_map<std::string_view, const core::DataTypeDescriptor*> by_id;
        by_id.reserve(types.size());
        for (const auto& type : types)
            by_id.emplace(type.id, std::addressof(type));
        std::vector<core::SourceMaterializationPointerSlot> slots;
        slots.reserve(std::min(maximum_slots, object_extent / std::max<std::uint32_t>(1U, target_pointer_size)));
        std::unordered_set<std::string_view> active;
        std::size_t visited{};
        const auto visit = [&](auto&& self, std::string_view type_id, std::size_t offset,
                               std::size_t extent) -> void {
            if (++visited > 65536U || active.size() > 64U)
                return;
            const auto found = by_id.find(type_id);
            if (found == by_id.end())
                return;
            const auto& type = *found->second;
            if (type.kind == core::DataTypeKind::pointer) {
                if (offset <= std::numeric_limits<std::uint32_t>::max() && slots.size() < maximum_slots)
                    slots.push_back({static_cast<std::uint32_t>(offset), type.id,
                                     type.size == 0U ? target_pointer_size : type.size});
                return;
            }
            if (type.kind == core::DataTypeKind::typedef_type) {
                self(self, type.element_type, offset,
                     type.size == 0U ? extent : std::min(extent, static_cast<std::size_t>(type.size)));
                return;
            }
            if (type.kind != core::DataTypeKind::array && type.kind != core::DataTypeKind::structure &&
                type.kind != core::DataTypeKind::union_type)
                return;
            if (!active.emplace(type.id).second)
                return;
            struct Guard final {
                std::unordered_set<std::string_view>& active;
                std::string_view id;
                ~Guard() { active.erase(id); }
            } guard{active, type.id};
            if (type.kind == core::DataTypeKind::array) {
                const auto element = by_id.find(type.element_type);
                if (element == by_id.end())
                    return;
                const auto inferred_stride = infer_storage_extent(element->second->id, types, target_pointer_size);
                const auto stride = inferred_stride.value_or(0U);
                if (stride == 0U)
                    return;
                const auto storage = type.size != 0U ? static_cast<std::size_t>(type.size) : extent;
                const auto count = type.element_count != 0U ? type.element_count : storage / stride;
                if (count > storage / stride)
                    return;
                for (std::size_t index{}; index < count && slots.size() < maximum_slots; ++index)
                    self(self, type.element_type, offset + index * stride, stride);
                return;
            }
            for (const auto& field : type.fields) {
                const auto field_type = by_id.find(field.type_id);
                if (field_type == by_id.end())
                    continue;
                const auto inferred_field_extent = infer_storage_extent(field_type->second->id, types,
                                                                        target_pointer_size);
                const auto field_extent = field.length != 0U ? field.length : inferred_field_extent.value_or(0U);
                if (field_extent == 0U || field.offset > extent || field_extent > extent - field.offset)
                    continue;
                self(self, field.type_id, offset + field.offset, field_extent);
                if (slots.size() >= maximum_slots)
                    return;
            }
        };
        visit(visit, root_type_id, 0U, object_extent);
        std::ranges::sort(slots, {}, &core::SourceMaterializationPointerSlot::offset);
        slots.erase(std::unique(slots.begin(), slots.end(), [](const auto& left, const auto& right) {
                        return left.offset == right.offset && left.pointer_type_id == right.pointer_type_id;
                    }),
                    slots.end());
        return slots;
    }

    /// Builds a bounded initializer expression and records unresolved or inconsistent source facts.
    /// @param global Global identity, address, extent, and current canonical type.
    /// @param snapshot Exact mapped bytes and pointer-resolution facts for this global.
    /// @param types Type closure captured for the containing generated file.
    /// @param source_type_spelling Resolves one type identity to its current emitted C++ spelling.
    /// @return A compile-oriented plan whose `complete` flag is false whenever evidence was insufficient.
    [[nodiscard]] static core::SourceMaterializationGlobalInitializerPlan plan(
        const core::GeneratedGlobalSymbol& global, const core::SourceMaterializationGlobalInitializer& snapshot,
        std::span<const core::DataTypeDescriptor> types,
        const std::function<std::string(std::string_view)>& source_type_spelling) {
        constexpr std::size_t maximum_initializer_bytes{4U * 1024U * 1024U};
        constexpr std::size_t maximum_type_nodes{65536U};
        constexpr std::size_t maximum_recursion_depth{64U};
        constexpr std::size_t maximum_expression_bytes{4U * 1024U * 1024U};

        core::SourceMaterializationGlobalInitializerPlan output;
        output.global_id = global.id;
        output.expression = "{}";
        output.complete = true;
        output.diagnostics = snapshot.diagnostics;
        for (const auto& unresolved : snapshot.unresolved_pointer_targets)
            if (!unresolved.comment.empty())
                output.comments.push_back(unresolved.comment);
        if (snapshot.global_id != global.id) {
            add_diagnostic(output, "Initializer snapshot identity does not match global " + global.id);
            return output;
        }
        const auto inferred_extent = infer_storage_extent(global.type_id, types, snapshot.pointer_size,
                                                           maximum_initializer_bytes);
        const auto storage_extent = global.size != 0U ? std::optional<std::size_t>{global.size} : inferred_extent;
        if ((storage_extent && *storage_extent > maximum_initializer_bytes) ||
            snapshot.bytes.size() > maximum_initializer_bytes) {
            add_diagnostic(output, "Global " + global.id + " exceeds the 4 MiB initializer planning bound");
            return output;
        }
        if (snapshot.zero_fill) {
            output.expression = "{}";
            return output;
        }
        if (!storage_extent) {
            add_diagnostic(output, "Global " + global.id +
                                       " has no declared storage extent and its current type layout cannot bound one");
            return output;
        }
        if (!snapshot.bytes_complete || snapshot.bytes.size() < *storage_extent) {
            add_diagnostic(output, "Initialized bytes are missing or short for global " + global.id);
            return output;
        }

        std::unordered_map<std::string_view, const core::DataTypeDescriptor*> types_by_id;
        if (types.size() > maximum_type_nodes) {
            add_diagnostic(output, "Type closure exceeds the 65536-node initializer planning bound");
            return output;
        }
        types_by_id.reserve(types.size());
        for (const auto& type : types)
            types_by_id.emplace(type.id, std::addressof(type));

        std::unordered_map<std::uint32_t, const core::SourceMaterializationPointerTarget*> pointer_targets;
        pointer_targets.reserve(snapshot.pointer_targets.size());
        for (const auto& target : snapshot.pointer_targets) {
            if (!pointer_targets.emplace(target.slot_offset, std::addressof(target)).second)
                add_diagnostic(output, "Conflicting pointer-target evidence at byte offset " +
                                           std::to_string(target.slot_offset) + " in global " + global.id);
        }

        std::set<std::string, std::less<>> declaration_headers;
        std::set<std::pair<core::GeneratedSourceEntityKind, std::string>> dependency_entities;
        std::unordered_set<std::string_view> active_types;
        std::size_t visited_nodes{};

        const auto type_name = [&](std::string_view type_id) {
            const auto spelling = source_type_spelling ? source_type_spelling(type_id) : std::string{};
            return spelling.empty() ? std::string{"std::uint8_t"} : spelling;
        };
        const auto read_unsigned = [&](std::size_t offset, std::size_t width) -> std::optional<std::uint64_t> {
            if (width == 0U || width > sizeof(std::uint64_t) || offset > snapshot.bytes.size() ||
                width > snapshot.bytes.size() - offset)
                return std::nullopt;
            std::uint64_t value{};
            for (std::size_t index{}; index < width; ++index) {
                const auto source_index = snapshot.byte_order == core::SourceMaterializationByteOrder::little
                                              ? width - index - 1U
                                              : index;
                value = (value << 8U) | snapshot.bytes[offset + source_index];
            }
            return value;
        };
        const auto unsigned_literal = [](std::uint64_t value) {
            std::array<char, 32U> buffer{};
            const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
            return error == std::errc{} ? std::string{buffer.data(), end} : std::string{"0"};
        };
        const auto hexadecimal_literal = [](std::uint64_t value) {
            std::array<char, 32U> buffer{};
            const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16);
            return error == std::errc{} ? std::string{buffer.data(), end} : std::string{"0"};
        };
        const auto byte_storage_initializer = [&](std::size_t offset, std::size_t width) {
            std::string initializer{"{{"};
            for (std::size_t index{}; index < width; ++index) {
                if (index != 0U)
                    initializer += ", ";
                initializer += "::std::byte{0x" + hexadecimal_literal(snapshot.bytes[offset + index]) + "}";
            }
            initializer += "}}";
            return initializer;
        };
        const auto escape_string_literal = [](std::string_view value) {
            std::string escaped;
            escaped.reserve(value.size());
            for (const unsigned char character : value) {
                if (character == '\\' || character == '"')
                    escaped.push_back('\\');
                if (character == '\r' || character == '\n')
                    escaped.push_back(' ');
                else if (character >= 0x20U)
                    escaped.push_back(static_cast<char>(character));
                else
                    escaped.push_back('?');
            }
            return escaped;
        };
        const auto signed_literal = [&unsigned_literal](std::uint64_t bits, std::size_t width) {
            if (width == 0U || width >= sizeof(std::uint64_t)) {
                if ((bits >> 63U) == 0U)
                    return unsigned_literal(bits);
                const auto magnitude = (~bits) + 1U;
                return std::string{"-"} + unsigned_literal(magnitude);
            }
            const auto bit_count = static_cast<unsigned>(width * 8U);
            const auto sign_bit = std::uint64_t{1U} << (bit_count - 1U);
            const auto mask = (std::uint64_t{1U} << bit_count) - 1U;
            bits &= mask;
            if ((bits & sign_bit) == 0U)
                return unsigned_literal(bits);
            return std::string{"-"} + unsigned_literal(((~bits) & mask) + 1U);
        };
        const auto float_literal = [&](std::uint64_t bits, std::size_t width) {
            if (width == sizeof(float)) {
                const auto narrow = static_cast<std::uint32_t>(bits);
                const auto value = std::bit_cast<float>(narrow);
                if (!std::isfinite(value)) {
                    std::array<char, 16U> digits{};
                    const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), narrow, 16);
                    const auto hex = error == std::errc{} ? std::string{digits.data(), end} : std::string{"0"};
                    return "std::bit_cast<float>(std::uint32_t{0x" + hex + "U})";
                }
                std::array<char, 64U> buffer{};
                const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value,
                                                        std::chars_format::general,
                                                        std::numeric_limits<float>::max_digits10);
                std::string text = error == std::errc{} ? std::string{buffer.data(), end} : std::string{"0.0"};
                if (text.find_first_of(".eE") == std::string::npos)
                    text += ".0";
                text += 'f';
                return text;
            }
            if (width == sizeof(double)) {
                const auto value = std::bit_cast<double>(bits);
                if (!std::isfinite(value)) {
                    std::array<char, 32U> digits{};
                    const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), bits, 16);
                    const auto hex = error == std::errc{} ? std::string{digits.data(), end} : std::string{"0"};
                    return "std::bit_cast<double>(std::uint64_t{0x" + hex + "ULL})";
                }
                std::array<char, 96U> buffer{};
                const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value,
                                                        std::chars_format::general,
                                                        std::numeric_limits<double>::max_digits10);
                std::string text = error == std::errc{} ? std::string{buffer.data(), end} : std::string{"0.0"};
                if (text.find_first_of(".eE") == std::string::npos)
                    text += ".0";
                return text;
            }
            return std::string{"0.0"};
        };

        const auto scalar = [&](const core::DataTypeDescriptor& type, std::uint64_t bits,
                                std::size_t width) -> std::string {
            const auto spelling = type_name(type.id);
            if (type.kind == core::DataTypeKind::boolean)
                return bits == 0U ? "false" : "true";
            if (type.kind == core::DataTypeKind::floating_point)
                return float_literal(bits, width);
            const auto value = type.signed_value ? signed_literal(bits, width) : unsigned_literal(bits);
            return "static_cast<" + spelling + ">(" + value + ")";
        };

        std::function<std::optional<std::string>(std::string_view, std::size_t, std::size_t)> lower;
        lower = [&](std::string_view type_id, std::size_t offset,
                    std::size_t enclosing_extent) -> std::optional<std::string> {
            if (++visited_nodes > maximum_type_nodes || active_types.size() > maximum_recursion_depth) {
                add_diagnostic(output, "Initializer type traversal exceeded its node or recursion bound");
                return std::nullopt;
            }
            const auto found = types_by_id.find(type_id);
            if (found == types_by_id.end()) {
                add_diagnostic(output, "Type " + std::string{type_id} + " is missing from the global type closure");
                return std::nullopt;
            }
            const auto& type = *found->second;
            if (!active_types.emplace(type.id).second && type.kind != core::DataTypeKind::pointer) {
                add_diagnostic(output, "Recursive by-value type cycle at " + type.id);
                return std::nullopt;
            }
            struct ActiveTypeGuard final {
                std::unordered_set<std::string_view>& active;
                std::string_view id;
                ~ActiveTypeGuard() { active.erase(id); }
            } active_guard{active_types, type.id};

            const auto storage_size = [&](const core::DataTypeDescriptor& candidate) -> std::size_t {
                if (candidate.kind == core::DataTypeKind::pointer && candidate.size == 0U)
                    return snapshot.pointer_size;
                if (candidate.kind == core::DataTypeKind::array && candidate.size == 0U &&
                    candidate.element_count == 0U) {
                    const auto element = types_by_id.find(candidate.element_type);
                    if (element == types_by_id.end())
                        return 0U;
                    return enclosing_extent;
                }
                if (candidate.size != 0U)
                    return candidate.size;
                return infer_storage_extent(candidate.id, types, snapshot.pointer_size).value_or(0U);
            };
            const auto width = storage_size(type);
            if (width == 0U || offset > snapshot.bytes.size() || width > snapshot.bytes.size() - offset ||
                width > enclosing_extent) {
                add_diagnostic(output, "Type " + type.id + " exceeds the available bytes at offset " +
                                           std::to_string(offset) + " in global " + global.id);
                return std::nullopt;
            }

            const auto value_is_zero = [&] {
                return std::ranges::all_of(std::span<const std::uint8_t>{snapshot.bytes}.subspan(offset, width),
                                           [](std::uint8_t value) { return value == 0U; });
            };
            if (type.kind != core::DataTypeKind::pointer && value_is_zero())
                return std::string{"{}"};

            switch (type.kind) {
            case core::DataTypeKind::typedef_type:
                if (type.element_type.empty()) {
                    add_diagnostic(output, "Typedef " + type.id + " has no underlying type");
                    return std::nullopt;
                }
                return lower(type.element_type, offset, std::min(enclosing_extent, width));
            case core::DataTypeKind::boolean:
            case core::DataTypeKind::signed_integer:
            case core::DataTypeKind::unsigned_integer:
            case core::DataTypeKind::enumeration: {
                if (width > sizeof(std::uint64_t)) {
                    add_diagnostic(output, "Integer type " + type.id + " is wider than 64 bits");
                    return std::nullopt;
                }
                const auto bits = read_unsigned(offset, width);
                if (!bits) {
                    add_diagnostic(output, "Unable to read scalar bytes for type " + type.id);
                    return std::nullopt;
                }
                return scalar(type, *bits, width);
            }
            case core::DataTypeKind::floating_point: {
                if (width != sizeof(float) && width != sizeof(double)) {
                    add_diagnostic(output, "Floating-point type " + type.id + " has unsupported width " +
                                               std::to_string(width));
                    return std::nullopt;
                }
                const auto bits = read_unsigned(offset, width);
                if (!bits)
                    return std::nullopt;
                return float_literal(*bits, width);
            }
            case core::DataTypeKind::pointer: {
                const auto pointer_width = width;
                if (pointer_width > sizeof(std::uint64_t)) {
                    add_diagnostic(output, "Pointer type " + type.id + " is wider than 64 bits");
                    return std::nullopt;
                }
                const bool non_native_pointer_width = pointer_width != snapshot.pointer_size;
                const auto raw_value = read_unsigned(offset, pointer_width);
                if (!raw_value)
                    return std::nullopt;
                const auto target = offset <= std::numeric_limits<std::uint32_t>::max()
                                        ? pointer_targets.find(static_cast<std::uint32_t>(offset))
                                        : pointer_targets.end();
                // A non-native-width pointer can still be a proven image-relative reference (for example, a
                // 32-bit RVA stored in an x64 PE). Preserve its symbolic target when reference evidence validates
                // the encoded bytes; otherwise keep the raw-width initializer below.
                if (non_native_pointer_width && target == pointer_targets.end()) {
                    if (pointer_width == 1U || pointer_width == 2U || pointer_width == 4U || pointer_width == 8U)
                        return "static_cast<" + type_name(type.id) + ">(" + unsigned_literal(*raw_value) + ")";
                    return byte_storage_initializer(offset, pointer_width);
                }
                if (offset > std::numeric_limits<std::uint32_t>::max()) {
                    add_diagnostic(output, "Pointer slot offset exceeds the reference index width");
                    return std::nullopt;
                }
                if (*raw_value == 0U) {
                    if (target != pointer_targets.end())
                        add_diagnostic(output, "Pointer bytes are null but reference evidence names a target at offset " +
                                                   std::to_string(offset));
                    return std::string{"nullptr"};
                }
                if (target == pointer_targets.end()) {
                    add_diagnostic(output, "Non-null pointer at offset " + std::to_string(offset) +
                                               " in global " + global.id + " has no resolved project target");
                    const auto spelling = type_name(type.id);
                    return "reinterpret_cast<" + spelling + ">(std::uintptr_t{0x" +
                           hexadecimal_literal(*raw_value) + "ULL})";
                }
                const auto& resolved = *target->second;
                const bool same_space = resolved.target_space == global.space;
                std::optional<std::uint64_t> adjusted_target;
                if (resolved.interior_offset >= 0) {
                    const auto addend = static_cast<std::uint64_t>(resolved.interior_offset);
                    if (addend <= std::numeric_limits<std::uint64_t>::max() - resolved.target_address)
                        adjusted_target = resolved.target_address + addend;
                } else {
                    const auto magnitude = static_cast<std::uint64_t>(-(resolved.interior_offset + 1)) + 1U;
                    if (magnitude <= resolved.target_address)
                        adjusted_target = resolved.target_address - magnitude;
                }
                const bool matches_image_relative_target =
                    resolved.image_relative_base && adjusted_target && *adjusted_target >= *resolved.image_relative_base &&
                    *raw_value == *adjusted_target - *resolved.image_relative_base;
                if (!resolved.target_is_imported_function && same_space && (!adjusted_target ||
                                   (*raw_value != *adjusted_target && !matches_image_relative_target))) {
                    add_diagnostic(output, "Pointer bytes and reference destination disagree at offset " +
                                               std::to_string(offset) + " in global " + global.id);
                    return "reinterpret_cast<" + type_name(type.id) + ">(std::uintptr_t{0x" +
                           hexadecimal_literal(*raw_value) + "ULL})";
                }
                if (!resolved.type_compatible)
                    add_diagnostic(output, "Pointer target " + resolved.target_id +
                                               " is not proven compatible with type " + type.id);
                if (!resolved.declaration_header_path.empty())
                    declaration_headers.emplace(resolved.declaration_header_path);
                if (!resolved.target_id.empty())
                    dependency_entities.emplace(resolved.target_kind, resolved.target_id);
                // Narrow image-relative pointer encodings may be rendered as integral aliases (for example, PE
                // BaseClassDescriptor_32), rather than native C++ pointer declarators. In that case preserve the
                // encoded RVA as an integer so the generated definition remains valid C++. Keep the existing
                // byte-storage behavior for actual pointer declarators, whose representation is not a native
                // pointer on this target.
                const auto spelling = type_name(type.id);
                const bool is_pointer_declarator = spelling.find('*') != std::string::npos;
                if (non_native_pointer_width && !is_pointer_declarator) {
                    if (pointer_width == 1U || pointer_width == 2U || pointer_width == 4U ||
                        pointer_width == 8U)
                        return "static_cast<" + spelling + ">(" + unsigned_literal(*raw_value) + ")";
                    return byte_storage_initializer(offset, pointer_width);
                }
                if (non_native_pointer_width)
                    return byte_storage_initializer(offset, pointer_width);
                const auto expression = resolved.target_expression.starts_with("::")
                                            ? resolved.target_expression
                                            : "::" + resolved.target_expression;
                std::string pointer_expression;
                if (resolved.target_kind == core::GeneratedSourceEntityKind::function) {
                    const auto pointee = types_by_id.find(type.element_type);
                    const bool is_typed_function_pointer = pointee != types_by_id.end() &&
                                                           pointee->second->kind ==
                                                               core::DataTypeKind::function_definition;
                    pointer_expression = "&" + expression;
                    if (!is_typed_function_pointer || resolved.interior_offset != 0 || !resolved.type_compatible) {
                        if (!resolved.target_function_signature_type.empty() && resolved.interior_offset == 0) {
                            const auto selected_overload = "static_cast<" +
                                                           resolved.target_function_signature_type + ">(" +
                                                           pointer_expression + ")";
                            pointer_expression = "reinterpret_cast<" + spelling + ">(" + selected_overload + ")";
                        } else {
                            pointer_expression = "reinterpret_cast<" + spelling + ">(" + pointer_expression + ")";
                        }
                    }
                } else if (resolved.target_is_string_storage) {
                    const auto object_expression = resolved.target_pointer_to_array ? "&" + expression : expression;
                    const auto byte_pointer = "reinterpret_cast<const std::uint8_t*>(" + object_expression + ")";
                    const auto adjusted_pointer = resolved.interior_offset == 0
                                                      ? byte_pointer
                                                      : byte_pointer + " + " +
                                                            std::to_string(resolved.interior_offset);
                    const auto mutable_address = "const_cast<void*>(static_cast<const void*>(" +
                                                 adjusted_pointer + "))";
                    pointer_expression = "reinterpret_cast<" + spelling + ">(" + mutable_address + ")";
                } else if (resolved.target_is_array) {
                    const auto object_expression = resolved.target_pointer_to_array ? "&" + expression : expression;
                    const auto byte_pointer = "reinterpret_cast<const std::uint8_t*>(" + object_expression + ")";
                    const auto mutable_byte_pointer = "const_cast<std::uint8_t*>(" + byte_pointer + ")";
                    if (resolved.interior_offset == 0) {
                        pointer_expression = "reinterpret_cast<" + spelling + ">(" + mutable_byte_pointer + ")";
                    } else {
                        pointer_expression = "reinterpret_cast<" + spelling + ">(const_cast<std::uint8_t*>(" +
                                            byte_pointer + " + " + std::to_string(resolved.interior_offset) + "))";
                    }
                } else if (resolved.interior_offset == 0) {
                    pointer_expression = "static_cast<" + spelling + ">(&" + expression + ")";
                } else {
                    const auto byte_pointer = "reinterpret_cast<std::uint8_t*>(&" + expression + ")";
                    pointer_expression = "reinterpret_cast<" + spelling + ">(" + byte_pointer + " + " +
                                        std::to_string(resolved.interior_offset) + ")";
                }
                return pointer_expression;
            }
            case core::DataTypeKind::array: {
                const auto element = types_by_id.find(type.element_type);
                if (element == types_by_id.end()) {
                    add_diagnostic(output, "Array " + type.id + " has no element descriptor");
                    return std::nullopt;
                }
                const auto stride = storage_size(*element->second);
                if (stride == 0U) {
                    add_diagnostic(output, "Array " + type.id + " has an unknown element stride");
                    return std::nullopt;
                }
                const auto count = type.element_count != 0U ? type.element_count : width / stride;
                if (count == 0U || count > width / stride) {
                    add_diagnostic(output, "Array " + type.id + " element count exceeds its global extent");
                    return std::nullopt;
                }
                std::string expression{"{"};
                for (std::size_t index{}; index < count; ++index) {
                    if (index != 0U)
                        expression += ", ";
                    const auto element_expression = lower(type.element_type, offset + index * stride, stride);
                    if (!element_expression)
                        return std::nullopt;
                    expression += *element_expression;
                }
                expression += '}';
                return expression;
            }
            case core::DataTypeKind::structure: {
                if (type.fields.empty()) {
                    add_diagnostic(output, "Nonzero structure " + type.id + " has no recovered fields");
                    return std::nullopt;
                }
                auto fields = type.fields;
                std::ranges::stable_sort(fields, [](const auto& left, const auto& right) {
                    return left.offset < right.offset ||
                           (left.offset == right.offset && left.ordinal < right.ordinal);
                });
                std::vector<std::pair<std::size_t, std::size_t>> intervals;
                intervals.reserve(fields.size());
                for (const auto& field : fields) {
                    const auto field_type = types_by_id.find(field.type_id);
                    if (field_type == types_by_id.end()) {
                        add_diagnostic(output, "Structure field " + field.id + " has no type descriptor");
                        return std::nullopt;
                    }
                    const auto field_width = field.length != 0U ? field.length : storage_size(*field_type->second);
                    if (field_width == 0U || field.offset > width || field_width > width - field.offset) {
                        add_diagnostic(output, "Structure field " + field.id + " exceeds the recovered layout");
                        return std::nullopt;
                    }
                    const auto begin = static_cast<std::size_t>(field.offset);
                    const auto end = begin + field_width;
                    if (std::ranges::any_of(intervals, [&](const auto& prior) {
                            return begin < prior.second && prior.first < end;
                        })) {
                        add_diagnostic(output, "Overlapping fields in " + type.id +
                                                   " require an active union member which is not available");
                        return std::nullopt;
                    }
                    intervals.emplace_back(begin, end);
                }
                std::string expression{"{"};
                bool first{true};
                std::size_t initialized_extent{};
                for (const auto& field : fields) {
                    const auto field_type = types_by_id.find(field.type_id);
                    const auto field_width = field.length != 0U ? field.length : storage_size(*field_type->second);
                    // Generated aggregate types contain explicit byte-array members for recovered layout gaps.
                    // Include one value-initialized clause for each gap so following source fields keep their
                    // declared positions, including nested structures and arrays of padded structures.
                    if (field.offset > initialized_extent) {
                        if (!first)
                            expression += ", ";
                        expression += "{}";
                        first = false;
                    }
                    std::optional<std::string> field_expression;
                    if (field.bit_size != 0U) {
                        const auto storage_width = std::min<std::size_t>(field_width, sizeof(std::uint64_t));
                        const auto bits = read_unsigned(offset + field.offset, storage_width);
                        if (!bits || field.bit_size > 64U || field.bit_offset >= 64U ||
                            field.bit_size + field.bit_offset > storage_width * 8U) {
                            add_diagnostic(output, "Bit-field " + field.id + " cannot be decoded safely");
                            return std::nullopt;
                        }
                        const auto mask = field.bit_size == 64U ? std::numeric_limits<std::uint64_t>::max()
                                                                : ((std::uint64_t{1U} << field.bit_size) - 1U);
                        const auto field_value = (*bits >> field.bit_offset) & mask;
                        field_expression = scalar(*field_type->second, field_value, storage_width);
                    } else {
                        field_expression = lower(field.type_id, offset + field.offset, field_width);
                    }
                    if (!field_expression)
                        return std::nullopt;
                    if (!first)
                        expression += ", ";
                    first = false;
                    expression += *field_expression;
                    initialized_extent = std::max<std::size_t>(
                        initialized_extent, static_cast<std::size_t>(field.offset) + field_width);
                }
                expression += '}';
                return expression;
            }
            case core::DataTypeKind::union_type:
                add_diagnostic(output, "Nonzero union " + type.id + " has no proven active member");
                return std::nullopt;
            case core::DataTypeKind::void_type:
            case core::DataTypeKind::function_definition:
            case core::DataTypeKind::unknown:
                add_diagnostic(output, "Type " + type.id + " cannot be used to initialize an object");
                return std::nullopt;
            }
            add_diagnostic(output, "Unhandled type kind for " + type.id);
            return std::nullopt;
        };

        const auto expression = lower(global.type_id, 0U, *storage_extent);
        if (expression)
            output.expression = *expression;
        else
            output.expression = "{}";
        output.declaration_header_paths.assign(declaration_headers.begin(), declaration_headers.end());
        for (const auto& [kind, id] : dependency_entities) {
            output.dependency_entity_ids.push_back(id);
            output.dependency_members.push_back(
                {kind, id, core::GeneratedSourceEntityRole::declaration});
        }
        if (output.diagnostics.size() > 128U)
            output.diagnostics.resize(128U);
        output.complete = output.complete && output.diagnostics.empty();
        if (output.expression.size() > maximum_expression_bytes) {
            output.expression = "{}";
            add_diagnostic(output, "Global initializer expression exceeded its 4 MiB output bound");
        }
        return output;
    }

private:
    static void add_diagnostic(core::SourceMaterializationGlobalInitializerPlan& output, std::string diagnostic) {
        output.complete = false;
        constexpr std::size_t maximum_diagnostics{128U};
        if (output.diagnostics.size() < maximum_diagnostics)
            output.diagnostics.push_back(std::move(diagnostic));
    }
};

} // namespace recode::services::source_materialization
