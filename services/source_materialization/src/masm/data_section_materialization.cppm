// Module purpose: Renders one original data-like image section as a standalone MASM data object with zero-width
// symbol labels and evidence-backed linker relocations. Runtime owns bounded fact capture and publication.
export module recode.source_materialization.masm.data_sections;

import std;
import recode.core.address;
import recode.core.diagnostics;

export namespace recode::source_materialization::masm::data_sections {

enum class SectionKind : std::uint8_t { writable, read_only };
enum class SymbolKind : std::uint8_t { global, function };
enum class RelocationEncoding : std::uint8_t { pointer, image_relative };

/// Storage format proven by comparing a reference target with its original encoded bytes.
struct ReferenceFieldEncoding final {
    std::uint8_t width{};
    RelocationEncoding encoding{RelocationEncoding::pointer};
};

/// Matches original bytes against supported x64 VA-pointer and PE RVA field encodings.
/// Unmatched values are deliberately left as original bytes; a reference alone does not prove a pointer slot.
[[nodiscard]] inline std::optional<ReferenceFieldEncoding>
match_reference_field_encoding(std::span<const std::uint8_t> bytes, std::uint64_t target_address,
                               std::uint64_t preferred_image_base, std::uint8_t pointer_size) noexcept {
    const auto read_little_endian = [](std::span<const std::uint8_t> value) {
        std::uint64_t result{};
        for (std::size_t index{}; index < value.size(); ++index)
            result |= static_cast<std::uint64_t>(value[index]) << (index * 8U);
        return result;
    };
    if (pointer_size == 8U && bytes.size() >= 8U && read_little_endian(bytes.first(8U)) == target_address)
        return ReferenceFieldEncoding{8U, RelocationEncoding::pointer};
    if (preferred_image_base != 0U && target_address >= preferred_image_base) {
        const auto rva = target_address - preferred_image_base;
        if (rva <= std::numeric_limits<std::uint32_t>::max() && bytes.size() >= 4U &&
            read_little_endian(bytes.first(4U)) == rva)
            return ReferenceFieldEncoding{4U, RelocationEncoding::image_relative};
    }
    return std::nullopt;
}

/// Converts an original section name to the deterministic file/segment suffix shared by runtime publication.
[[nodiscard]] inline std::string safe_section_file_stem(std::string_view name) {
    if (name.starts_with('.'))
        name.remove_prefix(1U);
    std::string result;
    result.reserve(name.size());
    for (const auto value : name) {
        const auto character = static_cast<unsigned char>(value);
        if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
            (character >= '0' && character <= '9') || character == '_')
            result.push_back(static_cast<char>(character));
        else if (result.empty() || result.back() != '_')
            result.push_back('_');
    }
    while (!result.empty() && result.back() == '_')
        result.pop_back();
    if (result.empty())
        result = "section";
    if (result.front() >= '0' && result.front() <= '9')
        result.insert(0U, "s_");
    return result;
}

/// One current link-visible symbol whose address lies in the captured section.
struct Symbol final {
    std::uint64_t offset{};
    std::string link_name;
    SymbolKind kind{SymbolKind::global};
    std::string display_name;
};

/// One reference-proven relocation field in the original byte stream.
struct Relocation final {
    std::uint64_t offset{};
    std::uint8_t width{};
    RelocationEncoding encoding{RelocationEncoding::pointer};
    std::string target_link_name;
    SymbolKind target_kind{SymbolKind::global};
    std::string target_display_name;
    std::int64_t addend{};
};

/// One known import address-table cell whose original bytes are intentionally retained in this milestone.
struct ImportSlot final {
    std::uint64_t offset{};
    std::uint8_t width{};
    std::string library_name;
    std::string api_name;
};

/// A reference-proven pointer field whose target is not yet available as a linkable symbol.
struct UnresolvedReferenceField final {
    std::uint64_t offset{};
    std::uint8_t width{};
    std::string description;
};

