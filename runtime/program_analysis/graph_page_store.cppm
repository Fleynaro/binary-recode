// Module purpose: Persists immutable, bounded local Global DFG viewer pages in ObjectStore and indexes their
// generation/function/section directory in projection.sqlite. Query reads touch only the selected section pages.
export module recode.runtime.program_analysis.graph_page_store;

import std;
import recode.core;
import recode.core.contracts.global_dfg;
import recode.observability.telemetry;
import recode.runtime.program_analysis.graph_page_codec;
import recode.runtime.storage.objects.identity;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.sqlite_connection;

export namespace recode::runtime::program_analysis {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace objects = recode::runtime::storage::objects;
namespace storage = recode::runtime::storage;
namespace telemetry = recode::observability::telemetry;

/// Bounded row page returned from the persistent local-graph section store.
struct DfgGraphSectionPage final {
    std::uint64_t graph_revision{};
    std::uint64_t total_rows{};
    std::uint64_t offset{};
    std::vector<std::string> rows_json;
    bool has_more{};
};

/// Summarizes one bounded pass over graph-page objects whose original writer fence is no longer current.
struct DfgOrphanReconciliationSummary final {
    std::uint64_t object_reference_index_rows_backfilled{};
    std::uint64_t candidates_examined{};
    std::uint64_t packs_removed{};
    std::uint64_t reachable_objects_kept{};
    std::uint64_t active_writers_deferred{};
    bool object_reference_index_ready{};
};

/// Writes graph presentation pages before DFG membership is sealed and reads them without restoring the local graph.
class ObjectStoreDfgGraphPageStore final {
public:
    static constexpr std::uint32_t stored_rows_per_page = 64U;
    static constexpr std::uint32_t stored_page_write_batch_size = 64U;
    static constexpr std::uint32_t maximum_query_rows = 128U;
    static constexpr std::uint64_t maximum_stored_page_bytes = 8U * 1024U * 1024U;
    static constexpr std::uint64_t maximum_pending_batch_bytes = 8U * 1024U * 1024U;
    static constexpr std::string_view object_namespace{"global-dfg-graph-page"};
    static constexpr std::uint32_t object_schema_version{1U};

    [[nodiscard]] static core::Result<std::shared_ptr<ObjectStoreDfgGraphPageStore>>
    open(std::shared_ptr<objects::ObjectStore> object_store,
         std::shared_ptr<storage::SqliteConnection> connection) {
        if (!object_store || !connection)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Global DFG page storage requires the project ObjectStore and projection connection"));
        auto store = std::shared_ptr<ObjectStoreDfgGraphPageStore>(
            new ObjectStoreDfgGraphPageStore{std::move(object_store), std::move(connection)});
        if (const auto initialized = store->initialize(); !initialized)
            return std::unexpected(initialized.error());
        return store;
    }

    /// Persists all six bounded section directories and immutable row pages for one staged local graph.
    /// A durable SQLite pending-object journal is committed before each bounded ObjectStore write batch; page
    /// references and pending-row removal share one later SQLite transaction. A crash between those steps leaves
    /// enough state for fence-aware orphan reconciliation.
    [[nodiscard]] core::Result<void> write_function_pages(std::string_view generation_id,
                                                           std::uint64_t writer_fence,
                                                           std::string_view writer_owner,
                                                           std::string_view function_key,
                                                           const contracts::GlobalDfgLocalGraph& graph) {
        telemetry::Span span{"program_analysis.dfg_page_store.write_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation(generation_id) || !valid_sqlite_integer(writer_fence) || writer_fence == 0U ||
            writer_owner.empty() || writer_owner.size() > 256U || function_key.empty() ||
            function_key.size() > 16U * 1024U || graph.graph_version == 0U ||
            !valid_sqlite_integer(graph.graph_version)) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Global DFG page write has invalid generation, function, or revision metadata");
            return fail(span, "validate_write", std::move(error));
        }
        span.attribute("recode.program_analysis.dfg_generation.id", generation_id);
        span.attribute("recode.program_analysis.function.key_bytes", static_cast<std::int64_t>(function_key.size()));
        span.attribute("recode.program_analysis.graph_revision", static_cast<std::int64_t>(graph.graph_version));

