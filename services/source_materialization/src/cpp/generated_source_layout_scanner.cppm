// Module purpose: Recovers generated-file member order and materialized type declarations from bounded marker text.
// The caller owns file identity and caching; this module owns the stable marker grammar and scan algorithm.
export module recode.services.source_materialization.generated_source_layout_scanner;

import recode.core;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Bounded results from one generated header scan.
struct GeneratedSourceLayoutScan final {
    /// Requested type identities with a non-comment declaration in their marker block.
    std::vector<std::string> declared_type_ids;
    /// False when more IDs were found than the caller's retained-cache budget permits.
    bool declaration_cacheable{true};
    /// Original layout indices in physical marker order, present only when at least one member marker matched.
    std::vector<std::size_t> member_order;
};

/// One bounded, marker-delimited function block and its generated-file line base.
struct GeneratedSourceFunctionMember final {
    /// Zero-based line immediately after the opening function marker.
    std::uint32_t line_offset{};
    /// Exact lines inside the marker, normalized to LF and bounded by the caller's byte budget.
    std::string source;
};

/// Function members intersecting a bounded set of zero-based source lines in one generated implementation.
struct GeneratedSourceFunctionLineSelection final {
    /// Selected function identities in physical file order.
    std::vector<std::string> function_ids;
    /// Number of requested lines that fall inside a function member.
    std::size_t matched_line_count{};
};