/// All bounded facts required to render one initialized data-like region.
struct Input final {
    std::string section_name;
    SectionKind kind{SectionKind::writable};
    core::Address start;
    /// Full section byte count; stream-only callers leave original_bytes empty and supply a ByteReader.
    std::size_t section_size{};
    std::vector<std::uint8_t> original_bytes;
    std::vector<Symbol> symbols;
    std::vector<Relocation> relocations;
    std::vector<ImportSlot> import_slots;
    std::vector<UnresolvedReferenceField> unresolved_reference_fields;
    std::uint8_t pointer_size{8U};
    std::size_t maximum_section_bytes{64U * 1024U * 1024U};
    std::size_t maximum_output_bytes{256U * 1024U * 1024U};
    std::size_t maximum_symbols{131'072U};
    std::size_t maximum_relocations{262'144U};
    std::size_t maximum_import_slots{131'072U};
};

/// Fills one caller-owned fixed-size byte window from an absolute section-relative offset.
using ByteReader = std::function<core::Result<void>(std::uint64_t, std::span<std::uint8_t>)>;

/// Appends one bounded text fragment to a staged file or another caller-owned sink.
using TextSink = std::function<bool(std::string_view)>;

/// MASM text and bounded diagnostics for one original section.
struct Output final {
    std::string relative_path;
    std::string content;
    std::vector<std::string> diagnostics;
    std::size_t raw_byte_count{};
    std::size_t relocation_count{};
    bool compile_ready{};
};

/// Streaming result that avoids retaining the complete section byte array and generated source text.
struct StreamSummary final {
    std::string relative_path;
    std::vector<std::string> diagnostics;
    std::size_t raw_byte_count{};
    std::size_t relocation_count{};
    std::size_t output_byte_count{};
    bool compile_ready{};
};

/// Database-free deterministic generator for standalone data-section MASM objects.
class MaterializationService final {
public:
    /// Renders one captured section without querying project state or performing filesystem I/O.
    [[nodiscard]] core::Result<Output> materialize(const Input& input) const {
        Output output;
        const auto section_size = input.section_size == 0U ? input.original_bytes.size() : input.section_size;
        if (input.original_bytes.size() != section_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                      "In-memory MASM input byte count does not match its section size"));
        const ByteReader reader = [&input](std::uint64_t offset, std::span<std::uint8_t> destination)
            -> core::Result<void> {
            if (offset > input.original_bytes.size() || destination.size() > input.original_bytes.size() - offset)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                          "MASM byte reader request exceeds the captured section"));
            std::ranges::copy(std::span<const std::uint8_t>{input.original_bytes}.subspan(
                                  static_cast<std::size_t>(offset), destination.size()),
                              destination.begin());
            return {};
        };
        const TextSink sink = [&output](std::string_view fragment) {
            output.content.append(fragment);
            return true;
        };
        const auto rendered = materialize_to(input, reader, sink);
        if (!rendered)
            return std::unexpected(rendered.error());
        output.relative_path = rendered->relative_path;
        output.diagnostics = rendered->diagnostics;
        output.raw_byte_count = rendered->raw_byte_count;
        output.relocation_count = rendered->relocation_count;
        output.compile_ready = rendered->compile_ready;
        return output;
    }

    /// Streams a section through a fixed 64 KiB byte window and a buffered text sink.
    /// @param input Section metadata and bounded symbol/reference overlays.
    /// @param read_bytes Indexed immutable-memory reader; each request is at most 64 KiB.
    /// @param write_text Staged-file writer; it receives buffered fragments rather than per-byte callbacks.
    /// @return Counts and concise diagnostics without retaining the full input bytes or output text.
    [[nodiscard]] core::Result<StreamSummary> materialize_to(const Input& input, const ByteReader& read_bytes,
                                                              const TextSink& write_text) const {
        const auto section_size = input.section_size == 0U ? input.original_bytes.size() : input.section_size;
        if (input.section_name.empty() || input.section_name.size() > 128U || input.start.space.empty() ||
            section_size == 0U || section_size > input.maximum_section_bytes || !read_bytes || !write_text ||
            (!input.original_bytes.empty() && input.original_bytes.size() != section_size) ||
            input.maximum_output_bytes == 0U || (input.pointer_size != 4U && input.pointer_size != 8U) ||
            input.symbols.size() > input.maximum_symbols || input.relocations.size() > input.maximum_relocations ||
            input.import_slots.size() > input.maximum_import_slots ||
            section_size - 1U > std::numeric_limits<std::uint64_t>::max() - input.start.offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                      "MASM data-section input has an invalid name, range, bytes, or limits"));

