// Module purpose: This module provides native implementations of Ghidra DynamicDataType layouts used by GZF imports.
// It owns byte parsing and provider registration so RPC composition depends only on the core domain contract.
export module recode.services.migrators.ghidra.gzf.dynamic_data_types;

import recode.core.dynamic_data_type;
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

} // namespace

/// Creates the shared registry of native Ghidra dynamic datatype providers.
/// Creates the immutable GZF provider catalog shared by datatype extraction and generic Listing resolution.
/// @return A process-shared registry with the structural dynamic datatypes supported by this GZF port.
export [[nodiscard]] std::shared_ptr<const core::DynamicDataTypeRegistry> dynamic_data_type_registry() {
    static const auto registry = [] {
        auto result = std::make_shared<core::DynamicDataTypeRegistry>();
        if (const auto added = result->register_type(std::make_shared<PeX64UnwindInfoDynamicDataType>()); !added)
            throw std::logic_error(added.error());
        if (const auto added = result->register_type(std::make_shared<DialogResourceDynamicDataType>()); !added)
            throw std::logic_error(added.error());
        if (const auto added = result->register_type(std::make_shared<MenuResourceDynamicDataType>()); !added)
            throw std::logic_error(added.error());
        if (const auto added = result->register_type(std::make_shared<PeRichTableDynamicDataType>()); !added)
            throw std::logic_error(added.error());
        return std::shared_ptr<const core::DynamicDataTypeRegistry>{std::move(result)};
    }();
    return registry;
}

} // namespace recode::services::migrators::ghidra::gzf
