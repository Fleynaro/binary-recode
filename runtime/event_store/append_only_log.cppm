// Module purpose: This module owns framed append-only event-history I/O and torn-tail recovery, providing durable
// ordering independently of the storage backend.
export module recode.runtime.event_store.log;

import std;
import recode.core;
import recode.core.contracts.event_store;
import recode.core.events.event;
import recode.core.diagnostics;
import recode.runtime.event_store.codec;
import recode.runtime.storage.retained_blob_store;
import recode.runtime.storage.format_versions;
import recode.observability.telemetry;

export namespace recode::runtime::event_store {

namespace core = recode::core;
namespace storage = recode::runtime::storage;
namespace telemetry = recode::observability::telemetry;

/// Names deterministic write boundaries used to exercise event-log rollback and retry behavior.
enum class EventLogAppendFaultPoint : std::uint8_t {
    /// Runs after the complete frame header is written and before batch bytes begin.
    after_frame_header,
    /// Runs after a non-empty prefix of the batch payload is written.
    after_batch_payload_prefix,
    /// Runs immediately before the stream flush that makes the frame a successful append.
    before_commit_flush,
    /// Runs after the complete frame flush succeeds but before the append result is returned to its caller.
    after_commit_flush,
};

/// Optional test hook that returns true to inject a pre-commit I/O failure or a post-flush lost acknowledgement.
using EventLogAppendFaultInjector = std::function<bool(EventLogAppendFaultPoint)>;

/// Optional deterministic hasher override used to force bucket collisions in idempotency correctness tests.
using EventLogIdempotencyHashOverrideForTesting =
    std::function<std::size_t(std::string_view, std::string_view)>;

/// Collects optional persistence fault seams and retained-payload validation policy for events.log.
struct AppendOnlyLogOptions final {
    /// Optional deterministic event-frame failure hook; empty in normal project opens.
    EventLogAppendFaultInjector append_fault_injector;
    /// Optional deterministic retained-payload failure hook used by storage tests.
    storage::RetainedBlobFaultInjector retained_blob_fault_injector;
    /// Optional test-only hash override; an empty function selects the production full-width string hasher.
    EventLogIdempotencyHashOverrideForTesting idempotency_hash_override_for_testing;
    /// Payloads larger than this byte count are retained by digest beside the event log.
    std::size_t inline_payload_limit_bytes{1024U * 1024U};
    /// Verify every referenced blob before returning from open; later event reads always verify their selected blob.
    bool verify_retained_payloads_on_open{true};
    /// Optional non-owning SQLite history lookup that avoids rebuilding event-ID and idempotency maps in project RAM.
    std::weak_ptr<core::contracts::IEventLogIndex> projection_index;
    /// Project identity scoped by the optional projection index and this event-log file.
    std::optional<core::ProjectId> indexed_project;
};

/// Owns one append-only framed binary project history file.
class AppendOnlyLog final : public core::contracts::IEventStore {
public:
    /// Opens an existing log or creates its parent directory and empty file.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @return Recovered append-only log or the first history/blob integrity diagnostic.
    [[nodiscard]] static core::Result<std::shared_ptr<AppendOnlyLog>> open(std::filesystem::path path) {
        return open(std::move(path), AppendOnlyLogOptions{});
    }

    /// Opens a log with a deterministic append-frame fault observer configured.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param fault_injector Optional deterministic test hook; an empty hook preserves ordinary frame behavior.
    /// @return Recovered append-only log or a storage diagnostic.
    [[nodiscard]] static core::Result<std::shared_ptr<AppendOnlyLog>> open(std::filesystem::path path,
                                                                           EventLogAppendFaultInjector fault_injector) {
        AppendOnlyLogOptions options;
        options.append_fault_injector = std::move(fault_injector);
        return open(std::move(path), std::move(options));
    }