        constexpr std::array sections{DfgGraphSection::blocks, DfgGraphSection::cfg_edges, DfgGraphSection::operations,
                                      DfgGraphSection::values, DfgGraphSection::memory_accesses,
                                      DfgGraphSection::call_boundaries};
        std::uint64_t stored_page_count{};
        std::uint64_t page_reference_transactions{};
        std::uint64_t pending_object_batch_count{};
        std::uint64_t peak_pending_batch_bytes{};
        for (const auto section : sections) {
            const auto total = dfg_graph_section_row_count(graph, section);
            if (!valid_sqlite_integer(total)) {
                auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                               "Global DFG section row count exceeds the SQLite integer range");
                return fail(span, "validate_section_count", std::move(error));
            }
            const auto section_name = dfg_graph_section_name(section);
            std::vector<PendingPage> pending_pages;
            pending_pages.reserve(stored_page_write_batch_size);
            std::uint64_t pending_batch_bytes{};
            const auto flush_page_batch = [&]() -> core::Result<void> {
                if (pending_pages.empty())
                    return {};
                span.attribute("recode.program_analysis.dfg_page_store.pending_batch.page_count",
                               bounded_metric(static_cast<std::uint64_t>(pending_pages.size())));
                span.attribute("recode.program_analysis.dfg_page_store.pending_batch.payload_bytes",
                               bounded_metric(pending_batch_bytes));
                if (const auto journaled = register_pending_page_objects(
                        generation_id, writer_fence, writer_owner, pending_pages);
                    !journaled)
                    return std::unexpected(journaled.error());
                ++pending_object_batch_count;
                for (auto& page : pending_pages) {
                    const auto* first_byte = reinterpret_cast<const std::uint8_t*>(page.canonical_bytes.data());
                    const auto object = object_store_->write_bytes(
                        object_namespace, object_schema_version,
                        std::span<const std::uint8_t>{first_byte, page.canonical_bytes.size()});
                    if (!object)
                        return std::unexpected(object.error());
                    if (object->reference.object_id != page.reference.object_id ||
                        object->reference.byte_length != page.reference.byte_length ||
                        object->reference.object_namespace != page.reference.object_namespace ||
                        object->reference.schema_version != page.reference.schema_version)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "ObjectStore returned an identity different from the journaled graph-page payload"));
                    page.canonical_bytes.clear();
                }
                const auto committed = write_page_rows(
                    generation_id, writer_fence, writer_owner, function_key, graph.graph_version, section_name,
                    pending_pages);
                if (!committed)
                    return std::unexpected(committed.error());
                stored_page_count += static_cast<std::uint64_t>(pending_pages.size());
                ++page_reference_transactions;
                pending_pages.clear();
                pending_batch_bytes = 0U;
                return {};
            };
            std::uint64_t page_number{};
            for (std::uint64_t offset{}; offset < total; offset += stored_rows_per_page, ++page_number) {
                const auto encoded = encode_dfg_graph_section_page(
                    graph, section, offset, stored_rows_per_page, maximum_stored_page_bytes);
                if (!encoded)
                    return fail(span, "encode_graph_page", encoded.error());
                std::string canonical_page;
                std::uint64_t encoded_bytes{};
                for (const auto& row : encoded->rows_json) {
                    if (row.size() >= maximum_stored_page_bytes ||
                        encoded_bytes > maximum_stored_page_bytes - row.size() - 1U) {
                        auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                       "Global DFG graph page exceeds its immutable-object byte budget");
                        return fail(span, "bound_graph_page", std::move(error));
                    }
                    canonical_page.append(row);
                    canonical_page.push_back('\n');
                    encoded_bytes += static_cast<std::uint64_t>(row.size()) + 1U;
                }
                const auto first_row = offset;
                const auto row_count = static_cast<std::uint64_t>(encoded->rows_json.size());
                if (!valid_sqlite_integer(page_number) || !valid_sqlite_integer(first_row) ||
                    !valid_sqlite_integer(row_count)) {
                    auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                   "Global DFG page index exceeds the SQLite integer range");
                    return fail(span, "validate_page_coordinates", std::move(error));
                }
                const auto page_digest = core::sha256_digest_hex(std::span<const std::uint8_t>{
                    reinterpret_cast<const std::uint8_t*>(canonical_page.data()), canonical_page.size()});
                objects::ObjectReference reference{objects::ObjectId{page_digest}, std::string{object_namespace},
                                                   object_schema_version,
                                                   static_cast<std::uint64_t>(canonical_page.size())};
                const auto canonical_page_bytes = static_cast<std::uint64_t>(canonical_page.size());
                if (!pending_pages.empty() &&
                    (pending_pages.size() >= stored_page_write_batch_size ||
                     canonical_page_bytes > maximum_pending_batch_bytes - pending_batch_bytes)) {
                    if (const auto committed = flush_page_batch(); !committed)
                        return fail(span, "commit_graph_page_batch", committed.error());
                }
                pending_batch_bytes += canonical_page_bytes;
                peak_pending_batch_bytes = std::max(peak_pending_batch_bytes, pending_batch_bytes);
                pending_pages.push_back(PendingPage{page_number, first_row, row_count, std::move(reference),
                                                    std::move(canonical_page)});
                if (pending_pages.size() == stored_page_write_batch_size ||
                    pending_batch_bytes >= maximum_pending_batch_bytes) {
                    if (const auto committed = flush_page_batch(); !committed)
                        return fail(span, "commit_graph_page_batch", committed.error());
                }
            }
            if (const auto committed = flush_page_batch(); !committed)
                return fail(span, "commit_graph_page_batch", committed.error());
            if (const auto committed = write_section_directory(generation_id, writer_fence, writer_owner,
                                                               function_key, graph.graph_version, section_name, total);
                !committed)
                return fail(span, "commit_section_directory", committed.error());
        }
        span.attribute("recode.program_analysis.dfg_page_store.page_count",
                       bounded_metric(stored_page_count));
        span.attribute("recode.program_analysis.dfg_page_store.reference_transactions",
                       bounded_metric(page_reference_transactions));
        span.attribute("recode.program_analysis.dfg_page_store.pending_object_batches",
                       bounded_metric(pending_object_batch_count));
        span.attribute("recode.program_analysis.dfg_page_store.peak_pending_payload_bytes",
                       bounded_metric(peak_pending_batch_bytes));
        span.result("written");
        telemetry::log(
            telemetry::Severity::debug, "program_analysis", "Immutable Global DFG section pages were published",
            std::array{telemetry::Field{"recode.program_analysis.dfg_generation.id", std::string{generation_id}},
                       telemetry::Field{"recode.program_analysis.dfg_page_store.page_count",
                                        bounded_metric(stored_page_count)}});
        return {};
    }

    /// Reclaims a bounded page of journaled objects only after their generation writer fence is obsolete.
    ///
    /// Each candidate is rechecked under a short `BEGIN IMMEDIATE` transaction. The transaction prevents another
    /// process from inserting a live pending-write marker between reachability validation and physical deletion.
    /// If a crash occurs after file deletion but before commit, the retained marker makes the retry idempotent.
    /// @param maximum_candidates Hard upper bound on pending journal rows inspected in this call.
    /// @return Counts of removed packs, reachable packs retained, and candidates deferred for a live writer.
    [[nodiscard]] core::Result<DfgOrphanReconciliationSummary> reconcile_fenced_orphaned_pages(
        std::uint32_t maximum_candidates = 128U) {
        telemetry::Span span{"program_analysis.dfg_page_store.reconcile_orphans", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (maximum_candidates == 0U || maximum_candidates > 1024U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Graph-page orphan reconciliation batch must be within 1..1024 rows");
            span.fail(error, "validate_orphan_batch_size");
            return std::unexpected(std::move(error));
        }
        auto summary = DfgOrphanReconciliationSummary{};
        const auto backfill = backfill_graph_page_object_reference_index(maximum_candidates);
        if (!backfill) {
            span.fail(backfill.error(), "backfill_page_object_reachability_index");
            return std::unexpected(backfill.error());
        }
        summary.object_reference_index_rows_backfilled = backfill->rows_backfilled;
        summary.object_reference_index_ready = backfill->complete;
        if (!backfill->complete) {
            span.attribute("recode.program_analysis.dfg_page_store.object_reference_index.ready", false);
            span.attribute("recode.program_analysis.dfg_page_store.object_reference_index.backfilled_rows",
                           bounded_metric(backfill->rows_backfilled));
            span.result("reachability_index_backfill");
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
                "pending.writer_owner FROM program_analysis_dfg_pending_object_v1 AS pending "
                "LEFT JOIN program_analysis_dfg_generation_v1 AS generation "
                "ON generation.generation_id=pending.generation_id "
                "WHERE generation.generation_id IS NULL OR generation.state<>'staging' OR "
                "generation.writer_fence<>pending.writer_fence OR generation.writer_owner<>pending.writer_owner "
                "ORDER BY pending.object_id,pending.generation_id,pending.writer_fence LIMIT ?;",
                limit);
            if (!rows) {
                span.fail(rows.error(), "read_fenced_orphan_page");
                return std::unexpected(rows.error());
            }
            candidates.reserve(rows->size());
            for (const auto& row : *rows) {
                if (row.size() != 5U) {
                    auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                   "Pending graph-page object row has an invalid shape");
                    span.fail(error, "validate_pending_object_row");
                    return std::unexpected(std::move(error));
                }
                candidates.push_back(Candidate{row[0], row[1], row[2], row[3], row[4]});
            }
        }

        for (const auto& candidate : candidates) {
            std::scoped_lock lock{mutex_};
            if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
                span.fail(begun.error(), "begin_orphan_reconciliation");
                return std::unexpected(begun.error());
            }
            const auto rollback = [&] { (void)connection_->execute("ROLLBACK;"); };
            const std::array<std::string, 3U> pending_key{
                candidate.object_id, candidate.generation_id, candidate.writer_fence};
            const auto current_pending = connection_->query_text_rows(
                "SELECT byte_length,writer_owner FROM program_analysis_dfg_pending_object_v1 "
                "WHERE object_id=? AND generation_id=? AND writer_fence=?;",
                pending_key);
            if (!current_pending) {
                rollback();
                span.fail(current_pending.error(), "recheck_pending_object");
                return std::unexpected(current_pending.error());
            }
            if (current_pending->empty()) {
                if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                    rollback();
                    span.fail(committed.error(), "commit_obsolete_candidate");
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
                                               "Pending graph-page object identity changed during reconciliation");
                span.fail(error, "validate_rechecked_pending_object");
                return std::unexpected(std::move(error));
            }
            const auto generation = connection_->query_text_rows(
                "SELECT state,writer_fence,writer_owner FROM program_analysis_dfg_generation_v1 "
                "WHERE generation_id=?;",
                std::array<std::string, 1U>{candidate.generation_id});
            if (!generation) {
                rollback();
                span.fail(generation.error(), "recheck_generation_writer");
                return std::unexpected(generation.error());
            }
            if (generation->size() == 1U && generation->front().size() == 3U &&
                generation->front()[0] == "staging" && generation->front()[1] == candidate.writer_fence &&
                generation->front()[2] == candidate.writer_owner) {
                if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                    rollback();
                    span.fail(committed.error(), "commit_active_writer_deferral");
                    return std::unexpected(committed.error());
                }
                ++summary.active_writers_deferred;
                ++summary.candidates_examined;
                continue;
            }
            const auto reachable = connection_->query_text_rows(
                "SELECT 1 FROM program_analysis_dfg_graph_page_object_ref_v1 WHERE object_id=? LIMIT 1;",
                std::array<std::string, 1U>{candidate.object_id});
            if (!reachable) {
                rollback();
                span.fail(reachable.error(), "check_page_object_reachability");
                return std::unexpected(reachable.error());
            }
            const auto live_pending = connection_->query_text_rows(
                "SELECT 1 FROM program_analysis_dfg_pending_object_v1 AS pending "
                "JOIN program_analysis_dfg_generation_v1 AS generation "
                "ON generation.generation_id=pending.generation_id "
                "WHERE pending.object_id=? AND generation.state='staging' AND "
                "generation.writer_fence=pending.writer_fence AND generation.writer_owner=pending.writer_owner "
                "LIMIT 1;",
                std::array<std::string, 1U>{candidate.object_id});
            if (!live_pending) {
                rollback();
                span.fail(live_pending.error(), "check_live_shared_page_write");
                return std::unexpected(live_pending.error());
            }

            const auto remove_pending = [&]() -> core::Result<void> {
                const std::array<std::string, 3U> values{
                    candidate.object_id, candidate.generation_id, candidate.writer_fence};
                const auto deleted = connection_->execute_cached(
                    "DELETE FROM program_analysis_dfg_pending_object_v1 "
                    "WHERE object_id=? AND generation_id=? AND writer_fence=?;",
                    values);
                if (!deleted)
                    return std::unexpected(deleted.error());
                return {};
            };
            if (!reachable->empty() || !live_pending->empty()) {
                if (const auto deleted = remove_pending(); !deleted) {
                    rollback();
                    span.fail(deleted.error(), "drop_redundant_pending_marker");
                    return std::unexpected(deleted.error());
                }
                if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                    rollback();
                    span.fail(committed.error(), "commit_retained_page_object");
                    return std::unexpected(committed.error());
                }
                if (!reachable->empty())
                    ++summary.reachable_objects_kept;
                else
                    ++summary.active_writers_deferred;
                ++summary.candidates_examined;
                continue;
            }
            const auto byte_length = parse_u64(candidate.byte_length);
            if (!byte_length || !valid_sqlite_integer(*byte_length)) {
                rollback();
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Pending graph-page object length is invalid");
                span.fail(error, "validate_orphan_object_length");
                return std::unexpected(std::move(error));
            }
            const objects::ObjectReference reference{objects::ObjectId{candidate.object_id},
                                                      std::string{object_namespace}, object_schema_version,
                                                      *byte_length};
            const auto removed = object_store_->erase_reclaimed_analysis_object(reference);
            if (!removed) {
                rollback();
                span.fail(removed.error(), "erase_unreachable_page_pack");
                return std::unexpected(removed.error());
            }
            if (const auto deleted = remove_pending(); !deleted) {
                rollback();
                span.fail(deleted.error(), "remove_reclaimed_pending_marker");
                return std::unexpected(deleted.error());
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                span.fail(committed.error(), "commit_reclaimed_pending_marker");
                return std::unexpected(committed.error());
            }
            ++summary.candidates_examined;
            if (*removed)
                ++summary.packs_removed;
        }
        span.attribute("recode.program_analysis.dfg_page_store.orphan_candidates_examined",
                       bounded_metric(summary.candidates_examined));
        span.attribute("recode.program_analysis.dfg_page_store.object_reference_index.ready", true);
        span.attribute("recode.program_analysis.dfg_page_store.object_reference_index.backfilled_rows",
                       bounded_metric(summary.object_reference_index_rows_backfilled));
        span.attribute("recode.program_analysis.dfg_page_store.orphan_packs_removed",
                       bounded_metric(summary.packs_removed));
        span.attribute("recode.program_analysis.dfg_page_store.orphan_reachable_kept",
                       bounded_metric(summary.reachable_objects_kept));
        span.attribute("recode.program_analysis.dfg_page_store.orphan_active_writers_deferred",
                       bounded_metric(summary.active_writers_deferred));
        span.attribute("recode.program_analysis.dfg_page_store.object_reference_index.ready",
                       summary.object_reference_index_ready);
        span.attribute("recode.program_analysis.dfg_page_store.object_reference_index.backfilled_rows",
                       bounded_metric(summary.object_reference_index_rows_backfilled));
        span.result("reconciled");
        return summary;
    }

    /// Reuses the immutable ObjectStore page references for an unchanged function in a newly staged generation.
    /// The copy is performed as bounded SQLite batches and never hydrates graph rows or page objects into memory.
    /// Callers must publish function membership only after this operation succeeds.
    [[nodiscard]] core::Result<void> reuse_function_pages(std::string_view source_generation_id,
                                                          std::string_view destination_generation_id,
                                                          std::uint64_t writer_fence, std::string_view writer_owner,
                                                          std::string_view function_key, std::uint64_t graph_revision) {
        telemetry::Span span{"program_analysis.dfg_page_store.reuse_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation(source_generation_id) || !valid_generation(destination_generation_id) ||
            source_generation_id == destination_generation_id || !valid_sqlite_integer(writer_fence) ||
            writer_fence == 0U || writer_owner.empty() || writer_owner.size() > 256U || function_key.empty() ||
            function_key.size() > 16U * 1024U || graph_revision == 0U || !valid_sqlite_integer(graph_revision)) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Global DFG page reuse has invalid generation or graph identity metadata");
            span.fail(error, "validate_reuse_request");
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.program_analysis.dfg_generation.source_id", source_generation_id);
        span.attribute("recode.program_analysis.dfg_generation.destination_id", destination_generation_id);
        span.attribute("recode.program_analysis.function.key_bytes", static_cast<std::int64_t>(function_key.size()));
        span.attribute("recode.program_analysis.graph_revision", static_cast<std::int64_t>(graph_revision));

        {
            std::scoped_lock lock{mutex_};
            const auto source = connection_->query_text_rows(
                "SELECT state FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
                std::array<std::string, 1U>{std::string{source_generation_id}});
            if (!source || source->size() != 1U || source->front().size() != 1U ||
                (source->front()[0] != "sealed" && source->front()[0] != "partial")) {
                auto error = source ? core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                        "Source DFG generation for page reuse is not sealed")
                                    : source.error();
                span.fail(error, "validate_source_generation");
                return std::unexpected(std::move(error));
            }
            if (const auto fenced = check_generation_fence(destination_generation_id, writer_fence, writer_owner);
                !fenced) {
                span.fail(fenced.error(), "validate_destination_generation_fence");
                return std::unexpected(fenced.error());
            }
        }

        constexpr std::array sections{DfgGraphSection::blocks,          DfgGraphSection::cfg_edges,
                                      DfgGraphSection::operations,      DfgGraphSection::values,
                                      DfgGraphSection::memory_accesses, DfgGraphSection::call_boundaries};
        constexpr std::uint64_t page_batch_size{128U};
        std::uint64_t copied_references{};
        for (const auto section : sections) {
            const auto section_name = dfg_graph_section_name(section);
            const std::array<std::string, 4U> directory_key{std::string{source_generation_id},
                                                            std::string{function_key}, std::string{section_name},
                                                            std::to_string(graph_revision)};
            const auto directory = connection_->query_text_rows(
                "SELECT total_rows,page_size FROM program_analysis_dfg_graph_section_v1 "
                "WHERE generation_id=? AND function_key=? AND section=? AND graph_revision=?;",
                directory_key);
            if (!directory || directory->size() != 1U || directory->front().size() != 2U) {
                auto error = directory ? core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                           "Source DFG section directory is absent for page reuse")
                                       : directory.error();
                span.fail(error, "read_source_section_directory");
                return std::unexpected(std::move(error));
            }
            const auto total_rows = parse_u64(directory->front()[0]);
            const auto page_size = parse_u64(directory->front()[1]);
            if (!total_rows || !page_size || *page_size != stored_rows_per_page || !valid_sqlite_integer(*total_rows)) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Source DFG section directory has invalid page metadata");
                span.fail(error, "validate_source_section_directory");
                return std::unexpected(std::move(error));
            }
            const auto page_count =
                *total_rows / stored_rows_per_page + ((*total_rows % stored_rows_per_page) == 0U ? 0U : 1U);
            const std::array<std::string, 4U> source_page_count_key{
                std::string{source_generation_id}, std::string{function_key}, std::string{section_name},
                std::to_string(graph_revision)};
            const auto source_page_count = connection_->query_text_rows(
                "SELECT count(*) FROM program_analysis_dfg_graph_page_v1 "
                "WHERE generation_id=? AND function_key=? AND section=? AND graph_revision=?;",
                source_page_count_key);
            if (!source_page_count || source_page_count->size() != 1U || source_page_count->front().size() != 1U ||
                parse_u64(source_page_count->front()[0]) != page_count) {
                auto error = source_page_count
                                 ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Source DFG section pages do not cover their declared row range")
                                 : source_page_count.error();
                span.fail(error, "validate_source_page_coverage");
                return std::unexpected(std::move(error));
            }

            for (std::uint64_t first_page{}; first_page < page_count;) {
                const auto end_page = std::min(page_count, first_page + page_batch_size);
                std::scoped_lock lock{mutex_};
                if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun) {
                    span.fail(begun.error(), "begin_page_reference_reuse");
                    return std::unexpected(begun.error());
                }
                if (const auto fenced = check_generation_fence(destination_generation_id, writer_fence, writer_owner);
                    !fenced) {
                    rollback();
                    span.fail(fenced.error(), "check_page_reuse_writer_fence");
                    return std::unexpected(fenced.error());
                }
                const std::array<std::string, 7U> copy_values{std::string{destination_generation_id},
                                                              std::string{writer_owner},
                                                              std::string{source_generation_id},
                                                              std::string{function_key},
                                                              std::string{section_name},
                                                              std::to_string(graph_revision),
                                                              std::to_string(first_page)};
                const std::array<std::string, 1U> upper_bound{std::to_string(end_page)};
                // Keep the source page references authoritative. On a retry, update only the target writer owner when
                // every immutable coordinate and object reference still matches the original reference.
                const auto copied = connection_->execute_cached(
                    "INSERT INTO program_analysis_dfg_graph_page_v1(generation_id,function_key,section,graph_revision,"
                    "page_index,first_row,row_count,object_id,byte_length,writer_owner) "
                    "SELECT "
                    "?,function_key,section,graph_revision,page_index,first_row,row_count,object_id,byte_length,? "
                    "FROM program_analysis_dfg_graph_page_v1 WHERE generation_id=? AND function_key=? AND section=? "
                    "AND graph_revision=? AND page_index>=? AND page_index<? "
                    "ON CONFLICT(generation_id,function_key,section,graph_revision,page_index) DO UPDATE SET "
                    "writer_owner=excluded.writer_owner WHERE first_row=excluded.first_row "
                    "AND row_count=excluded.row_count AND object_id=excluded.object_id "
                    "AND byte_length=excluded.byte_length;",
                    std::array<std::string, 8U>{copy_values[0], copy_values[1], copy_values[2], copy_values[3],
                                                copy_values[4], copy_values[5], copy_values[6], upper_bound[0]});
                if (!copied) {
                    rollback();
                    span.fail(copied.error(), "copy_page_reference_batch");
                    return std::unexpected(copied.error());
                }
                const std::array<std::string, 6U> object_ref_values{
                    std::string{destination_generation_id}, std::string{function_key}, std::string{section_name},
                    std::to_string(graph_revision), std::to_string(first_page), std::to_string(end_page)};
                const auto copied_object_refs = connection_->execute_cached(
                    "INSERT OR IGNORE INTO program_analysis_dfg_graph_page_object_ref_v1("
                    "object_id,generation_id,function_key,section,graph_revision,page_index,byte_length) "
                    "SELECT object_id,?,function_key,section,graph_revision,page_index,byte_length "
                    "FROM program_analysis_dfg_graph_page_v1 WHERE generation_id=? AND function_key=? "
                    "AND section=? AND graph_revision=? AND page_index>=? AND page_index<?;",
                    std::array<std::string, 7U>{object_ref_values[0], std::string{source_generation_id},
                                                object_ref_values[1], object_ref_values[2], object_ref_values[3],
                                                object_ref_values[4], object_ref_values[5]});
                if (!copied_object_refs) {
                    rollback();
                    span.fail(copied_object_refs.error(), "copy_page_object_reference_index_batch");
                    return std::unexpected(copied_object_refs.error());
                }
                const std::array<std::string, 8U> verify_values{
                    std::string{source_generation_id}, std::string{destination_generation_id},
                    std::string{function_key},         std::string{section_name},
                    std::to_string(graph_revision),    std::to_string(first_page),
                    std::to_string(end_page),          std::to_string(end_page - first_page)};
                const auto verified = connection_->query_text_rows(
                    "SELECT count(*) FROM program_analysis_dfg_graph_page_v1 AS source "
                    "JOIN program_analysis_dfg_graph_page_v1 AS destination ON "
                    "destination.generation_id=? AND destination.function_key=source.function_key "
                    "AND destination.section=source.section AND destination.graph_revision=source.graph_revision "
                    "AND destination.page_index=source.page_index AND destination.first_row=source.first_row "
                    "AND destination.row_count=source.row_count AND destination.object_id=source.object_id "
                    "AND destination.byte_length=source.byte_length "
                    "WHERE source.generation_id=? AND source.function_key=? AND source.section=? "
                    "AND source.graph_revision=? AND source.page_index>=? AND source.page_index<?;",
                    std::array<std::string, 7U>{verify_values[1], verify_values[0], verify_values[2], verify_values[3],
                                                verify_values[4], verify_values[5], verify_values[6]});
                if (!verified || verified->size() != 1U || verified->front().size() != 1U ||
                    parse_u64(verified->front()[0]) != end_page - first_page) {
                    rollback();
                    auto error =
                        verified ? core::Error::make(core::DiagnosticCode::conflict,
                                                     "Destination DFG pages conflict with the immutable source pages")
                                 : verified.error();
                    span.fail(error, "verify_page_reference_batch");
                    return std::unexpected(std::move(error));
                }
                if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                    rollback();
                    span.fail(committed.error(), "commit_page_reference_reuse");
                    return std::unexpected(committed.error());
                }
                copied_references += end_page - first_page;
                first_page = end_page;
            }
            if (const auto written = write_section_directory(destination_generation_id, writer_fence, writer_owner,
                                                             function_key, graph_revision, section_name, *total_rows);
                !written) {
                span.fail(written.error(), "write_reused_section_directory");
                return std::unexpected(written.error());
            }
        }
        span.attribute("recode.program_analysis.dfg_page_store.reused_page_reference_count",
                       bounded_metric(copied_references));
        span.result("reused");
        return {};
    }

    /// Reads only the ObjectStore pages overlapping the requested row interval for one exact graph revision.
    [[nodiscard]] core::Result<DfgGraphSectionPage>
    read_section_page(std::string_view generation_id, std::string_view function_key, std::uint64_t graph_revision,
                      DfgGraphSection section, std::uint64_t offset, std::uint32_t page_size) const {
        telemetry::Span span{"program_analysis.dfg_page_store.read_section", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!valid_generation(generation_id) || function_key.empty() || function_key.size() > 16U * 1024U ||
            graph_revision == 0U || !valid_sqlite_integer(graph_revision) || page_size == 0U ||
            page_size > maximum_query_rows || !valid_sqlite_integer(offset)) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Global DFG page read has invalid identity or paging limits");
            span.fail(error, "validate_read");
            return std::unexpected(std::move(error));
        }
        const auto name = dfg_graph_section_name(section);
        if (name.empty()) {
            auto error =
                core::Error::make(core::DiagnosticCode::invalid_argument, "Global DFG graph section name is invalid");
            span.fail(error, "validate_section");
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.program_analysis.dfg_generation.id", generation_id);
        span.attribute("recode.program_analysis.graph_revision", static_cast<std::int64_t>(graph_revision));
        span.attribute("recode.program_analysis.graph_section", name);
        span.attribute("recode.program_analysis.graph_page.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.program_analysis.graph_page.limit", static_cast<std::int64_t>(page_size));

        std::unique_lock lock{mutex_};
        const std::array<std::string, 4U> directory_key{std::string{generation_id}, std::string{function_key},
                                                        std::string{name}, std::to_string(graph_revision)};
        const auto directory =
            connection_->query_text_rows("SELECT total_rows,page_size FROM program_analysis_dfg_graph_section_v1 "
                                         "WHERE generation_id=? AND function_key=? AND section=? AND graph_revision=?;",
                                         directory_key);
        if (!directory) {
            span.fail(directory.error(), "read_section_directory");
            return std::unexpected(directory.error());
        }
        if (directory->size() != 1U || directory->front().size() != 2U) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Durable Global DFG section pages are absent for this graph revision",
                                           "Rebuild the DFG generation to populate the section-page store.");
            span.fail(error, "section_pages_unavailable");
            return std::unexpected(std::move(error));
        }
        const auto total = parse_u64(directory->front()[0]);
        const auto stored_page_size = parse_u64(directory->front()[1]);
        if (!total || !stored_page_size || *stored_page_size != stored_rows_per_page || offset > *total) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "Global DFG section directory contains invalid counts or page size");
            span.fail(error, "validate_section_directory");
            return std::unexpected(std::move(error));
        }
        DfgGraphSectionPage result{graph_revision, *total, offset, {}, false};
        if (offset == *total) {
            span.attribute("recode.program_analysis.graph_page.total_rows", static_cast<std::int64_t>(*total));
            span.result("empty_page");
            return result;
        }
        const auto end = std::min(*total, offset + static_cast<std::uint64_t>(page_size));
        const auto first_page = offset / stored_rows_per_page;
        const auto last_page = (end - 1U) / stored_rows_per_page;
        const std::array<std::string, 6U> page_query{std::string{generation_id}, std::string{function_key},
                                                     std::string{name},          std::to_string(graph_revision),
                                                     std::to_string(first_page), std::to_string(last_page)};
        const auto pages = connection_->query_text_rows(
            "SELECT page_index,first_row,row_count,object_id,byte_length FROM program_analysis_dfg_graph_page_v1 "
            "WHERE generation_id=? AND function_key=? AND section=? AND graph_revision=? "
            "AND page_index>=? AND page_index<=? ORDER BY page_index;",
            page_query);
        if (!pages) {
            span.fail(pages.error(), "read_page_directory");
            return std::unexpected(pages.error());
        }
        if (pages->size() != last_page - first_page + 1U) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "Global DFG section pages contain a gap in the requested row range");
            span.fail(error, "validate_page_coverage");
            return std::unexpected(std::move(error));
        }
        // Serialize the SQLite directory lookups, then release the store lock before disk/object reads and JSON row
        // slicing. The selected page objects are immutable for a published graph revision.
        lock.unlock();
        std::uint64_t object_bytes{};
        for (const auto& row : *pages) {
            if (row.size() != 5U) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Global DFG page directory row has an invalid column count");
                span.fail(error, "validate_page_row");
                return std::unexpected(std::move(error));
            }
            const auto page_index = parse_u64(row[0]);
            const auto first_row = parse_u64(row[1]);
            const auto row_count = parse_u64(row[2]);
            const auto byte_length = parse_u64(row[4]);
            if (!page_index || !first_row || !row_count || !byte_length || *row_count == 0U ||
                *page_index < first_page || *page_index > last_page ||
                *first_row != *page_index * stored_rows_per_page || *row_count > stored_rows_per_page ||
                *byte_length > maximum_stored_page_bytes || row[3].size() != 64U) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Global DFG page directory contains invalid object metadata");
                span.fail(error, "validate_page_object_metadata");
                return std::unexpected(std::move(error));
            }
            const auto object_bytes_now = object_bytes + *byte_length;
            if (object_bytes_now > maximum_stored_page_bytes * 3U) {
                auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                               "Global DFG page query exceeded its bounded object-read budget");
                span.fail(error, "bound_page_object_reads");
                return std::unexpected(std::move(error));
            }
            object_bytes = object_bytes_now;
            objects::ObjectReference reference{objects::ObjectId{row[3]}, std::string{object_namespace},
                                               object_schema_version, *byte_length};
            const auto payload = object_store_->read_range(reference, 0U, *byte_length);
            if (!payload) {
                span.fail(payload.error(), "read_verified_page_object");
                return std::unexpected(payload.error());
            }
            const auto parsed = parse_page_lines(*payload, *first_row, *row_count, offset, end, result.rows_json);
            if (!parsed) {
                span.fail(parsed.error(), "decode_page_rows");
                return std::unexpected(parsed.error());
            }
        }
        const auto expected_count = end - offset;
        if (result.rows_json.size() != expected_count) {
            auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                           "Global DFG page objects did not provide the requested row interval");
            span.fail(error, "validate_result_count");
            return std::unexpected(std::move(error));
        }
        result.has_more = end < *total;
        span.attribute("recode.program_analysis.graph_page.total_rows", bounded_metric(*total));
        span.attribute("recode.program_analysis.graph_page.rows", static_cast<std::int64_t>(result.rows_json.size()));
        span.attribute("recode.program_analysis.graph_page.object_bytes", bounded_metric(object_bytes));
        span.attribute("recode.program_analysis.graph_page.has_more", result.has_more);
        span.result("read");
        return result;
    }

