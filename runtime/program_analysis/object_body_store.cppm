// Module purpose: Adapts Global DFG's immutable canonical-input body contract to the project's checked ObjectStore
// and a small indexed reference table in projection.sqlite.
export module recode.runtime.program_analysis.object_body_store;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.objects.identity;
import recode.runtime.storage.sqlite_connection;
import recode.core.contracts.global_dfg;
import recode.service.global_dfg.snapshot_codec;

export namespace recode::runtime::program_analysis {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
namespace objects = recode::runtime::storage::objects;
namespace storage = recode::runtime::storage;
namespace contracts = recode::core::contracts;

/// Stable function-qualified reference to one immutable canonical Low P-code body revision.
struct GlobalDfgFunctionBodyRecordRef final {
    /// Opaque immutable ObjectStore locator used by the Global DFG reload path.
    std::string locator;
    /// Graph/body revision embedded in the canonical record.
    std::uint64_t body_revision{};
    /// Function-local source-body revision captured before the graph builder assigns a graph revision.
    std::uint64_t source_body_revision{};
};

/// One stable function identity and its newest immutable canonical body record.
struct GlobalDfgFunctionBodyCatalogEntry final {
    /// Canonical service key ordered for keyset paging.
    std::string function_key;
    /// Indexed latest graph/source revision and ObjectStore locator.
    GlobalDfgFunctionBodyRecordRef record;
};

/// Bounded page over latest-per-function body references.
struct GlobalDfgFunctionBodyCatalogPage final {
    /// At most the requested number of latest function body references.
    std::vector<GlobalDfgFunctionBodyCatalogEntry> entries;
    /// Exclusive canonical key for the next page, absent at end of catalog.
    std::optional<std::string> next_function_key;
    /// True when a bounded look-ahead row proves that another page exists.
    bool has_more{};
};

/// Fencing identity for a canonical body-object write owned by a durable DFG generation attempt.
struct GlobalDfgBodyWriteFence final {
    std::string generation_id;
    std::uint64_t writer_fence{};
    std::string writer_owner;
};

/// Summary for a bounded pass over canonical body objects left by obsolete DFG writer fences.
struct GlobalDfgBodyOrphanReconciliationSummary final {
    std::uint64_t object_reference_index_rows_backfilled{};
    std::uint64_t candidates_examined{};
    std::uint64_t packs_removed{};
    std::uint64_t reachable_objects_kept{};
    std::uint64_t active_writers_deferred{};
    bool object_reference_index_ready{};
};

/// Reconstructs one cold local graph from its checked canonical body record through the existing DFG builder.
/// @param body_store Durable source of canonical Low P-code records.
/// @param service Existing canonical Global DFG service receiving the rebuilt graph.
/// @param entry One indexed function/revision row returned by the body-store catalog.
/// @return Immutable local graph handle after record identity/revision validation.
/// @errors Returns corruption/conflict for catalog-to-object mismatch, or the original builder diagnostic.
[[nodiscard]] core::Result<std::shared_ptr<const contracts::GlobalDfgLocalGraph>>
restore_global_dfg_function_body(const contracts::IGlobalDfgFunctionBodyStore& body_store,
                                 contracts::IGlobalDataFlowService& service,
                                 const GlobalDfgFunctionBodyCatalogEntry& entry) {
    telemetry::Span span{"program_analysis.dfg_body_store.restore_graph", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "program_analysis"};
    span.attribute("recode.program_analysis.dfg_body.graph_revision",
                   static_cast<std::int64_t>(entry.record.body_revision));
    span.attribute("recode.program_analysis.dfg_body.source_revision",
                   static_cast<std::int64_t>(entry.record.source_body_revision));
    if (entry.function_key.empty() || entry.record.body_revision == 0U ||
        entry.record.source_body_revision == 0U) {
        auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                       "Global DFG restore requires a complete indexed function-body reference");
        span.fail(error, "validate_restore_reference");
        return std::unexpected(std::move(error));
    }
    const auto encoded = body_store.read_function_body_record(entry.record.locator, true);
    if (!encoded) {
        span.fail(encoded.error(), "read_canonical_body");
        return std::unexpected(encoded.error());
    }
    auto input = recode::services::global_dfg::decode_global_dfg_function_input(*encoded);
    if (!input) {
        span.fail(input.error(), "decode_canonical_body");
        return std::unexpected(input.error());
    }
    const auto actual_key = input->function.key.entity.value() + "@" + input->function.key.entry.space.name() + ":" +
                            std::to_string(input->function.key.entry.offset);
    if (actual_key != entry.function_key || input->body_revision != entry.record.body_revision) {
        auto error = core::Error::make(
            core::DiagnosticCode::conflict,
            "Global DFG body record does not match its indexed function identity and graph revision");
        span.fail(error, "validate_restore_record_identity");
        return std::unexpected(std::move(error));
    }
    const auto restored = service.restore_function_at_revision(*input, entry.record.body_revision,
                                                                entry.record.source_body_revision);
    if (!restored) {
        span.fail(restored.error(), "rebuild_local_graph");
        return std::unexpected(restored.error());
    }
    if (!*restored || (*restored)->function != input->function.key) {
        auto error = core::Error::make(core::DiagnosticCode::resource_mismatch,
                                       "Global DFG builder restored a graph for a different function identity");
        span.fail(error, "validate_restored_graph");
        return std::unexpected(std::move(error));
    }
    span.attribute("recode.program_analysis.dfg_body.operation_count",
                   static_cast<std::int64_t>((*restored)->operations.size()));
    span.attribute("recode.program_analysis.dfg_body.restored_graph_revision",
                   static_cast<std::int64_t>((*restored)->graph_version));
    span.result("restored");
    return *restored;
}

/// Stores one bounded Global DFG input record in ObjectStore and indexes its logical revision locator in SQLite.
/// Physical objects are immutable and may be orphaned if publication stops before the catalog mapping is committed.
/// Runtime generation writes are fenced and journaled before ObjectStore publication; indexed reverse references
/// make later orphan recovery selective without scanning the full canonical-body catalog.
class ObjectStoreGlobalDfgFunctionBodyStore final : public contracts::IGlobalDfgFunctionBodyStore {
public:
    /// Maximum encoded body record accepted from the canonical Global DFG codec.
    static constexpr std::size_t maximum_record_bytes = 128U * 1024U * 1024U;
    /// Stable object namespace separating canonical Global DFG inputs from all other project artifacts.
    static constexpr std::string_view object_namespace{"global-dfg-function-body"};
    /// Version of the canonical body-record envelope stored under this namespace.
    static constexpr std::uint32_t object_schema_version{1U};

    /// Temporarily binds synchronous Global DFG body writes on the current thread to a durable generation writer.
    class ScopedWriterFence final {
    public:
        ScopedWriterFence(const ScopedWriterFence&) = delete;
        ScopedWriterFence& operator=(const ScopedWriterFence&) = delete;
        ScopedWriterFence& operator=(ScopedWriterFence&&) = delete;