        StreamSummary output;
        const auto safe_section = safe_section_file_stem(input.section_name);
        output.relative_path = "asm/" + safe_section + ".asm";
        const auto extent = static_cast<std::uint64_t>(section_size);
        std::map<std::uint64_t, std::vector<const Symbol*>> symbols_at;
        std::map<std::string, std::uint64_t, std::less<>> defined_names;
        std::map<std::uint64_t, const Relocation*> relocations_at;
        std::map<std::uint64_t, const ImportSlot*> imports_at;
        std::map<std::uint64_t, const UnresolvedReferenceField*> unresolved_references_at;
        std::map<std::string, SymbolKind, std::less<>> external_names;

        for (const auto& symbol : input.symbols) {
            if (!valid_masm_identifier(symbol.link_name) || symbol.offset >= extent)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                          "MASM section symbol has an invalid name or lies outside the section"));
            if (const auto existing = defined_names.find(symbol.link_name); existing != defined_names.end()) {
                if (existing->second != symbol.offset)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                              "One MASM linker symbol is assigned to multiple section offsets"));
                continue;
            }
            defined_names.emplace(symbol.link_name, symbol.offset);
            symbols_at[symbol.offset].push_back(std::addressof(symbol));
        }
        for (auto& [offset, labels] : symbols_at) {
            static_cast<void>(offset);
            std::ranges::sort(labels, {}, [](const Symbol* symbol) {
                return std::tie(symbol->link_name, symbol->display_name);
            });
        }

        std::vector<const Relocation*> ordered_relocations;
        ordered_relocations.reserve(input.relocations.size());
        for (const auto& relocation : input.relocations) {
            const auto width = static_cast<std::uint64_t>(relocation.width);
            const auto expected_width = relocation.encoding == RelocationEncoding::pointer
                                            ? static_cast<std::uint64_t>(input.pointer_size)
                                            : 4U;
            if (relocation.width != expected_width || relocation.offset > extent ||
                width > extent - relocation.offset || !valid_masm_identifier(relocation.target_link_name)) {
                output.diagnostics.push_back("Unsupported or out-of-range relocation at section offset " +
                                             hex(relocation.offset) + "; original bytes retained.");
                continue;
            }
            ordered_relocations.push_back(std::addressof(relocation));
        }
        std::ranges::sort(ordered_relocations, {}, [](const Relocation* relocation) {
            return std::tie(relocation->offset, relocation->width, relocation->target_link_name);
        });
        std::uint64_t previous_relocation_end{};
        bool has_previous_relocation{};
        for (const auto* relocation : ordered_relocations) {
            if (has_previous_relocation && relocation->offset < previous_relocation_end) {
                output.diagnostics.push_back("Overlapping relocation at section offset " + hex(relocation->offset) +
                                             "; original bytes retained.");
                continue;
            }
            relocations_at.emplace(relocation->offset, relocation);
            previous_relocation_end = relocation->offset + relocation->width;
            has_previous_relocation = true;
        }

        for (const auto& slot : input.import_slots) {
            const auto width = static_cast<std::uint64_t>(slot.width);
            if (width == 0U || slot.offset > extent || width > extent - slot.offset || slot.api_name.empty()) {
                output.diagnostics.push_back("Invalid import slot at section offset " + hex(slot.offset) +
                                             "; original bytes retained without annotation.");
                continue;
            }
            imports_at.try_emplace(slot.offset, std::addressof(slot));
        }

        for (const auto& reference : input.unresolved_reference_fields) {
            const auto width = static_cast<std::uint64_t>(reference.width);
            if ((width != 4U && width != input.pointer_size) || reference.description.empty() ||
                reference.offset > extent || width > extent - reference.offset) {
                output.diagnostics.push_back("Invalid unresolved-reference field at section offset " +
                                             hex(reference.offset) + "; original bytes retained.");
                continue;
            }
            unresolved_references_at.try_emplace(reference.offset, std::addressof(reference));
        }

        std::map<std::uint64_t, std::vector<const ImportSlot*>> import_comments;
        for (const auto& [offset, slot] : imports_at)
            import_comments[offset].push_back(slot);
        std::vector<std::pair<std::uint64_t, const Relocation*>> ordered_relocation_map;
        ordered_relocation_map.reserve(relocations_at.size());
        for (const auto& [offset, relocation] : relocations_at)
            ordered_relocation_map.emplace_back(offset, relocation);
        std::size_t first_candidate{};
        for (const auto& [import_offset, slot] : imports_at) {
            const auto import_end = import_offset + slot->width;
            while (first_candidate < ordered_relocation_map.size() &&
                   ordered_relocation_map[first_candidate].first + ordered_relocation_map[first_candidate].second->width <=
                       import_offset)
                ++first_candidate;
            for (auto index = first_candidate; index < ordered_relocation_map.size() &&
                                                   ordered_relocation_map[index].first < import_end;
                 ++index) {
                const auto [relocation_offset, relocation] = ordered_relocation_map[index];
                if (import_offset < relocation_offset + relocation->width) {
                    output.diagnostics.push_back("Import slot at section offset " + hex(import_offset) +
                                                 " overlaps a symbolic relocation; original bytes retained.");
                    relocations_at.erase(relocation_offset);
                }
            }
        }
        std::vector<std::uint64_t> relocations_with_interior_labels;
        auto interior_symbol = symbols_at.begin();
        for (const auto& [relocation_offset, relocation] : relocations_at) {
            while (interior_symbol != symbols_at.end() && interior_symbol->first <= relocation_offset)
                ++interior_symbol;
            if (interior_symbol != symbols_at.end() &&
                interior_symbol->first < relocation_offset + relocation->width) {
                output.diagnostics.push_back("Symbol label inside relocation at section offset " +
                                             hex(interior_symbol->first) + "; original bytes retained.");
                relocations_with_interior_labels.push_back(relocation_offset);
            }
        }
        for (const auto offset : relocations_with_interior_labels)
            relocations_at.erase(offset);
        for (const auto& [offset, relocation] : relocations_at) {
            static_cast<void>(offset);
            if (!defined_names.contains(relocation->target_link_name))
                external_names.try_emplace(relocation->target_link_name, relocation->target_kind);
        }

        const auto section_start_label = "recode_" + safe_section + "_start";
        const auto section_end_label = "recode_" + safe_section + "_end";
        TextBuilder assembly{input.maximum_output_bytes, write_text};
        if (!assembly.append("; Generated data section ") || !assembly.append(safe_comment(input.section_name)) ||
            !assembly.append(".\n; Original start: ") || !assembly.append_hex(input.start.offset) ||
            !assembly.append("; size: ") || !assembly.append_hex(extent) ||
            !assembly.append(".\nOPTION CASEMAP:NONE\n\n") ||
            !assembly.append("CHECK_OFFSET MACRO base_label, expected_offset\n") ||
            !assembly.append("    .ERRNZ (($ - base_label) - expected_offset)\n") ||
            !assembly.append("ENDM\n\n"))
            return output_limit_error();
        for (const auto& [name, kind] : external_names) {
            if (!assembly.append("EXTERN ") || !assembly.append(name) ||
                !assembly.append(kind == SymbolKind::function ? ":PROC\n" : ":BYTE\n"))
                return output_limit_error();
        }
        if (!external_names.empty() && !assembly.append('\n'))
            return output_limit_error();

        const auto segment_name = "recode_" + safe_section + " SEGMENT ALIGN(16) " +
                                  (input.kind == SectionKind::read_only ? "READ ALIAS(\".rdata\") 'CONST'\n"
                                                                       : "READ WRITE ALIAS(\".data\") 'DATA'\n");
        if (!assembly.append(segment_name))
            return output_limit_error();
        if (!assembly.append(section_start_label) || !assembly.append(" LABEL BYTE\n") ||
            !assembly.append("CHECK_OFFSET ") || !assembly.append(section_start_label) ||
            !assembly.append(", 0h\n"))
            return output_limit_error();
        std::size_t cursor{};
        auto symbol_position = symbols_at.begin();
        auto import_position = import_comments.begin();
        auto relocation_position = relocations_at.begin();
        auto unresolved_reference_position = unresolved_references_at.begin();
        std::array<std::uint8_t, 64U * 1024U> byte_window{};
        std::uint64_t byte_window_start{std::numeric_limits<std::uint64_t>::max()};
        std::size_t byte_window_size{};
        std::optional<core::Error> byte_read_error;
        const auto ensure_byte_window = [&](std::uint64_t offset) {
            if (byte_window_start != std::numeric_limits<std::uint64_t>::max() &&
                offset >= byte_window_start && offset - byte_window_start < byte_window_size)
                return true;
            byte_window_start = offset;
            byte_window_size = std::min<std::size_t>(byte_window.size(), section_size - static_cast<std::size_t>(offset));
            auto result = read_bytes(offset, std::span<std::uint8_t>{byte_window}.first(byte_window_size));
            if (!result) {
                byte_read_error = result.error();
                return false;
            }
            return true;
        };
        const auto append_address_comment = [&](std::uint64_t offset) {
            return assembly.append("; Address: 0x") && assembly.append_hex(input.start.offset + offset) &&
                   assembly.append('\n');
        };
        const auto append_offset_check = [&](std::uint64_t offset) {
            return assembly.append("CHECK_OFFSET ") && assembly.append(section_start_label) &&
                   assembly.append(", ") && assembly.append_hex_literal(offset) && assembly.append("h\n");
        };
        while (cursor < section_size) {
            const auto offset = static_cast<std::uint64_t>(cursor);
            if (symbol_position != symbols_at.end() && symbol_position->first == offset) {
                if (!append_offset_check(offset))
                    return output_limit_error();
                for (const auto* symbol : symbol_position->second) {
                    if (!assembly.append("PUBLIC ") || !assembly.append(symbol->link_name) ||
                        !assembly.append('\n'))
                        return output_limit_error();
                    if (!symbol->display_name.empty() &&
                        (!assembly.append("; Global/function: ") ||
                         !assembly.append(safe_comment(symbol->display_name)) || !assembly.append('\n')))
                        return output_limit_error();
                    if (!assembly.append(symbol->link_name) || !assembly.append(" LABEL BYTE\n"))
                        return output_limit_error();
                }
                ++symbol_position;
            }
            if (import_position != import_comments.end() && import_position->first == offset) {
                for (const auto* slot : import_position->second)
                    if (!assembly.append("; IAT slot for imported API: ") ||
                        !assembly.append(safe_comment(slot->library_name)) || !assembly.append('!') ||
                        !assembly.append(safe_comment(slot->api_name)) ||
                        !assembly.append("; original bytes retained.\n"))
                        return output_limit_error();
                ++import_position;
            }

            if (relocation_position != relocations_at.end() && relocation_position->first == offset) {
                const auto& item = *relocation_position->second;
                if (!append_offset_check(offset))
                    return output_limit_error();
                if (!item.target_display_name.empty())
                    if (!assembly.append("; Reference: ") ||
                        !assembly.append(safe_comment(item.target_display_name)) || !assembly.append('\n'))
                        return output_limit_error();
                if (!append_address_comment(offset) || !assembly.append(item.width == 8U ? "DQ " : "DD ") ||
                    !assembly.append(item.encoding == RelocationEncoding::image_relative ? "IMAGEREL " : "OFFSET ") ||
                    !assembly.append(item.target_link_name))
                    return output_limit_error();
                if (item.addend > 0) {
                    if (!assembly.append(" + ") ||
                        !assembly.append_hex_literal(static_cast<std::uint64_t>(item.addend)) ||
                        !assembly.append('h'))
                        return output_limit_error();
                } else if (item.addend < 0) {
                    if (!assembly.append(" - ") ||
                        !assembly.append_hex_literal(static_cast<std::uint64_t>(-(item.addend + 1)) + 1U) ||
                        !assembly.append('h'))
                        return output_limit_error();
                }
                if (!assembly.append('\n'))
                    return output_limit_error();
                cursor += item.width;
                ++output.relocation_count;
                ++relocation_position;
                continue;
            }

            std::optional<std::uint64_t> unresolved_reference_end;
            if (unresolved_reference_position != unresolved_references_at.end() &&
                unresolved_reference_position->first == offset) {
                const auto& reference = *unresolved_reference_position->second;
                if (!assembly.append("; ") || !assembly.append(safe_comment(reference.description)) ||
                    !assembly.append("; original bytes retained.\n"))
                    return output_limit_error();
                unresolved_reference_end = offset + reference.width;
                ++unresolved_reference_position;
            }

            std::size_t end = std::min(cursor + 64U, section_size);
            if (symbol_position != symbols_at.end())
                end = std::min(end, static_cast<std::size_t>(symbol_position->first));
            if (relocation_position != relocations_at.end())
                end = std::min(end, static_cast<std::size_t>(relocation_position->first));
            if (import_position != import_comments.end())
                end = std::min(end, static_cast<std::size_t>(import_position->first));
            if (unresolved_reference_position != unresolved_references_at.end())
                end = std::min(end, static_cast<std::size_t>(unresolved_reference_position->first));
            if (unresolved_reference_end.has_value())
                end = std::min(end, static_cast<std::size_t>(*unresolved_reference_end));
            if (end <= cursor)
                return std::unexpected(core::Error::make(core::DiagnosticCode::unknown,
                                                          "MASM section renderer could not advance its byte cursor"));
            for (auto index = cursor; index < end;) {
                if (!ensure_byte_window(index))
                    return std::unexpected(*byte_read_error);
                const auto raw_end = std::min<std::uint64_t>(end, byte_window_start + byte_window_size);
                const auto first_byte = byte_window[static_cast<std::size_t>(index - byte_window_start)];
                auto repeated_end = index + 1U;
                while (repeated_end < raw_end &&
                       byte_window[static_cast<std::size_t>(repeated_end - byte_window_start)] == first_byte)
                    ++repeated_end;
                if (repeated_end - index >= 8U) {
                    if (!append_offset_check(index) || !append_address_comment(index) || !assembly.append("DB ") ||
                        !assembly.append_decimal(repeated_end - index) ||
                        !assembly.append(" DUP (") || !assembly.append_byte_hex(first_byte) ||
                        !assembly.append("h)\n"))
                        return assembly.error_or_output_limit();
                    index = repeated_end;
                    continue;
                }

                if (!append_offset_check(index) || !append_address_comment(index) || !assembly.append("DB "))
                    return assembly.error_or_output_limit();
                auto run_end = index;
                const auto line_end = std::min<std::uint64_t>(raw_end, index + 16U);
                while (run_end < line_end) {
                    const auto current = byte_window[static_cast<std::size_t>(run_end - byte_window_start)];
                    auto candidate_end = run_end + 1U;
                    while (candidate_end < line_end &&
                           byte_window[static_cast<std::size_t>(candidate_end - byte_window_start)] == current)
                        ++candidate_end;
                    if (candidate_end - run_end >= 8U)
                        break;
                    run_end = candidate_end;
                }
                for (auto byte_index = index; byte_index < run_end; ++byte_index) {
                    if (!ensure_byte_window(byte_index))
                        return std::unexpected(*byte_read_error);
                    const auto byte = byte_window[static_cast<std::size_t>(byte_index - byte_window_start)];
                    if ((byte_index != index && !assembly.append(',')) || !assembly.append_byte_hex(byte) ||
                        !assembly.append('h'))
                        return assembly.error_or_output_limit();
                }
                if (!assembly.append('\n'))
                    return assembly.error_or_output_limit();
                index = run_end;
            }
            output.raw_byte_count += end - cursor;
            cursor = end;
        }
        if (!append_offset_check(section_size) || !assembly.append(section_end_label) ||
            !assembly.append(" LABEL BYTE\nrecode_") || !assembly.append(safe_section) ||
            !assembly.append(" ENDS\n\nEND\n"))
            return assembly.error_or_output_limit();
        if (!assembly.finish())
            return assembly.error_or_output_limit();
        output.output_byte_count = assembly.size();
        output.compile_ready = true;
        return output;
    }

