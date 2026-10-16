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

export namespace recode::core::events {

/// Stable event spelling for a complete producer-owned reference replacement.
inline constexpr std::string_view analyzer_reference_set_state_changed_event_type{"AnalyzerReferenceSetStateChanged"};

/// Maximum references accepted in one atomic analyzer output replacement.
inline constexpr std::size_t maximum_analyzer_reference_set_rows{100'000U};

/// Maximum canonical bytes accepted for one serialized analyzer reference replacement.
inline constexpr std::size_t maximum_analyzer_reference_set_payload_bytes{32U * 1024U * 1024U};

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

/// Creates the deterministic row identity for one producer-owned reference.
/// @param scope Stable resource identity to which the complete producer set belongs.
/// @param producer_id Stable producer namespace that owns this row.
/// @param reference Query-visible reference facts used to derive the identity.
/// @return A versioned SHA-256 entity ID stable across reruns and replay.
[[nodiscard]] EntityId analyzer_reference_row_id(std::string_view scope, std::string_view producer_id,
                                                 const core::Reference& reference);

/// Reproduces the original analyzer-reference identity for schema-1 event replay only.
/// @param scope Stable resource identity that owns the complete producer set.
/// @param producer_id Stable analyzer namespace that owns the row.
/// @param reference Schema-1 reference facts decoded from the historical event payload.
/// @return The legacy version-1 digest required to validate existing durable event rows.
[[nodiscard]] EntityId analyzer_reference_row_id_v1(std::string_view scope, std::string_view producer_id,
                                                    const core::Reference& reference);

/// Returns the stable projection provenance owned by one analyzer reference producer and resource.
/// @param scope Stable resource identity to which the complete producer set belongs.
/// @param producer_id Stable producer namespace that owns the rows.
/// @return Exact provenance value used by replacement reducers to preserve other producers' rows.
[[nodiscard]] std::string analyzer_reference_provenance(std::string_view scope, std::string_view producer_id);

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

/// Decodes and validates one complete analyzer reference set, including exact row identities and collection bounds.
/// @param event_type Event spelling selected by the durable envelope.
/// @param schema_version Event schema version selected by the durable envelope.
/// @param payload Canonical escaped-field bytes retained in the event log.
/// @return Validated producer replacement or an event-corruption/unsupported-schema diagnostic.
[[nodiscard]] core::Result<AnalyzerReferenceSet>
decode_analyzer_reference_set(std::string_view event_type, std::uint32_t schema_version, std::string_view payload);

} // namespace recode::core::events
