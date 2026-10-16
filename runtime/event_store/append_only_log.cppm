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

/// Collects optional persistence fault seams and the maximum event payload kept inline in events.log.
struct AppendOnlyLogOptions final {
    /// Optional deterministic event-frame failure hook; empty in normal project opens.
    EventLogAppendFaultInjector append_fault_injector;
    /// Optional deterministic retained-payload failure hook used by storage tests.
    storage::RetainedBlobFaultInjector retained_blob_fault_injector;
    /// Optional test-only hash override; an empty function selects the production full-width string hasher.
    EventLogIdempotencyHashOverrideForTesting idempotency_hash_override_for_testing;
    /// Payloads larger than this byte count are retained by digest beside the event log.
    std::size_t inline_payload_limit_bytes{1024U * 1024U};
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

    /// Opens a log with only the legacy append-frame fault observer configured.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param fault_injector Optional deterministic test hook; an empty hook preserves ordinary frame behavior.
    /// @return Recovered append-only log or a storage diagnostic.
    [[nodiscard]] static core::Result<std::shared_ptr<AppendOnlyLog>> open(std::filesystem::path path,
                                                                           EventLogAppendFaultInjector fault_injector) {
        AppendOnlyLogOptions options;
        options.append_fault_injector = std::move(fault_injector);
        return open(std::move(path), std::move(options));
    }