        ScopedWriterFence(ScopedWriterFence&& other) noexcept
            : previous_owner_{other.previous_owner_}, previous_fence_{std::move(other.previous_fence_)},
              active_{std::exchange(other.active_, false)} {}

        ~ScopedWriterFence() {
            if (!active_)
                return;
            active_writer_fence_ = std::move(previous_fence_);
            active_writer_owner_ = previous_owner_;
        }

    private:
        friend class ObjectStoreGlobalDfgFunctionBodyStore;

        ScopedWriterFence(ObjectStoreGlobalDfgFunctionBodyStore* owner, GlobalDfgBodyWriteFence fence)
            : previous_owner_{active_writer_owner_}, previous_fence_{std::move(active_writer_fence_)} {
            active_writer_owner_ = owner;
            active_writer_fence_ = std::move(fence);
        }

        ObjectStoreGlobalDfgFunctionBodyStore* previous_owner_{};
        std::optional<GlobalDfgBodyWriteFence> previous_fence_;
        bool active_{true};
    };

    /// Establishes the generation fence consumed by body writes made synchronously during the guarded scope.
    [[nodiscard]] core::Result<ScopedWriterFence> scoped_writer_fence(std::string_view generation_id,
                                                                      std::uint64_t writer_fence,
                                                                      std::string_view writer_owner) {
        if (generation_id.empty() || generation_id.size() > 256U || writer_owner.empty() ||
            writer_owner.size() > 256U || writer_fence == 0U ||
            writer_fence > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "DFG body write fence has invalid identity metadata"));
        return ScopedWriterFence{this, GlobalDfgBodyWriteFence{std::string{generation_id}, writer_fence,
                                                               std::string{writer_owner}}};
    }

    /// Opens the reference catalog and ensures its bounded key lookup exists.
    /// @param object_store Project-local immutable object store.
    /// @param catalog_connection Secondary connection to the already-open project projection.
    /// @return Shared body store, or a diagnostic if either dependency or its catalog schema is unavailable.
    [[nodiscard]] static core::Result<std::shared_ptr<ObjectStoreGlobalDfgFunctionBodyStore>>
    open(std::shared_ptr<objects::ObjectStore> object_store,
         std::shared_ptr<storage::SqliteConnection> catalog_connection) {
        if (!object_store || !catalog_connection)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Global DFG body storage requires the project ObjectStore and an open projection connection"));
        auto result = std::shared_ptr<ObjectStoreGlobalDfgFunctionBodyStore>(
            new ObjectStoreGlobalDfgFunctionBodyStore{std::move(object_store), std::move(catalog_connection)});
        if (const auto initialized = result->initialize_catalog(); !initialized)
            return std::unexpected(initialized.error());
        return result;
    }

    /// Publishes an immutable canonical record, then atomically makes its logical locator readable in SQLite.
    /// @param locator Function-revision locator supplied by the Global DFG service.
    /// @param encoded_record Canonical codec record, including its service-level checksum.
    /// @param aggregate_telemetry Suppresses per-record spans during bulk publication.
    /// @return Success when this exact locator-to-object mapping is durable.
    /// @errors Returns invalid_argument for malformed/oversized inputs, conflict for locator reuse, and storage
    ///         diagnostics for ObjectStore or SQLite failures.
    [[nodiscard]] core::Result<void> write_function_body_record(
        std::string_view locator, std::string_view encoded_record,
        bool aggregate_telemetry = false) override {
        const auto decoded = recode::services::global_dfg::decode_global_dfg_function_input(encoded_record);
        if (!decoded)
            return std::unexpected(decoded.error());
        return write_function_body_record(locator, encoded_record, stable_function_key(decoded->function.key),
                                          decoded->body_revision, decoded->body_revision, aggregate_telemetry);
    }

    /// Publishes the canonical body using function facts already known by Global DFG, avoiding a second full JSON
    /// decode at the storage boundary for large function bodies.
    [[nodiscard]] core::Result<void> write_function_body_record(
        std::string_view locator, std::string_view encoded_record, std::string_view stable_function_key,
        std::uint64_t body_revision, bool aggregate_telemetry = false) override {
        return write_function_body_record(locator, encoded_record, stable_function_key, body_revision,
                                          body_revision, aggregate_telemetry);
    }

    /// Persists source and graph revisions separately so a reopened runtime can distinguish stale source bodies from
    /// a new local graph publication over the same input.
    [[nodiscard]] core::Result<void> write_function_body_record(
        std::string_view locator, std::string_view encoded_record, std::string_view stable_function_key,
        std::uint64_t body_revision, std::uint64_t source_body_revision,
        bool aggregate_telemetry = false) override {
        telemetry::Span span{"program_analysis.dfg_body_store.write", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis", nullptr,
                             !aggregate_telemetry};
        if (!valid_locator(locator) || encoded_record.empty() || encoded_record.size() > maximum_record_bytes ||
            stable_function_key.empty() || stable_function_key.size() > 16U * 1024U || body_revision == 0U ||
            source_body_revision == 0U) {
            auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Global DFG body record has invalid identity metadata or exceeds the 128 MiB storage bound");
            return fail(span, "validate_input", std::move(error));
        }
        if (body_revision > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Global DFG body revision exceeds the SQLite signed integer range");
            return fail(span, "validate_body_revision", std::move(error));
        }
        if (source_body_revision > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Global DFG source-body revision exceeds the SQLite signed integer range");
            return fail(span, "validate_source_body_revision", std::move(error));
        }
        span.attribute("recode.program_analysis.dfg_body.record_bytes",
                       static_cast<std::int64_t>(encoded_record.size()));

        const auto* first_byte = reinterpret_cast<const std::uint8_t*>(encoded_record.data());
        const std::span<const std::uint8_t> bytes{first_byte, encoded_record.size()};
        const auto expected_reference = objects::ObjectReference{
            objects::ObjectId{core::sha256_digest_hex(bytes)}, std::string{object_namespace}, object_schema_version,
            static_cast<std::uint64_t>(encoded_record.size())};
        const auto writer_fence = active_writer_owner_ == this ? active_writer_fence_ : std::nullopt;
        if (writer_fence) {
            const auto registered = register_pending_body_object(expected_reference, *writer_fence);
            if (!registered)
                return fail(span, "journal_pending_object", registered.error());
            span.attribute("recode.program_analysis.dfg_body.pending_journaled", true);
        }
        const auto written = object_store_->write_bytes(object_namespace, object_schema_version, bytes);
        if (!written) {
            if (writer_fence) {
                const auto exists = object_store_->exists(expected_reference);
                if (exists && !*exists) {
                    if (const auto removed = remove_pending_body_object(expected_reference.object_id, *writer_fence);
                        !removed)
                        telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                                  "dfg_body_pending_cleanup_failed", removed.error());
                } else {
                    span.attribute("recode.program_analysis.dfg_body.pending_retained_after_write_failure", true);
                }
            }
            return fail(span, "publish_object", written.error());
        }
        if (written->reference.object_id != expected_reference.object_id ||
            written->reference.byte_length != expected_reference.byte_length) {
            return fail(span, "validate_object_identity",
                        core::Error::make(core::DiagnosticCode::event_corrupt,
                                          "ObjectStore returned an identity different from the journaled body record"));
        }
        span.attribute("recode.program_analysis.dfg_body.object_reused", written->reused_existing);

        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_catalog_transaction", begun.error());
        if (writer_fence) {
            if (const auto valid_fence = check_generation_fence(*writer_fence); !valid_fence) {
                rollback();
                return fail(span, "validate_writer_fence", valid_fence.error());
            }
        }
        const std::array<std::string, 1U> lookup_values{std::string{locator}};
        const auto existing = connection_->query_text_rows(
            "SELECT object_id, byte_length FROM program_analysis_global_dfg_bodies WHERE locator=?;",
            lookup_values);
        if (!existing) {
            rollback();
            return fail(span, "lookup_existing_mapping", existing.error());
        }
        if (!existing->empty()) {
            const bool same = existing->front().size() == 2U &&
                              existing->front()[0] == written->reference.object_id.value() &&
                              existing->front()[1] == std::to_string(written->reference.byte_length);
            if (!same) {
                rollback();
                auto error = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Global DFG body locator already names different immutable content",
                    "Publish a new body revision instead of replacing the existing locator.");
                return fail(span, "locator_content_conflict", std::move(error));
            }
            if (writer_fence) {
                if (const auto removed = remove_pending_body_object_in_transaction(expected_reference.object_id,
                                                                                     *writer_fence);
                    !removed) {
                    rollback();
                    return fail(span, "clear_pending_object_for_existing_mapping", removed.error());
                }
            }
            if (const auto referenced = insert_body_object_reference_in_transaction(
                    expected_reference.object_id, locator, expected_reference.byte_length);
                !referenced) {
                rollback();
                return fail(span, "index_existing_body_object_reference", referenced.error());
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return fail(span, "commit_existing_mapping", committed.error());
            }
            if (const auto indexed = index_function_body(stable_function_key, body_revision,
                                                         source_body_revision, locator); !indexed)
                return fail(span, "index_existing_function_body", indexed.error());
            span.result("reused");
            return {};
        }

        const std::array<std::string, 3U> values{std::string{locator}, written->reference.object_id.value(),
                                                 std::to_string(written->reference.byte_length)};
        const auto inserted = connection_->execute_cached(
            "INSERT INTO program_analysis_global_dfg_bodies(locator, object_id, byte_length) VALUES(?, ?, ?);",
            values);
        if (!inserted) {
            rollback();
            return fail(span, "insert_catalog_mapping", inserted.error());
        }
        if (const auto referenced = insert_body_object_reference_in_transaction(
                written->reference.object_id, locator, written->reference.byte_length);
            !referenced) {
            rollback();
            return fail(span, "index_body_object_reference", referenced.error());
        }
        const std::array<std::string, 4U> function_values{std::string{stable_function_key},
                                                         std::to_string(body_revision),
                                                         std::to_string(source_body_revision),
                                                         std::string{locator}};
        const auto indexed = connection_->execute_cached(
            "INSERT INTO program_analysis_global_dfg_function_bodies_v2(function_key, body_revision, "
            "source_body_revision, locator) VALUES(?, ?, ?, ?);",
            function_values);
        if (!indexed) {
            rollback();
            return fail(span, "index_function_body", indexed.error());
        }
        if (writer_fence) {
            if (const auto removed = remove_pending_body_object_in_transaction(expected_reference.object_id,
                                                                                 *writer_fence);
                !removed) {
                rollback();
                return fail(span, "clear_pending_object", removed.error());
            }
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_catalog_mapping", committed.error());
        }
        span.result("published");
        telemetry::log(telemetry::Severity::debug, "program_analysis",
                       "Global DFG function-body reference was published",
                       std::array{telemetry::Field{"recode.program_analysis.dfg_body.record_bytes",
                                                   static_cast<std::int64_t>(encoded_record.size())},
                                  telemetry::Field{"recode.program_analysis.dfg_body.object_reused",
                                                   written->reused_existing}});
        return {};
    }

    /// Reclaims a bounded page of body objects whose durable DFG writer fence has expired.
    /// Every candidate is revalidated under a short SQLite write transaction before physical pack deletion.
    [[nodiscard]] core::Result<GlobalDfgBodyOrphanReconciliationSummary> reconcile_fenced_orphaned_body_objects(
        std::uint32_t maximum_candidates = 128U) {
        telemetry::Span span{"program_analysis.dfg_body_store.reconcile_orphans", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (maximum_candidates == 0U || maximum_candidates > 1024U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "DFG body orphan reconciliation batch must be within 1..1024 rows");
            span.fail(error, "validate_orphan_batch_size");
            return std::unexpected(std::move(error));
        }
        GlobalDfgBodyOrphanReconciliationSummary summary;
        const auto backfill = backfill_body_object_reference_index(maximum_candidates);
        if (!backfill) {
            span.fail(backfill.error(), "backfill_body_object_reference_index");
            return std::unexpected(backfill.error());
        }
        summary.object_reference_index_rows_backfilled = backfill->rows_backfilled;
        summary.object_reference_index_ready = backfill->complete;
        span.attribute("recode.program_analysis.dfg_body.object_reference_index.ready", backfill->complete);
        span.attribute("recode.program_analysis.dfg_body.object_reference_index.backfilled_rows",
                       bounded_metric(backfill->rows_backfilled));
        if (!backfill->complete) {
            span.result("reference_index_backfill_incomplete");
            return summary;
        }
        struct Candidate final {
            std::string object_id;
            std::string byte_length;
            std::string generation_id;
            std::string writer_fence;
            std::string writer_owner;
        };
        std::vector<Candidate> candidates;
        {
            std::scoped_lock lock{mutex_};
            const std::array<std::string, 1U> limit{std::to_string(maximum_candidates)};
            const auto rows = connection_->query_text_rows(
                "SELECT pending.object_id,pending.byte_length,pending.generation_id,pending.writer_fence,"
                "pending.writer_owner FROM program_analysis_dfg_pending_body_object_v1 AS pending "
                "LEFT JOIN program_analysis_dfg_generation_v1 AS generation "
                "ON generation.generation_id=pending.generation_id "
                "WHERE generation.generation_id IS NULL OR generation.state<>'staging' OR "
                "generation.writer_fence<>pending.writer_fence OR generation.writer_owner<>pending.writer_owner "
                "ORDER BY pending.object_id,pending.generation_id,pending.writer_fence,pending.writer_owner LIMIT ?;",
                limit);
            if (!rows) {
                span.fail(rows.error(), "read_fenced_orphan_body_object");
                return std::unexpected(rows.error());
            }
            candidates.reserve(rows->size());
            for (const auto& row : *rows) {
                if (row.size() != 5U) {
                    auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                   "Pending DFG body object row has an invalid shape");
                    span.fail(error, "validate_pending_body_object_row");
                    return std::unexpected(std::move(error));
                }
                candidates.push_back(Candidate{row[0], row[1], row[2], row[3], row[4]});
            }
        }

        for (const auto& candidate : candidates) {
            std::scoped_lock lock{mutex_};
            if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
                span.fail(begun.error(), "begin_body_orphan_reconciliation");
                return std::unexpected(begun.error());
            }
            const auto current_pending = connection_->query_text_rows(
                "SELECT byte_length,writer_owner FROM program_analysis_dfg_pending_body_object_v1 "
                "WHERE object_id=? AND generation_id=? AND writer_fence=? AND writer_owner=?;",
                std::array<std::string, 4U>{candidate.object_id, candidate.generation_id, candidate.writer_fence,
                                            candidate.writer_owner});
            if (!current_pending) {
                rollback();
                span.fail(current_pending.error(), "recheck_pending_body_object");
                return std::unexpected(current_pending.error());
            }
            if (current_pending->empty()) {
                if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                    rollback();
                    span.fail(committed.error(), "commit_obsolete_body_candidate");
                    return std::unexpected(committed.error());
                }
                ++summary.candidates_examined;
                continue;
            }
            if (current_pending->size() != 1U || current_pending->front().size() != 2U ||
                current_pending->front()[0] != candidate.byte_length ||
                current_pending->front()[1] != candidate.writer_owner) {
                rollback();
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Pending DFG body object identity changed during reconciliation");
                span.fail(error, "validate_rechecked_body_object");
                return std::unexpected(std::move(error));
            }
            const auto generation = connection_->query_text_rows(
                "SELECT state,writer_fence,writer_owner FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
                std::array<std::string, 1U>{candidate.generation_id});
            if (!generation) {
                rollback();
                span.fail(generation.error(), "recheck_body_generation_fence");
                return std::unexpected(generation.error());
            }
            if (generation->size() == 1U && generation->front().size() == 3U &&
                generation->front()[0] == "staging" && generation->front()[1] == candidate.writer_fence &&
                generation->front()[2] == candidate.writer_owner) {
                if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                    rollback();
                    span.fail(committed.error(), "commit_active_body_writer_deferral");
                    return std::unexpected(committed.error());
                }
                ++summary.active_writers_deferred;
                ++summary.candidates_examined;
                continue;
            }
            const auto reachable = connection_->query_text_rows(
                "SELECT 1 FROM program_analysis_dfg_body_object_ref_v1 WHERE object_id=? LIMIT 1;",
                std::array<std::string, 1U>{candidate.object_id});
            if (!reachable) {
                rollback();
                span.fail(reachable.error(), "check_body_object_reachability");
                return std::unexpected(reachable.error());
            }
            const auto live_pending = connection_->query_text_rows(
                "SELECT 1 FROM program_analysis_dfg_pending_body_object_v1 AS pending "
                "JOIN program_analysis_dfg_generation_v1 AS generation "
                "ON generation.generation_id=pending.generation_id WHERE pending.object_id=? "
                "AND generation.state='staging' AND generation.writer_fence=pending.writer_fence "
                "AND generation.writer_owner=pending.writer_owner LIMIT 1;",
                std::array<std::string, 1U>{candidate.object_id});
            if (!live_pending) {
                rollback();
                span.fail(live_pending.error(), "check_shared_body_writer");
                return std::unexpected(live_pending.error());
            }
            if (!reachable->empty() || !live_pending->empty()) {
                const auto removed = connection_->execute_cached(
                    "DELETE FROM program_analysis_dfg_pending_body_object_v1 WHERE object_id=? AND generation_id=? "
                    "AND writer_fence=? AND writer_owner=?;",
                    std::array<std::string, 4U>{candidate.object_id, candidate.generation_id,
                                                candidate.writer_fence, candidate.writer_owner});
                if (!removed) {
                    rollback();
                    span.fail(removed.error(), "drop_redundant_body_marker");
                    return std::unexpected(removed.error());
                }
                if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                    rollback();
                    span.fail(committed.error(), "commit_retained_body_object");
                    return std::unexpected(committed.error());
                }
                if (!reachable->empty())
                    ++summary.reachable_objects_kept;
                else
                    ++summary.active_writers_deferred;
                ++summary.candidates_examined;
                continue;
            }
            const auto byte_length = parse_length(candidate.byte_length);
            if (!byte_length) {
                rollback();
                span.fail(byte_length.error(), "validate_orphan_body_object_length");
                return std::unexpected(byte_length.error());
            }
            const objects::ObjectReference reference{objects::ObjectId{candidate.object_id},
                                                      std::string{object_namespace}, object_schema_version,
                                                      *byte_length};
            const auto removed = object_store_->erase_reclaimed_analysis_object(reference);
            if (!removed) {
                rollback();
                span.fail(removed.error(), "erase_unreachable_body_object");
                return std::unexpected(removed.error());
            }
            if (const auto marker_removed = connection_->execute_cached(
                    "DELETE FROM program_analysis_dfg_pending_body_object_v1 WHERE object_id=? AND generation_id=? "
                    "AND writer_fence=? AND writer_owner=?;",
                    std::array<std::string, 4U>{candidate.object_id, candidate.generation_id,
                                                candidate.writer_fence, candidate.writer_owner});
                !marker_removed) {
                rollback();
                span.fail(marker_removed.error(), "remove_reclaimed_body_marker");
                return std::unexpected(marker_removed.error());
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                span.fail(committed.error(), "commit_reclaimed_body_marker");
                return std::unexpected(committed.error());
            }
            ++summary.candidates_examined;
            if (*removed)
                ++summary.packs_removed;
        }
        span.attribute("recode.program_analysis.dfg_body.orphan_candidates_examined",
                       bounded_metric(summary.candidates_examined));
        span.attribute("recode.program_analysis.dfg_body.orphan_packs_removed",
                       bounded_metric(summary.packs_removed));
        span.attribute("recode.program_analysis.dfg_body.orphan_reachable_kept",
                       bounded_metric(summary.reachable_objects_kept));
        span.attribute("recode.program_analysis.dfg_body.orphan_active_writers_deferred",
                       bounded_metric(summary.active_writers_deferred));
        span.result("reconciled");
        return summary;
    }

    /// Finds the newest immutable body record for one exact function identity through the SQLite index.
    /// @param function Stable entity and entry address from the project model.
    /// @return Latest catalog locator, or no value when this function has never been persisted.
    /// @errors Returns invalid_argument for an incomplete identity and projection diagnostics for corrupt rows.
    [[nodiscard]] core::Result<std::optional<GlobalDfgFunctionBodyRecordRef>> latest_function_body_record(
        const core::FunctionKey& function) const {
        telemetry::Span span{"program_analysis.dfg_body_store.lookup_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (function.entity.empty() || function.entry.space.empty()) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Global DFG body lookup requires a function entity and entry address");
            span.fail(error, "validate_function_identity");
            return std::unexpected(std::move(error));
        }
        const auto key = stable_function_key(function);
        const std::array<std::string, 1U> values{key};
        const auto rows = connection_->query_text_rows(
            "SELECT locator, body_revision, source_body_revision FROM program_analysis_global_dfg_function_bodies_v2 "
            "WHERE function_key=? ORDER BY body_revision DESC LIMIT 1;",
            values);
        if (!rows) {
            span.fail(rows.error(), "query_function_index");
            return std::unexpected(rows.error());
        }
        if (rows->empty()) {
            span.result("not_found");
            return std::optional<GlobalDfgFunctionBodyRecordRef>{};
        }
        if (rows->front().size() != 3U || !valid_locator(rows->front()[0])) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "Global DFG function-body index contains a malformed locator row");
            span.fail(error, "validate_function_index_row");
            return std::unexpected(std::move(error));
        }
        std::uint64_t body_revision{};
        const auto [end, parse_error] = std::from_chars(rows->front()[1].data(),
                                                       rows->front()[1].data() + rows->front()[1].size(),
                                                       body_revision);
        if (parse_error != std::errc{} || end != rows->front()[1].data() + rows->front()[1].size() ||
            body_revision == 0U) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "Global DFG function-body index contains an invalid body revision");
            span.fail(error, "validate_function_index_revision");
            return std::unexpected(std::move(error));
        }
        std::uint64_t source_body_revision{};
        const auto [source_end, source_parse_error] = std::from_chars(
            rows->front()[2].data(), rows->front()[2].data() + rows->front()[2].size(), source_body_revision);
        if (source_parse_error != std::errc{} ||
            source_end != rows->front()[2].data() + rows->front()[2].size() || source_body_revision == 0U) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "Global DFG function-body index contains an invalid source revision");
            span.fail(error, "validate_function_index_source_revision");
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.program_analysis.dfg_body.body_revision",
                       static_cast<std::int64_t>(body_revision));
        span.result("found");
        return std::optional<GlobalDfgFunctionBodyRecordRef>{
            GlobalDfgFunctionBodyRecordRef{rows->front()[0], body_revision, source_body_revision}};
    }

    /// Finds the latest body record by its canonical stable key without needing to reconstruct an address-bearing key.
    /// This supports bounded reconciliation between a staged DFG membership page and body-store revisions.
    [[nodiscard]] core::Result<std::optional<GlobalDfgFunctionBodyRecordRef>>
    latest_function_body_record_by_stable_key(std::string_view function_key) const {
        telemetry::Span span{"program_analysis.dfg_body_store.lookup_stable_key", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (function_key.empty() || function_key.size() > 16U * 1024U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Global DFG body lookup requires a bounded stable function key");
            span.fail(error, "validate_stable_function_key");
            return std::unexpected(std::move(error));
        }
        const auto rows = connection_->query_text_rows(
            "SELECT locator, body_revision, source_body_revision FROM program_analysis_global_dfg_function_bodies_v2 "
            "WHERE function_key=? ORDER BY body_revision DESC LIMIT 1;",
            std::array<std::string, 1U>{std::string{function_key}});
        if (!rows) {
            span.fail(rows.error(), "query_function_index");
            return std::unexpected(rows.error());
        }
        if (rows->empty()) {
            span.result("not_found");
            return std::optional<GlobalDfgFunctionBodyRecordRef>{};
        }
        if (rows->front().size() != 3U || !valid_locator(rows->front()[0])) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "Global DFG function-body index contains a malformed locator row");
            span.fail(error, "validate_function_index_row");
            return std::unexpected(std::move(error));
        }
        std::array<std::uint64_t, 2U> revisions{};
        for (std::size_t index{}; index < revisions.size(); ++index) {
            const auto& text = (*rows)[0][index + 1U];
            const auto [end, parse_error] = std::from_chars(text.data(), text.data() + text.size(), revisions[index]);
            if (parse_error != std::errc{} || end != text.data() + text.size() || revisions[index] == 0U) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Global DFG function-body index contains an invalid revision");
                span.fail(error, "validate_function_index_revision");
                return std::unexpected(std::move(error));
            }
        }
        span.attribute("recode.program_analysis.dfg_body.graph_revision",
                       static_cast<std::int64_t>(revisions[0]));
        span.attribute("recode.program_analysis.dfg_body.source_body_revision",
                       static_cast<std::int64_t>(revisions[1]));
        span.result("found");
        return std::optional<GlobalDfgFunctionBodyRecordRef>{
            GlobalDfgFunctionBodyRecordRef{rows->front()[0], revisions[0], revisions[1]}};
    }

    /// Looks up an exact function/source revision without scanning older graph publications.
    [[nodiscard]] core::Result<std::optional<GlobalDfgFunctionBodyRecordRef>> find_function_body_record(
        const core::FunctionKey& function, std::uint64_t source_body_revision) const {
        if (source_body_revision == 0U || source_body_revision >
                                                   static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Global DFG body lookup requires a bounded source revision"));
        const auto key = stable_function_key(function);
        const std::array<std::string, 2U> values{key, std::to_string(source_body_revision)};
        const auto rows = connection_->query_text_rows(
            "SELECT locator, body_revision, source_body_revision FROM program_analysis_global_dfg_function_bodies_v2 "
            "WHERE function_key=? AND source_body_revision=? ORDER BY body_revision DESC LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<GlobalDfgFunctionBodyRecordRef>{};
        if (rows->front().size() != 3U || !valid_locator(rows->front()[0]))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Global DFG source-revision index contains a malformed row"));
        std::uint64_t graph_revision{};
        std::uint64_t recorded_source_revision{};
        const auto parse_integer = [](const std::string& text, std::uint64_t& value) {
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            return error == std::errc{} && end == text.data() + text.size() && value != 0U;
        };
        if (!parse_integer(rows->front()[1], graph_revision) ||
            !parse_integer(rows->front()[2], recorded_source_revision) ||
            recorded_source_revision != source_body_revision)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Global DFG source-revision index has invalid revision data"));
        return std::optional<GlobalDfgFunctionBodyRecordRef>{
            GlobalDfgFunctionBodyRecordRef{rows->front()[0], graph_revision, recorded_source_revision}};
    }

    /// Returns a keyset page containing exactly the latest graph revision of each function identity.
    /// The operation is suitable for background whole-program restore; project open must not call it.
    [[nodiscard]] core::Result<GlobalDfgFunctionBodyCatalogPage> function_body_page(
        std::optional<std::string_view> after_function_key, std::uint32_t limit) const {
        telemetry::Span span{"program_analysis.dfg_body_store.function_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        constexpr std::uint32_t maximum_page_size{512U};
        if (limit == 0U || limit > maximum_page_size ||
            (after_function_key && after_function_key->size() > 16U * 1024U)) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Global DFG body page limit or continuation is outside its bound");
            span.fail(error, "validate_page_request");
            return std::unexpected(std::move(error));
        }
        const std::array<std::string, 2U> values{after_function_key ? std::string{*after_function_key} : std::string{},
                                                 std::to_string(limit + 1U)};
        const auto rows = connection_->query_text_rows(
            "SELECT body.function_key, body.locator, body.body_revision, body.source_body_revision "
            "FROM program_analysis_global_dfg_function_bodies_v2 AS body "
            "WHERE body.function_key>? AND NOT EXISTS ("
            "SELECT 1 FROM program_analysis_global_dfg_function_bodies_v2 AS newer "
            "WHERE newer.function_key=body.function_key AND newer.body_revision>body.body_revision) "
            "ORDER BY body.function_key LIMIT ?;",
            values);
        if (!rows) {
            span.fail(rows.error(), "query_latest_function_page");
            return std::unexpected(rows.error());
        }
        GlobalDfgFunctionBodyCatalogPage page;
        page.has_more = rows->size() > limit;
        const auto count = std::min<std::size_t>(rows->size(), limit);
        page.entries.reserve(count);
        for (std::size_t index{}; index < count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 4U || row[0].empty() || row[0].size() > 16U * 1024U || !valid_locator(row[1])) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Global DFG function page contains a malformed catalog row");
                span.fail(error, "validate_function_page_row");
                return std::unexpected(std::move(error));
            }
            std::uint64_t graph_revision{};
            std::uint64_t source_revision{};
            const auto parse_revision = [](const std::string& value, std::uint64_t& result) {
                const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
                return error == std::errc{} && end == value.data() + value.size() && result != 0U;
            };
            if (!parse_revision(row[2], graph_revision) || !parse_revision(row[3], source_revision)) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Global DFG function page has an invalid revision value");
                span.fail(error, "validate_function_page_revision");
                return std::unexpected(std::move(error));
            }
            page.entries.push_back({row[0], GlobalDfgFunctionBodyRecordRef{row[1], graph_revision, source_revision}});
        }
        if (!page.entries.empty())
            page.next_function_key = page.entries.back().function_key;
        span.attribute("recode.program_analysis.dfg_body.page_rows", static_cast<std::int64_t>(page.entries.size()));
        span.attribute("recode.program_analysis.dfg_body.page_has_more", page.has_more);
        span.result(page.entries.empty() ? "empty" : page.has_more ? "page_more" : "page_end");
        return page;
    }

    /// Loads one bounded encoded body after checking the complete ObjectStore identity and every segment checksum.
    /// @param locator Immutable function-revision locator.
    /// @param aggregate_telemetry Suppresses per-record spans during bulk graph reconstruction.
    /// @return Canonical encoded body record.
    /// @errors Returns resource_unavailable when the logical mapping is absent and corruption/storage diagnostics
    ///         when the referenced object is missing, malformed, or fails integrity verification.
    [[nodiscard]] core::Result<std::string> read_function_body_record(
        std::string_view locator, bool aggregate_telemetry = false) const override {
        telemetry::Span span{"program_analysis.dfg_body_store.read", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis", nullptr,
                             !aggregate_telemetry};
        if (!valid_locator(locator))
            return fail(span, "validate_locator", core::Error::make(
                core::DiagnosticCode::invalid_argument, "Global DFG body locator is malformed"));
        std::scoped_lock lock{mutex_};
        const std::array<std::string, 1U> values{std::string{locator}};
        const auto rows = connection_->query_text_rows(
            "SELECT object_id, byte_length FROM program_analysis_global_dfg_bodies WHERE locator=?;", values);
        if (!rows)
            return fail(span, "lookup_mapping", rows.error());
        if (rows->size() != 1U || rows->front().size() != 2U)
            return fail(span, "mapping_missing", core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Global DFG body locator is not present in the project artifact catalog"));
        const auto length = parse_length(rows->front()[1]);
        if (!length || *length == 0U || *length > maximum_record_bytes)
            return fail(span, "validate_catalog_length", core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Global DFG body catalog contains an invalid object length"));
        const objects::ObjectReference reference{objects::ObjectId{rows->front()[0]},
                                                 std::string{object_namespace}, object_schema_version, *length};
        const auto verified = object_store_->verify(reference);
        if (!verified)
            return fail(span, "verify_object", verified.error());

        // The public ObjectStore range limit is independent from the DFG codec's 128 MiB record limit. Read in
        // 16 MiB chunks so the adapter remains valid with conservative project ObjectStore configurations.
        constexpr std::uint64_t read_chunk_bytes = 16U * 1024U * 1024U;
        std::string record;
        record.reserve(static_cast<std::size_t>(*length));
        for (std::uint64_t offset = 0U; offset < *length;) {
            const auto count = std::min(read_chunk_bytes, *length - offset);
            const auto chunk = object_store_->read_range(reference, offset, count);
            if (!chunk)
                return fail(span, "read_object_range", chunk.error());
            record.append(*chunk);
            offset += count;
        }
        span.attribute("recode.program_analysis.dfg_body.record_bytes",
                       static_cast<std::int64_t>(record.size()));
        span.result("loaded_and_verified");
        return record;
    }

    /// Removes the logical catalog row but retains immutable pack bytes for conservative future GC.
    /// @param locator Logical function-revision locator; absent mappings are already erased.
    /// @return Success once the row is absent.
    /// @errors Returns invalid_argument for malformed locators or a SQLite storage diagnostic.
    [[nodiscard]] core::Result<void> erase_function_body_record(std::string_view locator) override {
        telemetry::Span span{"program_analysis.dfg_body_store.erase", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_locator(locator))
            return fail(span, "validate_locator", core::Error::make(
                core::DiagnosticCode::invalid_argument, "Global DFG body locator is malformed"));
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return fail(span, "begin_catalog_transaction", begun.error());
        const std::array<std::string, 1U> values{std::string{locator}};
        const auto erased_references = connection_->execute_cached(
            "DELETE FROM program_analysis_dfg_body_object_ref_v1 WHERE locator=?;", values);
        if (!erased_references) {
            rollback();
            return fail(span, "erase_body_object_reference", erased_references.error());
        }
        const auto erased_index = connection_->execute_cached(
            "DELETE FROM program_analysis_global_dfg_function_bodies_v2 WHERE locator=?;", values);
        if (!erased_index) {
            rollback();
            return fail(span, "erase_function_index", erased_index.error());
        }
        const auto erased = connection_->execute_cached(
            "DELETE FROM program_analysis_global_dfg_bodies WHERE locator=?;", values);
        if (!erased) {
            rollback();
            return fail(span, "erase_catalog_mapping", erased.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return fail(span, "commit_catalog_transaction", committed.error());
        }
        span.attribute("recode.program_analysis.dfg_body.mapping_removed", *erased != 0);
        span.result("logical_mapping_removed");
        return {};
    }

private:
    /// Constructs the adapter only after validating dependencies and initializing the catalog schema.
    ObjectStoreGlobalDfgFunctionBodyStore(std::shared_ptr<objects::ObjectStore> object_store,
                                          std::shared_ptr<storage::SqliteConnection> connection)
        : object_store_{std::move(object_store)}, connection_{std::move(connection)} {}

    /// Confirms the durable DFG writer still owns the exact generation fence before journaling or publishing a body.
    [[nodiscard]] core::Result<void> check_generation_fence(const GlobalDfgBodyWriteFence& fence) const {
        const auto generation = connection_->query_text_rows(
            "SELECT state,writer_fence,writer_owner FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
            std::array<std::string, 1U>{fence.generation_id});
        if (!generation)
            return std::unexpected(generation.error());
        if (generation->size() != 1U || generation->front().size() != 3U ||
            generation->front()[0] != "staging" || generation->front()[1] != std::to_string(fence.writer_fence) ||
            generation->front()[2] != fence.writer_owner)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Global DFG body writer no longer owns the staged generation fence"));
        return {};
    }

    /// Inserts a durable pending marker before the body ObjectStore pack can become visible.
    [[nodiscard]] core::Result<void> register_pending_body_object(
        const objects::ObjectReference& reference, const GlobalDfgBodyWriteFence& fence) {
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return begun;
        if (const auto valid = check_generation_fence(fence); !valid) {
            rollback();
            return valid;
        }
        const auto inserted = connection_->execute_cached(
            "INSERT INTO program_analysis_dfg_pending_body_object_v1(object_id,byte_length,generation_id,writer_fence,"
            "writer_owner) VALUES(?,?,?,?,?) ON CONFLICT(object_id,generation_id,writer_fence,writer_owner) "
            "DO UPDATE SET byte_length=excluded.byte_length;",
            std::array<std::string, 5U>{reference.object_id.value(), std::to_string(reference.byte_length),
                                        fence.generation_id, std::to_string(fence.writer_fence), fence.writer_owner});
        if (!inserted) {
            rollback();
            return std::unexpected(inserted.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return committed;
        }
        return {};
    }

    /// Clears one write marker as part of an already-open mapping transaction.
    [[nodiscard]] core::Result<void> remove_pending_body_object_in_transaction(
        const objects::ObjectId& object_id, const GlobalDfgBodyWriteFence& fence) {
        const auto removed = connection_->execute_cached(
            "DELETE FROM program_analysis_dfg_pending_body_object_v1 WHERE object_id=? AND generation_id=? "
            "AND writer_fence=? AND writer_owner=?;",
            std::array<std::string, 4U>{object_id.value(), fence.generation_id, std::to_string(fence.writer_fence),
                                        fence.writer_owner});
        if (!removed)
            return std::unexpected(removed.error());
        return {};
    }

    /// Removes a pre-write marker after the ObjectStore confirms that no immutable pack was published.
    [[nodiscard]] core::Result<void> remove_pending_body_object(
        const objects::ObjectId& object_id, const GlobalDfgBodyWriteFence& fence) {
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return begun;
        if (const auto removed = remove_pending_body_object_in_transaction(object_id, fence); !removed) {
            rollback();
            return removed;
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return committed;
        }
        return {};
    }

    /// Adds the reverse object posting in the same transaction that publishes its locator mapping.
    [[nodiscard]] core::Result<void> insert_body_object_reference_in_transaction(
        const objects::ObjectId& object_id, std::string_view locator, std::uint64_t byte_length) {
        const auto inserted = connection_->execute_cached(
            "INSERT OR IGNORE INTO program_analysis_dfg_body_object_ref_v1(object_id,locator,byte_length) "
            "VALUES(?,?,?);",
            std::array<std::string, 3U>{object_id.value(), std::string{locator}, std::to_string(byte_length)});
        if (!inserted)
            return std::unexpected(inserted.error());
        return {};
    }

    struct BodyObjectReferenceIndexBackfill final {
        std::uint64_t rows_backfilled{};
        bool complete{};
    };

    /// Backfills old body mappings through the locator primary key in bounded resumable batches.
    [[nodiscard]] core::Result<BodyObjectReferenceIndexBackfill> backfill_body_object_reference_index(
        std::uint32_t maximum_rows) {
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return std::unexpected(begun.error());
        const auto rollback_transaction = [&] { (void)connection_->execute("ROLLBACK;"); };
        const auto state = connection_->query_text_rows(
            "SELECT complete,cursor_locator FROM program_analysis_dfg_body_object_ref_state_v1 WHERE singleton=1;");
        if (!state) {
            rollback_transaction();
            return std::unexpected(state.error());
        }
        if (state->size() != 1U || state->front().size() != 2U ||
            (state->front()[0] != "0" && state->front()[0] != "1")) {
            rollback_transaction();
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "DFG body object-reference backfill state is malformed"));
        }
        if (state->front()[0] == "1") {
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback_transaction();
                return std::unexpected(committed.error());
            }
            return BodyObjectReferenceIndexBackfill{0U, true};
        }
        const auto rows = connection_->query_text_rows(
            "SELECT locator,object_id,byte_length FROM program_analysis_global_dfg_bodies "
            "WHERE locator>? ORDER BY locator LIMIT ?;",
            std::array<std::string, 2U>{state->front()[1], std::to_string(maximum_rows)});
        if (!rows) {
            rollback_transaction();
            return std::unexpected(rows.error());
        }
        if (rows->empty()) {
            if (const auto completed = connection_->execute(
                    "UPDATE program_analysis_dfg_body_object_ref_state_v1 SET complete=1 WHERE singleton=1;");
                !completed) {
                rollback_transaction();
                return std::unexpected(completed.error());
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback_transaction();
                return std::unexpected(committed.error());
            }
            return BodyObjectReferenceIndexBackfill{0U, true};
        }
        for (const auto& row : *rows) {
            if (row.size() != 3U || row[0].size() != 64U || row[1].size() != 64U || !parse_length(row[2])) {
                rollback_transaction();
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "DFG body mapping is malformed during reference backfill"));
            }
            const auto inserted = connection_->execute_cached(
                "INSERT OR IGNORE INTO program_analysis_dfg_body_object_ref_v1(object_id,locator,byte_length) "
                "VALUES(?,?,?);",
                std::array<std::string, 3U>{row[1], row[0], row[2]});
            if (!inserted) {
                rollback_transaction();
                return std::unexpected(inserted.error());
            }
        }
        const bool complete = rows->size() < maximum_rows;
        const std::array<std::string, 2U> next_state{complete ? "1" : "0", rows->back()[0]};
        const auto saved = connection_->execute_cached(
            "UPDATE program_analysis_dfg_body_object_ref_state_v1 SET complete=?,cursor_locator=? WHERE singleton=1;",
            next_state);
        if (!saved) {
            rollback_transaction();
            return std::unexpected(saved.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback_transaction();
            return std::unexpected(committed.error());
        }
        return BodyObjectReferenceIndexBackfill{static_cast<std::uint64_t>(rows->size()), complete};
    }

    /// Bounds unsigned lifecycle counters before they are recorded as signed OpenTelemetry integers.
    [[nodiscard]] static std::int64_t bounded_metric(std::uint64_t value) noexcept {
        return static_cast<std::int64_t>(std::min<std::uint64_t>(
            value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
    }

    /// Creates namespaced body, locator, pending-write, and reverse-reference catalogs used by bounded graph reload
    /// and fenced orphan recovery.
    [[nodiscard]] core::Result<void> initialize_catalog() {
        if (const auto bodies = connection_->execute(
            "CREATE TABLE IF NOT EXISTS program_analysis_global_dfg_bodies("
            "locator TEXT PRIMARY KEY CHECK(length(locator)=64), "
            "object_id TEXT NOT NULL CHECK(length(object_id)=64), "
            "byte_length INTEGER NOT NULL CHECK(byte_length>0)) WITHOUT ROWID;"); !bodies)
            return bodies;
        if (const auto functions = connection_->execute(
            "CREATE TABLE IF NOT EXISTS program_analysis_global_dfg_function_bodies_v2("
            "function_key TEXT NOT NULL, body_revision INTEGER NOT NULL CHECK(body_revision>0), "
            "source_body_revision INTEGER NOT NULL CHECK(source_body_revision>0), "
            "locator TEXT PRIMARY KEY CHECK(length(locator)=64), "
            "UNIQUE(function_key, body_revision), "
            "FOREIGN KEY(locator) REFERENCES program_analysis_global_dfg_bodies(locator) ON DELETE CASCADE) "
            "WITHOUT ROWID;"); !functions)
            return functions;
        if (const auto index = connection_->execute(
            "CREATE INDEX IF NOT EXISTS idx_program_analysis_dfg_function_revision_v2 "
            "ON program_analysis_global_dfg_function_bodies_v2(function_key, source_body_revision, body_revision DESC);");
            !index)
            return index;
        if (const auto pending = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_dfg_pending_body_object_v1("
                "object_id TEXT NOT NULL CHECK(length(object_id)=64),byte_length INTEGER NOT NULL CHECK(byte_length>0),"
                "generation_id TEXT NOT NULL,writer_fence INTEGER NOT NULL CHECK(writer_fence>0),writer_owner TEXT NOT NULL,"
                "PRIMARY KEY(object_id,generation_id,writer_fence,writer_owner)) WITHOUT ROWID;");
            !pending)
            return pending;
        if (const auto pending_index = connection_->execute(
            "CREATE INDEX IF NOT EXISTS idx_program_analysis_dfg_pending_body_writer_v1 "
            "ON program_analysis_dfg_pending_body_object_v1(generation_id,writer_fence,writer_owner,object_id);");
            !pending_index)
            return pending_index;
        if (const auto object_refs = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_dfg_body_object_ref_v1("
                "object_id TEXT NOT NULL CHECK(length(object_id)=64),locator TEXT NOT NULL CHECK(length(locator)=64),"
                "byte_length INTEGER NOT NULL CHECK(byte_length>0),PRIMARY KEY(object_id,locator)) WITHOUT ROWID;");
            !object_refs)
            return object_refs;
        if (const auto index_state = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_dfg_body_object_ref_state_v1("
                "singleton INTEGER NOT NULL PRIMARY KEY CHECK(singleton=1),complete INTEGER NOT NULL CHECK(complete IN (0,1)),"
                "cursor_locator TEXT NOT NULL);");
            !index_state)
            return index_state;
        return connection_->execute(
            "INSERT OR IGNORE INTO program_analysis_dfg_body_object_ref_state_v1(singleton,complete,cursor_locator) "
            "VALUES(1,0,'');");
    }

    /// Adds an index row for a locator already present in the body table inside a short transaction.
    [[nodiscard]] core::Result<void> index_function_body(std::string_view function_key,
                                                         std::uint64_t body_revision,
                                                         std::uint64_t source_body_revision,
                                                         std::string_view locator) {
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return begun;
        const std::array<std::string, 2U> revision_values{std::string{function_key},
                                                          std::to_string(body_revision)};
        const auto existing = connection_->query_text_rows(
            "SELECT locator, source_body_revision FROM program_analysis_global_dfg_function_bodies_v2 "
            "WHERE function_key=? AND body_revision=?;",
            revision_values);
        if (!existing) {
            rollback();
            return std::unexpected(existing.error());
        }
        if (!existing->empty() && (existing->front().size() != 2U || existing->front()[0] != locator ||
                                   existing->front()[1] != std::to_string(source_body_revision))) {
            rollback();
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Global DFG function revision already points to a different immutable body record"));
        }
        if (existing->empty()) {
            const std::array<std::string, 4U> values{std::string{function_key}, std::to_string(body_revision),
                                                    std::to_string(source_body_revision), std::string{locator}};
            if (const auto inserted = connection_->execute_cached(
                    "INSERT INTO program_analysis_global_dfg_function_bodies_v2(function_key, body_revision, "
                    "source_body_revision, locator) VALUES(?, ?, ?, ?);",
                    values);
                !inserted) {
                rollback();
                return std::unexpected(inserted.error());
            }
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return committed;
        }
        return {};
    }

    /// Returns the same stable entity/address tuple used by the Global DFG local-function directory.
    [[nodiscard]] static std::string stable_function_key(const core::FunctionKey& function) {
        return function.entity.value() + "@" + function.entry.space.name() + ":" +
               std::to_string(function.entry.offset);
    }

    /// Rolls back a failed multi-statement catalog write without throwing during error handling.
    void rollback() noexcept {
        static_cast<void>(connection_->execute("ROLLBACK;"));
    }

    /// Validates the lowercase content-independent function-revision locator before it reaches SQL or ObjectStore.
    [[nodiscard]] static bool valid_locator(std::string_view locator) noexcept {
        return locator.size() == 64U && std::ranges::all_of(locator, [](char digit) {
                   return (digit >= '0' && digit <= '9') || (digit >= 'a' && digit <= 'f');
               });
    }

    /// Parses a complete positive decimal length without accepting truncated, signed, or overflowing SQLite text.
    [[nodiscard]] static core::Result<std::uint64_t> parse_length(std::string_view text) {
        std::uint64_t value{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (error != std::errc{} || end != text.data() + text.size() || value == 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Global DFG body catalog has a malformed byte length"));
        return value;
    }

    /// Adds a bounded failure stage to the span and emits one structured warning/error log.
    [[nodiscard]] static std::unexpected<core::Error> fail(telemetry::Span& span, std::string_view stage,
                                                           core::Error error) {
        span.attribute("recode.program_analysis.dfg_body.failure_stage", stage);
        span.fail(error, stage);
        telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                  "global_dfg_body_store", error);
        return std::unexpected(std::move(error));
    }

    /// Thread-local owner prevents a nested unrelated body store from borrowing another project's writer fence.
    inline static thread_local ObjectStoreGlobalDfgFunctionBodyStore* active_writer_owner_{};
    /// Current synchronous DFG task fence, restored by `ScopedWriterFence` after each graph build call.
    inline static thread_local std::optional<GlobalDfgBodyWriteFence> active_writer_fence_;

    /// Immutable domain-object publisher/reader owned by the project session.
    std::shared_ptr<objects::ObjectStore> object_store_;
    /// Projection.sqlite connection that stores only the locator-to-object identity index.
    std::shared_ptr<storage::SqliteConnection> connection_;
    /// Serializes the short per-locator SQL sequences; SQLite still provides cross-process writer isolation.
    mutable std::mutex mutex_;
};

} // namespace recode::runtime::program_analysis
