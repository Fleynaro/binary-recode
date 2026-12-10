// Module purpose: Provides a small indexed projection catalog for staged and published program-analysis products.
export module recode.runtime.program_analysis.analysis_catalog;

import std;
import recode.core;
import recode.core.contracts.class_recovery;
import recode.observability.telemetry;
import recode.runtime.storage.sqlite_connection;

export namespace recode::runtime::program_analysis {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
namespace storage = recode::runtime::storage;

/// Records how one function contributes to a staged Global DFG set.
enum class DfgFunctionAvailability : std::uint8_t { built, external, unavailable };

/// Compact catalog row for one function in a DFG generation.
struct DfgGenerationFunction final {
    /// Stable function identity ordered for keyset paging.
    std::string function_key;
    /// Availability of a body-backed local graph.
    DfgFunctionAvailability availability{DfgFunctionAvailability::unavailable};
    /// Immutable canonical body locator for a built graph.
    std::string body_locator;
    /// Graph publication revision recorded in the canonical body object.
    std::uint64_t graph_revision{};
    /// Function-local source revision recorded before the graph builder assigned its revision.
    std::uint64_t source_body_revision{};
    /// Bounded stable reason when the function does not have a body-backed graph.
    std::string frontier_reason;
};

/// Coverage totals sealed with a DFG set; they are not inferred from omitted rows.
struct DfgGenerationCoverage final {
    /// Number of project function rows observed by the source inventory.
    std::uint64_t functions_seen{};
    /// Number of rows with a body-backed local graph.
    std::uint64_t graphs_built{};
    /// Number of external declarations intentionally represented without a local body graph.
    std::uint64_t external_functions{};
    /// Number of internal functions whose body could not be materialized.
    std::uint64_t unavailable_functions{};
};

/// Metadata returned for the one atomically published DFG generation.
struct ActiveDfgGeneration final {
    /// Immutable DFG generation identity.
    std::string generation_id;
    /// Project revision whose source rows were read by the publisher.
    std::uint64_t source_revision{};
    /// Monotonic active-pointer publication sequence.
    std::uint64_t publication_revision{};
    /// Coverage recorded at seal time.
    DfgGenerationCoverage coverage;
    /// True when some internal functions have explicit unavailable frontiers.
    bool partial{};
};

/// Metadata for one immutable PSM snapshot derived from an exact sealed DFG generation.
struct PsmGeneration final {
    /// Stable identity for the compact semantic snapshot and its analysis policy.
    std::string generation_id;
    /// Exact immutable DFG product consumed by this snapshot.
    std::string dfg_generation_id;
    /// Project source revision shared by the pinned DFG and PSM products.
    std::uint64_t source_revision{};
    /// Stable content-addressed snapshot locator returned by the PSM snapshot store.
    std::string snapshot_locator;
    /// Semantic model identity returned by Class Recovery.
    std::string model_id;
    /// Encoded immutable snapshot size and semantic coverage counters.
    std::uint64_t encoded_byte_count{};
    std::uint64_t function_count{};
    std::uint64_t occurrence_count{};
    /// True only when the model contains no known semantic-analysis frontier.
    bool complete{};
};

/// Active semantic snapshot with its publication sequence and freshness relative to the current DFG pointer.
struct ActivePsmGeneration final {
    PsmGeneration generation;
    std::uint64_t publication_revision{};
    bool fresh{};
};

/// One immutable DFG/PSM compatibility manifest selected through the active bundle pointer.
struct ActiveAnalysisBundle final {
    std::string bundle_id;
    std::string dfg_generation_id;
    std::optional<std::string> psm_generation_id;
    std::uint64_t source_revision{};
    std::uint64_t publication_revision{};
};

/// One old bundle row eligible for a later, catalog-fenced reclamation phase.
struct AnalysisBundleGcCandidate final {
    /// Monotonic order assigned when this immutable bundle was first published.
    std::uint64_t publication_order{};
    /// Product identities that remain reachable through this historical bundle until it is retired.
    std::string bundle_id;
    std::string dfg_generation_id;
    std::optional<std::string> psm_generation_id;
    std::uint64_t source_revision{};
};

/// Bounded page of bundles older than the keep-last window and outside active reader/staging protection.
struct AnalysisBundleGcCandidatePage final {
    /// Eligible historical products returned from the inspected publication-order slice.
    std::vector<AnalysisBundleGcCandidate> candidates;
    /// Exclusive scan cursor when another candidate or publication-order slice remains.
    std::optional<std::uint64_t> next_publication_order;
    /// Number of publication-order rows inspected in this bounded scan slice, including protected rows.
    std::uint32_t scanned_bundle_count{};
    /// True when another candidate was omitted or a later publication-order slice still needs inspection.
    bool has_more{};
    /// True when an active DFG or PSM staging writer conservatively deferred the entire page.
    bool deferred_by_staging{};
    /// True when a recently expired or released reader lease still protects historical bundle data.
    bool deferred_by_reader_grace{};
};

/// Durable handoff from retention selection to the restartable analysis artifact collector.
struct AnalysisBundleRetirement final {
    /// Monotonic journal row identity used for bounded recovery paging.
    std::uint64_t retirement_id{};
    /// Retired immutable bundle identity.
    std::string bundle_id;
    /// DFG product whose reachability must be rechecked before reclaiming any body or page.
    std::string dfg_generation_id;
    /// Optional PSM product whose reachability must be rechecked before reclaiming its snapshot.
    std::optional<std::string> psm_generation_id;
    /// Bundle publication order retained for audit and deterministic recovery.
    std::uint64_t publication_order{};
    /// Source epoch retained for audit and deterministic recovery.
    std::uint64_t source_revision{};
    /// Journal phase: detachment, PSM snapshot cleanup, DFG payload cleanup, or a terminal retained/reclaimed state.
    std::string state;
};

/// Bounded durable page of bundle retirements awaiting payload-reachability processing.
struct AnalysisBundleRetirementPage final {
    std::vector<AnalysisBundleRetirement> retirements;
    std::optional<std::uint64_t> next_retirement_id;
    bool has_more{};
};

/// Outcome of one bounded cleanup phase for a retired bundle's PSM snapshot.
struct AnalysisBundleSnapshotGcStep final {
    /// Stable journal phase after this operation.
    std::string state;
    /// True when the snapshot store removed the one now-unreachable snapshot.
    bool snapshot_removed{};
    /// True when another generation owns the same snapshot bytes and cleanup conservatively retained them.
    bool snapshot_shared{};
    /// True when this PSM snapshot phase is complete; later DFG object phases may still remain.
    bool phase_complete{};
};

/// Outcome of one bounded cleanup step for generation-scoped normalized PSM rows.
struct AnalysisBundlePsmIndexGcStep final {
    /// Durable journal phase after this operation.
    std::string state;
    /// Number of normalized rows removed by this bounded step.
    std::uint32_t rows_removed{};
    /// True when all normalized PSM rows and the generation manifest are gone.
    bool phase_complete{};
};

/// Outcome of one bounded DFG body/page cleanup step for an unreachable retired generation.
struct AnalysisBundleDfgGcStep final {
    /// Durable cleanup phase after the step.
    std::string state;
    /// True when this step removed one physical content-addressed DFG object.
    bool object_removed{};
    /// True when the referenced object remains reachable from another generation.
    bool object_shared{};
    /// True after the retired DFG catalog rows were safely removed or retained behind an explicit sharing state.
    bool phase_complete{};
};

/// Durable lease protecting every product named by one published bundle while a bounded query continues.
struct ProgramAnalysisBundleReadPin final {
    /// SQLite-assigned identity; serialized as decimal text in client cursors to avoid JavaScript precision loss.
    std::uint64_t pin_id{};
    /// Exact immutable DFG/PSM manifest protected by this lease.
    ActiveAnalysisBundle bundle;
    /// Opaque owner token required to renew or release the pin.
    std::string owner_id;
    /// Unix epoch expiry in milliseconds; dead process pins are reclaimed after this time.
    std::uint64_t expires_at_unix_ms{};
};

/// Bounded continuation page of generation membership rows.
struct DfgGenerationFunctionPage final {
    /// Membership rows selected in stable function-key order.
    std::vector<DfgGenerationFunction> functions;
    /// Exclusive function key for the next page.
    std::optional<std::string> next_function_key;
    /// True only when bounded look-ahead found another membership row.
    bool has_more{};
};

/// Compact persisted membership connecting one semantic object view to a source function.
struct PsmFunctionGroupIndexRow final {
    std::string function_key;
    std::uint32_t group_id{};
    std::uint32_t function_root_count{};
    std::uint32_t root_count{};
    std::uint32_t field_count{};
    std::uint32_t related_group_count{};
    bool incomplete{};
    bool stack_activation_ambiguous{};
    std::optional<std::uint32_t> observed_layout_shape;
    std::optional<std::uint32_t> abstract_region;
};

/// Machine field evidence row projected for bounded PSM inspection.
struct PsmFieldIndexRow final {
    std::uint32_t group_id{};
    std::uint32_t field_index{};
    std::int64_t byte_offset{};
    std::uint32_t access_width_bytes{};
    std::optional<std::uint32_t> logical_begin_bit;
    std::optional<std::uint32_t> logical_end_bit;
    std::string bit_mappings_json;
    std::optional<std::int64_t> array_stride_bytes;
    std::string address_terms_json;
    std::string operation_anchor;
    std::string content_anchor;
    /// Dense PSM function identity and local Low P-code operation ID for exact source navigation.
    std::uint32_t operation_function_index{};
    std::uint64_t operation_local_id{};
    /// Optional content-value identity; absence means the observation has no local value endpoint.
    std::optional<std::uint32_t> content_function_index;
    std::optional<std::uint8_t> content_node_kind;
    std::uint64_t content_local_id{};
    /// Resolved from the compact per-generation function dictionary when a page is read.
    std::string operation_function_key;
    std::string content_function_key;
    std::string guard;
    std::uint8_t evidence_strength{};
    std::uint32_t context_id{};
    bool is_write{};
};

/// One compact, deduplicated function-key dictionary row referenced by field occurrence indexes.
struct PsmFunctionIdentityIndexRow final {
    std::uint32_t function_index{};
    std::string function_key;
};

/// One directed, generation-owned relationship between two semantic object groups.
struct PsmGroupRelationIndexRow final {
    std::uint32_t group_id{};
    std::uint32_t related_group_id{};
};

/// One generation-owned, deduplicated typed-context payload used by field evidence and callers.
struct PsmContextIndexRow final {
    std::uint32_t context_id{};
    std::string payload_json;
};

/// One unresolved semantic dependency projected for bounded, indexed inspection.
struct PsmFrontierIndexRow final {
    std::uint32_t frontier_index{};
    std::optional<std::string> function_key;
    std::optional<std::uint32_t> group_id;
    std::string reason;
    std::string payload_json;
};

/// One operation-qualified resolved CALLIND fact with a stable payload containing target and proof provenance.
struct PsmDispatchIndexRow final {
    std::string function_key;
    std::string callsite_anchor;
    /// Exact graph-local CALLIND operation ID used to resolve this row without scanning a function's dispatches.
    std::uint64_t operation_local_id{};
    std::string payload_json;
};

/// Keyset page of unresolved semantic dependencies from one immutable PSM generation.
struct PsmFrontierIndexPage final {
    std::vector<PsmFrontierIndexRow> frontiers;
    std::optional<std::uint32_t> next_frontier_index;
    bool has_more{};
};

/// Bounded stable-anchor page of indirect-call target evidence for one function.
struct PsmDispatchIndexPage final {
    std::vector<PsmDispatchIndexRow> dispatches;
    std::optional<std::string> next_callsite_anchor;
    bool has_more{};
};

/// One semantic-tag assignment stored as part of the immutable PSM generation.
struct PsmTagAssignmentIndexRow final {
    std::uint64_t assignment_index{};
    std::string tag;
    std::uint32_t semantic_domain{};
    std::uint32_t context_id{};
    std::uint8_t strength{};
};

/// Bounded keyset page of tag assignments from one sealed PSM generation.
struct PsmTagAssignmentIndexPage final {
    std::vector<PsmTagAssignmentIndexRow> assignments;
    std::optional<std::uint64_t> next_assignment_index;
    bool has_more{};
};

/// Keyset page of function-scoped object-view memberships.
struct PsmFunctionGroupIndexPage final {
    std::vector<PsmFunctionGroupIndexRow> groups;
    std::optional<std::uint32_t> next_group_id;
    bool has_more{};
};

/// One graph-local root or direct field-evidence occurrence mapped to a PSM object view.
struct PsmNodeViewIndexRow final {
    std::string function_key;
    std::string node_kind;
    std::uint64_t local_id{};
    std::uint32_t group_id{};
};

/// Bounded object-view page selected by one function-local Global DFG node identity.
struct PsmNodeViewIndexPage final {
    std::vector<PsmFunctionGroupIndexRow> groups;
    std::optional<std::uint32_t> next_group_id;
    bool has_more{};
};

/// Keyset page of machine field evidence for one object view.
struct PsmFieldIndexPage final {
    std::vector<PsmFieldIndexRow> fields;
    std::optional<std::uint32_t> next_field_index;
    bool has_more{};
};

/// Selects which stable DFG provenance anchor is used for reverse field-evidence lookup.
enum class PsmFieldAnchorKind : std::uint8_t { operation, content };

/// Composite keyset cursor for field evidence that shares one stable DFG anchor.
struct PsmFieldAnchorCursor final {
    std::uint32_t group_id{};
    std::uint32_t field_index{};
};

/// Bounded field-evidence page selected by one operation or value provenance anchor.
struct PsmFieldAnchorIndexPage final {
    std::vector<PsmFieldIndexRow> fields;
    std::optional<PsmFieldAnchorCursor> next_cursor;
    bool has_more{};
};

/// Keyset page of related semantic object-group identities.
struct PsmGroupRelationIndexPage final {
    std::vector<PsmGroupRelationIndexRow> relations;
    std::optional<std::uint32_t> next_related_group_id;
    bool has_more{};
};

/// One durable typed semantic relation with stable function-local endpoints and its bounded proof payload.
struct PsmSemanticRelationIndexRow final {
    std::uint32_t relation_index{};
    std::string source_function_key;
    std::string source_node_kind;
    std::uint64_t source_local_id{};
    std::string destination_function_key;
    std::string destination_node_kind;
    std::uint64_t destination_local_id{};
    std::uint8_t relation_kind{};
    std::string payload_json;
};

/// Stable continuation key in the relation query's kind-then-source-order index.
struct PsmSemanticRelationCursor final {
    std::uint8_t relation_kind{};
    std::uint32_t relation_index{};
};

/// Bounded incoming or outgoing typed relation page for one exact function-local DFG node.
struct PsmSemanticRelationIndexPage final {
    std::vector<PsmSemanticRelationIndexRow> relations;
    std::optional<PsmSemanticRelationCursor> next_cursor;
    bool has_more{};
};

/// One bounded item in a semantic relation's proof DAG, stored independently from its compact relation row.
struct PsmSemanticProofIndexRow final {
    std::uint32_t relation_index{};
    std::uint32_t proof_index{};
    std::string payload_json;
};

/// Stable keyset cursor in one relation's proof-item stream.
struct PsmSemanticProofCursor final {
    std::uint32_t proof_index{};
};

/// Bounded page of proof-DAG items belonging to one persisted semantic relation.
struct PsmSemanticProofIndexPage final {
    /// Compact relation claim whose proof items are returned by this page, when the relation is published.
    std::optional<PsmSemanticRelationIndexRow> relation;
    std::vector<PsmSemanticProofIndexRow> proofs;
    std::optional<PsmSemanticProofCursor> next_cursor;
    bool has_more{};
};

inline constexpr std::size_t maximum_psm_semantic_relation_payload_bytes{48U * 1024U};
inline constexpr std::uint32_t maximum_psm_semantic_relation_page_size{16U};
inline constexpr std::size_t maximum_psm_semantic_proof_payload_bytes{8U * 1024U};
inline constexpr std::uint32_t maximum_psm_semantic_proof_page_size{16U};

/// Stable summary for one semantic object group together with a bounded page of contributing functions.
struct PsmGroupSummary final {
    std::uint32_t group_id{};
    std::uint32_t root_count{};
    std::uint32_t field_count{};
    std::uint32_t related_group_count{};
    bool incomplete{};
    bool stack_activation_ambiguous{};
    std::optional<std::uint32_t> observed_layout_shape;
    std::optional<std::uint32_t> abstract_region;
};

/// One function-to-group contribution, retained as a value row for paged client inspection.
struct PsmGroupContributor final {
    std::string function_key;
    std::uint32_t function_root_count{};
};

/// Bounded group summary response; contributor enumeration uses a function-key keyset cursor.
struct PsmGroupSummaryPage final {
    PsmGroupSummary summary;
    std::vector<PsmGroupContributor> contributors;
    std::optional<std::string> next_function_key;
    bool has_more{};
};

/// Stores DFG generation metadata and membership rows in the project's existing indexed projection.
/// Large input bodies remain in ObjectStore; this catalog only stores compact identities and checked locators.
class ProgramAnalysisCatalog final {
public:
    /// Bounds durable reader-pin rows and concurrent bundle readers per project catalog.
    static constexpr std::size_t maximum_active_analysis_bundle_reader_pins{4096U};
    /// Caps publication-order rows examined by one advisory garbage-collection query.
    static constexpr std::uint32_t maximum_analysis_bundle_gc_scan_rows{512U};
    /// Keeps a just-finished request generation alive beyond its lease to cover in-flight filesystem reads.
    static constexpr std::chrono::milliseconds analysis_bundle_reader_gc_grace{std::chrono::minutes{15}};

