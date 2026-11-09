// Module purpose: This module declares the only event payload schemas accepted by the active runtime. Keeping names
// and versions together lets writers, replay reducers, and persistence reject unsupported histories consistently.
export module recode.core.events.schema_registry;

import std;
import recode.core.diagnostics;

export namespace recode::core::events {

/// Owns current event-family version numbers so producers do not assign schema versions independently.
namespace event_schema_versions {
/// Active schema for a newly initialized project history.
inline constexpr std::uint32_t project_created{1U};
/// Active schema for primary binary identity events.
inline constexpr std::uint32_t project_inputs_changed{1U};
/// Active schema for mapped memory-region snapshots.
inline constexpr std::uint32_t memory_state_changed{3U};
/// Active schema for typed data candidate snapshots.
inline constexpr std::uint32_t data_object_state_changed{1U};
/// Active schema for typed data candidate removal tombstones.
inline constexpr std::uint32_t data_object_removed{1U};
/// Active schema for complete instruction listing snapshots.
inline constexpr std::uint32_t listing_state_changed{2U};
/// Active schema for complete project bookmark snapshots.
inline constexpr std::uint32_t bookmark_state_changed{1U};
/// Active schema for project bookmark tombstones.
inline constexpr std::uint32_t bookmark_removed{1U};
/// Active schema for instruction edit overlays.
inline constexpr std::uint32_t instruction_override_changed{1U};
/// Active schema for immutable listing chunk publication references.
inline constexpr std::uint32_t listing_chunk_published{1U};
/// Active schema for immutable listing chunk invalidation references.
inline constexpr std::uint32_t listing_chunk_unpublished{1U};
/// Active schema for analyzer-owned reference set replacement events.
inline constexpr std::uint32_t analyzer_reference_set_changed{2U};
/// Active schema for one bounded analyzer reference-set staging part.
inline constexpr std::uint32_t analyzer_reference_set_part{1U};
/// Active schema for atomic activation of staged analyzer reference parts.
inline constexpr std::uint32_t analyzer_reference_set_manifest{1U};
/// Active schema for compact function snapshots and committed variable facts.
inline constexpr std::uint32_t function_state_changed{5U};
/// Active schema for complete symbol snapshots.
inline constexpr std::uint32_t symbol_state_changed{5U};
/// Active schema for symbol removal tombstones.
inline constexpr std::uint32_t symbol_removed{1U};
/// Active schema for canonical data type snapshots.
inline constexpr std::uint32_t type_state_changed{4U};
/// Active schema for generated type file snapshots.
inline constexpr std::uint32_t type_file_state_changed{1U};
/// Active schema for data type removal tombstones.
inline constexpr std::uint32_t type_removed{1U};
/// Active schema for generated type file removal tombstones.
inline constexpr std::uint32_t type_file_removed{1U};
/// Active schema for creating a namespace with a project-owned stable identity.
inline constexpr std::uint32_t namespace_created{1U};
/// Active schema for renaming a namespace by its project-owned stable identity.
inline constexpr std::uint32_t namespace_renamed{1U};
/// Active schema for generated-source file membership and file-owned layout snapshots.
inline constexpr std::uint32_t generated_source_file_state_changed{1U};
/// Active schema for generated-source file removal tombstones.
inline constexpr std::uint32_t generated_source_file_removed{1U};
/// Active schema for one generated-source membership assignment or order-key update.
inline constexpr std::uint32_t generated_source_member_state_changed{1U};
/// Active schema for one generated-source membership removal.
inline constexpr std::uint32_t generated_source_member_removed{1U};
/// Active schema for analysis run lifecycle events.
inline constexpr std::uint32_t analysis_run_state_changed{1U};
/// Active schema for one completed project migration and immutable snapshot reference.
inline constexpr std::uint32_t project_migration_imported{1U};
} // namespace event_schema_versions

/// Associates one exact durable event spelling with its only active payload schema.
struct ActiveEventSchema final {
    /// Case-sensitive event_type stored in the event envelope.
    std::string_view event_type;
    /// Payload schema that the current writer and reducer understand.
    std::uint32_t version{};
};

/// Complete event family registry used to reject unknown event types and superseded payload versions.
inline constexpr std::array active_event_schemas{
    ActiveEventSchema{"ProjectCreated", event_schema_versions::project_created},
    ActiveEventSchema{"ProjectInputsChanged", event_schema_versions::project_inputs_changed},
    ActiveEventSchema{"MemoryStateChanged", event_schema_versions::memory_state_changed},
    ActiveEventSchema{"DataObjectStateChanged", event_schema_versions::data_object_state_changed},
    ActiveEventSchema{"DataObjectRemoved", event_schema_versions::data_object_removed},
    ActiveEventSchema{"ListingStateChanged", event_schema_versions::listing_state_changed},
    ActiveEventSchema{"BookmarkStateChanged", event_schema_versions::bookmark_state_changed},
    ActiveEventSchema{"BookmarkRemoved", event_schema_versions::bookmark_removed},
    ActiveEventSchema{"InstructionOverrideChanged", event_schema_versions::instruction_override_changed},
    ActiveEventSchema{"ListingChunkPublished", event_schema_versions::listing_chunk_published},
    ActiveEventSchema{"ListingChunkUnpublished", event_schema_versions::listing_chunk_unpublished},
    ActiveEventSchema{"AnalyzerReferenceSetStateChanged", event_schema_versions::analyzer_reference_set_changed},
    ActiveEventSchema{"AnalyzerReferenceSetPart", event_schema_versions::analyzer_reference_set_part},
    ActiveEventSchema{"AnalyzerReferenceSetManifest", event_schema_versions::analyzer_reference_set_manifest},
    ActiveEventSchema{"FunctionStateChanged", event_schema_versions::function_state_changed},
    ActiveEventSchema{"SymbolStateChanged", event_schema_versions::symbol_state_changed},
    ActiveEventSchema{"SymbolRemoved", event_schema_versions::symbol_removed},
    ActiveEventSchema{"TypeStateChanged", event_schema_versions::type_state_changed},
    ActiveEventSchema{"TypeFileStateChanged", event_schema_versions::type_file_state_changed},
    ActiveEventSchema{"TypeRemoved", event_schema_versions::type_removed},
    ActiveEventSchema{"TypeFileRemoved", event_schema_versions::type_file_removed},
    ActiveEventSchema{"NamespaceCreated", event_schema_versions::namespace_created},
    ActiveEventSchema{"NamespaceRenamed", event_schema_versions::namespace_renamed},
    ActiveEventSchema{"GeneratedSourceFileStateChanged", event_schema_versions::generated_source_file_state_changed},
    ActiveEventSchema{"GeneratedSourceFileRemoved", event_schema_versions::generated_source_file_removed},
    ActiveEventSchema{"GeneratedSourceMemberStateChanged", event_schema_versions::generated_source_member_state_changed},
    ActiveEventSchema{"GeneratedSourceMemberRemoved", event_schema_versions::generated_source_member_removed},
    ActiveEventSchema{"AnalysisRunStateChanged", event_schema_versions::analysis_run_state_changed},
    ActiveEventSchema{"ProjectMigrationImported", event_schema_versions::project_migration_imported},
};

/// Returns the sole schema version accepted for one event type.
/// @param event_type Case-sensitive durable event spelling from an event envelope or draft.
/// @return Active schema version, or no value when the event family is not registered.
[[nodiscard]] constexpr std::optional<std::uint32_t> active_event_schema_version(std::string_view event_type) noexcept {
    const auto found = std::ranges::find(active_event_schemas, event_type, &ActiveEventSchema::event_type);
    return found == active_event_schemas.end() ? std::nullopt : std::optional{found->version};
}

/// Rejects unknown event families and versions without decoding an unsupported payload shape.
/// @param event_type Case-sensitive durable event spelling from an event envelope or draft.
/// @param schema_version Payload schema version recorded by that event.
/// @return Success for the active version or an explicitly supported historical version.
[[nodiscard]] inline Result<void> validate_active_event_schema(std::string_view event_type,
                                                               std::uint32_t schema_version) {
    const auto active_version = active_event_schema_version(event_type);
    if (!active_version)
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported, "The event type is not registered by the active runtime: " +
                                              std::string{event_type},
            "Recreate the project from its primary inputs with the current runtime."));
    const bool supported_legacy_memory_snapshot = event_type == "MemoryStateChanged" && schema_version == 2U;
    const bool supported_legacy_function_snapshot = event_type == "FunctionStateChanged" && schema_version == 3U;
    const bool supported_legacy_type_snapshot = event_type == "TypeStateChanged" && schema_version == 2U;
    if (schema_version != *active_version && !supported_legacy_memory_snapshot &&
        !supported_legacy_function_snapshot && !supported_legacy_type_snapshot)
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "Event " + std::string{event_type} + " uses unsupported schema version " +
                std::to_string(schema_version) + "; the active version is " + std::to_string(*active_version),
            "Recreate the project from its primary inputs with the current runtime."));
    return {};
}

} // namespace recode::core::events
