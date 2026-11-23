// Module purpose: This module records generated-source file ownership and file-local layout as durable project events.
export module recode.core.events.generated_source;

import std;
import recode.core.diagnostics;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.generated_source;
import recode.core.identifiers;

export namespace recode::core::events {

inline constexpr std::uint32_t generated_source_file_event_schema_version{
    event_schema_versions::generated_source_file_state_changed};

/// Validates the exact durable payload shape for a complete generated-source file snapshot.
/// @param fields Escaped key/value fields decoded from the event payload.
/// @return True only when all declared member and namespace fields are present and no unknown field exists.
[[nodiscard]] inline bool has_supported_generated_source_file_fields_v1(
    const std::map<std::string, std::string>& fields) {
    const auto count = [&fields](std::string_view name) -> std::optional<std::uint64_t> {
        const auto found = fields.find(std::string{name});
        if (found == fields.end() || found->second.empty())
            return std::nullopt;
        std::uint64_t value{};
        const auto [end, error] = std::from_chars(found->second.data(), found->second.data() + found->second.size(), value);
        if (error != std::errc{} || end != found->second.data() + found->second.size())
            return std::nullopt;
        return value;
    };
    static constexpr std::array<std::string_view, 11> fixed_fields{
        "id", "relative_path", "kind", "order_mode", "sort_key", "group_by_namespace", "generate_masm",
        "revision", "namespace_count", "membership_snapshot", "member_count"};
    if (fields.size() < fixed_fields.size() ||
        !std::ranges::all_of(fixed_fields, [&fields](std::string_view name) {
            return fields.contains(std::string{name});
        }))
        return false;
    const auto namespace_count = count("namespace_count");
    const auto member_count = count("member_count");
    const auto& kind = fields.at("kind");
    const auto& order = fields.at("order_mode");
    const auto& grouping = fields.at("group_by_namespace");
    const auto& generate_masm = fields.at("generate_masm");
    const auto& membership_snapshot = fields.at("membership_snapshot");
    if (!namespace_count || !member_count || *namespace_count > fields.size() || *member_count > fields.size() ||
        (kind != "header" && kind != "implementation") || (order != "automatic" && order != "manual") ||
        (grouping != "0" && grouping != "1") || (generate_masm != "0" && generate_masm != "1") ||
        (membership_snapshot != "0" && membership_snapshot != "1") ||
        (membership_snapshot == "0" && *member_count != 0U))
        return false;
    std::set<std::string> expected;
    for (const auto field : fixed_fields)
        expected.emplace(field);
    for (std::uint64_t index = 0U; index < *namespace_count; ++index)
        expected.emplace("namespace." + std::to_string(index));
    for (std::uint64_t index = 0U; index < *member_count; ++index) {
        const auto prefix = "member." + std::to_string(index) + ".";
        expected.emplace(prefix + "kind");
        expected.emplace(prefix + "id");
        expected.emplace(prefix + "role");
        const auto member_kind = fields.find(prefix + "kind");
        const auto member_role = fields.find(prefix + "role");
        if (member_kind == fields.end() || !generated_source_entity_kind_from_name(member_kind->second) ||
            member_role == fields.end() || !generated_source_entity_role_from_name(member_role->second))
            return false;
    }
    return fields.size() == expected.size() &&
           std::ranges::all_of(fields, [&expected](const auto& entry) { return expected.contains(entry.first); });
}

/// Validates a single normalized generated-source membership assignment payload.
[[nodiscard]] inline bool has_supported_generated_source_member_state_fields_v1(
    const std::map<std::string, std::string>& fields) {
    if (fields.size() != 5U || !fields.contains("file_id") || !fields.contains("entity_kind") ||
        !fields.contains("entity_id") || !fields.contains("role") || !fields.contains("ordinal") ||
        fields.at("file_id").empty() || fields.at("entity_id").empty() ||
        !generated_source_entity_kind_from_name(fields.at("entity_kind")) ||
        !generated_source_entity_role_from_name(fields.at("role")))
        return false;
    const auto& ordinal = fields.at("ordinal");
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(ordinal.data(), ordinal.data() + ordinal.size(), value);
    return !ordinal.empty() && error == std::errc{} && end == ordinal.data() + ordinal.size() &&
           value <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
}

/// Validates a single normalized generated-source membership removal payload.
[[nodiscard]] inline bool has_supported_generated_source_member_removed_fields_v1(
    const std::map<std::string, std::string>& fields) {
    return fields.size() == 4U && fields.contains("file_id") && fields.contains("entity_kind") &&
           fields.contains("entity_id") && fields.contains("role") && !fields.at("file_id").empty() &&
           !fields.at("entity_id").empty() &&
           generated_source_entity_kind_from_name(fields.at("entity_kind")).has_value() &&
           generated_source_entity_role_from_name(fields.at("role")).has_value();
}

/// Decodes and validates one complete file-owned generated-source snapshot.
/// @param fields Escaped key/value fields decoded from the authoritative event envelope.
/// @return A validated file state, or a corruption diagnostic for an unsupported payload.
[[nodiscard]] inline Result<GeneratedSourceFile>
decode_generated_source_file_fields(const std::map<std::string, std::string>& fields) {
    if (!has_supported_generated_source_file_fields_v1(fields))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Generated-source file event schema or field set is unsupported"));
    const auto parse_number = [&fields](std::string_view name) -> std::uint64_t {
        std::uint64_t value{};
        const auto& text = fields.at(std::string{name});
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (error != std::errc{} || end != text.data() + text.size())
            throw std::invalid_argument("Invalid generated-source numeric field");
        return value;
    };
    GeneratedSourceFile file;
    file.id = fields.at("id");
    file.relative_path = fields.at("relative_path");
    file.kind = fields.at("kind") == "header" ? GeneratedSourceFileKind::header
                                               : GeneratedSourceFileKind::implementation;
    file.order_mode = fields.at("order_mode") == "automatic" ? GeneratedSourceOrderMode::automatic
                                                               : GeneratedSourceOrderMode::manual;
    file.sort_key = fields.at("sort_key");
    file.group_by_namespace = fields.at("group_by_namespace") == "1";
    file.generate_masm = fields.at("generate_masm") == "1";
    file.revision = parse_number("revision");
    for (std::uint64_t index = 0U, count = parse_number("namespace_count"); index < count; ++index)
        file.namespace_order.push_back(fields.at("namespace." + std::to_string(index)));
    for (std::uint64_t index = 0U, count = parse_number("member_count"); index < count; ++index) {
        const auto prefix = "member." + std::to_string(index) + ".";
        const auto kind = generated_source_entity_kind_from_name(fields.at(prefix + "kind"));
        const auto role = generated_source_entity_role_from_name(fields.at(prefix + "role"));
        file.members.push_back({*kind, fields.at(prefix + "id"), *role});
    }
    if (const auto invalid = validate_generated_source_file(file))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt, *invalid));
    return file;
}