private:
    struct PendingPage final {
        std::uint64_t page_index{};
        std::uint64_t first_row{};
        std::uint64_t row_count{};
        objects::ObjectReference reference;
        std::string canonical_bytes;
    };

    ObjectStoreDfgGraphPageStore(std::shared_ptr<objects::ObjectStore> object_store,
                                 std::shared_ptr<storage::SqliteConnection> connection)
        : object_store_(std::move(object_store)), connection_(std::move(connection)) {}

    [[nodiscard]] core::Result<void> initialize() {
        if (const auto directory = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_dfg_graph_section_v1("
                "generation_id TEXT NOT NULL,function_key TEXT NOT NULL,section TEXT NOT NULL,"
                "graph_revision INTEGER NOT NULL CHECK(graph_revision>0),total_rows INTEGER NOT NULL CHECK(total_rows>=0),"
                "page_size INTEGER NOT NULL CHECK(page_size>0),writer_owner TEXT NOT NULL,"
                "PRIMARY KEY(generation_id,function_key,section,graph_revision)) WITHOUT ROWID;");
            !directory)
            return directory;
        if (const auto page = connection_->execute(
            "CREATE TABLE IF NOT EXISTS program_analysis_dfg_graph_page_v1("
            "generation_id TEXT NOT NULL,function_key TEXT NOT NULL,section TEXT NOT NULL,"
            "graph_revision INTEGER NOT NULL CHECK(graph_revision>0),page_index INTEGER NOT NULL CHECK(page_index>=0),"
            "first_row INTEGER NOT NULL CHECK(first_row>=0),row_count INTEGER NOT NULL CHECK(row_count>0),"
            "object_id TEXT NOT NULL,byte_length INTEGER NOT NULL CHECK(byte_length>=0),writer_owner TEXT NOT NULL,"
            "PRIMARY KEY(generation_id,function_key,section,graph_revision,page_index)) WITHOUT ROWID;");
            !page)
            return page;
        if (const auto pending = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_dfg_pending_object_v1("
                "object_id TEXT NOT NULL,byte_length INTEGER NOT NULL CHECK(byte_length>=0),"
                "generation_id TEXT NOT NULL,writer_fence INTEGER NOT NULL CHECK(writer_fence>0),"
                "writer_owner TEXT NOT NULL,PRIMARY KEY(object_id,generation_id,writer_fence)) WITHOUT ROWID;");
            !pending)
            return pending;
        if (const auto pending_index = connection_->execute(
            "CREATE INDEX IF NOT EXISTS program_analysis_dfg_pending_object_by_id_v1 "
            "ON program_analysis_dfg_pending_object_v1(generation_id,writer_fence,writer_owner,object_id);");
            !pending_index)
            return pending_index;
        if (const auto object_refs = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_dfg_graph_page_object_ref_v1("
                "object_id TEXT NOT NULL,generation_id TEXT NOT NULL,function_key TEXT NOT NULL,section TEXT NOT NULL,"
                "graph_revision INTEGER NOT NULL CHECK(graph_revision>0),page_index INTEGER NOT NULL CHECK(page_index>=0),"
                "byte_length INTEGER NOT NULL CHECK(byte_length>=0),"
                "PRIMARY KEY(object_id,generation_id,function_key,section,graph_revision,page_index)) WITHOUT ROWID;");
            !object_refs)
            return object_refs;
        if (const auto index_state = connection_->execute(
                "CREATE TABLE IF NOT EXISTS program_analysis_dfg_graph_page_object_ref_state_v1("
                "singleton INTEGER NOT NULL PRIMARY KEY CHECK(singleton=1),complete INTEGER NOT NULL CHECK(complete IN (0,1)),"
                "cursor_generation_id TEXT NOT NULL,cursor_function_key TEXT NOT NULL,cursor_section TEXT NOT NULL,"
                "cursor_graph_revision INTEGER NOT NULL CHECK(cursor_graph_revision>=0),"
                "cursor_page_index INTEGER NOT NULL CHECK(cursor_page_index>=0));");
            !index_state)
            return index_state;
        return connection_->execute(
            "INSERT OR IGNORE INTO program_analysis_dfg_graph_page_object_ref_state_v1("
            "singleton,complete,cursor_generation_id,cursor_function_key,cursor_section,cursor_graph_revision,"
            "cursor_page_index) VALUES(1,0,'','','',0,0);");
    }

    struct ObjectReferenceIndexBackfill final {
        std::uint64_t rows_backfilled{};
        bool complete{};
    };

    /// Backfills pre-existing page references in a keyset-bounded transaction without doing a project-open scan.
    [[nodiscard]] core::Result<ObjectReferenceIndexBackfill> backfill_graph_page_object_reference_index(
        std::uint32_t maximum_rows) {
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return std::unexpected(begun.error());
        const auto rollback = [&] { (void)connection_->execute("ROLLBACK;"); };
        const auto state = connection_->query_text_rows(
            "SELECT complete,cursor_generation_id,cursor_function_key,cursor_section,cursor_graph_revision,"
            "cursor_page_index FROM program_analysis_dfg_graph_page_object_ref_state_v1 WHERE singleton=1;");
        if (!state) {
            rollback();
            return std::unexpected(state.error());
        }
        if (state->size() != 1U || state->front().size() != 6U ||
            (state->front()[0] != "0" && state->front()[0] != "1")) {
            rollback();
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Graph-page object-reference backfill state is malformed"));
        }
        if (state->front()[0] == "1") {
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return std::unexpected(committed.error());
            }
            return ObjectReferenceIndexBackfill{0U, true};
        }
        const std::array<std::string, 6U> cursor{
            state->front()[1], state->front()[2], state->front()[3], state->front()[4], state->front()[5],
            std::to_string(maximum_rows)};
        const auto rows = connection_->query_text_rows(
            "SELECT generation_id,function_key,section,graph_revision,page_index,object_id,byte_length "
            "FROM program_analysis_dfg_graph_page_v1 "
            "WHERE (generation_id,function_key,section,graph_revision,page_index)>(?,?,?,?,?) "
            "ORDER BY generation_id,function_key,section,graph_revision,page_index LIMIT ?;",
            cursor);
        if (!rows) {
            rollback();
            return std::unexpected(rows.error());
        }
        if (rows->empty()) {
            if (const auto completed = connection_->execute(
                    "UPDATE program_analysis_dfg_graph_page_object_ref_state_v1 SET complete=1 WHERE singleton=1;");
                !completed) {
                rollback();
                return std::unexpected(completed.error());
            }
            if (const auto committed = connection_->execute("COMMIT;"); !committed) {
                rollback();
                return std::unexpected(committed.error());
            }
            return ObjectReferenceIndexBackfill{0U, true};
        }
        for (const auto& row : *rows) {
            if (row.size() != 7U || !parse_u64(row[3]) || !parse_u64(row[4]) || !parse_u64(row[6])) {
                rollback();
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Graph-page reference row is malformed during index backfill"));
            }
            const std::array<std::string, 7U> values{
                row[5], row[0], row[1], row[2], row[3], row[4], row[6]};
            const auto inserted = connection_->execute_cached(
                "INSERT OR IGNORE INTO program_analysis_dfg_graph_page_object_ref_v1("
                "object_id,generation_id,function_key,section,graph_revision,page_index,byte_length) "
                "VALUES(?,?,?,?,?,?,?);",
                values);
            if (!inserted) {
                rollback();
                return std::unexpected(inserted.error());
            }
        }
        const auto& last = rows->back();
        const bool complete = rows->size() < maximum_rows;
        const std::array<std::string, 6U> next_state{
            complete ? "1" : "0", last[0], last[1], last[2], last[3], last[4]};
        const auto saved = connection_->execute_cached(
            "UPDATE program_analysis_dfg_graph_page_object_ref_state_v1 SET complete=?,cursor_generation_id=?,"
            "cursor_function_key=?,cursor_section=?,cursor_graph_revision=?,cursor_page_index=? WHERE singleton=1;",
            next_state);
        if (!saved) {
            rollback();
            return std::unexpected(saved.error());
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return std::unexpected(committed.error());
        }
        return ObjectReferenceIndexBackfill{static_cast<std::uint64_t>(rows->size()), complete};
    }

    [[nodiscard]] core::Result<void> register_pending_page_objects(
        std::string_view generation_id, std::uint64_t writer_fence, std::string_view writer_owner,
        std::span<const PendingPage> pages) {
        if (pages.empty())
            return {};
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return begun;
        if (const auto fenced = check_generation_fence(generation_id, writer_fence, writer_owner); !fenced) {
            rollback();
            return fenced;
        }
        for (const auto& page : pages) {
            const std::array<std::string, 5U> values{
                page.reference.object_id.value(), std::to_string(page.reference.byte_length),
                std::string{generation_id}, std::to_string(writer_fence), std::string{writer_owner}};
            const auto inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_dfg_pending_object_v1(object_id,byte_length,generation_id,writer_fence,"
                "writer_owner) VALUES(?,?,?,?,?) ON CONFLICT(object_id,generation_id,writer_fence) DO UPDATE SET "
                "byte_length=excluded.byte_length,writer_owner=excluded.writer_owner;",
                values);
            if (!inserted) {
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

    [[nodiscard]] core::Result<void> write_page_rows(std::string_view generation_id, std::uint64_t writer_fence,
                                                     std::string_view writer_owner, std::string_view function_key,
                                                     std::uint64_t graph_revision, std::string_view section,
                                                     std::span<const PendingPage> pages) {
        if (pages.empty())
            return {};
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return begun;
        if (const auto fenced = check_generation_fence(generation_id, writer_fence, writer_owner); !fenced) {
            rollback();
            return fenced;
        }
        for (const auto& page : pages) {
            const std::array<std::string, 5U> reference_key{
                std::string{generation_id}, std::string{function_key}, std::string{section},
                std::to_string(graph_revision), std::to_string(page.page_index)};
            const auto old_reference_removed = connection_->execute_cached(
                "DELETE FROM program_analysis_dfg_graph_page_object_ref_v1 "
                "WHERE generation_id=? AND function_key=? AND section=? AND graph_revision=? AND page_index=?;",
                reference_key);
            if (!old_reference_removed) {
                rollback();
                return std::unexpected(old_reference_removed.error());
            }
            const std::array<std::string, 10U> values{
                std::string{generation_id}, std::string{function_key}, std::string{section},
                std::to_string(graph_revision), std::to_string(page.page_index), std::to_string(page.first_row),
                std::to_string(page.row_count), page.reference.object_id.value(),
                std::to_string(page.reference.byte_length), std::string{writer_owner}};
            const auto inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_dfg_graph_page_v1(generation_id,function_key,section,graph_revision,"
                "page_index,first_row,row_count,object_id,byte_length,writer_owner) VALUES(?,?,?,?,?,?,?,?,?,?) "
                "ON CONFLICT(generation_id,function_key,section,graph_revision,page_index) DO UPDATE SET "
                "first_row=excluded.first_row,row_count=excluded.row_count,object_id=excluded.object_id,"
                "byte_length=excluded.byte_length,writer_owner=excluded.writer_owner;", values);
            if (!inserted) {
                rollback();
                return std::unexpected(inserted.error());
            }
            const std::array<std::string, 7U> reference_values{
                page.reference.object_id.value(), std::string{generation_id}, std::string{function_key},
                std::string{section}, std::to_string(graph_revision), std::to_string(page.page_index),
                std::to_string(page.reference.byte_length)};
            const auto reference_inserted = connection_->execute_cached(
                "INSERT INTO program_analysis_dfg_graph_page_object_ref_v1("
                "object_id,generation_id,function_key,section,graph_revision,page_index,byte_length) "
                "VALUES(?,?,?,?,?,?,?);",
                reference_values);
            if (!reference_inserted) {
                rollback();
                return std::unexpected(reference_inserted.error());
            }
            const std::array<std::string, 3U> pending_values{
                page.reference.object_id.value(), std::string{generation_id}, std::to_string(writer_fence)};
            const auto pending_removed = connection_->execute_cached(
                "DELETE FROM program_analysis_dfg_pending_object_v1 "
                "WHERE object_id=? AND generation_id=? AND writer_fence=?;",
                pending_values);
            if (!pending_removed) {
                rollback();
                return std::unexpected(pending_removed.error());
            }
        }
        if (const auto committed = connection_->execute("COMMIT;"); !committed) {
            rollback();
            return committed;
        }
        return {};
    }

    [[nodiscard]] core::Result<void> write_section_directory(std::string_view generation_id,
                                                              std::uint64_t writer_fence,
                                                              std::string_view writer_owner,
                                                              std::string_view function_key,
                                                              std::uint64_t graph_revision,
                                                              std::string_view section, std::uint64_t total_rows) {
        std::scoped_lock lock{mutex_};
        if (const auto begun = connection_->execute("BEGIN IMMEDIATE;"); !begun)
            return begun;
        if (const auto fenced = check_generation_fence(generation_id, writer_fence, writer_owner); !fenced) {
            rollback();
            return fenced;
        }
        const std::array<std::string, 7U> values{std::string{generation_id}, std::string{function_key},
                                                 std::string{section}, std::to_string(graph_revision),
                                                 std::to_string(total_rows), std::to_string(stored_rows_per_page),
                                                 std::string{writer_owner}};
        const auto inserted = connection_->execute_cached(
            "INSERT INTO program_analysis_dfg_graph_section_v1(generation_id,function_key,section,graph_revision,"
            "total_rows,page_size,writer_owner) VALUES(?,?,?,?,?,?,?) "
            "ON CONFLICT(generation_id,function_key,section,graph_revision) DO UPDATE SET "
            "total_rows=excluded.total_rows,page_size=excluded.page_size,writer_owner=excluded.writer_owner;", values);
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

    [[nodiscard]] core::Result<void> check_generation_fence(std::string_view generation_id,
                                                            std::uint64_t writer_fence,
                                                            std::string_view writer_owner) const {
        const std::array<std::string, 1U> key{std::string{generation_id}};
        const auto row = connection_->query_text_rows(
            "SELECT writer_fence,writer_owner,state FROM program_analysis_dfg_generation_v1 WHERE generation_id=?;",
            key);
        if (!row)
            return std::unexpected(row.error());
        if (row->size() != 1U || row->front().size() != 3U || row->front()[0] != std::to_string(writer_fence) ||
            row->front()[1] != writer_owner || row->front()[2] != "staging")
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                      "Global DFG graph-page writer lost its generation fence"));
        return {};
    }

    [[nodiscard]] static core::Result<void> parse_page_lines(std::string_view payload, std::uint64_t page_first,
                                                              std::uint64_t page_count, std::uint64_t request_begin,
                                                              std::uint64_t request_end,
                                                              std::vector<std::string>& output) {
        std::uint64_t row_index{};
        std::size_t line_begin{};
        while (line_begin < payload.size()) {
            const auto newline = payload.find('\n', line_begin);
            if (newline == std::string_view::npos)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Global DFG page object ended with an incomplete row"));
            const auto line = payload.substr(line_begin, newline - line_begin);
            if (line.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Global DFG page object contains an empty row"));
            const auto absolute_row = page_first + row_index;
            if (absolute_row >= request_begin && absolute_row < request_end)
                output.emplace_back(line);
            ++row_index;
            line_begin = newline + 1U;
        }
        if (row_index != page_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Global DFG page object row count does not match its directory"));
        return {};
    }

    [[nodiscard]] static std::optional<std::uint64_t> parse_u64(std::string_view value) noexcept {
        std::uint64_t parsed{};
        const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
        if (error != std::errc{} || end != value.data() + value.size())
            return std::nullopt;
        return parsed;
    }

    [[nodiscard]] static bool valid_generation(std::string_view value) noexcept {
        return !value.empty() && value.size() <= 256U;
    }

    [[nodiscard]] static bool valid_sqlite_integer(std::uint64_t value) noexcept {
        return value <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    }

    [[nodiscard]] static std::int64_t bounded_metric(std::uint64_t value) noexcept {
        return static_cast<std::int64_t>(std::min(value,
            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
    }

    [[nodiscard]] static core::Result<void> fail(telemetry::Span& span, std::string_view stage,
                                                  core::Error error) {
        span.fail(error, stage);
        telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis", stage, error);
        return std::unexpected(std::move(error));
    }

    void rollback() const noexcept {
        static_cast<void>(connection_->execute("ROLLBACK;"));
    }

    std::shared_ptr<objects::ObjectStore> object_store_;
    std::shared_ptr<storage::SqliteConnection> connection_;
    mutable std::mutex mutex_;
};

} // namespace recode::runtime::program_analysis
