// Module purpose: This module provides native implementations of Ghidra DynamicDataType layouts used by GZF imports.
// It owns byte parsing and provider registration so RPC composition depends only on the core domain contract.
export module recode.services.migrators.ghidra.gzf.dynamic_data_types;

import recode.core.dynamic_data_type;
import recode.core.data_type;
import std;

namespace recode::services::migrators::ghidra::gzf {
namespace core = recode::core;
namespace {

using core::DynamicDataTypeComponent;
using core::DynamicDataTypeContext;
using core::DynamicDataTypeLayout;

/// Reads one little-endian word without allowing a truncated resource to escape its sample.
/// @param bytes Bounded input sample.
/// @param offset Byte offset of the requested two-byte value.
/// @return The decoded word, or no value when fewer than two bytes remain.
[[nodiscard]] std::optional<std::uint16_t> read_u16(std::span<const std::uint8_t> bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 2U)
        return std::nullopt;
    return static_cast<std::uint16_t>(bytes[offset]) |
           (static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
}

/// Reads one little-endian double word for PE resource formats.
/// @param bytes Bounded input sample.
/// @param offset Byte offset of the requested four-byte value.
/// @return The decoded value, or no value when fewer than four bytes remain.
[[nodiscard]] std::optional<std::uint32_t> read_u32(std::span<const std::uint8_t> bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4U)
        return std::nullopt;
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
           (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
           (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
}

/// Reads a double word using the source Program's byte order.
/// @param bytes Bounded input sample.
/// @param offset Byte offset of the requested four-byte value.
/// @param big_endian True for big-endian source values, false for little-endian values.
/// @return The decoded value, or no value when fewer than four bytes remain.
[[nodiscard]] std::optional<std::uint32_t> read_u32(
    std::span<const std::uint8_t> bytes, std::size_t offset, bool big_endian) {
    if (offset > bytes.size() || bytes.size() - offset < 4U)
        return std::nullopt;
    std::uint32_t value{};
    for (std::size_t index{}; index < 4U; ++index) {
        const auto source_index = big_endian ? index : 3U - index;
        value = (value << 8U) | bytes[offset + source_index];
    }
    return value;
}

/// Converts a decoded unsigned value to the stable decimal spelling used in Listing fields.
/// @param value Numeric value to display.
/// @return Base-ten text without locale-sensitive formatting.
[[nodiscard]] std::string decimal(std::uint64_t value) { return std::to_string(value); }

/// Creates one domain component while taking ownership of its identity and display strings.
/// @param id Stable component identity unique within the resolved instance.
/// @param name User-visible field name.
/// @param type_id Referenced canonical type or runtime-only component identity.
/// @param type_name Display spelling for the referenced type.
/// @param offset Parent-relative byte offset.
/// @param length Component byte extent, including zero-length tail fields.
/// @param value Optional already-decoded semantic value.
/// @param bit_offset Least-significant-bit offset for a packed field.
/// @param bit_size Width in bits, or zero for an ordinary component.
/// @return The component value to append to a provider layout.
[[nodiscard]] DynamicDataTypeComponent component(std::string id, std::string name, std::string type_id,
                                                 std::string type_name, std::uint32_t offset,
                                                 std::uint32_t length, std::string value = {},
                                                 std::uint32_t bit_offset = 0U, std::uint32_t bit_size = 0U) {
    return DynamicDataTypeComponent{
        .id = std::move(id), .name = std::move(name), .type_id = std::move(type_id),
        .type_name = std::move(type_name), .offset = offset, .length = length,
        .bit_offset = bit_offset, .bit_size = bit_size, .display_value = std::move(value),
    };
}

/// Claims one node from a provider's shared output budget.
/// @param remaining_nodes Mutable count of nodes the caller may still emit.
/// @param truncated Receives true when the node cannot fit in the response.
/// @return True when one node was reserved.
[[nodiscard]] bool reserve_node(std::size_t& remaining_nodes, bool& truncated) {
    if (remaining_nodes == 0U) {
        truncated = true;
        return false;
    }
    --remaining_nodes;
    return true;
}

/// Appends a component only after claiming its node from the shared budget.
/// @param target Sibling vector that owns the appended component.
/// @param value Fully constructed component moved into `target` on success.
/// @param remaining_nodes Shared response nodes still available.
/// @param truncated Receives true when the response budget is exhausted.
/// @return True when the component was appended.
bool append(std::vector<DynamicDataTypeComponent>& target, DynamicDataTypeComponent value,
            std::size_t& remaining_nodes, bool& truncated) {
    if (!reserve_node(remaining_nodes, truncated))
        return false;
    target.push_back(std::move(value));
    return true;
}

/// Finds a bounded UTF-16 NUL terminator used by Win32 resource strings.
/// @param bytes Bounded resource sample.
/// @param offset First byte of the string, which must be word-aligned by its caller.
/// @return String byte length including the terminator, or no value when it is incomplete.
[[nodiscard]] std::optional<std::uint32_t> utf16z_length(
    std::span<const std::uint8_t> bytes, std::size_t offset) {
    constexpr std::size_t maximum_string_bytes{1024U};
    if (offset > bytes.size())
        return std::nullopt;
    const auto available = std::min(bytes.size() - offset, maximum_string_bytes);
    for (std::size_t cursor{}; cursor + 1U < available; cursor += 2U)
        if (bytes[offset + cursor] == 0U && bytes[offset + cursor + 1U] == 0U)
            return static_cast<std::uint32_t>(cursor + 2U);
    return std::nullopt;
}

/// Produces a zero-padded decimal suffix used to keep Rich product component names ordered.
/// @param index Zero-based record index.
/// @param width Minimum output digit count.
/// @return Decimal index padded with leading zeroes to `width` characters.
[[nodiscard]] std::string ordinal_name(std::size_t index, std::size_t width) {
    auto value = std::to_string(index);
    if (value.size() < width)
        value.insert(0U, width - value.size(), '0');
    return value;
}

/// Native port of Ghidra's PE x64 UNWIND_INFO dynamic component resolver.
class PeX64UnwindInfoDynamicDataType final : public core::DynamicDataType {
public:
    /// Returns the Ghidra class name persisted in this built-in datatype row.
    /// @return Stable source implementation identity used by GZF migration and Listing.
    [[nodiscard]] std::string_view provider_id() const noexcept override {
        return "ghidra.app.util.bin.format.pe.PEx64UnwindInfoDataType";
    }

    /// Bounds the header, all 255 code entries, and the largest chained-function tuple.
    /// @return Maximum bytes required to resolve one PE x64 UNWIND_INFO instance.
    [[nodiscard]] std::size_t maximum_read_size() const noexcept override { return 4U + 255U * 2U + 12U; }

    /// Builds Ghidra's packed UNWIND_INFO fields from a bounded source record.
    /// @param context Instance identity and remaining response node budget.
    /// @param bytes Little-endian record bytes beginning at the UNWIND_INFO header.
    /// @return Complete instance layout, or a diagnostic when a header or selected tail is truncated.
    [[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> get_all_components(
        const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) const override {
        if (context.big_endian)
            return std::unexpected("PE x64 UNWIND_INFO uses little-endian fields");
        if (bytes.size() < 4U)
            return std::unexpected("PE x64 UNWIND_INFO is shorter than its four-byte header");

        const auto code_count = static_cast<std::size_t>(bytes[2U]);
        const auto flags = static_cast<std::uint8_t>((bytes[0U] >> 3U) & 0x1fU);
        const bool has_exception_handler = (flags & 0x01U) != 0U;
        const bool has_unwind_handler = (flags & 0x02U) != 0U;
        const bool has_handler = has_exception_handler || has_unwind_handler;
        const bool has_chain = !has_handler && (flags & 0x04U) != 0U;
        const auto code_bytes = code_count * 2U;
        const auto total_length = 4U + code_bytes + (has_handler ? 4U : has_chain ? 12U : 0U);
        if (total_length > bytes.size())
            return std::unexpected("PE x64 UNWIND_INFO is truncated before its dynamic component list ends");

        DynamicDataTypeLayout layout{
            .display_name = "UNWIND_INFO", .byte_length = static_cast<std::uint32_t>(total_length),
            .alignment = 1U,
        };
        auto remaining_nodes = context.maximum_component_nodes;
        const auto root_id = std::string{context.data_type_id} + ".dynamic.unwind.";
        append(layout.components, component(root_id + "version", "Version", "type.uint1", "byte:3", 0U, 1U,
                                             decimal(bytes[0U] & 0x07U), 0U, 3U),
               remaining_nodes, layout.components_truncated);
        auto flags_value = decimal(flags);
        if (flags == 0U)
            flags_value = "UNW_FLAG_NHANDLER";
        else if (flags == 1U)
            flags_value = "UNW_FLAG_EHANDLER";
        else if (flags == 2U)
            flags_value = "UNW_FLAG_UHANDLER";
        else if (flags == 4U)
            flags_value = "UNW_FLAG_CHAININFO";
        append(layout.components, component(root_id + "flags", "Flags", "type.uint1", "UNW_FLAGS:5", 0U, 1U,
                                             std::move(flags_value), 3U, 5U),
               remaining_nodes, layout.components_truncated);
        append(layout.components,
               component(root_id + "prolog-size", "SizeOfProlog", "type.uint1", "byte", 1U, 1U,
                         decimal(bytes[1U])),
               remaining_nodes, layout.components_truncated);
        append(layout.components,
               component(root_id + "code-count", "CountOfUnwindCodes", "type.uint1", "byte", 2U, 1U,
                         decimal(code_count)),
               remaining_nodes, layout.components_truncated);
        append(layout.components,
               component(root_id + "frame-register", "FrameRegister", "type.uint1", "byte:4", 3U, 1U,
                         decimal(bytes[3U] & 0x0fU), 0U, 4U),
               remaining_nodes, layout.components_truncated);
        append(layout.components,
               component(root_id + "frame-offset", "FrameOffset", "type.uint1", "byte:4", 3U, 1U,
                         decimal((bytes[3U] >> 4U) & 0x0fU), 4U, 4U),
               remaining_nodes, layout.components_truncated);

        if (code_count != 0U && reserve_node(remaining_nodes, layout.components_truncated)) {
            DynamicDataTypeComponent code_array = component(
                root_id + "codes", "UnwindCodes", "ghidra.dynamic.pe.unwind_code_array",
                std::format("UNWIND_CODE[{}]", code_count), 4U, static_cast<std::uint32_t>(code_bytes));
            const auto opcode_name = [](std::uint8_t opcode) {
                static constexpr std::array<std::string_view, 11U> values{
                    "UWOP_PUSH_NONVOL", "UWOP_ALLOC_LARGE", "UWOP_ALLOC_SMALL", "UWOP_SET_FPREG",
                    "UWOP_SAVE_NONVOL", "UWOP_SAVE_NONVOL_FAR", "UWOP_SAVE_XMM", "UWOP_SAVE_XMM_FAR",
                    "UWOP_SAVE_XMM128", "UWOP_SAVE_XMM128_FAR", "UWOP_PUSH_MACHFRAME"};
                return opcode < values.size() ? std::string{values[opcode]} : std::format("0x{:X}", opcode);
            };
            for (std::size_t index{}; index < code_count; ++index) {
                if (!reserve_node(remaining_nodes, code_array.children_truncated))
                    break;
                const auto entry_offset = 4U + index * 2U;
                const auto opcode_and_info = bytes[entry_offset + 1U];
                DynamicDataTypeComponent code = component(
                    root_id + std::format("code-{}", index), "[" + std::to_string(index) + "]",
                    "ghidra.dynamic.pe.unwind_code", "UNWIND_CODE", static_cast<std::uint32_t>(index * 2U),
                    2U);
                append(code.children,
                       component(root_id + std::format("code-{}-prolog", index), "OffsetInProlog",
                                 "type.uint1", "byte", 0U, 1U, decimal(bytes[entry_offset])),
                       remaining_nodes, code.children_truncated);
                append(code.children,
                       component(root_id + std::format("code-{}-opcode", index), "UnwindOpCode",
                                 "type.uint1", "UNWIND_CODE_OPCODE:4", 1U, 1U,
                                 opcode_name(static_cast<std::uint8_t>(opcode_and_info & 0x0fU)), 0U, 4U),
                       remaining_nodes, code.children_truncated);
                append(code.children,
                       component(root_id + std::format("code-{}-opinfo", index), "UnwindOpInfo",
                                 "type.uint1", "byte:4", 1U, 1U,
                                 decimal((opcode_and_info >> 4U) & 0x0fU), 4U, 4U),
                       remaining_nodes, code.children_truncated);
                code_array.children.push_back(std::move(code));
            }
            code_array.children_truncated = code_array.children_truncated || code_array.children.size() < code_count;
            layout.components_truncated = layout.components_truncated || code_array.children_truncated;
            layout.components.push_back(std::move(code_array));
        } else if (code_count != 0U) {
            layout.components_truncated = true;
        }

        auto trailing_offset = 4U + code_bytes;
        if (has_handler) {
            const auto handler = read_u32(bytes, trailing_offset);
            if (!handler)
                return std::unexpected("PE x64 UNWIND_INFO is missing its handler RVA");
            append(layout.components,
                   component(root_id + "exception-handler", "ExceptionHandler", "type.uint4", "IBO32",
                             static_cast<std::uint32_t>(trailing_offset), 4U, std::format("0x{:08X}", *handler)),
                   remaining_nodes, layout.components_truncated);
            trailing_offset += 4U;
            if (has_unwind_handler)
                append(layout.components,
                       component(root_id + "exception-data", "ExceptionData", "ghidra.dynamic.pe.exception_data",
                                 "uint8_t[0]", static_cast<std::uint32_t>(trailing_offset), 0U),
                       remaining_nodes, layout.components_truncated);
        } else if (has_chain) {
            static constexpr std::array<std::string_view, 3U> names{
                "FunctionStartAddress", "FunctionEndAddress", "FunctionUnwindInfoAddress"};
            for (std::size_t index{}; index < names.size(); ++index) {
                const auto offset = trailing_offset + index * 4U;
                const auto value = read_u32(bytes, offset);
                if (!value)
                    return std::unexpected("PE x64 UNWIND_INFO is missing its chained runtime-function tuple");
                append(layout.components,
                       component(root_id + "chain-" + std::to_string(index), std::string{names[index]},
                                 "type.uint4", "IBO32", static_cast<std::uint32_t>(offset), 4U,
                                 std::format("0x{:08X}", *value)),
                       remaining_nodes, layout.components_truncated);
            }
        }
        return layout;
    }
};

/// Native bounded port of Ghidra's Win32 dialog-resource dynamic component resolver.
class DialogResourceDynamicDataType final : public core::DynamicDataType {
public:
    /// Returns the Ghidra class name persisted in this built-in datatype row.
    /// @return Stable source implementation identity used by GZF migration and Listing.
    [[nodiscard]] std::string_view provider_id() const noexcept override {
        return "ghidra.program.model.data.DialogResourceDataType";
    }

    /// Uses the shared resource cap because dialog item count and strings determine the parsed extent.
    /// @return Maximum domain-supported bytes for one dialog template.
    [[nodiscard]] std::size_t maximum_read_size() const noexcept override {
        return core::maximum_dynamic_data_type_read_size;
    }

    /// Builds the nested header, selector, font, and variable item fields of one dialog resource.
    /// @param context Absolute address and response node budget for alignment and nested fields.
    /// @param bytes Bounded little-endian Win32 dialog template bytes.
    /// @return Complete instance layout, or a diagnostic when a variable section is malformed or incomplete.
    [[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> get_all_components(
        const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) const override {
        if (context.big_endian)
            return std::unexpected("Win32 dialog resources use little-endian fields");
        const bool extended = bytes.size() >= 4U && read_u16(bytes, 0U) == 1U && read_u16(bytes, 2U) == 0xffffU;
        const std::size_t template_length = extended ? 26U : 18U;
        if (bytes.size() < template_length)
            return std::unexpected("The dialog resource has an incomplete DLGTEMPLATE header");

        DynamicDataTypeLayout layout{.display_name = "DialogResource", .alignment = 4U};
        auto remaining_nodes = context.maximum_component_nodes;
        const auto id = std::string{context.data_type_id} + ".dynamic.dialog.";
        const auto add_top = [&](std::string suffix, std::string name, std::string type_id,
                                 std::string type_name, std::size_t offset, std::size_t length,
                                 std::string value = {}) {
            return append(layout.components,
                          component(id + std::move(suffix), std::move(name), std::move(type_id),
                                    std::move(type_name), static_cast<std::uint32_t>(offset),
                                    static_cast<std::uint32_t>(length), std::move(value)),
                          remaining_nodes, layout.components_truncated);
        };
        const auto add_nested = [&](DynamicDataTypeComponent& parent, std::string suffix, std::string name,
                                    std::string type_id, std::string type_name, std::uint32_t offset,
                                    std::uint32_t length) {
            return append(parent.children,
                          component(id + std::move(suffix), std::move(name), std::move(type_id),
                                    std::move(type_name), offset, length),
                          remaining_nodes, parent.children_truncated);
        };

        const auto template_id = id + "template";
        DynamicDataTypeComponent header = component(
            template_id, extended ? "Dialog Template Structure (Extended)" : "Dialog Template Structure",
            extended ? "ghidra.dynamic.win32.dlgtemplateex" : "ghidra.dynamic.win32.dlgtemplate",
            extended ? "DLGTEMPLATEEX" : "DLGTEMPLATE", 0U, static_cast<std::uint32_t>(template_length));
        if (reserve_node(remaining_nodes, layout.components_truncated)) {
            std::size_t ordinal{};
            const auto child = [&](std::string name, std::string type_id, std::string type_name,
                                   std::uint32_t offset, std::uint32_t length) {
                return add_nested(header, "template." + std::to_string(ordinal++), std::move(name),
                                  std::move(type_id), std::move(type_name), offset, length);
            };
            if (extended) {
                child("dlgVer", "type.uint2", "word", 0U, 2U);
                child("signature", "type.uint2", "word", 2U, 2U);
                child("helpId", "type.uint4", "dword", 4U, 4U);
                child("exStyle", "type.uint4", "dword", 8U, 4U);
                child("style", "type.uint4", "dword", 12U, 4U);
                child("cDlgItems", "type.uint2", "word", 16U, 2U);
                child("x", "type.int2", "short", 18U, 2U);
                child("y", "type.int2", "short", 20U, 2U);
                child("cx", "type.int2", "short", 22U, 2U);
                child("cy", "type.int2", "short", 24U, 2U);
            } else {
                child("style", "type.uint4", "dword", 0U, 4U);
                child("dwExtendedStyle", "type.uint4", "dword", 4U, 4U);
                child("cdit", "type.uint2", "word", 8U, 2U);
                child("x", "type.int2", "short", 10U, 2U);
                child("y", "type.int2", "short", 12U, 2U);
                child("cx", "type.int2", "short", 14U, 2U);
                child("cy", "type.int2", "short", 16U, 2U);
            }
            header.children_truncated = header.children_truncated || header.children.size() != (extended ? 10U : 7U);
            layout.components.push_back(std::move(header));
        }

        std::size_t cursor = template_length;
        const auto add_selector = [&](std::string suffix, std::string name, bool zero_is_empty,
                                      bool ffff_is_ordinal) -> bool {
            const auto selector = read_u16(bytes, cursor);
            if (!selector)
                return false;
            std::size_t length{};
            std::string type_id;
            std::string type_name;
            std::string display_name = name;
            if (*selector == 0U && zero_is_empty) {
                length = 2U;
                type_id = "ghidra.dynamic.win32.word_array";
                type_name = "word[1]";
            } else if (*selector == 0xffffU && ffff_is_ordinal) {
                if (bytes.size() - cursor < 4U)
                    return false;
                length = 4U;
                type_id = "ghidra.dynamic.win32.word_array";
                type_name = "word[2]";
            } else {
                const auto string_length = utf16z_length(bytes, cursor);
                if (!string_length)
                    return false;
                length = *string_length;
                type_id = "ghidra.dynamic.win32.unicode_string";
                type_name = "Unicode";
            }
            if (!add_top(std::move(suffix), std::move(display_name), std::move(type_id),
                         std::move(type_name), cursor, length))
                layout.components_truncated = true;
            cursor += length;
            return true;
        };
        if (!add_selector("menu", "Dialog Menu", true, true) ||
            !add_selector("class", "Dialog Class", true, true) ||
            !add_selector("title", "Dialog Title", true, false))
            return std::unexpected("The dialog resource has an incomplete menu, class, or title field");

        const auto style_offset = extended ? 12U : 0U;
        const auto style = read_u32(bytes, style_offset);
        const auto item_count = read_u16(bytes, extended ? 16U : 8U);
        if (!style || !item_count)
            return std::unexpected("The dialog resource has an incomplete style or item count");
        if ((*style & 0x40U) != 0U) {
            const auto font_size = read_u16(bytes, cursor);
            if (!font_size)
                return std::unexpected("The dialog resource is missing its font size");
            add_top("font-size", "Dialog Font Size", "type.int2", "short", cursor, 2U, decimal(*font_size));
            cursor += 2U;
            if (extended) {
                const auto weight = read_u16(bytes, cursor);
                if (!weight || bytes.size() - cursor < 4U)
                    return std::unexpected("The extended dialog resource is missing font metadata");
                add_top("font-weight", "Dialog Font Weight", "type.uint2", "word", cursor, 2U, decimal(*weight));
                add_top("font-italic", "Dialog Font Italic", "type.uint1", "byte", cursor + 2U, 1U,
                        decimal(bytes[cursor + 2U]));
                add_top("font-charset", "Dialog Font Charset", "type.uint1", "byte", cursor + 3U, 1U,
                        decimal(bytes[cursor + 3U]));
                cursor += 4U;
            }
            const auto font_length = utf16z_length(bytes, cursor);
            if (!font_length)
                return std::unexpected("The dialog resource has an incomplete font typeface");
            add_top("font-typeface", "Dialog Font Typeface", "ghidra.dynamic.win32.unicode_string", "Unicode",
                    cursor, *font_length);
            cursor += *font_length;
        }

        const auto item_struct_length = extended ? 24U : 18U;
        for (std::size_t item_index{}; item_index < *item_count; ++item_index) {
            if (((context.address_offset % 4U) + (cursor % 4U)) % 4U != 0U) {
                if (bytes.size() - cursor < 2U)
                    return std::unexpected("The dialog resource is truncated before an item alignment word");
                add_top("item-alignment-" + std::to_string(item_index), "Alignment",
                        "ghidra.dynamic.win32.alignment", "Alignment", cursor, 2U);
                cursor += 2U;
            }
            if (cursor > bytes.size() || bytes.size() - cursor < item_struct_length)
                return std::unexpected("The dialog resource has an incomplete DLGITEMTEMPLATE structure");
            const auto item_offset = cursor;
            DynamicDataTypeComponent item = component(
                id + "item-" + std::to_string(item_index), "Dialog Item Structure",
                extended ? "ghidra.dynamic.win32.dlgitemtemplateex" : "ghidra.dynamic.win32.dlgitemtemplate",
                extended ? "DLGITEMTEMPLATEEX" : "DLGITEMTEMPLATE", static_cast<std::uint32_t>(item_offset),
                static_cast<std::uint32_t>(item_struct_length));
            if (reserve_node(remaining_nodes, layout.components_truncated)) {
                const auto add_item_field = [&](std::string name, std::string type_id,
                                                std::string type_name, std::uint32_t offset,
                                                std::uint32_t length) {
                    add_nested(item, "item-" + std::to_string(item_index) + ".field-" +
                                        std::to_string(item.children.size()), std::move(name), std::move(type_id),
                               std::move(type_name), offset, length);
                };
                if (extended) {
                    add_item_field("helpID", "type.uint4", "dword", 0U, 4U);
                    add_item_field("exStyle", "type.uint4", "dword", 4U, 4U);
                    add_item_field("style", "type.uint4", "dword", 8U, 4U);
                    add_item_field("x", "type.int2", "short", 12U, 2U);
                    add_item_field("y", "type.int2", "short", 14U, 2U);
                    add_item_field("cx", "type.int2", "short", 16U, 2U);
                    add_item_field("cy", "type.int2", "short", 18U, 2U);
                    add_item_field("id", "type.uint4", "dword", 20U, 4U);
                } else {
                    add_item_field("style", "type.uint4", "dword", 0U, 4U);
                    add_item_field("dwExtendedStyle", "type.uint4", "dword", 4U, 4U);
                    add_item_field("x", "type.int2", "short", 8U, 2U);
                    add_item_field("y", "type.int2", "short", 10U, 2U);
                    add_item_field("cx", "type.int2", "short", 12U, 2U);
                    add_item_field("cy", "type.int2", "short", 14U, 2U);
                    add_item_field("id", "type.uint2", "word", 16U, 2U);
                }
                item.children_truncated = item.children_truncated || item.children.size() != (extended ? 8U : 7U);
                layout.components.push_back(std::move(item));
            }
            cursor += item_struct_length;

            const auto class_selector = read_u16(bytes, cursor);
            if (!class_selector)
                return std::unexpected("The dialog resource is missing an item class");
            std::size_t class_length{};
            auto class_name = std::string{"Item Class Type or Name"};
            if (*class_selector == 0xffffU) {
                const auto class_type = read_u16(bytes, cursor + 2U);
                if (!class_type || bytes.size() - cursor < 4U)
                    return std::unexpected("The dialog resource has an incomplete predefined item class");
                static constexpr std::array<std::string_view, 6U> item_names{
                    "Button", "Edit", "Static", "List Box", "Scroll Bar", "Combo Box"};
                if (*class_type >= 0x80U && *class_type <= 0x85U)
                    class_name += "(" + std::string{item_names[*class_type - 0x80U]} + ")";
                class_length = 4U;
            } else {
                const auto length = utf16z_length(bytes, cursor);
                if (!length)
                    return std::unexpected("The dialog resource has an incomplete item class name");
                class_length = *length;
            }
            add_top("item-class-" + std::to_string(item_index), std::move(class_name),
                    *class_selector == 0xffffU ? "ghidra.dynamic.win32.word_array"
                                               : "ghidra.dynamic.win32.unicode_string",
                    *class_selector == 0xffffU ? "word[2]" : "Unicode", cursor, class_length);
            cursor += class_length;

            const auto title_selector = read_u16(bytes, cursor);
            if (!title_selector)
                return std::unexpected("The dialog resource is missing an item title");
            std::size_t title_length{};
            if (*title_selector == 0xffffU) {
                if (bytes.size() - cursor < 4U)
                    return std::unexpected("The dialog resource has an incomplete item resource ID");
                title_length = 4U;
            } else {
                const auto length = utf16z_length(bytes, cursor);
                if (!length)
                    return std::unexpected("The dialog resource has an incomplete item title");
                title_length = *length;
            }
            add_top("item-title-" + std::to_string(item_index), "Item Title or Resource ID",
                    *title_selector == 0xffffU ? "ghidra.dynamic.win32.word_array"
                                               : "ghidra.dynamic.win32.unicode_string",
                    *title_selector == 0xffffU ? "word[2]" : "Unicode", cursor, title_length);
            cursor += title_length;

            const auto creation_length = read_u16(bytes, cursor);
            if (!creation_length)
                return std::unexpected("The dialog resource is missing an item creation-data length");
            const auto data_length = *creation_length == 0U ? 2U : static_cast<std::size_t>(*creation_length);
            if (data_length > bytes.size() - cursor)
                return std::unexpected("The dialog resource has truncated item creation data");
            add_top("item-data-" + std::to_string(item_index), "Item Data",
                    "ghidra.dynamic.win32.byte_array", std::format("byte[{}]", data_length), cursor, data_length);
            cursor += data_length;
        }
        if (cursor == 0U || cursor > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected("The dialog resource has an invalid computed extent");
        layout.byte_length = static_cast<std::uint32_t>(cursor);
        return layout;
    }
};

/// Native bounded port of Ghidra's Win32 menu-resource dynamic component resolver.
class MenuResourceDynamicDataType final : public core::DynamicDataType {
public:
    /// Returns the Ghidra class name persisted in this built-in datatype row.
    /// @return Stable source implementation identity used by GZF migration and Listing.
    [[nodiscard]] std::string_view provider_id() const noexcept override {
        return "ghidra.program.model.data.MenuResourceDataType";
    }

    /// Uses the shared resource cap because nested menu records are NUL-terminated and variable-length.
    /// @return Maximum domain-supported bytes for one menu template.
    [[nodiscard]] std::size_t maximum_read_size() const noexcept override {
        return core::maximum_dynamic_data_type_read_size;
    }

    /// Resolves bounded menu item records while honoring popup nesting and MF_END markers.
    /// @param context Instance identity and response node budget.
    /// @param bytes Bounded little-endian MENUITEM_TEMPLATE_HEADER and item bytes.
    /// @return Complete instance layout, or a diagnostic for invalid headers or unterminated data.
    [[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> get_all_components(
        const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) const override {
        if (context.big_endian)
            return std::unexpected("Win32 menu resources use little-endian fields");
        const auto version = read_u16(bytes, 0U);
        const auto offset = read_u16(bytes, 2U);
        if (!version || !offset || *version != 0U || *offset > 0x7fffU)
            return std::unexpected("The MENUITEM_TEMPLATE_HEADER version or offset is invalid");

        DynamicDataTypeLayout layout{.display_name = "MenuResource", .alignment = 2U};
        auto remaining_nodes = context.maximum_component_nodes;
        const auto id = std::string{context.data_type_id} + ".dynamic.menu.";
        DynamicDataTypeComponent header = component(id + "header", "Menu Item Template Header Structure",
                                                    "ghidra.dynamic.win32.menu_header",
                                                    "MENUITEM_TEMPLATE_HEADER", 0U, 4U);
        if (reserve_node(remaining_nodes, layout.components_truncated)) {
            append(header.children,
                   component(id + "header.version", "versionNumber", "type.uint2", "word", 0U, 2U,
                             decimal(*version)),
                   remaining_nodes, header.children_truncated);
            append(header.children,
                   component(id + "header.offset", "offset", "type.uint2", "word", 2U, 2U,
                             decimal(*offset)),
                   remaining_nodes, header.children_truncated);
            layout.components.push_back(std::move(header));
        }

        std::size_t cursor{4U};
        std::vector<std::uint16_t> parent_options{0U};
        constexpr std::size_t maximum_items{16'384U};
        bool complete{};
        for (std::size_t item_index{}; item_index < maximum_items; ++item_index) {
            const auto option = read_u16(bytes, cursor);
            if (!option)
                return std::unexpected("The menu resource ends before its final item");
            cursor += 2U;
            const bool popup = (*option & 0x0010U) != 0U;
            const auto item_id = popup ? std::optional<std::uint16_t>{} : read_u16(bytes, cursor);
            if (!popup && !item_id)
                return std::unexpected("The menu resource has a truncated menu item ID");
            if (item_id)
                cursor += 2U;
            const auto string_length = utf16z_length(bytes, cursor);
            if (!string_length)
                return std::unexpected("The menu resource has a truncated item string");

            const auto entry_length = 2U + (popup ? 0U : 2U) + *string_length;
            const auto item_id_base = id + "item-" + std::to_string(item_index) + ".";
            DynamicDataTypeComponent item = component(
                item_id_base + "option", "mtOption", "type.uint2", "word",
                static_cast<std::uint32_t>(cursor - (popup ? 2U : 4U)),
                static_cast<std::uint32_t>(entry_length),
                (*option & 0x0080U) != 0U ? "MF_END" : popup ? "MF_POPUP" : decimal(*option));
            if (reserve_node(remaining_nodes, layout.components_truncated)) {
                if (!popup)
                    append(item.children,
                           component(item_id_base + "id", "mtID", "type.uint2", "word", 2U, 2U,
                                     decimal(*item_id)),
                           remaining_nodes, item.children_truncated);
                append(item.children,
                       component(item_id_base + "string", "Menu Item String",
                                 "ghidra.dynamic.win32.unicode_string", "Unicode",
                                 static_cast<std::uint32_t>(entry_length - *string_length), *string_length),
                       remaining_nodes, item.children_truncated);
                item.children_truncated = item.children_truncated || item.children.size() != (popup ? 1U : 2U);
                layout.components.push_back(std::move(item));
            }
            cursor += *string_length;

            if (popup) {
                if (parent_options.size() >= 64U)
                    return std::unexpected("The menu resource exceeds the supported nesting depth");
                parent_options.push_back(*option);
            } else if ((*option & 0x0080U) != 0U) {
                if (parent_options.empty())
                    return std::unexpected("The menu resource has an invalid MF_END nesting sequence");
                auto parent = parent_options.back();
                parent_options.pop_back();
                while ((parent & 0x0080U) != 0U && !parent_options.empty()) {
                    parent = parent_options.back();
                    parent_options.pop_back();
                }
            }
            if (parent_options.empty()) {
                complete = true;
                break;
            }
        }
        if (!complete)
            return std::unexpected("The menu resource exceeds the supported item count or is unterminated");
        layout.byte_length = static_cast<std::uint32_t>(cursor);
        return layout;
    }
};

/// Native bounded port of Ghidra's PE Rich-table dynamic component resolver.
class PeRichTableDynamicDataType final : public core::DynamicDataType {
public:
    /// Returns the Ghidra class name persisted in this built-in datatype row.
    /// @return Stable source implementation identity used by GZF migration and Listing.
    [[nodiscard]] std::string_view provider_id() const noexcept override {
        return "ghidra.app.util.bin.format.pe.rich.PERichTableDataType";
    }

    /// Bounds signature search, DanS validation, and record decoding to the documented parser cap.
    /// @return Maximum bytes inspected for a Rich table instance.
    [[nodiscard]] std::size_t maximum_read_size() const noexcept override { return 400U; }

    /// Resolves one PE Rich table from its DanS marker through its Rich signature and mask.
    /// @param context Instance identity and response node budget.
    /// @param bytes Bounded initialized bytes beginning at the associated Data object's address.
    /// @return Per-instance components, or a diagnostic when the encoded table is invalid or truncated.
    [[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> get_all_components(
        const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) const override {
        constexpr std::uint32_t rich_signature{0x68636952U};
        constexpr std::uint32_t pe_signature{0x00004550U};
        constexpr std::uint32_t dans_signature{0x536e6144U};
        if (bytes.size() > maximum_read_size())
            bytes = bytes.first(maximum_read_size());
        std::optional<std::size_t> rich_offset;
        for (std::size_t offset{}; offset + 4U <= bytes.size(); offset += 4U) {
            const auto value = read_u32(bytes, offset, context.big_endian);
            if (!value)
                break;
            if (*value == rich_signature) {
                rich_offset = offset;
                break;
            }
            if (*value == pe_signature)
                break;
        }
        if (!rich_offset || *rich_offset + 8U > bytes.size())
            return std::unexpected("No complete Rich signature was found in the bounded sample");
        const auto mask = read_u32(bytes, *rich_offset + 4U, context.big_endian);
        if (!mask)
            return std::unexpected("The Rich XOR mask is missing");
        std::optional<std::size_t> dans_offset;
        for (std::size_t offset = *rich_offset; offset >= 4U;) {
            offset -= 4U;
            const auto value = read_u32(bytes, offset, context.big_endian);
            if (!value)
                break;
            if ((*value ^ *mask) == dans_signature) {
                dans_offset = offset;
                break;
            }
        }
        if (!dans_offset || *dans_offset != 0U || *rich_offset < 16U || (*rich_offset - 16U) % 8U != 0U)
            return std::unexpected("The Rich table does not begin at the DanS data address");
        for (std::size_t offset = 4U; offset < 16U; offset += 4U) {
            const auto padding = read_u32(bytes, offset, context.big_endian);
            if (!padding || (*padding ^ *mask) != 0U)
                return std::unexpected("The Rich table has invalid XOR-encoded padding");
        }

        const auto record_count = (*rich_offset - 16U) / 8U;
        const auto total_length = *rich_offset + 8U;
        if (total_length > bytes.size())
            return std::unexpected("The Rich table is truncated before its signature and mask");
        DynamicDataTypeLayout layout{
            .display_name = "RICH_HEADER", .byte_length = static_cast<std::uint32_t>(total_length), .alignment = 4U};
        auto remaining_nodes = context.maximum_component_nodes;
        const auto id = std::string{context.data_type_id} + ".dynamic.rich.";
        const auto add = [&](std::string suffix, std::string name, std::string type_id, std::string type_name,
                             std::size_t offset, std::size_t length, std::string value = {}) {
            return append(layout.components,
                          component(id + std::move(suffix), std::move(name), std::move(type_id),
                                    std::move(type_name), static_cast<std::uint32_t>(offset),
                                    static_cast<std::uint32_t>(length), std::move(value)),
                          remaining_nodes, layout.components_truncated);
        };
        const auto dans = read_u32(bytes, 0U, context.big_endian);
        add("dans", "field0", "ghidra.dynamic.pe.rich.dans", "DanS", 0U, 4U,
            dans ? std::format("0x{:08X}", *dans ^ *mask) : std::string{});
        for (std::size_t index{}; index < 3U; ++index)
            add("padding-" + std::to_string(index), "__pad" + std::to_string(index),
                "type.uint4", "dword", 4U + index * 4U, 4U, "0");
        auto width = std::size_t{1U};
        for (auto remaining = record_count; remaining > 10U; remaining /= 10U)
            ++width;
        for (std::size_t index{}; index < record_count; ++index) {
            const auto offset = 16U + index * 8U;
            const auto product_info = read_u32(bytes, offset, context.big_endian);
            const auto object_count = read_u32(bytes, offset + 4U, context.big_endian);
            if (!product_info || !object_count)
                return std::unexpected("The Rich table contains an incomplete product record");
            DynamicDataTypeComponent record = component(
                id + "product-" + std::to_string(index), "product_" + ordinal_name(index, width),
                "ghidra.dynamic.pe.rich.record", "MSRichRecord", static_cast<std::uint32_t>(offset), 8U);
            if (reserve_node(remaining_nodes, layout.components_truncated)) {
                DynamicDataTypeComponent info = component(
                    id + "product-info-" + std::to_string(index), "productInfo",
                    "ghidra.dynamic.pe.rich.product_info", "ProductInfo", 0U, 4U);
                if (reserve_node(remaining_nodes, record.children_truncated)) {
                    append(info.children,
                           component(id + "product-id-" + std::to_string(index), "product",
                                     "ghidra.dynamic.pe.rich.product_id", "MSProductID", 0U, 2U,
                                     decimal((*product_info >> 16U) & 0xffffU)),
                           remaining_nodes, info.children_truncated);
                    append(info.children,
                           component(id + "build-number-" + std::to_string(index), "buildNumber",
                                     "ghidra.dynamic.pe.rich.build_number", "MSProductBuildNumber", 2U, 2U,
                                     decimal(*product_info & 0xffffU)),
                           remaining_nodes, info.children_truncated);
                    record.children.push_back(std::move(info));
                }
                append(record.children,
                       component(id + "object-count-" + std::to_string(index), "objectCount",
                                 "ghidra.dynamic.pe.rich.object_count", "RichObjectCount", 4U, 4U,
                                 decimal(*object_count)),
                       remaining_nodes, record.children_truncated);
                record.children_truncated = record.children_truncated || record.children.size() != 2U;
                layout.components.push_back(std::move(record));
            }
        }
        add("signature", "signature", "type.uint4", "dword", *rich_offset, 4U,
            std::format("0x{:08X}", rich_signature));
        add("mask", "mask", "type.uint4", "dword", *rich_offset + 4U, 4U,
            std::format("0x{:08X}", *mask));
        return layout;
    }
};

using GzfDynamicLayoutResolver = std::function<std::expected<DynamicDataTypeLayout, std::string>(
    const DynamicDataTypeContext&, std::span<const std::uint8_t>)>;

/// Adapts a format resolver to the shared Ghidra-style provider contract without coupling it to RPC or storage.
class GzfRegisteredDynamicDataType final : public core::DynamicDataType {
public:
    GzfRegisteredDynamicDataType(std::string provider_id, std::size_t maximum_read_size,
                                 GzfDynamicLayoutResolver resolver)
        : provider_id_(std::move(provider_id)), maximum_read_size_(maximum_read_size),
          resolver_(std::move(resolver)) {}

    [[nodiscard]] std::string_view provider_id() const noexcept override { return provider_id_; }
    [[nodiscard]] std::size_t maximum_read_size() const noexcept override { return maximum_read_size_; }
    [[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> get_all_components(
        const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) const override {
        return resolver_(context, bytes);
    }

private:
    std::string provider_id_;
    std::size_t maximum_read_size_{};
    GzfDynamicLayoutResolver resolver_;
};

/// Resolves Ghidra's WORD-counted GroupIcon resource into its header and fixed-size directory-entry array.
[[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> resolve_group_icon(
    const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
    if (context.big_endian)
        return std::unexpected("PE GroupIcon resources use little-endian fields");
    if (bytes.size() < 6U)
        return std::unexpected("GroupIcon resource is shorter than its six-byte header");
    const auto signed_count = static_cast<std::int16_t>(*read_u16(bytes, 4U));
    if (signed_count < 0)
        return std::unexpected("GroupIcon resource has a negative entry count");
    const auto count = static_cast<std::size_t>(signed_count);
    if (count > (bytes.size() - 6U) / 14U)
        return std::unexpected("GroupIcon resource is truncated before its directory entries end");
    if (count * 9U + 5U > context.maximum_component_nodes)
        return std::unexpected("GroupIcon resource exceeds the bounded component-node budget");

    auto remaining_nodes = context.maximum_component_nodes;
    const auto id = std::string{context.data_type_id} + ".dynamic.group-icon.";
    DynamicDataTypeComponent header = component(id + "header", "GroupIcon Header", "ghidra.dynamic.group_icon_header",
                                                "GRPICONDIR", 0U, 6U);
    if (!reserve_node(remaining_nodes, header.children_truncated))
        return std::unexpected("GroupIcon resource exceeds the bounded component-node budget");
    append(header.children, component(id + "reserved", "idReserved", "type.uint2", "word", 0U, 2U,
                                      decimal(*read_u16(bytes, 0U))),
           remaining_nodes, header.children_truncated);
    append(header.children, component(id + "type", "idType", "type.uint2", "word", 2U, 2U,
                                      decimal(*read_u16(bytes, 2U))),
           remaining_nodes, header.children_truncated);
    append(header.children, component(id + "count", "idCount", "type.uint2", "word", 4U, 2U,
                                      decimal(count)),
           remaining_nodes, header.children_truncated);

    DynamicDataTypeComponent entries = component(
        id + "entries", "GroupIcon Entries", "ghidra.dynamic.group_icon_entry_array",
        std::format("GRPICONDIRENTRY[{}]", count), 6U, static_cast<std::uint32_t>(count * 14U));
    if (count != 0U && !reserve_node(remaining_nodes, entries.children_truncated))
        return std::unexpected("GroupIcon resource exceeds the bounded component-node budget");
    for (std::size_t index{}; index < count; ++index) {
        if (!reserve_node(remaining_nodes, entries.children_truncated))
            break;
        const auto offset = 6U + index * 14U;
        DynamicDataTypeComponent entry = component(
            id + std::format("entry-{}", index), "[" + std::to_string(index) + "]",
            "ghidra.dynamic.group_icon_entry", "GRPICONDIRENTRY", static_cast<std::uint32_t>(index * 14U), 14U);
        static constexpr std::array<std::pair<std::string_view, std::size_t>, 4U> byte_fields{{
            {"bWidth", 0U}, {"bHeight", 1U}, {"bColorCount", 2U}, {"bReserved", 3U}}};
        for (const auto& [name, field_offset] : byte_fields)
            append(entry.children,
                   component(id + std::format("entry-{}-{}", index, field_offset), std::string{name},
                             "type.uint1", "byte", static_cast<std::uint32_t>(field_offset), 1U,
                             decimal(bytes[offset + field_offset])),
                   remaining_nodes, entry.children_truncated);
        static constexpr std::array<std::string_view, 3U> word_fields{"wPlanes", "wBitCount", "nId"};
        static constexpr std::array<std::size_t, 3U> word_offsets{4U, 6U, 12U};
        for (std::size_t field{}; field < word_fields.size(); ++field)
            append(entry.children,
                   component(id + std::format("entry-{}-{}", index, field + 4U),
                             std::string{word_fields[field]}, "type.uint2", "word",
                             static_cast<std::uint32_t>(word_offsets[field]), 2U,
                             decimal(*read_u16(bytes, offset + word_offsets[field]))),
                   remaining_nodes, entry.children_truncated);
        append(entry.children,
               component(id + std::format("entry-{}-bytes", index), "dwBytesInResource", "type.uint4",
                         "dword", 8U, 4U, decimal(*read_u32(bytes, offset + 8U))),
               remaining_nodes, entry.children_truncated);
        entries.children.push_back(std::move(entry));
    }
    entries.children_truncated = entries.children_truncated || entries.children.size() != count;
    DynamicDataTypeLayout layout{
        .display_name = "GroupIcon", .byte_length = static_cast<std::uint32_t>(6U + count * 14U), .alignment = 2U};
    layout.components.push_back(std::move(header));
    if (count != 0U)
        layout.components.push_back(std::move(entries));
    return layout;
}

/// Resolves the FILEMUIINFO header and its address-aligned variable data payloads.
[[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> resolve_mui_resource(
    const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
    constexpr std::size_t header_size{132U};
    if (bytes.size() < header_size)
        return std::unexpected("MUI resource is shorter than its 132-byte FILEMUIINFO header");
    if (bytes[0] != 0xcdU || bytes[1] != 0xfeU || bytes[2] != 0xcdU || bytes[3] != 0xfeU)
        return std::unexpected("MUI resource does not start with the FILEMUIINFO signature");
    const auto size = read_u32(bytes, 4U, context.big_endian);
    if (!size || *size < header_size || *size > bytes.size())
        return std::unexpected("MUI resource declares a truncated or invalid FILEMUIINFO size");

    auto remaining_nodes = context.maximum_component_nodes;
    const auto id = std::string{context.data_type_id} + ".dynamic.mui.";
    DynamicDataTypeComponent header = component(id + "header", "muiResourceHeader",
                                                "ghidra.dynamic.file_mui_info", "FILEMUIINFO", 0U,
                                                header_size);
    if (!reserve_node(remaining_nodes, header.children_truncated))
        return std::unexpected("MUI resource exceeds the bounded component-node budget");
    static constexpr std::array<std::string_view, 7U> leading_fields{
        "signature", "dwSize", "dwVersion", "padding", "dwFileType", "systemAttributes",
        "ultimateFallbackLocation"};
    for (std::size_t index{}; index < leading_fields.size(); ++index) {
        const auto value = read_u32(bytes, index * 4U, context.big_endian);
        append(header.children,
               component(id + std::format("header-{}", index), std::string{leading_fields[index]},
                         "type.uint4", "dword", static_cast<std::uint32_t>(index * 4U), 4U,
                         value ? decimal(*value) : std::string{}),
               remaining_nodes, header.children_truncated);
    }
    static constexpr std::array<std::pair<std::string_view, std::size_t>, 3U> byte_arrays{{
        {"serviceChecksum", 16U}, {"checksum", 16U}, {"padding60", 24U}}};
    std::size_t header_offset{28U};
    for (std::size_t index{}; index < byte_arrays.size(); ++index) {
        const auto [name, length] = byte_arrays[index];
        append(header.children,
               component(id + std::format("header-array-{}", index), std::string{name}, "type.uint1",
                         "byte", static_cast<std::uint32_t>(header_offset), static_cast<std::uint32_t>(length)),
               remaining_nodes, header.children_truncated);
        header_offset += length;
    }
    static constexpr std::array<std::string_view, 12U> offset_size_fields{
        "dwMainNameOffset", "dwMainNameSize", "dwMainIDOffset", "dwMainIDSize", "dwMUINameOffset",
        "dwMUINameSize", "dwMUIIDOffset", "dwMUIIDSize", "dwLanguageOffset", "dwLanguageSize",
        "dwFallbackLanguageOffset", "dwFallbackLanguageSize"};
    std::array<std::uint32_t, 6U> data_sizes{};
    for (std::size_t index{}; index < offset_size_fields.size(); ++index) {
        const auto value = read_u32(bytes, 84U + index * 4U, context.big_endian);
        if (!value)
            return std::unexpected("MUI resource has a truncated FILEMUIINFO offset/size table");
        append(header.children,
               component(id + std::format("header-field-{}", index), std::string{offset_size_fields[index]},
                         "type.uint4", "dword", static_cast<std::uint32_t>(84U + index * 4U), 4U,
                         decimal(*value)),
               remaining_nodes, header.children_truncated);
        if ((index & 1U) != 0U)
            data_sizes[index / 2U] = *value;
    }

    std::size_t data_length{};
    DynamicDataTypeComponent data = component(id + "data", "muiResourceData", "ghidra.dynamic.mui_data",
                                              "MUIDATA", header_size, 0U);
    if (!reserve_node(remaining_nodes, data.children_truncated))
        return std::unexpected("MUI resource exceeds the bounded component-node budget");
    static constexpr std::array<std::string_view, 6U> data_names{
        "dwMainName", "dwMainID", "dwMUIName", "dwMUIID", "dwLanguage", "dwFallbackLanguage"};
    for (std::size_t index{}; index < data_names.size(); ++index) {
        const auto absolute_address = context.address_offset + header_size + data_length;
        const auto padding = static_cast<std::size_t>((8U - (absolute_address & 7U)) & 7U);
        if (padding != 0U) {
            append(data.children,
                   component(id + std::format("padding-{}", index), "padding_" + std::to_string(index),
                             "type.uint1", "byte", static_cast<std::uint32_t>(data_length),
                             static_cast<std::uint32_t>(padding)),
                   remaining_nodes, data.children_truncated);
            data_length += padding;
        }
        const auto length = static_cast<std::size_t>(data_sizes[index]);
        if (length == 0U)
            continue;
        const bool unicode = index == 0U || index == 2U || index == 4U || index == 5U;
        if (unicode && (length & 1U) != 0U)
            return std::unexpected("MUI resource has an odd-sized UTF-16 data field");
        if (length > bytes.size() - header_size - data_length)
            return std::unexpected("MUI resource data fields exceed the available bounded sample");
        append(data.children,
               component(id + std::format("data-{}", index), std::string{data_names[index]},
                         unicode ? "type.uint2" : "type.uint1", unicode ? "Unicode" : "byte",
                         static_cast<std::uint32_t>(data_length), static_cast<std::uint32_t>(length)),
               remaining_nodes, data.children_truncated);
        data_length += length;
    }
    const auto layout_size = header_size + data_length;
    if (layout_size > *size)
        return std::unexpected("MUI resource computed fields exceed the declared FILEMUIINFO size");
    data.length = static_cast<std::uint32_t>(data_length);
    DynamicDataTypeLayout layout{
        .display_name = "MUI", .byte_length = static_cast<std::uint32_t>(layout_size), .alignment = 8U};
    layout.components.push_back(std::move(header));
    if (data_length != 0U)
        layout.components.push_back(std::move(data));
    return layout;
}

/// Reads Ghidra's architecture-dependent pointer width used by Microsoft RTTI0.
[[nodiscard]] std::size_t rtti_pointer_size(const DynamicDataTypeContext& context) noexcept {
    return context.architecture.find(":64:") != std::string_view::npos ||
                   context.architecture.find("x86-64") != std::string_view::npos ||
                   context.architecture.find("aarch64") != std::string_view::npos
               ? 8U
               : 4U;
}

/// Resolves RTTI0's two pointers, terminated class-name string, and pointer-alignment tail.
[[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> resolve_rtti0(
    const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
    const auto pointer_size = rtti_pointer_size(context);
    const auto name_offset = pointer_size * 2U;
    if (bytes.size() <= name_offset)
        return std::unexpected("RTTI0 is truncated before its class-name string");
    const auto name_begin = bytes.begin() + static_cast<std::ptrdiff_t>(name_offset);
    const auto name_end = std::find(name_begin, bytes.end(), 0U);
    if (name_end == bytes.end() || static_cast<std::size_t>(name_end - name_begin) >= 1024U)
        return std::unexpected("RTTI0 has no bounded terminated class-name string");
    const auto string_length = static_cast<std::size_t>(name_end - name_begin) + 1U;
    const auto unaligned_size = name_offset + string_length;
    const auto padding = (pointer_size - (unaligned_size % pointer_size)) % pointer_size;
    const auto total_size = unaligned_size + padding;
    if (total_size > bytes.size())
        return std::unexpected("RTTI0 alignment tail is truncated");

    const auto id = std::string{context.data_type_id} + ".dynamic.rtti0.";
    const auto pointer_type = pointer_size == 8U ? "type.uint8" : "type.uint4";
    DynamicDataTypeLayout layout{
        .display_name = "RTTI_0", .byte_length = static_cast<std::uint32_t>(total_size),
        .alignment = static_cast<std::uint32_t>(pointer_size)};
    layout.components.push_back(component(id + "vftable", "pVFTable", pointer_type, "pointer", 0U,
                                          static_cast<std::uint32_t>(pointer_size)));
    layout.components.push_back(component(id + "spare", "spare", pointer_type, "pointer",
                                          static_cast<std::uint32_t>(pointer_size),
                                          static_cast<std::uint32_t>(pointer_size)));
    layout.components.push_back(component(id + "name", "name", "type.uint1", "char",
                                          static_cast<std::uint32_t>(name_offset),
                                          static_cast<std::uint32_t>(string_length)));
    if (padding != 0U)
        layout.components.push_back(component(id + "alignment", "alignmentBytes", "type.uint1", "byte",
                                              static_cast<std::uint32_t>(unaligned_size),
                                              static_cast<std::uint32_t>(padding)));
    return layout;
}

/// Resolves Microsoft's fixed 28-byte RTTI1 base-class descriptor and its PMD substructure.
[[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> resolve_rtti1(
    const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
    constexpr std::size_t length{28U};
    if (bytes.size() < length)
        return std::unexpected("RTTI1 is shorter than its 28-byte base-class descriptor");
    const auto id = std::string{context.data_type_id} + ".dynamic.rtti1.";
    DynamicDataTypeLayout layout{.display_name = "RTTI_1", .byte_length = length, .alignment = 4U};
    layout.components.push_back(component(id + "type-descriptor", "pTypeDescriptor", "type.uint4",
                                          "RTTI0 reference", 0U, 4U));
    layout.components.push_back(component(id + "contained-bases", "numContainedBases", "type.uint4",
                                          "dword", 4U, 4U,
                                          decimal(*read_u32(bytes, 4U, context.big_endian))));
    DynamicDataTypeComponent pmd = component(id + "pmd", "where", "ghidra.dynamic.microsoft_pmd", "PMD",
                                             8U, 12U);
    auto remaining_nodes = context.maximum_component_nodes;
    if (!reserve_node(remaining_nodes, pmd.children_truncated))
        return std::unexpected("RTTI1 PMD exceeds the bounded component-node budget");
    static constexpr std::array<std::string_view, 3U> pmd_fields{"mdisp", "pdisp", "vdisp"};
    for (std::size_t index{}; index < pmd_fields.size(); ++index) {
        const auto raw = *read_u32(bytes, 8U + index * 4U, context.big_endian);
        append(pmd.children,
               component(id + std::format("pmd-{}", index), std::string{pmd_fields[index]}, "type.int4",
                         "int", static_cast<std::uint32_t>(index * 4U), 4U,
                         std::to_string(std::bit_cast<std::int32_t>(raw))),
               remaining_nodes, pmd.children_truncated);
    }
    layout.components.push_back(std::move(pmd));
    layout.components.push_back(component(id + "attributes", "attributes", "type.uint4", "dword", 20U,
                                          4U, decimal(*read_u32(bytes, 20U, context.big_endian))));
    layout.components.push_back(component(id + "hierarchy", "pClassHierarchyDescriptor", "type.uint4",
                                          "RTTI3 reference", 24U, 4U));
    return layout;
}

/// Resolves RTTI2's address-validated array of 32-bit references to RTTI1 records.
[[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> resolve_rtti2(
    const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
    if (bytes.size() < 4U)
        return std::unexpected("RTTI2 has no complete four-byte base-class reference");
    if (!context.memory_reader)
        return std::unexpected("RTTI2 resolution requires the Ghidra Program-memory reader");
    const bool relative_references = rtti_pointer_size(context) == 8U;
    const auto id = std::string{context.data_type_id} + ".dynamic.rtti2.";
    DynamicDataTypeComponent entries = component(id + "entries", "BaseClassDescriptors",
                                                 "ghidra.dynamic.rtti1_reference_array",
                                                 "RTTI1 reference[]", 0U, 0U);
    for (std::size_t index{}; index < bytes.size() / 4U; ++index) {
        const auto raw_value = read_u32(bytes, index * 4U, context.big_endian);
        if (!raw_value)
            break;
        if (*raw_value == 0U)
            break;
        const auto field_address = context.address_offset + index * 4U;
        if (field_address < context.address_offset)
            return std::unexpected("RTTI2 reference address overflows the source address space");
        std::uint64_t target_address{};
        if (relative_references) {
            const auto displacement = static_cast<std::int64_t>(std::bit_cast<std::int32_t>(*raw_value));
            if (displacement < 0) {
                const auto magnitude = static_cast<std::uint64_t>(-displacement);
                if (magnitude > field_address)
                    break;
                target_address = field_address - magnitude;
            } else {
                const auto positive = static_cast<std::uint64_t>(displacement);
                if (positive > std::numeric_limits<std::uint64_t>::max() - field_address)
                    break;
                target_address = field_address + positive;
            }
        } else {
            target_address = *raw_value;
        }
        const auto target = context.memory_reader(target_address, 4U);
        if (!target)
            return std::unexpected("Unable to validate an RTTI2 base-class reference: " + target.error());
        if (!target->has_value() || target->value().size() < 4U)
            break;
        if (entries.children.size() + 1U >= context.maximum_component_nodes)
            return std::unexpected("RTTI2 base-class array exceeds the bounded component-node budget");
        entries.children.push_back(component(id + std::format("entry-{}", index),
                                             "[" + std::to_string(index) + "]", "type.uint4",
                                             "RTTI1 reference", static_cast<std::uint32_t>(index * 4U), 4U,
                                             std::format("0x{:X}", target_address)));
    }
    if (entries.children.empty())
        return std::unexpected("RTTI2 does not contain a valid referenced RTTI1 entry");
    entries.length = static_cast<std::uint32_t>(entries.children.size() * 4U);
    DynamicDataTypeLayout layout{
        .display_name = "RTTI_2", .byte_length = entries.length, .alignment = 4U};
    layout.components.push_back(std::move(entries));
    return layout;
}

/// Resolves the fixed 16-byte RTTI3 class-hierarchy descriptor.
[[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> resolve_rtti3(
    const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
    constexpr std::size_t length{16U};
    if (bytes.size() < length)
        return std::unexpected("RTTI3 is shorter than its 16-byte class-hierarchy descriptor");
    const auto id = std::string{context.data_type_id} + ".dynamic.rtti3.";
    static constexpr std::array<std::string_view, 4U> names{
        "signature", "attributes", "numBaseClasses", "pBaseClassArray"};
    DynamicDataTypeLayout layout{.display_name = "RTTI_3", .byte_length = length, .alignment = 4U};
    for (std::size_t index{}; index < names.size(); ++index)
        layout.components.push_back(component(id + std::to_string(index), std::string{names[index]},
                                              "type.uint4", index == 3U ? "RTTI2 reference" : "dword",
                                              static_cast<std::uint32_t>(index * 4U), 4U,
                                              decimal(*read_u32(bytes, index * 4U, context.big_endian))));
    return layout;
}

/// Resolves the fixed 20-byte RTTI4 complete-object locator.
[[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> resolve_rtti4(
    const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
    constexpr std::size_t length{20U};
    if (bytes.size() < length)
        return std::unexpected("RTTI4 is shorter than its 20-byte complete-object locator");
    const auto id = std::string{context.data_type_id} + ".dynamic.rtti4.";
    static constexpr std::array<std::string_view, 5U> names{
        "signature", "offset", "cdOffset", "pTypeDescriptor", "pClassDescriptor"};
    DynamicDataTypeLayout layout{.display_name = "RTTI_4", .byte_length = length, .alignment = 4U};
    for (std::size_t index{}; index < names.size(); ++index)
        layout.components.push_back(component(id + std::to_string(index), std::string{names[index]},
                                              "type.uint4", index >= 3U ? "RTTI reference" : "dword",
                                              static_cast<std::uint32_t>(index * 4U), 4U,
                                              decimal(*read_u32(bytes, index * 4U, context.big_endian))));
    return layout;
}

/// Resolves Ghidra's RepeatCountDataType wire count and its bounded sequence of NUL-terminated strings.
[[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> resolve_repeated_string(
    const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
    if (bytes.size() < 2U)
        return std::unexpected("RepeatedString is shorter than its two-byte count prefix");
    const auto count = static_cast<std::size_t>(bytes[0]) * 16U + bytes[1] + 1U;
    if (count > context.maximum_component_nodes)
        return std::unexpected("RepeatedString exceeds the bounded component-node budget");
    const auto id = std::string{context.data_type_id} + ".dynamic.repeated-string.";
    DynamicDataTypeLayout layout{.display_name = "RepString", .byte_length = 2U, .alignment = 2U};
    layout.components.push_back(component(id + "size", "Size", "type.uint2", "word", 0U, 2U,
                                          decimal(count)));
    std::size_t offset{2U};
    for (std::size_t index{1U}; index < count; ++index) {
        if (offset >= bytes.size())
            return std::unexpected("RepeatedString ends before all of its counted strings");
        const auto end = std::find(bytes.begin() + static_cast<std::ptrdiff_t>(offset), bytes.end(), 0U);
        if (end == bytes.end())
            return std::unexpected("RepeatedString contains an unterminated string");
        const auto length = static_cast<std::size_t>(end - (bytes.begin() + static_cast<std::ptrdiff_t>(offset))) + 1U;
        layout.components.push_back(component(id + std::format("string-{}", index),
                                              "String" + std::to_string(index), "type.uint1", "char",
                                              static_cast<std::uint32_t>(offset),
                                              static_cast<std::uint32_t>(length)));
        offset += length;
    }
    layout.byte_length = static_cast<std::uint32_t>(offset);
    return layout;
}

/// Finds the encoded extent of one Windows RLE4/RLE8 bitmap payload, including EOB padding rules.
[[nodiscard]] std::expected<std::size_t, std::string> rle_bitmap_payload_size(
    std::span<const std::uint8_t> bytes, std::size_t offset, std::size_t maximum_bytes,
    bool four_bit) {
    if (offset > bytes.size() || maximum_bytes > bytes.size() - offset)
        return std::unexpected("Bitmap RLE payload exceeds the available sample");
    std::size_t cursor{};
    while (cursor + 1U < maximum_bytes) {
        const auto count = bytes[offset + cursor];
        const auto value = bytes[offset + cursor + 1U];
        cursor += 2U;
        if (count != 0U)
            continue;
        if (value == 1U)
            return cursor;
        if (value == 0U)
            continue;
        if (value == 2U) {
            if (cursor + 2U > maximum_bytes)
                return std::unexpected("Bitmap RLE delta command is truncated");
            cursor += 2U;
            continue;
        }
        const auto literal_bytes = four_bit ? (static_cast<std::size_t>(value) + 1U) / 2U
                                            : static_cast<std::size_t>(value);
        const auto padded_bytes = literal_bytes + (literal_bytes & 1U);
        if (padded_bytes > maximum_bytes - cursor)
            return std::unexpected("Bitmap RLE absolute run is truncated");
        cursor += padded_bytes;
    }
    return std::unexpected("Bitmap RLE payload has no end-of-bitmap marker in its declared extent");
}

/// Resolves the common bitmap/icon resource fields and optional color, pixel, and mask arrays.
[[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> resolve_bitmap_resource(
    const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes,
    bool icon, bool include_mask) {
    if (context.big_endian)
        return std::unexpected("Ghidra's Windows bitmap resource parser expects little-endian DIB fields");
    if (bytes.size() < 40U)
        return std::unexpected("Bitmap resource is shorter than its 40-byte DIB header");
    const auto header_size = read_u32(bytes, 0U);
    const auto raw_width = read_u32(bytes, 4U);
    const auto raw_height = read_u32(bytes, 8U);
    const auto bit_count = read_u16(bytes, 14U);
    const auto compression = read_u32(bytes, 16U);
    const auto size_image = read_u32(bytes, 20U);
    const auto colors_used = read_u32(bytes, 32U);
    if (!header_size || !raw_width || !raw_height || !bit_count || !compression || !size_image || !colors_used)
        return std::unexpected("Bitmap resource has a truncated DIB header");
    const auto width = std::bit_cast<std::int32_t>(*raw_width);
    const auto height = std::bit_cast<std::int32_t>(*raw_height);
    if (*header_size < 40U || *header_size > bytes.size() || width <= 0 || height <= 0 ||
        width > 4096 || height > 4096 || *bit_count > 32U || *size_image > core::maximum_dynamic_data_type_read_size)
        return std::unexpected("Bitmap resource has invalid DIB dimensions or sizes");
    if (icon && (height & 1) != 0)
        return std::unexpected("Icon resource has an odd combined XOR/AND bitmap height");

    const auto palette_entries = (*bit_count == 24U || *bit_count == 32U)
                                     ? 0U
                                     : (*colors_used == 0U ? (1U << *bit_count) : *colors_used);
    if (palette_entries > 0x10000U || palette_entries > (std::size_t{1U} << *bit_count))
        return std::unexpected("Bitmap resource declares an invalid color-map length");
    const auto color_map_length = static_cast<std::size_t>(palette_entries) * 4U;
    const auto effective_height = static_cast<std::size_t>(icon ? height / 2 : height);
    const auto row_bits = static_cast<std::size_t>(width) * *bit_count;
    std::size_t line_length{};
    if (*bit_count == 4U)
        line_length = (row_bits + 4U) / 8U;
    else
        line_length = row_bits / 8U;
    line_length = (line_length + 3U) & ~std::size_t{3U};
    const auto computed_image_length = line_length * effective_height;
    const auto image_data_length = icon || *size_image == 0U
                                       ? computed_image_length
                                       : static_cast<std::size_t>(*size_image);
    if (image_data_length > core::maximum_dynamic_data_type_read_size)
        return std::unexpected("Bitmap image data exceeds the bounded GZF migration sample");
    const auto data_offset = static_cast<std::size_t>(*header_size) + color_map_length;
    if (data_offset > bytes.size())
        return std::unexpected("Bitmap color map exceeds the available sample");
    std::size_t raw_image_length{};
    if (*compression == 0U) {
        raw_image_length = image_data_length;
    } else if (*compression == 1U || *compression == 2U) {
        if ((*compression == 1U && *bit_count != 8U) || (*compression == 2U && *bit_count != 4U))
            return std::unexpected("Bitmap RLE compression does not match its pixel bit depth");
        const auto available = bytes.size() - data_offset;
        const auto bounded = *size_image == 0U ? available : std::min<std::size_t>(*size_image, available);
        const auto encoded = rle_bitmap_payload_size(bytes, data_offset, bounded, *compression == 2U);
        if (!encoded)
            return std::unexpected(encoded.error());
        raw_image_length = *encoded;
    } else {
        return std::unexpected("Bitmap resource uses a compression format not supported by Ghidra's layout parser");
    }
    const auto mask_line_length = ((static_cast<std::size_t>(width) + 7U) / 8U + 3U) & ~std::size_t{3U};
    const auto mask_length = include_mask ? mask_line_length * effective_height : 0U;
    const auto total_size = data_offset + raw_image_length + mask_length;
    if (total_size > bytes.size() || total_size > core::maximum_dynamic_data_type_read_size)
        return std::unexpected("Bitmap pixel or mask data is truncated or exceeds the bounded sample");

    const auto id = std::string{context.data_type_id} + ".dynamic.bitmap.";
    DynamicDataTypeLayout layout{
        .display_name = icon ? "IconResource" : "BitmapResource",
        .byte_length = static_cast<std::uint32_t>(total_size), .alignment = 1U};
    static constexpr std::array<std::string_view, 11U> header_names{
        "size", "width", "height", "planes", "bitCount", "compression", "sizeImage", "XpelsPerMeter",
        "YpelsPerMeter", "clrUsed", "clrImportant"};
    std::size_t header_offset{};
    for (std::size_t index{}; index < header_names.size(); ++index) {
        const bool word = index == 3U || index == 4U;
        const auto field_length = word ? 2U : 4U;
        const auto value = word ? std::optional<std::uint32_t>{*read_u16(bytes, header_offset)}
                                : read_u32(bytes, header_offset);
        layout.components.push_back(component(
            id + std::format("header-{}", index), std::string{header_names[index]},
            word ? "type.uint2" : "type.uint4", word ? "word" : "dword",
            static_cast<std::uint32_t>(header_offset), field_length,
            value ? decimal(*value) : std::string{}));
        header_offset += field_length;
    }
    if (*header_size > 40U)
        layout.components.push_back(component(id + "header-extension", "headerExtension", "type.uint1", "byte",
                                              40U, *header_size - 40U));
    if (color_map_length != 0U)
        layout.components.push_back(component(id + "color-map", "ColorMap", "type.uint1", "byte",
                                              *header_size, static_cast<std::uint32_t>(color_map_length)));
    if (raw_image_length != 0U)
        layout.components.push_back(component(id + "image-data", "ImageData", "type.uint1", "byte",
                                              static_cast<std::uint32_t>(data_offset),
                                              static_cast<std::uint32_t>(raw_image_length)));
    if (mask_length != 0U)
        layout.components.push_back(component(id + "mask", "BitMask", "type.uint1", "byte",
                                              static_cast<std::uint32_t>(data_offset + raw_image_length),
                                              static_cast<std::uint32_t>(mask_length)));
    return layout;
}

/// Resolves the WEVT resource's provider directory and signature-sized provider-element payloads.
[[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> resolve_wevt_resource(
    const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
    if (bytes.size() < 16U || bytes[0] != 'C' || bytes[1] != 'R' || bytes[2] != 'I' || bytes[3] != 'M')
        return std::unexpected("WEVT resource has no CRIM header");
    const auto declared_size = read_u32(bytes, 4U, context.big_endian);
    const auto provider_count = read_u32(bytes, 12U, context.big_endian);
    if (!declared_size || !provider_count || *declared_size < 16U || *declared_size > bytes.size())
        return std::unexpected("WEVT resource declares an invalid or truncated size");
    const auto descriptor_bytes = static_cast<std::uint64_t>(*provider_count) * 20U;
    if (descriptor_bytes > *declared_size - 16U)
        return std::unexpected("WEVT provider directory exceeds its declared resource size");
    const auto id = std::string{context.data_type_id} + ".dynamic.wevt.";
    auto remaining_nodes = context.maximum_component_nodes;
    DynamicDataTypeLayout layout{
        .display_name = "WEVTResource", .byte_length = *declared_size, .alignment = 4U};
    DynamicDataTypeComponent header = component(id + "header", "WEVT_Template Header",
                                                "ghidra.dynamic.wevt_header", "WEVT_Header", 0U, 16U);
    if (!reserve_node(remaining_nodes, header.children_truncated))
        return std::unexpected("WEVT resource exceeds the bounded component-node budget");
    static constexpr std::array<std::string_view, 5U> header_fields{
        "Signature", "Size", "MajorVersion", "MinorVersion", "Number of event providers"};
    static constexpr std::array<std::size_t, 5U> header_offsets{0U, 4U, 8U, 10U, 12U};
    static constexpr std::array<std::uint32_t, 5U> header_lengths{4U, 4U, 2U, 2U, 4U};
    for (std::size_t index{}; index < header_fields.size(); ++index) {
        const bool word = header_lengths[index] == 2U;
        const auto value = word ? std::optional<std::uint32_t>{*read_u16(bytes, header_offsets[index])}
                                : read_u32(bytes, header_offsets[index], context.big_endian);
        append(header.children,
               component(id + std::format("header-{}", index), std::string{header_fields[index]},
                         word ? "type.uint2" : "type.uint4", word ? "word" : "dword",
                         static_cast<std::uint32_t>(header_offsets[index]), header_lengths[index],
                         value ? decimal(*value) : std::string{}),
               remaining_nodes, header.children_truncated);
    }
    layout.components.push_back(std::move(header));

    const auto descriptor_start = std::size_t{16U};
    DynamicDataTypeComponent providers = component(
        id + "providers", "Event Provider Descriptors", "ghidra.dynamic.wevt_provider_array",
        std::format("EventProviderDescriptor[{}]", *provider_count), descriptor_start,
        static_cast<std::uint32_t>(descriptor_bytes));
    if (!reserve_node(remaining_nodes, providers.children_truncated))
        return std::unexpected("WEVT resource exceeds the bounded component-node budget");
    for (std::size_t index{}; index < *provider_count; ++index) {
        const auto offset = descriptor_start + index * 20U;
        DynamicDataTypeComponent descriptor = component(
            id + std::format("provider-{}", index), "[" + std::to_string(index) + "]",
            "ghidra.dynamic.wevt_provider_descriptor", "Event Provider Descriptor",
            static_cast<std::uint32_t>(index * 20U), 20U);
        append(descriptor.children,
               component(id + std::format("provider-{}-guid", index), "Provider Identifier GUID",
                         "type.uint1", "byte", 0U, 16U),
               remaining_nodes, descriptor.children_truncated);
        const auto provider_offset = read_u32(bytes, offset + 16U, context.big_endian);
        if (!provider_offset || *provider_offset >= *declared_size)
            return std::unexpected("WEVT provider directory contains an invalid provider offset");
        append(descriptor.children,
               component(id + std::format("provider-{}-offset", index), "Provider Data Offset", "type.uint4",
                         "dword", 16U, 4U, decimal(*provider_offset)),
               remaining_nodes, descriptor.children_truncated);
        if (!reserve_node(remaining_nodes, providers.children_truncated))
            break;
        providers.children.push_back(std::move(descriptor));
    }
    providers.children_truncated = providers.children_truncated || providers.children.size() != *provider_count;
    layout.components.push_back(std::move(providers));

    std::vector<std::uint32_t> element_offsets;
    std::size_t top_provider_offset = descriptor_start + static_cast<std::size_t>(descriptor_bytes);
    if (top_provider_offset > *declared_size || *declared_size - top_provider_offset < 20U)
        return std::unexpected("WEVT event-provider structure is truncated");
    if (bytes[top_provider_offset] != 'W' || bytes[top_provider_offset + 1U] != 'E' ||
        bytes[top_provider_offset + 2U] != 'V' || bytes[top_provider_offset + 3U] != 'T')
        return std::unexpected("WEVT event-provider structure has no WEVT signature");
    const auto structure_size = read_u32(bytes, top_provider_offset + 4U, context.big_endian);
    const auto element_count = read_u32(bytes, top_provider_offset + 12U, context.big_endian);
    const auto unknown_count = read_u32(bytes, top_provider_offset + 16U, context.big_endian);
    if (!structure_size || !element_count || !unknown_count || *structure_size < 20U)
        return std::unexpected("WEVT event-provider header is truncated or invalid");
    const auto provider_structure_size = 20ULL + static_cast<std::uint64_t>(*element_count) * 8ULL +
                                         static_cast<std::uint64_t>(*unknown_count) * 4ULL;
    if (provider_structure_size > *declared_size - top_provider_offset ||
        *structure_size > *declared_size - top_provider_offset)
        return std::unexpected("WEVT event-provider descriptors exceed the declared resource size");
    DynamicDataTypeComponent provider = component(
        id + "provider-structure", "Event Provider Structure", "ghidra.dynamic.wevt_provider",
        "Event Provider", static_cast<std::uint32_t>(top_provider_offset),
        static_cast<std::uint32_t>(provider_structure_size));
    const auto add_provider_scalar = [&](std::string suffix, std::string name, std::size_t field_offset) {
        append(provider.children,
               component(id + "provider-" + suffix, std::move(name), "type.uint4", "dword",
                         static_cast<std::uint32_t>(field_offset), 4U,
                         decimal(*read_u32(bytes, top_provider_offset + field_offset, context.big_endian))),
               remaining_nodes, provider.children_truncated);
    };
    append(provider.children,
           component(id + "provider-signature", "Signature", "type.uint1", "byte", 0U, 4U, "WEVT"),
           remaining_nodes, provider.children_truncated);
    add_provider_scalar("size", "Size", 4U);
    add_provider_scalar("message-table", "Message-table identifier", 8U);
    add_provider_scalar("descriptor-count", "Number of provider element descriptors", 12U);
    add_provider_scalar("unknown-count", "Number of Unknown 32-bit values", 16U);
    const auto descriptor_offset = top_provider_offset + 20U;
    for (std::size_t index{}; index < *element_count; ++index) {
        const auto offset = descriptor_offset + index * 8U;
        const auto element_offset = read_u32(bytes, offset, context.big_endian);
        if (!element_offset || *element_offset >= *declared_size)
            return std::unexpected("WEVT provider-element descriptor has an invalid offset");
        element_offsets.push_back(*element_offset);
        DynamicDataTypeComponent descriptor = component(
            id + std::format("element-descriptor-{}", index), "Provider Element Descriptor",
            "ghidra.dynamic.wevt_element_descriptor", "Provider Element Descriptor",
            static_cast<std::uint32_t>(20U + index * 8U), 8U);
        append(descriptor.children,
               component(id + std::format("element-offset-{}", index), "Provider element offset",
                         "type.uint4", "dword", 0U, 4U, decimal(*element_offset)),
               remaining_nodes, descriptor.children_truncated);
        append(descriptor.children,
               component(id + std::format("element-unknown-{}", index), "Unknown", "type.uint4",
                         "dword", 4U, 4U, decimal(*read_u32(bytes, offset + 4U, context.big_endian))),
               remaining_nodes, descriptor.children_truncated);
        if (!reserve_node(remaining_nodes, provider.children_truncated))
            break;
        provider.children.push_back(std::move(descriptor));
    }
    const auto unknown_start = descriptor_offset + static_cast<std::size_t>(*element_count) * 8U;
    if (*unknown_count != 0U)
        append(provider.children,
               component(id + "unknown-dwords", "Unknown 32-bit values", "type.uint4", "dword",
                         static_cast<std::uint32_t>(unknown_start), *unknown_count * 4U),
               remaining_nodes, provider.children_truncated);
    if (provider.children_truncated || provider.children.size() != 5U + *element_count + (*unknown_count != 0U))
        return std::unexpected("WEVT provider structure exceeds the bounded component-node budget");
    layout.components.push_back(std::move(provider));
    top_provider_offset += static_cast<std::size_t>(provider_structure_size);

    for (std::size_t index{}; index < element_offsets.size(); ++index) {
        const auto offset = static_cast<std::size_t>(element_offsets[index]);
        if (offset > *declared_size || *declared_size - offset < 8U)
            return std::unexpected("WEVT provider element is truncated before its signature and size");
        const auto element_size = read_u32(bytes, offset + 4U, context.big_endian);
        if (!element_size || *element_size < 8U || *element_size > *declared_size - offset)
            return std::unexpected("WEVT provider element has an invalid declared size");
        DynamicDataTypeComponent element = component(
            id + std::format("element-{}", index), "ProviderElement_" + std::to_string(index),
            "ghidra.dynamic.wevt_element", "WEVT provider element", static_cast<std::uint32_t>(offset),
            *element_size);
        const auto signature = std::string(bytes.begin() + static_cast<std::ptrdiff_t>(offset),
                                           bytes.begin() + static_cast<std::ptrdiff_t>(offset + 4U));
        append(element.children,
               component(id + std::format("element-signature-{}", index), "Signature", "type.uint1", "byte",
                         0U, 4U, signature),
               remaining_nodes, element.children_truncated);
        append(element.children,
               component(id + std::format("element-size-{}", index), "Size", "type.uint4", "dword", 4U, 4U,
                         decimal(*element_size)),
               remaining_nodes, element.children_truncated);
        if (*element_size > 8U)
            append(element.children,
                   component(id + std::format("element-payload-{}", index), "Payload", "type.uint1", "byte",
                             8U, *element_size - 8U),
                   remaining_nodes, element.children_truncated);
        if (!reserve_node(remaining_nodes, layout.components_truncated))
            return std::unexpected("WEVT resource exceeds the bounded component-node budget");
        layout.components.push_back(std::move(element));
    }
    return layout;
}

struct SignedLeb128Value final {
    std::int64_t value{};
    std::size_t length{};
};

/// Decodes one bounded signed LEB128 value used by Android's packed APS2 relocation stream.
[[nodiscard]] std::expected<SignedLeb128Value, std::string> read_signed_leb128(
    std::span<const std::uint8_t> bytes, std::size_t& cursor) {
    std::uint64_t raw{};
    unsigned shift{};
    for (std::size_t index{}; index < 10U; ++index) {
        if (cursor >= bytes.size())
            return std::unexpected("Android APS2 stream ends inside a signed LEB128 value");
        const auto byte = bytes[cursor++];
        const auto payload = static_cast<std::uint8_t>(byte & 0x7fU);
        if (shift == 63U) {
            if (payload != 0U && payload != 1U && payload != 0x7eU && payload != 0x7fU)
                return std::unexpected("Android APS2 signed LEB128 value overflows 64 bits");
            raw |= static_cast<std::uint64_t>(payload & 1U) << 63U;
        }
        else {
            raw |= static_cast<std::uint64_t>(payload) << shift;
        }
        shift += 7U;
        if ((byte & 0x80U) != 0U)
            continue;
        if (index == 9U && (payload & 0x40U) != 0U)
            raw |= std::uint64_t{1U} << 63U;
        if (shift < 64U && (byte & 0x40U) != 0U)
            raw |= (~std::uint64_t{}) << shift;
        return SignedLeb128Value{std::bit_cast<std::int64_t>(raw), index + 1U};
    }
    return std::unexpected("Android APS2 signed LEB128 value is longer than ten bytes");
}

/// Resolves packed Android APS2 relocation groups, including the flag-controlled repeated values.
[[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> resolve_android_elf_relocations(
    const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
    constexpr std::array<std::uint8_t, 4U> signature{'A', 'P', 'S', '2'};
    if (bytes.size() < signature.size() || !std::equal(signature.begin(), signature.end(), bytes.begin()))
        return std::unexpected("Android ELF relocation table does not start with the APS2 signature");
    const auto id = std::string{context.data_type_id} + ".dynamic.android-relocations.";
    auto remaining_nodes = context.maximum_component_nodes;
    DynamicDataTypeLayout layout{.display_name = "AndroidElfRelocationTable", .byte_length = 4U, .alignment = 1U};
    layout.components.push_back(component(id + "format", "format", "type.uint1", "byte", 0U, 4U, "APS2"));

    std::size_t cursor{4U};
    const auto read_root_value = [&](std::string suffix, std::string name,
                                     std::size_t& input_cursor) -> std::expected<void, std::string> {
        const auto start = input_cursor;
        const auto decoded = read_signed_leb128(bytes, input_cursor);
        if (!decoded)
            return std::unexpected(decoded.error());
        if (input_cursor - start != decoded->length)
            return std::unexpected("Android APS2 decoder returned an inconsistent LEB128 extent");
        layout.components.push_back(component(
            id + suffix, std::move(name), "ghidra.dynamic.signed_leb128", "Signed LEB128",
            static_cast<std::uint32_t>(start), static_cast<std::uint32_t>(decoded->length),
            std::to_string(decoded->value)));
        return {};
    };
    auto root_count = read_signed_leb128(bytes, cursor);
    if (!root_count || root_count->value < 0 || root_count->value > 1000000)
        return std::unexpected("Android APS2 relocation count is invalid");
    layout.components.push_back(component(id + "count", "reloc_count", "ghidra.dynamic.signed_leb128",
                                          "Signed LEB128", 4U,
                                          static_cast<std::uint32_t>(root_count->length),
                                          std::to_string(root_count->value)));
    const auto base_start = cursor;
    const auto base_offset = read_signed_leb128(bytes, cursor);
    if (!base_offset)
        return std::unexpected(base_offset.error());
    layout.components.push_back(component(id + "base", "reloc_baseOffset", "ghidra.dynamic.signed_leb128",
                                          "Signed LEB128", static_cast<std::uint32_t>(base_start),
                                          static_cast<std::uint32_t>(base_offset->length),
                                          std::to_string(base_offset->value)));
    auto remaining_relocations = root_count->value;
    std::size_t group_index{};
    while (remaining_relocations > 0) {
        const auto group_start = cursor;
        auto group = component(id + std::format("group-{}", group_index),
                               "reloc_group_" + std::to_string(group_index),
                               "ghidra.dynamic.android_relocation_group", "AndroidElfRelocationGroup", 0U, 0U);
        if (!reserve_node(remaining_nodes, group.children_truncated))
            return std::unexpected("Android APS2 relocation stream exceeds the bounded component-node budget");
        const auto add_group_value = [&](std::string suffix, std::string name,
                                         std::size_t& input_cursor) -> std::expected<std::int64_t, std::string> {
            const auto start = input_cursor;
            const auto decoded = read_signed_leb128(bytes, input_cursor);
            if (!decoded)
                return std::unexpected(decoded.error());
            append(group.children,
                   component(id + std::format("group-{}-{}", group_index, suffix), std::move(name),
                             "ghidra.dynamic.signed_leb128", "Signed LEB128",
                             static_cast<std::uint32_t>(start - group_start),
                             static_cast<std::uint32_t>(decoded->length), std::to_string(decoded->value)),
                   remaining_nodes, group.children_truncated);
            if (group.children_truncated)
                return std::unexpected("Android APS2 relocation group exceeds the bounded component-node budget");
            return decoded->value;
        };
        const auto group_size = add_group_value("size", "group_size", cursor);
        const auto group_flags = add_group_value("flags", "group_flags", cursor);
        if (!group_size || !group_flags || *group_size <= 0 || *group_size > remaining_relocations ||
            *group_flags < 0)
            return std::unexpected("Android APS2 relocation group has invalid size or flags");
        const auto flags = static_cast<std::uint64_t>(*group_flags);
        constexpr std::uint64_t grouped_by_info{1U};
        constexpr std::uint64_t grouped_by_delta{2U};
        constexpr std::uint64_t grouped_by_addend{4U};
        constexpr std::uint64_t group_has_addend{8U};
        const bool same_info = (flags & grouped_by_info) != 0U;
        const bool same_delta = (flags & grouped_by_delta) != 0U;
        const bool same_addend = (flags & grouped_by_addend) != 0U;
        const bool has_addend = (flags & group_has_addend) != 0U;
        if (same_delta) {
            const auto offset_delta = add_group_value("offset-delta", "group_offsetDelta", cursor);
            if (!offset_delta)
                return std::unexpected(offset_delta.error());
        }
        if (same_info) {
            const auto info = add_group_value("info", "group_info", cursor);
            if (!info)
                return std::unexpected(info.error());
        }
        if (same_addend && has_addend) {
            const auto addend = add_group_value("addend", "group_addend", cursor);
            if (!addend)
                return std::unexpected(addend.error());
        }
        const bool no_individual_values = same_delta && same_info && (!has_addend || same_addend);
        if (!no_individual_values) {
            for (std::int64_t relocation{}; relocation < *group_size; ++relocation) {
                if (!same_delta) {
                    const auto delta = add_group_value("offset-" + std::to_string(relocation),
                                                      "reloc_offset_" + std::to_string(relocation), cursor);
                    if (!delta)
                        return std::unexpected(delta.error());
                }
                if (!same_info) {
                    const auto info = add_group_value("info-" + std::to_string(relocation),
                                                      "reloc_info_" + std::to_string(relocation), cursor);
                    if (!info)
                        return std::unexpected(info.error());
                }
                if (has_addend && !same_addend) {
                    const auto addend = add_group_value("addend-" + std::to_string(relocation),
                                                        "reloc_addend_" + std::to_string(relocation), cursor);
                    if (!addend)
                        return std::unexpected(addend.error());
                }
            }
        }
        group.length = static_cast<std::uint32_t>(cursor - group_start);
        group.offset = static_cast<std::uint32_t>(group_start);
        layout.components.push_back(std::move(group));
        remaining_relocations -= *group_size;
        ++group_index;
    }
    layout.byte_length = static_cast<std::uint32_t>(cursor);
    return layout;
}

} // namespace

/// Creates the shared registry of native Ghidra dynamic datatype providers.
/// Creates the immutable GZF provider catalog shared by datatype extraction and generic Listing resolution.
/// @return A process-shared registry with the structural dynamic datatypes supported by this GZF port.
export [[nodiscard]] std::shared_ptr<const core::DynamicDataTypeRegistry> dynamic_data_type_registry() {
    static const auto registry = [] {
        auto result = std::make_shared<core::DynamicDataTypeRegistry>();
        const auto add = [&](std::string provider_id, GzfDynamicLayoutResolver resolver,
                             std::size_t maximum_read_size = core::maximum_dynamic_data_type_read_size) {
            auto provider = std::make_shared<GzfRegisteredDynamicDataType>(
                std::move(provider_id), maximum_read_size, std::move(resolver));
            if (const auto registered = result->register_type(std::move(provider)); !registered)
                throw std::logic_error(registered.error());
        };
        if (const auto added = result->register_type(std::make_shared<PeX64UnwindInfoDynamicDataType>()); !added)
            throw std::logic_error(added.error());
        if (const auto added = result->register_type(std::make_shared<DialogResourceDynamicDataType>()); !added)
            throw std::logic_error(added.error());
        if (const auto added = result->register_type(std::make_shared<MenuResourceDynamicDataType>()); !added)
            throw std::logic_error(added.error());
        if (const auto added = result->register_type(std::make_shared<PeRichTableDynamicDataType>()); !added)
            throw std::logic_error(added.error());
        add("ghidra.app.util.datatype.microsoft.GroupIconResourceDataType", resolve_group_icon);
        add("ghidra.app.util.datatype.microsoft.MUIResourceDataType", resolve_mui_resource);
        add("ghidra.app.util.datatype.microsoft.RTTI0DataType", resolve_rtti0, 2048U);
        add("ghidra.app.util.datatype.microsoft.RTTI1DataType", resolve_rtti1, 28U);
        add("ghidra.app.util.datatype.microsoft.RTTI2DataType", resolve_rtti2);
        add("ghidra.app.util.datatype.microsoft.RTTI3DataType", resolve_rtti3, 16U);
        add("ghidra.app.util.datatype.microsoft.RTTI4DataType", resolve_rtti4, 20U);
        add("ghidra.program.model.data.RepeatedStringDataType", resolve_repeated_string);
        add("ghidra.program.model.data.BitmapResourceDataType",
            [](const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
                return resolve_bitmap_resource(context, bytes, false, false);
            });
        add("ghidra.program.model.data.IconResourceDataType",
            [](const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
                return resolve_bitmap_resource(context, bytes, true, true);
            });
        add("ghidra.program.model.data.IconMaskResourceDataType",
            [](const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) {
                return resolve_bitmap_resource(context, bytes, true, true);
            });
        add("ghidra.app.util.datatype.microsoft.WEVTResourceDataType", resolve_wevt_resource);
        add("ghidra.app.util.bin.format.elf.AndroidElfRelocationTableDataType",
            resolve_android_elf_relocations);
        return std::shared_ptr<const core::DynamicDataTypeRegistry>{std::move(result)};
    }();
    return registry;
}

export struct GzfMaterializedDynamicDataType final {
    /// Supporting concrete arrays and nested structures emitted before the address-specific root.
    std::vector<core::DataTypeDescriptor> supporting_types;
    /// Ordinary fixed-layout structure for one resolved memory instance.
    core::DataTypeDescriptor root;
};

/// Assigns readable C++ type names and adds an ordinal only when its output scope has a real name collision.
export class GzfDynamicTypeNameAllocator final {
public:
    /// Returns one unique readable C++ name for a newly emitted supporting descriptor in this scope.
    /// @param base_name Readable family-and-role name without a generated hash suffix.
    /// @return The base name, or a readable layout ordinal when another layout already owns that name.
    [[nodiscard]] std::string allocate(std::string base_name) {
        if (base_name.empty())
            base_name = "dynamic_type_layout";
        // Keep generated collision names disjoint from a Ghidra role that already ends with the same pattern.
        const auto layout_marker = base_name.rfind("_layout");
        if (layout_marker != std::string::npos && layout_marker + 7U < base_name.size() &&
            std::ranges::all_of(std::string_view{base_name}.substr(layout_marker + 7U), [](const char character) {
                return character >= '0' && character <= '9';
            }))
            base_name += "_type";

        const auto [suffix, inserted] = next_layout_suffix_by_name_.try_emplace(base_name, 2U);
        if (inserted)
            return base_name;
        return base_name + "_layout" + std::to_string(suffix->second++);
    }

private:
    /// Next ordinal for a base role; only one bounded string key is retained per distinct supporting name.
    std::unordered_map<std::string, std::size_t> next_layout_suffix_by_name_;
};

/// Maximum number of distinct supporting layouts retained for interning across all dynamic source files in one GZF import.
export inline constexpr std::size_t maximum_gzf_dynamic_supporting_layouts{65'536U};

/// Reserves one primary layout per bounded component, one storage layout for each empty nested structure, and a
/// synthetic fixed-prefix header before admitting another interned instance.
export inline constexpr std::size_t maximum_gzf_dynamic_supporting_layouts_per_instance{
    core::maximum_dynamic_data_type_component_nodes * 2U + 1U};

/// Reports whether one more address-backed instance can use the import's bounded cross-instance layout index.
/// @param current_layout_count Number of distinct supporting descriptors already retained for deduplication.
/// @return True when one maximum-sized instance still fits under the fixed import-wide memory bound.
export [[nodiscard]] inline bool gzf_dynamic_interning_budget_available(std::size_t current_layout_count) noexcept {
    return current_layout_count <= maximum_gzf_dynamic_supporting_layouts -
                                      maximum_gzf_dynamic_supporting_layouts_per_instance;
}

namespace {

/// Stable two-lane fingerprint used for reusable layouts; input is length-delimited to avoid ambiguous encodings.
class DynamicLayoutFingerprint final {
public:
    /// Adds one integer in a platform-independent little-endian byte order.
    /// @param value Unsigned value to append to the fingerprint stream.
    void add(std::uint64_t value) noexcept {
        for (std::size_t index{}; index < sizeof(value); ++index) {
            const auto byte = static_cast<std::uint8_t>(value >> (index * 8U));
            first_ = (first_ ^ byte) * 1099511628211ULL;
            second_ ^= static_cast<std::uint64_t>(byte) + 0x9e3779b97f4a7c15ULL + (second_ << 6U) + (second_ >> 2U);
            second_ *= 0xbf58476d1ce4e5b9ULL;
        }
    }

    /// Adds a length-prefixed byte string so adjacent values cannot alias by concatenation.
    /// @param value UTF-8 or opaque bytes whose exact contents are part of the layout identity.
    void add(std::string_view value) noexcept {
        add(static_cast<std::uint64_t>(value.size()));
        for (const unsigned char byte : value) {
            first_ = (first_ ^ byte) * 1099511628211ULL;
            second_ ^= static_cast<std::uint64_t>(byte) + 0x9e3779b97f4a7c15ULL + (second_ << 6U) + (second_ >> 2U);
            second_ *= 0xbf58476d1ce4e5b9ULL;
        }
    }

    /// Returns both deterministic 64-bit lanes as a fixed-width hexadecimal suffix.
    /// @return Thirty-two lowercase hexadecimal digits stable across processes and machines.
    [[nodiscard]] std::string text() const {
        return std::format("{:016x}{:016x}", first_, second_);
    }

private:
    /// FNV-1a lane for inexpensive deterministic byte mixing.
    std::uint64_t first_{14695981039346656037ULL};
    /// Independent avalanche lane that lowers the probability of accidental layout-name collisions.
    std::uint64_t second_{0x6a09e667f3bcc909ULL};
};

/// Converts an untrusted display name into a stable C++ identifier fragment.
[[nodiscard]] std::string dynamic_cpp_identifier(std::string_view text) {
    std::string result;
    result.reserve(text.size() + 1U);
    for (const auto character : text) {
        const auto value = static_cast<unsigned char>(character);
        result.push_back((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
                                 (value >= '0' && value <= '9') || value == '_'
                             ? static_cast<char>(value)
                             : '_');
    }
    if (result.empty())
        result = "component";
    if (result.front() >= '0' && result.front() <= '9')
        result.insert(result.begin(), '_');
    return result;
}

/// Maps Ghidra's simple provider spellings to canonical ReCode primitive identities.
[[nodiscard]] std::optional<std::string> dynamic_primitive_type(
    const core::DynamicDataTypeComponent& component) {
    if (component.type_id.starts_with("type."))
        return component.type_id;
    const auto& name = component.type_name;
    if (name == "byte" || name == "byte:4" || name == "UNW_FLAGS:5" || name == "UNWIND_CODE_OPCODE:4")
        return "type.uint1";
    if (name == "word" || name == "short" || name == "Alignment")
        return name == "short" ? "type.int2" : "type.uint2";
    if (name == "dword" || name == "IBO32")
        return "type.uint4";
    if (name == "qword")
        return "type.uint8";
    if (name == "Unicode" && component.length >= 2U && component.length % 2U == 0U)
        return std::nullopt;
    return std::nullopt;
}

/// Returns true for provider components whose children are ordered elements of one concrete array instance.
[[nodiscard]] bool dynamic_component_is_array(const core::DynamicDataTypeComponent& component) {
    if (component.children.empty())
        return false;
    for (std::size_t index{}; index < component.children.size(); ++index)
        if (component.children[index].name != "[" + std::to_string(index) + "]")
            return false;
    return true;
}

/// Builds the ordinary datatype graph from a provider's bounded per-instance component tree.
class GzfDynamicDataTypeLowerer final {
public:
    /// Initializes a per-instance lowering pass with a stable family identity for reusable child types.
    /// @param root_id Unique identity for this address-specific root.
    /// @param root_name C++ spelling for the address-specific root.
    /// @param namespace_name Imported namespace for all emitted descriptors.
    /// @param family_id Stable identity shared by all addresses in one generated dynamic-type file.
    /// @param family_name Readable provider type name used for reusable supporting-type declarations.
    GzfDynamicDataTypeLowerer(std::string root_id, std::string root_name, std::string namespace_name,
                              std::string family_id, std::string family_name,
                              bool defer_supporting_type_name_allocation)
        : root_id_(std::move(root_id)), root_name_(std::move(root_name)),
          namespace_name_(std::move(namespace_name)), family_id_(std::move(family_id)),
          family_name_(std::move(family_name)),
          defer_supporting_type_name_allocation_(defer_supporting_type_name_allocation) {
        if (family_id_.empty())
            family_id_ = root_id_;
        if (family_name_.empty())
            family_name_ = root_name_;
        DynamicLayoutFingerprint family_fingerprint;
        family_fingerprint.add(family_id_);
        family_fingerprint.add(family_name_);
        family_identity_ = family_fingerprint.text();
    }

    [[nodiscard]] std::expected<GzfMaterializedDynamicDataType, std::string> lower(
        const core::DynamicDataTypeLayout& layout) {
        if (layout.components_truncated)
            return std::unexpected("The dynamic datatype component tree is truncated and cannot become an ordinary type");
        GzfMaterializedDynamicDataType result;
        result.root = core::DataTypeDescriptor{
            .id = root_id_, .name = root_name_, .namespace_name = namespace_name_,
            .kind = core::DataTypeKind::structure, .size = layout.byte_length, .alignment = layout.alignment,
            .source_archive = std::string{"ghidra.gzf"},
        };
        if (layout.components.empty() && layout.byte_length != 0U) {
            auto storage = make_byte_array(root_id_ + ".storage", root_name_ + "_storage", layout.byte_length);
            const auto storage_id = add_supporting_type(result.supporting_types, std::move(storage), "storage");
            result.root.fields.push_back(core::DataTypeField{
                .id = root_id_ + ".field.storage", .name = "storage", .type_id = storage_id,
                .offset = 0U, .length = layout.byte_length, .ordinal = 0U,
            });
        } else {
            // A fixed prefix before a provider-described array is invariant in shape for that family and can be
            // represented once, while an already explicit aggregate is left intact to avoid another wrapper.
            const auto components = factor_fixed_prefix(layout.components);
            const auto fields = append_fields(result.root.fields, result.supporting_types, components,
                                              root_id_, root_name_, layout.byte_length);
            if (!fields)
                return std::unexpected(fields.error());
        }
        core::resolve_data_type_field_names(result.root);
        return result;
    }

private:
    /// Carries either one emitted graph edge identity or a bounded lowering diagnostic.
    struct TypeIdentityResult final {
        std::string value;
        std::string error;
        [[nodiscard]] explicit operator bool() const noexcept { return error.empty(); }
    };

    [[nodiscard]] core::DataTypeDescriptor make_byte_array(
        std::string id, std::string name, std::uint32_t length) const {
        return core::DataTypeDescriptor{
            .id = std::move(id), .name = std::move(name), .kind = core::DataTypeKind::array,
            .size = length, .alignment = 1U, .element_type = "type.uint1", .element_count = length,
            .source_archive = std::string{"ghidra.gzf"},
        };
    }

    [[nodiscard]] std::string next_type_id(std::string_view role) {
        return root_id_ + "." + std::string{role} + "." + std::to_string(next_type_++);
    }

    /// Hashes every layout-relevant property while excluding component roles and generated C++ names.
    /// @param type Supporting descriptor whose C++ layout will be materialized.
    /// @return Full deterministic fingerprint of the concrete structure or array layout.
    [[nodiscard]] static std::string layout_fingerprint(const core::DataTypeDescriptor& type) {
        DynamicLayoutFingerprint fingerprint;
        fingerprint.add(static_cast<std::uint64_t>(type.kind));
        fingerprint.add(type.size);
        fingerprint.add(type.alignment);
        fingerprint.add(type.signed_value ? 1U : 0U);
        fingerprint.add(type.element_type);
        fingerprint.add(type.element_count);
        fingerprint.add(static_cast<std::uint64_t>(type.fields.size()));
        for (const auto& field : type.fields) {
            fingerprint.add(field.name);
            fingerprint.add(field.type_id);
            fingerprint.add(field.offset);
            fingerprint.add(field.length);
            fingerprint.add(field.bit_offset);
            fingerprint.add(field.bit_size);
            fingerprint.add(field.ordinal);
            fingerprint.add(field.comment);
        }
        return fingerprint.text();
    }

    /// Assigns a family-scoped stable identity and appends one supporting layout once per lowering pass.
    /// @param supporting_types Per-instance descriptors emitted before the root type.
    /// @param type Candidate array or nested structure to intern.
    /// @param role Component path used only to create a readable base C++ name.
    /// @return Canonical type identity safe to reference from the containing descriptor.
    [[nodiscard]] std::string add_supporting_type(
        std::vector<core::DataTypeDescriptor>& supporting_types, core::DataTypeDescriptor type,
        std::string_view role) {
        const auto shape = layout_fingerprint(type);
        type.id = "ghidra.dynamic.shared." + family_identity_ + "." + shape;
        const auto readable_name = dynamic_cpp_identifier(family_name_) + "_" + dynamic_cpp_identifier(role);
        for (std::size_t index{}; index < type.fields.size(); ++index)
            type.fields[index].id = type.id + ".field." + std::to_string(index);
        const auto id = type.id;
        if (supporting_type_ids_.emplace(id).second) {
            type.name = defer_supporting_type_name_allocation_
                            ? readable_name
                            : supporting_type_names_.allocate(readable_name);
            supporting_types.push_back(std::move(type));
        }
        return id;
    }

    /// Wraps fixed fields before the first provider array as a composable header descriptor when they are not grouped.
    /// @param components Ordered top-level components from one bounded dynamic layout.
    /// @return Original components or a bounded copy with one synthetic fixed-prefix component at the front.
    [[nodiscard]] std::vector<core::DynamicDataTypeComponent> factor_fixed_prefix(
        std::span<const core::DynamicDataTypeComponent> components) const {
        std::vector<core::DynamicDataTypeComponent> transformed;
        const auto array = std::ranges::find_if(components, dynamic_component_is_array);
        if (array == components.end() || array == components.begin() || array->offset == 0U)
            return std::vector<core::DynamicDataTypeComponent>{components.begin(), components.end()};

        const auto prefix_count = static_cast<std::size_t>(std::distance(components.begin(), array));
        const auto prefix = components.first(prefix_count);
        const bool already_aggregated = prefix.size() == 1U && prefix.front().offset == 0U &&
                                        prefix.front().length == array->offset && !prefix.front().children.empty();
        if (already_aggregated)
            return std::vector<core::DynamicDataTypeComponent>{components.begin(), components.end()};
        for (const auto& component : prefix)
            if (component.offset > array->offset || component.length > array->offset - component.offset)
                return std::vector<core::DynamicDataTypeComponent>{components.begin(), components.end()};

        core::DynamicDataTypeComponent header{
            .id = "dynamic.fixed_prefix",
            .name = "Header",
            .type_id = "ghidra.dynamic.fixed_prefix",
            .type_name = "Header",
            .offset = 0U,
            .length = array->offset,
        };
        header.children.assign(prefix.begin(), prefix.end());
        transformed.reserve(components.size() - prefix_count + 1U);
        transformed.push_back(std::move(header));
        transformed.insert(transformed.end(), array, components.end());
        return transformed;
    }

    [[nodiscard]] std::string nested_type_name(std::string_view owner, std::string_view component_name) const {
        return dynamic_cpp_identifier(owner) + "_" + dynamic_cpp_identifier(component_name);
    }

    [[nodiscard]] std::expected<void, std::string> append_fields(
        std::vector<core::DataTypeField>& fields, std::vector<core::DataTypeDescriptor>& supporting_types,
        std::span<const core::DynamicDataTypeComponent> components, std::string_view owner_id,
        std::string_view owner_name, std::uint32_t owner_size) {
        std::uint32_t ordinal{};
        for (const auto& component : components) {
            if (component.length == 0U)
                continue;
            if (component.offset > owner_size || component.length > owner_size - component.offset)
                return std::unexpected("A dynamic datatype field exceeds its containing ordinary type");
            std::string type_id;
            if (dynamic_component_is_array(component)) {
                const auto& element = component.children.front();
                auto element_id = materialize_component_type(element, supporting_types, owner_name,
                                                             component.name + "_element");
                if (!element_id)
                    return std::unexpected(element_id.error);
                const auto element_count = static_cast<std::uint32_t>(component.children.size());
                if (element_count == 0U || component.length % element_count != 0U)
                    return std::unexpected("A dynamic datatype array has an invalid element extent");
                const auto element_length = component.length / element_count;
                const auto element_descriptor = std::ranges::find(
                    supporting_types, element_id.value, &core::DataTypeDescriptor::id);
                const auto element_alignment = element_descriptor == supporting_types.end()
                                                  ? std::max<std::uint32_t>(1U, element_length)
                                                  : std::max<std::uint32_t>(1U, element_descriptor->alignment);
                auto array = core::DataTypeDescriptor{
                    .id = next_type_id("array"),
                    .name = nested_type_name(owner_name, component.name + "_array"),
                    .kind = core::DataTypeKind::array,
                    .size = component.length,
                    .alignment = std::has_single_bit(element_alignment) ? element_alignment : 1U,
                    .element_type = element_id.value,
                    .element_count = element_count,
                    .source_archive = std::string{"ghidra.gzf"},
                };
                type_id = add_supporting_type(supporting_types, std::move(array), component.name + "_array");
            } else if (!component.children.empty()) {
                auto nested_id = materialize_component_type(component, supporting_types, owner_name, component.name);
                if (!nested_id)
                    return std::unexpected(nested_id.error);
                type_id = std::move(nested_id.value);
            } else {
                const auto primitive = dynamic_primitive_type(component);
                if (primitive && component.bit_size != 0U) {
                    type_id = *primitive;
                } else if (primitive && component.length == primitive_width(*primitive)) {
                    type_id = *primitive;
                } else if (component.type_name == "Unicode" && component.length % 2U == 0U) {
                    auto array = core::DataTypeDescriptor{
                        .id = next_type_id("unicode"),
                        .name = nested_type_name(owner_name, component.name),
                        .kind = core::DataTypeKind::array,
                        .size = component.length,
                        .alignment = 2U,
                        .element_type = "type.uint2",
                        .element_count = component.length / 2U,
                        .source_archive = std::string{"ghidra.gzf"},
                    };
                    type_id = add_supporting_type(supporting_types, std::move(array), component.name);
                } else {
                    const auto byte_width = primitive ? primitive_width(*primitive) : 1U;
                    if (component.length % byte_width != 0U)
                        return std::unexpected("A dynamic datatype scalar has an incompatible byte extent");
                    auto array = core::DataTypeDescriptor{
                        .id = next_type_id("bytes"),
                        .name = nested_type_name(owner_name, component.name),
                        .kind = core::DataTypeKind::array,
                        .size = component.length,
                        .alignment = byte_width,
                        .element_type = primitive.value_or("type.uint1"),
                        .element_count = component.length / byte_width,
                        .source_archive = std::string{"ghidra.gzf"},
                    };
                    type_id = add_supporting_type(supporting_types, std::move(array), component.name);
                }
            }
            fields.push_back(core::DataTypeField{
                .id = std::string{owner_id} + ".field." + std::to_string(ordinal),
                .name = component.name,
                .type_id = std::move(type_id),
                .offset = component.offset,
                .length = component.length,
                .bit_offset = component.bit_offset,
                .bit_size = component.bit_size,
                .ordinal = ordinal++,
                .comment = component.comment,
            });
        }
        return {};
    }

    [[nodiscard]] TypeIdentityResult materialize_component_type(
        const core::DynamicDataTypeComponent& component, std::vector<core::DataTypeDescriptor>& supporting_types,
        std::string_view owner_name, std::string_view role) {
        if (component.children_truncated)
            return {{}, "A nested dynamic datatype component is truncated"};
        const auto primitive = dynamic_primitive_type(component);
        if (component.children.empty() && primitive && component.length == primitive_width(*primitive))
            return {*primitive, {}};
        if (component.length == 0U)
            return {{}, "A zero-length dynamic datatype component cannot define an ordinary type"};
        core::DataTypeDescriptor nested{
            .id = next_type_id("nested"),
            .name = nested_type_name(owner_name, role),
            .namespace_name = namespace_name_,
            .kind = core::DataTypeKind::structure,
            .size = component.length,
            .alignment = 1U,
            .source_archive = std::string{"ghidra.gzf"},
        };
        const auto fields = append_fields(nested.fields, supporting_types, component.children,
                                          nested.id, nested.name, nested.size);
        if (!fields)
            return {{}, fields.error()};
        if (nested.fields.empty()) {
            auto storage = make_byte_array(nested.id + ".storage", nested.name + "_storage", nested.size);
            const auto storage_id = add_supporting_type(supporting_types, std::move(storage), "storage");
            nested.fields.push_back(core::DataTypeField{
                .id = nested.id + ".field.storage", .name = "storage", .type_id = storage_id,
                .offset = 0U, .length = nested.size, .ordinal = 0U,
            });
        }
        core::resolve_data_type_field_names(nested);
        const auto id = add_supporting_type(supporting_types, std::move(nested), role);
        return {id, {}};
    }

    [[nodiscard]] static std::uint32_t primitive_width(std::string_view type_id) noexcept {
        if (type_id.ends_with("uint1") || type_id.ends_with("int1"))
            return 1U;
        if (type_id.ends_with("uint2") || type_id.ends_with("int2"))
            return 2U;
        if (type_id.ends_with("uint4") || type_id.ends_with("int4") || type_id.ends_with("float4"))
            return 4U;
        if (type_id.ends_with("uint8") || type_id.ends_with("int8") || type_id.ends_with("float8"))
            return 8U;
        return 1U;
    }

    std::string root_id_;
    std::string root_name_;
    std::string namespace_name_;
    /// Stable source-type family key; address-specific roots intentionally do not participate in this identity.
    std::string family_id_;
    /// Human-readable dynamic source type name shared by every address-backed instance.
    std::string family_name_;
    /// Full family digest used in identities to prevent same-name provider groups from colliding.
    std::string family_identity_;
    /// Interned names are assigned once at file scope, avoiding re-suffixing per-instance ordinals.
    bool defer_supporting_type_name_allocation_{};
    std::uint32_t next_type_{};
    /// Per-instance guard; the migration stage separately prevents re-emitting a shared descriptor across addresses.
    std::unordered_set<std::string> supporting_type_ids_;
    /// Bounds local name collision state by the maximum layouts emitted from one provider instance.
    GzfDynamicTypeNameAllocator supporting_type_names_;
};

} // namespace

/// Converts one resolved Ghidra dynamic layout into an ordinary descriptor graph for one saved address instance.
/// The returned descriptors are fixed-size snapshots; the original dynamic provider remains available separately.
/// @param layout Validated components from the provider registry.
/// @param instance_id Stable ReCode identity unique to the address-backed instance.
/// @param instance_name Generated type name, normally the source datatype name followed by its address.
/// @param namespace_name Original imported namespace, if any.
/// @param family_id Stable identity shared by address-specific instances of one imported dynamic datatype.
/// @param family_name Readable source datatype name used to name reusable supporting layouts.
/// @return Supporting nested types and the fixed-layout root, or a diagnostic for incomplete/unrepresentable layouts.
export [[nodiscard]] std::expected<GzfMaterializedDynamicDataType, std::string> materialize_dynamic_data_type_layout(
    const core::DynamicDataTypeLayout& layout, std::string instance_id, std::string instance_name,
    std::string namespace_name = {}, std::string family_id = {}, std::string family_name = {},
    bool defer_supporting_type_name_allocation = false) {
    if (layout.byte_length == 0U || !std::has_single_bit(layout.alignment))
        return std::unexpected("A dynamic datatype instance has an invalid size or alignment");
    return GzfDynamicDataTypeLowerer{std::move(instance_id), std::move(instance_name), std::move(namespace_name),
                                     std::move(family_id), std::move(family_name),
                                     defer_supporting_type_name_allocation}.lower(layout);
}

} // namespace recode::services::migrators::ghidra::gzf