/// Creates a complete file-owned generated-source membership and layout snapshot event.
/// @param project Project identity that scopes this operation.
/// @param file Managed generated file, its member roles, and its file-local layout settings.
/// @param correlation Operation correlation used for event idempotency.
[[nodiscard]] inline EventDraft generated_source_file_state_changed(const ProjectId& project,
                                                                     const GeneratedSourceFile& file,
                                                                     const CorrelationId& correlation,
                                                                     bool include_members = false) {
    std::vector<std::pair<std::string, std::string>> values{
        {"id", file.id},
        {"relative_path", file.relative_path},
        {"kind", file.kind == GeneratedSourceFileKind::header ? "header" : "implementation"},
        {"order_mode", file.order_mode == GeneratedSourceOrderMode::automatic ? "automatic" : "manual"},
        {"sort_key", file.sort_key},
        {"group_by_namespace", file.group_by_namespace ? "1" : "0"},
        {"generate_masm", generated_source_file_generates_masm(file) ? "1" : "0"},
        {"revision", std::to_string(file.revision)},
        {"namespace_count", std::to_string(file.namespace_order.size())},
        {"membership_snapshot", include_members ? "1" : "0"},
        {"member_count", std::to_string(include_members ? file.members.size() : 0U)}};
    values.reserve(values.size() + file.namespace_order.size() + (include_members ? file.members.size() * 3U : 0U));
    for (std::size_t index = 0; index < file.namespace_order.size(); ++index)
        values.emplace_back("namespace." + std::to_string(index), file.namespace_order[index]);
    if (include_members)
        for (std::size_t index = 0; index < file.members.size(); ++index) {
            const auto prefix = "member." + std::to_string(index) + ".";
            values.emplace_back(prefix + "kind", generated_source_entity_kind_name(file.members[index].entity_kind));
            values.emplace_back(prefix + "id", file.members[index].entity_id);
            values.emplace_back(prefix + "role", generated_source_entity_role_name(file.members[index].role));
        }
    std::string payload;
    for (const auto& [key, value] : values)
        payload += encode_fields({{key, value}});
    return EventDraft{project,
                      "generated_source_file",
                      file.id,
                      "GeneratedSourceFileStateChanged",
                      generated_source_file_event_schema_version,
                      correlation,
                      std::nullopt,
                      "generated_source",
                      "generated-source-file-" + file.id + "-" + correlation.value(),
                      std::move(payload)};
}

