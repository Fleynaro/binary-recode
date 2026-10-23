// Module purpose: This module defines compact import-completion events that point to immutable migration snapshots.
// The event log records source identity, entity counts, and one object reference so arbitrarily large imports remain
// replayable without copying the migrated entities into every event frame.
export module recode.core.events.migration;

import std;
import recode.core.diagnostics;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.identifiers;

export namespace recode::core::events {

/// Active schema version for a completed project migration that references one immutable normalized snapshot.
inline constexpr std::uint32_t project_migration_imported_event_schema_version{
    event_schema_versions::project_migration_imported};

/// Validates the exact field set and bounded object identity carried by a migration-completion event.
/// @param fields Decoded event payload fields using the deterministic key/value codec.
/// @return True when the complete immutable-snapshot reference and source summary are well formed.
[[nodiscard]] inline bool has_supported_project_migration_import_fields_v1(
    const std::map<std::string, std::string>& fields) {
    static constexpr std::array<std::string_view, 10U> required{
        "format_id", "source_name", "source_path", "source_snapshot_id", "object_namespace", "object_sha256",
        "object_schema_version", "object_byte_length", "entity_counts_json", "source_metadata_json"};
    if (fields.size() != required.size() ||
        !std::ranges::all_of(required, [&](std::string_view field) { return fields.contains(std::string{field}); }))
        return false;
    const auto& digest = fields.at("object_sha256");
    if (digest.size() != 64U ||
        !std::ranges::all_of(digest, [](char digit) {
            return (digit >= '0' && digit <= '9') || (digit >= 'a' && digit <= 'f');
        }))
        return false;
    if (fields.at("format_id").empty() || fields.at("format_id").size() > 128U ||
        fields.at("source_name").empty() || fields.at("source_name").size() > 1024U ||
        fields.at("source_path").empty() || fields.at("source_path").size() > 4096U ||
        fields.at("source_snapshot_id").empty() || fields.at("source_snapshot_id").size() > 256U ||
        fields.at("object_namespace").empty() || fields.at("object_namespace").size() > 64U ||
        fields.at("entity_counts_json").size() > 8192U ||
        fields.at("source_metadata_json").size() > 16384U)
        return false;
    std::uint64_t schema_version{};
    const auto& schema_text = fields.at("object_schema_version");
    const auto [schema_end, schema_error] =
        std::from_chars(schema_text.data(), schema_text.data() + schema_text.size(), schema_version);
    if (schema_error != std::errc{} || schema_end != schema_text.data() + schema_text.size() || schema_version != 1U)
        return false;
    std::uint64_t byte_length{};
    const auto& length_text = fields.at("object_byte_length");
    const auto [length_end, length_error] =
        std::from_chars(length_text.data(), length_text.data() + length_text.size(), byte_length);
    return length_error == std::errc{} && length_end == length_text.data() + length_text.size() && byte_length > 0U;
}

/// Creates a compact event that binds one completed source migration to its immutable normalized entity snapshot.
/// @param project Project identity that scopes the imported snapshot.
/// @param format_id Provider-neutral stable identity of the source format.
/// @param source_name Display name extracted from the source Program.
/// @param source_path Canonical source file or folder path used to create the snapshot.
/// @param source_snapshot_id Provider identity or digest for the extracted source state.
/// @param object_namespace Namespace that separates normalized migration snapshots from other immutable objects.
/// @param object_sha256 SHA-256 object identity returned by the immutable object store.
/// @param object_schema_version Namespace payload schema recorded in the immutable object header.
/// @param object_byte_length Exact normalized snapshot length verified by the immutable object store.
/// @param entity_counts_json Compact JSON object containing one count for each normalized entity family.
/// @param source_metadata_json Provider-neutral JSON metadata describing program identity and source format.
/// @param correlation Correlation identity used to associate this request with its durable result.
/// @return One deterministic event draft; its small payload references the full snapshot by content address.
[[nodiscard]] inline EventDraft project_migration_imported(
    const ProjectId& project, std::string format_id, std::string source_name, std::string source_path,
    std::string source_snapshot_id, std::string object_namespace, std::string object_sha256,
    std::uint32_t object_schema_version, std::uint64_t object_byte_length, std::string entity_counts_json,
    std::string source_metadata_json, const CorrelationId& correlation) {
    auto fields = encode_fields({{"format_id", std::move(format_id)},
                                 {"source_name", std::move(source_name)},
                                 {"source_path", std::move(source_path)},
                                 {"source_snapshot_id", std::move(source_snapshot_id)},
                                 {"object_namespace", std::move(object_namespace)},
                                 {"object_sha256", std::move(object_sha256)},
                                 {"object_schema_version", std::to_string(object_schema_version)},
                                 {"object_byte_length", std::to_string(object_byte_length)},
                                 {"entity_counts_json", std::move(entity_counts_json)},
                                 {"source_metadata_json", std::move(source_metadata_json)}});
    return EventDraft{project,
                      "migration",
                      project.value(),
                      "ProjectMigrationImported",
                      project_migration_imported_event_schema_version,
                      correlation,
                      std::nullopt,
                      "project_migrator",
                      "project-migration-" + object_sha256,
                      std::move(fields)};
}

} // namespace recode::core::events