    /// Opens the catalog on a secondary connection to projection.sqlite.
    [[nodiscard]] static core::Result<std::shared_ptr<ProgramAnalysisCatalog>>
    open(std::shared_ptr<storage::SqliteConnection> connection, std::string project_id) {
        if (!connection || project_id.empty() || project_id.size() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Program-analysis catalog requires a projection connection and project identity"));
        auto catalog = std::shared_ptr<ProgramAnalysisCatalog>(
            new ProgramAnalysisCatalog{std::move(connection), std::move(project_id)});
        if (const auto initialized = catalog->initialize(); !initialized)
            return std::unexpected(initialized.error());
        return catalog;
    }

    /// Begins or takes over one staging generation using a monotonic claim-attempt fence.
    [[nodiscard]] core::Result<void> begin_dfg_generation(std::string_view generation_id,
                                                          std::uint64_t source_revision,
                                                          std::uint64_t writer_fence,
                                                          std::string_view writer_owner) {
        telemetry::Span span{"program_analysis.catalog.begin_dfg_generation", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(generation_id) || !valid_sqlite_integer(source_revision) || source_revision == 0U ||
            !valid_sqlite_integer(writer_fence) || writer_fence == 0U || writer_owner.empty() ||
            writer_owner.size() > 256U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "DFG generation identity, source revision, or writer fence is invalid");
            span.fail(error, "validate_generation_request");
            return std::unexpected(std::move(error));
        }
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_transaction", begun.error());
        const std::array<std::string, 1U> key{std::string{generation_id}};
        const auto existing = connection_->query_text_rows(
            "SELECT source_revision,state,writer_fence,writer_owner FROM program_analysis_dfg_generation_v1 "
            "WHERE generation_id=?;",
            key);
        if (!existing) {
            rollback();
            return fail(span, "read_generation", existing.error());
        }
        if (existing->empty()) {
            const std::array<std::string, 4U> values{std::string{generation_id},
                                                    std::to_string(source_revision),
                                                    std::to_string(writer_fence), std::string{writer_owner}};
            if (const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_dfg_generation_v1(generation_id,source_revision,state,writer_fence,"
                    "writer_owner) VALUES(?,?,'staging',?,?);",
                    values);
                !inserted) {
                rollback();
                return fail(span, "insert_generation", inserted.error());
            }
        } else {
            if (existing->front().size() != 4U) {
                rollback();
                return fail(span, "validate_generation_row",
                            core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "DFG generation catalog returned a malformed row"));
            }
            const auto old_revision = parse_u64(existing->front()[0]);
            const auto old_fence = parse_u64(existing->front()[2]);
            if (!old_revision || !old_fence) {
                rollback();
                return fail(span, "parse_generation_row",
                            !old_revision ? old_revision.error() : old_fence.error());
            }
            if (old_revision.value() != source_revision || existing->front()[1] != "staging" ||
                writer_fence < old_fence.value() ||
                (writer_fence == old_fence.value() && writer_owner != existing->front()[3])) {
                rollback();
                auto error = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "DFG staging generation is sealed, belongs to another source revision, or has a newer writer");
                return fail(span, "reject_stale_generation_writer", std::move(error));
            }
            if (writer_fence > old_fence.value()) {
                const std::array<std::string, 3U> values{std::to_string(writer_fence), std::string{writer_owner},
                                                         std::string{generation_id}};
                if (const auto updated = connection_->execute_cached(
                        "UPDATE program_analysis_dfg_generation_v1 SET writer_fence=?,writer_owner=? "
                        "WHERE generation_id=? AND state='staging';",
                        values);
                    !updated || *updated != 1) {
                    rollback();
                    return fail(span, "take_over_generation_writer",
                                updated ? core::Error::make(core::DiagnosticCode::conflict,
                                                            "DFG staging writer fence changed during takeover")
                                        : updated.error());
                }
            }
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_generation", committed.error());
        }
        span.attribute("recode.program_analysis.dfg_generation.source_revision",
                       static_cast<std::int64_t>(source_revision));
        span.attribute("recode.program_analysis.dfg_generation.writer_fence",
                       static_cast<std::int64_t>(writer_fence));
        span.result("staging");
        return {};
    }

    /// Adds one idempotent membership/frontier row while the caller still owns the staging fence.
    [[nodiscard]] core::Result<void> write_dfg_function(std::string_view generation_id,
                                                        std::uint64_t writer_fence,
                                                        std::string_view writer_owner,
                                                        const DfgGenerationFunction& function) {
        telemetry::Span span{"program_analysis.catalog.write_dfg_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(generation_id) || !valid_sqlite_integer(writer_fence) || writer_fence == 0U ||
            writer_owner.empty() || writer_owner.size() > 256U || function.function_key.empty() ||
            function.function_key.size() > 16U * 1024U ||
            function.frontier_reason.size() > 1024U ||
            (function.availability == DfgFunctionAvailability::built &&
             (!valid_locator(function.body_locator) || function.graph_revision == 0U ||
              function.source_body_revision == 0U || !valid_sqlite_integer(function.graph_revision) ||
              !valid_sqlite_integer(function.source_body_revision))) ||
            (function.availability != DfgFunctionAvailability::built &&
             (!function.body_locator.empty() || function.graph_revision != 0U || function.source_body_revision != 0U ||
              function.frontier_reason.empty()))) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "DFG function membership has invalid identity or availability metadata");
            span.fail(error, "validate_function_membership");
            return std::unexpected(std::move(error));
        }
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_transaction", begun.error());
        const std::array<std::string, 1U> key{std::string{generation_id}};
        const auto generation = connection_->query_text_rows(
            "SELECT state,writer_fence,writer_owner FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
            key);
        if (!generation || generation->size() != 1U || generation->front().size() != 3U ||
            generation->front()[0] != "staging" || generation->front()[1] != std::to_string(writer_fence) ||
            generation->front()[2] != writer_owner) {
            rollback();
            return fail(span, "check_writer_fence",
                        generation ? core::Error::make(core::DiagnosticCode::conflict,
                                                       "DFG membership writer lost its staging fence")
                                   : generation.error());
        }
        const auto state = availability_name(function.availability);
        const auto entry = stable_function_entry(function.function_key);
        const std::array<std::string, 10U> values{std::string{generation_id}, function.function_key, std::string{state},
                                                 function.body_locator, std::to_string(function.graph_revision),
                                                 std::to_string(function.source_body_revision),
                                                 function.frontier_reason, entry ? entry->first : std::string{},
                                                 entry ? entry->second : std::string{}, std::string{writer_owner}};
        if (const auto inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_dfg_function_v1(generation_id,function_key,availability,body_locator,"
                "graph_revision,source_body_revision,frontier_reason,entry_space,entry_offset,writer_owner) "
                "VALUES(?,?,?,?,?,?,?,?,?,?) "
                "ON CONFLICT(generation_id,function_key) DO NOTHING;",
                values);
            !inserted) {
            rollback();
            return fail(span, "insert_function_membership", inserted.error());
        }
        const std::array<std::string, 2U> lookup{std::string{generation_id}, function.function_key};
        const auto existing = connection_->query_text_rows(
            "SELECT availability,body_locator,graph_revision,source_body_revision,frontier_reason,entry_space,"
            "entry_offset,writer_owner "
            "FROM program_analysis_dfg_function_v1 WHERE generation_id=? AND function_key=?;",
            lookup);
        if (!existing || existing->size() != 1U || existing->front().size() != 8U ||
            existing->front()[0] != state || existing->front()[1] != function.body_locator ||
            existing->front()[2] != std::to_string(function.graph_revision) ||
            existing->front()[3] != std::to_string(function.source_body_revision) ||
            existing->front()[4] != function.frontier_reason ||
            existing->front()[5] != (entry ? entry->first : std::string{}) ||
            existing->front()[6] != (entry ? entry->second : std::string{})) {
            rollback();
            return fail(span, "validate_idempotent_membership",
                        existing ? core::Error::make(core::DiagnosticCode::conflict,
                                                     "DFG generation already contains different function evidence")
                                 : existing.error());
        }
        // Membership evidence is immutable and may have been checkpointed by a worker whose lease expired.
        // The generation-level fence above authorizes this writer; retaining the original row owner must not
        // prevent an idempotent retry from adopting the already durable evidence.
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_function_membership", committed.error());
        }
        span.attribute("recode.program_analysis.dfg_generation.function_availability", state);
        span.result("recorded");
        return {};
    }

    /// Counts the durable staging membership rows after a bounded worker batch or replay.
    /// @param generation_id Staging generation whose rows are counted by its primary-key range.
    /// @param writer_fence Current queue claim attempt; stale workers cannot inspect mutable staging state.
    /// @param writer_owner Current lease owner associated with the claim.
    /// @return Exact membership totals suitable for the next task checkpoint or generation seal.
    [[nodiscard]] core::Result<DfgGenerationCoverage> staging_dfg_coverage(
        std::string_view generation_id, std::uint64_t writer_fence, std::string_view writer_owner) const {
        telemetry::Span span{"program_analysis.catalog.staging_coverage", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(generation_id) || writer_fence == 0U ||
            !valid_sqlite_integer(writer_fence) || writer_owner.empty() || writer_owner.size() > 256U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "DFG staging coverage request has an invalid writer identity");
            span.fail(error, "validate_staging_coverage_request");
            return std::unexpected(std::move(error));
        }
        const std::array<std::string, 1U> key{std::string{generation_id}};
        const auto generation = connection_->query_text_rows(
            "SELECT state,writer_fence,writer_owner FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
            key);
        if (!generation)
            return fail(span, "read_generation", generation.error());
        if (generation->size() != 1U || generation->front().size() != 3U ||
            generation->front()[0] != "staging" || generation->front()[1] != std::to_string(writer_fence) ||
            generation->front()[2] != writer_owner) {
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "DFG staging coverage reader lost its writer fence");
            return fail(span, "check_writer_fence", std::move(error));
        }
        const auto rows = connection_->query_text_rows(
            "SELECT count(*),count(CASE WHEN availability='built' THEN 1 END),"
            "count(CASE WHEN availability='external' THEN 1 END),"
            "count(CASE WHEN availability='unavailable' THEN 1 END) "
            "FROM program_analysis_dfg_function_v1 WHERE generation_id=?;",
            key);
        if (!rows || rows->size() != 1U || rows->front().size() != 4U) {
            auto error = rows ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                  "DFG staging coverage query returned an invalid row")
                              : rows.error();
            return fail(span, "count_staging_rows", std::move(error));
        }
        std::array<std::uint64_t, 4U> counts{};
        for (std::size_t index{}; index < counts.size(); ++index) {
            const auto parsed = parse_u64((*rows)[0][index]);
            if (!parsed)
                return fail(span, "parse_staging_count", parsed.error());
            counts[index] = parsed.value();
        }
        span.attribute("recode.program_analysis.dfg_generation.function_count",
                       static_cast<std::int64_t>(counts[0]));
        span.result("counted");
        return DfgGenerationCoverage{counts[0], counts[1], counts[2], counts[3]};
    }

    /// Looks up one already committed staging row so a resumed worker can skip expensive, nondeterministic revisions.
    [[nodiscard]] core::Result<std::optional<DfgGenerationFunction>> staging_dfg_function(
        std::string_view generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::string_view function_key) const {
        telemetry::Span span{"program_analysis.catalog.staging_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(generation_id) || writer_fence == 0U ||
            !valid_sqlite_integer(writer_fence) || writer_owner.empty() || writer_owner.size() > 256U ||
            function_key.empty() || function_key.size() > 16U * 1024U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "DFG staging membership lookup has invalid identity bounds");
            span.fail(error, "validate_staging_function_request");
            return std::unexpected(std::move(error));
        }
        const std::array<std::string, 1U> generation_key{std::string{generation_id}};
        const auto generation = connection_->query_text_rows(
            "SELECT state,writer_fence,writer_owner FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
            generation_key);
        if (!generation)
            return fail(span, "read_generation", generation.error());
        if (generation->size() != 1U || generation->front().size() != 3U ||
            generation->front()[0] != "staging" || generation->front()[1] != std::to_string(writer_fence) ||
            generation->front()[2] != writer_owner) {
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "DFG staging lookup lost its writer fence");
            return fail(span, "check_writer_fence", std::move(error));
        }
        const auto rows = connection_->query_text_rows(
            "SELECT availability,body_locator,graph_revision,source_body_revision,frontier_reason "
            "FROM program_analysis_dfg_function_v1 WHERE generation_id=? AND function_key=?;",
            std::array<std::string, 2U>{std::string{generation_id}, std::string{function_key}});
        if (!rows)
            return fail(span, "query_membership", rows.error());
        if (rows->empty()) {
            span.result("not_found");
            return std::optional<DfgGenerationFunction>{};
        }
        if (rows->size() != 1U || rows->front().size() != 5U) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "DFG staging membership row has an invalid shape");
            return fail(span, "validate_membership_shape", std::move(error));
        }
        const auto availability = parse_availability((*rows)[0][0]);
        const auto graph_revision = parse_u64((*rows)[0][2]);
        const auto source_body_revision = parse_u64((*rows)[0][3]);
        if (!availability || !graph_revision || !source_body_revision) {
            auto error = !availability ? availability.error()
                         : !graph_revision ? graph_revision.error()
                                           : source_body_revision.error();
            return fail(span, "parse_membership", std::move(error));
        }
        span.result("found");
        return std::optional<DfgGenerationFunction>{DfgGenerationFunction{
            std::string{function_key}, availability.value(), (*rows)[0][1], graph_revision.value(),
            source_body_revision.value(), (*rows)[0][4]}};
    }

    /// Reads a bounded, stable keyset page from the current staging generation for final graph-revision refresh.
    [[nodiscard]] core::Result<DfgGenerationFunctionPage> staging_dfg_function_page(
        std::string_view generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::optional<std::string_view> after_function_key, std::uint32_t limit = 128U) const {
        telemetry::Span span{"program_analysis.catalog.staging_function_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(generation_id) || writer_fence == 0U || !valid_sqlite_integer(writer_fence) ||
            writer_owner.empty() || writer_owner.size() > 256U || limit == 0U || limit > 512U ||
            (after_function_key && after_function_key->size() > 16U * 1024U)) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "DFG staging page request is outside its supported bounds");
            span.fail(error, "validate_staging_page_request");
            return std::unexpected(std::move(error));
        }
        const auto generation = connection_->query_text_rows(
            "SELECT state,writer_fence,writer_owner FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
            std::array<std::string, 1U>{std::string{generation_id}});
        if (!generation)
            return fail(span, "read_generation", generation.error());
        if (generation->size() != 1U || generation->front().size() != 3U ||
            generation->front()[0] != "staging" || generation->front()[1] != std::to_string(writer_fence) ||
            generation->front()[2] != writer_owner) {
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "DFG staging page reader lost its writer fence");
            return fail(span, "check_writer_fence", std::move(error));
        }
        const auto rows = connection_->query_text_rows(
            "SELECT function_key,availability,body_locator,graph_revision,source_body_revision,frontier_reason "
            "FROM program_analysis_dfg_function_v1 WHERE generation_id=? AND function_key>? "
            "ORDER BY function_key LIMIT ?;",
            std::array<std::string, 3U>{std::string{generation_id},
                                        after_function_key ? std::string{*after_function_key} : std::string{},
                                        std::to_string(limit + 1U)});
        if (!rows)
            return fail(span, "query_staging_members", rows.error());
        DfgGenerationFunctionPage page;
        page.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        page.functions.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 6U) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "DFG staging page contains a malformed membership row");
                return fail(span, "validate_staging_member", std::move(error));
            }
            const auto availability = parse_availability(row[1]);
            const auto graph_revision = parse_u64(row[3]);
            const auto source_body_revision = parse_u64(row[4]);
            if (!availability || !graph_revision || !source_body_revision) {
                auto error = !availability ? availability.error()
                             : !graph_revision ? graph_revision.error()
                                               : source_body_revision.error();
                return fail(span, "parse_staging_member", std::move(error));
            }
            page.functions.push_back({row[0], availability.value(), row[2], graph_revision.value(),
                                      source_body_revision.value(), row[5]});
        }
        if (!page.functions.empty())
            page.next_function_key = page.functions.back().function_key;
        span.attribute("recode.program_analysis.dfg_generation.page_rows", static_cast<std::int64_t>(count));
        span.attribute("recode.program_analysis.dfg_generation.has_more", page.has_more);
        span.result(count == 0U ? "empty" : page.has_more ? "page_more" : "page_end");
        return page;
    }

    /// Repoints one staging membership at the graph's final local revision after all DFG inputs are built.
    [[nodiscard]] core::Result<void> refresh_staging_dfg_function(
        std::string_view generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::string_view function_key, std::uint64_t expected_source_body_revision,
        std::string_view body_locator, std::uint64_t graph_revision) {
        telemetry::Span span{"program_analysis.catalog.refresh_staging_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(generation_id) || writer_fence == 0U ||
            !valid_sqlite_integer(writer_fence) || writer_owner.empty() || writer_owner.size() > 256U ||
            function_key.empty() || function_key.size() > 16U * 1024U ||
            !valid_sqlite_integer(expected_source_body_revision) || expected_source_body_revision == 0U ||
            !valid_locator(body_locator) || !valid_sqlite_integer(graph_revision) || graph_revision == 0U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "DFG staging graph refresh metadata is invalid");
            span.fail(error, "validate_refresh_request");
            return std::unexpected(std::move(error));
        }
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_transaction", begun.error());
        const auto generation = connection_->query_text_rows(
            "SELECT state,writer_fence,writer_owner FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
            std::array<std::string, 1U>{std::string{generation_id}});
        if (!generation || generation->size() != 1U || generation->front().size() != 3U ||
            generation->front()[0] != "staging" || generation->front()[1] != std::to_string(writer_fence) ||
            generation->front()[2] != writer_owner) {
            rollback();
            return fail(span, "check_writer_fence",
                        generation ? core::Error::make(core::DiagnosticCode::conflict,
                                                       "DFG graph refresh lost its writer fence")
                                   : generation.error());
        }
        const auto updated = connection_->execute_cached(
            "UPDATE program_analysis_dfg_function_v1 SET body_locator=?,graph_revision=?,writer_owner=? "
            "WHERE generation_id=? AND function_key=? AND availability='built' AND source_body_revision=?;",
            std::array<std::string, 6U>{std::string{body_locator}, std::to_string(graph_revision),
                                        std::string{writer_owner}, std::string{generation_id},
                                        std::string{function_key}, std::to_string(expected_source_body_revision)});
        if (!updated || *updated != 1) {
            rollback();
            return fail(span, "refresh_graph_revision",
                        updated ? core::Error::make(core::DiagnosticCode::conflict,
                                                    "DFG source body changed while refreshing its graph revision")
                                : updated.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_refresh", committed.error());
        }
        span.result("refreshed");
        return {};
    }

    /// Seals and activates one generation with a single projection transaction after validating its source fence.
    [[nodiscard]] core::Result<ActiveDfgGeneration> publish_dfg_generation(
        std::string_view generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::uint64_t current_source_revision, DfgGenerationCoverage coverage) {
        telemetry::Span span{"program_analysis.catalog.publish_dfg_generation", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(generation_id) || !valid_sqlite_integer(writer_fence) || writer_fence == 0U ||
            writer_owner.empty() || writer_owner.size() > 256U ||
            !valid_sqlite_integer(current_source_revision) || current_source_revision == 0U ||
            !valid_sqlite_integer(coverage.functions_seen) || !valid_sqlite_integer(coverage.graphs_built) ||
            !valid_sqlite_integer(coverage.external_functions) ||
            !valid_sqlite_integer(coverage.unavailable_functions) ||
            coverage.graphs_built > coverage.functions_seen ||
            coverage.external_functions > coverage.functions_seen - coverage.graphs_built ||
            coverage.unavailable_functions !=
                coverage.functions_seen - coverage.graphs_built - coverage.external_functions) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "DFG generation coverage or publication identity is invalid");
            span.fail(error, "validate_publication");
            return std::unexpected(std::move(error));
        }
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_transaction", begun.error());
        if (const auto current_source = current_projection_revision();
            !current_source || current_source.value() != current_source_revision) {
            rollback();
            return fail(span, "verify_projection_source_revision",
                        current_source
                            ? core::Error::make(core::DiagnosticCode::conflict,
                                                "DFG source revision changed before atomic publication")
                            : current_source.error());
        }
        const std::array<std::string, 1U> key{std::string{generation_id}};
        const auto generation = connection_->query_text_rows(
            "SELECT source_revision,state,writer_fence,writer_owner FROM program_analysis_dfg_generation_v1 "
            "WHERE generation_id=?;",
            key);
        if (!generation || generation->size() != 1U || generation->front().size() != 4U ||
            generation->front()[1] != "staging" || generation->front()[2] != std::to_string(writer_fence) ||
            generation->front()[3] != writer_owner || generation->front()[0] != std::to_string(current_source_revision)) {
            rollback();
            return fail(span, "verify_source_and_writer_fence",
                        generation ? core::Error::make(core::DiagnosticCode::conflict,
                                                       "DFG generation source or writer fence changed before publish")
                                   : generation.error());
        }
        const auto actual_counts = connection_->query_text_rows(
            "SELECT count(*),count(CASE WHEN availability='built' THEN 1 END),"
            "count(CASE WHEN availability='external' THEN 1 END),"
            "count(CASE WHEN availability='unavailable' THEN 1 END) "
            "FROM program_analysis_dfg_function_v1 WHERE generation_id=?;",
            key);
        if (!actual_counts || actual_counts->size() != 1U || actual_counts->front().size() != 4U) {
            rollback();
            return fail(span, "count_generation_members",
                        actual_counts ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                          "DFG generation count query returned an invalid row")
                                      : actual_counts.error());
        }
        const auto rows = parse_u64(actual_counts->front()[0]);
        const auto built = parse_u64(actual_counts->front()[1]);
        const auto external = parse_u64(actual_counts->front()[2]);
        const auto unavailable = parse_u64(actual_counts->front()[3]);
        if (!rows || !built || !external || !unavailable || rows.value() != coverage.functions_seen ||
            built.value() != coverage.graphs_built || external.value() != coverage.external_functions ||
            unavailable.value() != coverage.unavailable_functions) {
            rollback();
            return fail(span, "validate_generation_coverage",
                        core::Error::make(core::DiagnosticCode::conflict,
                                          "DFG generation membership rows do not match the reported coverage"));
        }
        const bool partial = coverage.unavailable_functions != 0U;
        const auto state = partial ? "partial" : "sealed";
        const std::array<std::string, 7U> update_values{state, std::to_string(coverage.functions_seen),
                                                       std::to_string(coverage.graphs_built),
                                                       std::to_string(coverage.external_functions),
                                                       std::to_string(coverage.unavailable_functions),
                                                       std::string{generation_id}, std::to_string(writer_fence)};
        const auto updated = connection_->execute_cached(
            "UPDATE program_analysis_dfg_generation_v1 SET state=?,functions_seen=?,graphs_built=?,"
            "external_functions=?,unavailable_functions=? WHERE generation_id=? AND writer_fence=? AND state='staging';",
            update_values);
        if (!updated || *updated != 1) {
            rollback();
            return fail(span, "seal_generation",
                        updated ? core::Error::make(core::DiagnosticCode::conflict,
                                                    "DFG generation lost its publication fence")
                                : updated.error());
        }
        if (const auto active = connection_->execute_cached(
                "INSERT INTO program_analysis_active_dfg_v1(singleton,generation_id,publication_revision) "
                "VALUES(1,?,1) ON CONFLICT(singleton) DO UPDATE SET generation_id=excluded.generation_id,"
                "publication_revision=program_analysis_active_dfg_v1.publication_revision+1;",
                std::array<std::string, 1U>{std::string{generation_id}});
            !active) {
            rollback();
            return fail(span, "swap_active_generation", active.error());
        }
        const auto bundle = activate_analysis_bundle(generation_id, current_source_revision, std::nullopt);
        if (!bundle) {
            rollback();
            return fail(span, "publish_dfg_only_bundle", bundle.error());
        }
        const auto active_row = connection_->query_text_rows(
            "SELECT publication_revision FROM program_analysis_active_dfg_v1 WHERE singleton=1;");
        if (!active_row || active_row->size() != 1U || active_row->front().size() != 1U) {
            rollback();
            return fail(span, "read_publication_revision",
                        active_row ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                       "Active DFG pointer has an invalid publication revision")
                                   : active_row.error());
        }
        const auto publication_revision = parse_u64(active_row->front()[0]);
        if (!publication_revision) {
            rollback();
            return fail(span, "parse_publication_revision", publication_revision.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_publication", committed.error());
        }
        span.attribute("recode.program_analysis.dfg_generation.function_count",
                       static_cast<std::int64_t>(coverage.functions_seen));
        span.attribute("recode.program_analysis.dfg_generation.partial", partial);
        span.attribute("recode.program_analysis.dfg_generation.publication_revision",
                       static_cast<std::int64_t>(publication_revision.value()));
        span.result(partial ? "published_partial" : "published");
        telemetry::log(telemetry::Severity::info, "program_analysis", "Published Global DFG generation",
                       std::array{telemetry::Field{"recode.program_analysis.dfg_generation.id",
                                                   std::string{generation_id}},
                                  telemetry::Field{"recode.program_analysis.dfg_generation.function_count",
                                                   static_cast<std::int64_t>(coverage.functions_seen)},
                                  telemetry::Field{"recode.program_analysis.dfg_generation.partial", partial}});
        return ActiveDfgGeneration{std::string{generation_id}, current_source_revision,
                                   publication_revision.value(), coverage, partial};
    }

    /// Reads active-generation metadata by singleton primary-key lookup.
    [[nodiscard]] core::Result<std::optional<ActiveDfgGeneration>> active_dfg_generation() const {
        const auto rows = connection_->query_text_rows(
            "SELECT g.generation_id,g.source_revision,a.publication_revision,g.functions_seen,g.graphs_built,"
            "g.external_functions,g.unavailable_functions,g.state FROM program_analysis_active_dfg_v1 AS a "
            "JOIN program_analysis_dfg_generation_v1 AS g ON g.generation_id=a.generation_id WHERE a.singleton=1;");
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<ActiveDfgGeneration>{};
        if (rows->size() != 1U || rows->front().size() != 8U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Active DFG catalog row is malformed"));
        std::array<std::uint64_t, 6U> values{};
        for (std::size_t index{}; index < values.size(); ++index) {
            const auto parsed = parse_u64((*rows)[0][index + 1U]);
            if (!parsed)
                return std::unexpected(parsed.error());
            values[index] = parsed.value();
        }
        if ((*rows)[0][7] != "sealed" && (*rows)[0][7] != "partial")
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Active DFG pointer references an unsealed generation"));
        DfgGenerationCoverage coverage{values[2], values[3], values[4], values[5]};
        return std::optional<ActiveDfgGeneration>{ActiveDfgGeneration{
            (*rows)[0][0], values[0], values[1], coverage, (*rows)[0][7] == "partial"}};
    }

    /// Atomically activates an immutable PSM snapshot only while its exact DFG input is still active.
    /// Snapshot bytes are published first; a failed catalog transaction leaves only a safe, collectable orphan.
    [[nodiscard]] core::Result<void> begin_psm_build(std::string_view dfg_generation_id,
                                                     std::uint64_t source_revision,
                                                     std::uint64_t writer_fence,
                                                     std::string_view writer_owner) {
        telemetry::Span span{"program_analysis.catalog.begin_psm_build", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(dfg_generation_id) || !valid_sqlite_integer(source_revision) ||
            source_revision == 0U || !valid_sqlite_integer(writer_fence) || writer_fence == 0U ||
            writer_owner.empty() || writer_owner.size() > 256U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "PSM build writer identity is invalid");
            span.fail(error, "validate_psm_writer");
            return std::unexpected(std::move(error));
        }
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_psm_writer_transaction", begun.error());
        const auto active_dfg = connection_->query_text_rows(
            "SELECT g.generation_id,g.source_revision,g.state FROM program_analysis_active_dfg_v1 AS a "
            "JOIN program_analysis_dfg_generation_v1 AS g ON g.generation_id=a.generation_id WHERE a.singleton=1;");
        if (!active_dfg || active_dfg->size() != 1U || active_dfg->front().size() != 3U ||
            active_dfg->front()[0] != dfg_generation_id ||
            active_dfg->front()[1] != std::to_string(source_revision) ||
            (active_dfg->front()[2] != "sealed" && active_dfg->front()[2] != "partial")) {
            rollback();
            return fail(span, "verify_active_dfg_for_psm_claim",
                        active_dfg ? core::Error::make(core::DiagnosticCode::conflict,
                                                       "PSM writer cannot claim a stale DFG generation")
                                   : active_dfg.error());
        }
        const std::array<std::string, 4U> values{std::string{dfg_generation_id}, std::to_string(source_revision),
                                                 std::to_string(writer_fence), std::string{writer_owner}};
        const auto claimed = connection_->execute_cached(
            "INSERT INTO program_analysis_psm_staging_v1(dfg_generation_id,source_revision,writer_fence,writer_owner,state) "
            "VALUES(?,?,?,?,'staging') ON CONFLICT(dfg_generation_id) DO UPDATE SET "
            "source_revision=excluded.source_revision,writer_fence=excluded.writer_fence,"
            "writer_owner=excluded.writer_owner,state='staging' "
            "WHERE program_analysis_psm_staging_v1.source_revision=excluded.source_revision AND "
            "(program_analysis_psm_staging_v1.writer_fence<excluded.writer_fence OR "
            "(program_analysis_psm_staging_v1.writer_fence=excluded.writer_fence AND "
            "program_analysis_psm_staging_v1.writer_owner=excluded.writer_owner AND "
            "program_analysis_psm_staging_v1.state='staging'));",
            values);
        if (!claimed || *claimed != 1) {
            rollback();
            return fail(span, "claim_psm_writer_fence",
                        claimed ? core::Error::make(core::DiagnosticCode::conflict,
                                                    "PSM staging fence is owned by a newer or completed worker")
                                : claimed.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_psm_writer_claim", committed.error());
        }
        span.attribute("recode.program_analysis.psm.dfg_generation.id", dfg_generation_id);
        span.attribute("recode.program_analysis.psm.writer_fence", static_cast<std::int64_t>(writer_fence));
        span.result("claimed");
        return {};
    }

    /// Starts the independently indexed PSM read model, or reuses a complete index for identical model content.
    /// Staging rows are invisible to readers because every query is pinned to a published PSM generation ID.
    [[nodiscard]] core::Result<bool> begin_psm_query_index(
        std::string_view psm_generation_id, std::string_view dfg_generation_id, std::uint64_t source_revision,
        std::string_view model_id, std::uint64_t writer_fence, std::string_view writer_owner) {
        telemetry::Span span{"program_analysis.catalog.begin_psm_query_index", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(psm_generation_id) || !valid_generation_id(dfg_generation_id) ||
            source_revision == 0U || !valid_sqlite_integer(source_revision) || model_id.empty() ||
            model_id.size() > 256U || writer_fence == 0U || !valid_sqlite_integer(writer_fence) ||
            writer_owner.empty() || writer_owner.size() > 256U)
            return fail(span, "validate_psm_index_identity",
                        core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "PSM query-index writer identity is invalid"));
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_psm_index_transaction", begun.error());
        const auto staging = connection_->query_text_rows(
            "SELECT source_revision,writer_fence,writer_owner,state FROM program_analysis_psm_staging_v1 "
            "WHERE dfg_generation_id=?;", std::array<std::string, 1U>{std::string{dfg_generation_id}});
        if (!staging || staging->size() != 1U || staging->front().size() != 4U ||
            staging->front()[0] != std::to_string(source_revision) ||
            staging->front()[1] != std::to_string(writer_fence) || staging->front()[2] != writer_owner ||
            staging->front()[3] != "staging") {
            rollback();
            return fail(span, "verify_psm_index_writer_fence",
                        staging ? core::Error::make(core::DiagnosticCode::conflict,
                                                    "PSM index writer lost its task fence")
                                : staging.error());
        }
        const std::array<std::string, 1U> id{std::string{psm_generation_id}};
        const auto retired_product = connection_->query_text_rows(
            "SELECT retirement_id FROM program_analysis_product_retirement_fence_v1 "
            "WHERE product_kind='psm' AND product_id=?;",
            id);
        if (!retired_product || !retired_product->empty()) {
            rollback();
            return fail(span, "reject_retired_psm_index_writer",
                        retired_product ? core::Error::make(
                                              core::DiagnosticCode::conflict,
                                              "PSM generation is permanently fenced for retirement")
                                        : retired_product.error());
        }
        const auto previous = connection_->query_text_rows(
            "SELECT q.model_id,q.state,COALESCE(s.state,''),COALESCE(f.state,''),COALESCE(a.state,''),"
            "COALESCE(n.state,''),COALESCE(r.state,''),COALESCE(t.state,'') "
            "FROM program_analysis_psm_query_index_v1 AS q "
            "LEFT JOIN program_analysis_psm_context_state_v1 AS s ON s.psm_generation_id=q.psm_generation_id "
            "LEFT JOIN program_analysis_psm_frontier_state_v1 AS f ON f.psm_generation_id=q.psm_generation_id "
            "LEFT JOIN program_analysis_psm_field_anchor_state_v2 AS a ON a.psm_generation_id=q.psm_generation_id "
            "LEFT JOIN program_analysis_psm_node_view_state_v3 AS n ON n.psm_generation_id=q.psm_generation_id "
            "LEFT JOIN program_analysis_psm_semantic_relation_state_v2 AS r "
            "ON r.psm_generation_id=q.psm_generation_id "
            "LEFT JOIN program_analysis_psm_tag_assignment_state_v1 AS t "
            "ON t.psm_generation_id=q.psm_generation_id "
            "WHERE q.psm_generation_id=?;", id);
        if (!previous) {
            rollback();
            return fail(span, "read_psm_index_state", previous.error());
        }
        if (previous->size() == 1U && previous->front().size() == 8U &&
            previous->front()[0] == model_id && previous->front()[1] == "complete" &&
            previous->front()[2] == "complete" && previous->front()[3] == "complete" &&
            previous->front()[4] == "complete" && previous->front()[5] == "complete" &&
            previous->front()[6] == "complete" && previous->front()[7] == "complete") {
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_reused_psm_index", committed.error());
            }
            span.attribute("recode.program_analysis.psm_query_index.reused", true);
            span.result("reused");
            return true;
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_field_v2 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_field_v2_rows", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_field_anchor_v2 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_field_anchor_v2_rows", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_field_anchor_state_v2 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_field_anchor_v2_state", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_function_identity_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_function_identities", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_node_view_v3 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_node_views_v2", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_node_view_state_v3 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_node_view_state_v3", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_context_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_contexts", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_context_state_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_context_state", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_frontier_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_frontiers", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_frontier_state_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_frontier_state", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_dispatch_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_dispatch_rows", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_group_relation_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_group_relations", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_semantic_relation_v2 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_semantic_relations", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_semantic_proof_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_semantic_proofs", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_semantic_relation_state_v2 WHERE psm_generation_id=?;", id);
            !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_semantic_relation_state", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_tag_assignment_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_tag_assignments", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_tag_assignment_state_v1 WHERE psm_generation_id=?;", id);
            !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_tag_assignment_state", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_function_group_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_memberships", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_group_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_groups", removed.error());
        }
        if (const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_query_index_v1 WHERE psm_generation_id=?;", id); !removed) {
            rollback();
            return fail(span, "remove_abandoned_psm_index", removed.error());
        }
        const std::array<std::string, 7U> values{std::string{psm_generation_id}, std::string{dfg_generation_id},
                                                 std::to_string(source_revision), std::string{model_id},
                                                 std::to_string(writer_fence), std::string{writer_owner}, "staging"};
        if (const auto inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_psm_query_index_v1(psm_generation_id,dfg_generation_id,source_revision,"
                "model_id,writer_fence,writer_owner,state,group_count,field_count,relation_count) "
                "VALUES(?,?,?,?,?,?,'staging',0,0,0);",
                std::span<const std::string>{values}.first<6U>()); !inserted) {
            rollback();
            return fail(span, "insert_psm_index_staging", inserted.error());
        }
        if (const auto inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_psm_context_state_v1(psm_generation_id,state,context_count) "
                "VALUES(?,'staging',0);", id); !inserted) {
            rollback();
            return fail(span, "insert_psm_context_state", inserted.error());
        }
        if (const auto inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_psm_frontier_state_v1(psm_generation_id,state,frontier_count) "
                "VALUES(?,'staging',0);", id); !inserted) {
            rollback();
            return fail(span, "insert_psm_frontier_state", inserted.error());
        }
        if (const auto inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_psm_field_anchor_state_v2(psm_generation_id,state,anchor_count) "
                "VALUES(?,'staging',0);", id); !inserted) {
            rollback();
            return fail(span, "insert_psm_field_anchor_v2_state", inserted.error());
        }
        if (const auto inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_psm_node_view_state_v3(psm_generation_id,state,node_view_count) "
                "VALUES(?,'staging',0);", id); !inserted) {
            rollback();
            return fail(span, "insert_psm_node_view_state", inserted.error());
        }
        if (const auto inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_psm_semantic_relation_state_v2(psm_generation_id,state,relation_count,proof_count) "
                "VALUES(?,'staging',0,0);", id); !inserted) {
            rollback();
            return fail(span, "insert_psm_semantic_relation_state", inserted.error());
        }
        if (const auto inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_psm_tag_assignment_state_v1(psm_generation_id,state,assignment_count) "
                "VALUES(?,'staging',0);", id); !inserted) {
            rollback();
            return fail(span, "insert_psm_tag_assignment_state", inserted.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_psm_index_staging", committed.error());
        }
        span.attribute("recode.program_analysis.psm_query_index.reused", false);
        span.attribute("recode.program_analysis.psm_generation.id", psm_generation_id);
        span.result("staging");
        return false;
    }

    /// Writes one bounded transaction of group headers and function membership postings.
    [[nodiscard]] core::Result<void> write_psm_group_index_page(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PsmFunctionGroupIndexRow> rows) {
        return write_psm_index_batch(psm_generation_id, writer_fence, writer_owner, "group_page", rows,
            [&](const PsmFunctionGroupIndexRow& row) -> core::Result<void> {
                const std::array<std::string, 9U> group_values{
                    std::string{psm_generation_id}, std::to_string(row.group_id), std::to_string(row.root_count),
                    std::to_string(row.field_count), std::to_string(row.related_group_count),
                    row.incomplete ? "1" : "0", row.stack_activation_ambiguous ? "1" : "0",
                    row.observed_layout_shape ? std::to_string(*row.observed_layout_shape) : "",
                    row.abstract_region ? std::to_string(*row.abstract_region) : ""};
                if (const auto inserted = connection_->execute_cached(
                        "INSERT INTO program_analysis_psm_group_v1(psm_generation_id,group_id,root_count,field_count,"
                        "related_group_count,incomplete,stack_activation_ambiguous,observed_layout_shape,abstract_region) "
                        "VALUES(?,?,?,?,?,?,?,?,?) ON CONFLICT(psm_generation_id,group_id) DO NOTHING;", group_values);
                    !inserted)
                    return std::unexpected(inserted.error());
                if (row.function_key.empty())
                    return {};
                const std::array<std::string, 4U> membership_values{
                    std::string{psm_generation_id}, row.function_key, std::to_string(row.group_id),
                    std::to_string(row.function_root_count)};
                const auto membership = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_function_group_v1(psm_generation_id,function_key,group_id,"
                    "function_root_count) VALUES(?,?,?,?) ON CONFLICT(psm_generation_id,function_key,group_id) "
                    "DO UPDATE SET function_root_count=MAX(function_root_count,excluded.function_root_count);",
                    membership_values);
                return membership ? core::Result<void>{} : core::Result<void>{std::unexpected(membership.error())};
            });
    }

    /// Persists graph-local root identities without collapsing distinct contextual object groups.
    [[nodiscard]] core::Result<std::uint64_t> write_psm_node_view_index_page(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PsmNodeViewIndexRow> rows) {
        return write_psm_counted_index_batch(psm_generation_id, writer_fence, writer_owner, "node_view_page", rows,
            [&](const PsmNodeViewIndexRow& row) -> core::Result<std::int64_t> {
                const bool valid_kind = row.node_kind == "value" || row.node_kind == "operation" ||
                                        row.node_kind == "global_memory" || row.node_kind == "implicit_entry_port";
                if (row.function_key.empty() || row.function_key.size() > 16U * 1024U || !valid_kind)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "PSM node-view identity exceeds its function, kind, or local-ID bounds"));
                const std::array<std::string, 5U> values{
                    std::string{psm_generation_id}, row.function_key, row.node_kind,
                    std::to_string(row.local_id), std::to_string(row.group_id)};
                const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_node_view_v3(psm_generation_id,function_key,node_kind,local_id,"
                    "group_id) VALUES(?,?,?,?,?) ON CONFLICT DO NOTHING;",
                    values);
                if (!inserted)
                    return std::unexpected(inserted.error());
                return inserted.value();
            });
    }

    /// Writes one bounded transaction of normalized machine field coordinates and compact provenance.
    /// @param rows Deduplicated function-index to stable function-key mappings for this PSM generation.
    /// @sideeffects Inserts only bounded dictionary rows under the active query-index writer fence.
    [[nodiscard]] core::Result<void> write_psm_function_identity_page(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PsmFunctionIdentityIndexRow> rows) {
        return write_psm_index_batch(psm_generation_id, writer_fence, writer_owner, "function_identity_page", rows,
            [&](const PsmFunctionIdentityIndexRow& row) -> core::Result<void> {
                if (row.function_key.empty() || row.function_key.size() > 4096U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "PSM function identity keys must be non-empty and bounded to 4096 bytes"));
                const std::array<std::string, 3U> values{
                    std::string{psm_generation_id}, std::to_string(row.function_index), row.function_key};
                const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_function_identity_v1(psm_generation_id,function_index,"
                    "function_key) VALUES(?,?,?) ON CONFLICT(psm_generation_id,function_index) DO NOTHING;", values);
                if (!inserted)
                    return std::unexpected(inserted.error());
                return {};
            });
    }

    /// Writes one bounded transaction of normalized machine field coordinates and compact provenance.
    [[nodiscard]] core::Result<void> write_psm_field_index_page(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PsmFieldIndexRow> rows) {
        return write_psm_index_batch(psm_generation_id, writer_fence, writer_owner, "field_page", rows,
            [&](const PsmFieldIndexRow& row) -> core::Result<void> {
                if (row.operation_anchor.empty() || row.operation_anchor.size() > 4096U ||
                    row.content_anchor.size() > 4096U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "PSM field provenance anchors must be non-empty for operations and bounded to 4096 bytes"));
                const std::array<std::string, 21U> values{
                    std::string{psm_generation_id}, std::to_string(row.group_id), std::to_string(row.field_index),
                    std::to_string(row.byte_offset), std::to_string(row.access_width_bytes),
                    row.logical_begin_bit ? std::to_string(*row.logical_begin_bit) : "",
                    row.logical_end_bit ? std::to_string(*row.logical_end_bit) : "", row.bit_mappings_json,
                    row.array_stride_bytes ? std::to_string(*row.array_stride_bytes) : "", row.address_terms_json,
                    row.operation_anchor, row.content_anchor, std::to_string(row.operation_function_index),
                    std::to_string(row.operation_local_id),
                    row.content_function_index ? std::to_string(*row.content_function_index) : "",
                    row.content_node_kind ? std::to_string(*row.content_node_kind) : "",
                    std::to_string(row.content_local_id), row.guard, std::to_string(row.evidence_strength),
                    std::to_string(row.context_id), row.is_write ? "1" : "0"};
                const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_field_v2(psm_generation_id,group_id,field_index,byte_offset,"
                    "access_width_bytes,logical_begin_bit,logical_end_bit,bit_mappings_json,array_stride_bytes,"
                    "address_terms_json,operation_anchor,content_anchor,operation_function_index,operation_local_id,"
                    "content_function_index,content_node_kind,content_local_id,guard,evidence_strength,context_id,is_write) "
                    "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?) "
                    "ON CONFLICT(psm_generation_id,group_id,field_index) "
                    "DO NOTHING;", values);
                if (!inserted)
                    return std::unexpected(inserted.error());
                const std::array<std::string, 5U> operation_anchor{
                    std::string{psm_generation_id}, "operation", row.operation_anchor,
                    std::to_string(row.group_id), std::to_string(row.field_index)};
                const auto operation_posting = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_field_anchor_v2(psm_generation_id,anchor_kind,stable_anchor,"
                    "group_id,field_index) VALUES(?,?,?,?,?) ON CONFLICT DO NOTHING;", operation_anchor);
                if (!operation_posting)
                    return std::unexpected(operation_posting.error());
                if (!row.content_anchor.empty()) {
                    const std::array<std::string, 5U> content_anchor{
                        std::string{psm_generation_id}, "content", row.content_anchor,
                        std::to_string(row.group_id), std::to_string(row.field_index)};
                    const auto content_posting = connection_->execute_cached(
                        "INSERT INTO program_analysis_psm_field_anchor_v2(psm_generation_id,anchor_kind,stable_anchor,"
                        "group_id,field_index) VALUES(?,?,?,?,?) ON CONFLICT DO NOTHING;", content_anchor);
                    if (!content_posting)
                        return std::unexpected(content_posting.error());
                }
                return {};
            });
    }

    /// Writes one bounded transaction of directed object-group relationship facts.
    [[nodiscard]] core::Result<void> write_psm_group_relation_index_page(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PsmGroupRelationIndexRow> rows) {
        return write_psm_index_batch(psm_generation_id, writer_fence, writer_owner, "group_relation_page", rows,
            [&](const PsmGroupRelationIndexRow& row) -> core::Result<void> {
                if (row.group_id == row.related_group_id)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "PSM object-group relationship cannot point back to the same group"));
                const std::array<std::string, 3U> values{std::string{psm_generation_id},
                    std::to_string(row.group_id), std::to_string(row.related_group_id)};
                const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_group_relation_v1(psm_generation_id,group_id,related_group_id) "
                    "VALUES(?,?,?) ON CONFLICT(psm_generation_id,group_id,related_group_id) DO NOTHING;", values);
                return inserted ? core::Result<void>{} : core::Result<void>{std::unexpected(inserted.error())};
            });
    }

    /// Writes a bounded page of directed semantic facts while preserving their machine anchors and AND/OR proof data.
    [[nodiscard]] core::Result<void> write_psm_semantic_relation_index_page(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PsmSemanticRelationIndexRow> rows) {
        return write_psm_index_batch(psm_generation_id, writer_fence, writer_owner, "semantic_relation_page", rows,
            [&](const PsmSemanticRelationIndexRow& row) -> core::Result<void> {
                const auto endpoint_issue = [&](const std::string& role, const std::string& function_key,
                                                const std::string& node_kind) {
                    if (function_key.empty()) return role + " function key is empty";
                    if (function_key.size() > 16U * 1024U) return role + " function key exceeds 16 KiB";
                    if (node_kind != "value" && node_kind != "operation" && node_kind != "global_memory" &&
                        node_kind != "implicit_entry_port") return role + " node kind is " + node_kind;
                    return std::string{};
                };
                const auto source_issue = endpoint_issue("source", row.source_function_key, row.source_node_kind);
                const auto destination_issue = endpoint_issue(
                    "destination", row.destination_function_key, row.destination_node_kind);
                if (!source_issue.empty() || !destination_issue.empty() || row.payload_json.empty() ||
                    row.payload_json.size() > maximum_psm_semantic_relation_payload_bytes)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "PSM semantic-relation row " + std::to_string(row.relation_index) + ": " +
                            (source_issue.empty() ? destination_issue : source_issue) + "; payload bytes=" +
                            std::to_string(row.payload_json.size())));
                const std::array<std::string, 10U> values{
                    std::string{psm_generation_id}, std::to_string(row.relation_index), row.source_function_key,
                    row.source_node_kind, std::to_string(row.source_local_id), row.destination_function_key,
                    row.destination_node_kind, std::to_string(row.destination_local_id),
                    std::to_string(row.relation_kind), row.payload_json};
                const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_semantic_relation_v2(psm_generation_id,relation_index,"
                    "source_function_key,source_node_kind,source_local_id,destination_function_key,"
                    "destination_node_kind,destination_local_id,relation_kind,payload_json) "
                    "VALUES(?,?,?,?,?,?,?,?,?,?) ON CONFLICT(psm_generation_id,relation_index) DO NOTHING;", values);
                return inserted ? core::Result<void>{} : core::Result<void>{std::unexpected(inserted.error())};
            });
    }

    /// Writes bounded proof-DAG items separately so one high-fanout relation cannot create an unbounded row.
    [[nodiscard]] core::Result<void> write_psm_semantic_proof_index_page(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PsmSemanticProofIndexRow> rows) {
        return write_psm_index_batch(psm_generation_id, writer_fence, writer_owner, "semantic_proof_page", rows,
            [&](const PsmSemanticProofIndexRow& row) -> core::Result<void> {
                if (row.payload_json.empty() || row.payload_json.size() > maximum_psm_semantic_proof_payload_bytes)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                        "A PSM semantic proof item exceeds its bounded durable row size"));
                const std::array<std::string, 4U> values{std::string{psm_generation_id},
                    std::to_string(row.relation_index), std::to_string(row.proof_index), row.payload_json};
                const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_semantic_proof_v1(psm_generation_id,relation_index,"
                    "proof_index,payload_json) VALUES(?,?,?,?) ON CONFLICT(psm_generation_id,relation_index,"
                    "proof_index) DO NOTHING;", values);
                return inserted ? core::Result<void>{} : core::Result<void>{std::unexpected(inserted.error())};
            });
    }

    /// Writes a bounded batch of deduplicated typed context descriptions for generation-pinned inspection.
    [[nodiscard]] core::Result<void> write_psm_context_index_page(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PsmContextIndexRow> rows) {
        return write_psm_index_batch(psm_generation_id, writer_fence, writer_owner, "context_page", rows,
            [&](const PsmContextIndexRow& row) -> core::Result<void> {
                if (row.payload_json.empty() || row.payload_json.size() > 4U * 1024U * 1024U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "A PSM typed-context payload exceeds the bounded durable query-index row size"));
                const std::array<std::string, 3U> values{
                    std::string{psm_generation_id}, std::to_string(row.context_id), row.payload_json};
                const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_context_v1(psm_generation_id,context_id,payload_json) "
                    "VALUES(?,?,?) ON CONFLICT(psm_generation_id,context_id) DO UPDATE SET "
                    "payload_json=excluded.payload_json;", values);
                return inserted ? core::Result<void>{}
                                : core::Result<void>{std::unexpected(inserted.error())};
            });
    }

    /// Writes one bounded batch of group-, function-, and reason-indexed frontier descriptions.
    [[nodiscard]] core::Result<void> write_psm_frontier_index_page(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PsmFrontierIndexRow> rows) {
        return write_psm_index_batch(psm_generation_id, writer_fence, writer_owner, "frontier_page", rows,
            [&](const PsmFrontierIndexRow& row) -> core::Result<void> {
                if (row.reason.empty() || row.reason.size() > 1024U || row.payload_json.empty() ||
                    row.payload_json.size() > 64U * 1024U ||
                    (row.function_key && (row.function_key->empty() || row.function_key->size() > 16U * 1024U)))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "A PSM frontier row exceeds the bounded durable query-index contract"));
                const std::array<std::string, 6U> values{
                    std::string{psm_generation_id}, std::to_string(row.frontier_index),
                    row.function_key.value_or(""), row.group_id ? std::to_string(*row.group_id) : "",
                    row.reason, row.payload_json};
                const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_frontier_v1(psm_generation_id,frontier_index,function_key,"
                    "group_id,reason,payload_json) VALUES(?,?,?,NULLIF(?,''),?,?) "
                    "ON CONFLICT(psm_generation_id,frontier_index) DO NOTHING;",
                    values);
                return inserted ? core::Result<void>{} : core::Result<void>{std::unexpected(inserted.error())};
            });
    }

    /// Writes one bounded batch of stable callsite-indexed indirect-target facts for durable dispatch inspection.
    [[nodiscard]] core::Result<void> write_psm_dispatch_index_page(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PsmDispatchIndexRow> rows) {
        return write_psm_index_batch(psm_generation_id, writer_fence, writer_owner, "dispatch_page", rows,
            [&](const PsmDispatchIndexRow& row) -> core::Result<void> {
                if (row.function_key.empty() || row.function_key.size() > 16U * 1024U ||
                    row.callsite_anchor.empty() || row.callsite_anchor.size() > 4096U ||
                    row.operation_local_id == 0U || !valid_sqlite_integer(row.operation_local_id) ||
                    row.payload_json.empty() || row.payload_json.size() > 64U * 1024U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "A PSM dispatch fact exceeds the bounded durable query-index row contract"));
                const std::array<std::string, 5U> values{
                    std::string{psm_generation_id}, row.function_key, row.callsite_anchor,
                    std::to_string(row.operation_local_id), row.payload_json};
                const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_dispatch_v1(psm_generation_id,function_key,callsite_anchor,"
                    "operation_local_id,payload_json) VALUES(?,?,?,?,?) "
                    "ON CONFLICT(psm_generation_id,function_key,callsite_anchor) "
                    "DO NOTHING;", values);
                return inserted ? core::Result<void>{} : core::Result<void>{std::unexpected(inserted.error())};
            });
    }

    /// Writes a bounded page of immutable semantic-tag assignments already present in the PSM snapshot.
    [[nodiscard]] core::Result<void> write_psm_tag_assignment_index_page(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PsmTagAssignmentIndexRow> rows) {
        return write_psm_index_batch(psm_generation_id, writer_fence, writer_owner, "tag_assignment_page", rows,
            [&](const PsmTagAssignmentIndexRow& row) -> core::Result<void> {
                if (row.tag.empty() || row.tag.size() > 4096U ||
                    row.strength > static_cast<std::uint8_t>(core::contracts::SemanticEvidenceStrength::unknown))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "PSM tag assignment contains an empty/oversized label or invalid evidence strength"));
                const std::array<std::string, 6U> values{
                    std::string{psm_generation_id}, std::to_string(row.assignment_index), row.tag,
                    std::to_string(row.semantic_domain), std::to_string(row.context_id),
                    std::to_string(row.strength)};
                const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_psm_tag_assignment_v1(psm_generation_id,assignment_index,tag,"
                    "semantic_domain,context_id,strength) VALUES(?,?,?,?,?,?) "
                    "ON CONFLICT(psm_generation_id,assignment_index) DO UPDATE SET "
                    "assignment_index=excluded.assignment_index "
                    "WHERE program_analysis_psm_tag_assignment_v1.tag=excluded.tag "
                    "AND program_analysis_psm_tag_assignment_v1.semantic_domain=excluded.semantic_domain "
                    "AND program_analysis_psm_tag_assignment_v1.context_id=excluded.context_id "
                    "AND program_analysis_psm_tag_assignment_v1.strength=excluded.strength;", values);
                if (!inserted)
                    return std::unexpected(inserted.error());
                if (*inserted != 1)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "A resumed PSM tag-index writer supplied different facts for an existing assignment ordinal"));
                return {};
            });
    }

    /// Reads a sealed PSM's source assignments by stable model ordinal; user tag overlays remain separate products.
    [[nodiscard]] core::Result<PsmTagAssignmentIndexPage> psm_tag_assignment_index_page(
        std::string_view psm_generation_id, std::optional<std::string_view> tag,
        std::optional<std::uint64_t> after_assignment_index, std::uint32_t limit) const {
        if (!valid_generation_id(psm_generation_id) || limit == 0U || limit > 128U ||
            (tag && (tag->empty() || tag->size() > 4096U)) ||
            (after_assignment_index && !valid_sqlite_integer(*after_assignment_index)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "PSM tag-assignment page is outside its bounded contract"));
        telemetry::Span span{"program_analysis.catalog.psm_tag_assignment_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        std::scoped_lock lock{mutex_};
        std::string sql =
            "SELECT t.assignment_index,t.tag,t.semantic_domain,t.context_id,t.strength "
            "FROM program_analysis_psm_tag_assignment_v1 AS t "
            "JOIN program_analysis_psm_tag_assignment_state_v1 AS s "
            "ON s.psm_generation_id=t.psm_generation_id "
            "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=t.psm_generation_id "
            "WHERE t.psm_generation_id=? AND s.state='complete' AND q.state='complete'";
        std::vector<std::string> values{std::string{psm_generation_id}};
        if (tag) {
            sql += " AND t.tag=?";
            values.emplace_back(*tag);
        }
        if (after_assignment_index) {
            sql += " AND t.assignment_index>?";
            values.push_back(std::to_string(*after_assignment_index));
        }
        sql += " ORDER BY t.assignment_index LIMIT ?;";
        values.push_back(std::to_string(limit + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows) {
            span.fail(rows.error(), "read_tag_assignment_page");
            return std::unexpected(rows.error());
        }
        PsmTagAssignmentIndexPage result;
        result.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        result.assignments.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 5U || row[1].empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    "PSM tag-assignment page contains a malformed row");
                span.fail(error, "validate_tag_assignment_row");
                return std::unexpected(error);
            }
            const auto assignment_index = parse_u64(row[0]);
            const auto semantic_domain = parse_u64(row[2]);
            const auto context_id = parse_u64(row[3]);
            const auto strength = parse_u64(row[4]);
            if (!assignment_index || !semantic_domain || !context_id || !strength ||
                semantic_domain.value() > std::numeric_limits<std::uint32_t>::max() ||
                context_id.value() > std::numeric_limits<std::uint32_t>::max() ||
                strength.value() > static_cast<std::uint8_t>(core::contracts::SemanticEvidenceStrength::unknown)) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    "PSM tag-assignment page contains invalid identity or evidence coordinates");
                span.fail(error, "parse_tag_assignment_row");
                return std::unexpected(error);
            }
            result.assignments.push_back({assignment_index.value(), row[1],
                static_cast<std::uint32_t>(semantic_domain.value()), static_cast<std::uint32_t>(context_id.value()),
                static_cast<std::uint8_t>(strength.value())});
        }
        if (result.has_more && !result.assignments.empty())
            result.next_assignment_index = result.assignments.back().assignment_index;
        span.attribute("recode.program_analysis.psm.generation.id", psm_generation_id);
        span.attribute("recode.program_analysis.psm.tag_assignment_page.rows",
                       static_cast<std::int64_t>(result.assignments.size()));
        span.attribute("recode.program_analysis.psm.tag_assignment_page.has_more", result.has_more);
        span.result("read");
        return result;
    }

    /// Reads one indexed frontier page; at most one selector may be supplied to keep its access path predictable.
    [[nodiscard]] core::Result<PsmFrontierIndexPage> psm_frontier_index_page(
        std::string_view psm_generation_id, std::optional<std::string_view> function_key,
        std::optional<std::uint32_t> group_id, std::optional<std::string_view> reason,
        std::optional<std::uint32_t> after_frontier_index, std::uint32_t limit) const {
        if (!valid_generation_id(psm_generation_id) || limit == 0U || limit > 128U ||
            (function_key && (function_key->empty() || function_key->size() > 16U * 1024U)) ||
            (reason && (reason->empty() || reason->size() > 1024U)) ||
            static_cast<unsigned>(function_key.has_value()) + static_cast<unsigned>(group_id.has_value()) +
                    static_cast<unsigned>(reason.has_value()) > 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                "PSM frontier query requires valid bounds and at most one function, group, or reason filter"));
        std::scoped_lock lock{mutex_};
        std::string sql =
            "SELECT f.frontier_index,f.function_key,f.group_id,f.reason,f.payload_json "
            "FROM program_analysis_psm_frontier_v1 AS f";
        if (function_key)
            sql += " INDEXED BY idx_program_analysis_psm_frontier_by_function_v1";
        else if (group_id)
            sql += " INDEXED BY idx_program_analysis_psm_frontier_by_group_v1";
        else if (reason)
            sql += " INDEXED BY idx_program_analysis_psm_frontier_by_reason_v1";
        sql += " JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=f.psm_generation_id "
               "JOIN program_analysis_psm_frontier_state_v1 AS s ON s.psm_generation_id=f.psm_generation_id "
               "WHERE f.psm_generation_id=? AND q.state='complete' AND s.state='complete'";
        std::vector<std::string> values{std::string{psm_generation_id}};
        if (function_key) { sql += " AND f.function_key=?"; values.emplace_back(*function_key); }
        else if (group_id) { sql += " AND f.group_id=?"; values.push_back(std::to_string(*group_id)); }
        else if (reason) { sql += " AND f.reason=?"; values.emplace_back(*reason); }
        if (after_frontier_index) { sql += " AND f.frontier_index>?"; values.push_back(std::to_string(*after_frontier_index)); }
        sql += " ORDER BY f.frontier_index LIMIT ?;";
        values.push_back(std::to_string(limit + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows) return std::unexpected(rows.error());
        PsmFrontierIndexPage result;
        result.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        result.frontiers.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 5U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                    "PSM frontier index returned a malformed row"));
            const auto frontier_index = parse_u64(row[0]);
            std::optional<std::uint32_t> parsed_group;
            if (!row[2].empty()) {
                const auto value = parse_u64(row[2]);
                if (!value || value.value() > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected(value ? core::Error::make(core::DiagnosticCode::event_corrupt,
                        "PSM frontier group ID is out of range") : value.error());
                parsed_group = static_cast<std::uint32_t>(value.value());
            }
            if (!frontier_index || frontier_index.value() > std::numeric_limits<std::uint32_t>::max() ||
                row[3].empty() || row[4].empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                    "PSM frontier index contains invalid coordinates or payload"));
            result.frontiers.push_back({static_cast<std::uint32_t>(frontier_index.value()),
                row[1].empty() ? std::optional<std::string>{} : std::optional<std::string>{row[1]},
                parsed_group, row[3], row[4]});
        }
        if (result.has_more && !result.frontiers.empty())
            result.next_frontier_index = result.frontiers.back().frontier_index;
        return result;
    }

    /// Reads one stable callsite-anchor keyset page from the sealed PSM dispatch index.
    [[nodiscard]] core::Result<PsmDispatchIndexPage> psm_dispatch_index_page(
        std::string_view psm_generation_id, std::string_view function_key,
        std::optional<std::string_view> callsite_anchor, std::optional<std::string_view> after_callsite_anchor,
        std::uint32_t limit) const {
        if (!valid_generation_id(psm_generation_id) || function_key.empty() || function_key.size() > 16U * 1024U ||
            limit == 0U || limit > 128U ||
            (callsite_anchor && (callsite_anchor->empty() || callsite_anchor->size() > 4096U)) ||
            (after_callsite_anchor &&
             (after_callsite_anchor->empty() || after_callsite_anchor->size() > 4096U)) ||
            (callsite_anchor && after_callsite_anchor))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "PSM dispatch query requires a bounded function key and either an exact callsite or a keyset cursor"));
        telemetry::Span span{"program_analysis.catalog.psm_dispatch_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        std::scoped_lock lock{mutex_};
        std::string sql =
            "SELECT d.function_key,d.callsite_anchor,d.operation_local_id,d.payload_json "
            "FROM program_analysis_psm_dispatch_v1 AS d "
            "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=d.psm_generation_id "
            "WHERE d.psm_generation_id=? AND d.function_key=? AND q.state='complete'";
        std::vector<std::string> values{std::string{psm_generation_id}, std::string{function_key}};
        if (callsite_anchor) {
            sql += " AND d.callsite_anchor=?";
            values.emplace_back(*callsite_anchor);
        } else if (after_callsite_anchor) {
            sql += " AND d.callsite_anchor>?";
            values.emplace_back(*after_callsite_anchor);
        }
        sql += " ORDER BY d.callsite_anchor LIMIT ?;";
        values.push_back(std::to_string(callsite_anchor ? 1U : limit + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows) {
            span.fail(rows.error(), "read_dispatch_page");
            return std::unexpected(rows.error());
        }
        PsmDispatchIndexPage result;
        result.has_more = !callsite_anchor && rows->size() > limit;
        const auto count = callsite_anchor ? std::min<std::size_t>(rows->size(), 1U)
                                           : std::min<std::size_t>(rows->size(), limit);
        result.dispatches.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 4U || row[0].empty() || row[1].empty() || row[3].empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    "PSM dispatch index returned a malformed row");
                span.fail(error, "validate_dispatch_page_row");
                return std::unexpected(error);
            }
            const auto operation_local_id = parse_u64(row[2]);
            if (!operation_local_id || operation_local_id.value() == 0U) {
                const auto error = operation_local_id
                    ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                        "PSM dispatch operation identity is zero")
                    : operation_local_id.error();
                span.fail(error, "validate_dispatch_operation_id");
                return std::unexpected(error);
            }
            result.dispatches.push_back({row[0], row[1], operation_local_id.value(), row[3]});
        }
        if (result.has_more && !result.dispatches.empty())
            result.next_callsite_anchor = result.dispatches.back().callsite_anchor;
        span.attribute("recode.program_analysis.psm.generation.id", psm_generation_id);
        span.attribute("recode.program_analysis.psm.function_key", function_key);
        span.attribute("recode.program_analysis.psm.dispatch_page.rows",
                       static_cast<std::int64_t>(result.dispatches.size()));
        span.attribute("recode.program_analysis.psm.dispatch_page.has_more", result.has_more);
        span.result("read");
        return result;
    }

    /// Reads one persisted CALLIND fact by exact graph-local operation identity using the dispatch composite index.
    [[nodiscard]] core::Result<std::optional<PsmDispatchIndexRow>> psm_dispatch_index_for_operation(
        std::string_view psm_generation_id, std::string_view function_key,
        std::uint64_t operation_local_id) const {
        if (!valid_generation_id(psm_generation_id) || function_key.empty() || function_key.size() > 16U * 1024U ||
            operation_local_id == 0U || !valid_sqlite_integer(operation_local_id))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "PSM dispatch operation lookup is outside its bounds"));
        telemetry::Span span{"program_analysis.catalog.psm_dispatch_operation", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        const std::array<std::string, 3U> values{std::string{psm_generation_id}, std::string{function_key},
                                                 std::to_string(operation_local_id)};
        const auto rows = connection_->query_text_rows(
            "SELECT d.function_key,d.callsite_anchor,d.operation_local_id,d.payload_json "
            "FROM program_analysis_psm_dispatch_v1 AS d "
            "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=d.psm_generation_id "
            "WHERE d.psm_generation_id=? AND d.function_key=? AND d.operation_local_id=? AND q.state='complete' "
            "LIMIT 2;", values);
        if (!rows) {
            span.fail(rows.error(), "read_dispatch_operation");
            return std::unexpected(rows.error());
        }
        if (rows->size() > 1U || (!rows->empty() && rows->front().size() != 4U)) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                "PSM dispatch operation index is not unique or returned a malformed row");
            span.fail(error, "validate_dispatch_operation_row");
            return std::unexpected(error);
        }
        if (rows->empty()) {
            span.attribute("recode.program_analysis.psm.dispatch_operation.found", false);
            span.result("not_found");
            return std::optional<PsmDispatchIndexRow>{};
        }
        const auto parsed_id = parse_u64((*rows)[0][2]);
        if (!parsed_id || parsed_id.value() != operation_local_id || (*rows)[0][0].empty() ||
            (*rows)[0][1].empty() || (*rows)[0][3].empty()) {
            const auto error = parsed_id
                ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                    "PSM dispatch row does not match its indexed operation identity")
                : parsed_id.error();
            span.fail(error, "validate_dispatch_operation_identity");
            return std::unexpected(error);
        }
        span.attribute("recode.program_analysis.psm.dispatch_operation.found", true);
        span.attribute("recode.program_analysis.psm.dispatch_operation.local_id",
                       static_cast<std::int64_t>(operation_local_id));
        span.result("read");
        return std::optional<PsmDispatchIndexRow>{PsmDispatchIndexRow{
            (*rows)[0][0], (*rows)[0][1], parsed_id.value(), (*rows)[0][3]}};
    }

    /// Reads exactly one context payload only after its owning PSM query index has been sealed.
    [[nodiscard]] core::Result<std::optional<std::string>> psm_context_index_entry(
        std::string_view psm_generation_id, std::uint32_t context_id) const {
        telemetry::Span span{"program_analysis.catalog.psm_context_entry", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(psm_generation_id))
            return fail(span, "validate_context_generation",
                        core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "PSM generation identity is malformed"));
        const std::array<std::string, 2U> values{std::string{psm_generation_id}, std::to_string(context_id)};
        const auto rows = connection_->query_text_rows(
            "SELECT c.payload_json FROM program_analysis_psm_context_v1 AS c "
            "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=c.psm_generation_id "
            "JOIN program_analysis_psm_context_state_v1 AS s ON s.psm_generation_id=c.psm_generation_id "
            "WHERE c.psm_generation_id=? AND c.context_id=? AND q.state='complete' AND s.state='complete';",
            values);
        if (!rows)
            return fail(span, "read_context_index_entry", rows.error());
        if (rows->empty()) {
            span.attribute("recode.program_analysis.psm.context_id", static_cast<std::int64_t>(context_id));
            span.result("not_found_or_unpublished");
            return std::optional<std::string>{};
        }
        if (rows->size() != 1U || rows->front().size() != 1U)
            return fail(span, "validate_context_index_entry",
                        core::Error::make(core::DiagnosticCode::event_corrupt,
                                          "PSM context index returned malformed duplicate rows"));
        span.attribute("recode.program_analysis.psm.generation.id", psm_generation_id);
        span.attribute("recode.program_analysis.psm.context_id", static_cast<std::int64_t>(context_id));
        span.attribute("recode.program_analysis.psm.context_payload_bytes",
                       static_cast<std::int64_t>(rows->front()[0].size()));
        span.result("read");
        return std::optional<std::string>{rows->front()[0]};
    }

    /// Marks a query projection complete only after every group and field row was accepted under the same writer fence.
    [[nodiscard]] core::Result<void> complete_psm_query_index(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::uint64_t group_count, std::uint64_t field_count, std::uint64_t field_anchor_count,
        std::uint64_t relation_count = 0U, std::uint64_t context_count = 0U, std::uint64_t frontier_count = 0U,
        std::uint64_t dispatch_count = 0U, std::uint64_t node_view_count = 0U,
        std::uint64_t semantic_relation_count = 0U, std::uint64_t semantic_relation_proof_count = 0U,
        std::uint64_t tag_assignment_count = 0U, std::uint64_t function_identity_count = 0U) {
        telemetry::Span span{"program_analysis.catalog.complete_psm_query_index", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(psm_generation_id) || !valid_sqlite_integer(writer_fence) || writer_fence == 0U ||
            writer_owner.empty() || !valid_sqlite_integer(group_count) || !valid_sqlite_integer(field_count) ||
            !valid_sqlite_integer(field_anchor_count) ||
            !valid_sqlite_integer(relation_count) || !valid_sqlite_integer(context_count) ||
            !valid_sqlite_integer(frontier_count) || !valid_sqlite_integer(dispatch_count) ||
            !valid_sqlite_integer(node_view_count) || !valid_sqlite_integer(semantic_relation_count) ||
            !valid_sqlite_integer(semantic_relation_proof_count) ||
            !valid_sqlite_integer(tag_assignment_count) || !valid_sqlite_integer(function_identity_count))
            return fail(span, "validate_psm_index_completion",
                        core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "PSM query-index completion metadata is invalid"));
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_psm_index_completion", begun.error());
        const auto observed_counts = connection_->query_text_rows(
            "SELECT (SELECT COUNT(*) FROM program_analysis_psm_group_v1 WHERE psm_generation_id=?),"
            "(SELECT COUNT(*) FROM program_analysis_psm_field_v2 WHERE psm_generation_id=?),"
            "(SELECT COUNT(*) FROM program_analysis_psm_group_relation_v1 WHERE psm_generation_id=?),"
            "(SELECT COUNT(*) FROM program_analysis_psm_context_v1 WHERE psm_generation_id=?),"
            "(SELECT COUNT(*) FROM program_analysis_psm_frontier_v1 WHERE psm_generation_id=?),"
            "(SELECT COUNT(*) FROM program_analysis_psm_dispatch_v1 WHERE psm_generation_id=?),"
            "(SELECT COUNT(*) FROM program_analysis_psm_field_anchor_v2 WHERE psm_generation_id=?),"
            "(SELECT COUNT(*) FROM program_analysis_psm_node_view_v3 WHERE psm_generation_id=?),"
            "(SELECT COUNT(*) FROM program_analysis_psm_semantic_relation_v2 WHERE psm_generation_id=?),"
            "(SELECT COUNT(*) FROM program_analysis_psm_semantic_proof_v1 WHERE psm_generation_id=?),"
            "(SELECT COUNT(*) FROM program_analysis_psm_tag_assignment_v1 WHERE psm_generation_id=?),"
            "(SELECT COUNT(*) FROM program_analysis_psm_function_identity_v1 WHERE psm_generation_id=?);",
            std::array<std::string, 12U>{std::string{psm_generation_id}, std::string{psm_generation_id},
                                        std::string{psm_generation_id}, std::string{psm_generation_id},
                                        std::string{psm_generation_id}, std::string{psm_generation_id},
                                        std::string{psm_generation_id}, std::string{psm_generation_id},
                                        std::string{psm_generation_id}, std::string{psm_generation_id},
                                         std::string{psm_generation_id}, std::string{psm_generation_id}});
        if (!observed_counts || observed_counts->size() != 1U || observed_counts->front().size() != 12U) {
            rollback();
            return fail(span, "verify_psm_index_row_counts",
                        observed_counts ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "PSM index row-count query returned malformed data")
                                        : observed_counts.error());
        }
        const auto observed_groups = parse_u64(observed_counts->front()[0]);
        const auto observed_fields = parse_u64(observed_counts->front()[1]);
        const auto observed_relations = parse_u64(observed_counts->front()[2]);
        const auto observed_contexts = parse_u64(observed_counts->front()[3]);
        const auto observed_frontiers = parse_u64(observed_counts->front()[4]);
        const auto observed_dispatches = parse_u64(observed_counts->front()[5]);
        const auto observed_field_anchors = parse_u64(observed_counts->front()[6]);
        const auto observed_node_views = parse_u64(observed_counts->front()[7]);
        const auto observed_semantic_relations = parse_u64(observed_counts->front()[8]);
        const auto observed_semantic_proofs = parse_u64(observed_counts->front()[9]);
        const auto observed_tag_assignments = parse_u64(observed_counts->front()[10]);
        const auto observed_function_identities = parse_u64(observed_counts->front()[11]);
        if (!observed_groups || !observed_fields || !observed_relations || !observed_contexts || !observed_frontiers ||
            !observed_dispatches || !observed_field_anchors || !observed_node_views || !observed_semantic_relations ||
            !observed_semantic_proofs || !observed_tag_assignments || !observed_function_identities ||
            observed_groups.value() != group_count || observed_fields.value() != field_count ||
            observed_field_anchors.value() != field_anchor_count ||
            observed_relations.value() != relation_count || observed_contexts.value() != context_count ||
            observed_frontiers.value() != frontier_count || observed_dispatches.value() != dispatch_count ||
            observed_node_views.value() != node_view_count ||
            observed_semantic_relations.value() != semantic_relation_count ||
            observed_semantic_proofs.value() != semantic_relation_proof_count ||
            observed_tag_assignments.value() != tag_assignment_count ||
            observed_function_identities.value() != function_identity_count) {
            rollback();
            return fail(span, "verify_psm_index_expected_counts",
                        core::Error::make(core::DiagnosticCode::event_corrupt,
                                          "PSM index row counts differ from the source semantic model"));
        }
        const auto completed = connection_->execute_cached(
            "UPDATE program_analysis_psm_query_index_v1 SET state='complete',group_count=?,field_count=?,"
            "relation_count=? "
            "WHERE psm_generation_id=? AND writer_fence=? AND writer_owner=? AND state='staging';",
            std::array<std::string, 6U>{std::to_string(group_count), std::to_string(field_count),
                                        std::to_string(relation_count),
                                        std::string{psm_generation_id}, std::to_string(writer_fence),
                                        std::string{writer_owner}});
        if (!completed || *completed != 1) {
            rollback();
            return fail(span, "seal_psm_query_index",
                        completed ? core::Error::make(core::DiagnosticCode::conflict,
                                                      "PSM query-index writer fence changed before sealing")
                                  : completed.error());
        }
        const auto anchor_v2_state_completed = connection_->execute_cached(
            "UPDATE program_analysis_psm_field_anchor_state_v2 SET state='complete',anchor_count=? "
            "WHERE psm_generation_id=? AND state='staging';",
            std::array<std::string, 2U>{std::to_string(field_anchor_count), std::string{psm_generation_id}});
        if (!anchor_v2_state_completed || *anchor_v2_state_completed != 1) {
            rollback();
            return fail(span, "seal_psm_field_anchor_v2_projection",
                        anchor_v2_state_completed ? core::Error::make(core::DiagnosticCode::conflict,
                            "PSM field-anchor occurrence projection changed before the query index was sealed")
                                                   : anchor_v2_state_completed.error());
        }
        const auto node_views_completed = connection_->execute_cached(
            "UPDATE program_analysis_psm_node_view_state_v3 SET state='complete',node_view_count=? "
            "WHERE psm_generation_id=? AND state='staging';",
            std::array<std::string, 2U>{std::to_string(node_view_count), std::string{psm_generation_id}});
        if (!node_views_completed || *node_views_completed != 1) {
            rollback();
            return fail(span, "seal_psm_node_view_index",
                        node_views_completed ? core::Error::make(core::DiagnosticCode::conflict,
                            "PSM node-view projection changed before the query index was sealed")
                                             : node_views_completed.error());
        }
        const auto semantic_relations_completed = connection_->execute_cached(
            "UPDATE program_analysis_psm_semantic_relation_state_v2 SET state='complete',relation_count=?,proof_count=? "
            "WHERE psm_generation_id=? AND state='staging';",
            std::array<std::string, 3U>{std::to_string(semantic_relation_count),
                std::to_string(semantic_relation_proof_count), std::string{psm_generation_id}});
        if (!semantic_relations_completed || *semantic_relations_completed != 1) {
            rollback();
            return fail(span, "seal_psm_semantic_relation_index",
                semantic_relations_completed ? core::Error::make(core::DiagnosticCode::conflict,
                    "PSM semantic-relation projection changed before the query index was sealed")
                                             : semantic_relations_completed.error());
        }
        const auto contexts_completed = connection_->execute_cached(
            "UPDATE program_analysis_psm_context_state_v1 SET state='complete',context_count=? "
            "WHERE psm_generation_id=? AND state='staging';",
            std::array<std::string, 2U>{std::to_string(context_count), std::string{psm_generation_id}});
        if (!contexts_completed || *contexts_completed != 1) {
            rollback();
            return fail(span, "seal_psm_context_index",
                        contexts_completed ? core::Error::make(core::DiagnosticCode::conflict,
                                                               "PSM context index state changed before sealing")
                                           : contexts_completed.error());
        }
        const auto frontiers_completed = connection_->execute_cached(
            "UPDATE program_analysis_psm_frontier_state_v1 SET state='complete',frontier_count=? "
            "WHERE psm_generation_id=? AND state='staging';",
            std::array<std::string, 2U>{std::to_string(frontier_count), std::string{psm_generation_id}});
        if (!frontiers_completed || *frontiers_completed != 1) {
            rollback();
            return fail(span, "seal_psm_frontier_index",
                frontiers_completed ? core::Error::make(core::DiagnosticCode::conflict,
                    "PSM frontier index state changed before sealing") : frontiers_completed.error());
        }
        const auto tag_assignments_completed = connection_->execute_cached(
            "UPDATE program_analysis_psm_tag_assignment_state_v1 SET state='complete',assignment_count=? "
            "WHERE psm_generation_id=? AND state='staging';",
            std::array<std::string, 2U>{std::to_string(tag_assignment_count), std::string{psm_generation_id}});
        if (!tag_assignments_completed || *tag_assignments_completed != 1) {
            rollback();
            return fail(span, "seal_psm_tag_assignment_index",
                tag_assignments_completed ? core::Error::make(core::DiagnosticCode::conflict,
                    "PSM tag-assignment index changed before the query index was sealed")
                                          : tag_assignments_completed.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_psm_query_index", committed.error());
        }
        span.attribute("recode.program_analysis.psm_query_index.group_count", static_cast<std::int64_t>(group_count));
        span.attribute("recode.program_analysis.psm_query_index.field_count", static_cast<std::int64_t>(field_count));
        span.attribute("recode.program_analysis.psm_query_index.relation_count",
                       static_cast<std::int64_t>(relation_count));
        span.attribute("recode.program_analysis.psm_query_index.context_count",
                       static_cast<std::int64_t>(context_count));
        span.attribute("recode.program_analysis.psm_query_index.frontier_count",
                       static_cast<std::int64_t>(frontier_count));
        span.attribute("recode.program_analysis.psm_query_index.dispatch_count",
                       static_cast<std::int64_t>(dispatch_count));
        span.attribute("recode.program_analysis.psm_query_index.node_view_count",
                       static_cast<std::int64_t>(node_view_count));
        span.attribute("recode.program_analysis.psm_query_index.semantic_relation_count",
                       static_cast<std::int64_t>(semantic_relation_count));
        span.attribute("recode.program_analysis.psm_query_index.tag_assignment_count",
                       static_cast<std::int64_t>(tag_assignment_count));
        span.result("complete");
        return {};
    }

    /// Reads a function's candidate object groups with an indexed group-ID keyset cursor.
    [[nodiscard]] core::Result<PsmFunctionGroupIndexPage> psm_function_group_index_page(
        std::string_view psm_generation_id, std::string_view function_key,
        std::optional<std::uint32_t> after_group_id, std::uint32_t limit) const {
        if (!valid_generation_id(psm_generation_id) || function_key.empty() || function_key.size() > 16U * 1024U ||
            limit == 0U || limit > 128U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "PSM function-group query is outside its bounded contract"));
        std::scoped_lock lock{mutex_};
        const auto sql = after_group_id
            ? "SELECT g.group_id,m.function_root_count,g.root_count,g.field_count,g.related_group_count,g.incomplete,"
              "g.stack_activation_ambiguous,g.observed_layout_shape,g.abstract_region "
              "FROM program_analysis_psm_function_group_v1 AS m JOIN program_analysis_psm_group_v1 AS g "
              "ON g.psm_generation_id=m.psm_generation_id AND g.group_id=m.group_id "
              "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=m.psm_generation_id "
              "WHERE m.psm_generation_id=? AND m.function_key=? AND m.group_id>? AND q.state='complete' "
              "ORDER BY m.group_id LIMIT ?;"
            : "SELECT g.group_id,m.function_root_count,g.root_count,g.field_count,g.related_group_count,g.incomplete,"
              "g.stack_activation_ambiguous,g.observed_layout_shape,g.abstract_region "
              "FROM program_analysis_psm_function_group_v1 AS m JOIN program_analysis_psm_group_v1 AS g "
              "ON g.psm_generation_id=m.psm_generation_id AND g.group_id=m.group_id "
              "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=m.psm_generation_id "
              "WHERE m.psm_generation_id=? AND m.function_key=? AND q.state='complete' "
              "ORDER BY m.group_id LIMIT ?;";
        const auto rows = after_group_id
            ? connection_->query_text_rows(sql, std::array<std::string, 4U>{std::string{psm_generation_id},
                  std::string{function_key}, std::to_string(*after_group_id), std::to_string(limit + 1U)})
            : connection_->query_text_rows(sql, std::array<std::string, 3U>{std::string{psm_generation_id},
                  std::string{function_key}, std::to_string(limit + 1U)});
        if (!rows)
            return std::unexpected(rows.error());
        PsmFunctionGroupIndexPage result;
        result.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        result.groups.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 9U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "PSM group-index page contains a malformed row"));
            const auto group_id = parse_u64(row[0]);
            const auto function_roots = parse_u64(row[1]);
            const auto root_count = parse_u64(row[2]);
            const auto field_count = parse_u64(row[3]);
            const auto related_count = parse_u64(row[4]);
            if (!group_id || !function_roots || !root_count || !field_count || !related_count ||
                group_id.value() > std::numeric_limits<std::uint32_t>::max() ||
                function_roots.value() > std::numeric_limits<std::uint32_t>::max() ||
                root_count.value() > std::numeric_limits<std::uint32_t>::max() ||
                field_count.value() > std::numeric_limits<std::uint32_t>::max() ||
                related_count.value() > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "PSM group-index page contains an invalid count"));
            const auto parse_optional = [](std::string_view value) -> core::Result<std::optional<std::uint32_t>> {
                if (value.empty()) return std::optional<std::uint32_t>{};
                const auto parsed = parse_u64(value);
                if (!parsed || parsed.value() > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected(parsed ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                      "PSM optional index is out of range")
                                                  : parsed.error());
                return std::optional<std::uint32_t>{static_cast<std::uint32_t>(parsed.value())};
            };
            const auto layout = parse_optional(row[7]);
            const auto region = parse_optional(row[8]);
            if (!layout || !region || (row[5] != "0" && row[5] != "1") ||
                (row[6] != "0" && row[6] != "1"))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "PSM group-index flags or optional indexes are invalid"));
            result.groups.push_back(PsmFunctionGroupIndexRow{
                std::string{function_key}, static_cast<std::uint32_t>(group_id.value()),
                static_cast<std::uint32_t>(function_roots.value()), static_cast<std::uint32_t>(root_count.value()),
                static_cast<std::uint32_t>(field_count.value()), static_cast<std::uint32_t>(related_count.value()),
                row[5] == "1", row[6] == "1", *layout, *region});
        }
        if (result.has_more && !result.groups.empty())
            result.next_group_id = result.groups.back().group_id;
        return result;
    }

    /// Resolves one function-local DFG node to every containing contextual object view.
    [[nodiscard]] core::Result<PsmNodeViewIndexPage> psm_node_view_index_page(
        std::string_view psm_generation_id, std::string_view function_key, std::string_view node_kind,
        std::uint64_t local_id, std::optional<std::uint32_t> after_group_id, std::uint32_t limit) const {
        const bool valid_kind = node_kind == "value" || node_kind == "operation" ||
                                node_kind == "global_memory" || node_kind == "implicit_entry_port";
        if (!valid_generation_id(psm_generation_id) || function_key.empty() || function_key.size() > 16U * 1024U ||
            !valid_kind || limit == 0U || limit > 128U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                "PSM node-view query is outside its generation, node identity, or page bounds"));
        telemetry::Span span{"program_analysis.catalog.psm_node_view_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        std::scoped_lock lock{mutex_};
        const auto projection_state = connection_->query_text_rows(
            "SELECT state FROM program_analysis_psm_node_view_state_v3 WHERE psm_generation_id=?;",
            std::array<std::string, 1U>{std::string{psm_generation_id}});
        if (!projection_state)
            return fail(span, "read_node_view_state", projection_state.error());
        if (projection_state->empty())
            return fail(span, "require_node_view_projection",
                core::Error::make(core::DiagnosticCode::resource_unavailable,
                    "This PSM generation predates node-view postings; rebuild its PSM before DFG-node navigation"));
        if (projection_state->size() != 1U || projection_state->front().size() != 1U ||
            (projection_state->front()[0] != "staging" && projection_state->front()[0] != "complete"))
            return fail(span, "validate_node_view_state",
                core::Error::make(core::DiagnosticCode::event_corrupt, "PSM node-view projection state is malformed"));
        if (projection_state->front()[0] == "staging") {
            span.result("staging_hidden");
            return PsmNodeViewIndexPage{};
        }

        std::string sql =
            "SELECT g.group_id,m.function_root_count,g.root_count,g.field_count,g.related_group_count,g.incomplete,"
            "g.stack_activation_ambiguous,g.observed_layout_shape,g.abstract_region "
            "FROM program_analysis_psm_node_view_v3 AS n "
            "JOIN program_analysis_psm_function_group_v1 AS m ON m.psm_generation_id=n.psm_generation_id "
            "AND m.function_key=n.function_key AND m.group_id=n.group_id "
            "JOIN program_analysis_psm_group_v1 AS g ON g.psm_generation_id=n.psm_generation_id "
            "AND g.group_id=n.group_id "
            "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=n.psm_generation_id "
            "WHERE n.psm_generation_id=? AND n.function_key=? AND n.node_kind=? AND n.local_id=? ";
        std::vector<std::string> values{std::string{psm_generation_id}, std::string{function_key},
                                        std::string{node_kind}, std::to_string(local_id)};
        if (after_group_id) {
            sql += "AND n.group_id>? ";
            values.push_back(std::to_string(*after_group_id));
        }
        sql += "AND q.state='complete' ORDER BY n.group_id LIMIT ?;";
        values.push_back(std::to_string(limit + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return fail(span, "read_node_view_page", rows.error());
        PsmNodeViewIndexPage result;
        result.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        result.groups.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 9U)
                return fail(span, "validate_node_view_row",
                    core::Error::make(core::DiagnosticCode::event_corrupt, "PSM node-view page row is malformed"));
            const auto group_id = parse_u64(row[0]);
            const auto function_roots = parse_u64(row[1]);
            const auto root_count = parse_u64(row[2]);
            const auto field_count = parse_u64(row[3]);
            const auto related_count = parse_u64(row[4]);
            const auto parse_optional = [](std::string_view value) -> core::Result<std::optional<std::uint32_t>> {
                if (value.empty()) return std::optional<std::uint32_t>{};
                const auto parsed = parse_u64(value);
                if (!parsed || parsed.value() > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected(parsed ? core::Error::make(core::DiagnosticCode::event_corrupt,
                        "PSM node-view optional group coordinate is out of range") : parsed.error());
                return std::optional<std::uint32_t>{static_cast<std::uint32_t>(parsed.value())};
            };
            const auto layout = parse_optional(row[7]);
            const auto region = parse_optional(row[8]);
            if (!group_id || !function_roots || !root_count || !field_count || !related_count || !layout || !region ||
                group_id.value() > std::numeric_limits<std::uint32_t>::max() ||
                function_roots.value() > std::numeric_limits<std::uint32_t>::max() ||
                root_count.value() > std::numeric_limits<std::uint32_t>::max() ||
                field_count.value() > std::numeric_limits<std::uint32_t>::max() ||
                related_count.value() > std::numeric_limits<std::uint32_t>::max() ||
                (row[5] != "0" && row[5] != "1") || (row[6] != "0" && row[6] != "1"))
                return fail(span, "validate_node_view_coordinates",
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "PSM node-view page contains invalid summary coordinates"));
            result.groups.push_back(PsmFunctionGroupIndexRow{
                std::string{function_key}, static_cast<std::uint32_t>(group_id.value()),
                static_cast<std::uint32_t>(function_roots.value()), static_cast<std::uint32_t>(root_count.value()),
                static_cast<std::uint32_t>(field_count.value()), static_cast<std::uint32_t>(related_count.value()),
                row[5] == "1", row[6] == "1", *layout, *region});
        }
        if (result.has_more && !result.groups.empty())
            result.next_group_id = result.groups.back().group_id;
        span.attribute("recode.program_analysis.psm.generation.id", psm_generation_id);
        span.attribute("recode.program_analysis.psm.function_key", function_key);
        span.attribute("recode.program_analysis.psm.node_kind", node_kind);
        span.attribute("recode.program_analysis.psm.local_id", static_cast<std::int64_t>(local_id));
        span.attribute("recode.program_analysis.psm.node_view_page.rows",
                       static_cast<std::int64_t>(result.groups.size()));
        span.attribute("recode.program_analysis.psm.node_view_page.has_more", result.has_more);
        span.result("read");
        return result;
    }

    /// Reads one object group's field evidence with an indexed `(generation, group, field)` keyset cursor.
    [[nodiscard]] core::Result<PsmFieldIndexPage> psm_group_field_index_page(
        std::string_view psm_generation_id, std::uint32_t group_id,
        std::optional<std::uint32_t> after_field_index, std::uint32_t limit) const {
        if (!valid_generation_id(psm_generation_id) || limit == 0U || limit > 128U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "PSM field query is outside its bounded contract"));
        std::scoped_lock lock{mutex_};
        const auto sql = after_field_index
            ? "SELECT f.field_index,f.byte_offset,f.access_width_bytes,f.logical_begin_bit,f.logical_end_bit,"
              "f.bit_mappings_json,f.array_stride_bytes,f.address_terms_json,f.operation_anchor,f.content_anchor,"
              "op.function_key,f.operation_local_id,COALESCE(content.function_key,''),"
              "COALESCE(f.content_node_kind,''),f.content_local_id,f.guard,f.evidence_strength,f.context_id,f.is_write "
              "FROM program_analysis_psm_field_v2 AS f "
              "JOIN program_analysis_psm_function_identity_v1 AS op ON op.psm_generation_id=f.psm_generation_id "
              "AND op.function_index=f.operation_function_index "
              "LEFT JOIN program_analysis_psm_function_identity_v1 AS content ON "
              "content.psm_generation_id=f.psm_generation_id AND content.function_index=f.content_function_index "
              "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=f.psm_generation_id "
              "WHERE f.psm_generation_id=? AND f.group_id=? AND f.field_index>? AND q.state='complete' "
              "ORDER BY f.field_index LIMIT ?;"
            : "SELECT f.field_index,f.byte_offset,f.access_width_bytes,f.logical_begin_bit,f.logical_end_bit,"
              "f.bit_mappings_json,f.array_stride_bytes,f.address_terms_json,f.operation_anchor,f.content_anchor,"
              "op.function_key,f.operation_local_id,COALESCE(content.function_key,''),"
              "COALESCE(f.content_node_kind,''),f.content_local_id,f.guard,f.evidence_strength,f.context_id,f.is_write "
              "FROM program_analysis_psm_field_v2 AS f "
              "JOIN program_analysis_psm_function_identity_v1 AS op ON op.psm_generation_id=f.psm_generation_id "
              "AND op.function_index=f.operation_function_index "
              "LEFT JOIN program_analysis_psm_function_identity_v1 AS content ON "
              "content.psm_generation_id=f.psm_generation_id AND content.function_index=f.content_function_index "
              "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=f.psm_generation_id "
              "WHERE f.psm_generation_id=? AND f.group_id=? AND q.state='complete' "
              "ORDER BY f.field_index LIMIT ?;";
        const auto group = std::to_string(group_id);
        const auto rows = after_field_index
            ? connection_->query_text_rows(sql, std::array<std::string, 4U>{std::string{psm_generation_id}, group,
                  std::to_string(*after_field_index), std::to_string(limit + 1U)})
            : connection_->query_text_rows(sql, std::array<std::string, 3U>{std::string{psm_generation_id}, group,
                  std::to_string(limit + 1U)});
        if (!rows)
            return std::unexpected(rows.error());
        PsmFieldIndexPage result;
        result.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        result.fields.reserve(count);
        const auto parse_i64 = [](std::string_view text) -> core::Result<std::int64_t> {
            std::int64_t value{};
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (error != std::errc{} || end != text.data() + text.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "PSM field-index page contains an invalid signed integer"));
            return value;
        };
        const auto parse_optional_u32 = [](std::string_view text) -> core::Result<std::optional<std::uint32_t>> {
            if (text.empty()) return std::optional<std::uint32_t>{};
            const auto parsed = parse_u64(text);
            if (!parsed || parsed.value() > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(parsed ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                  "PSM field bit-range coordinate is out of range")
                                              : parsed.error());
            return std::optional<std::uint32_t>{static_cast<std::uint32_t>(parsed.value())};
        };
        for (std::size_t index{}; index < count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 19U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "PSM field-index page contains a malformed row"));
            const auto field_index = parse_u64(row[0]);
            const auto offset = parse_i64(row[1]);
            const auto width = parse_u64(row[2]);
            const auto begin = parse_optional_u32(row[3]);
            const auto end = parse_optional_u32(row[4]);
            const auto stride = row[6].empty() ? core::Result<std::optional<std::int64_t>>{std::optional<std::int64_t>{}}
                                               : [&]() -> core::Result<std::optional<std::int64_t>> {
                    const auto parsed = parse_i64(row[6]);
                    if (!parsed) return std::unexpected(parsed.error());
                    return std::optional<std::int64_t>{parsed.value()};
                }();
            const auto operation_local_id = parse_u64(row[11]);
            const auto content_node_kind = row[13].empty()
                ? core::Result<std::optional<std::uint64_t>>{std::optional<std::uint64_t>{}}
                : [&]() -> core::Result<std::optional<std::uint64_t>> {
                    const auto parsed = parse_u64(row[13]);
                    if (!parsed) return std::unexpected(parsed.error());
                    return std::optional<std::uint64_t>{parsed.value()};
                }();
            const auto content_local_id = parse_u64(row[14]);
            const auto strength = parse_u64(row[16]);
            const auto context = parse_u64(row[17]);
            if (!field_index || !offset || !width || !begin || !end || !stride || !operation_local_id ||
                !content_node_kind || !content_local_id || !strength || !context || row[10].empty() ||
                (content_node_kind->has_value() != !row[12].empty()) ||
                (content_node_kind->has_value() != !row[9].empty()) ||
                field_index.value() > std::numeric_limits<std::uint32_t>::max() ||
                width.value() > std::numeric_limits<std::uint32_t>::max() ||
                strength.value() > std::numeric_limits<std::uint8_t>::max() ||
                context.value() > std::numeric_limits<std::uint32_t>::max() ||
                (content_node_kind->has_value() &&
                 **content_node_kind > 3U) ||
                (row[18] != "0" && row[18] != "1"))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "PSM field-index page contains an invalid coordinate"));
            result.fields.push_back(PsmFieldIndexRow{
                group_id, static_cast<std::uint32_t>(field_index.value()), offset.value(),
                static_cast<std::uint32_t>(width.value()), *begin, *end, row[5], *stride, row[7], row[8], row[9],
                0U, operation_local_id.value(), std::nullopt,
                content_node_kind->has_value()
                    ? std::optional<std::uint8_t>{static_cast<std::uint8_t>(**content_node_kind)}
                    : std::nullopt,
                content_local_id.value(), row[10], row[12], row[15], static_cast<std::uint8_t>(strength.value()),
                static_cast<std::uint32_t>(context.value()), row[18] == "1"});
        }
        if (result.has_more && !result.fields.empty())
            result.next_field_index = result.fields.back().field_index;
        return result;
    }

    /// Resolves one stable DFG operation/value anchor to bounded persisted field evidence.
    /// The secondary index keeps this navigation independent of the number of unrelated PSM fields.
    [[nodiscard]] core::Result<PsmFieldAnchorIndexPage> psm_field_anchor_index_page(
        std::string_view psm_generation_id, PsmFieldAnchorKind anchor_kind, std::string_view stable_anchor,
        std::optional<PsmFieldAnchorCursor> after_cursor, std::uint32_t limit) const {
        if (!valid_generation_id(psm_generation_id) || stable_anchor.empty() || stable_anchor.size() > 4096U ||
            limit == 0U || limit > 128U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "PSM field-anchor query is outside its bounded identity or page contract"));
        const bool operation_anchor = anchor_kind == PsmFieldAnchorKind::operation;
        if (!operation_anchor && anchor_kind != PsmFieldAnchorKind::content)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "PSM field-anchor kind is unknown"));

        telemetry::Span span{"program_analysis.catalog.psm_field_anchor_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        const auto index_name = operation_anchor
            ? "operation"
            : "content";
        std::scoped_lock lock{mutex_};
        const auto anchor_state = connection_->query_text_rows(
            "SELECT state FROM program_analysis_psm_field_anchor_state_v2 WHERE psm_generation_id=?;",
            std::array<std::string, 1U>{std::string{psm_generation_id}});
        if (!anchor_state)
            return fail(span, "read_field_anchor_state", anchor_state.error());
        if (anchor_state->empty())
            return fail(span, "require_field_anchor_projection",
                        core::Error::make(core::DiagnosticCode::resource_unavailable,
                            "This PSM generation predates the field-anchor projection; rebuild its PSM before reverse navigation"));
        if (anchor_state->size() != 1U || anchor_state->front().size() != 1U ||
            (anchor_state->front()[0] != "staging" && anchor_state->front()[0] != "complete"))
            return fail(span, "validate_field_anchor_state",
                        core::Error::make(core::DiagnosticCode::event_corrupt,
                                          "PSM field-anchor projection state is malformed"));
        if (anchor_state->front()[0] == "staging") {
            span.attribute("recode.program_analysis.psm.generation.id", psm_generation_id);
            span.attribute("recode.program_analysis.psm.field_anchor.kind", index_name);
            span.attribute("recode.program_analysis.psm.field_anchor.bytes", static_cast<std::int64_t>(stable_anchor.size()));
            span.attribute("recode.program_analysis.psm.field_anchor.rows", std::int64_t{0});
            span.attribute("recode.program_analysis.psm.field_anchor.has_more", false);
            span.result("staging_hidden");
            return PsmFieldAnchorIndexPage{};
        }
        std::string sql = "SELECT f.group_id,f.field_index,f.byte_offset,f.access_width_bytes,"
                          "f.logical_begin_bit,f.logical_end_bit,f.bit_mappings_json,f.array_stride_bytes,"
                          "f.address_terms_json,f.operation_anchor,f.content_anchor,op.function_key,f.operation_local_id,"
                          "COALESCE(content.function_key,''),COALESCE(f.content_node_kind,''),f.content_local_id,"
                          "f.guard,f.evidence_strength,f.context_id,f.is_write "
                          "FROM program_analysis_psm_field_anchor_v2 AS a "
                          "JOIN program_analysis_psm_field_v2 AS f ON f.psm_generation_id=a.psm_generation_id "
                          "AND f.group_id=a.group_id AND f.field_index=a.field_index "
                          "JOIN program_analysis_psm_function_identity_v1 AS op ON op.psm_generation_id=f.psm_generation_id "
                          "AND op.function_index=f.operation_function_index "
                          "LEFT JOIN program_analysis_psm_function_identity_v1 AS content ON "
                          "content.psm_generation_id=f.psm_generation_id AND content.function_index=f.content_function_index "
                          "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=a.psm_generation_id "
                          "JOIN program_analysis_psm_field_anchor_state_v2 AS s "
                          "ON s.psm_generation_id=a.psm_generation_id "
                          "WHERE a.psm_generation_id=? AND a.anchor_kind=? AND a.stable_anchor=? ";
        if (after_cursor)
            sql += "AND (a.group_id,a.field_index)>(?,?) ";
        sql += "AND q.state='complete' AND s.state='complete' "
               "ORDER BY a.group_id,a.field_index LIMIT ?;";
        std::vector<std::string> values{std::string{psm_generation_id}, index_name, std::string{stable_anchor}};
        if (after_cursor) {
            values.push_back(std::to_string(after_cursor->group_id));
            values.push_back(std::to_string(after_cursor->field_index));
        }
        values.push_back(std::to_string(limit + 1U));

        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return fail(span, "read_field_anchor_page", rows.error());
        PsmFieldAnchorIndexPage result;
        result.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        result.fields.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            auto field = decode_psm_field_index_row((*rows)[index], 1U, 0U);
            if (!field)
                return fail(span, "decode_field_anchor_row", field.error());
            result.fields.push_back(std::move(*field));
        }
        if (result.has_more && !result.fields.empty()) {
            const auto& last = result.fields.back();
            result.next_cursor = PsmFieldAnchorCursor{last.group_id, last.field_index};
        }
        span.attribute("recode.program_analysis.psm.generation.id", psm_generation_id);
        span.attribute("recode.program_analysis.psm.field_anchor.kind", index_name);
        span.attribute("recode.program_analysis.psm.field_anchor.bytes", static_cast<std::int64_t>(stable_anchor.size()));
        span.attribute("recode.program_analysis.psm.field_anchor.rows", static_cast<std::int64_t>(result.fields.size()));
        span.attribute("recode.program_analysis.psm.field_anchor.has_more", result.has_more);
        span.result("read");
        return result;
    }

    /// Reads one bounded keyset page of outgoing related object-group identities.
    [[nodiscard]] core::Result<PsmGroupRelationIndexPage> psm_group_relation_index_page(
        std::string_view psm_generation_id, std::uint32_t group_id,
        std::optional<std::uint32_t> after_related_group_id, std::uint32_t limit) const {
        if (!valid_generation_id(psm_generation_id) || limit == 0U || limit > 128U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "PSM group-relation query is outside its bounded contract"));
        std::scoped_lock lock{mutex_};
        const auto sql = after_related_group_id
            ? "SELECT r.related_group_id FROM program_analysis_psm_group_relation_v1 AS r "
              "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=r.psm_generation_id "
              "WHERE r.psm_generation_id=? AND r.group_id=? AND r.related_group_id>? AND q.state='complete' "
              "ORDER BY r.related_group_id LIMIT ?;"
            : "SELECT r.related_group_id FROM program_analysis_psm_group_relation_v1 AS r "
              "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=r.psm_generation_id "
              "WHERE r.psm_generation_id=? AND r.group_id=? AND q.state='complete' "
              "ORDER BY r.related_group_id LIMIT ?;";
        const auto generation = std::string{psm_generation_id};
        const auto group = std::to_string(group_id);
        const auto rows = after_related_group_id
            ? connection_->query_text_rows(sql, std::array<std::string, 4U>{generation, group,
                  std::to_string(*after_related_group_id), std::to_string(limit + 1U)})
            : connection_->query_text_rows(sql, std::array<std::string, 3U>{generation, group,
                  std::to_string(limit + 1U)});
        if (!rows)
            return std::unexpected(rows.error());
        PsmGroupRelationIndexPage result;
        result.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        result.relations.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            if ((*rows)[index].size() != 1U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "PSM group-relation page contains a malformed row"));
            const auto related_group_id = parse_u64((*rows)[index][0]);
            if (!related_group_id || related_group_id.value() > std::numeric_limits<std::uint32_t>::max() ||
                related_group_id.value() == group_id)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "PSM group-relation page contains an invalid target group"));
            result.relations.push_back({group_id, static_cast<std::uint32_t>(related_group_id.value())});
        }
        if (result.has_more && !result.relations.empty())
            result.next_related_group_id = result.relations.back().related_group_id;
        return result;
    }

    /// Reads an indexed, generation-pinned page of typed semantic relations touching one selected DFG node.
    [[nodiscard]] core::Result<PsmSemanticRelationIndexPage> psm_semantic_relation_index_page(
        std::string_view psm_generation_id, std::string_view function_key, std::string_view node_kind,
        std::uint64_t local_id, std::string_view direction, std::optional<std::uint8_t> relation_kind,
        std::optional<PsmSemanticRelationCursor> after_cursor, std::uint32_t limit) const {
        const bool outgoing = direction == "outgoing";
        if (!valid_generation_id(psm_generation_id) || function_key.empty() || function_key.size() > 16U * 1024U ||
            (node_kind != "value" && node_kind != "operation" && node_kind != "global_memory" &&
             node_kind != "implicit_entry_port") ||
            (!outgoing && direction != "incoming") || limit == 0U ||
            limit > maximum_psm_semantic_relation_page_size ||
            (relation_kind && after_cursor && after_cursor->relation_kind != *relation_kind))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                "PSM semantic-relation query is outside its bounded identity, direction, or cursor contract"));

        telemetry::Span span{"program_analysis.catalog.psm_semantic_relation_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        std::scoped_lock lock{mutex_};
        const auto relation_state = connection_->query_text_rows(
            "SELECT s.state,s.relation_count,s.proof_count FROM program_analysis_psm_semantic_relation_state_v2 AS s "
            "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=s.psm_generation_id "
            "WHERE s.psm_generation_id=? AND q.model_id IS NOT NULL;",
            std::array<std::string, 1U>{std::string{psm_generation_id}});
        if (!relation_state)
            return fail(span, "read_semantic_relation_state", relation_state.error());
        if (relation_state->empty())
            return fail(span, "validate_semantic_relation_state",
                core::Error::make(core::DiagnosticCode::resource_unavailable,
                    "This PSM generation predates the typed semantic-relation projection; rebuild its PSM"));
        if (relation_state->size() != 1U || relation_state->front().size() != 3U ||
            (relation_state->front()[0] != "staging" && relation_state->front()[0] != "complete") ||
            !parse_u64(relation_state->front()[1]) || !parse_u64(relation_state->front()[2]))
            return fail(span, "validate_semantic_relation_state",
                core::Error::make(core::DiagnosticCode::event_corrupt,
                                  "PSM semantic-relation projection state is malformed"));
        if (relation_state->front()[0] == "staging") {
            span.attribute("recode.program_analysis.psm.generation.id", psm_generation_id);
            span.attribute("recode.program_analysis.psm.relations.rows", std::int64_t{0});
            span.result("staging_hidden");
            return PsmSemanticRelationIndexPage{};
        }
        const std::string_view function_column = outgoing ? "source_function_key" : "destination_function_key";
        const std::string_view kind_column = outgoing ? "source_node_kind" : "destination_node_kind";
        const std::string_view local_column = outgoing ? "source_local_id" : "destination_local_id";
        std::string sql = "SELECT r.relation_index,r.source_function_key,r.source_node_kind,r.source_local_id,"
                          "r.destination_function_key,r.destination_node_kind,r.destination_local_id,r.relation_kind,"
                          "r.payload_json FROM program_analysis_psm_semantic_relation_v2 AS r "
                          "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=r.psm_generation_id "
                          "JOIN program_analysis_psm_semantic_relation_state_v2 AS s "
                          "ON s.psm_generation_id=r.psm_generation_id WHERE r.psm_generation_id=? AND r.";
        sql += function_column;
        sql += "=? AND r.";
        sql += kind_column;
        sql += "=? AND r.";
        sql += local_column;
        sql += "=? AND q.state='complete' AND s.state='complete' ";
        if (relation_kind)
            sql += "AND r.relation_kind=? ";
        if (after_cursor)
            sql += "AND (r.relation_kind,r.relation_index)>(?,?) ";
        sql += "ORDER BY r.relation_kind,r.relation_index LIMIT ?;";
        std::vector<std::string> values{std::string{psm_generation_id}, std::string{function_key},
                                        std::string{node_kind}, std::to_string(local_id)};
        if (relation_kind)
            values.push_back(std::to_string(*relation_kind));
        if (after_cursor) {
            values.push_back(std::to_string(after_cursor->relation_kind));
            values.push_back(std::to_string(after_cursor->relation_index));
        }
        values.push_back(std::to_string(limit + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return fail(span, "read_semantic_relation_page", rows.error());

        PsmSemanticRelationIndexPage result;
        result.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        result.relations.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto& fields = (*rows)[index];
            if (fields.size() != 9U)
                return fail(span, "validate_semantic_relation_row",
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "PSM semantic-relation query returned a malformed row"));
            const auto relation_index = parse_u64(fields[0]);
            const auto source_local_id = parse_u64(fields[3]);
            const auto destination_local_id = parse_u64(fields[6]);
            const auto parsed_kind = parse_u64(fields[7]);
            if (!relation_index || relation_index.value() > std::numeric_limits<std::uint32_t>::max() ||
                !source_local_id || !destination_local_id || !parsed_kind || parsed_kind.value() > 255U ||
                fields[1].empty() || fields[2].empty() || fields[4].empty() || fields[5].empty() ||
                fields[8].empty() || fields[8].size() > maximum_psm_semantic_relation_payload_bytes)
                return fail(span, "decode_semantic_relation_row",
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "PSM semantic-relation query returned an invalid identity or payload"));
            result.relations.push_back(PsmSemanticRelationIndexRow{
                static_cast<std::uint32_t>(relation_index.value()), fields[1], fields[2], source_local_id.value(),
                fields[4], fields[5], destination_local_id.value(), static_cast<std::uint8_t>(parsed_kind.value()),
                fields[8]});
        }
        if (result.has_more && !result.relations.empty()) {
            const auto& last = result.relations.back();
            result.next_cursor = PsmSemanticRelationCursor{last.relation_kind, last.relation_index};
        }
        span.attribute("recode.program_analysis.psm.generation.id", psm_generation_id);
        span.attribute("recode.program_analysis.psm.relations.direction", direction);
        span.attribute("recode.program_analysis.psm.relations.rows", static_cast<std::int64_t>(count));
        span.attribute("recode.program_analysis.psm.relations.has_more", result.has_more);
        span.result("read");
        return result;
    }

    /// Reads a bounded keyset page of proof-DAG records for one sealed semantic relation.
    [[nodiscard]] core::Result<PsmSemanticProofIndexPage> psm_semantic_proof_index_page(
        std::string_view psm_generation_id, std::uint32_t relation_index,
        std::optional<PsmSemanticProofCursor> after_cursor, std::uint32_t limit) const {
        if (!valid_generation_id(psm_generation_id) || limit == 0U ||
            limit > maximum_psm_semantic_proof_page_size ||
            (after_cursor && after_cursor->proof_index == std::numeric_limits<std::uint32_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                "PSM semantic-proof query is outside its bounded relation, cursor, or page-size contract"));
        telemetry::Span span{"program_analysis.catalog.psm_semantic_proof_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        std::scoped_lock lock{mutex_};
        const auto state = connection_->query_text_rows(
            "SELECT s.state,s.relation_count,s.proof_count,r.relation_index,r.source_function_key,"
            "r.source_node_kind,r.source_local_id,r.destination_function_key,r.destination_node_kind,"
            "r.destination_local_id,r.relation_kind,r.payload_json "
            "FROM program_analysis_psm_semantic_relation_state_v2 AS s "
            "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=s.psm_generation_id "
            "JOIN program_analysis_psm_semantic_relation_v2 AS r ON r.psm_generation_id=s.psm_generation_id "
            "AND r.relation_index=? WHERE s.psm_generation_id=? AND q.state='complete';",
            std::array<std::string, 2U>{std::to_string(relation_index), std::string{psm_generation_id}});
        if (!state)
            return fail(span, "read_semantic_proof_state", state.error());
        if (state->empty()) {
            span.result("relation_not_found_or_unpublished");
            return PsmSemanticProofIndexPage{};
        }
        if (state->size() != 1U || state->front().size() != 12U || state->front()[0] != "complete" ||
            !parse_u64(state->front()[1]) || !parse_u64(state->front()[2]) ||
            parse_u64(state->front()[3]) != relation_index)
            return fail(span, "validate_semantic_proof_state",
                core::Error::make(core::DiagnosticCode::event_corrupt,
                                  "PSM semantic-proof projection state or relation identity is malformed"));
        const auto source_local_id = parse_u64(state->front()[6]);
        const auto destination_local_id = parse_u64(state->front()[9]);
        const auto relation_kind = parse_u64(state->front()[10]);
        if (state->front()[4].empty() || state->front()[5].empty() || !source_local_id ||
            state->front()[7].empty() || state->front()[8].empty() || !destination_local_id ||
            !relation_kind || relation_kind.value() > 255U || state->front()[11].empty() ||
            state->front()[11].size() > maximum_psm_semantic_relation_payload_bytes)
            return fail(span, "decode_semantic_proof_relation",
                core::Error::make(core::DiagnosticCode::event_corrupt,
                                  "PSM semantic-proof relation contains an invalid identity or payload"));
        std::string sql = "SELECT proof_index,payload_json FROM program_analysis_psm_semantic_proof_v1 "
                          "WHERE psm_generation_id=? AND relation_index=? ";
        if (after_cursor)
            sql += "AND proof_index>? ";
        sql += "ORDER BY proof_index LIMIT ?;";
        std::vector<std::string> values{std::string{psm_generation_id}, std::to_string(relation_index)};
        if (after_cursor)
            values.push_back(std::to_string(after_cursor->proof_index));
        values.push_back(std::to_string(limit + 1U));
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return fail(span, "read_semantic_proof_page", rows.error());
        PsmSemanticProofIndexPage result;
        result.relation = PsmSemanticRelationIndexRow{
            relation_index, state->front()[4], state->front()[5], source_local_id.value(),
            state->front()[7], state->front()[8], destination_local_id.value(),
            static_cast<std::uint8_t>(relation_kind.value()), state->front()[11]};
        result.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        result.proofs.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto& fields = (*rows)[index];
            if (fields.size() != 2U)
                return fail(span, "validate_semantic_proof_row",
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "PSM semantic-proof query returned a malformed row"));
            const auto proof_index = parse_u64(fields[0]);
            if (!proof_index || proof_index.value() > std::numeric_limits<std::uint32_t>::max() ||
                fields[1].empty() || fields[1].size() > maximum_psm_semantic_proof_payload_bytes)
                return fail(span, "decode_semantic_proof_row",
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "PSM semantic-proof query returned an invalid row"));
            result.proofs.push_back({relation_index, static_cast<std::uint32_t>(proof_index.value()), fields[1]});
        }
        if (result.has_more && !result.proofs.empty())
            result.next_cursor = PsmSemanticProofCursor{result.proofs.back().proof_index};
        span.attribute("recode.program_analysis.psm.generation.id", psm_generation_id);
        span.attribute("recode.program_analysis.psm.relation.index", static_cast<std::int64_t>(relation_index));
        span.attribute("recode.program_analysis.psm.proofs.rows", static_cast<std::int64_t>(count));
        span.attribute("recode.program_analysis.psm.proofs.has_more", result.has_more);
        span.result("read");
        return result;
    }

    /// Reads one group header and a bounded, indexed page of functions contributing to that group.
    [[nodiscard]] core::Result<PsmGroupSummaryPage> psm_group_summary_page(
        std::string_view psm_generation_id, std::uint32_t group_id,
        std::optional<std::string_view> after_function_key, std::uint32_t limit) const {
        telemetry::Span span{"program_analysis.catalog.psm_group_summary_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(psm_generation_id) || limit == 0U || limit > 32U ||
            (after_function_key && (after_function_key->empty() || after_function_key->size() > 16U * 1024U))) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "PSM group-summary query is outside its bounded contract");
            span.fail(error, "validate_group_summary_query");
            return std::unexpected(std::move(error));
        }
        std::scoped_lock lock{mutex_};
        const std::array<std::string, 2U> header_parameters{std::string{psm_generation_id},
                                                            std::to_string(group_id)};
        const auto header = connection_->query_text_rows(
            "SELECT g.root_count,g.field_count,g.related_group_count,g.incomplete,g.stack_activation_ambiguous,"
            "g.observed_layout_shape,g.abstract_region FROM program_analysis_psm_group_v1 AS g "
            "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=g.psm_generation_id "
            "WHERE g.psm_generation_id=? AND g.group_id=? AND q.state='complete';",
            header_parameters);
        if (!header) {
            span.fail(header.error(), "read_group_header");
            return std::unexpected(header.error());
        }
        if (header->size() != 1U || header->front().size() != 7U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "PSM group does not exist in a complete query index");
            span.fail(error, "resolve_group_header");
            return std::unexpected(std::move(error));
        }
        const auto root_count = parse_u64(header->front()[0]);
        const auto field_count = parse_u64(header->front()[1]);
        const auto related_count = parse_u64(header->front()[2]);
        const auto parse_optional = [](std::string_view value) -> core::Result<std::optional<std::uint32_t>> {
            if (value.empty())
                return std::optional<std::uint32_t>{};
            const auto parsed = parse_u64(value);
            if (!parsed || parsed.value() > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(parsed ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                  "PSM group optional index is out of range")
                                              : parsed.error());
            return std::optional<std::uint32_t>{static_cast<std::uint32_t>(parsed.value())};
        };
        const auto layout = parse_optional(header->front()[5]);
        const auto region = parse_optional(header->front()[6]);
        if (!root_count || !field_count || !related_count || !layout || !region ||
            root_count.value() > std::numeric_limits<std::uint32_t>::max() ||
            field_count.value() > std::numeric_limits<std::uint32_t>::max() ||
            related_count.value() > std::numeric_limits<std::uint32_t>::max() ||
            (header->front()[3] != "0" && header->front()[3] != "1") ||
            (header->front()[4] != "0" && header->front()[4] != "1")) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "PSM group header contains invalid counts or flags");
            span.fail(error, "validate_group_header");
            return std::unexpected(std::move(error));
        }

        const auto contributor_sql = after_function_key
            ? "SELECT m.function_key,m.function_root_count FROM program_analysis_psm_function_group_v1 AS m "
              "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=m.psm_generation_id "
              "WHERE m.psm_generation_id=? AND m.group_id=? AND m.function_key>? AND q.state='complete' "
              "ORDER BY m.function_key LIMIT ?;"
            : "SELECT m.function_key,m.function_root_count FROM program_analysis_psm_function_group_v1 AS m "
              "JOIN program_analysis_psm_query_index_v1 AS q ON q.psm_generation_id=m.psm_generation_id "
              "WHERE m.psm_generation_id=? AND m.group_id=? AND q.state='complete' "
              "ORDER BY m.function_key LIMIT ?;";
        const auto contributors = after_function_key
            ? connection_->query_text_rows(contributor_sql,
                  std::array<std::string, 4U>{std::string{psm_generation_id}, std::to_string(group_id),
                      std::string{*after_function_key}, std::to_string(limit + 1U)})
            : connection_->query_text_rows(contributor_sql,
                  std::array<std::string, 3U>{std::string{psm_generation_id}, std::to_string(group_id),
                      std::to_string(limit + 1U)});
        if (!contributors) {
            span.fail(contributors.error(), "read_group_contributors");
            return std::unexpected(contributors.error());
        }

        PsmGroupSummaryPage result;
        result.summary = PsmGroupSummary{group_id, static_cast<std::uint32_t>(root_count.value()),
            static_cast<std::uint32_t>(field_count.value()), static_cast<std::uint32_t>(related_count.value()),
            header->front()[3] == "1", header->front()[4] == "1", *layout, *region};
        result.has_more = contributors->size() > limit;
        const auto count = std::min<std::size_t>(contributors->size(), limit);
        result.contributors.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto& row = (*contributors)[index];
            const auto root_count_for_function = row.size() == 2U ? parse_u64(row[1])
                : core::Result<std::uint64_t>{std::unexpected(core::Error::make(
                      core::DiagnosticCode::event_corrupt, "PSM group contributor row is malformed"))};
            if (row.size() != 2U || row[0].empty() || !root_count_for_function ||
                root_count_for_function.value() > std::numeric_limits<std::uint32_t>::max()) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "PSM group contributor row contains invalid data");
                span.fail(error, "validate_group_contributor");
                return std::unexpected(std::move(error));
            }
            result.contributors.push_back({row[0], static_cast<std::uint32_t>(root_count_for_function.value())});
        }
        if (result.has_more && !result.contributors.empty())
            result.next_function_key = result.contributors.back().function_key;
        span.attribute("recode.program_analysis.psm_generation.id", psm_generation_id);
        span.attribute("recode.program_analysis.psm.group_id", static_cast<std::int64_t>(group_id));
        span.attribute("recode.program_analysis.psm.group_summary.contributors",
                       static_cast<std::int64_t>(result.contributors.size()));
        span.attribute("recode.program_analysis.psm.group_summary.has_more", result.has_more);
        span.result("read");
        return result;
    }

    [[nodiscard]] core::Result<ActivePsmGeneration> publish_psm_generation(
        const PsmGeneration& generation, std::uint64_t writer_fence, std::string_view writer_owner) {
        telemetry::Span span{"program_analysis.catalog.publish_psm_generation", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(generation.generation_id) ||
            !valid_generation_id(generation.dfg_generation_id) ||
            !valid_psm_snapshot_locator(generation.snapshot_locator) ||
            !valid_sqlite_integer(writer_fence) || writer_fence == 0U || writer_owner.empty() ||
            writer_owner.size() > 256U ||
            generation.model_id.empty() || generation.model_id.size() > 256U ||
            !valid_sqlite_integer(generation.source_revision) || generation.source_revision == 0U ||
            !valid_sqlite_integer(generation.encoded_byte_count) || generation.encoded_byte_count == 0U ||
            !valid_sqlite_integer(generation.function_count) ||
            !valid_sqlite_integer(generation.occurrence_count)) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "PSM generation metadata is invalid or outside SQLite bounds");
            span.fail(error, "validate_psm_generation");
            return std::unexpected(std::move(error));
        }

        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_psm_publication", begun.error());
        if (const auto current_source = current_projection_revision();
            !current_source || current_source.value() != generation.source_revision) {
            rollback();
            return fail(span, "verify_projection_source_revision",
                        current_source
                            ? core::Error::make(core::DiagnosticCode::conflict,
                                                "PSM source revision changed before atomic publication")
                            : current_source.error());
        }
        const auto active_dfg = connection_->query_text_rows(
            "SELECT g.generation_id,g.source_revision,g.state FROM program_analysis_active_dfg_v1 AS a "
            "JOIN program_analysis_dfg_generation_v1 AS g ON g.generation_id=a.generation_id "
            "WHERE a.singleton=1;");
        if (!active_dfg || active_dfg->size() != 1U || active_dfg->front().size() != 3U ||
            active_dfg->front()[0] != generation.dfg_generation_id ||
            active_dfg->front()[1] != std::to_string(generation.source_revision) ||
            (active_dfg->front()[2] != "sealed" && active_dfg->front()[2] != "partial")) {
            rollback();
            return fail(span, "verify_active_dfg_input",
                        active_dfg ? core::Error::make(core::DiagnosticCode::conflict,
                                                       "PSM input DFG generation is no longer the active sealed generation")
                                    : active_dfg.error());
        }

        const auto staging = connection_->query_text_rows(
            "SELECT source_revision,writer_fence,writer_owner,state FROM program_analysis_psm_staging_v1 "
            "WHERE dfg_generation_id=?;",
            std::array<std::string, 1U>{generation.dfg_generation_id});
        if (!staging || staging->size() != 1U || staging->front().size() != 4U ||
            staging->front()[0] != std::to_string(generation.source_revision) ||
            staging->front()[1] != std::to_string(writer_fence) || staging->front()[2] != writer_owner ||
            staging->front()[3] != "staging") {
            rollback();
            return fail(span, "verify_psm_writer_fence",
                        staging ? core::Error::make(core::DiagnosticCode::conflict,
                                                    "PSM publisher lost its staging writer fence")
                                : staging.error());
        }

        const auto indexed = connection_->query_text_rows(
            "SELECT model_id,state FROM program_analysis_psm_query_index_v1 WHERE psm_generation_id=?;",
            std::array<std::string, 1U>{generation.generation_id});
        if (!indexed || indexed->size() != 1U || indexed->front().size() != 2U ||
            indexed->front()[0] != generation.model_id || indexed->front()[1] != "complete") {
            rollback();
            return fail(span, "verify_complete_psm_query_index",
                        indexed ? core::Error::make(core::DiagnosticCode::conflict,
                                                    "PSM snapshot cannot publish without its complete matching query index")
                                : indexed.error());
        }

        const std::array<std::string, 1U> generation_key{generation.generation_id};
        const auto existing = connection_->query_text_rows(
            "SELECT dfg_generation_id,source_revision,snapshot_locator,model_id,encoded_byte_count,function_count,"
            "occurrence_count,complete FROM program_analysis_psm_generation_v1 WHERE generation_id=?;",
            generation_key);
        if (!existing) {
            rollback();
            return fail(span, "read_existing_psm_generation", existing.error());
        }
        const std::array<std::string, 8U> values{
            generation.dfg_generation_id, std::to_string(generation.source_revision), generation.snapshot_locator,
            generation.model_id, std::to_string(generation.encoded_byte_count),
            std::to_string(generation.function_count), std::to_string(generation.occurrence_count),
            generation.complete ? "1" : "0"};
        if (existing->empty()) {
            const auto inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_psm_generation_v1(generation_id,dfg_generation_id,source_revision,"
                "snapshot_locator,model_id,encoded_byte_count,function_count,occurrence_count,complete) "
                "VALUES(?,?,?,?,?,?,?,?,?);",
                std::array<std::string, 9U>{generation.generation_id, values[0], values[1], values[2], values[3],
                                            values[4], values[5], values[6], values[7]});
            if (!inserted) {
                rollback();
                return fail(span, "insert_psm_generation", inserted.error());
            }
        } else if (existing->size() != 1U || existing->front().size() != values.size() ||
                   !std::ranges::equal(existing->front(), values)) {
            rollback();
            return fail(span, "verify_immutable_psm_generation",
                        core::Error::make(core::DiagnosticCode::conflict,
                                          "PSM generation identity was reused for different immutable metadata"));
        }

        const auto current = connection_->query_text_rows(
            "SELECT psm_generation_id,publication_revision FROM program_analysis_active_psm_v1 WHERE singleton=1;");
        if (!current) {
            rollback();
            return fail(span, "read_active_psm", current.error());
        }
        if (current->empty() || current->front()[0] != generation.generation_id) {
            const auto swapped = connection_->execute_cached(
                "INSERT INTO program_analysis_active_psm_v1(singleton,psm_generation_id,publication_revision) "
                "VALUES(1,?,1) ON CONFLICT(singleton) DO UPDATE SET psm_generation_id=excluded.psm_generation_id,"
                "publication_revision=program_analysis_active_psm_v1.publication_revision+1;",
                generation_key);
            if (!swapped) {
                rollback();
                return fail(span, "swap_active_psm", swapped.error());
            }
        }
        const auto bundle = activate_analysis_bundle(generation.dfg_generation_id, generation.source_revision,
                                                     generation.generation_id);
        if (!bundle) {
            rollback();
            return fail(span, "publish_dfg_psm_bundle", bundle.error());
        }
        if (const auto sealed = connection_->execute_cached(
                "UPDATE program_analysis_psm_staging_v1 SET state='sealed' WHERE dfg_generation_id=? "
                "AND source_revision=? AND writer_fence=? AND writer_owner=? AND state='staging';",
                std::array<std::string, 4U>{generation.dfg_generation_id,
                                            std::to_string(generation.source_revision),
                                            std::to_string(writer_fence), std::string{writer_owner}});
            !sealed || *sealed != 1) {
            rollback();
            return fail(span, "seal_psm_writer_fence",
                        sealed ? core::Error::make(core::DiagnosticCode::conflict,
                                                   "PSM staging fence changed before activation")
                               : sealed.error());
        }
        const auto active = connection_->query_text_rows(
            "SELECT publication_revision FROM program_analysis_active_psm_v1 WHERE singleton=1;");
        if (!active || active->size() != 1U || active->front().size() != 1U) {
            rollback();
            return fail(span, "read_psm_publication_revision",
                        active ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                   "Active PSM pointer has an invalid publication revision")
                               : active.error());
        }
        const auto revision = parse_u64(active->front()[0]);
        if (!revision) {
            rollback();
            return fail(span, "parse_psm_publication_revision", revision.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_psm_publication", committed.error());
        }
        span.attribute("recode.program_analysis.psm_generation.id", generation.generation_id);
        span.attribute("recode.program_analysis.psm_generation.dfg_id", generation.dfg_generation_id);
        span.attribute("recode.program_analysis.psm_generation.function_count",
                       static_cast<std::int64_t>(generation.function_count));
        span.attribute("recode.program_analysis.psm_generation.occurrence_count",
                       static_cast<std::int64_t>(generation.occurrence_count));
        span.attribute("recode.program_analysis.psm_generation.complete", generation.complete);
        span.result("published");
        telemetry::log(telemetry::Severity::info, "program_analysis", "Published Program Semantic Model generation",
                       std::array{telemetry::Field{"recode.program_analysis.psm_generation.id",
                                                   generation.generation_id},
                                  telemetry::Field{"recode.program_analysis.psm_generation.dfg_id",
                                                   generation.dfg_generation_id}});
        return ActivePsmGeneration{generation, revision.value(), true};
    }

    /// Reads the active PSM metadata and reports whether it still names the active DFG input.
    [[nodiscard]] core::Result<std::optional<ActivePsmGeneration>> active_psm_generation() const {
        const auto rows = connection_->query_text_rows(
            "SELECT p.generation_id,p.dfg_generation_id,p.source_revision,p.snapshot_locator,p.model_id,"
            "p.encoded_byte_count,p.function_count,p.occurrence_count,p.complete,a.publication_revision,"
            "d.generation_id,d.source_revision FROM program_analysis_active_psm_v1 AS a "
            "JOIN program_analysis_psm_generation_v1 AS p ON p.generation_id=a.psm_generation_id "
            "LEFT JOIN program_analysis_active_dfg_v1 AS da ON da.singleton=1 "
            "LEFT JOIN program_analysis_dfg_generation_v1 AS d ON d.generation_id=da.generation_id "
            "WHERE a.singleton=1;");
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<ActivePsmGeneration>{};
        if (rows->size() != 1U || rows->front().size() != 12U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Active PSM catalog row is malformed"));
        const auto source_revision = parse_u64((*rows)[0][2]);
        const auto encoded_bytes = parse_u64((*rows)[0][5]);
        const auto function_count = parse_u64((*rows)[0][6]);
        const auto occurrence_count = parse_u64((*rows)[0][7]);
        const auto publication_revision = parse_u64((*rows)[0][9]);
        if (!source_revision || !encoded_bytes || !function_count || !occurrence_count || !publication_revision ||
            ((*rows)[0][8] != "0" && (*rows)[0][8] != "1"))
            return std::unexpected(!source_revision ? source_revision.error()
                                     : !encoded_bytes ? encoded_bytes.error()
                                     : !function_count ? function_count.error()
                                     : !occurrence_count ? occurrence_count.error()
                                     : !publication_revision ? publication_revision.error()
                                                             : core::Error::make(
                                                                   core::DiagnosticCode::event_corrupt,
                                                                   "Active PSM completeness flag is malformed"));
        PsmGeneration generation{(*rows)[0][0], (*rows)[0][1], source_revision.value(), (*rows)[0][3],
                                 (*rows)[0][4], encoded_bytes.value(), function_count.value(),
                                 occurrence_count.value(), (*rows)[0][8] == "1"};
        const bool fresh = (*rows)[0][10] == generation.dfg_generation_id &&
                           (*rows)[0][11] == std::to_string(generation.source_revision);
        return std::optional<ActivePsmGeneration>{ActivePsmGeneration{
            std::move(generation), publication_revision.value(), fresh}};
    }

    /// Reads the one active immutable product manifest through an indexed singleton lookup.
    [[nodiscard]] core::Result<std::optional<ActiveAnalysisBundle>> active_analysis_bundle() const {
        const auto rows = connection_->query_text_rows(
            "SELECT b.bundle_id,b.dfg_generation_id,b.psm_generation_id,b.source_revision,a.publication_revision "
            "FROM program_analysis_active_bundle_v1 AS a "
            "JOIN program_analysis_bundle_v1 AS b ON b.bundle_id=a.bundle_id WHERE a.singleton=1;");
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<ActiveAnalysisBundle>{};
        if (rows->size() != 1U || rows->front().size() != 5U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Active program-analysis bundle row is malformed"));
        const auto source_revision = parse_u64((*rows)[0][3]);
        const auto publication_revision = parse_u64((*rows)[0][4]);
        if (!source_revision || !publication_revision)
            return std::unexpected(!source_revision ? source_revision.error() : publication_revision.error());
        std::optional<std::string> psm_generation_id;
        if (!(*rows)[0][2].empty())
            psm_generation_id = (*rows)[0][2];
        return std::optional<ActiveAnalysisBundle>{ActiveAnalysisBundle{
            (*rows)[0][0], (*rows)[0][1], std::move(psm_generation_id), source_revision.value(),
            publication_revision.value()}};
    }

    /// Lists bounded historical bundle candidates while preserving recent products and limiting scanned history.
    ///
    /// This is only the catalog's candidate-selection phase. The current durable project worker revalidates and
    /// journals each bundle, then reclaims its PSM snapshot where safe; DFG object/page tombstones and generation
    /// metadata reclamation still require later collector phases. No files or catalog rows are removed by this query.
    /// @param after_publication_order Exclusive cursor from the previous page, or zero to start a sweep.
    /// @param retain_recent Number of most recently published bundles kept as active/last-good history (1 through 16).
    /// @param limit Maximum candidate count, bounded to 128; the scan examines at most four times this many rows,
    ///              capped by maximum_analysis_bundle_gc_scan_rows.
    /// @return Historical candidates older than the keep-last cutoff, excluding the active bundle, live/recent reader
    ///         leases, and all candidates while any DFG or PSM staging writer exists.
    [[nodiscard]] core::Result<AnalysisBundleGcCandidatePage> analysis_bundle_gc_candidate_page(
        std::uint64_t after_publication_order = 0U, std::uint32_t retain_recent = 2U,
        std::uint32_t limit = 64U) const {
        if (retain_recent == 0U || retain_recent > 16U || limit == 0U || limit > 128U ||
            !valid_sqlite_integer(after_publication_order))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Analysis bundle GC candidate page is outside its bounds"));
        telemetry::Span span{"program_analysis.catalog.bundle_gc_candidate_page",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "program_analysis"};
        span.attribute("recode.program_analysis.gc.retain_recent_bundles",
                       static_cast<std::int64_t>(retain_recent));
        span.attribute("recode.program_analysis.gc.page_limit", static_cast<std::int64_t>(limit));

        std::scoped_lock lock{mutex_};
        const auto active_writer = connection_->query_text_rows(
            "SELECT 1 FROM program_analysis_dfg_generation_v1 WHERE state='staging' LIMIT 1;");
        if (!active_writer) {
            span.fail(active_writer.error(), "check_staging_dfg_writer");
            return std::unexpected(active_writer.error());
        }
        const auto active_psm_writer = connection_->query_text_rows(
            "SELECT 1 FROM program_analysis_psm_staging_v1 WHERE state='staging' LIMIT 1;");
        if (!active_psm_writer) {
            span.fail(active_psm_writer.error(), "check_staging_psm_writer");
            return std::unexpected(active_psm_writer.error());
        }
        AnalysisBundleGcCandidatePage page;
        if (!active_writer->empty() || !active_psm_writer->empty()) {
            page.deferred_by_staging = true;
            span.attribute("recode.program_analysis.gc.deferred_by_staging", true);
            span.attribute("recode.program_analysis.gc.deferred_by_reader_grace", false);
            span.result("deferred_by_staging");
            return page;
        }

        const auto retained = connection_->query_text_rows(
            "SELECT publication_order FROM program_analysis_bundle_publication_order_v1 "
            "ORDER BY publication_order DESC LIMIT ?;",
            std::array<std::string, 1U>{std::to_string(retain_recent)});
        if (!retained) {
            span.fail(retained.error(), "read_retention_cutoff");
            return std::unexpected(retained.error());
        }
        // Unknown legacy rows without an order are intentionally not eligible. This additive index therefore fails
        // closed for pre-index development data and never guesses historical ordering during project open.
        if (retained->size() < retain_recent) {
            span.attribute("recode.program_analysis.gc.deferred_by_staging", false);
            span.attribute("recode.program_analysis.gc.deferred_by_reader_grace", false);
            span.attribute("recode.program_analysis.gc.candidate_count", std::int64_t{0});
            span.result("retention_window_not_full");
            return page;
        }
        if (std::ranges::any_of(*retained, [](const auto& row) { return row.size() != 1U; })) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "Analysis bundle publication-order index contains a malformed row");
            span.fail(error, "validate_retention_order_rows");
            return std::unexpected(std::move(error));
        }
        const auto cutoff = parse_u64(retained->back()[0]);
        if (!cutoff) {
            span.fail(cutoff.error(), "decode_retention_cutoff");
            return std::unexpected(cutoff.error());
        }
        const auto now = current_unix_time_ms();
        if (!now) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Unable to evaluate analysis reader-pin expiry for garbage collection");
            span.fail(error, "read_pin_clock");
            return std::unexpected(std::move(error));
        }
        const auto grace_cutoff = std::max<std::int64_t>(
            0, *now - analysis_bundle_reader_gc_grace.count());
        const auto scan_limit = std::min(maximum_analysis_bundle_gc_scan_rows, limit * 4U);
        const auto scan_row_limit = scan_limit + 1U;
        const auto rows = connection_->query_text_rows(
            "WITH scan AS ("
            "SELECT o.publication_order,b.bundle_id,b.dfg_generation_id,b.psm_generation_id,b.source_revision "
            "FROM program_analysis_bundle_publication_order_v1 AS o "
            "JOIN program_analysis_bundle_v1 AS b ON b.bundle_id=o.bundle_id "
            "WHERE o.publication_order<? AND o.publication_order>? "
            "ORDER BY o.publication_order LIMIT ?) "
            "SELECT s.publication_order,s.bundle_id,s.dfg_generation_id,s.psm_generation_id,s.source_revision,"
            "EXISTS(SELECT 1 FROM program_analysis_active_bundle_v1 AS a "
            "WHERE a.singleton=1 AND a.bundle_id=s.bundle_id),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_pin_v1 AS p "
            "WHERE p.bundle_id=s.bundle_id AND p.expires_at_unix_ms>?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_grace_v1 AS g "
            "WHERE g.bundle_id=s.bundle_id AND g.last_expiry_at_unix_ms>?) "
            "FROM scan AS s ORDER BY s.publication_order;",
            std::array<std::string, 5U>{std::to_string(cutoff.value()),
                                       std::to_string(after_publication_order), std::to_string(scan_row_limit),
                                       std::to_string(*now), std::to_string(grace_cutoff)});
        if (!rows) {
            span.fail(rows.error(), "read_retired_bundle_candidates");
            return std::unexpected(rows.error());
        }
        const bool scan_has_more = rows->size() > scan_limit;
        page.scanned_bundle_count = static_cast<std::uint32_t>(std::min<std::size_t>(rows->size(), scan_limit));
        bool eligible_candidate_omitted{};
        page.candidates.reserve(std::min<std::size_t>(page.scanned_bundle_count, limit));
        for (std::size_t index{}; index < page.scanned_bundle_count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 8U || (row[5] != "0" && row[5] != "1") || (row[6] != "0" && row[6] != "1") ||
                (row[7] != "0" && row[7] != "1")) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Analysis bundle GC candidate row has an invalid shape");
                span.fail(error, "validate_gc_candidate_row");
                return std::unexpected(std::move(error));
            }
            const auto order = parse_u64(row[0]);
            const auto source_revision = parse_u64(row[4]);
            if (!order || !source_revision) {
                auto error = !order ? order.error() : source_revision.error();
                span.fail(error, "decode_gc_candidate_row");
                return std::unexpected(std::move(error));
            }
            const bool active = row[5] == "1";
            const bool pinned = row[6] == "1";
            const bool within_reader_grace = row[7] == "1";
            page.deferred_by_reader_grace = page.deferred_by_reader_grace || (!active && within_reader_grace);
            if (active || pinned || within_reader_grace)
                continue;
            if (page.candidates.size() >= limit) {
                eligible_candidate_omitted = true;
                continue;
            }
            std::optional<std::string> psm_generation_id;
            if (!row[3].empty())
                psm_generation_id = row[3];
            page.candidates.push_back(AnalysisBundleGcCandidate{
                order.value(), row[1], row[2], std::move(psm_generation_id), source_revision.value()});
        }
        page.has_more = eligible_candidate_omitted || scan_has_more;
        if (eligible_candidate_omitted && !page.candidates.empty())
            page.next_publication_order = page.candidates.back().publication_order;
        else if (scan_has_more && page.scanned_bundle_count > 0U) {
            const auto& last_scanned = (*rows)[page.scanned_bundle_count - 1U];
            const auto scan_cursor = parse_u64(last_scanned[0]);
            if (!scan_cursor) {
                span.fail(scan_cursor.error(), "decode_gc_scan_cursor");
                return std::unexpected(scan_cursor.error());
            }
            page.next_publication_order = scan_cursor.value();
        }
        span.attribute("recode.program_analysis.gc.deferred_by_staging", false);
        span.attribute("recode.program_analysis.gc.deferred_by_reader_grace", page.deferred_by_reader_grace);
        span.attribute("recode.program_analysis.gc.candidate_count",
                       static_cast<std::int64_t>(page.candidates.size()));
        span.attribute("recode.program_analysis.gc.scanned_bundle_count",
                       static_cast<std::int64_t>(page.scanned_bundle_count));
        span.attribute("recode.program_analysis.gc.scan_limit", static_cast<std::int64_t>(scan_limit));
        span.attribute("recode.program_analysis.gc.scan_has_more", scan_has_more);
        span.attribute("recode.program_analysis.gc.has_more", page.has_more);
        span.result(page.candidates.empty() ? (page.has_more ? "scan_more" : "empty") : "read");
        return page;
    }

    /// Atomically detaches one still-eligible bundle and records a restartable retirement work item.
    ///
    /// The journal is deliberately a handoff, not permission to erase every payload. The current worker performs a
    /// separate PSM-snapshot reachability check; DFG body/page objects still need their own cross-generation
    /// reachability and tombstone protocol. Detaching the bundle in the same transaction that checks pins prevents a
    /// new active-bundle reader from acquiring the retired generation.
    /// @param candidate Exact row previously returned by `analysis_bundle_gc_candidate_page`.
    /// @param retain_recent Number of most recently published bundles retained by the current policy.
    /// @return The durable journal row. Repeating a completed detach returns the same row idempotently.
    /// @errors Returns conflict if the candidate changed, became protected, or entered the retention window.
    [[nodiscard]] core::Result<AnalysisBundleRetirement> retire_analysis_bundle_candidate(
        const AnalysisBundleGcCandidate& candidate, std::uint32_t retain_recent = 2U) {
        if (retain_recent == 0U || retain_recent > 16U || candidate.publication_order == 0U ||
            !valid_sqlite_integer(candidate.publication_order) || !valid_generation_id(candidate.bundle_id) ||
            !valid_generation_id(candidate.dfg_generation_id) || !valid_sqlite_integer(candidate.source_revision) ||
            candidate.source_revision == 0U ||
            (candidate.psm_generation_id && !valid_generation_id(*candidate.psm_generation_id)) ||
            candidate.bundle_id.size() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Analysis bundle retirement identity is invalid"));

        telemetry::Span span{"program_analysis.catalog.retire_bundle_candidate", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        span.attribute("recode.program_analysis.gc.bundle_id", candidate.bundle_id);
        span.attribute("recode.program_analysis.gc.dfg_generation_id", candidate.dfg_generation_id);
        span.attribute("recode.program_analysis.gc.publication_order",
                       static_cast<std::int64_t>(candidate.publication_order));
        span.attribute("recode.program_analysis.gc.retain_recent_bundles",
                       static_cast<std::int64_t>(retain_recent));

        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_bundle_retirement", begun.error());
        const auto existing = connection_->query_text_rows(
            "SELECT retirement_id,bundle_id,dfg_generation_id,psm_generation_id,publication_order,source_revision,state "
            "FROM program_analysis_bundle_retirement_v1 WHERE bundle_id=?;",
            std::array<std::string, 1U>{candidate.bundle_id});
        if (!existing) {
            rollback();
            return fail(span, "check_existing_retirement", existing.error());
        }
        if (!existing->empty()) {
            auto decoded = decode_bundle_retirement_row(existing->front());
            if (!decoded || decoded->dfg_generation_id != candidate.dfg_generation_id ||
                decoded->psm_generation_id != candidate.psm_generation_id ||
                decoded->publication_order != candidate.publication_order ||
                decoded->source_revision != candidate.source_revision) {
                rollback();
                auto error = decoded ? core::Error::make(
                                          core::DiagnosticCode::conflict,
                                          "Analysis bundle retirement identity conflicts with its durable journal")
                                     : decoded.error();
                return fail(span, "validate_existing_retirement", std::move(error));
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_idempotent_retirement", committed.error());
            }
            span.attribute("recode.program_analysis.gc.retirement_id",
                           static_cast<std::int64_t>(decoded->retirement_id));
            span.attribute("recode.program_analysis.gc.idempotent", true);
            span.result("already_retired");
            return *decoded;
        }

        const auto staging_dfg = connection_->query_text_rows(
            "SELECT 1 FROM program_analysis_dfg_generation_v1 WHERE state='staging' LIMIT 1;");
        const auto staging_psm = connection_->query_text_rows(
            "SELECT 1 FROM program_analysis_psm_staging_v1 WHERE state='staging' LIMIT 1;");
        if (!staging_dfg || !staging_psm) {
            rollback();
            return fail(span, "check_retirement_staging", !staging_dfg ? staging_dfg.error() : staging_psm.error());
        }
        if (!staging_dfg->empty() || !staging_psm->empty()) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Cannot retire an analysis bundle while DFG or PSM staging is active");
            return fail(span, "retirement_deferred_by_staging", std::move(error));
        }

        const auto retained = connection_->query_text_rows(
            "SELECT publication_order FROM program_analysis_bundle_publication_order_v1 "
            "ORDER BY publication_order DESC LIMIT ?;",
            std::array<std::string, 1U>{std::to_string(retain_recent)});
        if (!retained) {
            rollback();
            return fail(span, "read_retirement_retention_window", retained.error());
        }
        if (retained->size() < retain_recent) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Analysis bundle retirement retention window is not full");
            return fail(span, "retirement_retention_window_not_full", std::move(error));
        }
        if (std::ranges::any_of(*retained, [](const auto& row) { return row.size() != 1U; })) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "Analysis bundle publication-order index contains a malformed row");
            return fail(span, "validate_retirement_retention_rows", std::move(error));
        }
        const auto cutoff = parse_u64(retained->back()[0]);
        if (!cutoff) {
            rollback();
            return fail(span, "decode_retirement_cutoff", cutoff.error());
        }
        if (candidate.publication_order >= cutoff.value()) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Analysis bundle is still inside the keep-recent retention window");
            return fail(span, "retirement_candidate_is_retained", std::move(error));
        }

        const auto exact_bundle = connection_->query_text_rows(
            "SELECT b.dfg_generation_id,b.psm_generation_id,b.source_revision "
            "FROM program_analysis_bundle_publication_order_v1 AS o "
            "JOIN program_analysis_bundle_v1 AS b ON b.bundle_id=o.bundle_id "
            "WHERE o.publication_order=? AND b.bundle_id=?;",
            std::array<std::string, 2U>{std::to_string(candidate.publication_order), candidate.bundle_id});
        const auto now = current_unix_time_ms();
        if (!exact_bundle || exact_bundle->size() != 1U || exact_bundle->front().size() != 3U || !now) {
            rollback();
            auto error = !exact_bundle ? exact_bundle.error()
                        : !now ? core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                  "Unable to evaluate analysis reader-pin expiry for retirement")
                               : core::Error::make(core::DiagnosticCode::conflict,
                                                   "Analysis bundle candidate is no longer present in the catalog");
            return fail(span, "revalidate_retirement_bundle", std::move(error));
        }
        std::optional<std::string> exact_psm;
        if (!exact_bundle->front()[1].empty())
            exact_psm = exact_bundle->front()[1];
        if (exact_bundle->front()[0] != candidate.dfg_generation_id || exact_psm != candidate.psm_generation_id ||
            exact_bundle->front()[2] != std::to_string(candidate.source_revision)) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Analysis bundle candidate no longer matches its published manifest");
            return fail(span, "retirement_manifest_changed", std::move(error));
        }
        const auto grace_cutoff = std::max<std::int64_t>(
            0, *now - analysis_bundle_reader_gc_grace.count());
        const auto protection = connection_->query_text_rows(
            "SELECT EXISTS(SELECT 1 FROM program_analysis_active_bundle_v1 WHERE singleton=1 AND bundle_id=?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_pin_v1 WHERE bundle_id=? AND expires_at_unix_ms>?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_grace_v1 "
            "WHERE bundle_id=? AND last_expiry_at_unix_ms>?),"
            "EXISTS(SELECT 1 FROM program_analysis_active_dfg_v1 WHERE singleton=1 AND generation_id=?),"
            "EXISTS(SELECT 1 FROM program_analysis_active_psm_v1 WHERE singleton=1 AND psm_generation_id=?);",
            std::array<std::string, 7U>{candidate.bundle_id, candidate.bundle_id, std::to_string(*now),
                                        candidate.bundle_id, std::to_string(grace_cutoff),
                                        candidate.dfg_generation_id,
                                        candidate.psm_generation_id.value_or(std::string{})});
        if (!protection || protection->size() != 1U || protection->front().size() != 5U ||
            std::ranges::any_of(protection->front(), [](const auto& value) { return value != "0" && value != "1"; })) {
            rollback();
            auto error = protection ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                        "Analysis bundle retirement protection row is malformed")
                                    : protection.error();
            return fail(span, "check_retirement_protection", std::move(error));
        }
        const bool protected_by_reader = protection->front()[1] == "1" || protection->front()[2] == "1";
        const bool product_is_active = protection->front()[3] == "1" || protection->front()[4] == "1";
        if (protection->front()[0] == "1" || protected_by_reader || product_is_active) {
            rollback();
            span.attribute("recode.program_analysis.gc.deferred_by_reader", protected_by_reader);
            span.attribute("recode.program_analysis.gc.product_is_active", product_is_active);
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Analysis bundle or one of its products is still protected from retirement");
            return fail(span, "retirement_candidate_protected", std::move(error));
        }

        const auto inserted = connection_->execute_cached(
            "INSERT INTO program_analysis_bundle_retirement_v1(bundle_id,dfg_generation_id,psm_generation_id,"
            "publication_order,source_revision,state,created_at_unix_ms) VALUES(?,?,?,?,?,'catalog_detached',?);",
            std::array<std::string, 6U>{candidate.bundle_id, candidate.dfg_generation_id,
                                        candidate.psm_generation_id.value_or(std::string{}),
                                        std::to_string(candidate.publication_order),
                                        std::to_string(candidate.source_revision), std::to_string(*now)});
        if (!inserted || *inserted != 1) {
            rollback();
            auto error = inserted ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                      "Analysis bundle retirement journal insert affected no row")
                                  : inserted.error();
            return fail(span, "write_retirement_journal", std::move(error));
        }
        const auto journal_id_rows = connection_->query_text_rows("SELECT last_insert_rowid();");
        if (!journal_id_rows || journal_id_rows->size() != 1U || journal_id_rows->front().size() != 1U) {
            rollback();
            auto error = journal_id_rows ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Analysis retirement journal ID is malformed")
                                         : journal_id_rows.error();
            return fail(span, "read_retirement_journal_id", std::move(error));
        }
        const auto journal_id = parse_u64(journal_id_rows->front()[0]);
        if (!journal_id || journal_id.value() == 0U) {
            rollback();
            auto error = journal_id ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                        "Analysis retirement journal ID is zero")
                                    : journal_id.error();
            return fail(span, "decode_retirement_journal_id", std::move(error));
        }
        const auto removed_order = connection_->execute_cached(
            "DELETE FROM program_analysis_bundle_publication_order_v1 WHERE publication_order=? AND bundle_id=?;",
            std::array<std::string, 2U>{std::to_string(candidate.publication_order), candidate.bundle_id});
        const auto removed_bundle = connection_->execute_cached(
            "DELETE FROM program_analysis_bundle_v1 WHERE bundle_id=?;",
            std::array<std::string, 1U>{candidate.bundle_id});
        if (!removed_order || *removed_order != 1 || !removed_bundle || *removed_bundle != 1) {
            rollback();
            auto error = !removed_order ? removed_order.error()
                        : !removed_bundle ? removed_bundle.error()
                        : core::Error::make(core::DiagnosticCode::conflict,
                                            "Retiring analysis bundle lost its catalog row during detach");
            return fail(span, "detach_retired_bundle", std::move(error));
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_bundle_retirement", committed.error());
        }
        AnalysisBundleRetirement retirement{journal_id.value(), candidate.bundle_id, candidate.dfg_generation_id,
                                              candidate.psm_generation_id, candidate.publication_order,
                                              candidate.source_revision, "catalog_detached"};
        span.attribute("recode.program_analysis.gc.retirement_id",
                       static_cast<std::int64_t>(retirement.retirement_id));
        span.attribute("recode.program_analysis.gc.retirement_journaled", true);
        span.attribute("recode.program_analysis.gc.payloads_deleted", false);
        span.result("catalog_detached");
        telemetry::log(telemetry::Severity::info, "program_analysis",
                       "Retired an unpinned analysis bundle into the durable cleanup journal",
                       std::array{telemetry::Field{"recode.program_analysis.gc.bundle_id", retirement.bundle_id},
                                  telemetry::Field{"recode.program_analysis.gc.retirement_id",
                                                   static_cast<std::int64_t>(retirement.retirement_id)}});
        return retirement;
    }

    /// Reads a keyset page of durable retirements so a bounded cleanup worker can resume after process restart.
    [[nodiscard]] core::Result<AnalysisBundleRetirementPage> pending_analysis_bundle_retirements(
        std::uint64_t after_retirement_id = 0U, std::uint32_t limit = 32U) const {
        if (!valid_sqlite_integer(after_retirement_id) || limit == 0U || limit > 128U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Analysis retirement page cursor or limit is outside its bounds"));
        telemetry::Span span{"program_analysis.catalog.pending_bundle_retirements",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "program_analysis"};
        span.attribute("recode.program_analysis.gc.retirement_page_limit", static_cast<std::int64_t>(limit));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT retirement_id,bundle_id,dfg_generation_id,psm_generation_id,publication_order,source_revision,state "
            "FROM program_analysis_bundle_retirement_v1 WHERE state IN ('catalog_detached','psm_snapshot_cleanup',"
            "'psm_snapshot_reclaimed',"
            "'psm_snapshot_shared','psm_snapshot_absent','psm_index_cleanup','psm_index_reclaimed',"
            "'dfg_cleanup') AND retirement_id>? "
            "ORDER BY retirement_id LIMIT ?;",
            std::array<std::string, 2U>{std::to_string(after_retirement_id), std::to_string(limit + 1U)});
        if (!rows)
            return fail(span, "read_retirement_page", rows.error());
        AnalysisBundleRetirementPage page;
        page.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        page.retirements.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            auto retirement = decode_bundle_retirement_row((*rows)[index]);
            if (!retirement)
                return fail(span, "decode_retirement_page_row", retirement.error());
            page.retirements.push_back(std::move(*retirement));
        }
        if (page.has_more && !page.retirements.empty())
            page.next_retirement_id = page.retirements.back().retirement_id;
        span.attribute("recode.program_analysis.gc.retirement_rows",
                       static_cast<std::int64_t>(page.retirements.size()));
        span.attribute("recode.program_analysis.gc.retirement_has_more", page.has_more);
        span.result(page.retirements.empty() ? "empty" : page.has_more ? "page_more" : "page_end");
        return page;
    }

    /// Removes one retired PSM snapshot only while a SQLite write barrier excludes new publishers and readers.
    ///
    /// The callback is invoked while the catalog's `BEGIN IMMEDIATE` transaction is held. It must delete only the
    /// supplied content-addressed snapshot and must not re-enter this catalog. PSM staging, active roots, bundle
    /// references, live pins, and reader grace are all rechecked before the callback. A durable product fence is
    /// committed with the deletion so the same PSM generation cannot be reactivated after its snapshot is gone.
    /// If another PSM generation shares the locator, this retirement is marked `psm_snapshot_shared` and the file is
    /// retained. Repeating a completed phase is idempotent.
    [[nodiscard]] core::Result<AnalysisBundleSnapshotGcStep> reclaim_retired_psm_snapshot(
        std::uint64_t retirement_id,
        const std::function<core::Result<void>(std::string_view)>& erase_snapshot) {
        if (retirement_id == 0U || !valid_sqlite_integer(retirement_id) || !erase_snapshot)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "PSM snapshot cleanup request is invalid"));
        telemetry::Span span{"program_analysis.catalog.reclaim_retired_psm_snapshot",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "program_analysis"};
        span.attribute("recode.program_analysis.gc.retirement_id", static_cast<std::int64_t>(retirement_id));

        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_psm_snapshot_gc", begun.error());
        const auto rows = connection_->query_text_rows(
            "SELECT retirement_id,bundle_id,dfg_generation_id,psm_generation_id,publication_order,source_revision,state "
            "FROM program_analysis_bundle_retirement_v1 WHERE retirement_id=?;",
            std::array<std::string, 1U>{std::to_string(retirement_id)});
        if (!rows || rows->size() != 1U) {
            rollback();
            auto error = rows ? core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                  "Analysis bundle retirement journal row does not exist")
                              : rows.error();
            return fail(span, "read_psm_snapshot_retirement", std::move(error));
        }
        auto retirement = decode_bundle_retirement_row(rows->front());
        if (!retirement) {
            rollback();
            return fail(span, "decode_psm_snapshot_retirement", retirement.error());
        }
        span.attribute("recode.program_analysis.gc.bundle_id", retirement->bundle_id);
        if (retirement->state == "psm_snapshot_reclaimed" || retirement->state == "psm_snapshot_shared" ||
            retirement->state == "psm_snapshot_absent" || retirement->state == "psm_index_cleanup" ||
            retirement->state == "psm_index_reclaimed" || retirement->state == "dfg_cleanup" ||
            retirement->state == "dfg_artifacts_reclaimed" || retirement->state == "dfg_retained_shared" ||
            retirement->state == "dfg_retained_psm_metadata") {
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_idempotent_psm_snapshot_gc", committed.error());
            }
            AnalysisBundleSnapshotGcStep step{retirement->state, false,
                                               retirement->state == "psm_snapshot_shared", true};
            span.attribute("recode.program_analysis.gc.idempotent", true);
            span.result(step.state);
            return step;
        }
        if (retirement->state != "catalog_detached" && retirement->state != "psm_snapshot_cleanup") {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Analysis retirement is not in the PSM snapshot cleanup phase");
            return fail(span, "validate_psm_snapshot_gc_phase", std::move(error));
        }
        if (!retirement->psm_generation_id) {
            const auto advanced = connection_->execute_cached(
                "UPDATE program_analysis_bundle_retirement_v1 SET state='psm_snapshot_absent' "
                "WHERE retirement_id=? AND state='catalog_detached';",
                std::array<std::string, 1U>{std::to_string(retirement_id)});
            if (!advanced || *advanced != 1) {
                rollback();
                auto error = advanced ? core::Error::make(core::DiagnosticCode::conflict,
                                                          "PSM snapshot retirement phase changed concurrently")
                                      : advanced.error();
                return fail(span, "mark_missing_psm_snapshot", std::move(error));
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_missing_psm_snapshot", committed.error());
            }
            span.attribute("recode.program_analysis.gc.snapshot_removed", false);
            span.result("psm_snapshot_absent");
            return AnalysisBundleSnapshotGcStep{"psm_snapshot_absent", false, false, true};
        }

        const auto now = current_unix_time_ms();
        if (!now) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Unable to evaluate analysis reader-pin expiry for snapshot cleanup");
            return fail(span, "read_psm_snapshot_gc_time", std::move(error));
        }
        const auto grace_cutoff = std::max<std::int64_t>(
            0, *now - analysis_bundle_reader_gc_grace.count());
        const auto staging = connection_->query_text_rows(
            "SELECT EXISTS(SELECT 1 FROM program_analysis_dfg_generation_v1 WHERE state='staging'),"
            "EXISTS(SELECT 1 FROM program_analysis_psm_staging_v1 WHERE state='staging');");
        if (!staging || staging->size() != 1U || staging->front().size() != 2U) {
            rollback();
            auto error = staging ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Analysis staging status query returned an invalid shape")
                                 : staging.error();
            return fail(span, "check_psm_snapshot_gc_staging", std::move(error));
        }
        if (staging->front()[0] != "0" || staging->front()[1] != "0") {
            rollback();
            span.attribute("recode.program_analysis.gc.deferred_by_staging", true);
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Cannot reclaim a PSM snapshot while analysis staging is active");
            return fail(span, "defer_psm_snapshot_gc_for_staging", std::move(error));
        }
        const auto protection = connection_->query_text_rows(
            "SELECT EXISTS(SELECT 1 FROM program_analysis_active_bundle_v1 WHERE singleton=1 AND bundle_id=?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_pin_v1 WHERE bundle_id=? AND expires_at_unix_ms>?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_grace_v1 "
            "WHERE bundle_id=? AND last_expiry_at_unix_ms>?),"
            "EXISTS(SELECT 1 FROM program_analysis_active_dfg_v1 WHERE singleton=1 AND generation_id=?),"
            "EXISTS(SELECT 1 FROM program_analysis_active_psm_v1 WHERE singleton=1 AND psm_generation_id=?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_v1 WHERE psm_generation_id=?);",
            std::array<std::string, 8U>{retirement->bundle_id, retirement->bundle_id, std::to_string(*now),
                                        retirement->bundle_id, std::to_string(grace_cutoff),
                                        retirement->dfg_generation_id, *retirement->psm_generation_id,
                                        *retirement->psm_generation_id});
        if (!protection || protection->size() != 1U || protection->front().size() != 6U ||
            std::ranges::any_of(protection->front(), [](const auto& value) { return value != "0" && value != "1"; })) {
            rollback();
            auto error = protection ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                        "PSM snapshot reachability query returned an invalid shape")
                                    : protection.error();
            return fail(span, "check_psm_snapshot_gc_roots", std::move(error));
        }
        const bool protected_by_reader = protection->front()[0] == "1" || protection->front()[1] == "1" ||
                                         protection->front()[2] == "1";
        const bool product_is_active = protection->front()[3] == "1" || protection->front()[4] == "1";
        if (protected_by_reader || product_is_active) {
            rollback();
            span.attribute("recode.program_analysis.gc.deferred_by_reader", protected_by_reader);
            span.attribute("recode.program_analysis.gc.product_is_active", product_is_active);
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Retired PSM snapshot still has an active or reader-protected root");
            return fail(span, "defer_psm_snapshot_gc_for_roots", std::move(error));
        }
        if (protection->front()[5] == "1") {
            const auto shared = connection_->execute_cached(
                "UPDATE program_analysis_bundle_retirement_v1 SET state='psm_snapshot_shared' "
                "WHERE retirement_id=? AND state IN ('catalog_detached','psm_snapshot_cleanup');",
                std::array<std::string, 1U>{std::to_string(retirement_id)});
            if (!shared || *shared != 1) {
                rollback();
                auto error = shared ? core::Error::make(core::DiagnosticCode::conflict,
                                                        "Shared PSM snapshot phase changed concurrently")
                                    : shared.error();
                return fail(span, "mark_shared_psm_snapshot", std::move(error));
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_shared_psm_snapshot", committed.error());
            }
            span.attribute("recode.program_analysis.gc.snapshot_shared", true);
            span.attribute("recode.program_analysis.gc.snapshot_removed", false);
            span.result("psm_snapshot_shared");
            return AnalysisBundleSnapshotGcStep{"psm_snapshot_shared", false, true, true};
        }

        const auto snapshot_rows = connection_->query_text_rows(
            "SELECT snapshot_locator FROM program_analysis_psm_generation_v1 WHERE generation_id=?;",
            std::array<std::string, 1U>{*retirement->psm_generation_id});
        if (!snapshot_rows || snapshot_rows->size() != 1U || snapshot_rows->front().size() != 1U ||
            !valid_psm_snapshot_locator(snapshot_rows->front()[0])) {
            rollback();
            auto error = snapshot_rows ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                           "Retired PSM generation has no valid snapshot locator")
                                       : snapshot_rows.error();
            return fail(span, "read_retired_psm_snapshot_locator", std::move(error));
        }
        const auto other_locator_owner = connection_->query_text_rows(
            "SELECT 1 FROM program_analysis_psm_generation_v1 WHERE snapshot_locator=? AND generation_id<>? LIMIT 1;",
            std::array<std::string, 2U>{snapshot_rows->front()[0], *retirement->psm_generation_id});
        if (!other_locator_owner) {
            rollback();
            return fail(span, "check_shared_snapshot_locator", other_locator_owner.error());
        }
        if (!other_locator_owner->empty()) {
            const auto shared = connection_->execute_cached(
                "UPDATE program_analysis_bundle_retirement_v1 SET state='psm_snapshot_shared' "
                "WHERE retirement_id=? AND state IN ('catalog_detached','psm_snapshot_cleanup');",
                std::array<std::string, 1U>{std::to_string(retirement_id)});
            if (!shared || *shared != 1) {
                rollback();
                auto error = shared ? core::Error::make(core::DiagnosticCode::conflict,
                                                        "Shared PSM snapshot phase changed concurrently")
                                    : shared.error();
                return fail(span, "mark_deduplicated_psm_snapshot", std::move(error));
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_deduplicated_psm_snapshot", committed.error());
            }
            span.attribute("recode.program_analysis.gc.snapshot_shared", true);
            span.attribute("recode.program_analysis.gc.snapshot_removed", false);
            span.result("psm_snapshot_shared");
            return AnalysisBundleSnapshotGcStep{"psm_snapshot_shared", false, true, true};
        }

        const auto fence_owner = connection_->query_text_rows(
            "SELECT retirement_id FROM program_analysis_product_retirement_fence_v1 "
            "WHERE product_kind='psm' AND product_id=?;",
            std::array<std::string, 1U>{*retirement->psm_generation_id});
        if (!fence_owner) {
            rollback();
            return fail(span, "read_retired_psm_generation_fence", fence_owner.error());
        }
        if (retirement->state == "catalog_detached") {
            const auto fenced = connection_->execute_cached(
                "INSERT INTO program_analysis_product_retirement_fence_v1(product_kind,product_id,retirement_id,"
                "created_at_unix_ms) VALUES('psm',?,?,?) ON CONFLICT(product_kind,product_id) DO NOTHING;",
                std::array<std::string, 3U>{*retirement->psm_generation_id, std::to_string(retirement_id),
                                            std::to_string(*now)});
            if (!fenced) {
                rollback();
                return fail(span, "fence_retired_psm_generation", fenced.error());
            }
            const auto durable_fence_owner = connection_->query_text_rows(
                "SELECT retirement_id FROM program_analysis_product_retirement_fence_v1 "
                "WHERE product_kind='psm' AND product_id=?;",
                std::array<std::string, 1U>{*retirement->psm_generation_id});
            if (!durable_fence_owner || durable_fence_owner->size() != 1U ||
                durable_fence_owner->front().size() != 1U ||
                durable_fence_owner->front()[0] != std::to_string(retirement_id)) {
                rollback();
                auto error = durable_fence_owner
                                 ? core::Error::make(core::DiagnosticCode::conflict,
                                                     "Retired PSM generation has a conflicting cleanup fence")
                                 : durable_fence_owner.error();
                return fail(span, "validate_durable_psm_generation_fence", std::move(error));
            }
            const auto phase = connection_->execute_cached(
                "UPDATE program_analysis_bundle_retirement_v1 SET state='psm_snapshot_cleanup' "
                "WHERE retirement_id=? AND state='catalog_detached';",
                std::array<std::string, 1U>{std::to_string(retirement_id)});
            if (!phase || *phase != 1) {
                rollback();
                auto error = phase ? core::Error::make(core::DiagnosticCode::conflict,
                                                       "PSM snapshot cleanup fence phase changed concurrently")
                                   : phase.error();
                return fail(span, "advance_psm_snapshot_cleanup_fence", std::move(error));
            }
            const auto committed = connection_->execute("COMMIT;");
            if (!committed) {
                rollback();
                return fail(span, "commit_psm_snapshot_cleanup_fence", committed.error());
            }
            span.attribute("recode.program_analysis.gc.snapshot_fence_durable", true);
            span.attribute("recode.program_analysis.gc.snapshot_removed", false);
            span.result("psm_snapshot_cleanup_fenced");
            return AnalysisBundleSnapshotGcStep{"psm_snapshot_cleanup", false, false, false};
        }
        if (fence_owner->size() != 1U || fence_owner->front().size() != 1U ||
            fence_owner->front()[0] != std::to_string(retirement_id)) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Retired PSM generation has no matching durable cleanup fence");
            return fail(span, "validate_retired_psm_generation_fence", std::move(error));
        }
        const auto erased = erase_snapshot(snapshot_rows->front()[0]);
        if (!erased) {
            rollback();
            return fail(span, "erase_unreachable_psm_snapshot", erased.error());
        }
        const auto advanced = connection_->execute_cached(
            "UPDATE program_analysis_bundle_retirement_v1 SET state='psm_snapshot_reclaimed' "
            "WHERE retirement_id=? AND state='psm_snapshot_cleanup';",
            std::array<std::string, 1U>{std::to_string(retirement_id)});
        if (!advanced || *advanced != 1) {
            rollback();
            auto error = advanced ? core::Error::make(core::DiagnosticCode::conflict,
                                                      "PSM snapshot retirement phase changed during cleanup")
                                  : advanced.error();
            return fail(span, "advance_psm_snapshot_gc_phase", std::move(error));
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_psm_snapshot_gc", committed.error());
        }
        span.attribute("recode.program_analysis.gc.snapshot_removed", true);
        span.attribute("recode.program_analysis.gc.snapshot_shared", false);
        span.attribute("recode.program_analysis.gc.payloads_deleted", true);
        span.result("psm_snapshot_reclaimed");
        telemetry::log(telemetry::Severity::info, "program_analysis",
                       "Reclaimed an unshared PSM snapshot from a retired bundle",
                       std::array{telemetry::Field{"recode.program_analysis.gc.retirement_id",
                                                   static_cast<std::int64_t>(retirement_id)}});
        return AnalysisBundleSnapshotGcStep{"psm_snapshot_reclaimed", true, false, true};
    }

    /// Removes one quota-indexed PSM snapshot only when no catalog generation or writer can still publish it.
    /// @param locator Exact content-addressed snapshot locator selected from a bounded snapshot-store page.
    /// @param erase_snapshot Store-owned idempotent erasure callback; it runs while SQLite serializes publishers.
    /// @return A terminal reachable/reclaimed result for this single locator.
    [[nodiscard]] core::Result<AnalysisBundleSnapshotGcStep> reclaim_unreferenced_psm_snapshot(
        std::string_view locator,
        const std::function<core::Result<void>(std::string_view)>& erase_snapshot) {
        if (!valid_psm_snapshot_locator(locator) || !erase_snapshot)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "PSM orphan cleanup request is invalid"));
        telemetry::Span span{"program_analysis.catalog.reclaim_unreferenced_psm_snapshot",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "program_analysis"};
        span.attribute("recode.program_analysis.gc.snapshot_locator", std::string{locator});
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_psm_orphan_gc", begun.error());
        const auto staging = connection_->query_text_rows(
            "SELECT EXISTS(SELECT 1 FROM program_analysis_dfg_generation_v1 WHERE state='staging'),"
            "EXISTS(SELECT 1 FROM program_analysis_psm_staging_v1 WHERE state='staging');");
        if (!staging || staging->size() != 1U || staging->front().size() != 2U) {
            rollback();
            auto error = staging ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "PSM orphan staging query returned an invalid shape")
                                 : staging.error();
            return fail(span, "check_psm_orphan_staging", std::move(error));
        }
        if (staging->front()[0] != "0" || staging->front()[1] != "0") {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "PSM orphan sweep waits for all analysis writers to leave staging");
            span.attribute("recode.program_analysis.gc.deferred_by_staging", true);
            return fail(span, "defer_psm_orphan_gc_for_staging", std::move(error));
        }
        const auto owners = connection_->query_text_rows(
            "SELECT EXISTS(SELECT 1 FROM program_analysis_psm_generation_v1 WHERE snapshot_locator=?);",
            std::array<std::string, 1U>{std::string{locator}});
        if (!owners || owners->size() != 1U || owners->front().size() != 1U ||
            (owners->front()[0] != "0" && owners->front()[0] != "1")) {
            rollback();
            auto error = owners ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                    "PSM orphan reachability query returned an invalid shape")
                                : owners.error();
            return fail(span, "check_psm_orphan_roots", std::move(error));
        }
        if (owners->front()[0] == "1") {
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_reachable_psm_snapshot", committed.error());
            }
            span.attribute("recode.program_analysis.gc.snapshot_removed", false);
            span.attribute("recode.program_analysis.gc.snapshot_reachable", true);
            span.result("psm_snapshot_reachable");
            return AnalysisBundleSnapshotGcStep{"psm_snapshot_reachable", false, true, true};
        }

        const auto erased = erase_snapshot(locator);
        if (!erased) {
            rollback();
            return fail(span, "erase_unreferenced_psm_snapshot", erased.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_psm_orphan_gc", committed.error());
        }
        span.attribute("recode.program_analysis.gc.snapshot_removed", true);
        span.attribute("recode.program_analysis.gc.snapshot_reachable", false);
        span.result("psm_snapshot_orphan_reclaimed");
        telemetry::log(telemetry::Severity::info, "program_analysis",
                       "Reclaimed an unreferenced immutable PSM snapshot",
                       std::array{telemetry::Field{"recode.program_analysis.gc.snapshot_locator",
                                                   std::string{locator}}});
        return AnalysisBundleSnapshotGcStep{"psm_snapshot_orphan_reclaimed", true, false, true};
    }

    /// Removes at most one indexed batch of normalized PSM rows from a detached generation.
    ///
    /// The snapshot phase must have completed first. This operation installs and validates a durable product fence,
    /// then rechecks active/staging/bundle/reader roots under `BEGIN IMMEDIATE`. Every table is deleted through its
    /// generation-prefixed primary key, in batches of at most 4,096 rows; there is no generation-wide materialization.
    /// The PSM generation manifest and journal terminal state are committed together after the final table is empty.
    [[nodiscard]] core::Result<AnalysisBundlePsmIndexGcStep> reclaim_retired_psm_index_step(
        std::uint64_t retirement_id) {
        if (retirement_id == 0U || !valid_sqlite_integer(retirement_id))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "PSM index cleanup retirement ID is invalid"));
        telemetry::Span span{"program_analysis.catalog.reclaim_retired_psm_index_step",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "program_analysis"};
        span.attribute("recode.program_analysis.gc.retirement_id", static_cast<std::int64_t>(retirement_id));
        // A few thousand indexed rows keeps cleanup amortized without making one queue step corpus-sized.
        constexpr std::int64_t row_batch_limit = 4096;
        constexpr std::array<std::pair<std::string_view, std::string_view>, 20U> generation_tables{{
            {"program_analysis_psm_field_anchor_v2", "anchor_kind,stable_anchor,group_id,field_index"},
            {"program_analysis_psm_field_v2", "group_id,field_index"},
            {"program_analysis_psm_function_identity_v1", "function_index"},
            {"program_analysis_psm_node_view_v3", "function_key,node_kind,local_id,group_id"},
            {"program_analysis_psm_dispatch_v1", "function_key,callsite_anchor"},
            {"program_analysis_psm_semantic_proof_v1", "relation_index,proof_index"},
            {"program_analysis_psm_semantic_relation_v2", "relation_index"},
            {"program_analysis_psm_group_relation_v1", "group_id,related_group_id"},
            {"program_analysis_psm_function_group_v1", "function_key,group_id"},
            {"program_analysis_psm_frontier_v1", "frontier_index"},
            {"program_analysis_psm_tag_assignment_v1", "assignment_index"},
            {"program_analysis_psm_context_v1", "context_id"},
            {"program_analysis_psm_field_anchor_state_v2", "psm_generation_id"},
            {"program_analysis_psm_node_view_state_v3", "psm_generation_id"},
            {"program_analysis_psm_context_state_v1", "psm_generation_id"},
            {"program_analysis_psm_frontier_state_v1", "psm_generation_id"},
            {"program_analysis_psm_tag_assignment_state_v1", "psm_generation_id"},
            {"program_analysis_psm_semantic_relation_state_v2", "psm_generation_id"},
            {"program_analysis_psm_group_v1", "group_id"},
            {"program_analysis_psm_query_index_v1", "psm_generation_id"},
        }};

        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_psm_index_gc", begun.error());
        const auto rows = connection_->query_text_rows(
            "SELECT retirement_id,bundle_id,dfg_generation_id,psm_generation_id,publication_order,source_revision,state "
            "FROM program_analysis_bundle_retirement_v1 WHERE retirement_id=?;",
            std::array<std::string, 1U>{std::to_string(retirement_id)});
        if (!rows || rows->size() != 1U) {
            rollback();
            auto error = rows ? core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                  "PSM index cleanup retirement row is absent") : rows.error();
            return fail(span, "read_psm_index_retirement", std::move(error));
        }
        auto retirement = decode_bundle_retirement_row(rows->front());
        if (!retirement) {
            rollback();
            return fail(span, "decode_psm_index_retirement", retirement.error());
        }
        span.attribute("recode.program_analysis.gc.psm_generation_present", retirement->psm_generation_id.has_value());
        if (retirement->state == "psm_index_reclaimed") {
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_idempotent_psm_index_gc", committed.error());
            }
            span.attribute("recode.program_analysis.gc.idempotent", true);
            span.result("psm_index_reclaimed");
            return AnalysisBundlePsmIndexGcStep{"psm_index_reclaimed", 0U, true};
        }
        const bool snapshot_phase_complete = retirement->state == "psm_snapshot_reclaimed" ||
                                             retirement->state == "psm_snapshot_shared" ||
                                             retirement->state == "psm_snapshot_absent" ||
                                             retirement->state == "psm_index_cleanup";
        if (!snapshot_phase_complete) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "PSM index cleanup cannot start before snapshot disposition");
            return fail(span, "validate_psm_index_gc_phase", std::move(error));
        }

        const auto now = current_unix_time_ms();
        if (!now) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Unable to evaluate PSM index reader-grace protection");
            return fail(span, "read_psm_index_gc_time", std::move(error));
        }
        const auto grace_cutoff = std::max<std::int64_t>(
            0, *now - analysis_bundle_reader_gc_grace.count());
        const auto roots = connection_->query_text_rows(
            "SELECT EXISTS(SELECT 1 FROM program_analysis_dfg_generation_v1 WHERE state='staging'),"
            "EXISTS(SELECT 1 FROM program_analysis_psm_staging_v1 WHERE state='staging'),"
            "EXISTS(SELECT 1 FROM program_analysis_active_bundle_v1 WHERE singleton=1 AND bundle_id=?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_pin_v1 WHERE bundle_id=? AND expires_at_unix_ms>?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_grace_v1 "
            "WHERE bundle_id=? AND last_expiry_at_unix_ms>?),"
            "EXISTS(SELECT 1 FROM program_analysis_active_psm_v1 WHERE singleton=1 AND ?<>'' "
            "AND psm_generation_id=?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_v1 WHERE ?<>'' AND psm_generation_id=?);",
            std::array<std::string, 9U>{retirement->bundle_id, retirement->bundle_id, std::to_string(*now),
                                        retirement->bundle_id, std::to_string(grace_cutoff),
                                        retirement->psm_generation_id.value_or(""),
                                        retirement->psm_generation_id.value_or(""),
                                        retirement->psm_generation_id.value_or(""),
                                        retirement->psm_generation_id.value_or("")});
        if (!roots || roots->size() != 1U || roots->front().size() != 7U) {
            rollback();
            auto error = roots ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                   "PSM index reachability query returned an invalid shape")
                               : roots.error();
            return fail(span, "check_psm_index_gc_roots", std::move(error));
        }
        if (roots->front()[0] != "0" || roots->front()[1] != "0") {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Cannot reclaim PSM index rows while an analysis writer is staging");
            return fail(span, "defer_psm_index_gc_for_staging", std::move(error));
        }
        const bool protected_by_reader = roots->front()[2] == "1" || roots->front()[3] == "1" ||
                                         roots->front()[4] == "1";
        const bool active_product = roots->front()[5] == "1";
        const bool shared_product = roots->front()[6] == "1";
        if (protected_by_reader || active_product || shared_product) {
            rollback();
            span.attribute("recode.program_analysis.gc.deferred_by_reader", protected_by_reader);
            span.attribute("recode.program_analysis.gc.product_is_active", active_product);
            span.attribute("recode.program_analysis.gc.psm_generation_shared", shared_product);
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Retired PSM index still has an active, shared, or reader-protected root");
            return fail(span, "defer_psm_index_gc_for_roots", std::move(error));
        }

        if (retirement->psm_generation_id) {
            const auto manifest = connection_->query_text_rows(
                "SELECT dfg_generation_id FROM program_analysis_psm_generation_v1 WHERE generation_id=?;",
                std::array<std::string, 1U>{*retirement->psm_generation_id});
            if (!manifest) {
                rollback();
                return fail(span, "read_psm_index_generation_manifest", manifest.error());
            }
            if (!manifest->empty() &&
                (manifest->size() != 1U || manifest->front().size() != 1U ||
                 manifest->front()[0] != retirement->dfg_generation_id)) {
                rollback();
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Retired PSM generation points at a different DFG generation");
                return fail(span, "validate_psm_index_generation_manifest", std::move(error));
            }
            const auto fence = connection_->execute_cached(
                "INSERT INTO program_analysis_product_retirement_fence_v1(product_kind,product_id,retirement_id,"
                "created_at_unix_ms) VALUES('psm',?,?,?) ON CONFLICT(product_kind,product_id) DO NOTHING;",
                std::array<std::string, 3U>{*retirement->psm_generation_id, std::to_string(retirement_id),
                                            std::to_string(*now)});
            if (!fence) {
                rollback();
                return fail(span, "fence_retired_psm_index", fence.error());
            }
            const auto fence_owner = connection_->query_text_rows(
                "SELECT retirement_id FROM program_analysis_product_retirement_fence_v1 "
                "WHERE product_kind='psm' AND product_id=?;",
                std::array<std::string, 1U>{*retirement->psm_generation_id});
            if (!fence_owner || fence_owner->size() != 1U || fence_owner->front().size() != 1U ||
                fence_owner->front()[0] != std::to_string(retirement_id)) {
                rollback();
                auto error = fence_owner ? core::Error::make(
                                               core::DiagnosticCode::conflict,
                                               "Retired PSM index has a conflicting cleanup fence")
                                         : fence_owner.error();
                return fail(span, "validate_retired_psm_index_fence", std::move(error));
            }
        }

        for (const auto& [table, keys] : generation_tables) {
            const std::string sql = "DELETE FROM " + std::string{table} + " WHERE psm_generation_id=? AND (" +
                                    std::string{keys} + ") IN (SELECT " + std::string{keys} + " FROM " +
                                    std::string{table} + " WHERE psm_generation_id=? LIMIT " +
                                    std::to_string(row_batch_limit) + ");";
            const auto removed = connection_->execute_cached(
                sql, std::array<std::string, 2U>{retirement->psm_generation_id.value_or(""),
                                                 retirement->psm_generation_id.value_or("")});
            if (!removed) {
                rollback();
                return fail(span, "delete_psm_index_batch", removed.error());
            }
            if (*removed > row_batch_limit) {
                rollback();
                auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                               "PSM index cleanup exceeded its fixed row batch bound");
                return fail(span, "validate_psm_index_batch_bound", std::move(error));
            }
            if (*removed != 0) {
                const auto phase = connection_->execute_cached(
                    "UPDATE program_analysis_bundle_retirement_v1 SET state='psm_index_cleanup' "
                    "WHERE retirement_id=?;",
                    std::array<std::string, 1U>{std::to_string(retirement_id)});
                if (!phase || *phase != 1) {
                    rollback();
                    auto error = phase ? core::Error::make(core::DiagnosticCode::conflict,
                                                           "PSM index cleanup journal row changed during deletion")
                                       : phase.error();
                    return fail(span, "persist_psm_index_cleanup_progress", std::move(error));
                }
                if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                    rollback();
                    return fail(span, "commit_psm_index_batch", committed.error());
                }
                span.attribute("recode.program_analysis.gc.psm_rows_removed", *removed);
                span.attribute("recode.program_analysis.gc.psm_rows_per_step_limit", row_batch_limit);
                span.result("psm_index_batch_removed");
                return AnalysisBundlePsmIndexGcStep{"psm_index_cleanup",
                                                    static_cast<std::uint32_t>(*removed), false};
            }
        }

        if (retirement->psm_generation_id) {
            const auto removed_generation = connection_->execute_cached(
                "DELETE FROM program_analysis_psm_generation_v1 WHERE generation_id=?;",
                std::array<std::string, 1U>{*retirement->psm_generation_id});
            if (!removed_generation) {
                rollback();
                return fail(span, "delete_psm_generation_manifest", removed_generation.error());
            }
            if (*removed_generation > 1) {
                rollback();
                auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                               "PSM generation cleanup removed more than one manifest");
                return fail(span, "validate_psm_manifest_removal_count", std::move(error));
            }
        }
        const auto phase = connection_->execute_cached(
            "UPDATE program_analysis_bundle_retirement_v1 SET state='psm_index_reclaimed' WHERE retirement_id=?;",
            std::array<std::string, 1U>{std::to_string(retirement_id)});
        if (!phase || *phase != 1) {
            rollback();
            auto error = phase ? core::Error::make(core::DiagnosticCode::conflict,
                                                   "PSM index cleanup journal row changed before completion")
                               : phase.error();
            return fail(span, "complete_psm_index_cleanup", std::move(error));
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_psm_index_cleanup", committed.error());
        }
        span.attribute("recode.program_analysis.gc.psm_rows_removed", static_cast<std::int64_t>(0));
        span.attribute("recode.program_analysis.gc.psm_generation_removed", retirement->psm_generation_id.has_value());
        span.result("psm_index_reclaimed");
        telemetry::log(telemetry::Severity::info, "program_analysis",
                       "Removed normalized PSM index rows from a retired generation",
                       std::array{telemetry::Field{"recode.program_analysis.gc.retirement_id",
                                                   static_cast<std::int64_t>(retirement_id)}});
        return AnalysisBundlePsmIndexGcStep{"psm_index_reclaimed", 0U, true};
    }

    /// Reclaims one DFG page/body reference, or advances one bounded metadata phase for a retired DFG-only product.
    ///
    /// The callback receives only the two analysis-owned namespaces and runs while `BEGIN IMMEDIATE` prevents a new
    /// generation writer from acquiring its staging fence. Shared content-addressed objects are retained. This
    /// PSM-paired DFG products remain protected until the bounded normalized-index cleanup phase has completed.
    [[nodiscard]] core::Result<AnalysisBundleDfgGcStep> reclaim_retired_dfg_artifact_step(
        std::uint64_t retirement_id,
        const std::function<core::Result<bool>(std::string_view, std::string_view, std::uint64_t)>& erase_object) {
        if (retirement_id == 0U || !valid_sqlite_integer(retirement_id) || !erase_object)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "DFG artifact cleanup request is invalid"));
        telemetry::Span span{"program_analysis.catalog.reclaim_retired_dfg_artifact_step",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "program_analysis"};
        span.attribute("recode.program_analysis.gc.retirement_id", static_cast<std::int64_t>(retirement_id));
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_dfg_artifact_gc", begun.error());
        const auto rows = connection_->query_text_rows(
            "SELECT retirement_id,bundle_id,dfg_generation_id,psm_generation_id,publication_order,source_revision,state "
            "FROM program_analysis_bundle_retirement_v1 WHERE retirement_id=?;",
            std::array<std::string, 1U>{std::to_string(retirement_id)});
        if (!rows || rows->size() != 1U) {
            rollback();
            return fail(span, "read_dfg_artifact_retirement", rows ? core::Error::make(
                core::DiagnosticCode::resource_unavailable, "DFG artifact retirement row is absent") : rows.error());
        }
        auto retirement = decode_bundle_retirement_row(rows->front());
        if (!retirement) {
            rollback();
            return fail(span, "decode_dfg_artifact_retirement", retirement.error());
        }
        span.attribute("recode.program_analysis.gc.dfg_generation_id", retirement->dfg_generation_id);
        const auto finish = [&](std::string_view state, bool object_removed = false,
                                bool object_shared = false) -> core::Result<AnalysisBundleDfgGcStep> {
            if (const auto updated = connection_->execute_cached(
                    "UPDATE program_analysis_bundle_retirement_v1 SET state=? WHERE retirement_id=?;",
                    std::array<std::string, 2U>{std::string{state}, std::to_string(retirement_id)});
                !updated || *updated != 1) {
                rollback();
                auto error = updated ? core::Error::make(core::DiagnosticCode::conflict,
                                                          "DFG artifact retirement state changed concurrently")
                                     : updated.error();
                return fail(span, "advance_dfg_artifact_phase", std::move(error));
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_dfg_artifact_phase", committed.error());
            }
            span.attribute("recode.program_analysis.gc.object_removed", object_removed);
            span.attribute("recode.program_analysis.gc.object_shared", object_shared);
            span.result(state);
            return AnalysisBundleDfgGcStep{std::string{state}, object_removed, object_shared,
                                           state != "dfg_cleanup"};
        };

        if (retirement->state == "dfg_artifacts_reclaimed" || retirement->state == "dfg_retained_shared" ||
            retirement->state == "dfg_retained_psm_metadata") {
            rollback();
            span.result(retirement->state);
            return AnalysisBundleDfgGcStep{retirement->state, false,
                                           retirement->state == "dfg_retained_shared", true};
        }
        const bool psm_phase_complete = retirement->state == "psm_snapshot_reclaimed" ||
                                        retirement->state == "psm_snapshot_shared" ||
                                        retirement->state == "psm_snapshot_absent" ||
                                        retirement->state == "psm_index_reclaimed";
        if (psm_phase_complete) {
            if (retirement->psm_generation_id && retirement->state != "psm_index_reclaimed") {
                // PSM's normalized SQLite rows still contain generation-qualified provenance. Keep the paired DFG
                // until a separate bounded PSM-index cleanup phase can retire those rows consistently.
                return finish("dfg_retained_psm_metadata");
            }
            retirement->state = "dfg_cleanup";
        } else if (retirement->state != "dfg_cleanup") {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "DFG artifact cleanup cannot start before PSM snapshot disposition");
            return fail(span, "validate_dfg_artifact_gc_phase", std::move(error));
        }

        const auto now = current_unix_time_ms();
        if (!now) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Unable to evaluate DFG artifact reader-grace protection");
            return fail(span, "read_dfg_artifact_gc_time", std::move(error));
        }
        const auto grace_cutoff = std::max<std::int64_t>(0, *now - analysis_bundle_reader_gc_grace.count());
        const auto roots = connection_->query_text_rows(
            "SELECT EXISTS(SELECT 1 FROM program_analysis_dfg_generation_v1 WHERE state='staging'),"
            "EXISTS(SELECT 1 FROM program_analysis_psm_staging_v1 WHERE state='staging'),"
            "EXISTS(SELECT 1 FROM program_analysis_active_dfg_v1 WHERE singleton=1 AND generation_id=?),"
            "EXISTS(SELECT 1 FROM program_analysis_active_psm_v1 AS a JOIN "
            "program_analysis_psm_generation_v1 AS p ON p.generation_id=a.psm_generation_id "
            "WHERE a.singleton=1 AND p.dfg_generation_id=?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_v1 WHERE dfg_generation_id=?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_pin_v1 WHERE bundle_id=? AND expires_at_unix_ms>?),"
            "EXISTS(SELECT 1 FROM program_analysis_bundle_reader_grace_v1 "
            "WHERE bundle_id=? AND last_expiry_at_unix_ms>?);",
            std::array<std::string, 7U>{retirement->dfg_generation_id, retirement->dfg_generation_id,
                                        retirement->dfg_generation_id, retirement->bundle_id,
                                        std::to_string(*now), retirement->bundle_id,
                                        std::to_string(grace_cutoff)});
        if (!roots || roots->size() != 1U || roots->front().size() != 7U) {
            rollback();
            auto error = roots ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                   "DFG artifact protection query returned an invalid shape")
                               : roots.error();
            return fail(span, "check_dfg_artifact_gc_roots", std::move(error));
        }
        if (roots->front()[0] != "0" || roots->front()[1] != "0") {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Cannot reclaim DFG artifacts while an analysis writer is staging");
            return fail(span, "defer_dfg_artifact_gc_for_staging", std::move(error));
        }
        const bool active_product = roots->front()[2] == "1" || roots->front()[3] == "1";
        const bool reader_protected = roots->front()[5] == "1" || roots->front()[6] == "1";
        if (active_product || reader_protected) {
            rollback();
            span.attribute("recode.program_analysis.gc.product_is_active", active_product);
            span.attribute("recode.program_analysis.gc.deferred_by_reader", reader_protected);
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Retired DFG artifacts still have an active or reader-protected root");
            return fail(span, "defer_dfg_artifact_gc_for_roots", std::move(error));
        }
        if (roots->front()[4] != "0")
            return finish("dfg_retained_shared", false, true);
        const auto other_psm_generation = connection_->query_text_rows(
            "SELECT 1 FROM program_analysis_psm_generation_v1 WHERE dfg_generation_id=? LIMIT 1;",
            std::array<std::string, 1U>{retirement->dfg_generation_id});
        if (!other_psm_generation) {
            rollback();
            return fail(span, "check_dfg_psm_metadata_root", other_psm_generation.error());
        }
        if (!other_psm_generation->empty())
            return finish("dfg_retained_psm_metadata");

        // Commit the product fence before touching any body or page object. A separate durable phase ensures that a
        // crash after file deletion cannot roll back the only barrier that prevents generation reactivation.
        const auto fence_owner = connection_->query_text_rows(
            "SELECT retirement_id FROM program_analysis_product_retirement_fence_v1 "
            "WHERE product_kind='dfg' AND product_id=?;",
            std::array<std::string, 1U>{retirement->dfg_generation_id});
        if (!fence_owner) {
            rollback();
            return fail(span, "read_retired_dfg_product_fence", fence_owner.error());
        }
        if (psm_phase_complete || fence_owner->empty()) {
            const auto fence = connection_->execute_cached(
                "INSERT INTO program_analysis_product_retirement_fence_v1(product_kind,product_id,retirement_id,"
                "created_at_unix_ms) VALUES('dfg',?,?,?) ON CONFLICT(product_kind,product_id) DO NOTHING;",
                std::array<std::string, 3U>{retirement->dfg_generation_id, std::to_string(retirement_id),
                                            std::to_string(*now)});
            if (!fence) {
                rollback();
                return fail(span, "fence_retired_dfg_product", fence.error());
            }
            const auto durable_fence_owner = connection_->query_text_rows(
                "SELECT retirement_id FROM program_analysis_product_retirement_fence_v1 "
                "WHERE product_kind='dfg' AND product_id=?;",
                std::array<std::string, 1U>{retirement->dfg_generation_id});
            if (!durable_fence_owner || durable_fence_owner->size() != 1U ||
                durable_fence_owner->front().size() != 1U ||
                durable_fence_owner->front()[0] != std::to_string(retirement_id)) {
                rollback();
                auto error = durable_fence_owner
                                 ? core::Error::make(core::DiagnosticCode::conflict,
                                                     "Retired DFG generation has a conflicting cleanup fence")
                                 : durable_fence_owner.error();
                return fail(span, "validate_durable_dfg_product_fence", std::move(error));
            }
            const auto phase = connection_->execute_cached(
                "UPDATE program_analysis_bundle_retirement_v1 SET state='dfg_cleanup' WHERE retirement_id=?;",
                std::array<std::string, 1U>{std::to_string(retirement_id)});
            if (!phase || *phase != 1) {
                rollback();
                auto error = phase ? core::Error::make(core::DiagnosticCode::conflict,
                                                       "DFG cleanup phase did not advance")
                                   : phase.error();
                return fail(span, "begin_dfg_artifact_cleanup", std::move(error));
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_dfg_artifact_cleanup_fence", committed.error());
            }
            span.attribute("recode.program_analysis.gc.dfg_fence_durable", true);
            span.result("dfg_cleanup_fenced");
            return AnalysisBundleDfgGcStep{"dfg_cleanup", false, false, false};
        }
        if (fence_owner->size() != 1U || fence_owner->front().size() != 1U ||
            fence_owner->front()[0] != std::to_string(retirement_id)) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Retired DFG generation has no matching durable cleanup fence");
            return fail(span, "validate_durable_dfg_product_fence", std::move(error));
        }

        const auto page = connection_->query_text_rows(
            "SELECT generation_id,function_key,section,graph_revision,page_index,object_id,byte_length "
            "FROM program_analysis_dfg_graph_page_v1 WHERE generation_id=? "
            "ORDER BY function_key,section,graph_revision,page_index LIMIT 1;",
            std::array<std::string, 1U>{retirement->dfg_generation_id});
        if (!page) {
            rollback();
            return fail(span, "read_retired_dfg_page_reference", page.error());
        }
        if (!page->empty()) {
            if (page->front().size() != 7U) {
                rollback();
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Retired DFG graph-page reference is malformed");
                return fail(span, "validate_retired_dfg_page_reference", std::move(error));
            }
            const auto object_ref_state = connection_->query_text_rows(
                "SELECT complete FROM program_analysis_dfg_graph_page_object_ref_state_v1 WHERE singleton=1;");
            if (!object_ref_state || object_ref_state->size() != 1U || object_ref_state->front().size() != 1U ||
                (object_ref_state->front()[0] != "0" && object_ref_state->front()[0] != "1")) {
                rollback();
                auto error = object_ref_state
                    ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                        "DFG graph-page object-reference index state is malformed")
                    : object_ref_state.error();
                return fail(span, "read_graph_page_object_reference_index_state", std::move(error));
            }
            const bool object_ref_index_ready = object_ref_state->front()[0] == "1";
            const auto shared = object_ref_index_ready
                ? connection_->query_text_rows(
                    "SELECT 1 FROM program_analysis_dfg_graph_page_object_ref_v1 WHERE object_id=? AND NOT "
                    "(generation_id=? AND function_key=? AND section=? AND graph_revision=? AND page_index=?) "
                    "UNION ALL SELECT 1 FROM program_analysis_dfg_pending_object_v1 AS pending "
                    "JOIN program_analysis_dfg_generation_v1 AS generation "
                    "ON generation.generation_id=pending.generation_id WHERE pending.object_id=? "
                    "AND generation.state='staging' AND generation.writer_fence=pending.writer_fence "
                    "AND generation.writer_owner=pending.writer_owner LIMIT 1;",
                    std::array<std::string, 7U>{(*page)[0][5], (*page)[0][0], (*page)[0][1], (*page)[0][2],
                                                (*page)[0][3], (*page)[0][4], (*page)[0][5]})
                : connection_->query_text_rows(
                    "SELECT 1 FROM program_analysis_dfg_graph_page_v1 WHERE object_id=? AND NOT "
                    "(generation_id=? AND function_key=? AND section=? AND graph_revision=? AND page_index=?) "
                    "UNION ALL SELECT 1 FROM program_analysis_dfg_pending_object_v1 AS pending "
                    "JOIN program_analysis_dfg_generation_v1 AS generation "
                    "ON generation.generation_id=pending.generation_id WHERE pending.object_id=? "
                    "AND generation.state='staging' AND generation.writer_fence=pending.writer_fence "
                    "AND generation.writer_owner=pending.writer_owner LIMIT 1;",
                    std::array<std::string, 7U>{(*page)[0][5], (*page)[0][0], (*page)[0][1], (*page)[0][2],
                                                (*page)[0][3], (*page)[0][4], (*page)[0][5]});
            const auto length = parse_u64((*page)[0][6]);
            if (!shared || !length || *length == 0U) {
                rollback();
                auto error = !shared ? shared.error() : core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Retired DFG page has an invalid object length");
                return fail(span, "check_retired_dfg_page_sharing", std::move(error));
            }
            bool removed_object{};
            const bool shared_object = !shared->empty();
            if (!shared_object) {
                const auto erased = erase_object("global-dfg-graph-page", (*page)[0][5], length.value());
                if (!erased) {
                    rollback();
                    return fail(span, "erase_unshared_dfg_graph_page", erased.error());
                }
                removed_object = *erased;
            }
            const auto removed_object_ref = connection_->execute_cached(
                "DELETE FROM program_analysis_dfg_graph_page_object_ref_v1 WHERE object_id=? AND generation_id=? "
                "AND function_key=? AND section=? AND graph_revision=? AND page_index=?;",
                std::array<std::string, 6U>{(*page)[0][5], (*page)[0][0], (*page)[0][1], (*page)[0][2],
                                            (*page)[0][3], (*page)[0][4]});
            if (!removed_object_ref ||
                (object_ref_index_ready && *removed_object_ref != 1)) {
                rollback();
                auto error = removed_object_ref
                    ? core::Error::make(core::DiagnosticCode::conflict,
                                        "Retired DFG page is missing its sealed object-reference posting")
                    : removed_object_ref.error();
                return fail(span, "remove_retired_dfg_page_object_posting", std::move(error));
            }
            const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_dfg_graph_page_v1 WHERE generation_id=? AND function_key=? AND "
                "section=? AND graph_revision=? AND page_index=?;",
                std::array<std::string, 5U>{(*page)[0][0], (*page)[0][1], (*page)[0][2], (*page)[0][3],
                                            (*page)[0][4]});
            if (!removed || *removed != 1) {
                rollback();
                auto error = removed ? core::Error::make(core::DiagnosticCode::conflict,
                                                         "Retired DFG page reference changed during cleanup")
                                     : removed.error();
                return fail(span, "remove_retired_dfg_page_reference", std::move(error));
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_retired_dfg_page_cleanup", committed.error());
            }
            span.attribute("recode.program_analysis.gc.object_removed", removed_object);
            span.attribute("recode.program_analysis.gc.object_shared", shared_object);
            span.result("dfg_page_reference_removed");
            return AnalysisBundleDfgGcStep{"dfg_cleanup", removed_object, shared_object, false};
        }

        const auto section = connection_->query_text_rows(
            "SELECT function_key,section,graph_revision FROM program_analysis_dfg_graph_section_v1 "
            "WHERE generation_id=? ORDER BY function_key,section,graph_revision LIMIT 1;",
            std::array<std::string, 1U>{retirement->dfg_generation_id});
        if (!section) {
            rollback();
            return fail(span, "read_retired_dfg_section", section.error());
        }
        if (!section->empty()) {
            const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_dfg_graph_section_v1 WHERE generation_id=? AND function_key=? AND "
                "section=? AND graph_revision=?;",
                std::array<std::string, 4U>{retirement->dfg_generation_id, (*section)[0][0], (*section)[0][1],
                                            (*section)[0][2]});
            if (!removed || *removed != 1) {
                rollback();
                auto error = removed ? core::Error::make(core::DiagnosticCode::conflict,
                                                         "Retired DFG section directory changed during cleanup")
                                     : removed.error();
                return fail(span, "remove_retired_dfg_section", std::move(error));
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_retired_dfg_section_cleanup", committed.error());
            }
            span.result("dfg_section_removed");
            return AnalysisBundleDfgGcStep{"dfg_cleanup", false, false, false};
        }

        const auto function = connection_->query_text_rows(
            "SELECT function_key,availability,body_locator FROM program_analysis_dfg_function_v1 "
            "WHERE generation_id=? ORDER BY function_key LIMIT 1;",
            std::array<std::string, 1U>{retirement->dfg_generation_id});
        if (!function) {
            rollback();
            return fail(span, "read_retired_dfg_function", function.error());
        }
        if (!function->empty()) {
            if ((*function)[0].size() != 3U) {
                rollback();
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Retired DFG function membership is malformed");
                return fail(span, "validate_retired_dfg_function", std::move(error));
            }
            bool removed_object{};
            bool shared_object{};
            const auto& locator = (*function)[0][2];
            if ((*function)[0][1] == "built" && !locator.empty()) {
                const auto object_ref_state = connection_->query_text_rows(
                    "SELECT complete FROM program_analysis_dfg_body_object_ref_state_v1 WHERE singleton=1;");
                if (!object_ref_state || object_ref_state->size() != 1U ||
                    object_ref_state->front().size() != 1U ||
                    (object_ref_state->front()[0] != "0" && object_ref_state->front()[0] != "1")) {
                    rollback();
                    auto error = object_ref_state
                        ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                            "DFG body object-reference index state is malformed")
                        : object_ref_state.error();
                    return fail(span, "read_body_object_reference_index_state", std::move(error));
                }
                if (object_ref_state->front()[0] != "1") {
                    rollback();
                    auto error = core::Error::make(
                        core::DiagnosticCode::conflict,
                        "DFG body retirement waits for bounded object-reference index backfill",
                        "The active DFG build task advances the persisted keyset cursor.");
                    return fail(span, "defer_body_gc_until_reference_index_ready", std::move(error));
                }
                const auto body = connection_->query_text_rows(
                    "SELECT body.function_key,body.body_revision,object.object_id,object.byte_length "
                    "FROM program_analysis_global_dfg_function_bodies_v2 AS body "
                    "JOIN program_analysis_global_dfg_bodies AS object ON object.locator=body.locator "
                    "WHERE body.locator=?;",
                    std::array<std::string, 1U>{locator});
                if (!body || body->size() != 1U || body->front().size() != 4U) {
                    rollback();
                    auto error = body ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                          "Retired DFG body has no complete object mapping")
                                      : body.error();
                    return fail(span, "read_retired_dfg_body_mapping", std::move(error));
                }
                const auto revision = parse_u64(body->front()[1]);
                const auto length = parse_u64(body->front()[3]);
                if (!revision || !length || *length == 0U) {
                    rollback();
                    auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                   "Retired DFG body mapping has an invalid revision or length");
                    return fail(span, "validate_retired_dfg_body_mapping", std::move(error));
                }
                const auto other_generation = connection_->query_text_rows(
                    "SELECT 1 FROM program_analysis_dfg_function_v1 WHERE body_locator=? AND generation_id<>? "
                    "LIMIT 1;",
                    std::array<std::string, 2U>{locator, retirement->dfg_generation_id});
                const auto newer_body = connection_->query_text_rows(
                    "SELECT 1 FROM program_analysis_global_dfg_function_bodies_v2 WHERE function_key=? "
                    "AND body_revision>? LIMIT 1;",
                    std::array<std::string, 2U>{body->front()[0], std::to_string(revision.value())});
                if (!other_generation || !newer_body) {
                    rollback();
                    return fail(span, "check_retired_dfg_body_roots",
                                !other_generation ? other_generation.error() : newer_body.error());
                }
                const bool body_is_latest = newer_body->empty();
                if (other_generation->empty() && !body_is_latest) {
                    const auto other_locator = connection_->query_text_rows(
                        "SELECT 1 FROM program_analysis_dfg_body_object_ref_v1 WHERE object_id=? AND locator<>? "
                        "LIMIT 1;",
                        std::array<std::string, 2U>{body->front()[2], locator});
                    if (!other_locator) {
                        rollback();
                        return fail(span, "check_shared_dfg_body_object", other_locator.error());
                    }
                    shared_object = !other_locator->empty();
                    if (!shared_object) {
                        const auto erased = erase_object("global-dfg-function-body", body->front()[2], length.value());
                        if (!erased) {
                            rollback();
                            return fail(span, "erase_unshared_dfg_body", erased.error());
                        }
                        removed_object = *erased;
                    }
                    const auto removed_body = connection_->execute_cached(
                        "DELETE FROM program_analysis_global_dfg_bodies WHERE locator=?;",
                        std::array<std::string, 1U>{locator});
                    if (!removed_body || *removed_body != 1) {
                        rollback();
                        auto error = removed_body ? core::Error::make(core::DiagnosticCode::conflict,
                                                                      "Retired DFG body mapping changed during cleanup")
                                                  : removed_body.error();
                        return fail(span, "remove_retired_dfg_body_mapping", std::move(error));
                    }
                    const auto removed_object_ref = connection_->execute_cached(
                        "DELETE FROM program_analysis_dfg_body_object_ref_v1 WHERE object_id=? AND locator=?;",
                        std::array<std::string, 2U>{body->front()[2], locator});
                    if (!removed_object_ref || *removed_object_ref != 1) {
                        rollback();
                        auto error = removed_object_ref
                            ? core::Error::make(core::DiagnosticCode::conflict,
                                                "Retired DFG body is missing its object-reference posting")
                            : removed_object_ref.error();
                        return fail(span, "remove_retired_dfg_body_object_posting", std::move(error));
                    }
                } else {
                    shared_object = !other_generation->empty() || body_is_latest;
                }
            }
            const auto removed = connection_->execute_cached(
                "DELETE FROM program_analysis_dfg_function_v1 WHERE generation_id=? AND function_key=?;",
                std::array<std::string, 2U>{retirement->dfg_generation_id, (*function)[0][0]});
            if (!removed || *removed != 1) {
                rollback();
                auto error = removed ? core::Error::make(core::DiagnosticCode::conflict,
                                                         "Retired DFG function row changed during cleanup")
                                     : removed.error();
                return fail(span, "remove_retired_dfg_function", std::move(error));
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_retired_dfg_function_cleanup", committed.error());
            }
            span.attribute("recode.program_analysis.gc.object_removed", removed_object);
            span.attribute("recode.program_analysis.gc.object_shared", shared_object);
            span.result("dfg_function_removed");
            return AnalysisBundleDfgGcStep{"dfg_cleanup", removed_object, shared_object, false};
        }

        const auto removed_generation = connection_->execute_cached(
            "DELETE FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
            std::array<std::string, 1U>{retirement->dfg_generation_id});
        if (!removed_generation || *removed_generation != 1) {
            rollback();
            auto error = removed_generation ? core::Error::make(core::DiagnosticCode::conflict,
                                                                "Retired DFG generation changed during cleanup")
                                            : removed_generation.error();
            return fail(span, "remove_retired_dfg_generation", std::move(error));
        }
        return finish("dfg_artifacts_reclaimed");
    }

    /// Pins the active bundle under the same short SQLite writer transaction that selects its manifest.
    /// @param owner_id Opaque caller token stored with the lease and required by renewal/release.
    /// @param lease_duration Maximum interval before a dead owner lease becomes reclaimable.
    /// @return Exact active manifest and durable pin ID, or a typed error when no bundle is published.
    [[nodiscard]] core::Result<ProgramAnalysisBundleReadPin> pin_active_analysis_bundle(
        std::string_view owner_id,
        std::chrono::milliseconds lease_duration = std::chrono::minutes{5}) {
        if (owner_id.empty() || owner_id.size() > 256U || lease_duration.count() <= 0 ||
            lease_duration > std::chrono::minutes{15})
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Analysis bundle reader pin is outside its bounded contract"));
        telemetry::Span span{"program_analysis.catalog.pin_active_bundle", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        span.attribute("recode.program_analysis.reader_pin.lease_ms", lease_duration.count());
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_reader_pin", begun.error());
        const auto now = current_unix_time_ms();
        if (!now || lease_duration.count() > std::numeric_limits<std::int64_t>::max() - *now) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Unable to represent the analysis reader-pin expiry time");
            return fail(span, "calculate_reader_pin_expiry", std::move(error));
        }
        const auto expiry = *now + lease_duration.count();
        const auto removed = connection_->execute_cached(
            "DELETE FROM program_analysis_bundle_reader_pin_v1 WHERE pin_id IN ("
            "SELECT pin_id FROM program_analysis_bundle_reader_pin_v1 WHERE expires_at_unix_ms<=? "
            "ORDER BY expires_at_unix_ms LIMIT 64);",
            std::array<std::string, 1U>{std::to_string(*now)});
        if (!removed) {
            rollback();
            return fail(span, "reclaim_expired_reader_pins", removed.error());
        }
        span.attribute("recode.program_analysis.reader_pin.expired_rows_reclaimed", *removed);
        span.attribute("recode.program_analysis.reader_pin.admission_limit",
                       static_cast<std::int64_t>(maximum_active_analysis_bundle_reader_pins));
        const auto capacity = connection_->query_text_rows(
            "SELECT pin_id FROM program_analysis_bundle_reader_pin_v1 WHERE expires_at_unix_ms>? "
            "ORDER BY expires_at_unix_ms,pin_id LIMIT 1 OFFSET ?;",
            std::array<std::string, 2U>{std::to_string(*now),
                                        std::to_string(maximum_active_analysis_bundle_reader_pins - 1U)});
        if (!capacity) {
            rollback();
            return fail(span, "check_active_reader_pin_capacity", capacity.error());
        }
        if (!capacity->empty()) {
            rollback();
            span.attribute("recode.program_analysis.reader_pin.capacity_exceeded", true);
            auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "The project has reached its bounded active analysis-reader limit",
                "Finish or release an existing DFG/PSM page cursor and retry.");
            return fail(span, "active_reader_pin_capacity", std::move(error));
        }
        const auto manifest_rows = connection_->query_text_rows(
            "SELECT b.bundle_id,b.dfg_generation_id,b.psm_generation_id,b.source_revision,a.publication_revision "
            "FROM program_analysis_active_bundle_v1 AS a JOIN program_analysis_bundle_v1 AS b "
            "ON b.bundle_id=a.bundle_id WHERE a.singleton=1;");
        if (!manifest_rows) {
            rollback();
            return fail(span, "read_active_bundle", manifest_rows.error());
        }
        if (manifest_rows->size() != 1U || manifest_rows->front().size() != 5U) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "No published analysis bundle is available to pin");
            return fail(span, "active_bundle_unavailable", std::move(error));
        }
        const auto source_revision = parse_u64(manifest_rows->front()[3]);
        const auto publication_revision = parse_u64(manifest_rows->front()[4]);
        if (!source_revision || !publication_revision) {
            rollback();
            return fail(span, "decode_active_bundle",
                        !source_revision ? source_revision.error() : publication_revision.error());
        }
        auto psm_generation_id = std::optional<std::string>{};
        if (!manifest_rows->front()[2].empty())
            psm_generation_id = manifest_rows->front()[2];
        ActiveAnalysisBundle bundle{manifest_rows->front()[0], manifest_rows->front()[1],
                                    std::move(psm_generation_id), source_revision.value(),
                                    publication_revision.value()};
        const auto inserted = connection_->execute_cached(
            "INSERT INTO program_analysis_bundle_reader_pin_v1(bundle_id,owner_id,created_at_unix_ms,"
            "expires_at_unix_ms,publication_revision) VALUES(?,?,?,?,?);",
            std::array<std::string, 5U>{bundle.bundle_id, std::string{owner_id}, std::to_string(*now),
                                        std::to_string(expiry), std::to_string(bundle.publication_revision)});
        if (!inserted || *inserted != 1) {
            rollback();
            return fail(span, "insert_reader_pin", inserted ? core::Error::make(
                core::DiagnosticCode::projection_failure, "Analysis reader pin insert affected no row")
                                                             : inserted.error());
        }
        const auto recorded_grace = connection_->execute_cached(
            "INSERT INTO program_analysis_bundle_reader_grace_v1(bundle_id,last_expiry_at_unix_ms) VALUES(?,?) "
            "ON CONFLICT(bundle_id) DO UPDATE SET last_expiry_at_unix_ms="
            "MAX(program_analysis_bundle_reader_grace_v1.last_expiry_at_unix_ms,excluded.last_expiry_at_unix_ms);",
            std::array<std::string, 2U>{bundle.bundle_id, std::to_string(expiry)});
        if (!recorded_grace || *recorded_grace != 1) {
            rollback();
            return fail(span, "record_reader_grace_expiry", recorded_grace ? core::Error::make(
                core::DiagnosticCode::projection_failure, "Analysis reader grace watermark was not recorded")
                                                                            : recorded_grace.error());
        }
        const auto pin_rows = connection_->query_text_rows("SELECT last_insert_rowid();");
        if (!pin_rows || pin_rows->size() != 1U || pin_rows->front().size() != 1U) {
            rollback();
            return fail(span, "read_reader_pin_id", pin_rows ? core::Error::make(
                core::DiagnosticCode::projection_failure, "Analysis reader pin ID query returned malformed data")
                                                               : pin_rows.error());
        }
        const auto pin_id = parse_u64(pin_rows->front()[0]);
        if (!pin_id || pin_id.value() == 0U) {
            rollback();
            return fail(span, "decode_reader_pin_id", pin_id ? core::Error::make(
                core::DiagnosticCode::projection_failure, "Analysis reader pin ID is zero") : pin_id.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_reader_pin", committed.error());
        }
        span.attribute("recode.program_analysis.reader_pin.bundle_id", bundle.bundle_id);
        span.attribute("recode.program_analysis.reader_pin.id", static_cast<std::int64_t>(pin_id.value()));
        span.result("pinned");
        return ProgramAnalysisBundleReadPin{pin_id.value(), std::move(bundle), std::string{owner_id},
                                            static_cast<std::uint64_t>(expiry)};
    }

    /// Renews a live bundle pin without allowing an expired or foreign owner to revive it.
    [[nodiscard]] core::Result<ProgramAnalysisBundleReadPin> renew_analysis_bundle_pin(
        std::uint64_t pin_id, std::string_view owner_id,
        std::chrono::milliseconds lease_duration = std::chrono::minutes{5}) {
        if (pin_id == 0U || !valid_sqlite_integer(pin_id) || owner_id.empty() || owner_id.size() > 256U ||
            lease_duration.count() <= 0 || lease_duration > std::chrono::minutes{15})
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Analysis bundle reader pin renewal is outside its bounds"));
        telemetry::Span span{"program_analysis.catalog.renew_bundle_pin", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_reader_pin_renewal", begun.error());
        const auto now = current_unix_time_ms();
        if (!now || lease_duration.count() > std::numeric_limits<std::int64_t>::max() - *now) {
            rollback();
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Unable to represent the analysis reader-pin expiry time");
            return fail(span, "calculate_reader_pin_expiry", std::move(error));
        }
        const auto updated = connection_->execute_cached(
            "UPDATE program_analysis_bundle_reader_pin_v1 SET expires_at_unix_ms=? "
            "WHERE pin_id=? AND owner_id=? AND expires_at_unix_ms>?;",
            std::array<std::string, 4U>{std::to_string(*now + lease_duration.count()), std::to_string(pin_id),
                                        std::string{owner_id}, std::to_string(*now)});
        if (!updated || *updated != 1) {
            rollback();
            return fail(span, "renew_reader_pin", updated ? core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Analysis bundle reader pin expired or belongs to a different owner") : updated.error());
        }
        const auto rows = connection_->query_text_rows(
            "SELECT p.bundle_id,p.owner_id,p.expires_at_unix_ms,b.dfg_generation_id,b.psm_generation_id,"
            "b.source_revision,p.publication_revision FROM program_analysis_bundle_reader_pin_v1 AS p "
            "JOIN program_analysis_bundle_v1 AS b ON b.bundle_id=p.bundle_id "
            "WHERE p.pin_id=? AND p.owner_id=?;",
            std::array<std::string, 2U>{std::to_string(pin_id), std::string{owner_id}});
        if (!rows || rows->size() != 1U || rows->front().size() != 7U) {
            rollback();
            return fail(span, "read_reader_pin_manifest", rows ? core::Error::make(
                core::DiagnosticCode::event_corrupt, "Analysis reader pin manifest is malformed") : rows.error());
        }
        const auto expiry = parse_u64(rows->front()[2]);
        const auto source_revision = parse_u64(rows->front()[5]);
        const auto publication_revision = rows->front()[6].empty()
            ? core::Result<std::uint64_t>{std::uint64_t{0U}}
            : parse_u64(rows->front()[6]);
        if (!expiry || !source_revision || !publication_revision) {
            rollback();
            return fail(span, "decode_reader_pin_manifest",
                        !expiry ? expiry.error() : !source_revision ? source_revision.error()
                                                                    : publication_revision.error());
        }
        std::optional<std::string> psm_generation_id;
        if (!rows->front()[4].empty())
            psm_generation_id = rows->front()[4];
        ActiveAnalysisBundle bundle{rows->front()[0], rows->front()[3], std::move(psm_generation_id),
                                    source_revision.value(), publication_revision.value()};
        const auto recorded_grace = connection_->execute_cached(
            "INSERT INTO program_analysis_bundle_reader_grace_v1(bundle_id,last_expiry_at_unix_ms) VALUES(?,?) "
            "ON CONFLICT(bundle_id) DO UPDATE SET last_expiry_at_unix_ms="
            "MAX(program_analysis_bundle_reader_grace_v1.last_expiry_at_unix_ms,excluded.last_expiry_at_unix_ms);",
            std::array<std::string, 2U>{bundle.bundle_id, std::to_string(expiry.value())});
        if (!recorded_grace || *recorded_grace != 1) {
            rollback();
            return fail(span, "record_reader_grace_expiry", recorded_grace ? core::Error::make(
                core::DiagnosticCode::projection_failure, "Analysis reader grace watermark was not recorded")
                                                                            : recorded_grace.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_reader_pin_renewal", committed.error());
        }
        span.attribute("recode.program_analysis.reader_pin.id", static_cast<std::int64_t>(pin_id));
        span.result("renewed");
        return ProgramAnalysisBundleReadPin{pin_id, std::move(bundle), std::string{owner_id}, expiry.value()};
    }

    /// Validates a pin's capability before an RPC releases its separately retained DFG cursor identity.
    /// A missing row is accepted because an expired pin may already have been reclaimed.
    [[nodiscard]] core::Result<void> validate_analysis_bundle_pin(
        std::uint64_t pin_id, std::string_view owner_id, std::string_view bundle_id) const {
        if (pin_id == 0U || !valid_sqlite_integer(pin_id) || owner_id.empty() || owner_id.size() > 256U ||
            !valid_generation_id(bundle_id))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Analysis bundle reader pin identity is invalid"));
        telemetry::Span span{"program_analysis.catalog.validate_bundle_pin", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT bundle_id,owner_id FROM program_analysis_bundle_reader_pin_v1 WHERE pin_id=?;",
            std::array<std::string, 1U>{std::to_string(pin_id)});
        if (!rows)
            return fail(span, "read_reader_pin_identity", rows.error());
        if (rows->empty()) {
            span.result("expired_or_reclaimed");
            return {};
        }
        if (rows->size() != 1U || rows->front().size() != 2U) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "Analysis reader pin identity is malformed");
            return fail(span, "decode_reader_pin_identity", std::move(error));
        }
        if (rows->front()[0] != bundle_id || rows->front()[1] != owner_id) {
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Analysis bundle reader pin belongs to a different bundle or owner");
            return fail(span, "reader_pin_identity_mismatch", std::move(error));
        }
        span.attribute("recode.program_analysis.reader_pin.id", static_cast<std::int64_t>(pin_id));
        span.result("valid");
        return {};
    }

    /// Releases a reader pin; repeating the release is safe for an already expired cursor.
    [[nodiscard]] core::Result<void> release_analysis_bundle_pin(std::uint64_t pin_id,
                                                                  std::string_view owner_id) {
        if (pin_id == 0U || !valid_sqlite_integer(pin_id) || owner_id.empty() || owner_id.size() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Analysis bundle reader pin identity is invalid"));
        telemetry::Span span{"program_analysis.catalog.release_bundle_pin", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        std::scoped_lock lock{mutex_};
        const auto removed = connection_->execute_cached(
            "DELETE FROM program_analysis_bundle_reader_pin_v1 WHERE pin_id=? AND owner_id=?;",
            std::array<std::string, 2U>{std::to_string(pin_id), std::string{owner_id}});
        if (!removed)
            return fail(span, "delete_reader_pin", removed.error());
        if (*removed == 0) {
            const auto existing = connection_->query_text_rows(
                "SELECT 1 FROM program_analysis_bundle_reader_pin_v1 WHERE pin_id=?;",
                std::array<std::string, 1U>{std::to_string(pin_id)});
            if (!existing)
                return fail(span, "check_reader_pin_owner", existing.error());
            if (!existing->empty()) {
                auto error = core::Error::make(core::DiagnosticCode::conflict,
                                               "Analysis bundle reader pin belongs to a different owner");
                return fail(span, "reader_pin_owner_mismatch", std::move(error));
            }
        }
        span.attribute("recode.program_analysis.reader_pin.released", *removed == 1);
        span.result("ok");
        return {};
    }

    /// Tests one bundle's live-reader reachability using its indexed expiry range.
    [[nodiscard]] core::Result<bool> has_live_analysis_bundle_pins(std::string_view bundle_id) const {
        if (!valid_generation_id(bundle_id))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Analysis bundle identity is invalid"));
        const auto now = current_unix_time_ms();
        if (!now)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Unable to read current time for analysis reader pins"));
        std::scoped_lock lock{mutex_};
        const auto rows = connection_->query_text_rows(
            "SELECT 1 FROM program_analysis_bundle_reader_pin_v1 WHERE bundle_id=? AND expires_at_unix_ms>? LIMIT 1;",
            std::array<std::string, 2U>{std::string{bundle_id}, std::to_string(*now)});
        if (!rows)
            return std::unexpected(rows.error());
        return !rows->empty();
    }

    /// Reads one keyset page from a sealed generation; staging rows are never query-visible through this method.
    [[nodiscard]] core::Result<DfgGenerationFunctionPage> dfg_function_page(
        std::string_view generation_id, std::optional<std::string_view> after_function_key,
        std::uint32_t limit = 256U) const {
        if (!valid_generation_id(generation_id) || limit == 0U || limit > 1024U ||
            (after_function_key && after_function_key->size() > 16U * 1024U))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "DFG function page request is outside its bounds"));
        const std::array<std::string, 2U> values{std::string{generation_id},
                                                 after_function_key ? std::string{*after_function_key} : std::string{}};
        const auto generation = connection_->query_text_rows(
            "SELECT state FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
            std::array<std::string, 1U>{std::string{generation_id}});
        if (!generation)
            return std::unexpected(generation.error());
        if (generation->size() != 1U || generation->front().size() != 1U ||
            (generation->front()[0] != "sealed" && generation->front()[0] != "partial"))
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Requested DFG generation is not sealed"));
        const auto rows = connection_->query_text_rows(
            "SELECT function_key,availability,body_locator,graph_revision,source_body_revision,frontier_reason "
            "FROM program_analysis_dfg_function_v1 WHERE generation_id=? AND function_key>? "
            "ORDER BY function_key LIMIT ?;",
            std::array<std::string, 3U>{values[0], values[1], std::to_string(limit + 1U)});
        if (!rows)
            return std::unexpected(rows.error());
        DfgGenerationFunctionPage page;
        page.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        page.functions.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 6U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "DFG function page contains a malformed row"));
            const auto availability = parse_availability(row[1]);
            const auto graph_revision = parse_u64(row[3]);
            const auto source_body_revision = parse_u64(row[4]);
            if (!availability || !graph_revision || !source_body_revision)
                return std::unexpected(!availability ? availability.error()
                                         : !graph_revision ? graph_revision.error()
                                                           : source_body_revision.error());
            page.functions.push_back({row[0], availability.value(), row[2], graph_revision.value(),
                                      source_body_revision.value(), row[5]});
        }
        if (!page.functions.empty())
            page.next_function_key = page.functions.back().function_key;
        return page;
    }

    /// Reads one immutable function membership by its generation and canonical function key.
    /// This is the point-lookup counterpart to the keyset page API and never scans the generation inventory.
    /// @param generation_id Exact sealed DFG generation selected by the caller.
    /// @param function_key Canonical function identity used as the generation membership primary-key suffix.
    /// @return The exact body/frontier row, or a typed not-found result when the key is not in this generation.
    /// @errors Returns invalid_argument for malformed keys, resource_unavailable for an unsealed generation,
    ///         and event_corrupt for malformed catalog rows.
    [[nodiscard]] core::Result<DfgGenerationFunction> dfg_generation_function(
        std::string_view generation_id, std::string_view function_key) const {
        telemetry::Span span{"program_analysis.catalog.read_dfg_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation_id(generation_id) || function_key.empty() || function_key.size() > 16U * 1024U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "DFG generation function lookup is outside its bounds");
            span.fail(error, "validate_lookup_key");
            return std::unexpected(std::move(error));
        }
        const auto generation = connection_->query_text_rows(
            "SELECT state FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
            std::array<std::string, 1U>{std::string{generation_id}});
        if (!generation) {
            span.fail(generation.error(), "read_generation_state");
            return std::unexpected(generation.error());
        }
        if (generation->size() != 1U || generation->front().size() != 1U ||
            (generation->front()[0] != "sealed" && generation->front()[0] != "partial")) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Requested DFG generation is not sealed");
            span.fail(error, "require_sealed_generation");
            return std::unexpected(std::move(error));
        }
        const auto rows = connection_->query_text_rows(
            "SELECT function_key,availability,body_locator,graph_revision,source_body_revision,frontier_reason "
            "FROM program_analysis_dfg_function_v1 WHERE generation_id=? AND function_key=?;",
            std::array<std::string, 2U>{std::string{generation_id}, std::string{function_key}});
        if (!rows) {
            span.fail(rows.error(), "read_function_membership");
            return std::unexpected(rows.error());
        }
        if (rows->empty()) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Function is not present in the requested DFG generation");
            span.fail(error, "function_membership_not_found");
            return std::unexpected(std::move(error));
        }
        if (rows->size() != 1U || rows->front().size() != 6U) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "DFG function lookup returned a malformed membership row");
            span.fail(error, "validate_function_membership_row");
            return std::unexpected(std::move(error));
        }
        const auto availability = parse_availability(rows->front()[1]);
        const auto graph_revision = parse_u64(rows->front()[3]);
        const auto source_body_revision = parse_u64(rows->front()[4]);
        if (!availability || !graph_revision || !source_body_revision) {
            const auto error = !availability ? availability.error()
                               : !graph_revision ? graph_revision.error()
                                                 : source_body_revision.error();
            span.fail(error, "parse_function_membership_row");
            return std::unexpected(error);
        }
        DfgGenerationFunction function{rows->front()[0], availability.value(), rows->front()[2],
                                       graph_revision.value(), source_body_revision.value(), rows->front()[5]};
        span.attribute("recode.program_analysis.dfg_generation.id", std::string{generation_id});
        span.attribute("recode.program_analysis.function.key_bytes", static_cast<std::int64_t>(function_key.size()));
        span.attribute("recode.program_analysis.graph_revision",
                       static_cast<std::int64_t>(function.graph_revision));
        span.result("found");
        return function;
    }

    /// Finds body-backed functions at one exact code address through the generation's indexed entry columns.
    /// This lets a reopened Global DFG traversal cold-restore only the callees it reaches, instead of rebuilding
    /// an in-memory address map for every function in a potentially very large project.
    [[nodiscard]] core::Result<std::vector<DfgGenerationFunction>> dfg_generation_functions_at_entry(
        std::string_view generation_id, std::string_view address_space, std::uint64_t entry_offset,
        std::uint32_t limit = 16U) const {
        telemetry::Span span{"program_analysis.catalog.find_dfg_functions_at_entry",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "program_analysis"};
        if (!valid_generation_id(generation_id) || address_space.empty() || address_space.size() > 256U ||
            limit == 0U || limit > 64U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "DFG entry lookup is outside its supported bounds");
            span.fail(error, "validate_entry_lookup");
            return std::unexpected(std::move(error));
        }
        const auto generation = connection_->query_text_rows(
            "SELECT state FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
            std::array<std::string, 1U>{std::string{generation_id}});
        if (!generation) {
            span.fail(generation.error(), "read_generation_state");
            return std::unexpected(generation.error());
        }
        if (generation->size() != 1U || generation->front().size() != 1U ||
            (generation->front()[0] != "sealed" && generation->front()[0] != "partial")) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Requested DFG generation is not sealed");
            span.fail(error, "require_sealed_generation");
            return std::unexpected(std::move(error));
        }
        const auto rows = connection_->query_text_rows(
            "SELECT function_key,availability,body_locator,graph_revision,source_body_revision,frontier_reason "
            "FROM program_analysis_dfg_function_v1 WHERE generation_id=? AND entry_space=? AND entry_offset=? "
            "AND availability='built' ORDER BY function_key LIMIT ?;",
            std::array<std::string, 4U>{std::string{generation_id}, std::string{address_space},
                                        std::to_string(entry_offset), std::to_string(limit)});
        if (!rows) {
            span.fail(rows.error(), "query_entry_index");
            return std::unexpected(rows.error());
        }
        std::vector<DfgGenerationFunction> functions;
        functions.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 6U) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "DFG entry index returned a malformed membership row");
                span.fail(error, "validate_entry_membership");
                return std::unexpected(std::move(error));
            }
            const auto availability = parse_availability(row[1]);
            const auto graph_revision = parse_u64(row[3]);
            const auto source_body_revision = parse_u64(row[4]);
            if (!availability || !graph_revision || !source_body_revision) {
                const auto error = !availability ? availability.error()
                                   : !graph_revision ? graph_revision.error()
                                                     : source_body_revision.error();
                span.fail(error, "parse_entry_membership");
                return std::unexpected(error);
            }
            functions.push_back({row[0], availability.value(), row[2], graph_revision.value(),
                                 source_body_revision.value(), row[5]});
        }
        span.attribute("recode.program_analysis.dfg_generation.id", std::string{generation_id});
        span.attribute("recode.program_analysis.function.entry_space", std::string{address_space});
        span.attribute("recode.program_analysis.function.entry_offset",
                       static_cast<std::int64_t>(entry_offset));
        span.attribute("recode.program_analysis.dfg_generation.entry_candidates",
                       static_cast<std::int64_t>(functions.size()));
        span.result(functions.empty() ? "not_found" : "found");
        return functions;
    }

