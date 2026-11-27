// Module purpose: This interface defines the bounded durable contract for complete analyzer-owned reference sets.
// Producers publish one exact scope replacement so replay and downstream projections can preserve unrelated rows.
export module recode.core.events.reference;

import std;
import recode.core.address;
import recode.core.diagnostics;
import recode.core.digest;
import recode.core.identifiers;
import recode.core.reference;
import recode.core.events.event;
import recode.core.events.schema_registry;

export namespace recode::core::events {

/// Stable event spelling for a complete producer-owned reference replacement.
inline constexpr std::string_view analyzer_reference_set_state_changed_event_type{"AnalyzerReferenceSetStateChanged"};
/// Stable event spelling for one hidden producer-owned reference-set staging part.
inline constexpr std::string_view analyzer_reference_set_part_event_type{"AnalyzerReferenceSetPart"};
/// Stable event spelling for atomic publication of a complete staged reference set.
inline constexpr std::string_view analyzer_reference_set_manifest_event_type{"AnalyzerReferenceSetManifest"};
/// Active schema for complete analyzer-owned reference set snapshots.
inline constexpr std::uint32_t analyzer_reference_event_schema_version{
    event_schema_versions::analyzer_reference_set_changed};
/// Active schema for one bounded analyzer reference-set staging part.
inline constexpr std::uint32_t analyzer_reference_part_event_schema_version{
    event_schema_versions::analyzer_reference_set_part};
/// Active schema for atomic activation of staged analyzer reference parts.
inline constexpr std::uint32_t analyzer_reference_manifest_event_schema_version{
    event_schema_versions::analyzer_reference_set_manifest};

/// Maximum references accepted in one atomic analyzer output replacement.
inline constexpr std::size_t maximum_analyzer_reference_set_rows{100'000U};

/// Maximum canonical bytes accepted for one serialized analyzer reference replacement.
inline constexpr std::size_t maximum_analyzer_reference_set_payload_bytes{32U * 1024U * 1024U};

/// Maximum row count in a reference-set part so every event remains below the encoded payload budget.
/// Reference serialization has variable-width metadata; keep this conservative and validate the actual byte count too.
inline constexpr std::size_t maximum_analyzer_reference_set_part_rows{1024U};

/// Maximum encoded bytes retained in one staged reference-set part event.
inline constexpr std::size_t maximum_analyzer_reference_set_part_payload_bytes{4U * 1024U * 1024U};

/// Maximum number of part digests accepted by one publication manifest.
inline constexpr std::size_t maximum_analyzer_reference_set_parts{32'768U};

/// Carries the validated scope and exact rows decoded from a completed reference-set event.
struct AnalyzerReferenceSet final {
    /// Stable resource or artifact identity whose outputs are being replaced.
    std::string scope;
    /// Stable analyzer producer namespace that owns the rows in this complete set.
    std::string producer_id;
    /// Semantic version of the completed producer implementation and effective profile.
    std::string producer_version;
    /// Fingerprint of the exact immutable input set consumed by this publication.
    std::string read_set_fingerprint;
    /// Canonically ordered references that replace this producer and scope's previous rows.
    std::vector<core::Reference> references;
};

/// Carries one validated bounded slice of an analyzer's complete scope replacement.
struct AnalyzerReferenceSetPart final {
    /// Unique publication identity shared by every part and its final manifest.
    std::string set_id;
    /// Zero-based position of this part in the ordered publication.
    std::size_t part_index{};
    /// Total number of parts declared before any part is committed.
    std::size_t part_count{};
    /// Producer, scope, input fingerprint, and references encoded in this bounded part.
    AnalyzerReferenceSet rows;
};

/// Describes the complete ordered part set that may atomically replace one producer scope.
struct AnalyzerReferenceSetManifest final {
    /// Unique publication identity shared by every part and this manifest.
    std::string set_id;
    /// Stable resource or artifact identity whose outputs are being replaced.
    std::string scope;
    /// Stable analyzer producer namespace that owns the rows in this complete set.
    std::string producer_id;
    /// Semantic version of the completed producer implementation and effective profile.
    std::string producer_version;
    /// Fingerprint of the exact immutable input set consumed by this publication.
    std::string read_set_fingerprint;
    /// Total row count across all ordered parts, including rows omitted from the read projection.
    std::uint64_t reference_count{};
    /// SHA-256 digests of exact part event payloads in zero-based part order.
    std::vector<std::string> part_payload_sha256;
};

/// Creates the deterministic row identity for one producer-owned reference.
/// @param scope Stable resource identity to which the complete producer set belongs.
/// @param producer_id Stable producer namespace that owns this row.
/// @param reference Query-visible reference facts used to derive the identity.
/// @return A versioned SHA-256 entity ID stable across reruns and replay.
[[nodiscard]] EntityId analyzer_reference_row_id(std::string_view scope, std::string_view producer_id,
                                                 const core::Reference& reference);

/// Returns the stable projection provenance owned by one analyzer reference producer and resource.
/// @param scope Stable resource identity to which the complete producer set belongs.
/// @param producer_id Stable producer namespace that owns the rows.
/// @return Exact provenance value used by replacement reducers to preserve other producers' rows.
[[nodiscard]] std::string analyzer_reference_provenance(std::string_view scope, std::string_view producer_id);

/// Creates a run-specific identity so a canceled publication cannot be confused with a later replacement.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace that owns the set.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param correlation Operation identity shared by the run and all of its part events.
/// @return Lowercase SHA-256 publication key shared by every part and the manifest.
[[nodiscard]] std::string analyzer_reference_set_publication_id(
    std::string_view scope, std::string_view producer_id, std::string_view producer_version,
    std::string_view read_set_fingerprint, const CorrelationId& correlation);

/// Encodes a complete producer-owned reference snapshot as one atomic durable event draft.
/// @param project Project whose projection receives this producer output.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace used for scoped replacement and idempotency.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param references Complete current references; an empty span deliberately withdraws all prior rows in scope.
/// @param correlation Request identity shared by this output and the enclosing analysis operation.
/// @return A bounded event draft or a diagnostic for invalid identities, rows, or payload size.
[[nodiscard]] core::Result<EventDraft> analyzer_reference_set_state_changed(
    const ProjectId& project, std::string scope, std::string producer_id, std::string producer_version,
    std::string read_set_fingerprint, std::span<const core::Reference> references,
    const CorrelationId& correlation);

/// Encodes one bounded reference slice for hidden staging under a complete producer scope replacement.
/// @param project Project whose projection receives this producer output.
/// @param set_id Unique publication identity shared with the final manifest.
/// @param part_index Zero-based position of this part within `part_count`.
/// @param part_count Complete number of parts expected before the scope can be activated.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace used for scoped replacement and idempotency.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param references Typed slice; stable IDs are generated when absent, then rows are ordered by that identity.
/// @param correlation Request identity shared by this output and the enclosing analysis operation.
/// @return A bounded part event or a diagnostic for invalid identities, rows, metadata, or payload size.
[[nodiscard]] core::Result<EventDraft> analyzer_reference_set_part(
    const ProjectId& project, std::string set_id, std::size_t part_index, std::size_t part_count,
    std::string scope, std::string producer_id, std::string producer_version, std::string read_set_fingerprint,
    std::span<const core::Reference> references, const CorrelationId& correlation);

/// Decodes one staged part and validates its row identities and publication coordinates.
/// @param event_type Event spelling selected by the durable envelope.
/// @param schema_version Event schema version selected by the durable envelope.
/// @param payload Canonical escaped-field bytes retained in the event log.
/// @return Validated staged rows or an event-corruption/unsupported-schema diagnostic.
[[nodiscard]] core::Result<AnalyzerReferenceSetPart>
decode_analyzer_reference_set_part(std::string_view event_type, std::uint32_t schema_version,
                                   std::string_view payload);

/// Encodes the final publication marker that activates a complete ordered set of staged reference parts.
/// @param project Project whose projection receives this producer output.
/// @param set_id Unique publication identity shared with the staged parts.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace used for scoped replacement and idempotency.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param reference_count Total number of rows across every part.
/// @param part_payload_sha256 SHA-256 digest for each exact part payload, in part order; empty for an empty set.
/// @param correlation Request identity shared by this output and the enclosing analysis operation.
/// @return A bounded manifest event or a diagnostic for invalid metadata, digests, or payload size.
[[nodiscard]] core::Result<EventDraft> analyzer_reference_set_manifest(
    const ProjectId& project, std::string set_id, std::string scope, std::string producer_id,
    std::string producer_version, std::string read_set_fingerprint, std::uint64_t reference_count,
    std::span<const std::string> part_payload_sha256, const CorrelationId& correlation);

/// Decodes the manifest that verifies staged parts before changing the active owner/scope head.
/// @param event_type Event spelling selected by the durable envelope.
/// @param schema_version Event schema version selected by the durable envelope.
/// @param payload Canonical escaped-field bytes retained in the event log.
/// @return Validated publication metadata or an event-corruption/unsupported-schema diagnostic.
[[nodiscard]] core::Result<AnalyzerReferenceSetManifest>
decode_analyzer_reference_set_manifest(std::string_view event_type, std::uint32_t schema_version,
                                       std::string_view payload);

/// Decodes and validates one complete analyzer reference set, including exact row identities and collection bounds.
/// @param event_type Event spelling selected by the durable envelope.
/// @param schema_version Event schema version selected by the durable envelope.
/// @param payload Canonical escaped-field bytes retained in the event log.
/// @return Validated producer replacement or an event-corruption/unsupported-schema diagnostic.
[[nodiscard]] core::Result<AnalyzerReferenceSet>
decode_analyzer_reference_set(std::string_view event_type, std::uint32_t schema_version, std::string_view payload);

} // namespace recode::core::events