/// Scans generated header markers without retaining the document or walking unrelated project entities.
class GeneratedSourceLayoutScanner final {
public:
    /// Reads at most the requested byte, line, candidate, and layout-member limits from one opened header.
    [[nodiscard]] static core::Result<GeneratedSourceLayoutScan>
    scan_header(std::istream& input, std::span<const std::string> unresolved_type_ids,
                const core::GeneratedSourceFile* layout, std::uintmax_t maximum_bytes,
                std::size_t maximum_lines, std::size_t maximum_cached_declarations,
                std::size_t maximum_layout_members) {
        constexpr std::uintmax_t hard_maximum_bytes{64U * 1024U * 1024U};
        constexpr std::size_t hard_maximum_lines{64U * 1024U * 1024U};
        constexpr std::size_t hard_maximum_type_candidates{200'000U};
        constexpr std::size_t hard_maximum_cached_declarations{50'000U};
        constexpr std::size_t hard_maximum_layout_members{200'000U};
        if (maximum_bytes == 0U || maximum_bytes > hard_maximum_bytes || maximum_lines == 0U ||
            maximum_lines > hard_maximum_lines || unresolved_type_ids.size() > hard_maximum_type_candidates ||
            maximum_cached_declarations > hard_maximum_cached_declarations ||
            maximum_layout_members > hard_maximum_layout_members ||
            (layout != nullptr && layout->members.size() > maximum_layout_members))
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Generated source marker scan exceeds its configured bounds", {}});

        constexpr std::string_view type_start_marker{"// <recode-type id=\""};
        constexpr std::string_view type_end_marker{"// </recode-type>"};
        constexpr std::string_view global_marker{"// <recode-global id=\""};
        constexpr std::string_view function_marker{"// <recode-function id=\""};
        constexpr std::size_t maximum_marker_identity_bytes{4096U};

        std::unordered_set<std::string_view> requested_type_ids;
        requested_type_ids.reserve(unresolved_type_ids.size());
        for (const auto& type_id : unresolved_type_ids) {
            if (type_id.empty() || type_id.size() > maximum_marker_identity_bytes)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Generated source type identity is invalid or oversized", {}});
            requested_type_ids.emplace(type_id);
        }

        struct MemberIdentityView final {
            core::GeneratedSourceEntityKind entity_kind;
            core::GeneratedSourceEntityRole role;
            std::string_view entity_id;
        };
        const auto member_identity_hash = [](const MemberIdentityView& identity) {
            auto value = std::hash<std::string_view>{}(identity.entity_id);
            value ^= static_cast<std::size_t>(identity.entity_kind) + 0x9e3779b9U + (value << 6U) + (value >> 2U);
            value ^= static_cast<std::size_t>(identity.role) + 0x9e3779b9U + (value << 6U) + (value >> 2U);
            return value;
        };
        const auto member_identity_equal = [](const MemberIdentityView& left, const MemberIdentityView& right) {
            return left.entity_kind == right.entity_kind && left.role == right.role &&
                   left.entity_id == right.entity_id;
        };
        std::unordered_map<MemberIdentityView, std::size_t, decltype(member_identity_hash),
                           decltype(member_identity_equal)>
            member_indices{0U, member_identity_hash, member_identity_equal};
        std::vector<std::size_t> source_ordinals;
        const bool needs_layout_order = layout != nullptr && !layout->members.empty();
        if (needs_layout_order) {
            member_indices.reserve(layout->members.size());
            for (std::size_t index{}; index < layout->members.size(); ++index) {
                const auto& member = layout->members[index];
                member_indices.emplace(MemberIdentityView{member.entity_kind, member.role, member.entity_id}, index);
            }
            source_ordinals.assign(layout->members.size(), std::numeric_limits<std::size_t>::max());
        }

        GeneratedSourceLayoutScan result;
        std::size_t source_marker_ordinal{};
        std::size_t matched_layout_members{};
        std::string active_type_id;
        bool active_type_has_declaration{};
        const auto commit_active_type = [&] {
            if (!active_type_id.empty() && active_type_has_declaration)
                result.declared_type_ids.push_back(active_type_id);
            active_type_id.clear();
            active_type_has_declaration = false;
        };
        const auto record_layout_member_marker = [&](std::string_view line) {
            if (!needs_layout_order)
                return;
            const auto record_marker = [&](std::string_view prefix, core::GeneratedSourceEntityKind entity_kind,
                                           core::GeneratedSourceEntityRole role) {
                const auto marker = line.find(prefix);
                if (marker == std::string_view::npos)
                    return false;
                const auto id_start = marker + prefix.size();
                const auto id_end = line.find('\"', id_start);
                if (id_end == std::string_view::npos || id_end - id_start > maximum_marker_identity_bytes)
                    return true;
                const MemberIdentityView identity{entity_kind, role, line.substr(id_start, id_end - id_start)};
                if (const auto member = member_indices.find(identity); member != member_indices.end()) {
                    auto& source_ordinal = source_ordinals[member->second];
                    if (source_ordinal == std::numeric_limits<std::size_t>::max()) {
                        source_ordinal = source_marker_ordinal;
                        ++matched_layout_members;
                    }
                }
                ++source_marker_ordinal;
                return true;
            };
            if (record_marker(type_start_marker, core::GeneratedSourceEntityKind::data_type,
                              core::GeneratedSourceEntityRole::declaration) ||
                record_marker(global_marker, core::GeneratedSourceEntityKind::global,
                              core::GeneratedSourceEntityRole::declaration))
                return;
            static_cast<void>(record_marker(
                function_marker, core::GeneratedSourceEntityKind::function,
                layout->kind == core::GeneratedSourceFileKind::header ? core::GeneratedSourceEntityRole::declaration
                                                                      : core::GeneratedSourceEntityRole::definition));
        };

        std::string line;
        std::uintmax_t scanned_bytes{};
        std::size_t scanned_lines{};
        while (std::getline(input, line)) {
            ++scanned_lines;
            const auto line_bytes = static_cast<std::uintmax_t>(line.size()) + (input.eof() ? 0U : 1U);
            if (scanned_lines > maximum_lines || scanned_bytes > maximum_bytes ||
                line_bytes > maximum_bytes - scanned_bytes)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Generated source header exceeds its scan byte or line budget", {}});
            scanned_bytes += line_bytes;
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            record_layout_member_marker(line);
            if (needs_layout_order && requested_type_ids.empty() &&
                matched_layout_members == layout->members.size())
                break;
            if (requested_type_ids.empty())
                continue;
            if (const auto marker = line.find(type_start_marker); marker != std::string::npos) {
                commit_active_type();
                const auto id_start = marker + type_start_marker.size();
                const auto id_end = line.find('\"', id_start);
                if (id_end != std::string::npos && id_end - id_start <= maximum_marker_identity_bytes) {
                    const std::string_view candidate{line.data() + id_start, id_end - id_start};
                    if (requested_type_ids.contains(candidate))
                        active_type_id = candidate;
                }
                continue;
            }
            if (line.find(type_end_marker) != std::string::npos) {
                commit_active_type();
                continue;
            }
            if (active_type_id.empty())
                continue;
            const auto first = line.find_first_not_of(" \t\r");
            if (first == std::string::npos)
                continue;
            const std::string_view body{line.data() + first, line.size() - first};
            if (!body.starts_with("//") && !body.starts_with('#'))
                active_type_has_declaration = true;
        }
        if (input.bad())
            return std::unexpected(core::Error{core::DiagnosticCode::resource_unavailable,
                                               "Unable to read generated source marker text", {}});
        commit_active_type();

        result.declaration_cacheable = result.declared_type_ids.size() <= maximum_cached_declarations;
        if (needs_layout_order && matched_layout_members != 0U) {
            result.member_order.resize(layout->members.size());
            for (std::size_t index{}; index < result.member_order.size(); ++index)
                result.member_order[index] = index;
            std::ranges::stable_sort(result.member_order, [&](std::size_t left, std::size_t right) {
                return source_ordinals[left] < source_ordinals[right];
            });
        }
        return result;
    }

    /// Reads one marker-delimited function block without retaining the rest of its generated file.
    [[nodiscard]] static std::optional<GeneratedSourceFunctionMember>
    read_function_member(std::istream& input, std::string_view function_id, std::uintmax_t maximum_bytes,
                         std::size_t maximum_lines) {
        constexpr std::uintmax_t hard_maximum_bytes{64U * 1024U * 1024U};
        constexpr std::size_t hard_maximum_lines{64U * 1024U * 1024U};
        if (function_id.empty() || maximum_bytes == 0U || maximum_bytes > hard_maximum_bytes || maximum_lines == 0U ||
            maximum_lines > hard_maximum_lines)
            return std::nullopt;
        const auto marker = "// <recode-function id=\"" + std::string{function_id} + "\">";
        constexpr std::string_view closing_marker{"// </recode-function>"};
        std::string line;
        std::string member_source;
        std::uintmax_t scanned_bytes{};
        std::size_t line_number{};
        std::optional<std::uint32_t> line_offset;
        while (std::getline(input, line)) {
            const auto line_bytes = static_cast<std::uintmax_t>(line.size()) + (input.eof() ? 0U : 1U);
            if (line_number >= maximum_lines || scanned_bytes > maximum_bytes ||
                line_bytes > maximum_bytes - scanned_bytes)
                return std::nullopt;
            scanned_bytes += line_bytes;
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (!line_offset) {
                if (line == marker) {
                    if (line_number >= std::numeric_limits<std::uint32_t>::max())
                        return std::nullopt;
                    line_offset = static_cast<std::uint32_t>(line_number + 1U);
                }
                ++line_number;
                continue;
            }
            if (line == closing_marker)
                return GeneratedSourceFunctionMember{*line_offset, std::move(member_source)};
            const auto member_size = static_cast<std::uintmax_t>(member_source.size());
            if (line_bytes > maximum_bytes - member_size)
                return std::nullopt;
            member_source.append(line);
            member_source.push_back('\n');
            ++line_number;
        }
        return std::nullopt;
    }

    /// Finds the source-line base for a marked member while bounding streamed bytes and lines.
    [[nodiscard]] static std::uint32_t function_member_line_offset(std::istream& input, std::string_view function_id,
                                                                   std::uintmax_t maximum_bytes,
                                                                   std::size_t maximum_lines) {
        constexpr std::uintmax_t hard_maximum_bytes{64U * 1024U * 1024U};
        constexpr std::size_t hard_maximum_lines{64U * 1024U * 1024U};
        if (function_id.empty() || maximum_bytes == 0U || maximum_bytes > hard_maximum_bytes || maximum_lines == 0U ||
            maximum_lines > hard_maximum_lines)
            return 0U;
        const auto marker = "// <recode-function id=\"" + std::string{function_id} + "\">";
        std::string line;
        std::uintmax_t scanned_bytes{};
        std::size_t line_number{};
        while (std::getline(input, line)) {
            const auto line_bytes = static_cast<std::uintmax_t>(line.size()) + (input.eof() ? 0U : 1U);
            if (line_number >= maximum_lines || scanned_bytes > maximum_bytes ||
                line_bytes > maximum_bytes - scanned_bytes)
                return 0U;
            scanned_bytes += line_bytes;
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line == marker)
                return line_number < std::numeric_limits<std::uint32_t>::max()
                           ? static_cast<std::uint32_t>(line_number + 1U)
                           : 0U;
            ++line_number;
        }
        return 0U;
    }

    /// Finds only the marker-delimited function members containing requested zero-based document lines.
    /// The document is streamed once; retained identities are bounded by the number of requested lines.
    [[nodiscard]] static core::Result<GeneratedSourceFunctionLineSelection> functions_covering_source_lines(
        std::istream& input, std::span<const std::uint32_t> requested_lines, std::uintmax_t maximum_bytes,
        std::size_t maximum_lines, std::size_t maximum_functions) {
        constexpr std::uintmax_t hard_maximum_bytes{64U * 1024U * 1024U};
        constexpr std::size_t hard_maximum_lines{64U * 1024U * 1024U};
        constexpr std::size_t hard_maximum_requested_lines{128U};
        constexpr std::size_t hard_maximum_identity_bytes{4096U};
        constexpr std::string_view function_marker_prefix{"// <recode-function id=\""};
        constexpr std::string_view function_end_marker{"// </recode-function>"};
        if (requested_lines.empty() || requested_lines.size() > hard_maximum_requested_lines || maximum_bytes == 0U ||
            maximum_bytes > hard_maximum_bytes || maximum_lines == 0U || maximum_lines > hard_maximum_lines ||
            maximum_functions == 0U || maximum_functions > hard_maximum_requested_lines)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Generated source line-owner scan exceeds its configured bounds", {}});

        std::vector<std::uint32_t> ordered_lines{requested_lines.begin(), requested_lines.end()};
        std::ranges::sort(ordered_lines);
        if (std::ranges::adjacent_find(ordered_lines) != ordered_lines.end())
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Generated source line-owner request contains duplicate lines", {}});

        GeneratedSourceFunctionLineSelection result;
        result.function_ids.reserve(std::min(requested_lines.size(), maximum_functions));
        std::unordered_set<std::string> selected_ids;
        selected_ids.reserve(std::min(requested_lines.size(), maximum_functions));
        std::string line;
        std::uintmax_t scanned_bytes{};
        std::size_t line_number{};
        std::optional<std::string> active_function_id;
        std::size_t active_start_line{};
        while (std::getline(input, line)) {
            const auto line_bytes = static_cast<std::uintmax_t>(line.size()) + (input.eof() ? 0U : 1U);
            if (line_number >= maximum_lines || scanned_bytes > maximum_bytes ||
                line_bytes > maximum_bytes - scanned_bytes)
                return std::unexpected(core::Error{core::DiagnosticCode::resource_unavailable,
                                                   "Generated source line-owner scan exceeded its byte or line budget", {}});
            scanned_bytes += line_bytes;
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            if (line.starts_with(function_marker_prefix)) {
                if (active_function_id)
                    return std::unexpected(core::Error{core::DiagnosticCode::parse_failure,
                                                       "Generated source contains nested function markers", {}});
                const auto identity_end = line.find("\">", function_marker_prefix.size());
                if (identity_end == std::string::npos || identity_end + 2U != line.size())
                    return std::unexpected(core::Error{core::DiagnosticCode::parse_failure,
                                                       "Generated source contains a malformed function marker", {}});
                const auto identity_size = identity_end - function_marker_prefix.size();
                if (identity_size == 0U || identity_size > hard_maximum_identity_bytes)
                    return std::unexpected(core::Error{core::DiagnosticCode::resource_unavailable,
                                                       "Generated source contains an invalid function identity marker", {}});
                active_function_id.emplace(line.substr(function_marker_prefix.size(), identity_size));
                active_start_line = line_number + 1U;
            } else if (line == function_end_marker && active_function_id) {
                const auto first_line = std::ranges::lower_bound(ordered_lines, active_start_line);
                const auto after_last_line = std::ranges::lower_bound(ordered_lines, line_number);
                if (first_line != after_last_line) {
                    if (!selected_ids.emplace(*active_function_id).second)
                        return std::unexpected(core::Error{core::DiagnosticCode::parse_failure,
                                                           "Generated source repeats a function identity marker", {}});
                    if (result.function_ids.size() >= maximum_functions)
                        return std::unexpected(core::Error{core::DiagnosticCode::resource_unavailable,
                                                           "Generated source line-owner selection exceeded its function budget", {}});
                    result.function_ids.push_back(std::move(*active_function_id));
                    result.matched_line_count += static_cast<std::size_t>(std::distance(first_line, after_last_line));
                }
                active_function_id.reset();
            }
            ++line_number;
        }
        if (active_function_id)
            return std::unexpected(core::Error{core::DiagnosticCode::parse_failure,
                                               "Generated source ends inside a function marker", {}});
        return result;
    }

    /// Locates a real function definition inside one source block, skipping calls and prototypes.
    [[nodiscard]] static std::size_t find_function_definition_name(std::string_view source,
                                                                   std::string_view function_name,
                                                                   std::size_t search_start) {
        constexpr std::array non_declaration_prefixes{
            std::string_view{"if"},       std::string_view{"else"},          std::string_view{"while"},
            std::string_view{"for"},      std::string_view{"switch"},        std::string_view{"case"},
            std::string_view{"return"},   std::string_view{"co_return"},     std::string_view{"throw"},
            std::string_view{"new"},      std::string_view{"delete"},        std::string_view{"sizeof"},
            std::string_view{"decltype"}, std::string_view{"static_assert"},
        };
        for (auto offset = find_function_declaration_name(source, function_name, search_start);
             offset != std::string_view::npos;
             offset = find_function_declaration_name(source, function_name, offset + function_name.size())) {
            const auto line_start = source.rfind('\n', offset);
            auto prefix = source.substr(line_start == std::string_view::npos ? 0U : line_start + 1U,
                                        offset - (line_start == std::string_view::npos ? 0U : line_start + 1U));
            const auto first = prefix.find_first_not_of(" \t\r");
            if (first == std::string_view::npos)
                continue;
            prefix.remove_prefix(first);
            const auto prefix_end =
                prefix.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_");
            const auto first_token = prefix.substr(0U, prefix_end);
            if (std::ranges::find(non_declaration_prefixes, first_token) != non_declaration_prefixes.end())
                continue;

            const auto open_parenthesis = source.find('(', offset + function_name.size());
            if (open_parenthesis == std::string_view::npos)
                continue;
            std::size_t parenthesis_depth{};
            bool in_string{};
            bool in_character{};
            bool escaped{};
            for (auto cursor = open_parenthesis; cursor < source.size(); ++cursor) {
                const auto value = source[cursor];
                if (in_string || in_character) {
                    if (escaped) {
                        escaped = false;
                        continue;
                    }
                    if (value == '\\') {
                        escaped = true;
                        continue;
                    }
                    if ((in_string && value == '\"') || (in_character && value == '\''))
                        in_string = in_character = false;
                    continue;
                }
                if (value == '\"') {
                    in_string = true;
                    continue;
                }
                if (value == '\'') {
                    in_character = true;
                    continue;
                }
                if (value == '(')
                    ++parenthesis_depth;
                else if (value == ')' && parenthesis_depth != 0U && --parenthesis_depth == 0U) {
                    const auto body = source.find('{', cursor + 1U);
                    const auto prototype_end = source.find(';', cursor + 1U);
                    if (body != std::string_view::npos &&
                        (prototype_end == std::string_view::npos || body < prototype_end))
                        return offset;
                    break;
                }
            }
        }
        return std::string_view::npos;
    }

    /// Aligns a standalone function map to its definition in a bounded physical source file.
    [[nodiscard]] static std::uint32_t function_source_line_offset(std::istream& input,
                                                                    std::string_view function_id,
                                                                    std::string_view source,
                                                                    std::string_view emitted_function_name,
                                                                    std::uintmax_t maximum_bytes,
                                                                    std::size_t maximum_lines) {
        constexpr std::uintmax_t hard_maximum_bytes{64U * 1024U * 1024U};
        constexpr std::size_t hard_maximum_lines{64U * 1024U * 1024U};
        if (function_id.empty() || maximum_bytes == 0U || maximum_bytes > hard_maximum_bytes || maximum_lines == 0U ||
            maximum_lines > hard_maximum_lines || source.size() > maximum_bytes)
            return 0U;
        const auto marker = "// <recode-function id=\"" + std::string{function_id} + "\">";
        std::string line;
        std::uintmax_t scanned_bytes{};
        std::size_t line_count{};
        std::uint64_t line_number{};
        bool inside_member{};
        std::optional<std::uint64_t> marker_offset;
        while (std::getline(input, line)) {
            ++line_count;
            const auto line_bytes = static_cast<std::uintmax_t>(line.size()) + (input.eof() ? 0U : 1U);
            if (line_count > maximum_lines || scanned_bytes > maximum_bytes ||
                line_bytes > maximum_bytes - scanned_bytes)
                break;
            scanned_bytes += line_bytes;
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (!inside_member) {
                if (line == marker) {
                    inside_member = true;
                    marker_offset = line_number + 1U;
                }
                ++line_number;
                continue;
            }
            if (line.starts_with("// </recode-function>"))
                break;
            if (emitted_function_name.empty() ||
                find_function_definition_name(line, emitted_function_name, 0U) == std::string_view::npos) {
                ++line_number;
                continue;
            }
            const auto source_name_offset = find_function_definition_name(source, emitted_function_name, 0U);
            if (source_name_offset == std::string_view::npos)
                break;
            const auto source_line =
                static_cast<std::uint64_t>(std::count(source.begin(), source.begin() + source_name_offset, '\n'));
            return line_number >= source_line && line_number - source_line <= std::numeric_limits<std::uint32_t>::max()
                       ? static_cast<std::uint32_t>(line_number - source_line)
                   : marker_offset && *marker_offset <= std::numeric_limits<std::uint32_t>::max()
                       ? static_cast<std::uint32_t>(*marker_offset)
                       : 0U;
        }
        return marker_offset && *marker_offset <= std::numeric_limits<std::uint32_t>::max()
                   ? static_cast<std::uint32_t>(*marker_offset)
                   : 0U;
    }

private:
    /// Finds a declaration-shaped name occurrence while skipping longer identifiers and comments.
    [[nodiscard]] static std::size_t find_function_declaration_name(std::string_view source,
                                                                    std::string_view function_name,
                                                                    std::size_t search_start) {
        if (function_name.empty())
            return std::string_view::npos;
        const auto is_identifier_character = [](char character) {
            const auto value = static_cast<unsigned char>(character);
            return std::isalnum(value) || character == '_';
        };
        for (auto offset = source.find(function_name, search_start); offset != std::string_view::npos;
             offset = source.find(function_name, offset + 1U)) {
            const auto end = offset + function_name.size();
            if (offset > 0U && is_identifier_character(function_name.front()) &&
                is_identifier_character(source[offset - 1U]))
                continue;
            if (end < source.size() && is_identifier_character(function_name.back()) &&
                is_identifier_character(source[end]))
                continue;
            const auto after_name = source.find_first_not_of(" \t\r\n", end);
            if (after_name == std::string_view::npos || source[after_name] != '(')
                continue;
            const auto line_start = source.rfind('\n', offset);
            auto declaration_prefix =
                source.substr(line_start == std::string_view::npos ? 0U : line_start + 1U,
                              offset - (line_start == std::string_view::npos ? 0U : line_start + 1U));
            const auto first = declaration_prefix.find_first_not_of(" \t\r");
            if (first != std::string_view::npos) {
                declaration_prefix.remove_prefix(first);
                if (declaration_prefix.starts_with("//") || declaration_prefix.starts_with("*") ||
                    declaration_prefix.starts_with("#"))
                    continue;
            }
            return offset;
        }
        return std::string_view::npos;
    }
};

} // namespace recode::services::source_materialization