private:
    ProgramAnalysisCatalog(std::shared_ptr<storage::SqliteConnection> connection, std::string project_id)
        : connection_{std::move(connection)}, project_id_{std::move(project_id)} {}

    /// Reads the source epoch while the caller owns BEGIN IMMEDIATE, excluding concurrent projection commits.
    [[nodiscard]] core::Result<std::uint64_t> current_projection_revision() const {
        const auto rows = connection_->query_text_rows(
            "SELECT sequence FROM projection_checkpoint WHERE project_id=?;",
            std::array<std::string, 1U>{project_id_});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Program-analysis publication requires the project's current projection checkpoint"));
        return parse_u64(rows->front()[0]);
    }

    /// Commits one bounded, idempotent projection page only while the same task attempt still owns the PSM writer.
    template <typename Row, typename WriteRow>
    [[nodiscard]] core::Result<void> write_psm_index_batch(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::string_view stage, std::span<const Row> rows, WriteRow&& write_row) {
        telemetry::Span span{"program_analysis.catalog.write_psm_index_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        constexpr std::size_t maximum_batch_rows{256U};
        if (!valid_generation_id(psm_generation_id) || !valid_sqlite_integer(writer_fence) || writer_fence == 0U ||
            writer_owner.empty() || rows.size() > maximum_batch_rows)
            return fail(span, "validate_psm_index_page",
                        core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "PSM index page identity or bounded row count is invalid"));
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_psm_index_page", begun.error());
        const auto staging = connection_->query_text_rows(
            "SELECT writer_fence,writer_owner,state FROM program_analysis_psm_query_index_v1 "
            "WHERE psm_generation_id=?;", std::array<std::string, 1U>{std::string{psm_generation_id}});
        if (!staging || staging->size() != 1U || staging->front().size() != 3U ||
            staging->front()[0] != std::to_string(writer_fence) || staging->front()[1] != writer_owner ||
            staging->front()[2] != "staging") {
            rollback();
            return fail(span, "verify_psm_index_page_writer",
                        staging ? core::Error::make(core::DiagnosticCode::conflict,
                                                    "PSM index writer lost its page commit fence")
                                : staging.error());
        }
        for (const auto& row : rows) {
            const auto written = write_row(row);
            if (!written) {
                rollback();
                return fail(span, "write_psm_index_row", written.error());
            }
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_psm_index_page", committed.error());
        }
        span.attribute("recode.program_analysis.psm_query_index.stage", stage);
        span.attribute("recode.program_analysis.psm_query_index.rows", static_cast<std::int64_t>(rows.size()));
        span.attribute("recode.program_analysis.psm_generation.id", psm_generation_id);
        span.result("written");
        return {};
    }

    /// Commits one bounded PSM posting page and returns the number of distinct rows SQLite accepted.
    /// This is used for indexes whose semantic source can legitimately repeat the same posting.
    template <typename Row, typename WriteRow>
    [[nodiscard]] core::Result<std::uint64_t> write_psm_counted_index_batch(
        std::string_view psm_generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::string_view stage, std::span<const Row> rows, WriteRow&& write_row) {
        telemetry::Span span{"program_analysis.catalog.write_psm_index_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        constexpr std::size_t maximum_batch_rows{256U};
        if (!valid_generation_id(psm_generation_id) || !valid_sqlite_integer(writer_fence) || writer_fence == 0U ||
            writer_owner.empty() || rows.size() > maximum_batch_rows)
            return fail(span, "validate_psm_index_page",
                        core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "PSM index page identity or bounded row count is invalid"));
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_psm_index_page", begun.error());
        const auto staging = connection_->query_text_rows(
            "SELECT writer_fence,writer_owner,state FROM program_analysis_psm_query_index_v1 "
            "WHERE psm_generation_id=?;", std::array<std::string, 1U>{std::string{psm_generation_id}});
        if (!staging || staging->size() != 1U || staging->front().size() != 3U ||
            staging->front()[0] != std::to_string(writer_fence) || staging->front()[1] != writer_owner ||
            staging->front()[2] != "staging") {
            rollback();
            return fail(span, "verify_psm_index_page_writer",
                        staging ? core::Error::make(core::DiagnosticCode::conflict,
                                                    "PSM index writer lost its page commit fence")
                                : staging.error());
        }
        std::uint64_t inserted_rows{};
        for (const auto& row : rows) {
            const auto written = write_row(row);
            if (!written) {
                rollback();
                return fail(span, "write_psm_index_row", written.error());
            }
            if (written.value() < 0 ||
                static_cast<std::uint64_t>(written.value()) >
                    std::numeric_limits<std::uint64_t>::max() - inserted_rows) {
                rollback();
                return fail(span, "count_psm_index_rows",
                            core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "PSM index accepted-row count exceeds its durable format"));
            }
            inserted_rows += static_cast<std::uint64_t>(written.value());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_psm_index_page", committed.error());
        }
        span.attribute("recode.program_analysis.psm_query_index.stage", stage);
        span.attribute("recode.program_analysis.psm_query_index.input_rows", static_cast<std::int64_t>(rows.size()));
        span.attribute("recode.program_analysis.psm_query_index.accepted_rows",
                       static_cast<std::int64_t>(inserted_rows));
        span.attribute("recode.program_analysis.psm_generation.id", psm_generation_id);
        span.result("written");
        return inserted_rows;
    }

    [[nodiscard]] core::Result<void> initialize() {
        if (const auto generations = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_dfg_generation_v1("
                "generation_id TEXT PRIMARY KEY,source_revision INTEGER NOT NULL CHECK(source_revision>0),"
                "state TEXT NOT NULL CHECK(state IN ('staging','sealed','partial')),"
                "writer_fence INTEGER NOT NULL CHECK(writer_fence>0),writer_owner TEXT NOT NULL,"
                "functions_seen INTEGER NOT NULL DEFAULT 0,graphs_built INTEGER NOT NULL DEFAULT 0,"
                "external_functions INTEGER NOT NULL DEFAULT 0,unavailable_functions INTEGER NOT NULL DEFAULT 0) "
                "WITHOUT ROWID;");
            !generations)
            return generations;
        if (const auto functions = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_dfg_function_v1("
                "generation_id TEXT NOT NULL,function_key TEXT NOT NULL,"
                "availability TEXT NOT NULL CHECK(availability IN ('built','external','unavailable')),"
                "body_locator TEXT NOT NULL,graph_revision INTEGER NOT NULL,source_body_revision INTEGER NOT NULL,"
                "frontier_reason TEXT NOT NULL,entry_space TEXT NOT NULL DEFAULT '',"
                "entry_offset TEXT NOT NULL DEFAULT '',writer_owner TEXT NOT NULL,"
                "PRIMARY KEY(generation_id,function_key)) WITHOUT ROWID;");
            !functions)
            return functions;
        if (const auto index = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_dfg_function_locator_v1 "
                "ON program_analysis_dfg_function_v1(generation_id,availability,body_locator);");
            !index)
            return index;
        if (const auto index = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_dfg_function_entry_v1 "
                "ON program_analysis_dfg_function_v1(generation_id,entry_space,entry_offset,availability);");
            !index)
            return index;
        if (const auto active_dfg = connection_->execute(
            "CREATE TABLE IF NOT EXISTS program_analysis_active_dfg_v1("
            "singleton INTEGER PRIMARY KEY CHECK(singleton=1),generation_id TEXT NOT NULL,"
            "publication_revision INTEGER NOT NULL CHECK(publication_revision>0)) WITHOUT ROWID;");
            !active_dfg)
            return active_dfg;
        if (const auto page_object_refs = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_dfg_graph_page_object_ref_v1("
                "object_id TEXT NOT NULL,generation_id TEXT NOT NULL,function_key TEXT NOT NULL,section TEXT NOT NULL,"
                "graph_revision INTEGER NOT NULL CHECK(graph_revision>0),page_index INTEGER NOT NULL CHECK(page_index>=0),"
                "byte_length INTEGER NOT NULL CHECK(byte_length>=0),"
                "PRIMARY KEY(object_id,generation_id,function_key,section,graph_revision,page_index)) WITHOUT ROWID;");
            !page_object_refs)
            return page_object_refs;
        if (const auto page_object_ref_state = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_dfg_graph_page_object_ref_state_v1("
                "singleton INTEGER NOT NULL PRIMARY KEY CHECK(singleton=1),complete INTEGER NOT NULL CHECK(complete IN (0,1)),"
                "cursor_generation_id TEXT NOT NULL,cursor_function_key TEXT NOT NULL,cursor_section TEXT NOT NULL,"
                "cursor_graph_revision INTEGER NOT NULL CHECK(cursor_graph_revision>=0),"
                "cursor_page_index INTEGER NOT NULL CHECK(cursor_page_index>=0));");
            !page_object_ref_state)
            return page_object_ref_state;
        if (const auto page_object_ref_initial = connection_->execute(
                "INSERT OR IGNORE INTO program_analysis_dfg_graph_page_object_ref_state_v1("
                "singleton,complete,cursor_generation_id,cursor_function_key,cursor_section,cursor_graph_revision,"
                "cursor_page_index) VALUES(1,0,'','','',0,0);");
            !page_object_ref_initial)
            return page_object_ref_initial;
        if (const auto generations = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_staging_v1("
                "dfg_generation_id TEXT PRIMARY KEY,source_revision INTEGER NOT NULL CHECK(source_revision>0),"
                "writer_fence INTEGER NOT NULL CHECK(writer_fence>0),writer_owner TEXT NOT NULL,"
                "state TEXT NOT NULL CHECK(state IN ('staging','sealed'))) WITHOUT ROWID;");
            !generations)
            return generations;
        if (const auto generations = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_generation_v1("
                "generation_id TEXT PRIMARY KEY,dfg_generation_id TEXT NOT NULL,source_revision INTEGER NOT NULL "
                "CHECK(source_revision>0),snapshot_locator TEXT NOT NULL,model_id TEXT NOT NULL,"
                "encoded_byte_count INTEGER NOT NULL CHECK(encoded_byte_count>0),"
                "function_count INTEGER NOT NULL CHECK(function_count>=0),"
                "occurrence_count INTEGER NOT NULL CHECK(occurrence_count>=0),"
                "complete INTEGER NOT NULL CHECK(complete IN (0,1))) WITHOUT ROWID;");
            !generations)
            return generations;
        if (const auto query_index = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_query_index_v1("
                "psm_generation_id TEXT PRIMARY KEY,dfg_generation_id TEXT NOT NULL,source_revision INTEGER NOT NULL "
                "CHECK(source_revision>0),model_id TEXT NOT NULL,writer_fence INTEGER NOT NULL CHECK(writer_fence>0),"
                "writer_owner TEXT NOT NULL,state TEXT NOT NULL CHECK(state IN ('staging','complete'))," 
                "group_count INTEGER NOT NULL CHECK(group_count>=0),field_count INTEGER NOT NULL CHECK(field_count>=0),"
                "relation_count INTEGER NOT NULL CHECK(relation_count>=0)) "
                "WITHOUT ROWID;");
            !query_index)
            return query_index;
        if (const auto groups = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_group_v1("
                "psm_generation_id TEXT NOT NULL,group_id INTEGER NOT NULL CHECK(group_id>=0),"
                "root_count INTEGER NOT NULL CHECK(root_count>=0),field_count INTEGER NOT NULL CHECK(field_count>=0),"
                "related_group_count INTEGER NOT NULL CHECK(related_group_count>=0),"
                "incomplete INTEGER NOT NULL CHECK(incomplete IN (0,1)),"
                "stack_activation_ambiguous INTEGER NOT NULL CHECK(stack_activation_ambiguous IN (0,1)),"
                "observed_layout_shape INTEGER,abstract_region INTEGER,"
                "PRIMARY KEY(psm_generation_id,group_id)) WITHOUT ROWID;");
            !groups)
            return groups;
        if (const auto memberships = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_function_group_v1("
                "psm_generation_id TEXT NOT NULL,function_key TEXT NOT NULL,group_id INTEGER NOT NULL CHECK(group_id>=0),"
                "function_root_count INTEGER NOT NULL CHECK(function_root_count>=0),"
                "PRIMARY KEY(psm_generation_id,function_key,group_id)) WITHOUT ROWID;");
            !memberships)
            return memberships;
        if (const auto membership_by_group = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_psm_function_group_by_group_v1 "
                "ON program_analysis_psm_function_group_v1(psm_generation_id,group_id,function_key,function_root_count);");
            !membership_by_group)
            return membership_by_group;
        if (const auto function_identities = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_function_identity_v1("
                "psm_generation_id TEXT NOT NULL,function_index INTEGER NOT NULL CHECK(function_index>=0),"
                "function_key TEXT NOT NULL,PRIMARY KEY(psm_generation_id,function_index)) WITHOUT ROWID;");
            !function_identities)
            return function_identities;
        if (const auto fields = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_field_v2("
                "psm_generation_id TEXT NOT NULL,group_id INTEGER NOT NULL CHECK(group_id>=0),"
                "field_index INTEGER NOT NULL CHECK(field_index>=0),byte_offset INTEGER NOT NULL,"
                "access_width_bytes INTEGER NOT NULL CHECK(access_width_bytes>=0),logical_begin_bit INTEGER,"
                "logical_end_bit INTEGER,bit_mappings_json TEXT NOT NULL,array_stride_bytes INTEGER,"
                "address_terms_json TEXT NOT NULL,operation_anchor TEXT NOT NULL,content_anchor TEXT NOT NULL,"
                "operation_function_index INTEGER NOT NULL CHECK(operation_function_index>=0),"
                "operation_local_id TEXT NOT NULL,content_function_index INTEGER,content_node_kind INTEGER,"
                "content_local_id TEXT NOT NULL,guard TEXT NOT NULL,evidence_strength INTEGER NOT NULL CHECK(evidence_strength>=0),"
                "context_id INTEGER NOT NULL CHECK(context_id>=0),is_write INTEGER NOT NULL CHECK(is_write IN (0,1)),"
                "PRIMARY KEY(psm_generation_id,group_id,field_index)) WITHOUT ROWID;");
            !fields)
            return fields;
        if (const auto anchors = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_field_anchor_v2("
                "psm_generation_id TEXT NOT NULL,anchor_kind TEXT NOT NULL CHECK(anchor_kind IN ('operation','content'))," 
                "stable_anchor TEXT NOT NULL,group_id INTEGER NOT NULL CHECK(group_id>=0),"
                "field_index INTEGER NOT NULL CHECK(field_index>=0),"
                "PRIMARY KEY(psm_generation_id,anchor_kind,stable_anchor,group_id,field_index)) WITHOUT ROWID;");
            !anchors)
            return anchors;
        if (const auto anchor_state = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_field_anchor_state_v2("
                "psm_generation_id TEXT PRIMARY KEY,state TEXT NOT NULL CHECK(state IN ('staging','complete'))," 
                "anchor_count INTEGER NOT NULL CHECK(anchor_count>=0)) WITHOUT ROWID;");
            !anchor_state)
            return anchor_state;
        if (const auto node_views = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_node_view_v3("
                "psm_generation_id TEXT NOT NULL,function_key TEXT NOT NULL,"
                "node_kind TEXT NOT NULL CHECK(node_kind IN ('value','operation','global_memory','implicit_entry_port'))," 
                "local_id TEXT NOT NULL,group_id INTEGER NOT NULL CHECK(group_id>=0),"
                "PRIMARY KEY(psm_generation_id,function_key,node_kind,local_id,group_id)) WITHOUT ROWID;");
            !node_views)
            return node_views;
        if (const auto node_view_state = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_node_view_state_v3("
                "psm_generation_id TEXT PRIMARY KEY,state TEXT NOT NULL CHECK(state IN ('staging','complete'))," 
                "node_view_count INTEGER NOT NULL CHECK(node_view_count>=0)) WITHOUT ROWID;");
            !node_view_state)
            return node_view_state;
        if (const auto contexts = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_context_v1("
                "psm_generation_id TEXT NOT NULL,context_id INTEGER NOT NULL CHECK(context_id>=0),"
                "payload_json TEXT NOT NULL,PRIMARY KEY(psm_generation_id,context_id)) WITHOUT ROWID;");
            !contexts)
            return contexts;
        if (const auto context_state = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_context_state_v1("
                "psm_generation_id TEXT PRIMARY KEY,state TEXT NOT NULL CHECK(state IN ('staging','complete'))," 
                "context_count INTEGER NOT NULL CHECK(context_count>=0)) WITHOUT ROWID;");
            !context_state)
            return context_state;
        if (const auto frontiers = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_frontier_v1("
                "psm_generation_id TEXT NOT NULL,frontier_index INTEGER NOT NULL CHECK(frontier_index>=0),"
                "function_key TEXT NOT NULL,group_id INTEGER,reason TEXT NOT NULL,payload_json TEXT NOT NULL,"
                "PRIMARY KEY(psm_generation_id,frontier_index)) WITHOUT ROWID;");
            !frontiers)
            return frontiers;
        if (const auto frontier_by_function = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_psm_frontier_by_function_v1 "
                "ON program_analysis_psm_frontier_v1(psm_generation_id,function_key,frontier_index);");
            !frontier_by_function)
            return frontier_by_function;
        if (const auto frontier_by_group = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_psm_frontier_by_group_v1 "
                "ON program_analysis_psm_frontier_v1(psm_generation_id,group_id,frontier_index);");
            !frontier_by_group)
            return frontier_by_group;
        if (const auto frontier_by_reason = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_psm_frontier_by_reason_v1 "
                "ON program_analysis_psm_frontier_v1(psm_generation_id,reason,frontier_index);");
            !frontier_by_reason)
            return frontier_by_reason;
        if (const auto frontier_state = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_frontier_state_v1("
                "psm_generation_id TEXT PRIMARY KEY,state TEXT NOT NULL CHECK(state IN ('staging','complete'))," 
                "frontier_count INTEGER NOT NULL CHECK(frontier_count>=0)) WITHOUT ROWID;");
            !frontier_state)
            return frontier_state;
        if (const auto dispatch = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_dispatch_v1("
                "psm_generation_id TEXT NOT NULL,function_key TEXT NOT NULL,callsite_anchor TEXT NOT NULL,"
                "operation_local_id TEXT NOT NULL,payload_json TEXT NOT NULL,"
                "PRIMARY KEY(psm_generation_id,function_key,callsite_anchor)) "
                "WITHOUT ROWID;");
            !dispatch)
            return dispatch;
        if (const auto dispatch_operation_index = connection_->execute(
                "CREATE UNIQUE INDEX IF NOT EXISTS idx_program_analysis_psm_dispatch_operation_v1 "
                "ON program_analysis_psm_dispatch_v1(psm_generation_id,function_key,operation_local_id);");
            !dispatch_operation_index)
            return dispatch_operation_index;
        if (const auto tag_assignments = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_tag_assignment_v1("
                "psm_generation_id TEXT NOT NULL,assignment_index INTEGER NOT NULL CHECK(assignment_index>=0),"
                "tag TEXT NOT NULL CHECK(length(tag)>0),semantic_domain INTEGER NOT NULL CHECK(semantic_domain>=0),"
                "context_id INTEGER NOT NULL CHECK(context_id>=0),strength INTEGER NOT NULL CHECK(strength BETWEEN 0 AND 3),"
                "PRIMARY KEY(psm_generation_id,assignment_index)) WITHOUT ROWID;");
            !tag_assignments)
            return tag_assignments;
        if (const auto tag_index = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_psm_tag_assignment_by_label_v1 "
                "ON program_analysis_psm_tag_assignment_v1(psm_generation_id,tag,assignment_index);");
            !tag_index)
            return tag_index;
        if (const auto tag_state = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_tag_assignment_state_v1("
                "psm_generation_id TEXT PRIMARY KEY,state TEXT NOT NULL CHECK(state IN ('staging','complete'))," 
                "assignment_count INTEGER NOT NULL CHECK(assignment_count>=0)) WITHOUT ROWID;");
            !tag_state)
            return tag_state;
        if (const auto relations = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_group_relation_v1("
                "psm_generation_id TEXT NOT NULL,group_id INTEGER NOT NULL CHECK(group_id>=0),"
                "related_group_id INTEGER NOT NULL CHECK(related_group_id>=0 AND related_group_id<>group_id),"
                "PRIMARY KEY(psm_generation_id,group_id,related_group_id)) WITHOUT ROWID;");
            !relations)
            return relations;
        if (const auto semantic_relations = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_semantic_relation_v2("
                "psm_generation_id TEXT NOT NULL,relation_index INTEGER NOT NULL CHECK(relation_index>=0),"
                "source_function_key TEXT NOT NULL,source_node_kind TEXT NOT NULL,source_local_id TEXT NOT NULL,"
                "destination_function_key TEXT NOT NULL,destination_node_kind TEXT NOT NULL,destination_local_id TEXT NOT NULL,"
                "relation_kind INTEGER NOT NULL CHECK(relation_kind>=0 AND relation_kind<=255),"
                "payload_json TEXT NOT NULL,PRIMARY KEY(psm_generation_id,relation_index)) WITHOUT ROWID;");
            !semantic_relations)
            return semantic_relations;
        if (const auto source_index = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_psm_semantic_relation_source_v2 "
                "ON program_analysis_psm_semantic_relation_v2(psm_generation_id,source_function_key,"
                "source_node_kind,source_local_id,relation_kind,relation_index);");
            !source_index)
            return source_index;
        if (const auto destination_index = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_psm_semantic_relation_destination_v2 "
                "ON program_analysis_psm_semantic_relation_v2(psm_generation_id,destination_function_key,"
                "destination_node_kind,destination_local_id,relation_kind,relation_index);");
            !destination_index)
            return destination_index;
        if (const auto semantic_relation_state = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_semantic_relation_state_v2("
                "psm_generation_id TEXT PRIMARY KEY,state TEXT NOT NULL CHECK(state IN ('staging','complete'))," 
                "relation_count INTEGER NOT NULL CHECK(relation_count>=0),"
                "proof_count INTEGER NOT NULL CHECK(proof_count>=0)) WITHOUT ROWID;");
            !semantic_relation_state)
            return semantic_relation_state;
        if (const auto semantic_proofs = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_psm_semantic_proof_v1("
                "psm_generation_id TEXT NOT NULL,relation_index INTEGER NOT NULL CHECK(relation_index>=0),"
                "proof_index INTEGER NOT NULL CHECK(proof_index>=0),payload_json TEXT NOT NULL,"
                "PRIMARY KEY(psm_generation_id,relation_index,proof_index)) WITHOUT ROWID;");
            !semantic_proofs)
            return semantic_proofs;
        if (const auto semantic_proof_index = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_psm_semantic_proof_page_v1 "
                "ON program_analysis_psm_semantic_proof_v1(psm_generation_id,relation_index,proof_index);");
            !semantic_proof_index)
            return semantic_proof_index;
        if (const auto by_dfg = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_psm_by_dfg_v1 "
                "ON program_analysis_psm_generation_v1(dfg_generation_id,generation_id);");
            !by_dfg)
            return by_dfg;
        if (const auto active_psm = connection_->execute(
            "CREATE TABLE IF NOT EXISTS program_analysis_active_psm_v1("
            "singleton INTEGER PRIMARY KEY CHECK(singleton=1),psm_generation_id TEXT NOT NULL,"
            "publication_revision INTEGER NOT NULL CHECK(publication_revision>0)) WITHOUT ROWID;");
            !active_psm)
            return active_psm;
        if (const auto bundles = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_bundle_v1("
                "bundle_id TEXT PRIMARY KEY,dfg_generation_id TEXT NOT NULL,psm_generation_id TEXT NOT NULL,"
                "source_revision INTEGER NOT NULL CHECK(source_revision>0)) WITHOUT ROWID;");
            !bundles)
            return bundles;
        if (const auto publication_order = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_bundle_publication_order_v1("
                "publication_order INTEGER PRIMARY KEY AUTOINCREMENT,bundle_id TEXT NOT NULL UNIQUE);");
            !publication_order)
            return publication_order;
        if (const auto by_dfg = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_bundle_by_dfg_v1 "
                "ON program_analysis_bundle_v1(dfg_generation_id,source_revision,bundle_id);");
            !by_dfg)
            return by_dfg;
        if (const auto active_bundle = connection_->execute(
            "CREATE TABLE IF NOT EXISTS program_analysis_active_bundle_v1("
            "singleton INTEGER PRIMARY KEY CHECK(singleton=1),bundle_id TEXT NOT NULL,"
            "publication_revision INTEGER NOT NULL CHECK(publication_revision>0)) WITHOUT ROWID;");
            !active_bundle)
            return active_bundle;
        if (const auto reader_pins = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_bundle_reader_pin_v1("
                "pin_id INTEGER PRIMARY KEY AUTOINCREMENT,bundle_id TEXT NOT NULL,owner_id TEXT NOT NULL,"
                "created_at_unix_ms INTEGER NOT NULL CHECK(created_at_unix_ms>0),"
                "expires_at_unix_ms INTEGER NOT NULL CHECK(expires_at_unix_ms>created_at_unix_ms),"
                "publication_revision INTEGER NOT NULL CHECK(publication_revision>0));");
            !reader_pins)
            return reader_pins;
        if (const auto reader_grace = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_bundle_reader_grace_v1("
                "bundle_id TEXT PRIMARY KEY,last_expiry_at_unix_ms INTEGER NOT NULL "
                "CHECK(last_expiry_at_unix_ms>0)) WITHOUT ROWID;");
            !reader_grace)
            return reader_grace;
        if (const auto by_bundle = connection_->execute(
                "CREATE INDEX IF NOT EXISTS idx_program_analysis_reader_pin_bundle_expiry_v1 "
                "ON program_analysis_bundle_reader_pin_v1(bundle_id,expires_at_unix_ms,pin_id);");
            !by_bundle)
            return by_bundle;
        if (const auto by_expiry = connection_->execute(
            "CREATE INDEX IF NOT EXISTS idx_program_analysis_reader_pin_expiry_v1 "
            "ON program_analysis_bundle_reader_pin_v1(expires_at_unix_ms,pin_id);");
            !by_expiry)
            return by_expiry;
        if (const auto retirement = connection_->execute(
            "CREATE TABLE IF NOT EXISTS program_analysis_bundle_retirement_v1("
            "retirement_id INTEGER PRIMARY KEY AUTOINCREMENT,bundle_id TEXT NOT NULL UNIQUE,"
            "dfg_generation_id TEXT NOT NULL,psm_generation_id TEXT NOT NULL,"
            "publication_order INTEGER NOT NULL CHECK(publication_order>0),"
            "source_revision INTEGER NOT NULL CHECK(source_revision>0),"
            "state TEXT NOT NULL CHECK(state IN ('catalog_detached','psm_snapshot_cleanup','psm_snapshot_reclaimed',"
            "'psm_snapshot_shared','psm_snapshot_absent','psm_index_cleanup','psm_index_reclaimed',"
            "'dfg_cleanup','dfg_artifacts_reclaimed',"
            "'dfg_retained_shared','dfg_retained_psm_metadata'))," 
            "created_at_unix_ms INTEGER NOT NULL CHECK(created_at_unix_ms>0));");
            !retirement)
            return retirement;
        if (const auto product_fences = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_product_retirement_fence_v1("
                "product_kind TEXT NOT NULL CHECK(product_kind IN ('dfg','psm')),product_id TEXT NOT NULL,"
                "retirement_id INTEGER NOT NULL CHECK(retirement_id>0),"
                "created_at_unix_ms INTEGER NOT NULL CHECK(created_at_unix_ms>0),"
                "PRIMARY KEY(product_kind,product_id)) WITHOUT ROWID;");
            !product_fences)
            return product_fences;
        if (const auto retirement_index = connection_->execute(
            "CREATE INDEX IF NOT EXISTS idx_program_analysis_retirement_state_v1 "
            "ON program_analysis_bundle_retirement_v1(state,retirement_id);");
            !retirement_index)
            return retirement_index;
        return connection_->execute(
            "CREATE INDEX IF NOT EXISTS idx_program_analysis_product_retirement_owner_v1 "
            "ON program_analysis_product_retirement_fence_v1(retirement_id,product_kind,product_id);");
    }

    /// Writes and activates one product manifest inside the caller's existing catalog transaction.
    [[nodiscard]] core::Result<std::uint64_t> activate_analysis_bundle(
        std::string_view dfg_generation_id, std::uint64_t source_revision,
        std::optional<std::string_view> psm_generation_id) {
        if (!valid_generation_id(dfg_generation_id) || !valid_sqlite_integer(source_revision) || source_revision == 0U ||
            (psm_generation_id && !valid_generation_id(*psm_generation_id)))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Analysis bundle identity is invalid"));
        const std::string psm_id = psm_generation_id ? std::string{*psm_generation_id} : std::string{};
        const auto bundle_id = "bundle-" + core::sha256_digest_hex(
            std::string{dfg_generation_id} + ":" + psm_id + ":" + std::to_string(source_revision) +
            ":analysis-bundle-v1");
        const auto retired = connection_->query_text_rows(
            "SELECT retirement_id FROM program_analysis_bundle_retirement_v1 WHERE bundle_id=? LIMIT 1;",
            std::array<std::string, 1U>{bundle_id});
        if (!retired)
            return std::unexpected(retired.error());
        if (!retired->empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Analysis bundle is retired and cannot be republished while its cleanup journal is pending"));
        const auto fenced_product = connection_->query_text_rows(
            "SELECT product_kind FROM program_analysis_product_retirement_fence_v1 WHERE "
            "(product_kind='dfg' AND product_id=?) OR (product_kind='psm' AND product_id=?);",
            std::array<std::string, 2U>{std::string{dfg_generation_id}, psm_id});
        if (!fenced_product)
            return std::unexpected(fenced_product.error());
        if (!fenced_product->empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "An analysis product is retired and cannot be republished after its payload cleanup began"));
        const std::array<std::string, 4U> bundle_values{
            bundle_id, std::string{dfg_generation_id}, psm_id, std::to_string(source_revision)};
        const auto inserted = connection_->execute_cached(
            "INSERT INTO program_analysis_bundle_v1(bundle_id,dfg_generation_id,psm_generation_id,source_revision) "
            "VALUES(?,?,?,?) ON CONFLICT(bundle_id) DO NOTHING;",
            bundle_values);
        if (!inserted)
            return std::unexpected(inserted.error());
        const auto existing = connection_->query_text_rows(
            "SELECT dfg_generation_id,psm_generation_id,source_revision FROM program_analysis_bundle_v1 "
            "WHERE bundle_id=?;",
            std::array<std::string, 1U>{bundle_id});
        if (!existing || existing->size() != 1U || existing->front().size() != 3U ||
            !std::ranges::equal(existing->front(),
                                std::array<std::string, 3U>{bundle_values[1], bundle_values[2], bundle_values[3]}))
            return std::unexpected(existing ? core::Error::make(core::DiagnosticCode::conflict,
                                                                "Analysis bundle identity was reused for different products")
                                            : existing.error());
        if (const auto ordered = connection_->execute_cached(
                "INSERT INTO program_analysis_bundle_publication_order_v1(bundle_id) VALUES(?) "
                "ON CONFLICT(bundle_id) DO NOTHING;",
                std::array<std::string, 1U>{bundle_id});
            !ordered)
            return std::unexpected(ordered.error());
        const auto current = connection_->query_text_rows(
            "SELECT bundle_id FROM program_analysis_active_bundle_v1 WHERE singleton=1;");
        if (!current)
            return std::unexpected(current.error());
        if (current->empty() || current->front().size() != 1U || current->front()[0] != bundle_id) {
            const auto swapped = connection_->execute_cached(
                "INSERT INTO program_analysis_active_bundle_v1(singleton,bundle_id,publication_revision) "
                "VALUES(1,?,1) ON CONFLICT(singleton) DO UPDATE SET bundle_id=excluded.bundle_id,"
                "publication_revision=program_analysis_active_bundle_v1.publication_revision+1;",
                std::array<std::string, 1U>{bundle_id});
            if (!swapped)
                return std::unexpected(swapped.error());
        }
        const auto active = connection_->query_text_rows(
            "SELECT publication_revision FROM program_analysis_active_bundle_v1 WHERE singleton=1;");
        if (!active || active->size() != 1U || active->front().size() != 1U)
            return std::unexpected(active ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                               "Active analysis bundle pointer is malformed")
                                          : active.error());
        return parse_u64(active->front()[0]);
    }

    /// Removes one incomplete SQL transaction after the caller has captured its specific diagnostic.
    void rollback() noexcept {
        static_cast<void>(connection_->execute("ROLLBACK;"));
    }

    /// Extracts canonical address coordinates from a stable `<entity>@<space>:<decimal-offset>` function key.
    /// Some catalog-focused tests use opaque sample keys; those rows remain queryable by identity but are omitted
    /// from the address index until a real canonical FunctionKey is available.
    [[nodiscard]] static std::optional<std::pair<std::string, std::string>> stable_function_entry(
        std::string_view key) {
        const auto at = key.rfind('@');
        const auto colon = key.rfind(':');
        if (at == std::string_view::npos || colon == std::string_view::npos || at == 0U || colon <= at + 1U ||
            colon + 1U >= key.size())
            return std::nullopt;
        const auto space = key.substr(at + 1U, colon - at - 1U);
        const auto offset_text = key.substr(colon + 1U);
        std::uint64_t offset{};
        const auto [end, error] = std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), offset);
        if (error != std::errc{} || end != offset_text.data() + offset_text.size() ||
            std::to_string(offset) != offset_text)
            return std::nullopt;
        return std::pair{std::string{space}, std::string{offset_text}};
    }

    [[nodiscard]] static bool valid_generation_id(std::string_view value) noexcept {
        return !value.empty() && value.size() <= 256U &&
               std::ranges::all_of(value, [](char ch) {
                   return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') ||
                          ch == '-' || ch == '_' || ch == '.';
               });
    }

    [[nodiscard]] static bool valid_locator(std::string_view locator) noexcept {
        return locator.size() == 64U && std::ranges::all_of(locator, [](char ch) {
                   return (ch >= 'a' && ch <= 'f') || (ch >= '0' && ch <= '9');
               });
    }

    [[nodiscard]] static bool valid_psm_snapshot_locator(std::string_view locator) noexcept {
        constexpr std::string_view prefix{"psm-snapshot-sha256-v1-"};
        return locator.starts_with(prefix) && locator.size() == prefix.size() + 64U &&
               std::ranges::all_of(locator.substr(prefix.size()), [](char ch) {
                   return (ch >= 'a' && ch <= 'f') || (ch >= '0' && ch <= '9');
               });
    }

    [[nodiscard]] static bool valid_sqlite_integer(std::uint64_t value) noexcept {
        return value <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    }

    /// Returns a positive Unix millisecond time that can be persisted in SQLite's signed integer domain.
    [[nodiscard]] static std::optional<std::int64_t> current_unix_time_ms() noexcept {
        const auto count = std::chrono::duration_cast<std::chrono::milliseconds>(
                               std::chrono::system_clock::now().time_since_epoch())
                               .count();
        if (count <= 0)
            return std::nullopt;
        return static_cast<std::int64_t>(count);
    }

    [[nodiscard]] static std::string_view availability_name(DfgFunctionAvailability availability) noexcept {
        switch (availability) {
        case DfgFunctionAvailability::built: return "built";
        case DfgFunctionAvailability::external: return "external";
        case DfgFunctionAvailability::unavailable: return "unavailable";
        }
        return "unavailable";
    }

    [[nodiscard]] static core::Result<DfgFunctionAvailability> parse_availability(std::string_view value) {
        if (value == "built") return DfgFunctionAvailability::built;
        if (value == "external") return DfgFunctionAvailability::external;
        if (value == "unavailable") return DfgFunctionAvailability::unavailable;
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "DFG function availability has an unknown tag"));
    }

    [[nodiscard]] static core::Result<std::uint64_t> parse_u64(std::string_view text) {
        std::uint64_t value{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (error != std::errc{} || end != text.data() + text.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Program-analysis catalog contains an invalid integer"));
        return value;
    }

    /// Decodes one durable bundle-retirement row and rejects invalid identities before cleanup can inspect it.
    [[nodiscard]] static core::Result<AnalysisBundleRetirement> decode_bundle_retirement_row(
        const std::vector<std::string>& row) {
        constexpr std::array<std::string_view, 11U> supported_states{
            "catalog_detached", "psm_snapshot_cleanup", "psm_snapshot_reclaimed", "psm_snapshot_shared",
            "psm_snapshot_absent",
            "psm_index_cleanup", "psm_index_reclaimed", "dfg_cleanup", "dfg_artifacts_reclaimed",
            "dfg_retained_shared", "dfg_retained_psm_metadata"};
        if (row.size() != 7U || !valid_generation_id(row[1]) || !valid_generation_id(row[2]) ||
            (!row[3].empty() && !valid_generation_id(row[3])) ||
            std::ranges::find(supported_states, row[6]) == supported_states.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Analysis bundle retirement row has an invalid shape"));
        const auto retirement_id = parse_u64(row[0]);
        const auto publication_order = parse_u64(row[4]);
        const auto source_revision = parse_u64(row[5]);
        if (!retirement_id || !publication_order || !source_revision || retirement_id.value() == 0U ||
            publication_order.value() == 0U || source_revision.value() == 0U)
            return std::unexpected(!retirement_id ? retirement_id.error()
                                        : !publication_order ? publication_order.error()
                                        : !source_revision ? source_revision.error()
                                        : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                            "Analysis bundle retirement row contains a zero identity"));
        std::optional<std::string> psm_generation_id;
        if (!row[3].empty())
            psm_generation_id = row[3];
        return AnalysisBundleRetirement{retirement_id.value(), row[1], row[2], std::move(psm_generation_id),
                                        publication_order.value(), source_revision.value(), row[6]};
    }

    /// Parses one normalized field row; `column_offset` is one when a reverse-anchor query prepends group_id.
    [[nodiscard]] static core::Result<PsmFieldIndexRow> decode_psm_field_index_row(
        const std::vector<std::string>& row, std::size_t column_offset, std::uint32_t fallback_group_id) {
        if (row.size() != column_offset + 19U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "PSM field-index page contains a malformed row"));
        const auto parse_i64 = [](std::string_view text) -> core::Result<std::int64_t> {
            std::int64_t value{};
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (error != std::errc{} || end != text.data() + text.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "PSM field-index page contains an invalid signed integer"));
            return value;
        };
        const auto parse_optional_u32 = [](std::string_view text) -> core::Result<std::optional<std::uint32_t>> {
            if (text.empty()) return std::optional<std::uint32_t>{};
            const auto parsed = parse_u64(text);
            if (!parsed || parsed.value() > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(parsed ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                  "PSM field bit-range coordinate is out of range")
                                              : parsed.error());
            return std::optional<std::uint32_t>{static_cast<std::uint32_t>(parsed.value())};
        };
        const auto column = [column_offset](std::size_t index) { return index + column_offset; };
        const auto group = column_offset == 0U ? core::Result<std::uint64_t>{fallback_group_id}
                                               : parse_u64(row[0]);
        const auto field_index = parse_u64(row[column(0)]);
        const auto offset = parse_i64(row[column(1)]);
        const auto width = parse_u64(row[column(2)]);
        const auto begin = parse_optional_u32(row[column(3)]);
        const auto end = parse_optional_u32(row[column(4)]);
        const auto stride = row[column(6)].empty()
            ? core::Result<std::optional<std::int64_t>>{std::optional<std::int64_t>{}}
            : [&]() -> core::Result<std::optional<std::int64_t>> {
                const auto parsed = parse_i64(row[column(6)]);
                if (!parsed) return std::unexpected(parsed.error());
                return std::optional<std::int64_t>{parsed.value()};
            }();
        const auto operation_local_id = parse_u64(row[column(11)]);
        const auto content_node_kind = row[column(13)].empty()
            ? core::Result<std::optional<std::uint64_t>>{std::optional<std::uint64_t>{}}
            : [&]() -> core::Result<std::optional<std::uint64_t>> {
                const auto parsed = parse_u64(row[column(13)]);
                if (!parsed) return std::unexpected(parsed.error());
                return std::optional<std::uint64_t>{parsed.value()};
            }();
        const auto content_local_id = parse_u64(row[column(14)]);
        const auto strength = parse_u64(row[column(16)]);
        const auto context = parse_u64(row[column(17)]);
        if (!group || group.value() > std::numeric_limits<std::uint32_t>::max() || !field_index || !offset ||
            !width || !begin || !end || !stride || !operation_local_id || !content_node_kind ||
            !content_local_id || !strength || !context || row[column(10)].empty() ||
            (content_node_kind->has_value() != !row[column(12)].empty()) ||
            (content_node_kind->has_value() != !row[column(9)].empty()) ||
            field_index.value() > std::numeric_limits<std::uint32_t>::max() ||
            width.value() > std::numeric_limits<std::uint32_t>::max() ||
            strength.value() > std::numeric_limits<std::uint8_t>::max() ||
            context.value() > std::numeric_limits<std::uint32_t>::max() ||
            (content_node_kind->has_value() &&
             **content_node_kind > 3U) ||
            (row[column(18)] != "0" && row[column(18)] != "1"))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "PSM field-index page contains an invalid coordinate"));
        return PsmFieldIndexRow{
            static_cast<std::uint32_t>(group.value()), static_cast<std::uint32_t>(field_index.value()), offset.value(),
            static_cast<std::uint32_t>(width.value()), *begin, *end, row[column(5)], *stride, row[column(7)],
            row[column(8)], row[column(9)], 0U, operation_local_id.value(), std::nullopt,
            content_node_kind->has_value()
                ? std::optional<std::uint8_t>{static_cast<std::uint8_t>(**content_node_kind)}
                : std::nullopt,
            content_local_id.value(), row[column(10)], row[column(12)], row[column(15)],
            static_cast<std::uint8_t>(strength.value()), static_cast<std::uint32_t>(context.value()),
            row[column(18)] == "1"};
    }

    [[nodiscard]] static std::unexpected<core::Error> fail(telemetry::Span& span, std::string_view stage,
                                                           core::Error error) {
        span.attribute("recode.program_analysis.catalog.failure_stage", stage);
        span.fail(error, stage);
        telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis", "catalog", error);
        return std::unexpected(std::move(error));
    }

    std::shared_ptr<storage::SqliteConnection> connection_;
    std::string project_id_;
    mutable std::mutex mutex_;
};

} // namespace recode::runtime::program_analysis