private:
    /// Appends directly into the final output while enforcing its budget before every write.
    /// This avoids iostream formatting allocations for each byte and prevents oversized temporary output.
    class TextBuilder final {
    public:
        TextBuilder(std::size_t maximum_size, const TextSink& sink) : maximum_size_(maximum_size), sink_(sink) {
            buffer_.reserve(64U * 1024U);
        }

        [[nodiscard]] bool append(std::string_view value) {
            if (value.size() > maximum_size_ - size_)
                return false;
            if (value.size() > buffer_.capacity()) {
                if (!flush() || !sink_(value))
                    return false;
                size_ += value.size();
                return true;
            }
            if (value.size() > buffer_.capacity() - buffer_.size() && !flush())
                return false;
            buffer_.append(value);
            size_ += value.size();
            return true;
        }

        [[nodiscard]] bool append(char value) {
            if (size_ == maximum_size_)
                return false;
            if (buffer_.size() == buffer_.capacity() && !flush())
                return false;
            buffer_.push_back(value);
            ++size_;
            return true;
        }

        [[nodiscard]] bool append_hex(std::uint64_t value) {
            std::array<char, 16U> buffer{};
            const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16);
            if (error != std::errc{})
                return false;
            std::ranges::transform(buffer.data(), end, buffer.data(), [](char digit) {
                return digit >= 'a' && digit <= 'f' ? static_cast<char>(digit - 'a' + 'A') : digit;
            });
            return append(std::string_view{buffer.data(), static_cast<std::size_t>(end - buffer.data())});
        }

        [[nodiscard]] bool append_hex_literal(std::uint64_t value) {
            std::array<char, 16U> buffer{};
            const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 16);
            if (error != std::errc{})
                return false;
            std::ranges::transform(buffer.data(), end, buffer.data(), [](char digit) {
                return digit >= 'a' && digit <= 'f' ? static_cast<char>(digit - 'a' + 'A') : digit;
            });
            const auto first = buffer.front();
            return ((first >= 'A' && first <= 'F') ? append('0') : true) &&
                   append(std::string_view{buffer.data(), static_cast<std::size_t>(end - buffer.data())});
        }

        [[nodiscard]] bool append_decimal(std::uint64_t value) {
            std::array<char, 20U> buffer{};
            const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, 10);
            return error == std::errc{} &&
                   append(std::string_view{buffer.data(), static_cast<std::size_t>(end - buffer.data())});
        }

        [[nodiscard]] bool append_byte_hex(std::uint8_t value) {
            constexpr char digits[]{"0123456789ABCDEF"};
            const auto high = static_cast<std::uint8_t>(value >> 4U);
            if ((high >= 0x0AU || (value >= 0x0AU && value < 0x10U)) && !append('0'))
                return false;
            if (value >= 0x10U)
                return append(digits[high]) && append(digits[value & 0x0FU]);
            return append(digits[value & 0x0FU]);
        }

        [[nodiscard]] bool finish() {
            return flush();
        }

        [[nodiscard]] std::size_t size() const noexcept {
            return size_;
        }

        [[nodiscard]] core::Result<StreamSummary> error_or_output_limit() const {
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "MASM data-section output exceeds its per-file byte budget or sink failed"));
        }

    private:
        [[nodiscard]] bool flush() {
            if (buffer_.empty())
                return true;
            if (!sink_(buffer_))
                return false;
            buffer_.clear();
            return true;
        }

        std::size_t maximum_size_{};
        const TextSink& sink_;
        std::string buffer_;
        std::size_t size_{};
    };

    [[nodiscard]] static core::Result<StreamSummary> output_limit_error() {
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                  "MASM data-section output exceeds its per-file byte budget"));
    }

    [[nodiscard]] static std::string safe_comment(std::string_view value) {
        std::string result;
        result.reserve(std::min(value.size(), std::size_t{192U}));
        for (const auto character : value) {
            if (character == '\r' || character == '\n')
                continue;
            if (result.size() == 192U)
                break;
            result.push_back(character);
        }
        return result;
    }

    [[nodiscard]] static bool valid_masm_identifier(std::string_view value) noexcept {
        if (value.empty() || value.size() > 240U)
            return false;
        const auto alpha = [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   character == '_' || character == '?' || character == '@' || character == '$';
        };
        const auto alnum = [&](unsigned char character) {
            return alpha(character) || (character >= '0' && character <= '9');
        };
        return alpha(static_cast<unsigned char>(value.front())) &&
               std::ranges::all_of(value.substr(1U), [&](char character) {
                   return alnum(static_cast<unsigned char>(character));
               });
    }

    [[nodiscard]] static std::string hex(std::uint64_t value) {
        std::ostringstream stream;
        stream << std::uppercase << std::hex << value;
        return stream.str();
    }
};

} // namespace recode::source_materialization::masm::data_sections