/// Creates one incremental membership assignment or file-local order update.
/// @param project Project identity that scopes this operation.
/// @param file_id Managed file owning the member.
/// @param member Stable entity identity and source role assigned to the file.
/// @param ordinal Current file-local ordinal; auto ordering may ignore it.
/// @param correlation Operation correlation used for event idempotency.
[[nodiscard]] inline EventDraft generated_source_member_state_changed(
    const ProjectId& project, std::string file_id, const GeneratedSourceFileMember& member,
    std::uint64_t ordinal, const CorrelationId& correlation) {
    const auto aggregate_id = file_id;
    const auto member_key = encode_fields({{"kind", std::string{generated_source_entity_kind_name(member.entity_kind)}},
                                           {"id", member.entity_id},
                                           {"role", std::string{generated_source_entity_role_name(member.role)}}});
    return EventDraft{project,
                      "generated_source_member",
                      std::move(file_id),
                      "GeneratedSourceMemberStateChanged",
                      event_schema_versions::generated_source_member_state_changed,
                      correlation,
                      std::nullopt,
                      "generated_source",
                      "generated-source-member-set-" + aggregate_id + "-" + member_key + "-" +
                          correlation.value(),
                      encode_fields({{"file_id", aggregate_id},
                                     {"entity_kind", std::string{generated_source_entity_kind_name(member.entity_kind)}},
                                     {"entity_id", member.entity_id},
                                      {"role", std::string{generated_source_entity_role_name(member.role)}},
                                     {"ordinal", std::to_string(ordinal)}})};
}

/// Creates an incremental membership removal from one file.
/// @param project Project identity that scopes this operation.
/// @param file_id Current owning file identity.
/// @param member Stable entity identity and role removed from the file.
/// @param correlation Operation correlation used for event idempotency.
[[nodiscard]] inline EventDraft generated_source_member_removed(
    const ProjectId& project, std::string file_id, const GeneratedSourceFileMember& member,
    const CorrelationId& correlation) {
    const auto aggregate_id = file_id;
    const auto member_key = encode_fields({{"kind", std::string{generated_source_entity_kind_name(member.entity_kind)}},
                                           {"id", member.entity_id},
                                           {"role", std::string{generated_source_entity_role_name(member.role)}}});
    return EventDraft{project,
                      "generated_source_member",
                      std::move(file_id),
                      "GeneratedSourceMemberRemoved",
                      event_schema_versions::generated_source_member_removed,
                      correlation,
                      std::nullopt,
                      "generated_source",
                      "generated-source-member-remove-" + aggregate_id + "-" + member_key + "-" +
                          correlation.value(),
                      encode_fields({{"file_id", aggregate_id},
                                     {"entity_kind", std::string{generated_source_entity_kind_name(member.entity_kind)}},
                                     {"entity_id", member.entity_id},
                                     {"role", std::string{generated_source_entity_role_name(member.role)}}})};
}

/// Creates a tombstone for one managed generated-source file record.
/// @param project Project identity that scopes this operation.
/// @param file_id Stable identity of the generated file to remove.
/// @param correlation Operation correlation used for event idempotency.
[[nodiscard]] inline EventDraft generated_source_file_removed(const ProjectId& project, std::string file_id,
                                                               const CorrelationId& correlation) {
    const auto id = file_id;
    return EventDraft{project,
                      "generated_source_file",
                      std::move(file_id),
                      "GeneratedSourceFileRemoved",
                      event_schema_versions::generated_source_file_removed,
                      correlation,
                      std::nullopt,
                      "generated_source",
                      "generated-source-file-remove-" + id + "-" + correlation.value(),
                      encode_fields({{"id", std::move(id)}})};
}

} // namespace recode::core::events