    /// Opens an event log and verifies every retained payload referenced by its committed records.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param options Inline threshold and optional deterministic persistence fault hooks.
    /// @return Recovered append-only log or a storage diagnostic.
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
                                                             std::move(options.idempotency_hash_override_for_testing)));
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
        const auto append_started = std::chrono::steady_clock::now();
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
        const auto previous = records_.empty() ? 0 : records_.back().global_sequence;
        span.attribute("recode.project.revision.before", static_cast<std::int64_t>(previous));
        core::contracts::AppendResult result{core::Revision{previous}, core::Revision{previous}, {}};
        std::vector<core::events::EventEnvelope> staged_events;
        IdempotencyIndex staged_idempotency_index;
        staged_idempotency_index.reserve(drafts.size());
        // Preserve the caller's draft ordering while recording which staged event supplies post-blob metadata.
        std::vector<std::optional<std::size_t>> result_staged_event_indices;
        result_staged_event_indices.reserve(drafts.size());
        auto staged_next_sequence = next_sequence_;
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
            const auto duplicate_index = find_idempotency_candidate(
                records_, idempotency_index_, project, draft.idempotency_key, idempotency_index_candidates_examined,
                idempotency_hash_collisions);
            if (duplicate_index) {
                const auto& duplicate = records_[*duplicate_index];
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
                result.batch.events.push_back(duplicate);
                result_staged_event_indices.emplace_back(std::nullopt);
                committed_sequence = std::max(committed_sequence, duplicate.global_sequence);
                continue;
            }
            const auto staged_duplicate_index = find_idempotency_candidate(
                staged_events, staged_idempotency_index, project, draft.idempotency_key,
                idempotency_index_candidates_examined, idempotency_hash_collisions);
            if (staged_duplicate_index) {
                const auto& staged_duplicate = staged_events[*staged_duplicate_index];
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
            core::events::EventEnvelope event;
            event.event_id = core::EventId{core::make_identifier("event", staged_next_sequence)};
            event.global_sequence = staged_next_sequence++;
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
            result.batch.events.push_back(event);
            result_staged_event_indices.emplace_back(staged_events.size());
            committed_sequence = std::max(committed_sequence, event.global_sequence);
            if (!event.idempotency_key.empty())
                staged_idempotency_index.emplace(idempotency_hash(project, event.idempotency_key), staged_events.size());
            staged_events.push_back(std::move(event));
        }
        span.attribute("recode.event_store.append.draft_classification_ms",
                       static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                     std::chrono::steady_clock::now() - draft_classification_started)
                                                     .count()));
        if (telemetry::enabled(telemetry::Severity::trace, "event_store")) {
            constexpr std::size_t maximum_sequence_samples = 16U;
            const auto sample_count = std::min(staged_events.size(), maximum_sequence_samples);
            for (std::size_t index = 0; index < sample_count; ++index) {
                if (!sequence_samples.empty())
                    sequence_samples.push_back(',');
                sequence_samples.append(staged_events[index].event_type);
                sequence_samples.push_back('@');
                sequence_samples.append(std::to_string(staged_events[index].global_sequence));
            }
            sequence_samples_suppressed = staged_events.size() - sample_count;
            span.attribute("recode.event_store.append.sequence_samples", sequence_samples);
            span.attribute("recode.event_store.append.sequence_sample_limit",
                           static_cast<std::int64_t>(maximum_sequence_samples));
            span.attribute("recode.event_store.append.sequence_samples_suppressed_count",
                           static_cast<std::int64_t>(sequence_samples_suppressed));
        }
        const auto duplicate_event_count = existing_duplicate_count + in_batch_duplicate_count;

        if (!staged_events.empty()) {
            const auto original_record_count = records_.size();
            if (staged_events.size() > records_.max_size() - original_record_count ||
                staged_idempotency_index.size() > idempotency_index_.max_size() - idempotency_index_.size())
                return fail_append("reserve_idempotency_index",
                                   core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The event batch exceeds the supported in-memory index size"));

            // Reserve all post-flush structures before the durability boundary so index allocation cannot strand a
            // committed frame without a live lookup entry. Geometric record growth keeps reserve work amortized.
            const auto required_record_count = original_record_count + staged_events.size();
            if (required_record_count > records_.capacity()) {
                const auto maximum = records_.max_size();
                const auto geometric_capacity = records_.capacity() > maximum / 2U
                                                    ? maximum
                                                    : std::max<std::size_t>(1U, records_.capacity() * 2U);
                records_.reserve(std::max(required_record_count, geometric_capacity));
            }
            const auto required_index_count = idempotency_index_.size() + staged_idempotency_index.size();
            idempotency_index_.reserve(required_index_count);
            // The local map keeps staged ordinals compact while drafts are classified; convert them to stable log
            // ordinals once the locked writer's pre-append record count is known.
            for (auto& candidate : staged_idempotency_index)
                candidate.second += original_record_count;

            // Validate the whole command first; otherwise a later conflict could leave a needless retained blob.
            const auto retained_payload_started = std::chrono::steady_clock::now();
            for (auto& event : staged_events) {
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
            // Mirror retained-payload metadata by staged ordinal; a nested ID search here would reintroduce quadratic
            // work for large unique batches after the idempotency lookup itself had become constant-time.
            for (std::size_t result_index = 0; result_index < result_staged_event_indices.size(); ++result_index)
                if (result_staged_event_indices[result_index])
                    result.batch.events[result_index] = staged_events[*result_staged_event_indices[result_index]];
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
            const auto batch_encoding_started = std::chrono::steady_clock::now();
            const auto batch_payload = encode_batch(staged_events);
            span.attribute("recode.event_store.append.batch_encoding_ms",
                           static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                         std::chrono::steady_clock::now() - batch_encoding_started)
                                                         .count()));
            if (!batch_payload)
                return fail_append("encode_batch", batch_payload.error());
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
            // A post-flush callback models an acknowledgement lost after the complete frame crossed the stream
            // boundary. Preserve its committed identities and report pending publication; rolling it back could
            // destroy history that a retry or recovery reader is already entitled to observe.
            const bool append_acknowledgement_lost =
                should_inject_fault(fault_injector_, EventLogAppendFaultPoint::after_commit_flush);
            records_.insert(records_.end(), std::make_move_iterator(staged_events.begin()),
                            std::make_move_iterator(staged_events.end()));
            idempotency_index_.merge(staged_idempotency_index);
            next_sequence_ = staged_next_sequence;
            span.attribute("recode.event_store.append.commit_state", "stream_flushed_and_indexed");
            span.attribute("recode.event_store.append.durability", "stream_flush_only");
            span.attribute("recode.event_store.append.new_event_count", static_cast<std::int64_t>(staged_events.size()));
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
        span.attribute("recode.event_store.append.new_event_count", static_cast<std::int64_t>(staged_events.size()));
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
        span.attribute("recode.event_store.append.durability", staged_events.empty() ? "no_new_frame" : "stream_flush_only");
        span.result(history_advanced ? (duplicate_event_count == 0U ? "appended" : "appended_with_duplicates")
                                     : (duplicate_event_count == 0U ? "empty" : "idempotent_replay"));
        // Release the serialized append lane before the structured record touches the SDK logger.
        lock.unlock();
        telemetry::log(telemetry::Severity::debug, "event_store", "Event-log append completed",
                       std::array{telemetry::Field{"recode.project.id", project.value()},
                                  telemetry::Field{"recode.event_store.append.input_draft_count",
                                                   static_cast<std::int64_t>(drafts.size())},
                                  telemetry::Field{"recode.event_store.append.new_event_count",
                                                   static_cast<std::int64_t>(staged_events.size())},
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
                                                   std::string{staged_events.empty() ? "no_new_frame"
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
        std::scoped_lock lock(mutex_);
        core::contracts::EventStream stream;
        std::size_t inspected_count{};
        std::uint64_t copied_payload_bytes{};
        // Append and recovery retain strict global-sequence order, so tail reads should binary-search once rather than
        // scan unrelated older project history on every incremental retry.
        const auto first_candidate = std::lower_bound(
            records_.begin(), records_.end(), from.value,
            // Compare only the monotonic ordering key to find the first candidate sequence.
            [](const core::events::EventEnvelope& event, std::uint64_t sequence) {
                return event.global_sequence < sequence;
            });
        for (auto iterator = first_candidate; iterator != records_.end(); ++iterator) {
            const auto& event = *iterator;
            ++inspected_count;
            if (event.project == project) {
                stream.events.push_back(event);
                copied_payload_bytes += event.payload.size();
            }
        }
        span.attribute("recode.event_store.read.records_inspected", static_cast<std::int64_t>(inspected_count));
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

    /// Returns the last event sequence for a project.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] core::Result<core::Revision> last_revision(const core::ProjectId& project) const override {
        std::scoped_lock lock(mutex_);
        for (auto iterator = records_.rbegin(); iterator != records_.rend(); ++iterator)
            if (iterator->project == project)
                return core::Revision{iterator->global_sequence};
        return core::Revision{0};
    }

    /// Flushes the physical log after validating that it can be opened.
    [[nodiscard]] core::Result<void> flush() override {
        telemetry::Span span{"event_store.flush", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "event_store"};
        std::scoped_lock lock(mutex_);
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
        std::scoped_lock lock(mutex_);
        if (closed_)
            return;
        closed_ = true;
    }

    /// Returns the physical event-log path.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Maps a hash bucket to one or more committed-record ordinals; exact keys are checked after lookup.
    using IdempotencyIndex = std::unordered_multimap<std::size_t, std::size_t>;

    /// Stores the path and payload store while deferring log validation to `recover`.
    /// @param path Filesystem path of the selected artifact or resource.
    /// @param fault_injector Test hook invoked at named append boundaries.
    /// @param blob_store Project-local content-addressed storage for external event payloads.
    /// @param inline_payload_limit_bytes Maximum payload size stored directly in event frames.
    /// @param hash_override Optional deterministic collision injection used only by storage tests.
    AppendOnlyLog(std::filesystem::path path, EventLogAppendFaultInjector fault_injector,
                  std::shared_ptr<storage::RetainedBlobStore> blob_store, std::size_t inline_payload_limit_bytes,
                  EventLogIdempotencyHashOverrideForTesting hash_override)
        : path_(std::move(path)), fault_injector_(std::move(fault_injector)), blob_store_(std::move(blob_store)),
          inline_payload_limit_bytes_(inline_payload_limit_bytes),
          idempotency_hash_override_for_testing_(std::move(hash_override)) {}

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

    /// Finds an exact project/key match among candidates and counts hash collisions for telemetry.
    /// @param events Stable event range addressed by the candidate ordinals.
    /// @param index Hash-to-ordinal accelerator corresponding to `events`.
    /// @param project Project identity whose scope participates in key equality.
    /// @param idempotency_key Full producer key that must match exactly after hashing.
    /// @param candidates_examined Counter for entries visited in the selected hash bucket.
    /// @param hash_collisions Counter for bucket entries whose full project/key differs.
    /// @return Earliest exact match to preserve the old `find_if(records_)` selection order, or no match.
    [[nodiscard]] std::optional<std::size_t>
    find_idempotency_candidate(std::span<const core::events::EventEnvelope> events, const IdempotencyIndex& index,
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

    /// Adds the first recovered event for a project/key pair to the rebuilt accelerator.
    /// @param record_index Stable vector ordinal of an event already appended to `records_`.
    /// @param candidates_examined Recovery counter for inspected same-hash entries.
    /// @param hash_collisions Recovery counter for unrelated full keys sharing a hash bucket.
    void index_recovered_event(std::size_t record_index, std::size_t& candidates_examined,
                               std::size_t& hash_collisions) {
        const auto& event = records_[record_index];
        if (event.idempotency_key.empty())
            return;
        if (find_idempotency_candidate(records_, idempotency_index_, event.project, event.idempotency_key,
                                       candidates_examined, hash_collisions))
            return;
        idempotency_index_.emplace(idempotency_hash(event.project, event.idempotency_key), record_index);
    }

    /// Reads complete frames and truncates only an incomplete final frame.
    [[nodiscard]] core::Result<void> recover() {
        telemetry::Span span{"event_store.recover", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "event_store"};
        span.attribute("recode.event_store.file_name", "events.log");
        std::size_t frame_count{};
        std::size_t legacy_frame_count{};
        std::size_t batch_frame_count{};
        std::size_t retained_payload_count{};
        std::uint64_t retained_payload_bytes{};
        std::size_t idempotency_index_candidates_examined{};
        std::size_t idempotency_hash_collisions{};
        const auto fail_recovery = [&](std::string_view stage, std::size_t offset,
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
        std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
        span.attribute("recode.event_store.recovery.existing_log", true);
        span.attribute("recode.event_store.recovery.bytes_scanned", static_cast<std::int64_t>(bytes.size()));
        const auto repair_incomplete_tail = [&](std::size_t frame_start) -> core::Result<void> {
            const auto truncated_bytes = bytes.size() - frame_start;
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
                                                       static_cast<std::int64_t>(records_.size())}});
            return {};
        };
        std::size_t offset{};
        while (offset < bytes.size()) {
            const auto frame_start = offset;
            if (bytes.size() - offset <
                magic_.size() + sizeof(std::uint32_t) + sizeof(std::uint64_t) + sizeof(std::uint32_t))
                return repair_incomplete_tail(frame_start);
            if (!std::equal(magic_.begin(), magic_.end(), bytes.begin() + static_cast<std::ptrdiff_t>(offset)))
                return fail_recovery("frame_magic", frame_start,
                                     core::Error::make(core::DiagnosticCode::event_corrupt,
                                                       "events.log has an invalid frame magic"));
            offset += magic_.size();
            const auto version = read_u32(bytes, offset);
            const auto size = read_u64(bytes, offset);
            const auto expected_checksum = read_u32(bytes, offset);
            if (!version || !size || !expected_checksum ||
                (*version != legacy_event_format_version_ && *version != format_version_))
                return fail_recovery("frame_header", frame_start,
                                     core::Error::make(core::DiagnosticCode::event_corrupt,
                                                       "events.log has an unsupported or truncated frame header"));
            if (*size > bytes.size() - offset)
                return repair_incomplete_tail(frame_start);
            const std::string payload(reinterpret_cast<const char*>(bytes.data() + offset),
                                      static_cast<std::size_t>(*size));
            offset += static_cast<std::size_t>(*size);
            if (core::events::checksum(payload) != *expected_checksum)
                return fail_recovery("frame_checksum", frame_start,
                                     core::Error::make(core::DiagnosticCode::event_corrupt,
                                                       "events.log contains a checksum failure"));
            ++frame_count;
            if (*version == legacy_event_format_version_) {
                ++legacy_frame_count;
                auto decoded = EventCodec::decode(payload);
                if (!decoded)
                    return fail_recovery("legacy_event_decode", frame_start, decoded.error());
                decoded->checksum = *expected_checksum;
                if (decoded->payload_reference) {
                    ++retained_payload_count;
                    retained_payload_bytes += decoded->payload_reference->byte_length;
                }
                if (const auto hydrated = hydrate_retained_payload(*decoded); !hydrated)
                    return fail_recovery("retained_payload_verify", frame_start, hydrated.error());
                if (const auto sequence = validate_next_event(*decoded); !sequence)
                    return fail_recovery("event_sequence", frame_start, sequence.error());
                records_.push_back(std::move(*decoded));
                index_recovered_event(records_.size() - 1U, idempotency_index_candidates_examined,
                                      idempotency_hash_collisions);
                next_sequence_ = records_.back().global_sequence + 1U;
            } else {
                ++batch_frame_count;
                auto decoded_batch = decode_batch(payload);
                if (!decoded_batch)
                    return fail_recovery("batch_decode", frame_start, decoded_batch.error());
                for (auto& event : *decoded_batch) {
                    if (event.payload_reference) {
                        ++retained_payload_count;
                        retained_payload_bytes += event.payload_reference->byte_length;
                    }
                    if (const auto hydrated = hydrate_retained_payload(event); !hydrated)
                        return fail_recovery("retained_payload_verify", frame_start, hydrated.error());
                    if (const auto sequence = validate_next_event(event); !sequence)
                        return fail_recovery("event_sequence", frame_start, sequence.error());
                    records_.push_back(std::move(event));
                    index_recovered_event(records_.size() - 1U, idempotency_index_candidates_examined,
                                          idempotency_hash_collisions);
                    next_sequence_ = records_.back().global_sequence + 1U;
                }
            }
        }
        const auto last_sequence = records_.empty() ? 0U : records_.back().global_sequence;
        span.attribute("recode.event_store.recovery.frame_count", static_cast<std::int64_t>(frame_count));
        span.attribute("recode.event_store.recovery.legacy_frame_count",
                       static_cast<std::int64_t>(legacy_frame_count));
        span.attribute("recode.event_store.recovery.batch_frame_count",
                       static_cast<std::int64_t>(batch_frame_count));
        span.attribute("recode.event_store.recovery.event_count", static_cast<std::int64_t>(records_.size()));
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
        span.result("recovered");
        telemetry::log(telemetry::Severity::info, "event_store", "Project event history recovered",
                       std::array{telemetry::Field{"recode.event_store.recovery.frame_count",
                                                   static_cast<std::int64_t>(frame_count)},
                                  telemetry::Field{"recode.event_store.recovery.legacy_frame_count",
                                                   static_cast<std::int64_t>(legacy_frame_count)},
                                  telemetry::Field{"recode.event_store.recovery.batch_frame_count",
                                                   static_cast<std::int64_t>(batch_frame_count)},
                                  telemetry::Field{"recode.event_store.recovery.event_count",
                                                   static_cast<std::int64_t>(records_.size())},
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

    /// Encodes a complete event batch as one bounded frame payload.
    /// @param events Ordered new event envelopes that share one append operation.
    /// @return Length-delimited batch bytes, or a resource diagnostic when the output size would overflow.
    [[nodiscard]] static core::Result<std::string> encode_batch(std::span<const core::events::EventEnvelope> events) {
        if (events.empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "An event batch frame cannot be empty"));
        std::string payload;
        append_u64(payload, events.size());
        for (const auto& event : events) {
            const auto encoded = EventCodec::encode(event);
            if (payload.size() > payload.max_size() - sizeof(std::uint64_t) ||
                encoded.size() > payload.max_size() - payload.size() - sizeof(std::uint64_t))
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "An event batch exceeds the supported frame size"));
            append_u64(payload, encoded.size());
            payload.append(encoded);
        }
        return payload;
    }

    /// Decodes every envelope in a complete batch frame and rejects missing, malformed, or trailing bytes.
    /// @param payload Length-delimited frame payload protected by the outer log checksum.
    /// @return Ordered committed envelopes, or a corruption diagnostic when any boundary is invalid.
    [[nodiscard]] static core::Result<std::vector<core::events::EventEnvelope>> decode_batch(std::string_view payload) {
        std::size_t offset{};
        // Decode lengths from the bounded frame view so malformed counts never escape the physical payload.
        const auto read_value = [&](std::size_t& cursor) -> std::optional<std::uint64_t> {
            if (cursor > payload.size() || payload.size() - cursor < sizeof(std::uint64_t))
                return std::nullopt;
            std::uint64_t value{};
            for (unsigned shift = 0; shift < 64U; shift += 8U)
                value |= static_cast<std::uint64_t>(static_cast<std::uint8_t>(payload[cursor++])) << shift;
            return value;
        };
        const auto count = read_value(offset);
        if (!count || *count == 0 || *count > payload.size() / sizeof(std::uint64_t))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log contains an invalid event-batch count"));
        std::vector<core::events::EventEnvelope> result;
        result.reserve(static_cast<std::size_t>(*count));
        for (std::uint64_t index = 0; index < *count; ++index) {
            const auto length = read_value(offset);
            if (!length || *length > payload.size() - offset)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "events.log contains a truncated event-batch member"));
            auto event = EventCodec::decode(payload.substr(offset, static_cast<std::size_t>(*length)));
            if (!event)
                return std::unexpected(event.error());
            offset += static_cast<std::size_t>(*length);
            result.push_back(std::move(*event));
        }
        if (offset != payload.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log contains trailing event-batch bytes"));
        return result;
    }

    /// Rejects an event whose global sequence is duplicate or out of order during recovery.
    /// @param event Envelope recovered from one physical frame.
    /// @return Success when the global event order remains strictly increasing.
    [[nodiscard]] core::Result<void> validate_next_event(const core::events::EventEnvelope& event) const {
        if (!records_.empty() && event.global_sequence <= records_.back().global_sequence)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "events.log event sequences are not strictly increasing"));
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
    [[nodiscard]] core::Result<void> truncate_tail(std::size_t offset) {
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

    /// Reads a little-endian unsigned 32-bit value from recovery bytes.
    /// @param bytes Recovery buffer containing the little-endian integer to read.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] static std::optional<std::uint32_t> read_u32(const std::vector<std::uint8_t>& bytes,
                                                               std::size_t& offset) {
        if (bytes.size() - offset < sizeof(std::uint32_t))
            return std::nullopt;
        std::uint32_t result{};
        for (std::size_t index = 0; index < sizeof(result); ++index)
            result |= static_cast<std::uint32_t>(bytes[offset++]) << (index * 8);
        return result;
    }

    /// Reads a little-endian unsigned 64-bit value from recovery bytes.
    /// @param bytes Recovery buffer containing the little-endian integer to read.
    /// @param offset Offset from the start of the associated address space, buffer, or source text.
    [[nodiscard]] static std::optional<std::uint64_t> read_u64(const std::vector<std::uint8_t>& bytes,
                                                               std::size_t& offset) {
        if (bytes.size() - offset < sizeof(std::uint64_t))
            return std::nullopt;
        std::uint64_t result{};
        for (std::size_t index = 0; index < sizeof(result); ++index)
            result |= static_cast<std::uint64_t>(bytes[offset++]) << (index * 8);
        return result;
    }

    /// Format signature used to identify the resource contents.
    static constexpr std::string_view magic_ = "NGHEVT01";
    /// Version of the serialized event or resource format.
    /// Legacy frame version that stored one event per physical record.
    static constexpr std::uint32_t legacy_event_format_version_ = 1;
    /// Current frame version that stores an entire logical commit as one physical record.
    static constexpr std::uint32_t format_version_ = 2;
    /// Filesystem path used by the operation.
    std::filesystem::path path_;
    /// Optional deterministic failure hook used by storage tests; empty in normal project opens.
    EventLogAppendFaultInjector fault_injector_;
    /// Content-addressed store used to resolve all referenced payloads before history is exposed.
    std::shared_ptr<storage::RetainedBlobStore> blob_store_;
    /// Maximum event payload size retained inline in each physical event envelope.
    std::size_t inline_payload_limit_bytes_{};
    /// Optional deterministic collision hook used only by storage correctness tests.
    EventLogIdempotencyHashOverrideForTesting idempotency_hash_override_for_testing_;
    /// Mutex that protects the associated mutable state from concurrent access.
    mutable std::mutex mutex_;
    /// Decoded records contained in the event log.
    std::vector<core::events::EventEnvelope> records_;
    /// Project/key hash buckets pointing into `records_`; full strings remain the equality authority.
    IdempotencyIndex idempotency_index_;
    /// Sequence number assigned to the next appended event.
    std::uint64_t next_sequence_{1};
    /// Whether the event log has been closed to further appends.
    bool closed_{};
};

} // namespace recode::runtime::event_store