    /// Opens an event log and optionally verifies every retained payload referenced by its committed records.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param options Inline threshold, retained-payload validation policy, and deterministic persistence fault hooks.
    /// @return Recovered append-only log or a history/format diagnostic, and a payload diagnostic when eager checking
    /// is enabled.
    [[nodiscard]] static core::Result<std::shared_ptr<AppendOnlyLog>> open(std::filesystem::path path,
                                                                           AppendOnlyLogOptions options) {
        telemetry::Span span{"event_store.open", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "event_store"};
        span.attribute("recode.event_store.file_name", "events.log");
        span.attribute("recode.event_store.inline_payload_limit_bytes",
                       static_cast<std::int64_t>(options.inline_payload_limit_bytes));
        if (options.inline_payload_limit_bytes > storage::maximum_retained_payload_bytes) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "The event payload inline limit exceeds the retained size limit");
            span.attribute("recode.event_store.open.failure_stage", "validate_inline_limit");
            span.fail(error.message);
            return std::unexpected(std::move(error));
        }
        const auto retained_root = path.parent_path() / "event-blobs";
        telemetry::Span blob_span{"event_store.open.retained_blobs", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "storage"};
        auto blobs = storage::RetainedBlobStore::open(retained_root, std::move(options.retained_blob_fault_injector));
        if (!blobs) {
            blob_span.fail(blobs.error().message);
            span.attribute("recode.event_store.open.failure_stage", "retained_blob_store");
            span.fail("Event log could not open retained-payload storage");
            return std::unexpected(blobs.error());
        }
        blob_span.result("opened");
        auto result =
            std::shared_ptr<AppendOnlyLog>(new AppendOnlyLog(std::move(path), std::move(options.append_fault_injector),
                                                             std::move(*blobs), options.inline_payload_limit_bytes,
                                                              std::move(options.idempotency_hash_override_for_testing),
                                                              options.verify_retained_payloads_on_open,
                                                              std::move(options.projection_index),
                                                              std::move(options.indexed_project)));
        if (const auto recovered = result->recover(); !recovered) {
            span.attribute("recode.event_store.open.failure_stage", "recovery");
            span.fail("Event log recovery did not complete");
            return std::unexpected(recovered.error());
        }
        span.result("opened_and_recovered");
        return result;
    }

    /// Appends drafts with consecutive store-assigned identities.
    /// @param project Project identity that scopes this operation.
    /// @param drafts Event drafts to append and apply in one commit.
    [[nodiscard]] core::Result<core::contracts::AppendResult>
    append(const core::ProjectId& project, std::span<const core::events::EventDraft> drafts) override {
        telemetry::Span span{"event_store.append", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "event_store"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.event_store.append.input_draft_count", static_cast<std::int64_t>(drafts.size()));
        const auto lock_wait_started = std::chrono::steady_clock::now();
        std::unique_lock lock(mutex_);
        const auto writer_lock_wait = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - lock_wait_started);
        span.attribute("recode.event_store.append.writer_lock_wait_ms",
                       static_cast<std::int64_t>(writer_lock_wait.count()));
        std::size_t existing_duplicate_count{};
        std::size_t in_batch_duplicate_count{};
        std::size_t idempotency_index_candidates_examined{};
        std::size_t idempotency_hash_collisions{};
        std::size_t retained_payload_count{};
        std::uint64_t retained_payload_bytes{};
        std::map<std::string, std::size_t> event_type_counts;
        /// Serializes the capped event-family histogram without introducing one attribute per arbitrary type.
        const auto event_type_summary = [&event_type_counts] {
            std::string summary;
            for (const auto& [event_type, count] : event_type_counts) {
                if (!summary.empty())
                    summary.push_back(',');
                summary.append(event_type);
                summary.push_back('=');
                summary.append(std::to_string(count));
            }
            return summary;
        };
        std::size_t sequence_samples_suppressed{};
        std::string sequence_samples;
        /// Releases the writer lock before exporting a structured diagnostic and preserves the reached commit state.
        const auto fail_append = [&](std::string_view stage, const core::Error& diagnostic,
                                     bool history_committed = false,
                                     std::string_view commit_state = "not_committed")
            -> core::Result<core::contracts::AppendResult> {
            span.attribute("recode.event_store.append.failure_stage", stage);
            span.attribute("recode.error.code", core::diagnostic_code_name(diagnostic.code));
            span.attribute("recode.event_store.append.history_committed", history_committed);
            span.attribute("recode.event_store.append.commit_state", commit_state);
            span.attribute("recode.event_store.append.existing_idempotent_duplicate_count",
                           static_cast<std::int64_t>(existing_duplicate_count));
            span.attribute("recode.event_store.append.in_batch_duplicate_count",
                           static_cast<std::int64_t>(in_batch_duplicate_count));
            span.attribute("recode.event_store.append.idempotency_index_candidates_examined",
                           static_cast<std::int64_t>(idempotency_index_candidates_examined));
            span.attribute("recode.event_store.append.idempotency_hash_collisions",
                           static_cast<std::int64_t>(idempotency_hash_collisions));
            span.attribute("recode.event_store.append.idempotency_index_entry_count",
                           static_cast<std::int64_t>(idempotency_index_.size()));
            span.attribute("recode.event_store.append.event_type_counts", event_type_summary());
            if (!sequence_samples.empty())
                span.attribute("recode.event_store.append.sequence_samples", sequence_samples);
            span.attribute("recode.event_store.append.sequence_samples_suppressed_count",
                           static_cast<std::int64_t>(sequence_samples_suppressed));
            span.fail("Event-log append failed during " + std::string{stage});
            // Structured export may enqueue or allocate; never make an append error hold the single-writer lock for it.
            if (lock.owns_lock())
                lock.unlock();
            telemetry::log(history_committed ? telemetry::Severity::warning : telemetry::Severity::error,
                           "event_store", "Event-log append did not return a complete result",
                           std::array{telemetry::Field{"recode.project.id", project.value()},
                                      telemetry::Field{"recode.event_store.append.failure_stage", std::string{stage}},
                                      telemetry::Field{"recode.event_store.append.history_committed", history_committed},
                                      telemetry::Field{"recode.error.code",
                                                       std::string{core::diagnostic_code_name(diagnostic.code)}},
                                      telemetry::Field{"recode.error.message", diagnostic.message},
                                      telemetry::Field{"recode.error.remediation", diagnostic.remediation},
                                      telemetry::Field{"recode.event_store.append.idempotency_index_candidates_examined",
                                                       static_cast<std::int64_t>(idempotency_index_candidates_examined)},
                                      telemetry::Field{"recode.event_store.append.idempotency_hash_collisions",
                                                       static_cast<std::int64_t>(idempotency_hash_collisions)},
                                      telemetry::Field{"recode.event_store.append.event_type_counts",
                                                       event_type_summary()}});
            return std::unexpected(diagnostic);
        };
        if (closed_)
            return fail_append("validate_open", core::Error::make(core::DiagnosticCode::project_closed,
                                                                   "Event store is closed"));
        if (drafts.size() > core::contracts::maximum_event_batch_event_count)
            return fail_append("validate_batch_count",
                               core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "An event append exceeds the supported per-frame event count",
                                                 "Use the bounded project commit path to publish this operation in chunks."));
        std::uint64_t source_payload_bytes{};
        std::uint64_t estimated_staging_bytes{sizeof(std::uint64_t)};
        for (const auto& draft : drafts) {
            if (draft.payload.size() > core::contracts::maximum_event_batch_input_bytes - source_payload_bytes)
                return fail_append("validate_batch_bytes",
                                   core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "An event append exceeds the supported staged payload size",
                                                     "Use bounded chunks or split an individual event payload."));
            source_payload_bytes += draft.payload.size();
            const auto estimated_draft_bytes = core::contracts::estimate_event_draft_storage_bytes(draft);
            if (estimated_staging_bytes > core::contracts::maximum_event_batch_encoded_bytes - sizeof(std::uint64_t) ||
                estimated_draft_bytes > core::contracts::maximum_event_batch_encoded_bytes - estimated_staging_bytes -
                                            sizeof(std::uint64_t))
                return fail_append("validate_batch_staging_bytes",
                                   core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "An event append exceeds the supported encoded staging size",
                                                     "Use the bounded project commit path or reduce individual event metadata."));
            estimated_staging_bytes += estimated_draft_bytes + sizeof(std::uint64_t);
        }
        std::unordered_map<std::string, core::contracts::EventIdempotencyMatch> projection_candidates;
        const auto projection_index = projection_index_.lock();
        if (projection_index && indexed_project_ && *indexed_project_ == project) {
            const auto durable_head = projection_index->event_history_head(project);
            if (!durable_head)
                return fail_append("read_projection_history_head", durable_head.error());
            // Once SQLite has committed the current event-log head, its B-tree is authoritative for old keys; only
            // retain the small unprojected tail so a lost acknowledgement can still be retried in this process.
            if ((*durable_head && (**durable_head).revision.value == last_global_sequence_) ||
                (!*durable_head && last_global_sequence_ == 0U)) {
                event_id_index_.clear();
                idempotency_index_.clear();
            }
            std::vector<std::string_view> requested_keys;
            requested_keys.reserve(drafts.size());
            for (const auto& draft : drafts)
                if (draft.project == project && !draft.idempotency_key.empty())
                    requested_keys.push_back(draft.idempotency_key);
            if (!requested_keys.empty()) {
                const auto indexed_matches = projection_index->event_idempotency_matches(project, requested_keys);
                if (!indexed_matches)
                    return fail_append("lookup_projection_idempotency_keys", indexed_matches.error());
                projection_candidates.reserve(indexed_matches->size());
                for (auto& match : *indexed_matches)
                    projection_candidates.try_emplace(match.idempotency_key, std::move(match));
            }
        }
        const auto previous = last_global_sequence_;
        span.attribute("recode.project.revision.before", static_cast<std::int64_t>(previous));
        core::contracts::AppendResult result{core::Revision{previous}, core::Revision{previous}, {}};
        StagedIdempotencyIndex staged_idempotency_index;
        staged_idempotency_index.reserve(drafts.size());
        std::vector<std::size_t> new_event_result_indices;
        new_event_result_indices.reserve(drafts.size());
        // Preserve the caller's draft ordering while recording which new result envelope supplies blob metadata.
        std::vector<std::optional<std::size_t>> result_staged_event_indices;
        result_staged_event_indices.reserve(drafts.size());
        auto staged_next_sequence = next_sequence_;
        auto staged_sequence_exhausted = sequence_exhausted_;
        auto committed_sequence = previous;
        const auto draft_classification_started = std::chrono::steady_clock::now();
        for (const auto& draft : drafts) {
            if (event_type_counts.contains(draft.event_type))
                ++event_type_counts[draft.event_type];
            else if (event_type_counts.size() < 15U)
                event_type_counts.emplace(draft.event_type, 1U);
            else
                ++event_type_counts["other"];
            if (draft.project != project)
                return fail_append("validate_project",
                                   core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Event draft belongs to a different project"));
            auto duplicate_match = find_committed_idempotency_candidate(
                project, draft.idempotency_key, idempotency_index_candidates_examined, idempotency_hash_collisions,
                &projection_candidates);
            if (!duplicate_match)
                return fail_append("idempotency_index_lookup", duplicate_match.error());
            if (*duplicate_match) {
                auto& duplicate = (**duplicate_match).event;
                if (!draft_matches_event(draft, duplicate)) {
                    // Event type and aggregate kind identify the faulty producer key without exposing serialized data.
                    const auto conflict_context = " for " + draft.event_type + " in " + draft.aggregate_kind;
                    return fail_append("idempotency_content_check",
                                       core::Error::make(
                                           core::DiagnosticCode::conflict,
                                           "An event idempotency key was reused for different event content" +
                                               conflict_context,
                                           "Use a new command or producer-run identity for the distinct event."));
                }
                ++existing_duplicate_count;
                const auto duplicate_sequence = duplicate.global_sequence;
                result.batch.events.push_back(std::move(duplicate));
                result_staged_event_indices.emplace_back(std::nullopt);
                committed_sequence = std::max(committed_sequence, duplicate_sequence);
                continue;
            }
            const auto staged_duplicate_index = find_staged_idempotency_candidate(
                result.batch.events, staged_idempotency_index, project, draft.idempotency_key,
                idempotency_index_candidates_examined, idempotency_hash_collisions);
            if (staged_duplicate_index) {
                const auto& staged_duplicate = result.batch.events[*staged_duplicate_index];
                if (!draft_matches_event(draft, staged_duplicate)) {
                    // Batch conflicts need the same bounded identity context while keeping event payloads private.
                    const auto conflict_context = " for " + draft.event_type + " in " + draft.aggregate_kind;
                    return fail_append("batch_idempotency_content_check",
                                       core::Error::make(
                                           core::DiagnosticCode::conflict,
                                           "An event batch reused one idempotency key for different event content" +
                                               conflict_context,
                                           "Give each distinct event in the batch its own stable idempotency key."));
                }
                ++in_batch_duplicate_count;
                result.batch.events.push_back(staged_duplicate);
                result_staged_event_indices.emplace_back(*staged_duplicate_index);
                committed_sequence = std::max(committed_sequence, staged_duplicate.global_sequence);
                continue;
            }
            if (staged_sequence_exhausted)
                return fail_append("validate_sequence_capacity",
                                   core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The event sequence space is exhausted"));
            core::events::EventEnvelope event;
            event.event_id = core::EventId{core::make_identifier("event", staged_next_sequence)};
            event.global_sequence = staged_next_sequence;
            if (staged_next_sequence == std::numeric_limits<std::uint64_t>::max())
                staged_sequence_exhausted = true;
            else
                ++staged_next_sequence;
            event.project = project;
            event.aggregate_kind = draft.aggregate_kind;
            event.aggregate_id = draft.aggregate_id;
            event.event_type = draft.event_type;
            event.schema_version = draft.schema_version;
            event.created_at = static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                              std::chrono::system_clock::now().time_since_epoch())
                                                              .count());
            event.correlation = draft.correlation;
            event.causation = draft.causation;
            event.source_service = draft.source_service;
            event.idempotency_key = draft.idempotency_key;
            event.payload = draft.payload;
            event.payload_length = event.payload.size();
            const auto result_index = result.batch.events.size();
            const auto event_sequence = event.global_sequence;
            result.batch.events.push_back(std::move(event));
            result_staged_event_indices.emplace_back(result_index);
            new_event_result_indices.push_back(result_index);
            committed_sequence = std::max(committed_sequence, event_sequence);
            const auto& staged_event = result.batch.events.back();
            if (!staged_event.idempotency_key.empty())
                staged_idempotency_index.emplace(idempotency_hash(project, staged_event.idempotency_key), result_index);
        }
        span.attribute("recode.event_store.append.draft_classification_ms",
                       static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                     std::chrono::steady_clock::now() - draft_classification_started)
                                                     .count()));
        if (telemetry::enabled(telemetry::Severity::trace, "event_store")) {
            constexpr std::size_t maximum_sequence_samples = 16U;
            const auto sample_count = std::min(new_event_result_indices.size(), maximum_sequence_samples);
            for (std::size_t index = 0; index < sample_count; ++index) {
                const auto& event = result.batch.events[new_event_result_indices[index]];
                if (!sequence_samples.empty())
                    sequence_samples.push_back(',');
                sequence_samples.append(event.event_type);
                sequence_samples.push_back('@');
                sequence_samples.append(std::to_string(event.global_sequence));
            }
            sequence_samples_suppressed = new_event_result_indices.size() - sample_count;
            span.attribute("recode.event_store.append.sequence_samples", sequence_samples);
            span.attribute("recode.event_store.append.sequence_sample_limit",
                           static_cast<std::int64_t>(maximum_sequence_samples));
            span.attribute("recode.event_store.append.sequence_samples_suppressed_count",
                           static_cast<std::int64_t>(sequence_samples_suppressed));
        }
        const auto duplicate_event_count = existing_duplicate_count + in_batch_duplicate_count;
        EventIdIndex staged_event_id_index;

        if (!new_event_result_indices.empty()) {
            if (staged_idempotency_index.size() > idempotency_index_.max_size() - idempotency_index_.size())
                return fail_append("reserve_idempotency_index",
                                   core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The event batch exceeds the supported in-memory index size"));
            if (new_event_result_indices.size() > event_id_index_.max_size() - event_id_index_.size())
                return fail_append("reserve_event_id_index",
                                   core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The event batch exceeds the supported identity-index size"));

            // Allocate the compact location index and frame slot before the durability boundary so the committed
            // bytes cannot be left without a usable in-process lookup after flush.
            const auto required_index_count = idempotency_index_.size() + staged_idempotency_index.size();
            idempotency_index_.reserve(required_index_count);
            event_id_index_.reserve(event_id_index_.size() + new_event_result_indices.size());
            staged_event_id_index.reserve(new_event_result_indices.size());
            frames_.reserve(frames_.size() + 1U);
            const auto [project_revision, inserted_project_revision] =
                last_revision_by_project_.try_emplace(project.value(), 0U);
            static_cast<void>(project_revision);
            static_cast<void>(inserted_project_revision);

            // Validate the whole command first; otherwise a later conflict could leave a needless retained blob.
            const auto retained_payload_started = std::chrono::steady_clock::now();
            for (const auto result_index : new_event_result_indices) {
                auto& event = result.batch.events[result_index];
                if (event.payload.size() > inline_payload_limit_bytes_) {
                    auto retained = blob_store_->put(event.payload);
                    if (!retained) {
                        span.attribute("recode.event_store.append.retained_payload_prepare_ms",
                                       static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                                     std::chrono::steady_clock::now() -
                                                                     retained_payload_started)
                                                                     .count()));
                        return fail_append("retained_payload_put", retained.error());
                    }
                    event.payload_reference = std::move(*retained);
                    ++retained_payload_count;
                    retained_payload_bytes += event.payload_length;
                }
                event.checksum = core::events::checksum(EventCodec::encode(event));
            }
            // Mirror retained-payload metadata by the source result ordinal; a nested ID search would reintroduce
            // quadratic work for large unique batches after indexed lookup became constant-time.
            for (std::size_t result_index = 0; result_index < result_staged_event_indices.size(); ++result_index)
                if (result_staged_event_indices[result_index] &&
                    *result_staged_event_indices[result_index] != result_index)
                    result.batch.events[result_index] = result.batch.events[*result_staged_event_indices[result_index]];
            span.attribute("recode.event_store.append.retained_payload_prepare_ms",
                           static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                         std::chrono::steady_clock::now() - retained_payload_started)
                                                         .count()));
            std::error_code size_error;
            const auto original_size = std::filesystem::file_size(path_, size_error);
            if (size_error)
                return fail_append("measure_log_size",
                                   core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to determine the event-log append position"));
            const auto pre_append_fingerprint = current_file_fingerprint();
            const auto batch_encoding_started = std::chrono::steady_clock::now();
            const auto batch_payload = encode_batch(result.batch.events, new_event_result_indices);
            span.attribute("recode.event_store.append.batch_encoding_ms",
                           static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                         std::chrono::steady_clock::now() - batch_encoding_started)
                                                         .count()));
            if (!batch_payload)
                return fail_append("encode_batch", batch_payload.error());
            if (batch_payload->size() > maximum_event_frame_payload_bytes_)
                return fail_append("validate_frame_size",
                                   core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The encoded event frame exceeds the supported payload limit",
                                                     "Reduce event metadata or publish the operation in smaller chunks."));
            if (original_size > std::numeric_limits<std::uint64_t>::max() - frame_header_size_ ||
                batch_payload->size() > std::numeric_limits<std::uint64_t>::max() -
                                            static_cast<std::uint64_t>(original_size) - frame_header_size_)
                return fail_append("validate_log_offset",
                                   core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The event log is too large to represent another frame offset"));
            const auto payload_offset = static_cast<std::uint64_t>(original_size) + frame_header_size_;
            IdempotencyIndex staged_location_index;
            staged_location_index.reserve(staged_idempotency_index.size());
            auto member_offset = static_cast<std::uint64_t>(sizeof(std::uint64_t));
            for (const auto result_index : new_event_result_indices) {
                const auto& event = result.batch.events[result_index];
                const auto encoded = EventCodec::encode(event);
                if (encoded.size() > std::numeric_limits<std::uint64_t>::max() - member_offset -
                                         sizeof(std::uint64_t))
                    return fail_append("index_frame_members",
                                       core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "An event member offset exceeds the supported frame size"));
                const EventLocation location{static_cast<std::uint64_t>(original_size),
                                             payload_offset + member_offset + sizeof(std::uint64_t),
                                             static_cast<std::uint64_t>(encoded.size())};
                if (event_id_index_.contains(event.event_id.value()) ||
                    !staged_event_id_index.emplace(event.event_id.value(), location).second)
                    return fail_append("index_event_id",
                                       core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "A committed event identity is already present in the event log"));
                if (!event.idempotency_key.empty()) {
                    staged_location_index.emplace(idempotency_hash(project, event.idempotency_key), location);
                }
                member_offset += sizeof(std::uint64_t) + static_cast<std::uint64_t>(encoded.size());
            }
            auto next_prefix_identity = history_prefix_identity_;
            for (const auto result_index : new_event_result_indices)
                next_prefix_identity = extend_prefix_identity(next_prefix_identity, result.batch.events[result_index]);
            const auto& final_event = result.batch.events[new_event_result_indices.back()];
            FrameLocation frame_location{static_cast<std::uint64_t>(original_size), payload_offset,
                                          static_cast<std::uint64_t>(batch_payload->size()), format_version_,
                                          core::events::checksum(*batch_payload),
                                          result.batch.events[new_event_result_indices.front()].global_sequence,
                                          final_event.global_sequence, new_event_result_indices.size(),
                                          final_event.project.value(), final_event.event_id.value(),
                                          next_prefix_identity};
            span.attribute("recode.event_store.append.encoded_payload_bytes",
                           static_cast<std::int64_t>(batch_payload->size()));
            span.attribute("recode.event_store.append.frame_bytes",
                           static_cast<std::int64_t>(magic_.size() + sizeof(std::uint32_t) + sizeof(std::uint64_t) +
                                                     sizeof(std::uint32_t) + batch_payload->size()));

            const auto frame_write_started = std::chrono::steady_clock::now();
            std::ofstream output(path_, std::ios::binary | std::ios::app);
            if (!output) {
                span.attribute("recode.event_store.append.frame_write_flush_ms",
                               static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                             std::chrono::steady_clock::now() - frame_write_started)
                                                             .count()));
                return fail_append("open_for_append",
                                   core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to open events.log for append",
                                                     "Check the project directory permissions."));
            }
            const auto frame_checksum = core::events::checksum(*batch_payload);
            if (!write_frame(output, *batch_payload, frame_checksum, format_version_, fault_injector_)) {
                span.attribute("recode.event_store.append.frame_write_flush_ms",
                               static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                             std::chrono::steady_clock::now() - frame_write_started)
                                                             .count()));
                output.close();
                if (const auto rollback = rollback_incomplete_append(original_size); !rollback) {
                    span.attribute("recode.event_store.append.rollback_confirmed", false);
                    return fail_append("rollback_after_frame_write", rollback.error(), false, "unknown");
                }
                span.attribute("recode.event_store.append.rollback_confirmed", true);
                return fail_append("write_frame", core::Error::make(
                                                        core::DiagnosticCode::io_failure,
                                                        "Unable to append a complete event batch"));
            }
            // The test seam fails before the durability boundary so this path exercises the same rollback as a real
            // stream failure, without sleeping or depending on a read-only filesystem race.
            if (should_inject_fault(fault_injector_, EventLogAppendFaultPoint::before_commit_flush))
                output.setstate(std::ios::badbit);
            output.flush();
            if (!output) {
                span.attribute("recode.event_store.append.frame_write_flush_ms",
                               static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                             std::chrono::steady_clock::now() - frame_write_started)
                                                             .count()));
                output.close();
                if (const auto rollback = rollback_incomplete_append(original_size); !rollback) {
                    span.attribute("recode.event_store.append.rollback_confirmed", false);
                    return fail_append("rollback_after_stream_flush_failure", rollback.error(), false, "unknown");
                }
                span.attribute("recode.event_store.append.rollback_confirmed", true);
                return fail_append("stream_flush",
                                   core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to flush the committed event batch"));
            }
            span.attribute("recode.event_store.append.frame_write_flush_ms",
                           static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                         std::chrono::steady_clock::now() - frame_write_started)
                                                         .count()));
            const auto expected_file_size = static_cast<std::uint64_t>(original_size) + frame_header_size_ +
                                            static_cast<std::uint64_t>(batch_payload->size());
            const bool checksum_cache_preserved =
                pre_append_fingerprint && pre_append_fingerprint->size == original_size &&
                preserve_frame_checksum_cache_after_append(*pre_append_fingerprint, expected_file_size);
            span.attribute("recode.event_store.append.frame_checksum_cache_preserved", checksum_cache_preserved);
            const bool function_event_cache_preserved =
                pre_append_fingerprint && pre_append_fingerprint->size == original_size &&
                preserve_function_event_cache_after_append(*pre_append_fingerprint, expected_file_size);
            span.attribute("recode.event_store.append.function_cache_preserved", function_event_cache_preserved);
            // A post-flush callback models an acknowledgement lost after the complete frame crossed the stream
            // boundary. Preserve its committed identities and report pending publication; rolling it back could
            // destroy history that a retry or recovery reader is already entitled to observe.
            const bool append_acknowledgement_lost =
                should_inject_fault(fault_injector_, EventLogAppendFaultPoint::after_commit_flush);
            frames_.push_back(frame_location);
            event_id_index_.merge(staged_event_id_index);
            idempotency_index_.merge(staged_location_index);
            history_prefix_identity_ = std::move(next_prefix_identity);
            for (const auto result_index : new_event_result_indices) {
                const auto& event = result.batch.events[result_index];
                last_revision_by_project_.insert_or_assign(event.project.value(), event.global_sequence);
            }
            last_global_sequence_ = result.batch.events[new_event_result_indices.back()].global_sequence;
            projection_history_head_ = core::contracts::EventHistoryPosition{
                project, core::Revision{last_global_sequence_},
                result.batch.events[new_event_result_indices.back()].event_id, history_prefix_identity_};
            event_count_ += new_event_result_indices.size();
            next_sequence_ = staged_next_sequence;
            sequence_exhausted_ = staged_sequence_exhausted;
            span.attribute("recode.event_store.append.commit_state", "stream_flushed_and_indexed");
            span.attribute("recode.event_store.append.durability", "stream_flush_only");
            span.attribute("recode.event_store.append.new_event_count",
                           static_cast<std::int64_t>(new_event_result_indices.size()));
            span.attribute("recode.event_store.append.idempotent_duplicate_count",
                           static_cast<std::int64_t>(duplicate_event_count));
            span.attribute("recode.event_store.append.existing_idempotent_duplicate_count",
                           static_cast<std::int64_t>(existing_duplicate_count));
            span.attribute("recode.event_store.append.in_batch_duplicate_count",
                           static_cast<std::int64_t>(in_batch_duplicate_count));
            span.attribute("recode.event_store.append.idempotency_index_candidates_examined",
                       static_cast<std::int64_t>(idempotency_index_candidates_examined));
            span.attribute("recode.event_store.append.idempotency_hash_collisions",
                       static_cast<std::int64_t>(idempotency_hash_collisions));
            span.attribute("recode.event_store.append.idempotency_index_entry_count",
                       static_cast<std::int64_t>(idempotency_index_.size()));
            span.attribute("recode.event_store.append.event_type_counts", event_type_summary());
            span.attribute("recode.event_store.append.retained_payload_count",
                           static_cast<std::int64_t>(retained_payload_count));
            span.attribute("recode.event_store.append.retained_payload_bytes",
                           static_cast<std::int64_t>(retained_payload_bytes));
            span.attribute("recode.project.revision.committed", static_cast<std::int64_t>(committed_sequence));
            if (append_acknowledgement_lost)
                return fail_append("post_flush_acknowledgement", core::Error::make(
                                                                    core::DiagnosticCode::committed_projection_pending,
                                                                    "The event batch is committed to history, but the append acknowledgement was lost",
                                                                    "Retry the same command with identical idempotency keys or recover the project event history."),
                                   true, "committed");
        }
        result.committed_revision = core::Revision{committed_sequence};
        const bool history_advanced = result.committed_revision.value > result.previous_revision.value;
        span.attribute("recode.event_store.append.new_event_count",
                       static_cast<std::int64_t>(new_event_result_indices.size()));
        span.attribute("recode.event_store.append.idempotent_duplicate_count",
                       static_cast<std::int64_t>(duplicate_event_count));
        span.attribute("recode.event_store.append.existing_idempotent_duplicate_count",
                       static_cast<std::int64_t>(existing_duplicate_count));
        span.attribute("recode.event_store.append.in_batch_duplicate_count",
                       static_cast<std::int64_t>(in_batch_duplicate_count));
        span.attribute("recode.event_store.append.idempotency_index_candidates_examined",
                           static_cast<std::int64_t>(idempotency_index_candidates_examined));
        span.attribute("recode.event_store.append.idempotency_hash_collisions",
                           static_cast<std::int64_t>(idempotency_hash_collisions));
        span.attribute("recode.event_store.append.idempotency_index_entry_count",
                           static_cast<std::int64_t>(idempotency_index_.size()));
        span.attribute("recode.event_store.append.event_type_counts", event_type_summary());
        span.attribute("recode.event_store.append.retained_payload_count",
                       static_cast<std::int64_t>(retained_payload_count));
        span.attribute("recode.event_store.append.retained_payload_bytes",
                       static_cast<std::int64_t>(retained_payload_bytes));
        span.attribute("recode.project.revision.committed", static_cast<std::int64_t>(result.committed_revision.value));
        span.attribute("recode.event_store.append.durability",
                       new_event_result_indices.empty() ? "no_new_frame" : "stream_flush_only");
        span.result(history_advanced ? (duplicate_event_count == 0U ? "appended" : "appended_with_duplicates")
                                     : (duplicate_event_count == 0U ? "empty" : "idempotent_replay"));
        // Release the serialized append lane before the structured record touches the SDK logger.
        lock.unlock();
        telemetry::log(telemetry::Severity::debug, "event_store", "Event-log append completed",
                       std::array{telemetry::Field{"recode.project.id", project.value()},
                                  telemetry::Field{"recode.event_store.append.input_draft_count",
                                                   static_cast<std::int64_t>(drafts.size())},
                                  telemetry::Field{"recode.event_store.append.new_event_count",
                                                   static_cast<std::int64_t>(new_event_result_indices.size())},
                                  telemetry::Field{"recode.event_store.append.idempotent_duplicate_count",
                                                   static_cast<std::int64_t>(duplicate_event_count)},
                                  telemetry::Field{"recode.event_store.append.existing_idempotent_duplicate_count",
                                                   static_cast<std::int64_t>(existing_duplicate_count)},
                                  telemetry::Field{"recode.event_store.append.in_batch_duplicate_count",
                                                   static_cast<std::int64_t>(in_batch_duplicate_count)},
                                  telemetry::Field{"recode.event_store.append.idempotency_index_candidates_examined",
                                                   static_cast<std::int64_t>(idempotency_index_candidates_examined)},
                                  telemetry::Field{"recode.event_store.append.idempotency_hash_collisions",
                                                   static_cast<std::int64_t>(idempotency_hash_collisions)},
                                  telemetry::Field{"recode.event_store.append.idempotency_index_entry_count",
                                                   static_cast<std::int64_t>(idempotency_index_.size())},
                                  telemetry::Field{"recode.event_store.append.event_type_counts",
                                                   event_type_summary()},
                                  telemetry::Field{"recode.event_store.append.retained_payload_count",
                                                   static_cast<std::int64_t>(retained_payload_count)},
                                  telemetry::Field{"recode.event_store.append.retained_payload_bytes",
                                                   static_cast<std::int64_t>(retained_payload_bytes)},
                                  telemetry::Field{"recode.project.revision.previous",
                                                   static_cast<std::int64_t>(result.previous_revision.value)},
                                  telemetry::Field{"recode.project.revision.committed",
                                                   static_cast<std::int64_t>(result.committed_revision.value)},
                                  telemetry::Field{"recode.event_store.append.durability",
                                                   std::string{new_event_result_indices.empty() ? "no_new_frame"
                                                                                               : "stream_flush_only"}}});
        return result;
    }

    /// Returns events at or after a global event sequence.
    /// @param project Project identity that scopes this operation.
    /// @param from Address or replay position from which to begin the operation.
    [[nodiscard]] core::Result<core::contracts::EventStream> read(const core::ProjectId& project,
                                                                  core::Revision from) const override {
        telemetry::Span span{"event_store.read", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "event_store"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.event_store.read.from_sequence", static_cast<std::int64_t>(from.value));
        core::contracts::EventStream stream;
        std::uint64_t copied_payload_bytes{};
        const core::contracts::EventBatchVisitor collect = [&](
            std::span<const core::events::EventEnvelope> events) -> core::Result<void> {
            for (const auto& event : events) {
                copied_payload_bytes += event.payload.size();
                stream.events.push_back(event);
            }
            return {};
        };
        if (const auto loaded = for_each_batch(project, from, core::contracts::maximum_event_batch_event_count,
                                               collect);
            !loaded) {
            span.fail(loaded.error(), "history_stream");
            return std::unexpected(loaded.error());
        }
        span.attribute("recode.event_store.read.event_count", static_cast<std::int64_t>(stream.events.size()));
        span.attribute("recode.event_store.read.payload_bytes_copied",
                       static_cast<std::int64_t>(copied_payload_bytes));
        span.attribute("recode.event_store.read.first_sequence",
                       stream.events.empty() ? 0 : static_cast<std::int64_t>(stream.events.front().global_sequence));
        span.attribute("recode.event_store.read.last_sequence",
                       stream.events.empty() ? 0 : static_cast<std::int64_t>(stream.events.back().global_sequence));
        span.result("loaded");
        return stream;
    }

    /// Reads and verifies one exact event selected from the project history index.
    /// @param project Project identity that scopes the requested record.
    /// @param event_id Stable identity of the event whose authoritative envelope is requested.
    /// @return The hydrated event, an empty optional when no matching identity exists, or an integrity/I/O diagnostic.
    [[nodiscard]] core::Result<std::optional<core::events::EventEnvelope>>
    read_event(const core::ProjectId& project, const core::EventId& event_id) const override {
        telemetry::Span span{"event_store.read_event", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "event_store", nullptr,
                             telemetry::detailed_span_enabled("event_store.read_event", "event_store")};
        span.attribute("recode.project.id", project.value());
        const auto lock_wait_started = std::chrono::steady_clock::now();
        std::shared_lock lock(mutex_);
        span.attribute("recode.event_store.read.lock_wait_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - lock_wait_started)
                           .count());
        const auto projection_index = projection_index_.lock();
        const auto location = event_id_index_.find(event_id.value());
        if (location == event_id_index_.end()) {
            if (!projection_index || !indexed_project_ || *indexed_project_ != project) {
                span.result("not_found");
                return std::optional<core::events::EventEnvelope>{};
            }
            const std::array requested_ids{event_id};
            const auto sequences = projection_index->event_sequences(project, requested_ids);
            if (!sequences) {
                span.fail(sequences.error(), "resolve_sqlite_event_id");
                return std::unexpected(sequences.error());
            }
            if (sequences->empty() || !sequences->front()) {
                span.result("not_found");
                return std::optional<core::events::EventEnvelope>{};
            }
            const auto frame = find_frame_for_sequence(sequences->front()->value);
            if (frame == frames_.end()) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A SQLite event identity points outside the indexed event-log frame ranges",
                    "Rebuild the disposable SQLite projection from the verified event log.");
                span.fail(error, "resolve_sqlite_event_frame");
                return std::unexpected(error);
            }
            const auto fingerprint = current_file_fingerprint();
            auto checksum_disposition = FrameChecksumDisposition::verified_now;
            auto event = [&]() -> core::Result<core::events::EventEnvelope> {
                if (!fingerprint)
                    return read_event_for_sequence(*frame, project, event_id, *sequences->front(), true);

                std::ifstream input(path_, std::ios::binary);
                if (!input)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::io_failure,
                        "Unable to open events.log for sequence-indexed event lookup"));
                const auto verified = verify_frame_checksum_once(input, *frame, *fingerprint);
                if (!verified)
                    return std::unexpected(verified.error());
                checksum_disposition = *verified;
                return read_event_for_sequence(input, *frame, project, event_id, *sequences->front(), false);
            }();
            if (!event) {
                span.fail(event.error(), "decode_sqlite_indexed_event");
                return std::unexpected(event.error());
            }
            const bool checksum_cache_hit = checksum_disposition == FrameChecksumDisposition::cache_hit;
            const bool checksum_coalesced = checksum_disposition == FrameChecksumDisposition::coalesced;
            span.attribute("recode.event.sequence", static_cast<std::int64_t>(event->global_sequence));
            span.attribute("recode.event.payload_bytes", static_cast<std::int64_t>(event->payload_length));
            span.attribute("recode.event_store.read.frame_checksum_cache_hit", checksum_cache_hit);
            span.attribute("recode.event_store.read.frame_checksum_coalesced", checksum_coalesced);
            span.attribute("recode.event_store.read.frame_checksum_bytes",
                           checksum_cache_hit || checksum_coalesced ? 0 : static_cast<std::int64_t>(frame->payload_size));
            span.result("loaded_from_sqlite_index");
            return std::optional<core::events::EventEnvelope>{std::move(*event)};
        }
        const auto frame = find_frame(location->second.frame_offset);
        if (frame == frames_.end()) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "An event identity points to a missing event-log frame");
            span.fail(error, "resolve_event_frame");
            return std::unexpected(error);
        }
        const auto fingerprint = current_file_fingerprint();
        auto checksum_disposition = FrameChecksumDisposition::verified_now;
        auto event = [&]() -> core::Result<core::events::EventEnvelope> {
            if (!fingerprint)
                return read_indexed_event(location->second, true);

            std::ifstream input(path_, std::ios::binary);
            if (!input)
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Unable to open events.log for indexed event lookup"));
            const auto verified = verify_frame_checksum_once(input, *frame, *fingerprint);
            if (!verified)
                return std::unexpected(verified.error());
            checksum_disposition = *verified;
            return read_indexed_event(input, location->second, false);
        }();
        if (!event) {
            span.attribute("recode.error.code", core::diagnostic_code_name(event.error().code));
            span.fail(event.error(), "read_verified_event");
            return std::unexpected(event.error());
        }
        if (event->event_id != event_id) {
            const auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "The event-log identity index resolved to a different event",
                "Rebuild the disposable project projection from the verified event log.");
            span.fail(error, "validate_identity");
            return std::unexpected(error);
        }
        if (event->project != project) {
            span.result("not_found");
            return std::optional<core::events::EventEnvelope>{};
        }
        span.attribute("recode.event.sequence", static_cast<std::int64_t>(event->global_sequence));
        span.attribute("recode.event.payload_bytes", static_cast<std::int64_t>(event->payload_length));
        const bool checksum_cache_hit = checksum_disposition == FrameChecksumDisposition::cache_hit;
        const bool checksum_coalesced = checksum_disposition == FrameChecksumDisposition::coalesced;
        span.attribute("recode.event_store.read.frame_checksum_cache_hit", checksum_cache_hit);
        span.attribute("recode.event_store.read.frame_checksum_coalesced", checksum_coalesced);
        span.attribute("recode.event_store.read.frame_checksum_bytes",
                       checksum_cache_hit || checksum_coalesced ? 0 : static_cast<std::int64_t>(frame->payload_size));
        span.result("loaded_verified_event");
        return std::optional<core::events::EventEnvelope>{std::move(*event)};
    }

    /// Reads a bounded page of indexed events with one file handle and one telemetry span for the whole batch.
    /// @param project Project identity that scopes every selected frame.
    /// @param event_ids Stable event identities in the result order requested by the caller.
    /// @return Fully hydrated events in input order, or an argument, file, payload, or integrity diagnostic.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    read_events(const core::ProjectId& project, std::span<const core::EventId> event_ids) const override {
        telemetry::Span span{"event_store.read_events", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "event_store"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.event_store.read.event_count", static_cast<std::int64_t>(event_ids.size()));
        if (event_ids.size() > core::contracts::maximum_event_read_batch_event_count) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Selected event batch exceeds the supported bounded read size");
            span.fail(error, "validate_batch_size");
            return std::unexpected(error);
        }
        if (event_ids.empty()) {
            span.result("empty_batch");
            return std::vector<core::events::EventEnvelope>{};
        }

        const auto lock_wait_started = std::chrono::steady_clock::now();
        std::shared_lock lock(mutex_);
        span.attribute("recode.event_store.read.lock_wait_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - lock_wait_started)
                           .count());
        const auto fingerprint = current_file_fingerprint();
        auto function_cache_lookup = lookup_function_events(project, event_ids, fingerprint);
        const auto function_event_cache_hit_count = function_cache_lookup.hit_count;
        const auto function_event_cache_miss_count = function_cache_lookup.missing_event_ids.size();
        const auto& pending_event_ids = function_cache_lookup.missing_event_ids;
        if (pending_event_ids.empty()) {
            auto cached = merge_cached_function_events({}, std::move(function_cache_lookup));
            if (!cached) {
                span.fail(cached.error(), "merge_function_event_cache");
                return std::unexpected(cached.error());
            }
            std::uint64_t cached_payload_bytes{};
            for (const auto& event : *cached)
                cached_payload_bytes += static_cast<std::uint64_t>(event.payload_length);
            span.attribute("recode.event_store.read.function_cache_hit_count",
                           static_cast<std::int64_t>(function_event_cache_hit_count));
            span.attribute("recode.event_store.read.function_cache_miss_count", std::int64_t{});
            span.attribute("recode.event_store.read.disk_event_count", std::int64_t{});
            span.attribute("recode.event_store.read.payload_bytes", static_cast<std::int64_t>(cached_payload_bytes));
            span.result("loaded_from_function_event_cache");
            return std::move(*cached);
        }
        std::ifstream input(path_, std::ios::binary);
        if (!input) {
            const auto error = core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to open events.log for indexed event batch lookup");
            span.fail(error, "open_log");
            return std::unexpected(error);
        }

        // Projection pages commonly select many events from the same append frame. Verify that frame once while
        // still checking each event identity and project independently before exposing its decoded payload.
        std::unordered_set<std::uint64_t> verified_frames;
        verified_frames.reserve(pending_event_ids.size());
        std::size_t checksum_cache_hit_count{};
        std::uint64_t checksum_bytes{};
        std::vector<core::events::EventEnvelope> result;
        result.reserve(pending_event_ids.size());
        std::uint64_t hydrated_payload_bytes{};
        const auto projection_index = projection_index_.lock();
        if (projection_index && indexed_project_ && *indexed_project_ == project) {
            struct SequenceFrameGroup final {
                /// Physical frame selected for this bounded request group.
                FrameLocation frame;
                /// Requested result positions grouped by the sequence decoded from that frame.
                std::map<std::uint64_t, std::vector<std::size_t>> result_indices_by_sequence;
            };
            std::vector<std::optional<core::events::EventEnvelope>> loaded(pending_event_ids.size());
            std::vector<core::EventId> indexed_event_ids;
            std::vector<std::size_t> indexed_result_indices;
            indexed_event_ids.reserve(pending_event_ids.size());
            indexed_result_indices.reserve(pending_event_ids.size());
            for (std::size_t index{}; index < pending_event_ids.size(); ++index) {
                const auto location = event_id_index_.find(pending_event_ids[index].value());
                if (location == event_id_index_.end()) {
                    indexed_event_ids.push_back(pending_event_ids[index]);
                    indexed_result_indices.push_back(index);
                    continue;
                }
                const auto frame = find_frame(location->second.frame_offset);
                if (frame == frames_.end()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "An in-process event identity points to a missing event-log frame");
                    span.fail(error, "resolve_pending_event_frame");
                    return std::unexpected(error);
                }
                if (verified_frames.insert(frame->frame_offset).second) {
                    const bool cache_hit = fingerprint && is_frame_checksum_cached(frame->frame_offset, *fingerprint);
                    if (cache_hit) {
                        ++checksum_cache_hit_count;
                    } else {
                        if (const auto checked = verify_frame_checksum(input, *frame); !checked) {
                            span.fail(checked.error(), "verify_pending_event_frame");
                            return std::unexpected(checked.error());
                        }
                        checksum_bytes += frame->payload_size;
                        if (fingerprint)
                            cache_verified_frame(frame->frame_offset, *fingerprint);
                    }
                }
                auto event = read_indexed_event(input, location->second, false);
                if (!event) {
                    span.fail(event.error(), "decode_pending_event");
                    return std::unexpected(event.error());
                }
                if (event->event_id != pending_event_ids[index] || event->project != project) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "An in-process event identity resolved outside its authoritative scope");
                    span.fail(error, "validate_pending_event");
                    return std::unexpected(error);
                }
                hydrated_payload_bytes += static_cast<std::uint64_t>(event->payload_length);
                loaded[index] = std::move(*event);
            }
            if (!indexed_event_ids.empty()) {
                const auto sequences = projection_index->event_sequences(project, indexed_event_ids);
                if (!sequences) {
                    span.fail(sequences.error(), "resolve_sqlite_event_ids");
                    return std::unexpected(sequences.error());
                }
                std::map<std::uint64_t, SequenceFrameGroup> frame_groups;
                for (std::size_t index{}; index < indexed_event_ids.size(); ++index) {
                    if (index >= sequences->size() || !(*sequences)[index]) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "A selected projection event is missing from authoritative event history",
                            "Rebuild the disposable SQLite projection from the verified event log.");
                        span.fail(error, "resolve_sqlite_event_sequence");
                        return std::unexpected(error);
                    }
                    const auto sequence = (*sequences)[index]->value;
                    const auto frame = find_frame_for_sequence(sequence);
                    if (frame == frames_.end()) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "A SQLite event identity points outside indexed event-log frame ranges",
                            "Rebuild the disposable SQLite projection from the verified event log.");
                        span.fail(error, "resolve_sqlite_event_frame");
                        return std::unexpected(error);
                    }
                    auto [group, inserted] = frame_groups.try_emplace(frame->frame_offset);
                    if (inserted)
                        group->second.frame = *frame;
                    group->second.result_indices_by_sequence[sequence].push_back(indexed_result_indices[index]);
                }
                for (const auto& [frame_offset, group] : frame_groups) {
                    const auto& frame = group.frame;
                    if (verified_frames.insert(frame_offset).second) {
                        const bool cache_hit = fingerprint && is_frame_checksum_cached(frame_offset, *fingerprint);
                        if (cache_hit) {
                            ++checksum_cache_hit_count;
                        } else {
                            if (const auto checked = verify_frame_checksum(input, frame); !checked) {
                                span.fail(checked.error(), "verify_sqlite_event_frame");
                                return std::unexpected(checked.error());
                            }
                            checksum_bytes += frame.payload_size;
                            if (fingerprint)
                                cache_verified_frame(frame_offset, *fingerprint);
                        }
                    }
                    std::vector<SequenceIndexedEventRequest> requests;
                    requests.reserve(group.result_indices_by_sequence.size());
                    for (const auto& [sequence, targets] : group.result_indices_by_sequence)
                        requests.push_back(
                            SequenceIndexedEventRequest{pending_event_ids[targets.front()], core::Revision{sequence}});
                    const auto decoded = read_sequence_events_for_frame(input, frame, project, requests, false);
                    if (!decoded) {
                        span.fail(decoded.error(), "decode_sqlite_indexed_frame");
                        return std::unexpected(decoded.error());
                    }
                    if (decoded->size() != requests.size())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "The indexed frame reader did not return every selected event"));
                    std::size_t request_index{};
                    for (const auto& [sequence, targets] : group.result_indices_by_sequence) {
                        static_cast<void>(sequence);
                        const auto& event = (*decoded)[request_index++];
                        hydrated_payload_bytes += static_cast<std::uint64_t>(event.payload_length);
                        for (const auto target : targets)
                            loaded[target] = event;
                    }
                }
            }
            for (auto& event : loaded) {
                if (!event) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "A selected projection event could not be resolved from authoritative history");
                    span.fail(error, "validate_indexed_event_batch");
                    return std::unexpected(error);
                }
                result.push_back(std::move(*event));
            }
            span.attribute("recode.event_store.read.unique_frame_count", static_cast<std::int64_t>(verified_frames.size()));
            span.attribute("recode.event_store.read.frame_checksum_cache_hit_count",
                           static_cast<std::int64_t>(checksum_cache_hit_count));
            span.attribute("recode.event_store.read.frame_checksum_bytes", static_cast<std::int64_t>(checksum_bytes));
            span.attribute("recode.event_store.read.payload_bytes", static_cast<std::int64_t>(hydrated_payload_bytes));
            span.attribute("recode.event_store.read.function_cache_hit_count",
                           static_cast<std::int64_t>(function_event_cache_hit_count));
            span.attribute("recode.event_store.read.function_cache_miss_count",
                           static_cast<std::int64_t>(function_event_cache_miss_count));
            span.attribute("recode.event_store.read.disk_event_count",
                           static_cast<std::int64_t>(pending_event_ids.size()));
            cache_function_events(result, fingerprint);
            span.result("loaded_from_sqlite_index");
            if (function_event_cache_hit_count == 0U)
                return result;
            auto merged = merge_cached_function_events(std::move(result), std::move(function_cache_lookup));
            if (!merged) {
                span.fail(merged.error(), "merge_function_event_cache");
                return std::unexpected(merged.error());
            }
            return std::move(*merged);
        }
        for (const auto& event_id : pending_event_ids) {
            const auto location = event_id_index_.find(event_id.value());
            if (location == event_id_index_.end()) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A selected projection event is missing from authoritative event history",
                    "Rebuild the disposable SQLite projection from the verified event log.");
                span.fail(error, "resolve_event_identity");
                return std::unexpected(error);
            }
            const auto frame = std::ranges::lower_bound(frames_, location->second.frame_offset, std::ranges::less{},
                                                        &FrameLocation::frame_offset);
            if (frame == frames_.end() || frame->frame_offset != location->second.frame_offset) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "An event identity points to a missing event-log frame");
                span.fail(error, "resolve_event_frame");
                return std::unexpected(error);
            }
            if (verified_frames.insert(frame->frame_offset).second) {
                const bool cache_hit = fingerprint && is_frame_checksum_cached(frame->frame_offset, *fingerprint);
                if (cache_hit) {
                    ++checksum_cache_hit_count;
                } else {
                    if (const auto checked = verify_frame_checksum(input, *frame); !checked) {
                        span.fail(checked.error(), "verify_event_frame");
                        return std::unexpected(checked.error());
                    }
                    checksum_bytes += frame->payload_size;
                    if (fingerprint)
                        cache_verified_frame(frame->frame_offset, *fingerprint);
                }
            }
            auto event = read_indexed_event(input, location->second, false);
            if (!event) {
                span.fail(event.error(), "decode_selected_event");
                return std::unexpected(event.error());
            }
            if (event->event_id != event_id || event->project != project) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "An event identity selected by the projection index resolved outside its authoritative scope",
                    "Rebuild the disposable SQLite projection from the verified event log.");
                span.fail(error, "validate_event_scope");
                return std::unexpected(error);
            }
            hydrated_payload_bytes += static_cast<std::uint64_t>(event->payload_length);
            result.push_back(std::move(*event));
        }
        span.attribute("recode.event_store.read.unique_frame_count", static_cast<std::int64_t>(verified_frames.size()));
        span.attribute("recode.event_store.read.frame_checksum_cache_hit_count",
                       static_cast<std::int64_t>(checksum_cache_hit_count));
        span.attribute("recode.event_store.read.frame_checksum_bytes",
                       static_cast<std::int64_t>(checksum_bytes));
        span.attribute("recode.event_store.read.payload_bytes", static_cast<std::int64_t>(hydrated_payload_bytes));
        span.attribute("recode.event_store.read.function_cache_hit_count",
                       static_cast<std::int64_t>(function_event_cache_hit_count));
        span.attribute("recode.event_store.read.function_cache_miss_count",
                       static_cast<std::int64_t>(function_event_cache_miss_count));
        span.attribute("recode.event_store.read.disk_event_count",
                       static_cast<std::int64_t>(pending_event_ids.size()));
        cache_function_events(result, fingerprint);
        span.result("loaded_verified_batch");
        if (function_event_cache_hit_count == 0U)
            return result;
        auto merged = merge_cached_function_events(std::move(result), std::move(function_cache_lookup));
        if (!merged) {
            span.fail(merged.error(), "merge_function_event_cache");
            return std::unexpected(merged.error());
        }
        return std::move(*merged);
    }

    /// Visits an ordered history suffix using bounded, hydrated batches from the compact local frame index.
    /// @param project Project identity that scopes this operation.
    /// @param from Inclusive global sequence from which to begin traversal.
    /// @param maximum_batch_events Upper bound for each consumer span; the store enforces a safe maximum.
    /// @param visitor Consumer that runs synchronously while the event-log read lock and batch storage remain valid.
    /// @return Success after all matching envelopes are consumed, or the first file, integrity, payload, or visitor error.
    [[nodiscard]] core::Result<void> for_each_batch(const core::ProjectId& project, core::Revision from,
                                                    std::size_t maximum_batch_events,
                                                    const core::contracts::EventBatchVisitor& visitor) const override {
        const core::contracts::EventPositionedBatchVisitor positioned_visitor =
            [&visitor](std::span<const core::events::EventEnvelope> batch,
                       const core::contracts::EventHistoryPosition&) { return visitor(batch); };
        return for_each_batch_with_position(project, from, maximum_batch_events, positioned_visitor);
    }

    /// Visits an ordered history suffix with the exact chained log position attached to each bounded batch.
    /// @param project Project identity that scopes this operation.
    /// @param from Inclusive global sequence from which to begin traversal.
    /// @param maximum_batch_events Upper bound for each consumer span; the store enforces a safe maximum.
    /// @param visitor Consumer that runs synchronously while the event-log read lock and batch storage remain valid.
    /// @return Success after all matching envelopes are consumed, or the first file, integrity, payload, or visitor error.
    [[nodiscard]] core::Result<void>
    for_each_batch_with_position(const core::ProjectId& project, core::Revision from,
                                 std::size_t maximum_batch_events,
                                 const core::contracts::EventPositionedBatchVisitor& visitor) const override {
        telemetry::Span span{"event_store.visit_batches", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "event_store"};
        span.attribute("recode.project.id", project.value());
        span.attribute("recode.event_store.read.from_sequence", static_cast<std::int64_t>(from.value));
        if (maximum_batch_events == 0U || maximum_batch_events > core::contracts::maximum_event_batch_event_count ||
            !visitor) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A bounded event-history visit requires a callback and a supported positive batch size",
                "Choose a batch size from 1 through the event-store limit and provide a visitor.");
            span.fail(error, "validate_visit_options");
            return std::unexpected(error);
        }
        // The index and committed frame files are immutable while this shared guard is held. Each traversal owns its
        // stream and bounded batch buffer, so history readers can proceed together while append/recovery stay exclusive.
        std::shared_lock lock(mutex_);
        if (projection_header_indexed_) {
            const auto head = last_revision_by_project_.find(project.value());
            if (head == last_revision_by_project_.end() || from.value > head->second) {
                span.result("empty_suffix");
                return {};
            }
        }
        std::ifstream input(path_, std::ios::binary);
        if (!input) {
            const auto error = core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to open events.log for history traversal");
            span.fail(error, "open_log");
            return std::unexpected(error);
        }
        std::vector<core::events::EventEnvelope> batch;
        batch.reserve(maximum_batch_events);
        std::size_t frames_inspected{};
        std::size_t event_count{};
        std::uint64_t payload_bytes{};
        std::uint64_t batch_memory_bytes{};
        const auto first_frame = std::lower_bound(
            frames_.begin(), frames_.end(), from.value,
            [](const FrameLocation& frame, std::uint64_t sequence) { return frame.last_sequence < sequence; });
        const auto traversal_start = projection_header_indexed_ ? frames_.begin() : first_frame;
        auto rolling_prefix_identity = projection_header_indexed_
                                          ? empty_prefix_identity()
                                          : (first_frame == frames_.begin()
                                                 ? empty_prefix_identity()
                                                 : std::prev(first_frame)->history_prefix_identity);
        std::optional<core::contracts::EventHistoryPosition> batch_position;
        const auto flush_batch = [&]() -> core::Result<void> {
            if (batch.empty())
                return {};
            if (!batch_position)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A positioned event-history batch has no verified final event boundary"));
            if (const auto delivered = visitor(batch, *batch_position); !delivered)
                return std::unexpected(delivered.error());
            batch.clear();
            batch_position.reset();
            batch_memory_bytes = 0U;
            return {};
        };
        for (auto frame = traversal_start; frame != frames_.end(); ++frame) {
            ++frames_inspected;
            if (const auto checksum = verify_frame_checksum(input, *frame); !checksum) {
                span.fail(checksum.error(), "verify_frame_checksum");
                return std::unexpected(checksum.error());
            }
            const auto consume = [&](core::events::EventEnvelope event, const EventLocation& location)
                -> core::Result<void> {
                // The prefix covers every project in the globally ordered log, so unrelated events still advance it.
                rolling_prefix_identity = extend_prefix_identity(rolling_prefix_identity, event);
                if (event.global_sequence < from.value || event.project != project)
                    return {};
                if (const auto hydrated = hydrate_retained_payload(event); !hydrated)
                    return std::unexpected(hydrated.error());
                const auto event_memory_bytes = estimate_event_memory_bytes(event, location);
                if (!batch.empty() &&
                    (batch_memory_bytes >= core::contracts::target_event_chunk_input_bytes ||
                     event_memory_bytes > core::contracts::target_event_chunk_input_bytes - batch_memory_bytes)) {
                    if (const auto delivered = flush_batch(); !delivered)
                        return std::unexpected(delivered.error());
                }
                batch_memory_bytes += event_memory_bytes;
                payload_bytes += event.payload.size();
                batch.push_back(std::move(event));
                const auto& final_event = batch.back();
                batch_position = core::contracts::EventHistoryPosition{
                    project, core::Revision{final_event.global_sequence}, final_event.event_id,
                    rolling_prefix_identity};
                ++event_count;
                // One event can exceed the target byte budget; deliver it alone so the next decode stays bounded.
                if (batch.size() == maximum_batch_events ||
                    batch_memory_bytes >= core::contracts::target_event_chunk_input_bytes)
                    return flush_batch();
                return {};
            };
            if (const auto decoded = decode_frame_events(input, *frame, consume); !decoded) {
                span.fail(decoded.error(), "decode_frame");
                return std::unexpected(decoded.error());
            }
        }
        if (const auto delivered = flush_batch(); !delivered) {
            span.fail(delivered.error(), "visit_callback");
            return std::unexpected(delivered.error());
        }
        span.attribute("recode.event_store.read.frames_inspected", static_cast<std::int64_t>(frames_inspected));
        span.attribute("recode.event_store.read.event_count", static_cast<std::int64_t>(event_count));
        span.attribute("recode.event_store.read.payload_bytes_hydrated", static_cast<std::int64_t>(payload_bytes));
        span.result("visited");
        return {};
    }

    /// Returns the last event sequence for a project.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] core::Result<core::Revision> last_revision(const core::ProjectId& project) const override {
        std::shared_lock lock(mutex_);
        const auto revision = last_revision_by_project_.find(project.value());
        return core::Revision{revision == last_revision_by_project_.end() ? 0U : revision->second};
    }

    /// Returns the verified event-log identity at one committed project boundary.
    /// @param project Project identity whose history prefix is selected.
    /// @param revision Exact global sequence requested by a durable projection checkpoint.
    /// @return The empty prefix at revision zero, an exact committed event prefix, no value for an absent project
    /// sequence, or an integrity/I/O diagnostic.
    [[nodiscard]] core::Result<std::optional<core::contracts::EventHistoryPosition>>
    history_position(const core::ProjectId& project, core::Revision revision) const override {
        std::shared_lock lock(mutex_);
        if (revision.value == 0U)
            return core::contracts::EventHistoryPosition{project, revision, std::nullopt, empty_prefix_identity()};
        if (projection_history_head_ && projection_history_head_->project == project &&
            projection_history_head_->revision == revision)
            return projection_history_head_;
        const auto frame = std::ranges::lower_bound(frames_, revision.value, std::ranges::less{},
                                                    &FrameLocation::last_sequence);
        if (frame == frames_.end() || frame->first_sequence > revision.value)
            return std::optional<core::contracts::EventHistoryPosition>{};
        if (projection_header_indexed_) {
            std::ifstream indexed_input(path_, std::ios::binary);
            if (!indexed_input)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::io_failure, "Unable to open events.log to verify a historical prefix"));
            auto prefix_identity = empty_prefix_identity();
            std::optional<core::contracts::EventHistoryPosition> position;
            for (const auto& candidate : frames_) {
                if (candidate.first_sequence > revision.value)
                    break;
                if (const auto verified = verify_frame_checksum(indexed_input, candidate); !verified)
                    return std::unexpected(verified.error());
                const auto consume = [&](core::events::EventEnvelope event,
                                         const EventLocation&) -> core::Result<void> {
                    if (event.global_sequence > revision.value)
                        return {};
                    prefix_identity = extend_prefix_identity(prefix_identity, event);
                    if (event.global_sequence == revision.value && event.project == project)
                        position = core::contracts::EventHistoryPosition{
                            project, revision, event.event_id, prefix_identity};
                    return {};
                };
                if (const auto decoded = decode_frame_events(indexed_input, candidate, consume); !decoded)
                    return std::unexpected(decoded.error());
                if (candidate.last_sequence >= revision.value)
                    break;
            }
            return position;
        }
        if (frame->last_sequence == revision.value && frame->last_project_id == project.value() &&
            !frame->last_event_id.empty() && !frame->history_prefix_identity.empty())
            return core::contracts::EventHistoryPosition{
                project, revision, core::EventId{frame->last_event_id}, frame->history_prefix_identity};

        std::ifstream input(path_, std::ios::binary);
        if (!input)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to open events.log to verify an exact history prefix"));
        if (const auto verified = verify_frame_checksum(input, *frame); !verified)
            return std::unexpected(verified.error());
        const auto frame_index = static_cast<std::size_t>(std::distance(frames_.begin(), frame));
        auto prefix_identity = projection_header_indexed_
                                   ? empty_prefix_identity()
                                   : (frame_index == 0U ? empty_prefix_identity()
                                                        : frames_[frame_index - 1U].history_prefix_identity);
        std::optional<core::contracts::EventHistoryPosition> position;
        const auto consume = [&](core::events::EventEnvelope event, const EventLocation&) -> core::Result<void> {
            if (event.global_sequence > revision.value)
                return {};
            prefix_identity = extend_prefix_identity(prefix_identity, event);
            if (event.global_sequence == revision.value && event.project == project) {
                position = core::contracts::EventHistoryPosition{
                    project, revision, event.event_id, prefix_identity};
            }
            return {};
        };
        if (const auto decoded = decode_frame_events(input, *frame, consume); !decoded)
            return std::unexpected(decoded.error());
        return position;
    }

    /// Flushes the physical log after validating that it can be opened.
    [[nodiscard]] core::Result<void> flush() override {
        telemetry::Span span{"event_store.flush", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "event_store"};
        std::unique_lock lock(mutex_);
        std::ofstream output(path_, std::ios::binary | std::ios::app);
        if (!output) {
            const auto error = core::Error::make(core::DiagnosticCode::io_failure, "Unable to flush events.log");
            span.attribute("recode.event_store.flush.stage", "open");
            span.fail(error.message);
            return std::unexpected(error);
        }
        output.flush();
        if (!output) {
            const auto error = core::Error::make(core::DiagnosticCode::io_failure, "Unable to flush events.log");
            span.attribute("recode.event_store.flush.stage", "stream_flush");
            span.fail(error.message);
            return std::unexpected(error);
        }
        span.attribute("recode.event_store.flush.durability", "stream_flush_only");
        span.result("stream_flushed");
        return {};
    }

    /// Marks the store closed; later appends fail through the normal error result.
    void close() noexcept override {
        std::unique_lock lock(mutex_);
        if (closed_)
            return;
        closed_ = true;
    }

    /// Returns the physical event-log path.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Locates one encoded event inside its authoritative physical frame without retaining its decoded envelope.
    struct EventLocation final {
        /// Byte offset where the containing frame header begins in the current local event-log file.
        std::uint64_t frame_offset{};
        /// Byte offset of the encoded event within the physical log file.
        std::uint64_t payload_offset{};
        /// Encoded event byte count, capped before any duplicate lookup allocation.
        std::uint64_t encoded_size{};
    };

    /// Retains the encoded event offset and size for one member of an immutable event-log frame.
    struct FrameMemberOffset final {
        /// Byte offset of the encoded event payload in events.log.
        std::uint64_t payload_offset{};
        /// Encoded envelope size, excluding the frame member-length prefix.
        std::uint64_t encoded_size{};
    };

    /// LRU entry for lazily indexed event members within one physical frame.
    struct FrameMemberOffsetIndex final {
        /// Frame identity used to retrieve the bounded offset vector.
        std::uint64_t frame_offset{};
        /// Encoded frame size guards accidental reuse against a changed file at the same offset.
        std::uint64_t payload_size{};
        /// Frame checksum and schema guard cache identity if a same-size external rewrite occurs.
        std::uint32_t checksum{};
        std::uint32_t version{};
        /// Frame event count guards accidental reuse against a changed frame header.
        std::size_t event_count{};
        /// Direct offsets for the scanned sequence prefix, retained within a fixed per-store byte budget.
        std::vector<FrameMemberOffset> members;
        /// Absolute byte offset of the next member-length prefix after this cached prefix.
        std::uint64_t next_member_prefix_offset{};
        /// Remaining frame-member bytes after this cached prefix.
        std::uint64_t remaining_payload_bytes{};
    };

    /// Bounded decoded-event cache entry for immutable function snapshots reused by decompiler lookups.
    struct FunctionEventCacheSlot final {
        /// Fully verified function event envelope, keyed by its immutable event identity.
        core::events::EventEnvelope event;
        /// Estimated retained bytes including the envelope and cache container overhead.
        std::size_t bytes{};
        /// Position in the function-event LRU list.
        std::list<std::string>::iterator lru_position;
    };

    /// Separates a bounded request into cached immutable snapshots and the event identities still requiring I/O.
    struct FunctionEventCacheLookup final {
        /// Result positions already satisfied by the function-event LRU.
        std::vector<std::optional<core::events::EventEnvelope>> cached_events;
        /// Event IDs that still need the verified authoritative read path.
        std::vector<core::EventId> missing_event_ids;
        /// Original result positions corresponding to missing_event_ids.
        std::vector<std::size_t> missing_result_indices;
        /// Number of event IDs satisfied from memory.
        std::size_t hit_count{};
    };

    /// One direct lookup result and the bounded-index work that produced it.
    struct FrameMemberOffsetLookup final {
        /// Exact physical event location selected by frame and member ordinal.
        EventLocation location;
        /// True when a previously indexed frame supplied the location.
        bool cache_hit{};
        /// Number of frame members indexed on this lookup; zero on a cache hit.
        std::size_t indexed_member_count{};
        /// Current retained offset bytes after this lookup.
        std::size_t cache_bytes{};
        /// Number of frame indexes currently retained.
        std::size_t cache_frame_count{};
    };

    /// Captures the compact local index needed to skip earlier physical frames during sequential history reads.
    struct FrameLocation final {
        /// Byte offset where this frame header begins in the local event-log file.
        std::uint64_t frame_offset{};
        /// Byte offset of the frame payload after its fixed-size header.
        std::uint64_t payload_offset{};
        /// Number of payload bytes protected by the frame checksum.
        std::uint64_t payload_size{};
        /// Physical frame schema recorded in the active event-log header.
        std::uint32_t version{};
        /// Checksum stored in the fixed frame header and verified before decoding any member.
        std::uint32_t checksum{};
        /// First global event sequence carried by this physical frame.
        std::uint64_t first_sequence{};
        /// Last global event sequence carried by this physical frame.
        std::uint64_t last_sequence{};
        /// Number of logical events decoded from this frame.
        std::size_t event_count{};
        /// Project identity carried by every event in this physical commit frame.
        std::string last_project_id;
        /// Stable identity of the last event carried by this frame.
        std::string last_event_id;
        /// SHA-256 history prefix after the final event in this frame.
        std::string history_prefix_identity;
    };

    /// Stable filesystem metadata used to invalidate the bounded cache when the append-only log changes externally.
    struct EventFileFingerprint final {
        /// Physical log byte length; ordinary appends must invalidate the prior fingerprint.
        std::uintmax_t size{};
        /// Filesystem modification time; same-size external edits must invalidate verified frame checksums.
        std::filesystem::file_time_type last_modified{};

        friend bool operator==(const EventFileFingerprint&, const EventFileFingerprint&) = default;
    };

    /// Shares one cold checksum verification among concurrent readers of the same immutable frame.
    struct FrameChecksumFlight final {
        /// Log version this verification belongs to; stale waiters cannot reuse a newer file's result.
        EventFileFingerprint fingerprint;
        /// Waiters sleep here while the first reader verifies the frame outside the cache lock.
        std::condition_variable ready;
        /// Set after success or failure has been published to every waiter.
        bool completed{};
        /// Verification diagnostic shared with waiters when the frame is corrupt or unreadable.
        std::optional<core::Error> error;
    };

    /// Distinguishes retained verification from a result shared with an in-flight reader.
    enum class FrameChecksumDisposition : std::uint8_t { verified_now, cache_hit, coalesced };

    /// Maps a hash bucket to event-file locations; full project/key strings remain the equality authority.
    using IdempotencyIndex = std::unordered_multimap<std::size_t, EventLocation>;
    /// Maps stable committed identities to current local offsets, rebuilt from the log after reopen or merge.
    using EventIdIndex = std::unordered_map<std::string, EventLocation>;
    /// Tracks event ordinals while one bounded caller batch is being classified.
    using StagedIdempotencyIndex = std::unordered_multimap<std::size_t, std::size_t>;
    /// Holds only the indexed key matches requested by the current bounded append batch.
    using ProjectionIdempotencyCandidates =
        std::unordered_map<std::string, core::contracts::EventIdempotencyMatch>;

    /// Returns the indexed frame that contains one selected event offset.
    /// @param frame_offset Exact byte offset stored in the identity index.
    /// @return Matching frame or frames_.end() if the index is stale.
    [[nodiscard]] std::vector<FrameLocation>::const_iterator find_frame(std::uint64_t frame_offset) const {
        const auto frame = std::ranges::lower_bound(frames_, frame_offset, std::ranges::less{},
                                                    &FrameLocation::frame_offset);
        return frame != frames_.end() && frame->frame_offset == frame_offset ? frame : frames_.end();
    }

    /// Locates the physical frame containing a global event sequence in the compact ordered frame index.
    /// @param sequence Global event sequence selected by SQLite's event-history index.
    /// @return Matching frame iterator, or frames_.end() when the sequence is outside indexed history.
    [[nodiscard]] std::vector<FrameLocation>::const_iterator find_frame_for_sequence(std::uint64_t sequence) const {
        const auto frame = std::ranges::lower_bound(frames_, sequence, std::ranges::less{},
                                                    &FrameLocation::last_sequence);
        return frame != frames_.end() && frame->first_sequence <= sequence ? frame : frames_.end();
    }

    /// Reads the small file metadata tuple needed to scope cached frame checksums to the current log contents.
    /// @return Current log size and modification time, or no value when metadata lookup fails (callers then verify).
    [[nodiscard]] std::optional<EventFileFingerprint> current_file_fingerprint() const noexcept {
        std::error_code error;
        const auto size = std::filesystem::file_size(path_, error);
        if (error)
            return std::nullopt;
        const auto modified = std::filesystem::last_write_time(path_, error);
        if (error)
            return std::nullopt;
        return EventFileFingerprint{size, modified};
    }

    /// Checks whether an immutable frame was verified for the same physical log fingerprint.
    /// @param frame_offset Verified frame's byte offset.
    /// @param fingerprint Current log metadata captured by the caller.
    /// @return True when a bounded cached verification applies to these exact log metadata.
    [[nodiscard]] bool is_frame_checksum_cached(std::uint64_t frame_offset,
                                                const EventFileFingerprint& fingerprint) const {
        std::lock_guard lock{frame_checksum_cache_mutex_};
        synchronize_frame_checksum_cache_locked(fingerprint);
        if (all_indexed_frames_checksum_verified_ && find_frame(frame_offset) != frames_.end())
            return true;
        return verified_frame_offsets_.contains(frame_offset);
    }

    /// Verifies one frame once when concurrent point reads miss the bounded checksum cache together.
    /// @param input Open event-log stream owned by the requesting reader.
    /// @param frame Immutable frame metadata selected from the recovered index.
    /// @param fingerprint Filesystem identity captured before this read.
    /// @return Whether verification was performed here, reused from cache, or shared with another reader.
    [[nodiscard]] core::Result<FrameChecksumDisposition>
    verify_frame_checksum_once(std::ifstream& input, const FrameLocation& frame,
                               const EventFileFingerprint& fingerprint) const {
        std::shared_ptr<FrameChecksumFlight> flight;
        bool verification_owner{};
        {
            std::unique_lock lock{frame_checksum_cache_mutex_};
            synchronize_frame_checksum_cache_locked(fingerprint);
            if (all_indexed_frames_checksum_verified_ && find_frame(frame.frame_offset) != frames_.end())
                return FrameChecksumDisposition::cache_hit;
            if (verified_frame_offsets_.contains(frame.frame_offset))
                return FrameChecksumDisposition::cache_hit;

            const auto existing = frame_checksum_flights_.find(frame.frame_offset);
            if (existing != frame_checksum_flights_.end() && existing->second->fingerprint == fingerprint) {
                flight = existing->second;
            } else {
                flight = std::make_shared<FrameChecksumFlight>();
                flight->fingerprint = fingerprint;
                frame_checksum_flights_.insert_or_assign(frame.frame_offset, flight);
                verification_owner = true;
            }
            if (!verification_owner) {
                flight->ready.wait(lock, [&flight] { return flight->completed; });
                if (flight->error)
                    return std::unexpected(*flight->error);
                return FrameChecksumDisposition::coalesced;
            }
        }

        const auto verified = verify_frame_checksum(input, frame);
        {
            std::lock_guard lock{frame_checksum_cache_mutex_};
            if (verified) {
                // A file change during the unlocked read must not repopulate a cache for a stale fingerprint.
                if (frame_checksum_cache_fingerprint_ && *frame_checksum_cache_fingerprint_ == fingerprint)
                    cache_verified_frame_locked(frame.frame_offset);
            } else {
                flight->error = verified.error();
            }
            flight->completed = true;
            const auto active = frame_checksum_flights_.find(frame.frame_offset);
            if (active != frame_checksum_flights_.end() && active->second == flight)
                frame_checksum_flights_.erase(active);
        }
        flight->ready.notify_all();
        if (!verified)
            return std::unexpected(verified.error());
        return FrameChecksumDisposition::verified_now;
    }

    /// Retains a successful frame verification in a fixed-size FIFO cache.
    /// @param frame_offset Verified frame's byte offset.
    /// @param fingerprint Current log metadata captured by the caller.
    void cache_verified_frame(std::uint64_t frame_offset, const EventFileFingerprint& fingerprint) const {
        std::lock_guard lock{frame_checksum_cache_mutex_};
        synchronize_frame_checksum_cache_locked(fingerprint);
        cache_verified_frame_locked(frame_offset);
    }

    /// Inserts one already-verified frame while the caller holds the cache mutex.
    /// @param frame_offset Verified frame's byte offset.
    void cache_verified_frame_locked(std::uint64_t frame_offset) const {
        if (verified_frame_offsets_.contains(frame_offset))
            return;
        while (verified_frame_offsets_.size() >= verified_frame_cache_capacity_) {
            verified_frame_offsets_.erase(verified_frame_fifo_.front());
            verified_frame_fifo_.pop_front();
        }
        verified_frame_offsets_.insert(frame_offset);
        verified_frame_fifo_.push_back(frame_offset);
    }

    /// Splits a small prototype-sized event batch into cached snapshots and IDs requiring disk reads.
    /// @param project Project that must match every cached envelope.
    /// @param event_ids Event identities in requested result order.
    /// @param fingerprint Current log fingerprint, or empty when filesystem metadata is unavailable.
    /// @return Cached result slots and the compact list of event IDs that still require authoritative reads.
    [[nodiscard]] FunctionEventCacheLookup
    lookup_function_events(const core::ProjectId& project, std::span<const core::EventId> event_ids,
                           const std::optional<EventFileFingerprint>& fingerprint) const {
        FunctionEventCacheLookup lookup;
        lookup.missing_event_ids.reserve(event_ids.size());
        lookup.missing_result_indices.reserve(event_ids.size());
        if (!fingerprint || event_ids.size() > maximum_cached_function_event_batch_size_) {
            for (std::size_t index{}; index < event_ids.size(); ++index) {
                lookup.missing_event_ids.push_back(event_ids[index]);
                lookup.missing_result_indices.push_back(index);
            }
            return lookup;
        }

        lookup.cached_events.resize(event_ids.size());
        std::lock_guard lock{function_event_cache_mutex_};
        synchronize_function_event_cache_locked(*fingerprint);
        for (std::size_t index{}; index < event_ids.size(); ++index) {
            const auto found = function_event_cache_.find(event_ids[index].value());
            if (found == function_event_cache_.end() || found->second.event.project != project) {
                lookup.missing_event_ids.push_back(event_ids[index]);
                lookup.missing_result_indices.push_back(index);
                continue;
            }
            function_event_cache_lru_.splice(function_event_cache_lru_.begin(), function_event_cache_lru_,
                                             found->second.lru_position);
            found->second.lru_position = function_event_cache_lru_.begin();
            lookup.cached_events[index] = found->second.event;
            ++lookup.hit_count;
        }
        return lookup;
    }

    /// Restores original request ordering after only cache misses have been read from the event log.
    /// @param loaded_events Verified uncached event envelopes in disk-read order.
    /// @param lookup Cache slots and corresponding original result positions.
    /// @return Complete ordered event batch, or an internal consistency diagnostic.
    [[nodiscard]] static core::Result<std::vector<core::events::EventEnvelope>> merge_cached_function_events(
        std::vector<core::events::EventEnvelope> loaded_events, FunctionEventCacheLookup lookup) {
        if (loaded_events.size() != lookup.missing_result_indices.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Function-event cache miss positions do not match the verified event batch"));
        for (std::size_t index{}; index < loaded_events.size(); ++index) {
            const auto result_index = lookup.missing_result_indices[index];
            if (result_index >= lookup.cached_events.size() || lookup.cached_events[result_index])
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Function-event cache result positions are duplicated or outside the bounded request"));
            lookup.cached_events[result_index] = std::move(loaded_events[index]);
        }
        std::vector<core::events::EventEnvelope> merged;
        merged.reserve(lookup.cached_events.size());
        for (auto& event : lookup.cached_events) {
            if (!event)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Function-event cache merge left an unresolved result position"));
            merged.push_back(std::move(*event));
        }
        return merged;
    }

    /// Retains only verified function snapshots in the bounded event-ID LRU.
    /// @param events Successfully loaded envelopes from the authoritative append-only event log.
    /// @param fingerprint Fingerprint of the log while the caller holds its shared read lock.
    void cache_function_events(std::span<const core::events::EventEnvelope> events,
                               const std::optional<EventFileFingerprint>& fingerprint) const {
        if (!fingerprint || events.size() > maximum_cached_function_event_batch_size_)
            return;
        std::lock_guard lock{function_event_cache_mutex_};
        synchronize_function_event_cache_locked(*fingerprint);
        for (const auto& event : events) {
            if (event.aggregate_kind != "function" || event.event_type != "FunctionStateChanged")
                continue;
            const std::string& key = event.event_id.value();
            const auto bytes = function_event_cache_weight(event);
            if (key.empty() || bytes > maximum_function_event_cache_entry_bytes_ ||
                bytes > maximum_function_event_cache_bytes_)
                continue;
            if (const auto found = function_event_cache_.find(key); found != function_event_cache_.end()) {
                function_event_cache_lru_.splice(function_event_cache_lru_.begin(), function_event_cache_lru_,
                                                 found->second.lru_position);
                found->second.lru_position = function_event_cache_lru_.begin();
                continue;
            }
            while (!function_event_cache_lru_.empty() &&
                   (function_event_cache_.size() >= maximum_function_event_cache_entries_ ||
                    function_event_cache_bytes_ > maximum_function_event_cache_bytes_ - bytes)) {
                const auto& evicted_key = function_event_cache_lru_.back();
                if (const auto evicted = function_event_cache_.find(evicted_key);
                    evicted != function_event_cache_.end()) {
                    function_event_cache_bytes_ -= evicted->second.bytes;
                    function_event_cache_.erase(evicted);
                }
                function_event_cache_lru_.pop_back();
            }
            function_event_cache_lru_.push_front(key);
            function_event_cache_.emplace(
                key, FunctionEventCacheSlot{event, bytes, function_event_cache_lru_.begin()});
            function_event_cache_bytes_ += bytes;
        }
    }

    /// Estimates retained bytes, including dynamic event fields and per-entry cache-container overhead.
    /// @param event Function snapshot envelope retained by the LRU.
    /// @return Conservative bounded cache weight for this immutable envelope.
    [[nodiscard]] static std::size_t function_event_cache_weight(const core::events::EventEnvelope& event) noexcept {
        std::size_t bytes = sizeof(FunctionEventCacheSlot) + 256U;
        const auto add = [&bytes](const std::string& value) {
            if (value.capacity() <= std::numeric_limits<std::size_t>::max() - bytes)
                bytes += value.capacity();
            else
                bytes = std::numeric_limits<std::size_t>::max();
        };
        add(event.event_id.value());
        add(event.project.value());
        add(event.aggregate_kind);
        add(event.aggregate_id);
        add(event.event_type);
        add(event.correlation.value());
        if (event.causation)
            add(event.causation->value());
        add(event.source_service);
        add(event.idempotency_key);
        add(event.payload);
        if (event.payload_reference)
            add(event.payload_reference->sha256);
        return bytes;
    }

    /// Clears retained function events when the physical event-log fingerprint changes unexpectedly.
    /// @param fingerprint Current event-log metadata.
    void synchronize_function_event_cache_locked(const EventFileFingerprint& fingerprint) const {
        if (function_event_cache_fingerprint_ && *function_event_cache_fingerprint_ == fingerprint)
            return;
        function_event_cache_.clear();
        function_event_cache_lru_.clear();
        function_event_cache_bytes_ = 0U;
        function_event_cache_fingerprint_ = fingerprint;
    }

    /// Advances the cache fingerprint across an append performed by this store without discarding immutable frames.
    /// @param before Fingerprint observed before this instance appended the new frame.
    /// @param expected_size Exact resulting file length calculated from the committed frame header and payload.
    /// @return Whether at least one cached verification was preserved for the completed append.
    [[nodiscard]] bool preserve_frame_checksum_cache_after_append(const EventFileFingerprint& before,
                                                                   std::uint64_t expected_size) const {
        {
            std::lock_guard lock{frame_checksum_cache_mutex_};
            if (!frame_checksum_cache_fingerprint_ || *frame_checksum_cache_fingerprint_ != before ||
                (verified_frame_offsets_.empty() && !all_indexed_frames_checksum_verified_))
                return false;
        }
        const auto after = current_file_fingerprint();
        if (!after || after->size != expected_size)
            return false;
        std::lock_guard lock{frame_checksum_cache_mutex_};
        if (!frame_checksum_cache_fingerprint_ || *frame_checksum_cache_fingerprint_ != before)
            return false;
        // This object's exclusive writer lock guarantees the only known content change was an append. All old
        // frames remain byte-identical, and the appended frame was checksummed before its successful flush.
        frame_checksum_cache_fingerprint_ = *after;
        return true;
    }

    /// Advances the decoded function-event cache fingerprint across an append-only write.
    /// @param before Fingerprint observed before this instance committed its new frame.
    /// @param expected_size Exact resulting file length calculated from the committed frame header and payload.
    /// @return Whether at least one cached function snapshot was preserved.
    [[nodiscard]] bool preserve_function_event_cache_after_append(const EventFileFingerprint& before,
                                                                  std::uint64_t expected_size) const {
        {
            std::lock_guard lock{function_event_cache_mutex_};
            if (!function_event_cache_fingerprint_ || *function_event_cache_fingerprint_ != before ||
                function_event_cache_.empty())
                return false;
        }
        const auto after = current_file_fingerprint();
        if (!after || after->size != expected_size)
            return false;
        std::lock_guard lock{function_event_cache_mutex_};
        if (!function_event_cache_fingerprint_ || *function_event_cache_fingerprint_ != before ||
            function_event_cache_.empty())
            return false;
        // Existing function events are immutable; only the appended tail changed the file fingerprint.
        function_event_cache_fingerprint_ = *after;
        return true;
    }

    /// Invalidates all cached frame checksums when the underlying log's size or modification time changes.
    /// @param fingerprint Current filesystem metadata.
    void synchronize_frame_checksum_cache_locked(const EventFileFingerprint& fingerprint) const {
        if (frame_checksum_cache_fingerprint_ && *frame_checksum_cache_fingerprint_ == fingerprint)
            return;
        verified_frame_offsets_.clear();
        verified_frame_fifo_.clear();
        all_indexed_frames_checksum_verified_ = false;
        {
            std::scoped_lock offset_cache_lock{frame_member_offset_cache_mutex_};
            frame_member_offset_cache_.clear();
            frame_member_offset_cache_bytes_ = 0U;
        }
        frame_checksum_cache_fingerprint_ = fingerprint;
    }

    /// Returns a domain-separated identity for an empty event history.
    /// @return Stable SHA-256 prefix identity used before the first committed event.
    [[nodiscard]] static std::string empty_prefix_identity() {
        return core::sha256_digest_hex("recode-event-history-prefix-v1:empty");
    }

    /// Extends a canonical event-history prefix while keeping payload bytes out of the fingerprint material.
    /// @param previous Verified prefix identity immediately before the committed event.
    /// @param event Event envelope with inline bytes or a content-addressed retained-payload reference.
    /// @return SHA-256 identity for the prefix that includes this event and its exact canonical payload.
    [[nodiscard]] static std::string extend_prefix_identity(
        std::string_view previous, const core::events::EventEnvelope& event) {
        std::string material;
        material.reserve(previous.size() + event.project.value().size() + event.event_id.value().size() +
                         event.aggregate_kind.size() + event.aggregate_id.size() + event.event_type.size() +
                         event.correlation.value().size() + event.source_service.size() +
                         event.idempotency_key.size() + 192U);
        const auto append_field = [&material](std::string_view field) {
            material.append(std::to_string(field.size()));
            material.push_back(':');
            material.append(field);
            material.push_back('|');
        };
        append_field("recode-event-history-prefix-v1");
        append_field(previous);
        append_field(event.project.value());
        append_field(event.event_id.value());
        append_field(std::to_string(event.global_sequence));
        append_field(std::to_string(event.created_at));
        append_field(event.aggregate_kind);
        append_field(event.aggregate_id);
        append_field(event.event_type);
        append_field(std::to_string(event.schema_version));
        append_field(event.correlation.value());
        append_field(event.causation ? std::string_view{event.causation->value()} : std::string_view{});
        append_field(event.source_service);
        append_field(event.idempotency_key);
        append_field(std::to_string(event.payload_length));
        // A retained payload reference already carries the SHA-256 of the exact bytes, avoiding blob reads while a
        // checkpoint scan advances across other projects' events.
        const auto payload_identity = event.payload_reference ? event.payload_reference->sha256
                                                              : core::sha256_digest_hex(event.payload);
        append_field(payload_identity);
        return core::sha256_digest_hex(material);
    }

    /// Holds a decoded exact match only for the duration of duplicate validation or result construction.
    struct IndexedEventMatch final {
        /// Location selected from the hash bucket.
        EventLocation location;
        /// One decoded envelope loaded on demand from the authoritative frame.
        core::events::EventEnvelope event;
    };

    /// Describes one bounded event selection using its durable SQLite identity and sequence.
    struct SequenceIndexedEventRequest final {
        /// Stable event ID that must agree with the decoded envelope.
        core::EventId event_id;
        /// Global event sequence used to skip unrelated members inside the selected physical frame.
        core::Revision revision;
    };

    /// Estimates retained envelope memory conservatively without allocating another serialized copy.
    /// @param event Hydrated envelope about to be retained in a history callback batch.
    /// @param location Encoded event length before an optional retained payload was hydrated.
    /// @return Encoded metadata plus hydrated payload bytes, saturated at the representable bound.
    [[nodiscard]] static std::uint64_t estimate_event_memory_bytes(const core::events::EventEnvelope& event,
                                                                    const EventLocation& location) noexcept {
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        const auto payload_bytes = static_cast<std::uint64_t>(event.payload.size());
        const auto encoded_bytes = location.encoded_size;
        const auto object_bytes = static_cast<std::uint64_t>(sizeof(core::events::EventEnvelope));
        if (encoded_bytes > maximum - payload_bytes || encoded_bytes + payload_bytes > maximum - object_bytes)
            return maximum;
        return encoded_bytes + payload_bytes + object_bytes;
    }

    /// Stores the path and payload store while deferring log validation to `recover`.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param fault_injector Test hook invoked at named append boundaries.
    /// @param blob_store Project-local content-addressed storage for external event payloads.
    /// @param inline_payload_limit_bytes Maximum payload size stored directly in event frames.
    /// @param hash_override Optional deterministic collision injection used only by storage tests.
    /// @param verify_retained_payloads_on_open Whether recovery validates every referenced blob eagerly.
    /// @param projection_index Optional bounded lookup provider backed by the existing SQLite projection.
    /// @param indexed_project Project identity used by that provider for checkpoint and event-ID queries.
    AppendOnlyLog(std::filesystem::path path, EventLogAppendFaultInjector fault_injector,
                  std::shared_ptr<storage::RetainedBlobStore> blob_store, std::size_t inline_payload_limit_bytes,
                  EventLogIdempotencyHashOverrideForTesting hash_override, bool verify_retained_payloads_on_open,
                  std::weak_ptr<core::contracts::IEventLogIndex> projection_index,
                  std::optional<core::ProjectId> indexed_project)
        : path_(std::move(path)), fault_injector_(std::move(fault_injector)), blob_store_(std::move(blob_store)),
          inline_payload_limit_bytes_(inline_payload_limit_bytes),
          idempotency_hash_override_for_testing_(std::move(hash_override)),
          verify_retained_payloads_on_open_(verify_retained_payloads_on_open),
          projection_index_(std::move(projection_index)), indexed_project_(std::move(indexed_project)) {}

    /// Computes a process-local hash for project-scoped idempotency lookup without copying either string.
    /// @param project Project identity used to preserve the store's current key scope.
    /// @param idempotency_key Producer key checked against the full event identity after bucket lookup.
    /// @return Hash bucket key; collisions are permitted because callers always compare the original strings.
    [[nodiscard]] std::size_t idempotency_hash(const core::ProjectId& project,
                                               std::string_view idempotency_key) const {
        if (idempotency_hash_override_for_testing_)
            return idempotency_hash_override_for_testing_(project.value(), idempotency_key);
        const auto project_hash = std::hash<std::string_view>{}(project.value());
        const auto key_hash = std::hash<std::string_view>{}(idempotency_key);
        return project_hash ^ (key_hash + static_cast<std::size_t>(0x9e3779b97f4a7c15ULL) + (project_hash << 6U) +
                               (project_hash >> 2U));
    }

    /// Finds an exact project/key match among one bounded staged batch and counts hash collisions for telemetry.
    /// @param events Stable event range addressed by the candidate ordinals.
    /// @param index Hash-to-ordinal accelerator corresponding to `events`.
    /// @param project Project identity whose scope participates in key equality.
    /// @param idempotency_key Full producer key that must match exactly after hashing.
    /// @param candidates_examined Counter for entries visited in the selected hash bucket.
    /// @param hash_collisions Counter for bucket entries whose full project/key differs.
    /// @return Earliest exact match to preserve the old `find_if(records_)` selection order, or no match.
    [[nodiscard]] std::optional<std::size_t>
    find_staged_idempotency_candidate(std::span<const core::events::EventEnvelope> events,
                               const StagedIdempotencyIndex& index,
                               const core::ProjectId& project, std::string_view idempotency_key,
                               std::size_t& candidates_examined, std::size_t& hash_collisions) const {
        if (idempotency_key.empty())
            return std::nullopt;
        const auto [first, last] = index.equal_range(idempotency_hash(project, idempotency_key));
        std::optional<std::size_t> earliest_match;
        for (auto candidate = first; candidate != last; ++candidate) {
            ++candidates_examined;
            if (candidate->second >= events.size())
                continue;
            const auto& event = events[candidate->second];
            if (event.project == project && event.idempotency_key == idempotency_key) {
                if (!earliest_match || candidate->second < *earliest_match)
                    earliest_match = candidate->second;
            } else {
                ++hash_collisions;
            }
        }
        return earliest_match;
    }

    /// Loads one indexed envelope without allocating more than one frame-bounded event payload.
    /// @param location Local event-log byte offset and encoded event length selected by the index.
    /// @param verify_frame Whether to confirm the containing frame checksum before decoding the event.
    /// @return Decoded envelope with any retained payload verified and hydrated, or an I/O/corruption diagnostic.
    [[nodiscard]] core::Result<core::events::EventEnvelope> read_indexed_event(const EventLocation& location,
                                                                               bool verify_frame) const {
        std::ifstream input(path_, std::ios::binary);
        if (!input)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to open events.log for indexed event lookup"));
        return read_indexed_event(input, location, verify_frame);
    }

    /// Reads one indexed event through a caller-owned stream so bounded batches can reuse the same file handle.
    /// @param input Open binary stream positioned independently of prior event reads.
    /// @param location Local event-log byte offset and encoded event length selected by the index.
    /// @param verify_frame Whether to confirm the containing frame checksum before decoding the event.
    /// @return Decoded envelope with any retained payload verified and hydrated, or an I/O/corruption diagnostic.
    [[nodiscard]] core::Result<core::events::EventEnvelope> read_indexed_event(std::ifstream& input,
                                                                               const EventLocation& location,
                                                                               bool verify_frame) const {
        if (location.encoded_size > maximum_encoded_event_bytes_ ||
            location.encoded_size > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()) ||
            location.payload_offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "An event-log index points outside supported event bounds"));
        if (verify_frame) {
            const auto frame = std::ranges::lower_bound(frames_, location.frame_offset, std::ranges::less{},
                                                        &FrameLocation::frame_offset);
            if (frame == frames_.end() || frame->frame_offset != location.frame_offset)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "An event identity points to a missing event-log frame"));
            if (const auto verified = verify_frame_checksum(input, *frame); !verified)
                return std::unexpected(verified.error());
        }
        input.seekg(static_cast<std::streamoff>(location.payload_offset), std::ios::beg);
        if (!input)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to seek to an indexed event in events.log"));
        std::string encoded(static_cast<std::size_t>(location.encoded_size), '\0');
        if (!encoded.empty())
            input.read(encoded.data(), static_cast<std::streamsize>(encoded.size()));
        if (!input)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "An indexed event is truncated in events.log"));
        auto decoded = EventCodec::decode(encoded);
        if (!decoded)
            return std::unexpected(decoded.error());
        decoded->checksum = core::events::checksum(encoded);
        if (const auto hydrated = hydrate_retained_payload(*decoded); !hydrated)
            return std::unexpected(hydrated.error());
        return decoded;
    }

    /// Reads an event selected by its SQLite sequence after verifying only its containing physical frame.
    /// @param frame Verified frame bounds found by the compact sequence index.
    /// @param project Project identity required for the resolved event.
    /// @param event_id Stable ID that must agree with the event-history index.
    /// @param revision Exact global sequence returned by SQLite.
    /// @param verify_frame Whether the frame checksum must be checked before decoding its members.
    /// @return The matching hydrated event or an integrity/I/O diagnostic if SQLite and the log disagree.
    [[nodiscard]] core::Result<core::events::EventEnvelope> read_event_for_sequence(
        const FrameLocation& frame, const core::ProjectId& project, const core::EventId& event_id,
        core::Revision revision, bool verify_frame) const {
        std::ifstream input(path_, std::ios::binary);
        if (!input)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to open events.log for sequence-indexed event lookup"));
        return read_event_for_sequence(input, frame, project, event_id, revision, verify_frame);
    }

    /// Reads one sequence-indexed event through an existing stream while validating its enclosing frame once.
    /// @param input Open binary stream reused by the bounded selected-event reader.
    /// @param frame Verified frame bounds found by the compact sequence index.
    /// @param project Project identity required for the resolved event.
    /// @param event_id Stable ID that must agree with the event-history index.
    /// @param revision Exact global sequence returned by SQLite.
    /// @param verify_frame Whether the frame checksum must be checked before decoding its members.
    /// @return The matching hydrated event or an integrity/I/O diagnostic if SQLite and the log disagree.
    [[nodiscard]] core::Result<core::events::EventEnvelope> read_event_for_sequence(
        std::ifstream& input, const FrameLocation& frame, const core::ProjectId& project,
        const core::EventId& event_id, core::Revision revision, bool verify_frame) const {
        const std::array request{SequenceIndexedEventRequest{event_id, revision}};
        auto events = read_sequence_events_for_frame(input, frame, project, request, verify_frame);
        if (!events)
            return std::unexpected(events.error());
        if (events->size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "The SQLite event-history sequence is absent from its authoritative event-log frame",
                "Rebuild the disposable SQLite projection from the verified event log."));
        return std::move(events->front());
    }

    /// Resolves one sequence directly from a lazily built, bounded index of its physical frame members.
    /// @param input Open event-log stream reused by the selected-member reader.
    /// @param frame Verified physical frame containing the selected event.
    /// @param member_index Zero-based event ordinal within the frame.
    /// @return Direct event offset plus cache/build measurements for tracing.
    [[nodiscard]] core::Result<FrameMemberOffsetLookup> frame_member_offset(
        std::ifstream& input, const FrameLocation& frame, std::size_t member_index) const {
        if (member_index >= frame.event_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "The selected event ordinal is outside its indexed frame"));

        // Completed indexes are common, so try them before taking a build stripe. A cache hit must not wait behind
        // an unrelated cold scan that happens to share the stripe. Recheck after acquiring the stripe to coalesce
        // concurrent first access to the same frame.
        const auto try_cached_complete = [&]() -> std::optional<FrameMemberOffsetLookup> {
            std::scoped_lock cache_lock{frame_member_offset_cache_mutex_};
            const auto cached = std::ranges::find(frame_member_offset_cache_, frame.frame_offset,
                                                  &FrameMemberOffsetIndex::frame_offset);
            if (cached == frame_member_offset_cache_.end() || member_index >= cached->members.size() ||
                cached->payload_size != frame.payload_size || cached->checksum != frame.checksum ||
                cached->version != frame.version || cached->event_count != frame.event_count)
                return std::nullopt;
            const auto offset = cached->members[member_index];
            frame_member_offset_cache_.splice(frame_member_offset_cache_.end(), frame_member_offset_cache_, cached);
            return FrameMemberOffsetLookup{EventLocation{frame.frame_offset, offset.payload_offset, offset.encoded_size},
                                           true, 0U, frame_member_offset_cache_bytes_,
                                           frame_member_offset_cache_.size()};
        };
        if (auto cached = try_cached_complete())
            return std::move(*cached);

        // Frame offsets are commonly aligned and therefore collide under a direct modulo. Mix higher bits before
        // selecting a stripe so unrelated cold frames can build concurrently.
        auto mixed_offset = frame.frame_offset;
        mixed_offset ^= mixed_offset >> 33U;
        mixed_offset *= 0xff51afd7ed558ccdULL;
        mixed_offset ^= mixed_offset >> 33U;
        mixed_offset *= 0xc4ceb9fe1a85ec53ULL;
        mixed_offset ^= mixed_offset >> 33U;
        const auto lock_index = static_cast<std::size_t>(mixed_offset % frame_member_offset_build_locks_.size());
        std::lock_guard build_lock{frame_member_offset_build_locks_[lock_index]};
        if (auto cached = try_cached_complete())
            return std::move(*cached);
        std::vector<FrameMemberOffset> members;
        auto next_member_prefix_offset = frame.payload_offset + sizeof(std::uint64_t);
        auto remaining = frame.payload_size >= sizeof(std::uint64_t)
                             ? frame.payload_size - sizeof(std::uint64_t)
                             : std::uint64_t{};
        std::size_t start_index{};
        {
            std::scoped_lock cache_lock{frame_member_offset_cache_mutex_};
            const auto cached = std::ranges::find(frame_member_offset_cache_, frame.frame_offset,
                                                  &FrameMemberOffsetIndex::frame_offset);
            if (cached != frame_member_offset_cache_.end()) {
                // Capture the retained capacity before moving the vector below. A moved-from vector commonly
                // reports zero capacity, which used to leave the old allocation charged in the cache budget and
                // caused the LRU to evict useful frame indexes after a sequence of incremental extensions.
                const auto retained_bytes = cached->members.capacity() * sizeof(FrameMemberOffset);
                const bool cache_identity_matches = cached->payload_size == frame.payload_size &&
                                                    cached->checksum == frame.checksum &&
                                                    cached->version == frame.version &&
                                                    cached->event_count == frame.event_count;
                if (cache_identity_matches && member_index < cached->members.size()) {
                    const auto offset = cached->members[member_index];
                    frame_member_offset_cache_.splice(frame_member_offset_cache_.end(), frame_member_offset_cache_,
                                                      cached);
                    return FrameMemberOffsetLookup{
                        EventLocation{frame.frame_offset, offset.payload_offset, offset.encoded_size}, true, 0U,
                        frame_member_offset_cache_bytes_, frame_member_offset_cache_.size()};
                }
                if (cache_identity_matches) {
                    members = std::move(cached->members);
                    start_index = members.size();
                    next_member_prefix_offset = cached->next_member_prefix_offset;
                    remaining = cached->remaining_payload_bytes;
                }
                frame_member_offset_cache_bytes_ -= retained_bytes;
                frame_member_offset_cache_.erase(cached);
            }
        }

        if (frame.event_count == 0U || frame.payload_size < sizeof(std::uint64_t) ||
            frame.payload_offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()) -
                                       sizeof(std::uint64_t) ||
            frame.payload_offset > std::numeric_limits<std::uint64_t>::max() - frame.payload_size ||
            start_index > member_index || remaining > frame.payload_size - sizeof(std::uint64_t) ||
            next_member_prefix_offset > frame.payload_offset + frame.payload_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "The indexed event frame has invalid member bounds"));
        input.clear();
        if (next_member_prefix_offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "The indexed event frame exceeds the supported stream range"));
        input.seekg(static_cast<std::streamoff>(next_member_prefix_offset), std::ios::beg);
        if (!input)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to seek to indexed event members in events.log"));

        members.reserve(member_index + 1U);
        for (std::size_t index = start_index; index <= member_index; ++index) {
            if (remaining < sizeof(std::uint64_t))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "The indexed event frame has a truncated member length"));
            const auto encoded_size = read_u64(input);
            if (!encoded_size)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "The indexed event frame has a truncated member length"));
            remaining -= sizeof(std::uint64_t);
            if (*encoded_size > remaining || *encoded_size > maximum_encoded_event_bytes_ ||
                *encoded_size > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "The indexed event frame has an invalid member size"));
            if (next_member_prefix_offset > std::numeric_limits<std::uint64_t>::max() - sizeof(std::uint64_t) -
                                                 *encoded_size)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "The indexed event member offset overflows its frame"));
            const auto payload_offset = next_member_prefix_offset + sizeof(std::uint64_t);
            members.push_back(FrameMemberOffset{payload_offset, *encoded_size});
            if (*encoded_size != 0U) {
                input.seekg(static_cast<std::streamoff>(*encoded_size), std::ios::cur);
                if (!input)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "The indexed event frame cannot skip a member"));
            }
            remaining -= *encoded_size;
            next_member_prefix_offset += sizeof(std::uint64_t) + *encoded_size;
        }

        const auto selected = members[member_index];
        const auto indexed_member_count = member_index + 1U - start_index;
        const auto indexed_bytes = members.capacity() * sizeof(FrameMemberOffset);
        {
            std::scoped_lock cache_lock{frame_member_offset_cache_mutex_};
            if (indexed_bytes <= maximum_frame_member_offset_cache_bytes_) {
                while (!frame_member_offset_cache_.empty() &&
                       (frame_member_offset_cache_.size() >= maximum_frame_member_offset_cache_frames_ ||
                        frame_member_offset_cache_bytes_ > maximum_frame_member_offset_cache_bytes_ - indexed_bytes)) {
                    frame_member_offset_cache_bytes_ -=
                        frame_member_offset_cache_.front().members.capacity() * sizeof(FrameMemberOffset);
                    frame_member_offset_cache_.pop_front();
                }
                FrameMemberOffsetIndex cached{frame.frame_offset, frame.payload_size, frame.checksum, frame.version,
                                              frame.event_count, std::move(members), next_member_prefix_offset,
                                              remaining};
                frame_member_offset_cache_bytes_ += cached.members.capacity() * sizeof(FrameMemberOffset);
                frame_member_offset_cache_.push_back(std::move(cached));
            }
            return FrameMemberOffsetLookup{
                EventLocation{frame.frame_offset, selected.payload_offset, selected.encoded_size}, false,
                indexed_member_count, frame_member_offset_cache_bytes_, frame_member_offset_cache_.size()};
        }
    }

    /// Selects ordered members from a checksum-verified frame without decoding unrelated envelope bodies.
    /// @param input Open log stream reused by the bounded frame reader.
    /// @param frame Physical frame selected by the compact sequence index.
    /// @param project Project identity required for every selected event.
    /// @param requests Strictly sequence-ordered, unique event identities requested from this frame.
    /// @param verify_frame Whether this call must verify the frame checksum before seeking selected members.
    /// @return Hydrated requested events in request order, or an integrity/I/O diagnostic on any mismatch.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>> read_sequence_events_for_frame(
        std::ifstream& input, const FrameLocation& frame, const core::ProjectId& project,
        std::span<const SequenceIndexedEventRequest> requests, bool verify_frame) const {
        if (requests.empty())
            return std::vector<core::events::EventEnvelope>{};
        if (verify_frame) {
            const auto fingerprint = current_file_fingerprint();
            const bool cache_hit = fingerprint && is_frame_checksum_cached(frame.frame_offset, *fingerprint);
            if (!cache_hit) {
                if (const auto verified = verify_frame_checksum(input, frame); !verified)
                    return std::unexpected(verified.error());
                if (fingerprint)
                    cache_verified_frame(frame.frame_offset, *fingerprint);
            }
        }
        if (frame.version != format_version_ || frame.payload_size < sizeof(std::uint64_t) ||
            frame.payload_size > maximum_event_frame_payload_bytes_ ||
            frame.event_count == 0U || frame.first_sequence > frame.last_sequence ||
            frame.last_sequence - frame.first_sequence != frame.event_count - 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "The indexed event-log frame has inconsistent sequence bounds"));
        input.clear();
        if (frame.payload_offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "The indexed event-log frame exceeds the supported stream range"));
        input.seekg(static_cast<std::streamoff>(frame.payload_offset), std::ios::beg);
        const auto encoded_count = read_u64(input);
        if (!encoded_count || *encoded_count != frame.event_count ||
            *encoded_count > core::contracts::maximum_event_batch_event_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "The indexed event-log frame count disagrees with its bounded sequence range"));

        if (requests.size() == 1U) {
            const auto& request = requests.front();
            if (request.revision.value < frame.first_sequence || request.revision.value > frame.last_sequence)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "The selected SQLite event sequence is outside its indexed frame"));
            const auto target_member = static_cast<std::size_t>(request.revision.value - frame.first_sequence);
            telemetry::Span index_span{"event_store.frame_member_index", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "event_store", nullptr,
                                       telemetry::detailed_span_enabled("event_store.frame_member_index",
                                                                        "event_store")};
            index_span.attribute("recode.event_store.read.frame_member_index.event_count",
                                 static_cast<std::int64_t>(frame.event_count));
            index_span.attribute("recode.event_store.read.frame_member_index.target_ordinal",
                                 static_cast<std::int64_t>(target_member));
            const auto indexed = frame_member_offset(input, frame, target_member);
            if (!indexed) {
                index_span.fail(indexed.error(), "resolve_frame_member_offset");
                return std::unexpected(indexed.error());
            }
            index_span.attribute("recode.event_store.read.frame_member_index.cache_hit", indexed->cache_hit);
            index_span.attribute("recode.event_store.read.frame_member_index.indexed_member_count",
                                 static_cast<std::int64_t>(indexed->indexed_member_count));
            index_span.attribute("recode.event_store.read.frame_member_index.cache_bytes",
                                 static_cast<std::int64_t>(indexed->cache_bytes));
            index_span.attribute("recode.event_store.read.frame_member_index.cached_frame_count",
                                 static_cast<std::int64_t>(indexed->cache_frame_count));
            auto event = read_indexed_event(input, indexed->location, false);
            if (!event) {
                index_span.fail(event.error(), "decode_indexed_frame_member");
                return std::unexpected(event.error());
            }
            if (event->project != project || event->event_id != request.event_id ||
                event->global_sequence != request.revision.value) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "The indexed frame member does not match its authoritative event-history identity",
                    "Rebuild the disposable SQLite projection from the verified event log.");
                index_span.fail(error, "validate_indexed_frame_member");
                return std::unexpected(error);
            }
            index_span.result(indexed->cache_hit ? "offset_cache_hit" : "offset_cache_built");
            std::vector<core::events::EventEnvelope> result;
            result.push_back(std::move(*event));
            return result;
        }

        std::vector<core::events::EventEnvelope> result;
        result.reserve(requests.size());
        telemetry::Span batch_index_span{"event_store.frame_member_index_batch", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "event_store", nullptr,
                                         telemetry::detailed_span_enabled(
                                             "event_store.frame_member_index_batch", "event_store")};
        batch_index_span.attribute("recode.event_store.read.frame_member_index.event_count",
                                   static_cast<std::int64_t>(requests.size()));
        std::size_t offset_cache_hit_count{};
        std::uint64_t indexed_member_count{};
        std::size_t cache_bytes{};
        std::size_t cached_frame_count{};
        std::optional<std::uint64_t> previous_revision;
        for (const auto& request : requests) {
            if (request.revision.value < frame.first_sequence || request.revision.value > frame.last_sequence ||
                (previous_revision && request.revision.value <= *previous_revision))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Selected SQLite event sequences are outside or unordered within their indexed frame"));
            const auto target_member = static_cast<std::size_t>(request.revision.value - frame.first_sequence);
            const auto indexed = frame_member_offset(input, frame, target_member);
            if (!indexed) {
                batch_index_span.fail(indexed.error(), "resolve_batch_frame_member_offset");
                return std::unexpected(indexed.error());
            }
            if (indexed->cache_hit)
                ++offset_cache_hit_count;
            indexed_member_count += static_cast<std::uint64_t>(indexed->indexed_member_count);
            cache_bytes = indexed->cache_bytes;
            cached_frame_count = indexed->cache_frame_count;
            auto event = read_indexed_event(input, indexed->location, false);
            if (!event) {
                batch_index_span.fail(event.error(), "decode_batch_frame_member");
                return std::unexpected(event.error());
            }
            if (event->project != project || event->event_id != request.event_id ||
                event->global_sequence != request.revision.value) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "The SQLite event-history index resolved outside its authoritative event-log identity",
                    "Rebuild the disposable SQLite projection from the verified event log.");
                batch_index_span.fail(error, "validate_batch_frame_member");
                return std::unexpected(error);
            }
            result.push_back(std::move(*event));
            previous_revision = request.revision.value;
        }
        batch_index_span.attribute("recode.event_store.read.frame_member_index.cache_hit_count",
                                   static_cast<std::int64_t>(offset_cache_hit_count));
        batch_index_span.attribute("recode.event_store.read.frame_member_index.indexed_member_count",
                                   static_cast<std::int64_t>(indexed_member_count));
        batch_index_span.attribute("recode.event_store.read.frame_member_index.cache_bytes",
                                   static_cast<std::int64_t>(cache_bytes));
        batch_index_span.attribute("recode.event_store.read.frame_member_index.cached_frame_count",
                                   static_cast<std::int64_t>(cached_frame_count));
        batch_index_span.result(offset_cache_hit_count == requests.size() ? "all_offsets_cached"
                                                                          : "offsets_resolved");
        return result;
    }

    /// Finds a committed event by hash bucket and verifies its full project and idempotency strings.
    /// @param project Project scope included in the hash and exact equality check.
    /// @param idempotency_key Full producer key whose original event may be reused.
    /// @param candidates_examined Counter for examined hash-bucket locations.
    /// @param hash_collisions Counter for candidates with unrelated full project/key strings.
    /// @return Exact decoded event and its location, or no match when the bucket has no exact identity.
    [[nodiscard]] core::Result<std::optional<IndexedEventMatch>> find_committed_idempotency_candidate(
        const core::ProjectId& project, std::string_view idempotency_key, std::size_t& candidates_examined,
        std::size_t& hash_collisions, const ProjectionIdempotencyCandidates* projection_candidates = nullptr) const {
        if (idempotency_key.empty())
            return std::optional<IndexedEventMatch>{};
        const auto [first, last] = idempotency_index_.equal_range(idempotency_hash(project, idempotency_key));
        for (auto candidate = first; candidate != last; ++candidate) {
            ++candidates_examined;
            auto event = read_indexed_event(candidate->second, false);
            if (!event)
                return std::unexpected(event.error());
            if (event->project == project && event->idempotency_key == idempotency_key)
                return std::optional<IndexedEventMatch>{IndexedEventMatch{candidate->second, std::move(*event)}};
            ++hash_collisions;
        }
        if (projection_candidates) {
            const auto indexed = projection_candidates->find(std::string{idempotency_key});
            if (indexed != projection_candidates->end()) {
                ++candidates_examined;
                const auto frame = find_frame_for_sequence(indexed->second.revision.value);
                if (frame == frames_.end())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "A SQLite idempotency index points outside the event-log frame index",
                        "Rebuild the disposable SQLite projection from the verified event log."));
                auto event = read_event_for_sequence(*frame, project, indexed->second.event_id,
                                                     indexed->second.revision, true);
                if (!event)
                    return std::unexpected(event.error());
                if (event->project != project || event->idempotency_key != idempotency_key)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "The SQLite idempotency index resolved outside its authoritative event-log identity",
                        "Rebuild the disposable SQLite projection from the verified event log."));
                const auto location = event_id_index_.find(event->event_id.value());
                return std::optional<IndexedEventMatch>{IndexedEventMatch{
                    location == event_id_index_.end() ? EventLocation{} : location->second,
                    std::move(*event)}};
            }
        }
        return std::optional<IndexedEventMatch>{};
    }

    /// Adds the first recovered event for a project/key pair to the rebuilt location accelerator.
    /// @param event Decoded event whose just-verified frame location should be indexed.
    /// @param location Local file offset of that event's exact encoded bytes.
    /// @param candidates_examined Recovery counter for inspected same-hash entries.
    /// @param hash_collisions Recovery counter for unrelated full keys sharing a hash bucket.
    /// @return Success after indexing or recognizing an earlier exact event.
    [[nodiscard]] core::Result<void> index_recovered_event(const core::events::EventEnvelope& event,
                                                           EventLocation location,
                                                           std::size_t& candidates_examined,
                                                           std::size_t& hash_collisions) {
        const auto [identity, inserted_identity] = event_id_index_.emplace(event.event_id.value(), location);
        static_cast<void>(identity);
        if (!inserted_identity)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log contains a duplicate event identity"));
        if (event.idempotency_key.empty())
            return {};
        auto existing = find_committed_idempotency_candidate(event.project, event.idempotency_key,
                                                              candidates_examined, hash_collisions);
        if (!existing)
            return std::unexpected(existing.error());
        if (*existing)
            return {};
        idempotency_index_.emplace(idempotency_hash(event.project, event.idempotency_key), location);
        return {};
    }

    /// Reads one little-endian 32-bit frame value from a sequential stream.
    /// @param input Stream positioned at the value's first byte.
    /// @return Decoded value, or no value when the stream does not contain all four bytes.
    [[nodiscard]] static std::optional<std::uint32_t> read_u32(std::istream& input) {
        std::array<unsigned char, sizeof(std::uint32_t)> bytes{};
        input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!input)
            return std::nullopt;
        std::uint32_t value{};
        for (std::size_t index = 0; index < bytes.size(); ++index)
            value |= static_cast<std::uint32_t>(bytes[index]) << (index * 8U);
        return value;
    }

    /// Reads one little-endian 64-bit frame value from a sequential stream.
    /// @param input Stream positioned at the value's first byte.
    /// @return Decoded value, or no value when the stream does not contain all eight bytes.
    [[nodiscard]] static std::optional<std::uint64_t> read_u64(std::istream& input) {
        std::array<unsigned char, sizeof(std::uint64_t)> bytes{};
        input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!input)
            return std::nullopt;
        std::uint64_t value{};
        for (std::size_t index = 0; index < bytes.size(); ++index)
            value |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
        return value;
    }

    /// Advances the stable FNV-1a frame checksum over one bounded byte window.
    /// @param state Checksum state after the previously consumed payload prefix.
    /// @param bytes Next ordered bytes from the frame payload.
    /// @return Updated checksum state; callers use the existing event checksum seed.
    [[nodiscard]] static std::uint32_t update_checksum(std::uint32_t state, std::string_view bytes) noexcept {
        for (const char byte : bytes) {
            state ^= static_cast<std::uint8_t>(byte);
            state *= 16777619U;
        }
        return state;
    }

    /// Verifies a frame checksum with a fixed-size buffer, regardless of the physical frame's byte length.
    /// @param input Open log stream reused by the current recovery or history traversal.
    /// @param frame Compact local index containing payload offset, size, and expected checksum.
    /// @return Success when every payload byte matches its header checksum, or an I/O/corruption diagnostic.
    [[nodiscard]] core::Result<void> verify_frame_checksum(std::ifstream& input, const FrameLocation& frame) const {
        constexpr std::size_t buffer_size = 64U * 1024U;
        std::array<char, buffer_size> buffer{};
        input.clear();
        if (frame.payload_offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "An event-log frame offset exceeds the supported stream range"));
        input.seekg(static_cast<std::streamoff>(frame.payload_offset), std::ios::beg);
        if (!input)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to seek to an event-log frame payload"));
        auto remaining = frame.payload_size;
        auto checksum = checksum_seed_;
        while (remaining > 0U) {
            const auto count = static_cast<std::size_t>(std::min<std::uint64_t>(remaining, buffer.size()));
            input.read(buffer.data(), static_cast<std::streamsize>(count));
            if (!input)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "events.log contains a truncated frame payload"));
            checksum = update_checksum(checksum, std::string_view{buffer.data(), count});
            remaining -= count;
        }
        if (checksum != frame.checksum)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log contains a checksum failure"));
        return {};
    }

    /// Reads one length-checked event payload without allocating beyond the per-event decoding limit.
    /// @param input Stream positioned at the event's first encoded byte.
    /// @param encoded_size Length declared by the enclosing active batch member.
    /// @return Exact encoded bytes, or an I/O/corruption diagnostic before oversized allocation.
    [[nodiscard]] static core::Result<std::string> read_encoded_event(std::istream& input,
                                                                      std::uint64_t encoded_size) {
        if (encoded_size > maximum_encoded_event_bytes_ ||
            encoded_size > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()) ||
            encoded_size > static_cast<std::uint64_t>(std::numeric_limits<std::streamsize>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log contains an event above the supported decode limit"));
        std::string encoded(static_cast<std::size_t>(encoded_size), '\0');
        if (!encoded.empty())
            input.read(encoded.data(), static_cast<std::streamsize>(encoded.size()));
        if (!input)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log contains a truncated encoded event"));
        return encoded;
    }

    /// Streams members from the active logical-commit frame format.
    /// @tparam Consumer Callback that validates or consumes one decoded envelope and its local encoded-byte location.
    /// @param input Open event-log stream used to read this physical frame.
    /// @param frame Frame metadata already verified against its fixed header and outer checksum.
    /// @param consumer Synchronous event consumer; errors stop decoding and propagate to recovery or history reads.
    /// @return Logical event count or the first frame-size, member-length, codec, or consumer diagnostic.
    template <typename Consumer>
    [[nodiscard]] core::Result<std::size_t> decode_frame_events(std::ifstream& input, const FrameLocation& frame,
                                                                 Consumer&& consumer) const {
        if (frame.payload_size > maximum_event_frame_payload_bytes_ ||
            frame.payload_offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log frame exceeds the supported decode bounds"));
        input.clear();
        input.seekg(static_cast<std::streamoff>(frame.payload_offset), std::ios::beg);
        if (!input)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to seek to an event-log frame for decoding"));
        if (frame.version != format_version_ || frame.payload_size < sizeof(std::uint64_t))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log contains an unsupported or empty batch frame"));
        const auto count = read_u64(input);
        if (!count || *count == 0U || *count > frame.payload_size / sizeof(std::uint64_t))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log contains an invalid event-batch count"));
        auto remaining = frame.payload_size - sizeof(std::uint64_t);
        std::size_t decoded_count{};
        for (std::uint64_t index = 0U; index < *count; ++index) {
            if (remaining < sizeof(std::uint64_t))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "events.log contains a truncated event-batch member length"));
            const auto encoded_size = read_u64(input);
            if (!encoded_size)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "events.log contains a truncated event-batch member length"));
            remaining -= sizeof(std::uint64_t);
            if (*encoded_size > remaining)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "events.log contains a truncated event-batch member"));
            const auto event_offset = frame.payload_offset + frame.payload_size - remaining;
            auto encoded = read_encoded_event(input, *encoded_size);
            if (!encoded)
                return std::unexpected(encoded.error());
            auto event = EventCodec::decode(*encoded);
            if (!event)
                return std::unexpected(event.error());
            event->checksum = core::events::checksum(*encoded);
            const EventLocation location{frame.frame_offset, event_offset, *encoded_size};
            if (const auto consumed = consumer(std::move(*event), location); !consumed)
                return std::unexpected(consumed.error());
            remaining -= *encoded_size;
            ++decoded_count;
        }
        if (remaining != 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log contains trailing event-batch bytes"));
        return decoded_count;
    }

    /// Summarizes a checkpoint-based open that read frame headers but skipped all event payload bodies.
    struct FastRecoverySummary final {
        /// Number of physical frames indexed from their fixed headers and event counts.
        std::size_t frame_count{};
        /// Number of logical event sequences represented by those bounded frame counts.
        std::size_t event_count{};
        /// Bytes actually read from fixed frame headers and count words.
        std::uint64_t bytes_read{};
        /// Payload bytes skipped without decoding or checksumming because SQLite already has the current projection.
        std::uint64_t payload_bytes_skipped{};
    };

    /// Restores only the log head and sparse physical-frame ranges when SQLite proves it already has the current view.
    /// @param log_size Exact byte length measured from events.log before this operation.
    /// @return A bounded header-scan summary when the checkpoint matches a complete project log, no value when a full
    /// event scan is required, or a SQLite diagnostic.
    [[nodiscard]] core::Result<std::optional<FastRecoverySummary>>
    try_recover_from_projection_head(std::uint64_t log_size) {
        const auto projection_index = projection_index_.lock();
        if (!projection_index || !indexed_project_ || verify_retained_payloads_on_open_ || log_size == 0U)
            return std::optional<FastRecoverySummary>{};
        const auto indexed_head = projection_index->event_history_head(*indexed_project_);
        if (!indexed_head && indexed_head.error().code != core::DiagnosticCode::event_corrupt)
            return std::unexpected(indexed_head.error());
        if (!indexed_head)
            return std::optional<FastRecoverySummary>{};
        if (!*indexed_head || (**indexed_head).revision.value == 0U || !(**indexed_head).last_event_id ||
            (**indexed_head).prefix_identity.empty())
            return std::optional<FastRecoverySummary>{};

        std::ifstream input(path_, std::ios::binary);
        if (!input)
            return std::optional<FastRecoverySummary>{};
        std::vector<FrameLocation> candidate_frames;
        FastRecoverySummary summary;
        std::uint64_t offset{};
        std::uint64_t expected_sequence{1U};
        constexpr std::size_t maximum_fast_frame_count{65'536U};
        while (offset < log_size) {
            // The retained index is intentionally bounded by physical commits, not event count. The standard bulk
            // writer emits at most 1,024 events per frame, so a 10-million-event history needs about 10,000 rows.
            if (candidate_frames.size() >= maximum_fast_frame_count ||
                log_size - offset < frame_header_size_ ||
                offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
                return std::optional<FastRecoverySummary>{};
            input.clear();
            input.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
            std::array<char, magic_.size()> magic{};
            input.read(magic.data(), static_cast<std::streamsize>(magic.size()));
            if (!input || std::string_view{magic.data(), magic.size()} != magic_)
                return std::optional<FastRecoverySummary>{};
            const auto version = read_u32(input);
            const auto payload_size = read_u64(input);
            const auto checksum = read_u32(input);
            if (!version || *version != format_version_ || !payload_size || !checksum ||
                *payload_size < sizeof(std::uint64_t) || *payload_size > maximum_event_frame_payload_bytes_)
                return std::optional<FastRecoverySummary>{};
            const auto payload_offset = offset + frame_header_size_;
            if (payload_offset > log_size || *payload_size > log_size - payload_offset ||
                payload_offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max()))
                return std::optional<FastRecoverySummary>{};
            input.clear();
            input.seekg(static_cast<std::streamoff>(payload_offset), std::ios::beg);
            const auto event_count = read_u64(input);
            if (!event_count || *event_count == 0U ||
                *event_count > core::contracts::maximum_event_batch_event_count ||
                *event_count > (*payload_size - sizeof(std::uint64_t)) / sizeof(std::uint64_t) ||
                *event_count - 1U > std::numeric_limits<std::uint64_t>::max() - expected_sequence)
                return std::optional<FastRecoverySummary>{};
            const auto last_sequence = expected_sequence + *event_count - 1U;
            candidate_frames.push_back(FrameLocation{offset, payload_offset, *payload_size, *version, *checksum,
                                                     expected_sequence, last_sequence,
                                                     static_cast<std::size_t>(*event_count), {}, {}, {}});
            if (summary.event_count > std::numeric_limits<std::size_t>::max() -
                                          static_cast<std::size_t>(*event_count))
                return std::optional<FastRecoverySummary>{};
            summary.event_count += static_cast<std::size_t>(*event_count);
            summary.bytes_read += frame_header_size_ + sizeof(std::uint64_t);
            summary.payload_bytes_skipped += *payload_size - sizeof(std::uint64_t);
            if (last_sequence == std::numeric_limits<std::uint64_t>::max()) {
                expected_sequence = last_sequence;
                offset = payload_offset + *payload_size;
                if (offset != log_size)
                    return std::optional<FastRecoverySummary>{};
                break;
            }
            expected_sequence = last_sequence + 1U;
            offset = payload_offset + *payload_size;
        }
        if (offset != log_size || candidate_frames.empty() ||
            candidate_frames.back().last_sequence != (**indexed_head).revision.value)
            return std::optional<FastRecoverySummary>{};

        // Projection and event-history metadata are committed together. The checkpoint head therefore anchors the
        // final sequence and prefix while each event frame remains checksum-verified on its first selected read.
        candidate_frames.back().last_project_id = indexed_project_->value();
        candidate_frames.back().last_event_id = (**indexed_head).last_event_id->value();
        candidate_frames.back().history_prefix_identity = (**indexed_head).prefix_identity;
        frames_ = std::move(candidate_frames);
        projection_history_head_ = **indexed_head;
        projection_header_indexed_ = true;
        history_prefix_identity_ = projection_history_head_->prefix_identity;
        last_global_sequence_ = projection_history_head_->revision.value;
        last_revision_by_project_.insert_or_assign(indexed_project_->value(), last_global_sequence_);
        event_count_ = summary.event_count;
        if (last_global_sequence_ == std::numeric_limits<std::uint64_t>::max()) {
            sequence_exhausted_ = true;
            next_sequence_ = last_global_sequence_;
        } else {
            next_sequence_ = last_global_sequence_ + 1U;
        }
        summary.frame_count = frames_.size();
        return std::optional<FastRecoverySummary>{summary};
    }

    /// Reads complete frames and truncates only an incomplete final frame.
    [[nodiscard]] core::Result<void> recover() {
        telemetry::Span span{"event_store.recover", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "event_store"};
        span.attribute("recode.event_store.file_name", "events.log");
        span.attribute("recode.event_store.recovery.retained_payload_validation_mode",
                       verify_retained_payloads_on_open_ ? "eager_on_open" : "on_demand_read");
        std::size_t frame_count{};
        std::size_t batch_frame_count{};
        std::size_t retained_payload_count{};
        std::uint64_t retained_payload_bytes{};
        std::size_t retained_payload_verified_count{};
        std::size_t retained_payload_verification_batch_count{};
        std::size_t retained_payload_verification_max_workers{};
        std::vector<core::events::RetainedPayloadRef> pending_retained_payloads;
        std::uint64_t pending_retained_payload_bytes{};
        std::optional<core::Error> retained_payload_verification_error;
        constexpr std::uint64_t retained_payload_verification_memory_budget_bytes{
            storage::maximum_retained_payload_bytes};
        constexpr std::size_t maximum_retained_payload_verification_batch_count{128U};
        constexpr std::size_t maximum_retained_payload_verification_workers{4U};
        pending_retained_payloads.reserve(maximum_retained_payload_verification_batch_count);
        std::size_t idempotency_index_candidates_examined{};
        std::size_t idempotency_hash_collisions{};
        const auto fail_recovery = [&](std::string_view stage, std::uint64_t offset,
                                       const core::Error& diagnostic) -> core::Result<void> {
            span.attribute("recode.event_store.recovery.failure_stage", stage);
            span.attribute("recode.event_store.recovery.frame_offset", static_cast<std::int64_t>(offset));
            span.attribute("recode.error.code", core::diagnostic_code_name(diagnostic.code));
            span.fail("Event history recovery failed at " + std::string{stage});
            telemetry::log(telemetry::Severity::error, "event_store", "Event history recovery failed",
                           std::array{telemetry::Field{"recode.event_store.file_name", std::string{"events.log"}},
                                      telemetry::Field{"recode.event_store.recovery.failure_stage", std::string{stage}},
                                      telemetry::Field{"recode.event_store.recovery.frame_offset",
                                                       static_cast<std::int64_t>(offset)},
                                      telemetry::Field{"recode.error.code",
                                                       std::string{core::diagnostic_code_name(diagnostic.code)}},
                                      telemetry::Field{"recode.error.message", diagnostic.message}});
            return std::unexpected(diagnostic);
        };
        std::error_code error;
        std::filesystem::create_directories(path_.parent_path(), error);
        if (error)
            return fail_recovery("create_directory",
                                 0U, core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to create the project event-log directory"));
        const bool log_exists = std::filesystem::exists(path_, error);
        if (error)
            return fail_recovery("inspect_log", 0U,
                                 core::Error::make(core::DiagnosticCode::io_failure,
                                                   "Unable to inspect the project event log"));
        if (!log_exists) {
            std::ofstream create(path_, std::ios::binary);
            if (!create)
                return fail_recovery("create_log", 0U,
                                     core::Error::make(core::DiagnosticCode::io_failure,
                                                       "Unable to create events.log"));
            span.attribute("recode.event_store.recovery.existing_log", false);
            span.result("created_empty_log");
            telemetry::log(telemetry::Severity::info, "event_store", "Created an empty project event history",
                           std::array{telemetry::Field{"recode.event_store.file_name", std::string{"events.log"}},
                                      telemetry::Field{"recode.event_store.recovery.event_count",
                                                       static_cast<std::int64_t>(0)}});
            return {};
        }
        std::ifstream input(path_, std::ios::binary);
        if (!input)
            return fail_recovery("open_log", 0U,
                                 core::Error::make(core::DiagnosticCode::io_failure, "Unable to open events.log"));
        const auto file_size = std::filesystem::file_size(path_, error);
        if (error || file_size > static_cast<std::uintmax_t>(std::numeric_limits<std::streamoff>::max()))
            return fail_recovery("measure_log", 0U,
                                 core::Error::make(core::DiagnosticCode::io_failure,
                                                   "Unable to measure the project event log"));
        const auto log_size = static_cast<std::uint64_t>(file_size);
        span.attribute("recode.event_store.recovery.existing_log", true);
        const auto fast_recovery = try_recover_from_projection_head(log_size);
        if (!fast_recovery)
            return fail_recovery("sqlite_checkpoint", 0U, fast_recovery.error());
        if (*fast_recovery) {
            span.attribute("recode.event_store.recovery.mode", "sqlite_checkpoint_header_index");
            span.attribute("recode.event_store.recovery.bytes_scanned",
                           static_cast<std::int64_t>((**fast_recovery).bytes_read));
            span.attribute("recode.event_store.recovery.payload_bytes_skipped",
                           static_cast<std::int64_t>((**fast_recovery).payload_bytes_skipped));
            span.attribute("recode.event_store.recovery.frame_count",
                           static_cast<std::int64_t>((**fast_recovery).frame_count));
            span.attribute("recode.event_store.recovery.event_count",
                           static_cast<std::int64_t>((**fast_recovery).event_count));
            span.attribute("recode.event_store.recovery.idempotency_index_entry_count",
                           static_cast<std::int64_t>(idempotency_index_.size()));
            span.result("opened_from_sqlite_checkpoint");
            telemetry::log(telemetry::Severity::info, "event_store",
                           "Opened event history from the current SQLite checkpoint without decoding its full log",
                           std::array{telemetry::Field{"recode.project.id", indexed_project_->value()},
                                      telemetry::Field{"recode.event_store.recovery.mode",
                                                       std::string{"sqlite_checkpoint_header_index"}},
                                      telemetry::Field{"recode.event_store.recovery.frame_count",
                                                       static_cast<std::int64_t>((**fast_recovery).frame_count)},
                                      telemetry::Field{"recode.event_store.recovery.event_count",
                                                       static_cast<std::int64_t>((**fast_recovery).event_count)},
                                      telemetry::Field{"recode.event_store.recovery.bytes_scanned",
                                                       static_cast<std::int64_t>((**fast_recovery).bytes_read)},
                                      telemetry::Field{"recode.event_store.recovery.payload_bytes_skipped",
                                                       static_cast<std::int64_t>((**fast_recovery).payload_bytes_skipped)}});
            return {};
        }
        span.attribute("recode.event_store.recovery.mode", "full_event_log_scan");
        span.attribute("recode.event_store.recovery.bytes_scanned", static_cast<std::int64_t>(log_size));
        const auto repair_incomplete_tail = [&](std::uint64_t frame_start) -> core::Result<void> {
            const auto truncated_bytes = log_size - frame_start;
            const auto repaired = truncate_tail(frame_start);
            if (!repaired)
                return fail_recovery("truncate_incomplete_tail", frame_start, repaired.error());
            span.attribute("recode.event_store.recovery.repaired_tail", true);
            span.attribute("recode.event_store.recovery.truncation_offset", static_cast<std::int64_t>(frame_start));
            span.attribute("recode.event_store.recovery.truncated_bytes",
                           static_cast<std::int64_t>(truncated_bytes));
            span.attribute("recode.event_store.recovery.idempotency_index_entry_count",
                           static_cast<std::int64_t>(idempotency_index_.size()));
            span.attribute("recode.event_store.recovery.idempotency_index_candidates_examined",
                           static_cast<std::int64_t>(idempotency_index_candidates_examined));
            span.attribute("recode.event_store.recovery.idempotency_hash_collisions",
                           static_cast<std::int64_t>(idempotency_hash_collisions));
            span.result("tail_repaired");
            telemetry::log(telemetry::Severity::warning, "event_store", "Truncated an incomplete event-log tail",
                           std::array{telemetry::Field{"recode.event_store.recovery.action",
                                                       std::string{"truncate_incomplete_tail"}},
                                      telemetry::Field{"recode.event_store.recovery.frame_offset",
                                                       static_cast<std::int64_t>(frame_start)},
                                      telemetry::Field{"recode.event_store.recovery.truncated_bytes",
                                                       static_cast<std::int64_t>(truncated_bytes)},
                                      telemetry::Field{"recode.event_store.recovery.valid_frame_count",
                                                       static_cast<std::int64_t>(frame_count)},
                                      telemetry::Field{"recode.event_store.recovery.event_count",
                                                       static_cast<std::int64_t>(event_count_)}});
            return {};
        };
        const auto verify_retained_payload_batch = [&]() -> core::Result<void> {
            if (pending_retained_payloads.empty())
                return {};
            telemetry::Span verify_span{"event_store.recover.verify_retained_payload_batch",
                                        telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                        "event_store"};
            const auto reported_concurrency = std::thread::hardware_concurrency();
            const auto hardware_concurrency = static_cast<std::size_t>(reported_concurrency == 0U ? 4U
                                                                                                  : reported_concurrency);
            const auto worker_count = std::min({pending_retained_payloads.size(),
                                                maximum_retained_payload_verification_workers,
                                                hardware_concurrency});
            verify_span.attribute("recode.storage.retained_payload.verification.batch_count",
                                  static_cast<std::int64_t>(pending_retained_payloads.size()));
            verify_span.attribute("recode.storage.retained_payload.verification.batch_bytes",
                                  static_cast<std::int64_t>(pending_retained_payload_bytes));
            verify_span.attribute("recode.storage.retained_payload.verification.worker_count",
                                  static_cast<std::int64_t>(worker_count));
            verify_span.attribute("recode.storage.retained_payload.verification.memory_budget_bytes",
                                  static_cast<std::int64_t>(retained_payload_verification_memory_budget_bytes));

            const auto operation_id = telemetry::current_operation_id();
            const auto operation_context = telemetry::capture_context(operation_id);
            std::mutex verification_mutex;
            std::condition_variable verification_ready;
            std::size_t next_reference{};
            std::uint64_t in_flight_bytes{};
            std::optional<core::Error> verification_error;
            const auto verify_worker = [&] {
                telemetry::ContextScope context{operation_context};
                while (true) {
                    std::size_t reference_index{};
                    {
                        std::unique_lock lock{verification_mutex};
                        verification_ready.wait(lock, [&] {
                            return verification_error.has_value() || next_reference >= pending_retained_payloads.size() ||
                                   in_flight_bytes == 0U ||
                                   pending_retained_payloads[next_reference].byte_length <=
                                       retained_payload_verification_memory_budget_bytes - in_flight_bytes;
                        });
                        if (verification_error || next_reference >= pending_retained_payloads.size())
                            return;
                        reference_index = next_reference++;
                        in_flight_bytes += pending_retained_payloads[reference_index].byte_length;
                    }

                    std::optional<core::Error> read_error;
                    {
                        const auto payload = blob_store_->read(pending_retained_payloads[reference_index], operation_id);
                        if (!payload)
                            read_error = payload.error();
                    }
                    {
                        const std::scoped_lock lock{verification_mutex};
                        in_flight_bytes -= pending_retained_payloads[reference_index].byte_length;
                        if (read_error && !verification_error)
                            verification_error = std::move(read_error);
                    }
                    verification_ready.notify_all();
                }
            };

            std::vector<std::jthread> verification_workers;
            verification_workers.reserve(worker_count);
            for (std::size_t worker_index{}; worker_index < worker_count; ++worker_index)
                verification_workers.emplace_back(verify_worker);
            for (auto& worker : verification_workers)
                worker.join();

            if (verification_error) {
                verify_span.fail(*verification_error, "verify_retained_payload_integrity");
                return std::unexpected(*verification_error);
            }
            retained_payload_verified_count += pending_retained_payloads.size();
            ++retained_payload_verification_batch_count;
            retained_payload_verification_max_workers =
                std::max(retained_payload_verification_max_workers, worker_count);
            verify_span.attribute("recode.storage.retained_payload.verification.verified_count",
                                  static_cast<std::int64_t>(pending_retained_payloads.size()));
            pending_retained_payloads.clear();
            pending_retained_payload_bytes = 0U;
            verify_span.result("verified");
            return {};
        };
        std::uint64_t offset{};
        while (offset < log_size) {
            const auto frame_start = offset;
            if (log_size - offset < frame_header_size_)
                return repair_incomplete_tail(frame_start);
            if (frame_start > std::numeric_limits<std::uint64_t>::max() - frame_header_size_)
                return fail_recovery("frame_offset_overflow", frame_start,
                                     core::Error::make(core::DiagnosticCode::event_corrupt,
                                                       "events.log frame offsets exceed the supported integer range"));
            input.clear();
            input.seekg(static_cast<std::streamoff>(frame_start), std::ios::beg);
            std::array<char, magic_.size()> frame_magic{};
            input.read(frame_magic.data(), static_cast<std::streamsize>(frame_magic.size()));
            if (!input)
                return fail_recovery("read_frame_magic", frame_start,
                                     core::Error::make(core::DiagnosticCode::io_failure,
                                                       "Unable to read an event-log frame header"));
            if (!std::equal(magic_.begin(), magic_.end(), frame_magic.begin()))
                return fail_recovery("frame_magic", frame_start,
                                     core::Error::make(core::DiagnosticCode::event_corrupt,
                                                       "events.log has an invalid frame magic"));
            const auto version = read_u32(input);
            const auto size = read_u64(input);
            const auto expected_checksum = read_u32(input);
            if (!version || !size || !expected_checksum)
                return fail_recovery("frame_header", frame_start,
                                     core::Error::make(core::DiagnosticCode::event_corrupt,
                                                       "events.log has a truncated frame header"));
            if (*version != format_version_)
                return fail_recovery(
                    "unsupported_frame_version", frame_start,
                    core::Error::make(
                        core::DiagnosticCode::unsupported,
                        "events.log uses unsupported frame version " + std::to_string(*version),
                        "Recreate the project from its primary inputs with the current runtime."));
            const auto payload_offset = frame_start + frame_header_size_;
            if (*size > maximum_event_frame_payload_bytes_)
                return fail_recovery("frame_size_limit", frame_start,
                                     core::Error::make(core::DiagnosticCode::event_corrupt,
                                                       "events.log declares a frame larger than the supported limit"));
            if (*size > log_size - payload_offset)
                return repair_incomplete_tail(frame_start);
            FrameLocation frame{frame_start, payload_offset, *size, *version, *expected_checksum, 0U, 0U, 0U, {}, {},
                                history_prefix_identity_};
            if (const auto checksum = verify_frame_checksum(input, frame); !checksum)
                return fail_recovery("frame_checksum_read", frame_start, checksum.error());
            input.clear();
            const auto consume = [&](core::events::EventEnvelope event,
                                     const EventLocation& location) -> core::Result<void> {
                if (event.payload_reference) {
                    const auto& reference = *event.payload_reference;
                    if (verify_retained_payloads_on_open_) {
                        if (!pending_retained_payloads.empty() &&
                            (pending_retained_payloads.size() >= maximum_retained_payload_verification_batch_count ||
                             reference.byte_length > retained_payload_verification_memory_budget_bytes -
                                                         pending_retained_payload_bytes)) {
                            if (const auto verified = verify_retained_payload_batch(); !verified) {
                                retained_payload_verification_error = verified.error();
                                return std::unexpected(verified.error());
                            }
                        }
                        pending_retained_payload_bytes += reference.byte_length;
                        pending_retained_payloads.push_back(reference);
                        if (pending_retained_payloads.size() >= maximum_retained_payload_verification_batch_count ||
                            pending_retained_payload_bytes >= retained_payload_verification_memory_budget_bytes) {
                            if (const auto verified = verify_retained_payload_batch(); !verified) {
                                retained_payload_verification_error = verified.error();
                                return std::unexpected(verified.error());
                            }
                        }
                    }
                    ++retained_payload_count;
                    retained_payload_bytes += reference.byte_length;
                }
                if (const auto sequence = validate_next_event(event); !sequence)
                    return std::unexpected(sequence.error());
                if (frame.event_count == 0U)
                    frame.first_sequence = event.global_sequence;
                if (frame.event_count != 0U && frame.last_project_id != event.project.value())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "An event-log commit frame contains more than one project identity"));
                frame.last_sequence = event.global_sequence;
                frame.last_project_id = event.project.value();
                frame.last_event_id = event.event_id.value();
                ++frame.event_count;
                if (const auto indexed = index_recovered_event(event, location, idempotency_index_candidates_examined,
                                                               idempotency_hash_collisions);
                    !indexed)
                    return std::unexpected(indexed.error());
                last_global_sequence_ = event.global_sequence;
                last_revision_by_project_.insert_or_assign(event.project.value(), event.global_sequence);
                ++event_count_;
                history_prefix_identity_ = extend_prefix_identity(history_prefix_identity_, event);
                frame.history_prefix_identity = history_prefix_identity_;
                sequence_exhausted_ = event.global_sequence == std::numeric_limits<std::uint64_t>::max();
                next_sequence_ = sequence_exhausted_ ? event.global_sequence : event.global_sequence + 1U;
                return {};
            };
            const auto decoded = decode_frame_events(input, frame, consume);
            if (!decoded) {
                if (retained_payload_verification_error)
                    return fail_recovery("retained_payload_integrity", frame_start,
                                         *retained_payload_verification_error);
                return fail_recovery("batch_decode", frame_start, decoded.error());
            }
            if (frame.event_count == 0U)
                return fail_recovery("empty_frame", frame_start,
                                     core::Error::make(core::DiagnosticCode::event_corrupt,
                                                       "events.log contains an empty physical event frame"));
            frames_.push_back(frame);
            offset = payload_offset + *size;
            ++frame_count;
            ++batch_frame_count;
        }

        if (const auto verified = verify_retained_payload_batch(); !verified)
            return fail_recovery("retained_payload_integrity", log_size, verified.error());
        span.attribute("recode.event_store.recovery.retained_payload_verified_count",
                       static_cast<std::int64_t>(retained_payload_verified_count));
        span.attribute("recode.event_store.recovery.retained_payload_verification_batch_count",
                       static_cast<std::int64_t>(retained_payload_verification_batch_count));
        span.attribute("recode.event_store.recovery.retained_payload_verification_max_workers",
                       static_cast<std::int64_t>(retained_payload_verification_max_workers));
        span.attribute("recode.event_store.recovery.retained_payload_verification_memory_budget_bytes",
                       static_cast<std::int64_t>(retained_payload_verification_memory_budget_bytes));
        const auto last_sequence = last_global_sequence_;
        span.attribute("recode.event_store.recovery.frame_count", static_cast<std::int64_t>(frame_count));
        span.attribute("recode.event_store.recovery.batch_frame_count",
                       static_cast<std::int64_t>(batch_frame_count));
        span.attribute("recode.event_store.recovery.event_count", static_cast<std::int64_t>(event_count_));
        span.attribute("recode.event_store.recovery.retained_payload_count",
                       static_cast<std::int64_t>(retained_payload_count));
        span.attribute("recode.event_store.recovery.retained_payload_bytes",
                       static_cast<std::int64_t>(retained_payload_bytes));
        span.attribute("recode.event_store.recovery.idempotency_index_entry_count",
                       static_cast<std::int64_t>(idempotency_index_.size()));
        span.attribute("recode.event_store.recovery.idempotency_index_candidates_examined",
                       static_cast<std::int64_t>(idempotency_index_candidates_examined));
        span.attribute("recode.event_store.recovery.idempotency_hash_collisions",
                       static_cast<std::int64_t>(idempotency_hash_collisions));
        span.attribute("recode.event_store.recovery.last_sequence", static_cast<std::int64_t>(last_sequence));
        if (const auto fingerprint = current_file_fingerprint()) {
            std::lock_guard lock{frame_checksum_cache_mutex_};
            synchronize_frame_checksum_cache_locked(*fingerprint);
            const auto retained_frame_count = std::min(frames_.size(), verified_frame_cache_capacity_);
            const auto first_retained_frame = frames_.size() - retained_frame_count;
            for (std::size_t index = first_retained_frame; index < frames_.size(); ++index)
                cache_verified_frame_locked(frames_[index].frame_offset);
            // Recovery verified every indexed frame above. Retain its fingerprint instead of another project-sized
            // offset set; the existing bounded cache still covers the most recent frames.
            all_indexed_frames_checksum_verified_ = true;
            span.attribute("recode.event_store.recovery.checksum_cache_seeded_frame_count",
                           static_cast<std::int64_t>(retained_frame_count));
            span.attribute("recode.event_store.recovery.checksum_all_indexed_frames_verified", true);
        }
        span.result("recovered");
        telemetry::log(telemetry::Severity::info, "event_store", "Project event history recovered",
                       std::array{telemetry::Field{"recode.event_store.recovery.frame_count",
                                                   static_cast<std::int64_t>(frame_count)},
                                  telemetry::Field{"recode.event_store.recovery.batch_frame_count",
                                                   static_cast<std::int64_t>(batch_frame_count)},
                                  telemetry::Field{"recode.event_store.recovery.event_count",
                                                   static_cast<std::int64_t>(event_count_)},
                                  telemetry::Field{"recode.event_store.recovery.retained_payload_count",
                                                   static_cast<std::int64_t>(retained_payload_count)},
                                  telemetry::Field{"recode.event_store.recovery.retained_payload_bytes",
                                                   static_cast<std::int64_t>(retained_payload_bytes)},
                                  telemetry::Field{"recode.event_store.recovery.idempotency_index_entry_count",
                                                   static_cast<std::int64_t>(idempotency_index_.size())},
                                  telemetry::Field{"recode.event_store.recovery.idempotency_index_candidates_examined",
                                                   static_cast<std::int64_t>(idempotency_index_candidates_examined)},
                                  telemetry::Field{"recode.event_store.recovery.idempotency_hash_collisions",
                                                   static_cast<std::int64_t>(idempotency_hash_collisions)},
                                  telemetry::Field{"recode.event_store.recovery.last_sequence",
                                                   static_cast<std::int64_t>(last_sequence)}});
        return {};
    }

    /// Confirms an idempotency retry names the same event content as the original committed event.
    /// @param draft Proposed event whose idempotency key may already exist.
    /// @param event Previously committed event found by that key.
    /// @return True when immutable event identity and payload are unchanged.
    [[nodiscard]] static bool draft_matches_event(const core::events::EventDraft& draft,
                                                  const core::events::EventEnvelope& event) {
        return draft.project == event.project && draft.aggregate_kind == event.aggregate_kind &&
               draft.aggregate_id == event.aggregate_id && draft.event_type == event.event_type &&
               draft.schema_version == event.schema_version && draft.payload == event.payload;
    }

    /// Restores the exact payload bytes from their verified retained reference before projection or query use.
    /// @param event Decoded committed event whose external payload may not yet be hydrated.
    /// @return Success for inline data or verified referenced bytes; corruption if committed closure is incomplete.
    [[nodiscard]] core::Result<void> hydrate_retained_payload(core::events::EventEnvelope& event) const {
        if (!event.payload_reference)
            return {};
        auto bytes = blob_store_->read(*event.payload_reference);
        if (!bytes)
            return std::unexpected(bytes.error());
        if (bytes->size() != event.payload_length)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::event_corrupt,
                                  "A retained event payload length disagrees with its committed reference"));
        event.payload = std::move(*bytes);
        return {};
    }

    /// Encodes only newly committed event ordinals as one size-capped frame payload.
    /// @param events Result envelopes in caller order, including any idempotent duplicates.
    /// @param event_indices Ordinals of the new envelopes that must be written to this frame.
    /// @return Length-delimited batch bytes, or a resource diagnostic before the frame limit is exceeded.
    [[nodiscard]] static core::Result<std::string>
    encode_batch(std::span<const core::events::EventEnvelope> events, std::span<const std::size_t> event_indices) {
        if (event_indices.empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "An event batch frame cannot be empty"));
        std::string payload;
        append_u64(payload, event_indices.size());
        for (const auto event_index : event_indices) {
            if (event_index >= events.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "An event batch index is outside its staged result"));
            const auto& event = events[event_index];
            const auto encoded = EventCodec::encode(event);
            if (encoded.size() > maximum_encoded_event_bytes_ ||
                payload.size() > core::contracts::maximum_event_batch_encoded_bytes - sizeof(std::uint64_t) ||
                encoded.size() > core::contracts::maximum_event_batch_encoded_bytes - payload.size() -
                                     sizeof(std::uint64_t))
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "An event batch exceeds the supported encoded frame size",
                                                         "Reduce event metadata or publish the operation in smaller chunks."));
            append_u64(payload, encoded.size());
            payload.append(encoded);
        }
        return payload;
    }

    /// Rejects an event whose global sequence is duplicate or out of order during recovery.
    /// @param event Envelope recovered from one physical frame.
    /// @return Success when the global event order remains strictly increasing.
    [[nodiscard]] core::Result<void> validate_next_event(const core::events::EventEnvelope& event) const {
        if (event.global_sequence == 0U || event.global_sequence <= last_global_sequence_ ||
            (last_global_sequence_ != std::numeric_limits<std::uint64_t>::max() &&
             event.global_sequence != last_global_sequence_ + 1U))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log event sequence is duplicate, out of order, or discontinuous"));
        return {};
    }

    /// Restores the previous file size after a failed physical batch write.
    /// @param original_size Byte size observed immediately before writing the new frame.
    /// @return Success after truncation or an I/O diagnostic if rollback cannot be guaranteed.
    [[nodiscard]] core::Result<void> rollback_incomplete_append(std::uintmax_t original_size) const {
        std::error_code error;
        std::filesystem::resize_file(path_, original_size, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "A failed event append could not be rolled back",
                                                     "Close the project and recover events.log before retrying."));
        return {};
    }

    /// Truncates an incomplete final frame and retains all preceding events.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] core::Result<void> truncate_tail(std::uint64_t offset) {
        std::error_code error;
        std::filesystem::resize_file(path_, offset, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to truncate an incomplete events.log tail"));
        return {};
    }

    /// Writes one framed payload with magic/version/size/checksum metadata and deterministic failure checkpoints.
    /// @param output Output stream that receives the encoded batch bytes.
    /// @param payload Encoded logical commit protected by the outer frame checksum.
    /// @param event_checksum Checksum stored in the framed event record.
    /// @param version Physical frame schema version written to the header.
    /// @param fault_injector Optional callback for test-only append-boundary failures.
    /// @return Whether every header and payload byte was accepted by the output stream.
    [[nodiscard]] static bool write_frame(std::ofstream& output, std::string_view payload, std::uint32_t event_checksum,
                                          std::uint32_t version, const EventLogAppendFaultInjector& fault_injector) {
        output.write(magic_.data(), static_cast<std::streamsize>(magic_.size()));
        write_u32(output, version);
        write_u64(output, payload.size());
        write_u32(output, event_checksum);
        if (!output || flush_fault_checkpoint(output, fault_injector, EventLogAppendFaultPoint::after_frame_header))
            return false;

        // Splitting the payload gives tests a stable boundary inside a logical batch without changing frame bytes.
        const auto prefix_size = std::max<std::size_t>(1U, payload.size() / 2U);
        output.write(payload.data(), static_cast<std::streamsize>(prefix_size));
        if (!output ||
            flush_fault_checkpoint(output, fault_injector, EventLogAppendFaultPoint::after_batch_payload_prefix))
            return false;
        output.write(payload.data() + prefix_size, static_cast<std::streamsize>(payload.size() - prefix_size));
        return static_cast<bool>(output);
    }

    /// Flushes a test-observed frame prefix to the operating-system file handle before invoking its fault callback.
    /// @param output Stream that currently holds a partial logical frame.
    /// @param fault_injector Optional observer that names a deterministic write boundary.
    /// @param point Boundary reached after the current frame prefix was written.
    /// @return True when flushing failed or the callback requests an in-process append failure.
    [[nodiscard]] static bool flush_fault_checkpoint(std::ofstream& output,
                                                     const EventLogAppendFaultInjector& fault_injector,
                                                     EventLogAppendFaultPoint point) {
        // The real process-crash fixture must leave a reproducible torn tail in the OS cache. Ordinary opens have no
        // callback and retain the single end-of-frame flush path; this intermediate flush is not a device durability
        // barrier and must not be presented as a power-loss simulation.
        if (!fault_injector)
            return false;
        output.flush();
        return !output || should_inject_fault(fault_injector, point);
    }

    /// Invokes the optional test hook and treats hook exceptions as an injected boundary failure.
    /// @param fault_injector Callback associated with the event-log instance.
    /// @param point Exact write boundary currently reached by the append operation.
    /// @return Whether the caller should fail before commit or report a lost acknowledgement after commit.
    [[nodiscard]] static bool should_inject_fault(const EventLogAppendFaultInjector& fault_injector,
                                                  EventLogAppendFaultPoint point) noexcept {
        if (!fault_injector)
            return false;
        try {
            return fault_injector(point);
        } catch (...) {
            // A test callback must not escape the storage contract or bypass the append rollback path.
            return true;
        }
    }

    /// Appends a little-endian unsigned 64-bit value to a batch payload.
    /// @param output Batch payload currently being assembled.
    /// @param value Unsigned 64-bit count or member length to append.
    static void append_u64(std::string& output, std::uint64_t value) {
        for (std::size_t index = 0; index < sizeof(value); ++index)
            output.push_back(static_cast<char>((value >> (index * 8)) & 0xffU));
    }

    /// Writes a little-endian unsigned 32-bit frame value.
    /// @param output Output stream that receives the encoded text.
    /// @param value Unsigned 32-bit frame value to write in little-endian order.
    static void write_u32(std::ofstream& output, std::uint32_t value) {
        for (std::size_t index = 0; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8)) & 0xffU));
    }

    /// Writes a little-endian unsigned 64-bit frame value.
    /// @param output Output stream that receives the encoded text.
    /// @param value Unsigned 64-bit frame value to write in little-endian order.
    static void write_u64(std::ofstream& output, std::uint64_t value) {
        for (std::size_t index = 0; index < sizeof(value); ++index)
            output.put(static_cast<char>((value >> (index * 8)) & 0xffU));
    }

    /// Format signature used to identify the resource contents.
    static constexpr std::string_view magic_ = "NGHEVT01";
    /// Version of the serialized event or resource format.
    /// Current frame version that stores an entire logical commit as one physical record.
    static constexpr std::uint32_t format_version_{storage::format_versions::event_log_frame};
    /// Caps total v2 payload bytes so malformed headers cannot trigger unbounded decoding or checksum work.
    static constexpr std::uint64_t maximum_event_frame_payload_bytes_{1ULL << 40U};
    /// Caps one decoded event while retaining room for metadata beside the supported 64 MiB event body.
    static constexpr std::uint64_t maximum_encoded_event_bytes_{128ULL * 1024ULL * 1024ULL};
    /// Fixed encoded header size shared by writer, scanner, and offset validation.
    static constexpr std::uint64_t frame_header_size_{magic_.size() + sizeof(std::uint32_t) + sizeof(std::uint64_t) +
                                                       sizeof(std::uint32_t)};
    /// FNV-1a checksum seed used by the existing framed-log format.
    static constexpr std::uint32_t checksum_seed_{2166136261U};
    /// Filesystem path used by the operation.
    std::filesystem::path path_;
    /// Optional deterministic failure hook used by storage tests; empty in normal project opens.
    EventLogAppendFaultInjector fault_injector_;
    /// Content-addressed store used to resolve all referenced payloads before history is exposed.
    std::shared_ptr<storage::RetainedBlobStore> blob_store_;
    /// Persistent event-ID and idempotency lookups supplied by the already-open SQLite projection.
    std::weak_ptr<core::contracts::IEventLogIndex> projection_index_;
    /// Project identity that scopes the optional SQLite event-history index.
    std::optional<core::ProjectId> indexed_project_;
    /// Maximum event payload size retained inline in each physical event envelope.
    std::size_t inline_payload_limit_bytes_{};
    /// Optional deterministic collision hook used only by storage correctness tests.
    EventLogIdempotencyHashOverrideForTesting idempotency_hash_override_for_testing_;
    /// Whether the initial frame scan also reads every referenced blob; point reads always verify independently.
    bool verify_retained_payloads_on_open_{true};
    /// Writer lock; immutable identity/frame indexes permit concurrent readers.
    mutable std::shared_mutex mutex_;
    /// Separate mutex protects the small frame-checksum cache shared by event readers.
    mutable std::mutex frame_checksum_cache_mutex_;
    /// At most 256 verified frame offsets are retained; memory stays constant as history grows.
    static constexpr std::size_t verified_frame_cache_capacity_{256U};
    mutable std::optional<EventFileFingerprint> frame_checksum_cache_fingerprint_;
    mutable std::unordered_set<std::uint64_t> verified_frame_offsets_;
    mutable std::deque<std::uint64_t> verified_frame_fifo_;
    /// True after full recovery verification, preserved only across this store's trusted append-only writes.
    mutable bool all_indexed_frames_checksum_verified_{};
    /// At most one cold verifier per frame; entries live only while bounded concurrent readers are using them.
    mutable std::unordered_map<std::uint64_t, std::shared_ptr<FrameChecksumFlight>> frame_checksum_flights_;
    /// Separate bounded LRU for verified immutable function snapshots reused by source and decompiler paths.
    mutable std::mutex function_event_cache_mutex_;
    /// At most 8 MiB or 4,096 events are retained; individual event envelopes above 64 KiB are not admitted.
    static constexpr std::size_t maximum_function_event_cache_bytes_{8U * 1024U * 1024U};
    static constexpr std::size_t maximum_function_event_cache_entries_{4'096U};
    static constexpr std::size_t maximum_function_event_cache_entry_bytes_{64U * 1024U};
    /// Limits cache lookup and admission to the same bounded batch size used by prototype lookups.
    static constexpr std::size_t maximum_cached_function_event_batch_size_{64U};
    mutable std::optional<EventFileFingerprint> function_event_cache_fingerprint_;
    mutable std::unordered_map<std::string, FunctionEventCacheSlot> function_event_cache_;
    mutable std::list<std::string> function_event_cache_lru_;
    mutable std::size_t function_event_cache_bytes_{};
    /// Separate mutex protects the bounded lazy offset cache used for point reads inside large frames.
    mutable std::mutex frame_member_offset_cache_mutex_;
    /// At most 8 MiB of event offsets across 32 frames is retained; entries are evicted in LRU order.
    static constexpr std::size_t maximum_frame_member_offset_cache_bytes_{8U * 1024U * 1024U};
    static constexpr std::size_t maximum_frame_member_offset_cache_frames_{32U};
    mutable std::list<FrameMemberOffsetIndex> frame_member_offset_cache_;
    mutable std::size_t frame_member_offset_cache_bytes_{};
    /// Striped first-access locks prevent concurrent workers from scanning the same frame repeatedly.
    mutable std::array<std::mutex, 64U> frame_member_offset_build_locks_;
    /// Rolling SHA-256 identity for the complete committed event-log prefix after the last indexed frame.
    std::string history_prefix_identity_{empty_prefix_identity()};
    /// Compact physical-frame metadata used to seek history without retaining decoded envelopes.
    std::vector<FrameLocation> frames_;
    /// Durable head copied from SQLite when the full event log is skipped on an indexed existing-project open.
    std::optional<core::contracts::EventHistoryPosition> projection_history_head_;
    /// Indicates frames_ was populated from bounded frame headers rather than full event decoding/checksum recovery.
    bool projection_header_indexed_{};
    /// Last global event sequence observed for each project identity.
    std::unordered_map<std::string, std::uint64_t> last_revision_by_project_;
    /// Last globally committed sequence used to enforce append order.
    std::uint64_t last_global_sequence_{};
    /// Stable event identities mapped to verified current-log offsets for exact detail lookup.
    EventIdIndex event_id_index_;
    /// Project/key hash buckets pointing to encoded event bytes; full strings remain the equality authority.
    IdempotencyIndex idempotency_index_;
    /// Sequence number assigned to the next appended event.
    std::uint64_t next_sequence_{1};
    /// Records that the highest representable sequence has already been committed.
    bool sequence_exhausted_{};
    /// Count used for bounded telemetry without retaining one full envelope per history event.
    std::size_t event_count_{};
    /// Whether the event log has been closed to further appends.
    bool closed_{};
};

} // namespace recode::runtime::event_store
