// Module purpose: This module projects committed project events into queryable instruction, function, typed-data,
// memory, symbol, and data-type state. Reference facts live only in the shared SQLite materialized view, while
// immutable snapshots pin a read transaction to the same revision as the in-memory entities.
export module recode.runtime.projections.software_model;

import std;

import recode.core;
import recode.core.contracts.projection;
import recode.core.contracts.project_query;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.events.function;
import recode.core.events.generated_source;
import recode.core.events.symbol;
import recode.core.events.type;
import recode.runtime.storage.projection;
import recode.runtime.storage.cache_budget;
import recode.runtime.storage.sqlite_reference_query;
import recode.runtime.storage.sqlite_listing_query;
import recode.runtime.storage.sqlite_entity_query;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.listing.instruction_chunk_publisher;
import recode.runtime.projections.software_model.query;
import recode.runtime.projections.software_model.model_fingerprint;
import recode.observability.telemetry;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

namespace project_model_telemetry_detail {

/// Returns the stable readable category for a project-model partition kind.
/// @param kind Row or query family used by the analyzer's currentness check.
/// @return Bounded name paired with the numeric compatibility value.
[[nodiscard]] static std::string_view
partition_kind_name(recode::core::contracts::ProjectModelPartitionKind kind) noexcept {
    using Kind = recode::core::contracts::ProjectModelPartitionKind;
    switch (kind) {
        case Kind::function_entry:
            return "function_entry";
        case Kind::instruction_address:
            return "instruction_address";
        case Kind::instruction_range:
            return "instruction_range";
        case Kind::references_from:
            return "references_from";
    }
    return "unknown";
}

} // namespace project_model_telemetry_detail

export namespace recode::runtime::projections {

namespace core = recode::core;
namespace model_query = recode::runtime::projections::software_model::query;
namespace model_fingerprint = recode::runtime::projections::software_model;
namespace listing = recode::runtime::storage::listing;
namespace storage_cache = recode::runtime::storage;
namespace storage_objects = recode::runtime::storage::objects;
namespace storage_listing = recode::runtime::storage;

/// Shares a bounded set of fully materialized immutable Listing scopes across revision-pinned query snapshots.
/// The selected 16 KiB address scope is the largest unit this cache retains; pages outside the LRU remain transient.
class ListingViewRowsCache final {
public:
    using Rows = std::vector<core::contracts::ListingViewRow>;

    struct Key final {
        std::uint64_t revision{};
        std::string address_space;
        std::uint64_t scope_start{};
        friend auto operator<=>(const Key&, const Key&) = default;
    };

    struct Value final {
        Rows rows;
        storage::CacheBudgetLease lease;
        std::uint64_t charged_bytes{};

        Value(Rows value, storage::CacheBudgetLease budget, std::uint64_t bytes)
            : rows(std::move(value)), lease(std::move(budget)), charged_bytes(bytes) {}
    };

    explicit ListingViewRowsCache(std::shared_ptr<storage_cache::CacheBudgetManager> budget =
                                      storage_cache::shared_runtime_cache_budget())
        : budget_(budget ? std::move(budget) : storage_cache::shared_runtime_cache_budget()) {}

    /// Finds a revision-exact scope and updates its LRU age only for an interactive hit.
    [[nodiscard]] std::shared_ptr<const Value> find(const Key& key, bool interactive) const {
        std::scoped_lock lock(mutex_);
        const auto found = rows_.find(key);
        if (found == rows_.end())
            return {};
        if (interactive)
            found->second.last_use = ++use_clock_;
        return found->second.value;
    }

    /// Admits a completed scope if its conservative estimate fits the shared 32 MiB interactive cache category.
    [[nodiscard]] std::pair<std::shared_ptr<const Value>, bool> insert(Key key, Rows rows) {
        constexpr std::uint64_t maximum_estimated_entry_bytes{32ULL * 1024ULL * 1024ULL};
        constexpr std::uint64_t maximum_cache_bytes{32ULL * 1024ULL * 1024ULL};
        constexpr std::uint64_t conservative_per_row_bytes{4096U};
        constexpr std::size_t maximum_entries{8U};
        if (rows.size() > maximum_estimated_entry_bytes / conservative_per_row_bytes)
            return {std::make_shared<const Value>(std::move(rows), storage_cache::CacheBudgetLease{}, 0U), false};
        const auto vector_bytes = static_cast<std::uint64_t>(rows.capacity()) * sizeof(Rows::value_type);
        const auto row_bytes = static_cast<std::uint64_t>(rows.size()) * conservative_per_row_bytes;
        if (row_bytes > maximum_estimated_entry_bytes || vector_bytes > maximum_estimated_entry_bytes - row_bytes)
            return {std::make_shared<const Value>(std::move(rows), storage_cache::CacheBudgetLease{}, 0U), false};
        const auto charge = vector_bytes + row_bytes;
        if (charge > maximum_estimated_entry_bytes || charge > maximum_cache_bytes)
            return {std::make_shared<const Value>(std::move(rows), storage_cache::CacheBudgetLease{}, 0U), false};

        std::scoped_lock lock(mutex_);
        if (const auto existing = rows_.find(key); existing != rows_.end()) {
            existing->second.last_use = ++use_clock_;
            return {existing->second.value, true};
        }
        auto reservation = budget_->try_reserve(storage_cache::CacheCategory::listing_view_rows,
                                                storage_cache::CacheFootprint{charge, 0U, 0U},
                                                storage_cache::CacheAccessPattern::interactive);
        while (!reservation && !rows_.empty()) {
            evict_oldest_locked();
            reservation = budget_->try_reserve(storage_cache::CacheCategory::listing_view_rows,
                                               storage_cache::CacheFootprint{charge, 0U, 0U},
                                               storage_cache::CacheAccessPattern::interactive);
        }
        if (!reservation)
            return {std::make_shared<const Value>(std::move(rows), storage_cache::CacheBudgetLease{}, 0U), false};

        auto value = std::make_shared<const Value>(std::move(rows), std::move(*reservation), charge);
        while (rows_.size() >= maximum_entries || retained_bytes_ > maximum_cache_bytes - charge)
            evict_oldest_locked();
        rows_.emplace(std::move(key), Entry{value, charge, ++use_clock_});
        retained_bytes_ += charge;
        return {std::move(value), true};
    }

private:
    struct Entry final {
        std::shared_ptr<const Value> value;
        std::uint64_t bytes{};
        std::uint64_t last_use{};
    };

    /// Removes the least-recently-used map ownership; active pages keep the shared lease alive until they finish.
    void evict_oldest_locked() {
        if (rows_.empty())
            return;
        const auto oldest = std::ranges::min_element(rows_, {}, [](const auto& entry) { return entry.second.last_use; });
        retained_bytes_ = oldest->second.bytes > retained_bytes_ ? 0U : retained_bytes_ - oldest->second.bytes;
        rows_.erase(oldest);
    }

    std::shared_ptr<storage_cache::CacheBudgetManager> budget_;
    mutable std::mutex mutex_;
    mutable std::map<Key, Entry> rows_;
    mutable std::uint64_t use_clock_{};
    std::uint64_t retained_bytes_{};
};

/// Materializes non-reference software-model values as immutable copies and delegates all reference reads to SQLite.
/// The reducer owns event order and rollback; the SQLite store owns the only persistent reference representation.
class SoftwareModelProjection final : public core::contracts::IProjection, public core::contracts::IProjectQuery {
public:
    /// Constructs an empty projection for one project and binds its reference store when project persistence exists.
    /// @param project Project identity that scopes this operation.
    /// @param reference_store Open SQLite projection store used for all reference reads; empty only for detached
    /// models.
    /// @param object_store Project-local verified object store used to resolve authoritative listing chunk events.
    explicit SoftwareModelProjection(core::ProjectId project,
                                     std::shared_ptr<storage::SqliteProjectionStore> reference_store = {},
                                     std::shared_ptr<storage_objects::ObjectStore> object_store = {})
        : project_(std::move(project)), reference_store_(std::move(reference_store)),
          object_store_(std::move(object_store)) {}

    /// Applies one event idempotently and advances the current revision.
    /// @param event Committed event envelope to encode, apply, or inspect.
    [[nodiscard]] core::Result<void> apply(const core::events::EventEnvelope& event) override {
        return apply_batch(std::span{&event, 1});
    }

    /// Applies a batch atomically and journals only rows changed by its event reducers.
    /// @param events Committed event envelopes considered by this operation.
    /// @param cancellation Read-only runtime stop query observed before and between event reducers.
    /// @return Success after the complete revision transition, or a diagnostic after rolling the entire batch back.
    [[nodiscard]] core::Result<void> apply_batch(std::span<const core::events::EventEnvelope> events,
                                                core::contracts::CancellationQuery cancellation = {}) override {
        telemetry::Span span{"projection.apply_batch", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "analysis"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.input_event_count", static_cast<std::int64_t>(events.size()));
        std::scoped_lock lock(mutex_);
        const auto previous_revision = revision_;
        const auto previous_event_id = last_event_id_;
        ChangeJournal journal;
        std::size_t event_index{};
        const core::events::EventEnvelope* active_event{};
        // Readers remain blocked until both the rows and this revision are either committed or fully restored.
        const auto rollback = [&] {
            journal.rollback();
            revision_ = previous_revision;
            last_event_id_ = previous_event_id;
        };
        const auto cancellation_error = [] {
            return core::Error::make(core::DiagnosticCode::cancelled,
                                     "Projection batch was cancelled before its revision transition completed");
        };
        try {
            if (cancellation.stop_requested()) {
                rollback();
                span.result("cancelled_before_apply");
                return std::unexpected(cancellation_error());
            }
            // Idempotent appends can splice older event identities into a new draft batch. Sorting before reduction
            // preserves the monotonic revision watermark while keeping equal-sequence input order deterministic.
            std::vector<const core::events::EventEnvelope*> ordered_events;
            ordered_events.reserve(events.size());
            for (const auto& event : events)
                ordered_events.push_back(&event);
            std::ranges::stable_sort(ordered_events, {}, [](const auto* event) { return event->global_sequence; });
            for (event_index = 0U; event_index < ordered_events.size(); ++event_index) {
                active_event = ordered_events[event_index];
                if (cancellation.stop_requested()) {
                    // A completed prefix is still unpublished, so cancellation removes it as one revision transition.
                    rollback();
                    span.attribute("recode.projection.failure_event_index", static_cast<std::int64_t>(event_index));
                    span.result("cancelled_between_events");
                    return std::unexpected(cancellation_error());
                }
                if (const auto result = apply_locked(*active_event, &journal); !result) {
                    rollback();
                    span.attribute("recode.projection.failure_event_index", static_cast<std::int64_t>(event_index));
                    span.attribute("recode.event.id", active_event->event_id.value());
                    span.attribute("recode.event.type", active_event->event_type);
                    span.fail(result.error(), "event_projection_apply");
                    return std::unexpected(result.error());
                }
            }
            if (cancellation.stop_requested()) {
                // Observe cancellation requested during the last reducer before publishing the new revision.
                rollback();
                span.attribute("recode.projection.failure_event_index", static_cast<std::int64_t>(event_index));
                span.result("cancelled_after_apply");
                return std::unexpected(cancellation_error());
            }
            journal.commit();
            durable_checkpoint_only_ = false;
        } catch (const std::exception&) {
            rollback();
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Projection reducer threw while applying a committed event",
                "Inspect the committed event and retry projection replay; the prior query revision was restored.");
            if (active_event) {
                span.attribute("recode.projection.failure_event_index", static_cast<std::int64_t>(event_index));
                span.attribute("recode.event.id", active_event->event_id.value());
                span.attribute("recode.event.type", active_event->event_type);
            }
            span.fail(error, "event_projection_exception");
            return std::unexpected(error);
        } catch (...) {
            rollback();
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Projection reducer raised an unknown exception while applying a committed event",
                "Inspect the committed event and retry projection replay; the prior query revision was restored.");
            if (active_event) {
                span.attribute("recode.projection.failure_event_index", static_cast<std::int64_t>(event_index));
                span.attribute("recode.event.id", active_event->event_id.value());
                span.attribute("recode.event.type", active_event->event_type);
            }
            span.fail(error, "event_projection_exception");
            return std::unexpected(error);
        }
        span.attribute("recode.projection.final_revision", static_cast<std::int64_t>(revision_.value));
        span.result("applied");
        return {};
    }

    /// Returns the current applied event sequence.
    [[nodiscard]] core::Revision checkpoint() const override {
        return model_query::SoftwareModelQuery::checkpoint(query_context());
    }

    /// Adopts a verified SQLite checkpoint as the live read head without rebuilding duplicate project-wide RAM maps.
    /// @param checkpoint Exact durable checkpoint already validated against the authoritative log and object manifest.
    /// @return True when this SQLite-backed projection can serve reads directly from the durable entity tables.
    [[nodiscard]] core::Result<bool>
    restore_verified_checkpoint(const core::contracts::ProjectionCheckpoint& checkpoint) override {
        telemetry::Span span{"projection.restore_verified_checkpoint", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "projections"};
        if (checkpoint.project != project_) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "A durable projection checkpoint belongs to another project");
            span.fail(error, "validate_project_identity");
            return std::unexpected(error);
        }
        // Detached test models have no durable entity reader and must retain their event-replay behavior.
        if (!reference_store_) {
            span.result("durable_reader_unavailable");
            return false;
        }
        std::scoped_lock lock{mutex_};
        if (revision_ == checkpoint.revision && last_event_id_ == checkpoint.last_event_id) {
            span.attribute("recode.projection.restore.reused_current_memory_head", true);
            span.result("already_current");
            return true;
        }
        const bool has_materialized_rows =
            !instructions_.empty() || !instruction_sequences_.empty() || !instruction_override_addresses_.empty() ||
            !listing_chunk_scopes_.empty() || !functions_.empty() || !data_objects_.empty() || !regions_.empty() ||
            !symbols_.empty() || !types_.empty() || !generated_source_files_.empty() || !last_modified_at_.empty();
        if (revision_.value != 0U || last_event_id_ || has_materialized_rows) {
            span.result("in_memory_state_requires_replay");
            return false;
        }
        revision_ = checkpoint.revision;
        last_event_id_ = checkpoint.last_event_id;
        durable_checkpoint_only_ = true;
        span.attribute("recode.projection.restore.revision", static_cast<std::int64_t>(checkpoint.revision.value));
        span.attribute("recode.projection.restore.project_wide_rows_loaded", false);
        span.result("restored_from_sqlite_checkpoint");
        return true;
    }

    /// Advances a fresh SQLite-backed read head without retaining duplicate entity snapshots in RAM.
    /// @param checkpoint Exact durable projection checkpoint committed immediately before this call.
    /// @return True when this projection was empty or already using SQLite as its current-row source.
    [[nodiscard]] core::Result<bool>
    advance_from_durable_checkpoint(const core::contracts::ProjectionCheckpoint& checkpoint) override {
        telemetry::Span span{"projection.advance_durable_checkpoint", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "projections"};
        if (checkpoint.project != project_) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "A durable projection checkpoint belongs to another project");
            span.fail(error, "validate_project_identity");
            return std::unexpected(error);
        }
        if (!reference_store_) {
            span.result("durable_reader_unavailable");
            return false;
        }

        std::scoped_lock lock{mutex_};
        if (checkpoint.revision.value <= revision_.value) {
            span.result("checkpoint_not_ahead");
            return false;
        }
        const bool has_materialized_rows =
            !instructions_.empty() || !instruction_sequences_.empty() || !instruction_override_addresses_.empty() ||
            !listing_chunk_scopes_.empty() || !functions_.empty() || !data_objects_.empty() || !regions_.empty() ||
            !symbols_.empty() || !types_.empty() || !generated_source_files_.empty() || !last_modified_at_.empty();
        if (has_materialized_rows && !durable_checkpoint_only_) {
            span.result("in_memory_rows_require_reducer");
            return false;
        }

        // The SQLite transaction already committed the full current state and event checkpoint. These in-memory
        // collections duplicate that state and are not needed by the SQLite-backed page/query implementations.
        instructions_.clear();
        instruction_sequences_.clear();
        instruction_override_addresses_.clear();
        listing_chunk_scopes_.clear();
        functions_.clear();
        data_objects_.clear();
        regions_.clear();
        symbols_.clear();
        types_.clear();
        generated_source_files_.clear();
        last_modified_at_.clear();
        revision_ = checkpoint.revision;
        last_event_id_ = checkpoint.last_event_id;
        durable_checkpoint_only_ = true;
        span.attribute("recode.projection.advance.revision", static_cast<std::int64_t>(checkpoint.revision.value));
        span.attribute("recode.projection.advance.project_wide_rows_loaded", false);
        span.result("advanced_from_sqlite_checkpoint");
        return true;
    }

    /// Clears all current rows and applies history in sequence order.
    /// @param events Committed event envelopes considered by this operation.
    [[nodiscard]] core::Result<void> rebuild(std::span<const core::events::EventEnvelope> events) override {
        telemetry::Span span{"projection.rebuild", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "analysis"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.input_event_count", static_cast<std::int64_t>(events.size()));
        std::scoped_lock lock(mutex_);
        instructions_.clear();
        instruction_sequences_.clear();
        instruction_override_addresses_.clear();
        listing_chunk_scopes_.clear();
        functions_.clear();
        regions_.clear();
        symbols_.clear();
        types_.clear();
        generated_source_files_.clear();
        last_modified_at_.clear();
        last_event_id_.reset();
        revision_ = core::Revision{0};
        durable_checkpoint_only_ = false;
        for (std::size_t event_index = 0; event_index < events.size(); ++event_index) {
            const auto& event = events[event_index];
            if (const auto result = apply_locked(event); !result) {
                span.attribute("recode.projection.failure_event_index", static_cast<std::int64_t>(event_index));
                span.attribute("recode.event.id", event.event_id.value());
                span.attribute("recode.event.type", event.event_type);
                span.fail(result.error(), "event_rebuild_apply");
                return std::unexpected(result.error());
            }
        }
        span.attribute("recode.projection.final_revision", static_cast<std::int64_t>(revision_.value));
        span.result("rebuilt");
        return {};
    }

    /// Rebuilds directly from ordered bounded batches without retaining or copying the complete event history.
    /// @param read_history Source that invokes its visitor with hydrated history batches in global-sequence order.
    /// @param cancellation Stop request checked between events so an interrupted rebuild can be retried from durable
    /// batches.
    /// @return Success after every event is applied, or the first source or event-reducer diagnostic.
    /// @pre The caller serializes projection lifecycle changes; the projection mutex remains held for the full scan.
    [[nodiscard]] core::Result<void> rebuild_stream(const core::contracts::EventHistoryReader& read_history,
        core::contracts::CancellationQuery cancellation = {}) override {
        telemetry::Span span{"projection.rebuild_stream", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.project.id", project_.value());
        std::scoped_lock lock(mutex_);
        // Keep readers pinned to either the old complete view or the rebuilt view while history is streamed.
        instructions_.clear();
        instruction_sequences_.clear();
        instruction_override_addresses_.clear();
        listing_chunk_scopes_.clear();
        functions_.clear();
        regions_.clear();
        symbols_.clear();
        types_.clear();
        generated_source_files_.clear();
        last_modified_at_.clear();
        last_event_id_.reset();
        revision_ = core::Revision{0};
        durable_checkpoint_only_ = false;
        std::size_t event_count{};
        const core::contracts::EventBatchVisitor apply_batch = [&](
            std::span<const core::events::EventEnvelope> batch) -> core::Result<void> {
            for (const auto& event : batch) {
                if (cancellation.stop_requested()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::cancelled, "Projection history rebuild was cancelled");
                    span.result("cancelled");
                    return std::unexpected(error);
                }
                if (const auto applied = apply_locked(event); !applied) {
                    span.attribute("recode.projection.rebuild.failure_event_index",
                                   static_cast<std::int64_t>(event_count));
                    span.attribute("recode.event.id", event.event_id.value());
                    span.attribute("recode.event.type", event.event_type);
                    span.fail(applied.error(), "event_rebuild_apply");
                    return std::unexpected(applied.error());
                }
                ++event_count;
            }
            return {};
        };
        if (const auto loaded = read_history(apply_batch); !loaded) {
            span.fail(loaded.error(), "event_history_read");
            return std::unexpected(loaded.error());
        }
        span.attribute("recode.projection.input_event_count", static_cast<std::int64_t>(event_count));
        span.attribute("recode.projection.final_revision", static_cast<std::int64_t>(revision_.value));
        span.result("rebuilt");
        return {};
    }

    /// Returns the current revision represented by this query view.
    [[nodiscard]] core::Revision current_revision() const override {
        return model_query::SoftwareModelQuery::checkpoint(query_context());
    }

    /// Returns a durable family's change watermark, falling back to the full revision for detached test models.
    /// @param family Direct family whose cache invalidation token is requested.
    /// @return Symbol/type event watermark from the same SQLite snapshot, or the detached model revision.
    [[nodiscard]] core::Result<std::uint64_t>
    project_model_family_revision(core::contracts::ProjectModelFamily family) const override {
        if (!reference_store_ && !pinned_entity_query_)
            return current_revision().value;
        const auto query = entity_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->family_revision(family);
    }

    /// Pins one query-visible revision; nested pins share the existing SQLite readers without adding another operation
    /// span.
    /// @return Immutable project-query snapshot containing the captured revision.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> pinned_snapshot() const override {
        if (pinned_entity_query_ || pinned_reference_query_ || pinned_listing_query_ || reference_query_error_ ||
            listing_query_error_) {
            // Repeated query consumers may ask an already-pinned view for another immutable view while visiting
            // symbols, types, or functions. The readers already define the shared database snapshot, so recording a
            // second span here would add per-row telemetry without observing any new I/O or revision boundary.
            auto snapshot = std::make_shared<SoftwareModelProjection>(project_, reference_store_, object_store_);
            {
                std::shared_lock lock(mutex_);
                snapshot->revision_ = revision_;
                snapshot->last_event_id_ = last_event_id_;
                snapshot->durable_checkpoint_only_ = durable_checkpoint_only_;
                if (!pinned_entity_query_)
                    copy_model_rows_into(*snapshot);
            }
            // A nested snapshot keeps the already-pinned transaction; reopening by its older revision would fail
            // after a later writer advances the live checkpoint.
            snapshot->pinned_reference_query_ = pinned_reference_query_;
            snapshot->pinned_listing_query_ = pinned_listing_query_;
            snapshot->pinned_entity_query_ = pinned_entity_query_;
            snapshot->listing_view_rows_cache_ = listing_view_rows_cache_;
            snapshot->reference_query_error_ = reference_query_error_;
            snapshot->listing_query_error_ = listing_query_error_;
            return std::shared_ptr<const core::contracts::IProjectQuery>{std::move(snapshot)};
        }
        telemetry::Span span{"projection.query_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis", nullptr,
                             telemetry::detailed_span_enabled("projection.query_snapshot", "analysis")};
        constexpr std::size_t maximum_revision_attempts{64U};
        constexpr std::size_t maximum_durable_checkpoint_attempts{64U};
        constexpr auto durable_checkpoint_retry_delay{std::chrono::milliseconds{5}};
        constexpr auto maximum_durable_checkpoint_retry_time{std::chrono::milliseconds{320}};
        for (std::size_t attempt = 0U; attempt < maximum_revision_attempts; ++attempt) {
            auto snapshot = std::make_shared<SoftwareModelProjection>(project_, reference_store_, object_store_);
            {
                std::shared_lock lock(mutex_);
                snapshot->revision_ = revision_;
                snapshot->last_event_id_ = last_event_id_;
                snapshot->durable_checkpoint_only_ = durable_checkpoint_only_;
            }
            // One read transaction must pin both SQL providers: separate connections can straddle a later commit even
            // after a reference snapshot already matched this in-memory revision.
            if (reference_store_) {
                auto read_snapshot = reference_store_->query_snapshot(snapshot->revision_);
                if (read_snapshot) {
                    snapshot->pinned_reference_query_ = std::move(read_snapshot->references);
                    snapshot->pinned_listing_query_ = std::move(read_snapshot->listing);
                    snapshot->pinned_entity_query_ = std::move(read_snapshot->entities);
                    snapshot->listing_view_rows_cache_ = listing_view_rows_cache_;
                    snapshot->listing_query_error_ = std::move(read_snapshot->listing_error);
                    if (!snapshot->pinned_entity_query_) {
                        // Detached tests and projects without an event reader still get one coherent in-memory copy.
                        std::shared_lock lock(mutex_);
                        if (revision_ != snapshot->revision_ && attempt + 1U < maximum_revision_attempts) {
                            continue;
                        }
                        copy_model_rows_into(*snapshot);
                    }
                    span.attribute("recode.projection.snapshot_retry_count", static_cast<std::int64_t>(attempt));
                    span.attribute("recode.projection.snapshot_status",
                                   snapshot->listing_query_error_ ? "captured_with_listing_error" : "captured");
                    span.result(snapshot->listing_query_error_ ? "snapshot_captured_with_listing_error" : "captured");
                    return std::shared_ptr<const core::contracts::IProjectQuery>{std::move(snapshot)};
                }
                snapshot->reference_query_error_ = read_snapshot.error();
                snapshot->listing_query_error_ = read_snapshot.error();
                const bool revision_mismatch = read_snapshot.error().message.find("different revisions") !=
                                               std::string::npos;
                if (revision_mismatch) {
                    // The SQLite projection commits before the event reducer publishes its matching in-memory
                    // revision. Pin a bounded snapshot at SQLite's committed checkpoint instead of waiting for the
                    // reducer or copying the complete model into RAM. If another commit races this read, retry at
                    // the newly published checkpoint; each attempt reads only checkpoint metadata and opens the
                    // existing indexed entity/reference/listing providers.
                    const auto retry_deadline =
                        std::chrono::steady_clock::now() + maximum_durable_checkpoint_retry_time;
                    for (std::size_t durable_attempt = 0U;
                         durable_attempt < maximum_durable_checkpoint_attempts &&
                         std::chrono::steady_clock::now() < retry_deadline;
                         ++durable_attempt) {
                        const auto checkpoint = reference_store_->checkpoint(project_);
                        if (!checkpoint) {
                            snapshot->reference_query_error_ = checkpoint.error();
                            snapshot->listing_query_error_ = checkpoint.error();
                            break;
                        }
                        if (*checkpoint == snapshot->revision_)
                            break;

                        auto durable_snapshot = reference_store_->query_snapshot(*checkpoint);
                        if (!durable_snapshot) {
                            snapshot->reference_query_error_ = durable_snapshot.error();
                            snapshot->listing_query_error_ = durable_snapshot.error();
                            if (durable_snapshot.error().message.find("different revisions") != std::string::npos) {
                                // Projection commits precede the matching model publication. A brief bounded wait
                                // lets that handoff settle before reopening indexed SQL readers; this avoids turning
                                // a transient one-event race into a user-visible query failure under test/load.
                                std::this_thread::sleep_for(durable_checkpoint_retry_delay);
                                continue;
                            }
                            break;
                        }
                        if (!durable_snapshot->entities)
                            break;

                        snapshot->revision_ = *checkpoint;
                        snapshot->durable_checkpoint_only_ = true;
                        snapshot->pinned_reference_query_ = std::move(durable_snapshot->references);
                        snapshot->pinned_listing_query_ = std::move(durable_snapshot->listing);
                        snapshot->pinned_entity_query_ = std::move(durable_snapshot->entities);
                        snapshot->listing_view_rows_cache_ = listing_view_rows_cache_;
                        snapshot->reference_query_error_.reset();
                        snapshot->listing_query_error_ = std::move(durable_snapshot->listing_error);
                        span.attribute("recode.projection.snapshot.retry_count", static_cast<std::int64_t>(attempt));
                        span.attribute("recode.projection.snapshot.durable_checkpoint_attempt_count",
                                       static_cast<std::int64_t>(durable_attempt + 1U));
                        span.attribute("recode.projection.snapshot.durable_checkpoint_revision",
                                       static_cast<std::int64_t>(checkpoint->value));
                        span.attribute("recode.projection.snapshot.project_wide_fallback_copy", false);
                        span.result("captured_from_durable_checkpoint");
                        return std::shared_ptr<const core::contracts::IProjectQuery>{std::move(snapshot)};
                    }
                }
                // A persistent SQLite mismatch is not a reason to clone every in-memory entity map. Mark this
                // snapshot as SQLite-authoritative so individual query methods return the storage diagnostic.
                snapshot->durable_checkpoint_only_ = true;
                span.attribute("recode.projection.snapshot.project_wide_fallback_copy", false);
            } else {
                snapshot->reference_query_error_ = core::Error::make(
                    core::DiagnosticCode::projection_failure, "Project query has no SQLite reference projection");
                std::shared_lock lock(mutex_);
                if (revision_ != snapshot->revision_ && attempt + 1U < maximum_revision_attempts) {
                    continue;
                }
                copy_model_rows_into(*snapshot);
            }
            span.attribute("recode.projection.snapshot_retry_count", static_cast<std::int64_t>(attempt));
            span.attribute("recode.projection.snapshot_status", "references_unavailable");
            span.result("snapshot_captured_with_reference_error");
            return std::shared_ptr<const core::contracts::IProjectQuery>{std::move(snapshot)};
        }
        // The bounded retry loop always returns above; this defensive return preserves the virtual contract if its
        // bound changes alongside the loop logic later.
        auto unavailable = std::make_shared<SoftwareModelProjection>(project_, reference_store_, object_store_);
        unavailable->reference_query_error_ = core::Error::make(
            core::DiagnosticCode::projection_failure, "Unable to capture a revision-consistent SQLite reference view");
        span.attribute("recode.projection.snapshot_status", "references_unavailable");
        span.result("snapshot_captured_with_reference_error");
        return std::shared_ptr<const core::contracts::IProjectQuery>{std::move(unavailable)};
    }

    /// Recomputes an exact row token from this projection view for analyzer publication currentness.
    /// @param partition Exact function-entry or instruction-address row observed by the analyzer.
    /// @return Content-derived token that distinguishes row changes and row absence.
    [[nodiscard]] core::Result<std::string>
    project_model_partition_fingerprint(const core::contracts::ProjectModelPartition& partition) const override {
        telemetry::Span span{"projection.model_partition_fingerprint", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.project.model_partition.kind", static_cast<std::int64_t>(partition.kind));
        span.attribute("recode.project.model_partition.kind_name",
                       project_model_telemetry_detail::partition_kind_name(partition.kind));
        span.attribute("recode.project.model_partition.address", core::format_address(partition.address));
        span.attribute("recode.project.model_partition.address_space", partition.address.space.name());
        span.attribute("recode.project.model_partition.address_offset_hex",
                       std::format("0x{:x}", partition.address.offset));
        const auto result = model_fingerprint::project_model_partition_fingerprint(partition, *this);
        if (!result) {
            span.attribute("recode.project.model_partition.status",
                           result.error().code == core::DiagnosticCode::resource_unavailable ? "over_budget" : "error");
            span.fail("Project-model partition currentness could not be established");
            return std::unexpected(result.error());
        }
        span.attribute("recode.project.model_partition.status", "current");
        span.result("current");
        return result;
    }

    /// Copies one bounded page from the exact scoped query represented by a project-model partition.
    /// @param partition Exact normalized instruction range or reference source selected by an analyzer.
    /// @param offset Zero-based result position requested from the provider.
    /// @param limit Maximum number of rows to copy, capped by the shared 64-row contract.
    /// @return Stable total and typed row page from this query revision, or a scope/limit diagnostic.
    [[nodiscard]] core::Result<core::contracts::ProjectModelPartitionPage>
    project_model_partition_page(const core::contracts::ProjectModelPartition& partition, std::size_t offset,
                                 std::size_t limit) const override {
        using Kind = core::contracts::ProjectModelPartitionKind;
        using Page = core::contracts::ProjectModelPartitionPage;
        using core::contracts::maximum_project_model_enumeration_page_size;
        using core::contracts::maximum_project_model_partition_rows;
        if (partition.kind == Kind::instruction_range) {
            if (limit == 0U || limit > maximum_project_model_enumeration_page_size ||
                offset > maximum_project_model_partition_rows)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Instruction-range page is outside its supported bounds"));
            if (const auto key = core::contracts::encode_project_model_partition_key(partition); !key)
                return std::unexpected(key.error());
            const auto entity_query = entity_query_handle();
            if (entity_query) {
                if (partition.ranges.empty()) {
                    if (offset != 0U)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                                 "Empty instruction-range page offset is out of range"));
                    return Page{Kind::instruction_range, 0U, 0U, std::vector<core::Instruction>{}};
                }
                auto selected = (*entity_query)->instruction_ranges_page(
                    partition.ranges, offset, limit);
                if (!selected)
                    return std::unexpected(selected.error());
                if (selected->total_count > maximum_project_model_partition_rows)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Instruction-range currentness exceeds its 4,096-row limit"));
                std::vector<core::Instruction> instructions;
                instructions.reserve(selected->events.size());
                for (const auto& event : selected->events) {
                    auto decoded = decode_entity_row<core::Instruction>(
                        event, [](const auto& model) { return model.instructions(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    instructions.push_back(std::move(*decoded));
                }
                return Page{Kind::instruction_range, offset, selected->total_count, std::move(instructions)};
            }
            if (pinned_entity_query_ || uses_durable_read_head())
                return std::unexpected(entity_query.error());
            return model_query::SoftwareModelQuery::partition_page(query_context(), partition, offset, limit);
        }
        if (partition.kind != Kind::references_from)
            return model_query::SoftwareModelQuery::partition_page(query_context(), partition, offset, limit);
        if (limit == 0U || limit > maximum_project_model_enumeration_page_size ||
            offset > maximum_project_model_partition_rows)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Scoped project-model page is outside its supported bounds"));
        if (const auto key = core::contracts::encode_project_model_partition_key(partition); !key)
            return std::unexpected(key.error());
        const auto total = reference_count_from_checked(partition.address);
        if (!total)
            return std::unexpected(total.error());
        if (*total > maximum_project_model_partition_rows)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Reference-source currentness exceeds its 4,096-row limit"));
        if (offset > *total)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Reference-source page offset exceeds its stable total"));
        auto indexed_page = references_from_page_checked(partition.address, offset, limit);
        if (!indexed_page)
            return std::unexpected(indexed_page.error());
        Page page{Kind::references_from, offset, *total, std::move(indexed_page->references)};
        return page;
    }

    /// Recomputes a bounded whole-collection token from this immutable project query.
    /// @param enumeration Collection family whose complete membership and rows an analyzer observed.
    /// @return Content-derived token for the collection, or a resource error when its reviewed bound is exceeded.
    [[nodiscard]] core::Result<std::string>
    project_model_enumeration_fingerprint(const core::contracts::ProjectModelEnumeration& enumeration) const override {
        telemetry::Span span{"projection.model_enumeration_fingerprint", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.project.model_enumeration.kind", static_cast<std::int64_t>(enumeration.kind));
        const auto result = model_fingerprint::project_model_enumeration_fingerprint(enumeration, *this);
        if (!result) {
            span.attribute("recode.project.model_enumeration.status",
                           result.error().code == core::DiagnosticCode::resource_unavailable ? "over_budget" : "error");
            span.fail("Project-model collection currentness could not be established");
            return std::unexpected(result.error());
        }
        span.attribute("recode.project.model_enumeration.status", "current");
        span.result("current");
        return result;
    }

    /// Copies one bounded, stable-identity page from this exact project query revision.
    /// @param enumeration Collection family being read by the analyzer.
    /// @param offset Zero-based position in the stable collection order.
    /// @param limit Maximum row copies requested by the caller; the core contract caps this at 512.
    /// @return Exact page and stable total, or a validation diagnostic for an invalid range.
    [[nodiscard]] core::Result<core::contracts::ProjectModelEnumerationPage>
    project_model_enumeration_page(const core::contracts::ProjectModelEnumeration& enumeration, std::size_t offset,
                                   std::size_t limit) const override {
        using Kind = core::contracts::ProjectModelEnumerationKind;
        using Page = core::contracts::ProjectModelEnumerationPage;
        using core::contracts::maximum_project_model_enumeration_page_size;
        if (limit == 0U || limit > maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A project-model enumeration page limit must be from 1 through 512"));
        if (offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model enumeration page offset exceeds its supported iterator range"));
        const auto entity_query = entity_query_handle();
        if (entity_query) {
            auto selected = (*entity_query)->page(enumeration.kind, offset, limit);
            if (!selected)
                return std::unexpected(selected.error());
            Page page{enumeration.kind, offset, selected->total_count, std::vector<core::FunctionSnapshot>{}};
            const auto decode_rows = [&]<typename Row>(auto reader) -> core::Result<std::vector<Row>> {
                std::vector<Row> rows;
                rows.reserve(selected->events.size());
                for (const auto& event : selected->events) {
                    auto decoded = decode_entity_row<Row>(event, reader);
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    rows.push_back(std::move(*decoded));
                }
                return rows;
            };
            switch (enumeration.kind) {
                case Kind::functions: {
                    auto rows = decode_rows.template operator()<core::FunctionSnapshot>(
                        [](const auto& model) { return model.functions(); });
                    if (!rows) return std::unexpected(rows.error());
                    page.rows = std::move(*rows);
                    break;
                }
                case Kind::instructions: {
                    auto rows = decode_rows.template operator()<core::Instruction>(
                        [](const auto& model) { return model.instructions(); });
                    if (!rows) return std::unexpected(rows.error());
                    page.rows = std::move(*rows);
                    break;
                }
                case Kind::data_objects: {
                    auto rows = decode_rows.template operator()<core::DataObject>(
                        [](const auto& model) { return model.data_objects(); });
                    if (!rows) return std::unexpected(rows.error());
                    page.rows = std::move(*rows);
                    break;
                }
                case Kind::symbols: {
                    auto rows = decode_rows.template operator()<core::Symbol>(
                        [](const auto& model) { return model.symbols(); });
                    if (!rows) return std::unexpected(rows.error());
                    page.rows = std::move(*rows);
                    break;
                }
                case Kind::memory_regions: {
                    auto rows = decode_rows.template operator()<core::MemoryRegion>(
                        [](const auto& model) { return model.memory_regions(); });
                    if (!rows) return std::unexpected(rows.error());
                    page.rows = std::move(*rows);
                    break;
                }
                case Kind::data_types: {
                    auto rows = decode_rows.template operator()<core::DataTypeDescriptor>(
                        [](const auto& model) { return model.data_types(); });
                    if (!rows) return std::unexpected(rows.error());
                    page.rows = std::move(*rows);
                    break;
                }
            }
            const auto hydrate_namespace_rows = [this](auto& rows) -> core::Result<void> {
                using Row = typename std::remove_reference_t<decltype(rows)>::value_type;
                if constexpr (requires(Row& row) { row.namespace_id; row.namespace_name; })
                    return hydrate_namespace_names(std::span{rows});
                else
                    return {};
            };
            if (const auto hydrated = std::visit(hydrate_namespace_rows, page.rows); !hydrated)
                return std::unexpected(hydrated.error());
            if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                    page, enumeration.kind, offset, limit);
                !valid)
                return std::unexpected(valid.error());
            return page;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(entity_query.error());
        std::shared_lock lock(mutex_);
        switch (enumeration.kind) {
            case Kind::functions: {
                Page page{Kind::functions, offset, functions_.size(), std::vector<core::FunctionSnapshot>{}};
                if (offset > page.total_count) return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, "Project-model function page offset is out of range"));
                std::get<std::vector<core::FunctionSnapshot>>(page.rows) = copy_stable_map_page(functions_, offset, limit); return page;
            }
            case Kind::instructions: {
                Page page{Kind::instructions, offset, instructions_.size(), std::vector<core::Instruction>{}};
                if (offset > page.total_count) return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, "Project-model instruction page offset is out of range"));
                std::get<std::vector<core::Instruction>>(page.rows) = copy_stable_map_page(instructions_, offset, limit); return page;
            }
            case Kind::data_objects: {
                Page page{Kind::data_objects, offset, data_objects_.size(), std::vector<core::DataObject>{}};
                if (offset > page.total_count) return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, "Project-model data-object page offset is out of range"));
                std::get<std::vector<core::DataObject>>(page.rows) = copy_stable_map_page(data_objects_, offset, limit);
                return page;
            }
            case Kind::symbols: {
                Page page{Kind::symbols, offset, symbols_.size(), std::vector<core::Symbol>{}};
                if (offset > page.total_count) return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, "Project-model symbol page offset is out of range"));
                std::get<std::vector<core::Symbol>>(page.rows) = copy_stable_map_page(symbols_, offset, limit); return page;
            }
            case Kind::memory_regions: {
                Page page{Kind::memory_regions, offset, regions_.size(), std::vector<core::MemoryRegion>{}};
                if (offset > page.total_count) return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, "Project-model memory-region page offset is out of range"));
                std::get<std::vector<core::MemoryRegion>>(page.rows) = copy_stable_map_page(regions_, offset, limit); return page;
            }
            case Kind::data_types: {
                Page page{Kind::data_types, offset, types_.size(), std::vector<core::DataTypeDescriptor>{}};
                if (offset > page.total_count) return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, "Project-model data-type page offset is out of range"));
                std::get<std::vector<core::DataTypeDescriptor>>(page.rows) = copy_type_map_page(types_, offset, limit); return page;
            }
            default:
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported, "Project-model enumeration page family is not supported"));
        }
    }

    /// Pages only one indexed symbol classification; it does not enumerate unrelated symbols.
    [[nodiscard]] core::Result<core::contracts::ProjectModelEnumerationPage>
    project_symbol_classification_page(core::SymbolKind kind, core::SymbolSource source, std::size_t offset,
                                       std::size_t limit) const override {
        using Page = core::contracts::ProjectModelEnumerationPage;
        using EnumerationKind = core::contracts::ProjectModelEnumerationKind;
        if (limit == 0U || limit > core::contracts::maximum_project_model_symbol_classification_page_size ||
            offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project symbol classification page is outside its supported bounds"));
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->symbol_classification_page(kind, source, offset, limit);
            if (!selected) {
                log_entity_query_failure("project_symbol_classification_page", selected.error());
                return std::unexpected(selected.error());
            }
            std::vector<core::Symbol> rows;
            rows.reserve(selected->events.size());
            for (const auto& event : selected->events) {
                auto decoded = decode_entity_row<core::Symbol>(
                    event, [](const auto& model) { return model.symbols(); });
                if (!decoded)
                    return std::unexpected(decoded.error());
                rows.push_back(std::move(*decoded));
            }
            if (const auto hydrated = hydrate_namespace_names(std::span{rows}); !hydrated)
                return std::unexpected(hydrated.error());
            Page page{EnumerationKind::symbols, offset, selected->total_count, std::move(rows)};
            if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                    page, EnumerationKind::symbols, offset, limit, std::nullopt,
                    core::contracts::maximum_project_model_symbol_classification_page_size);
                !valid)
                return std::unexpected(valid.error());
            return page;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite entity query is unavailable"));

        auto rows = model_query::SoftwareModelQuery::symbols(query_context());
        std::erase_if(rows, [&](const core::Symbol& symbol) { return symbol.kind != kind || symbol.source != source; });
        std::ranges::sort(rows, {}, [](const core::Symbol& symbol) { return symbol.id.value(); });
        const auto total = rows.size();
        if (offset > total)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project symbol classification offset is out of range"));
        const auto end = std::min(total, offset + limit);
        std::vector<core::Symbol> page_rows;
        page_rows.reserve(end - offset);
        std::move(rows.begin() + static_cast<std::ptrdiff_t>(offset),
                  rows.begin() + static_cast<std::ptrdiff_t>(end), std::back_inserter(page_rows));
        return Page{EnumerationKind::symbols, offset, total, std::move(page_rows)};
    }

    /// Resolves a set of data-symbol ranges with bounded indexed SQLite batches and current-event hydration.
    [[nodiscard]] core::Result<std::vector<core::Symbol>>
    symbols_of_kind_in_address_ranges(core::SymbolKind kind,
                                     std::span<const core::AddressRange> ranges) const override {
        constexpr std::size_t maximum_results{16'384U};
        std::vector<core::Symbol> result;
        if (ranges.empty())
            return result;
        if (std::ranges::any_of(ranges, [](const core::AddressRange& range) {
                return range.start.space.empty() || range.start.space != range.end.space ||
                       range.start.offset > range.end.offset;
            }))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project symbol range has an invalid address space or bounds"));

        if (auto entity_query = entity_query_handle(); entity_query) {
            std::unordered_set<std::string> seen;
            for (std::size_t offset{}; offset < ranges.size();
                 offset += core::contracts::maximum_project_model_symbol_address_ranges) {
                const auto count = std::min(core::contracts::maximum_project_model_symbol_address_ranges,
                                            ranges.size() - offset);
                auto selected = (*entity_query)->symbols_of_kind_in_address_ranges(kind, ranges.subspan(offset, count));
                if (!selected) {
                    log_entity_query_failure("symbols_of_kind_in_address_ranges", selected.error());
                    return std::unexpected(selected.error());
                }
                for (const auto& event : *selected) {
                    auto decoded = decode_entity_row<core::Symbol>(
                        event, [](const auto& model) { return model.symbols(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    if (!seen.insert(decoded->id.value()).second)
                        continue;
                    if (result.size() == maximum_results)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Project symbol range query exceeds the 16,384-symbol per-request limit"));
                    result.push_back(std::move(*decoded));
                }
            }
            if (const auto hydrated = hydrate_namespace_names(std::span{result}); !hydrated)
                return std::unexpected(hydrated.error());
            return result;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite entity query is unavailable"));

        for (const auto& symbol : model_query::SoftwareModelQuery::symbols(query_context())) {
            if (symbol.kind != kind || !symbol.address ||
                std::ranges::none_of(ranges, [&](const core::AddressRange& range) {
                    return range.contains(*symbol.address);
                }))
                continue;
            if (result.size() == maximum_results)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Project symbol range query exceeds the 16,384-symbol per-request limit"));
            result.push_back(symbol);
        }
        return result;
    }

    /// Resolves nearest preceding generated C++ global owners for a bounded address batch.
    [[nodiscard]] core::Result<std::vector<core::Symbol>>
    nearest_generated_global_symbols_at_or_before(std::span<const core::Address> targets) const override {
        constexpr std::size_t maximum_results{16'384U};
        std::vector<core::Symbol> result;
        if (targets.empty())
            return result;
        if (std::ranges::any_of(targets, [](const core::Address& target) { return target.space.empty(); }))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Nearest generated-global target has an empty address space"));
        if (auto entity_query = entity_query_handle(); entity_query) {
            constexpr std::size_t batch_size{384U};
            std::unordered_set<std::string> seen;
            for (std::size_t offset{}; offset < targets.size(); offset += batch_size) {
                const auto count = std::min(batch_size, targets.size() - offset);
                auto selected = (*entity_query)->nearest_generated_global_symbols_at_or_before(
                    targets.subspan(offset, count));
                if (!selected) {
                    log_entity_query_failure("nearest_generated_global_symbols_at_or_before", selected.error());
                    return std::unexpected(selected.error());
                }
                for (const auto& event : *selected) {
                    auto decoded = decode_entity_row<core::Symbol>(
                        event, [](const auto& model) { return model.symbols(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    if (decoded->kind != core::SymbolKind::data || !decoded->address ||
                        !seen.insert(decoded->id.value()).second)
                        continue;
                    if (result.size() == maximum_results)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Nearest generated-global lookup exceeds the 16,384-symbol per-request limit"));
                    result.push_back(std::move(*decoded));
                }
            }
            if (const auto hydrated = hydrate_namespace_names(std::span{result}); !hydrated)
                return std::unexpected(hydrated.error());
            return result;
        }
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            "Nearest generated-global lookup requires the indexed SQLite entity query"));
    }

    /// Resolves named project data symbols that can affect native global-name rendering.
    /// The SQLite path filters generated defaults before hydrating authoritative event payloads.
    [[nodiscard]] core::Result<std::vector<core::Symbol>>
    named_data_symbols_in_address_ranges(std::span<const core::AddressRange> ranges) const override {
        constexpr std::size_t maximum_results{16'384U};
        std::vector<core::Symbol> result;
        if (ranges.empty())
            return result;
        const auto is_generated_default_label = [](const core::Symbol& symbol) {
            if (symbol.name.empty())
                return true;
            if (symbol.source != core::SymbolSource::default_name || !symbol.name.starts_with("DAT_") ||
                symbol.name.size() == 4U)
                return false;
            return std::ranges::all_of(symbol.name.substr(4U), [](char character) {
                return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f') ||
                       (character >= 'A' && character <= 'F');
            });
        };
        const auto entity_query = entity_query_handle();
        if (!entity_query)
            return core::contracts::IProjectQuery::named_data_symbols_in_address_ranges(ranges);

        std::unordered_set<std::string> seen;
        for (std::size_t offset{}; offset < ranges.size();
             offset += core::contracts::maximum_project_model_symbol_address_ranges) {
            const auto count = std::min(core::contracts::maximum_project_model_symbol_address_ranges,
                                        ranges.size() - offset);
            auto selected = (*entity_query)->symbols_of_kind_in_address_ranges(
                core::SymbolKind::data, ranges.subspan(offset, count), true);
            if (!selected) {
                log_entity_query_failure("named_data_symbols_in_address_ranges", selected.error());
                return std::unexpected(selected.error());
            }
            for (const auto& event : *selected) {
                auto decoded = decode_entity_row<core::Symbol>(
                    event, [](const auto& model) { return model.symbols(); });
                if (!decoded)
                    return std::unexpected(decoded.error());
                if (decoded->kind != core::SymbolKind::data || is_generated_default_label(*decoded) ||
                    !seen.insert(decoded->id.value()).second)
                    continue;
                if (result.size() == maximum_results)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Project named data-symbol query exceeds the 16,384-symbol per-request limit"));
                result.push_back(std::move(*decoded));
            }
        }
        if (const auto hydrated = hydrate_namespace_names(std::span{result}); !hydrated)
            return std::unexpected(hydrated.error());
        return result;
    }

    /// Returns one address-ordered page of direct instruction events, function entries, or symbols.
    /// @param request Exact row family, inclusive address range, offset, and maximum page size.
    /// @return Exact matching total and typed rows, or a validation, SQLite, or event diagnostic.
    [[nodiscard]] core::Result<core::contracts::ProjectModelAddressPage>
    project_model_address_page(const core::contracts::ProjectModelAddressPageRequest& request) const override {
        using Kind = core::contracts::ProjectModelAddressPageKind;
        using Page = core::contracts::ProjectModelAddressPage;
        if (request.range.start.space != request.range.end.space ||
            request.range.start.offset > request.range.end.offset || request.limit == 0U ||
            request.limit > core::contracts::maximum_project_model_enumeration_page_size ||
            request.offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model address page request is outside its supported bounds"));

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->address_page(request);
            if (!selected)
                return std::unexpected(selected.error());
            Page page{request.kind, request.range, request.offset, selected->total_count,
                      std::vector<core::Instruction>{}};
            if (request.kind == Kind::instruction_events) {
                std::vector<core::Instruction> rows;
                rows.reserve(selected->events.size());
                for (const auto& event : selected->events) {
                    auto decoded = decode_entity_row<core::Instruction>(
                        event, [](const auto& model) { return model.instructions(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    rows.push_back(std::move(*decoded));
                }
                page.rows = std::move(rows);
            } else if (request.kind == Kind::function_entries) {
                std::vector<core::FunctionSnapshot> rows;
                rows.reserve(selected->events.size());
                for (const auto& event : selected->events) {
                    auto decoded = decode_entity_row<core::FunctionSnapshot>(
                        event, [](const auto& model) { return model.functions(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    rows.push_back(std::move(*decoded));
                }
                page.rows = std::move(rows);
            } else if (request.kind == Kind::symbols) {
                std::vector<core::Symbol> rows;
                rows.reserve(selected->events.size());
                for (const auto& event : selected->events) {
                    auto decoded = decode_entity_row<core::Symbol>(
                        event, [](const auto& model) { return model.symbols(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    rows.push_back(std::move(*decoded));
                }
                page.rows = std::move(rows);
            } else {
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Project-model address page row family is invalid"));
            }
            if (const auto valid = core::contracts::validate_project_model_address_page(page, request); !valid)
                return std::unexpected(valid.error());
            return page;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite entity query is unavailable"));

        std::shared_lock lock(mutex_);
        Page page{request.kind, request.range, request.offset, 0U, std::vector<core::Instruction>{}};
        if (request.kind == Kind::instruction_events) {
            std::vector<core::Instruction> rows;
            std::size_t matching_count{};
            auto current = instructions_.lower_bound(request.range.start);
            for (; current != instructions_.end() && current->first.space == request.range.start.space &&
                   current->first.offset <= request.range.end.offset; ++current, ++matching_count) {
                if (matching_count >= request.offset && rows.size() < request.limit)
                    rows.push_back(current->second);
            }
            page.total_count = matching_count;
            if (request.offset > page.total_count)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Project-model instruction address offset is out of range"));
            page.rows = std::move(rows);
        } else if (request.kind == Kind::function_entries) {
            std::vector<core::FunctionSnapshot> matches;
            for (const auto& [identity, function] : functions_) {
                static_cast<void>(identity);
                if (request.range.contains(function.key.entry))
                    matches.push_back(function);
            }
            std::ranges::sort(matches, [](const auto& left, const auto& right) {
                return left.key.entry != right.key.entry ? left.key.entry < right.key.entry
                                                         : left.key.entity.value() < right.key.entity.value();
            });
            page.total_count = matches.size();
            if (request.offset > page.total_count)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Project-model function address offset is out of range"));
            const auto count = std::min(request.limit, page.total_count - request.offset);
            std::vector<core::FunctionSnapshot> rows;
            rows.reserve(count);
            for (std::size_t index = 0U; index < count; ++index)
                rows.push_back(std::move(matches[request.offset + index]));
            page.rows = std::move(rows);
        } else if (request.kind == Kind::symbols) {
            std::vector<core::Symbol> matches;
            for (const auto& [identity, symbol] : symbols_) {
                static_cast<void>(identity);
                if (symbol.address && request.range.contains(*symbol.address))
                    matches.push_back(symbol);
            }
            std::ranges::sort(matches, [](const auto& left, const auto& right) {
                if (left.address != right.address)
                    return left.address < right.address;
                return left.id.value() < right.id.value();
            });
            page.total_count = matches.size();
            if (request.offset > page.total_count)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Project-model symbol address offset is out of range"));
            const auto count = std::min(request.limit, page.total_count - request.offset);
            std::vector<core::Symbol> rows;
            rows.reserve(count);
            for (std::size_t index = 0U; index < count; ++index)
                rows.push_back(std::move(matches[request.offset + index]));
            page.rows = std::move(rows);
        } else {
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model address page row family is invalid"));
        }
        if (const auto valid = core::contracts::validate_project_model_address_page(page, request); !valid)
            return std::unexpected(valid.error());
        return page;
    }

    /// Returns a bounded keyset page from a current address index without counting or offsetting through the tail.
    /// @param request Row family and one inclusive address anchor or exclusive identity cursor.
    /// @return Typed rows, a stable continuation cursor, and a has-more bit from the pinned revision.
    [[nodiscard]] core::Result<core::contracts::ProjectModelAddressCursorPage>
    project_model_address_cursor_page(
        const core::contracts::ProjectModelAddressCursorPageRequest& request) const override {
        using Kind = core::contracts::ProjectModelAddressPageKind;
        using Page = core::contracts::ProjectModelAddressCursorPage;
        if ((request.start_address.has_value() == request.cursor.has_value()) || request.limit == 0U ||
            request.limit > core::contracts::maximum_project_model_enumeration_page_size ||
            (request.start_address && request.start_address->space.empty()) ||
            (request.cursor && (request.cursor->address.space.empty() || request.cursor->entity_id.empty() ||
                                request.cursor->entity_id.size() > 4096U)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Project-model address cursor request is outside its supported bounds"));

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->address_cursor_page(request);
            if (!selected)
                return std::unexpected(selected.error());
            Page page{request.kind, std::vector<core::Instruction>{}, {}, std::move(selected->next_cursor),
                      selected->has_more};
            if (request.kind == Kind::instruction_events) {
                std::vector<core::Instruction> rows;
                page.row_sequences.reserve(selected->events.size());
                rows.reserve(selected->events.size());
                for (const auto& event : selected->events) {
                    auto decoded = decode_entity_row<core::Instruction>(
                        event, [](const auto& model) { return model.instructions(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    rows.push_back(std::move(*decoded));
                    page.row_sequences.push_back(event.global_sequence);
                }
                page.rows = std::move(rows);
            } else if (request.kind == Kind::function_entries) {
                std::vector<core::FunctionSnapshot> rows;
                page.row_sequences.reserve(selected->events.size());
                rows.reserve(selected->events.size());
                for (const auto& event : selected->events) {
                    auto decoded = decode_entity_row<core::FunctionSnapshot>(
                        event, [](const auto& model) { return model.functions(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    rows.push_back(std::move(*decoded));
                    page.row_sequences.push_back(event.global_sequence);
                }
                page.rows = std::move(rows);
            } else if (request.kind == Kind::symbols) {
                std::vector<core::Symbol> rows;
                page.row_sequences.reserve(selected->events.size());
                rows.reserve(selected->events.size());
                for (const auto& event : selected->events) {
                    auto decoded = decode_entity_row<core::Symbol>(
                        event, [](const auto& model) { return model.symbols(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    rows.push_back(std::move(*decoded));
                    page.row_sequences.push_back(event.global_sequence);
                }
                page.rows = std::move(rows);
            } else {
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Project-model address cursor row family is invalid"));
            }
            if (const auto valid = core::contracts::validate_project_model_address_cursor_page(page, request); !valid)
                return std::unexpected(valid.error());
            return page;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite entity query is unavailable"));

        std::shared_lock lock(mutex_);
        const auto after = [&](const core::Address& address, std::string_view entity_id) {
            if (request.start_address)
                return address.space == request.start_address->space &&
                       address.offset >= request.start_address->offset;
            return address.space == request.cursor->address.space &&
                   (request.cursor->address < address ||
                    (request.cursor->address == address && request.cursor->entity_id < entity_id));
        };
        Page page{request.kind, std::vector<core::Instruction>{}, {}, std::nullopt, false};
        const auto finish = [&](auto rows) -> core::Result<Page> {
            std::ranges::sort(rows, [](const auto& left, const auto& right) {
                const auto left_address = [&]() -> const core::Address& {
                    if constexpr (std::is_same_v<std::remove_cvref_t<decltype(left)>, core::Instruction>)
                        return left.key.address;
                    else if constexpr (std::is_same_v<std::remove_cvref_t<decltype(left)>, core::FunctionSnapshot>)
                        return left.key.entry;
                    else
                        return *left.address;
                }();
                const auto right_address = [&]() -> const core::Address& {
                    if constexpr (std::is_same_v<std::remove_cvref_t<decltype(right)>, core::Instruction>)
                        return right.key.address;
                    else if constexpr (std::is_same_v<std::remove_cvref_t<decltype(right)>, core::FunctionSnapshot>)
                        return right.key.entry;
                    else
                        return *right.address;
                }();
                const auto& left_id = [&]() -> const std::string& {
                    if constexpr (std::is_same_v<std::remove_cvref_t<decltype(left)>, core::Instruction>)
                        return left.key.entity.value();
                    else if constexpr (std::is_same_v<std::remove_cvref_t<decltype(left)>, core::FunctionSnapshot>)
                        return left.key.entity.value();
                    else
                        return left.id.value();
                }();
                const auto& right_id = [&]() -> const std::string& {
                    if constexpr (std::is_same_v<std::remove_cvref_t<decltype(right)>, core::Instruction>)
                        return right.key.entity.value();
                    else if constexpr (std::is_same_v<std::remove_cvref_t<decltype(right)>, core::FunctionSnapshot>)
                        return right.key.entity.value();
                    else
                        return right.id.value();
                }();
                return left_address != right_address ? left_address < right_address : left_id < right_id;
            });
            page.has_more = rows.size() > request.limit;
            if (page.has_more)
                rows.resize(request.limit);
            if (!rows.empty()) {
                const auto& last = rows.back();
                if constexpr (std::is_same_v<typename decltype(rows)::value_type, core::Instruction>)
                    page.next_cursor = core::contracts::ProjectModelAddressCursor{last.key.address,
                                                                                  last.key.entity.value()};
                else if constexpr (std::is_same_v<typename decltype(rows)::value_type, core::FunctionSnapshot>)
                    page.next_cursor = core::contracts::ProjectModelAddressCursor{last.key.entry,
                                                                                  last.key.entity.value()};
                else
                    page.next_cursor = core::contracts::ProjectModelAddressCursor{*last.address, last.id.value()};
            }
            page.rows = std::move(rows);
            if (const auto valid = core::contracts::validate_project_model_address_cursor_page(page, request); !valid)
                return std::unexpected(valid.error());
            return page;
        };
        if (request.kind == Kind::instruction_events) {
            std::vector<core::Instruction> rows;
            for (const auto& [address, instruction] : instructions_)
                if (after(address, instruction.key.entity.value()))
                    rows.push_back(instruction);
            return finish(std::move(rows));
        }
        if (request.kind == Kind::function_entries) {
            std::vector<core::FunctionSnapshot> rows;
            for (const auto& [identity, function] : functions_) {
                static_cast<void>(identity);
                if (after(function.key.entry, function.key.entity.value()))
                    rows.push_back(function);
            }
            return finish(std::move(rows));
        }
        if (request.kind == Kind::symbols) {
            std::vector<core::Symbol> rows;
            for (const auto& [identity, symbol] : symbols_) {
                static_cast<void>(identity);
                if (symbol.address && after(*symbol.address, symbol.id.value()))
                    rows.push_back(symbol);
            }
            return finish(std::move(rows));
        }
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Project-model address cursor row family is invalid"));
    }

    /// Returns a bounded globally address-ordered page of direct instruction events without offset paging.
    /// @param request Exclusive global address cursor and maximum row count.
    /// @return Typed instruction snapshots, durable sequences, and a continuation cursor.
    [[nodiscard]] core::Result<core::contracts::ProjectModelInstructionCursorPage>
    project_model_instruction_cursor_page(
        const core::contracts::ProjectModelInstructionCursorPageRequest& request) const override {
        using Page = core::contracts::ProjectModelInstructionCursorPage;
        if (request.limit == 0U || request.limit > core::contracts::maximum_project_model_enumeration_page_size ||
            (request.cursor && (request.cursor->address.space.empty() || request.cursor->entity_id.empty() ||
                                request.cursor->entity_id.size() > 4096U)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Project-model global instruction cursor request is outside its supported bounds"));

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->instruction_cursor_page(request);
            if (!selected)
                return std::unexpected(selected.error());
            Page page;
            page.next_cursor = std::move(selected->next_cursor);
            page.has_more = selected->has_more;
            page.instructions.reserve(selected->events.size());
            page.row_sequences.reserve(selected->events.size());
            for (const auto& event : selected->events) {
                auto decoded = decode_entity_row<core::Instruction>(
                    event, [](const auto& model) { return model.instructions(); });
                if (!decoded)
                    return std::unexpected(decoded.error());
                page.instructions.push_back(std::move(*decoded));
                page.row_sequences.push_back(event.global_sequence);
            }
            if (const auto valid = core::contracts::validate_project_model_instruction_cursor_page(page, request);
                !valid)
                return std::unexpected(valid.error());
            return page;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite instruction cursor query is unavailable"));

        std::shared_lock lock(mutex_);
        auto current = request.cursor ? instructions_.upper_bound(request.cursor->address) : instructions_.begin();
        Page page;
        page.instructions.reserve(request.limit);
        page.row_sequences.reserve(request.limit);
        for (; current != instructions_.end() && page.instructions.size() <= request.limit; ++current) {
            const auto sequence = instruction_sequences_.find(current->first);
            page.instructions.push_back(current->second);
            page.row_sequences.push_back(sequence == instruction_sequences_.end() ? 0U : sequence->second);
        }
        page.has_more = page.instructions.size() > request.limit;
        if (page.has_more) {
            page.instructions.pop_back();
            page.row_sequences.pop_back();
        }
        if (!page.instructions.empty()) {
            const auto& last = page.instructions.back();
            page.next_cursor = core::contracts::ProjectModelAddressCursor{last.key.address, last.key.entity.value()};
        }
        if (const auto valid = core::contracts::validate_project_model_instruction_cursor_page(page, request); !valid)
            return std::unexpected(valid.error());
        return page;
    }

    /// Returns a bounded globally ordered function page from the current SQLite entry index.
    /// @param request Exclusive function cursor and maximum row count.
    /// @return Function snapshots, durable sequences, and a continuation key.
    [[nodiscard]] core::Result<core::contracts::ProjectModelFunctionCursorPage>
    project_model_function_cursor_page(
        const core::contracts::ProjectModelFunctionCursorPageRequest& request) const override {
        using Page = core::contracts::ProjectModelFunctionCursorPage;
        if (request.limit == 0U || request.limit > core::contracts::maximum_project_model_enumeration_page_size ||
            (request.cursor && (request.cursor->address_space.empty() || request.cursor->function_id.empty() ||
                                request.cursor->function_id.size() > 4096U)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Project-model global function cursor request is outside its supported bounds"));

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->function_cursor_page(request);
            if (!selected)
                return std::unexpected(selected.error());
            Page page;
            page.next_cursor = std::move(selected->next_cursor);
            page.has_more = selected->has_more;
            page.functions.reserve(selected->events.size());
            page.row_sequences.reserve(selected->events.size());
            for (const auto& event : selected->events) {
                auto decoded = decode_entity_row<core::FunctionSnapshot>(
                    event, [](const auto& model) { return model.functions(); });
                if (!decoded)
                    return std::unexpected(decoded.error());
                page.functions.push_back(std::move(*decoded));
                page.row_sequences.push_back(event.global_sequence);
            }
            if (const auto valid = core::contracts::validate_project_model_function_cursor_page(page, request);
                !valid)
                return std::unexpected(valid.error());
            return page;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite function cursor query is unavailable"));

        std::shared_lock lock(mutex_);
        // Small in-memory test providers have no persistent address index. Keep their fallback explicitly bounded;
        // project-sized models must use the SQLite cursor above rather than scan the full function map per page.
        constexpr std::size_t maximum_memory_function_cursor_rows{512U};
        if (functions_.size() > maximum_memory_function_cursor_rows)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Large function cursor pages require the indexed SQLite project query"));
        const auto key = [](const core::FunctionSnapshot& function) {
            return std::tuple{std::string_view{function.key.entry.space.name()}, function.key.entry.offset,
                              std::string_view{function.key.entity.value()}};
        };
        std::vector<core::FunctionSnapshot> candidates;
        candidates.reserve(functions_.size());
        for (const auto& [identity, function] : functions_) {
            static_cast<void>(identity);
            if (!request.cursor ||
                std::tuple{std::string_view{request.cursor->address_space}, request.cursor->entry_offset,
                           std::string_view{request.cursor->function_id}} < key(function))
                candidates.push_back(function);
        }
        std::ranges::sort(candidates, [&](const auto& left, const auto& right) { return key(left) < key(right); });
        Page page;
        page.has_more = candidates.size() > request.limit;
        if (page.has_more)
            candidates.resize(request.limit);
        page.functions = std::move(candidates);
        page.row_sequences.resize(page.functions.size());
        if (!page.functions.empty()) {
            const auto& last = page.functions.back();
            page.next_cursor = core::contracts::ProjectModelFunctionCursor{
                std::string{last.key.entry.space.name()}, last.key.entry.offset, last.key.entity.value()};
        }
        if (const auto valid = core::contracts::validate_project_model_function_cursor_page(page, request); !valid)
            return std::unexpected(valid.error());
        return page;
    }

    /// Reads one exact function or symbol name-and-namespace page through the indexed project query provider.
    /// @param search Exact case-sensitive name and namespace selection.
    /// @param offset Zero-based page position in stable entity-ID order.
    /// @param limit Maximum typed rows to return, capped by the project-query contract.
    /// @return Stable result count and typed rows, or a validation, index, event, or reducer error.
    [[nodiscard]] core::Result<core::contracts::ProjectModelNameSearchPage>
    project_model_name_search_page(const core::contracts::ProjectModelNameSearch& search, std::size_t offset,
                                   std::size_t limit) const override {
        using SearchKind = core::contracts::ProjectModelNameSearchKind;
        using Page = core::contracts::ProjectModelNameSearchPage;
        using core::contracts::maximum_project_model_enumeration_page_size;
        if (search.name.empty() || search.name.size() > 4096U || search.namespace_name.size() > 4096U ||
            (search.all_namespaces && !search.namespace_name.empty()) ||
            limit == 0U || limit > maximum_project_model_enumeration_page_size ||
            offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model exact-name search is outside its supported bounds"));

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->named_search_page(search, offset, limit);
            if (!selected)
                return std::unexpected(selected.error());
            Page page{search.kind, offset, selected->total_count, std::vector<core::FunctionSnapshot>{}};
            if (search.kind == SearchKind::functions) {
                std::vector<core::FunctionSnapshot> rows;
                rows.reserve(selected->events.size());
                for (const auto& event : selected->events) {
                    auto decoded = decode_entity_row<core::FunctionSnapshot>(
                        event, [](const auto& model) { return model.functions(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    rows.push_back(std::move(*decoded));
                }
                if (const auto hydrated = hydrate_namespace_names(std::span{rows}); !hydrated)
                    return std::unexpected(hydrated.error());
                if (std::ranges::any_of(rows, [&search](const auto& function) {
                        return function.name != search.name ||
                               (!search.all_namespaces && function.namespace_name != search.namespace_name);
                    }))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Function name index returned an entity outside the requested exact match"));
                page.rows = std::move(rows);
            } else if (search.kind == SearchKind::symbols || search.kind == SearchKind::global_symbols) {
                std::vector<core::Symbol> rows;
                rows.reserve(selected->events.size());
                for (const auto& event : selected->events) {
                    auto decoded = decode_entity_row<core::Symbol>(
                        event, [](const auto& model) { return model.symbols(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    rows.push_back(std::move(*decoded));
                }
                if (const auto hydrated = hydrate_namespace_names(std::span{rows}); !hydrated)
                    return std::unexpected(hydrated.error());
                const auto is_global_symbol = [](const core::Symbol& symbol) {
                    return symbol.kind == core::SymbolKind::data || symbol.source == core::SymbolSource::pdb ||
                           symbol.id.value().starts_with("pdb-");
                };
                if (std::ranges::any_of(rows, [&search, &is_global_symbol](const auto& symbol) {
                        return symbol.name != search.name ||
                               (!search.all_namespaces && symbol.namespace_name != search.namespace_name) ||
                               (search.kind == SearchKind::global_symbols &&
                                (!is_global_symbol(symbol) || !symbol.address.has_value()));
                    }))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Symbol name index returned an entity outside the requested exact match"));
                page.rows = std::move(rows);
            } else {
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Project-model exact-name search family is invalid"));
            }
            if (const auto valid = core::contracts::validate_project_model_name_search_page(
                    page, search.kind, offset, limit);
                !valid)
                return std::unexpected(valid.error());
            return page;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite entity query is unavailable"));

        std::shared_lock lock(mutex_);
        Page page{search.kind, offset, 0U, std::vector<core::FunctionSnapshot>{}};
        if (search.kind == SearchKind::functions) {
            std::vector<core::FunctionSnapshot> matches;
            for (const auto& [entry, function] : functions_) {
                static_cast<void>(entry);
                if (function.name == search.name &&
                    (search.all_namespaces || function.namespace_name == search.namespace_name))
                    matches.push_back(function);
            }
            page.total_count = matches.size();
            if (offset > page.total_count)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Project-model name-search offset exceeds its match count"));
            std::ranges::sort(matches, {}, [](const auto& function) { return function.key.entity.value(); });
            page.rows = std::vector<core::FunctionSnapshot>(
                matches.begin() + static_cast<std::ptrdiff_t>(offset),
                matches.begin() + static_cast<std::ptrdiff_t>(offset + std::min(limit, matches.size() - offset)));
        } else if (search.kind == SearchKind::symbols || search.kind == SearchKind::global_symbols) {
            std::vector<core::Symbol> matches;
            for (const auto& [id, symbol] : symbols_) {
                static_cast<void>(id);
                const bool global_symbol = symbol.kind == core::SymbolKind::data ||
                                           symbol.source == core::SymbolSource::pdb ||
                                           symbol.id.value().starts_with("pdb-");
                if (symbol.name == search.name &&
                    (search.all_namespaces || symbol.namespace_name == search.namespace_name) &&
                    (search.kind != SearchKind::global_symbols ||
                     (global_symbol && symbol.address.has_value())))
                    matches.push_back(symbol);
            }
            page.total_count = matches.size();
            if (offset > page.total_count)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Project-model name-search offset exceeds its match count"));
            page.rows = std::vector<core::Symbol>(
                matches.begin() + static_cast<std::ptrdiff_t>(offset),
                matches.begin() + static_cast<std::ptrdiff_t>(offset + std::min(limit, matches.size() - offset)));
        } else {
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model exact-name search family is invalid"));
        }
        if (const auto valid = core::contracts::validate_project_model_name_search_page(
                page, search.kind, offset, limit);
            !valid)
            return std::unexpected(valid.error());
        return page;
    }

    /// Reads a bounded substring-search page from the pinned SQLite function-name projection.
    /// @param request Literal name query, optional last-modified/entity cursor, and result limit.
    /// @return Stable total match count and newest-first decoded snapshots, or an index/storage diagnostic.
    [[nodiscard]] core::Result<core::contracts::ProjectModelFunctionTextSearchPage>
    project_model_function_text_search_page(
        const core::contracts::ProjectModelFunctionTextSearchRequest& request) const override {
        using Page = core::contracts::ProjectModelFunctionTextSearchPage;
        using core::contracts::validate_project_model_function_text_search_page;
        if (request.query.size() > 4096U || request.limit == 0U ||
            request.limit > core::contracts::maximum_project_model_enumeration_page_size ||
            (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model function text search is outside its supported bounds"));

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->function_text_search_page(request);
            if (!selected) {
                log_entity_query_failure("function_text_search_page", selected.error());
                return std::unexpected(selected.error());
            }
            Page page{selected->total_count, {}};
            page.rows.reserve(selected->events.size());
            for (const auto& event : selected->events) {
                auto decoded = decode_function_entity_row(event);
                if (!decoded) {
                    log_entity_query_failure("function_text_search_page_decode", decoded.error());
                    return std::unexpected(decoded.error());
                }
                page.rows.push_back({std::move(*decoded), event.created_at});
            }
            if (const auto valid = validate_project_model_function_text_search_page(request, page); !valid) {
                log_entity_query_failure("function_text_search_page_validate", valid.error());
                return std::unexpected(valid.error());
            }
            return page;
        }
        if (pinned_entity_query_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite function search query is unavailable"));
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "Project-model function text search requires an indexed SQLite entity query"));
    }

    /// Returns exact import/export/global totals and copies only the bounded SQLite-selected symbol rows.
    /// @param request Literal text, symbol family/category, optional continuation cursor, and page size.
    /// @return Validated symbol-search rows from this pinned revision, or an index/storage diagnostic.
    [[nodiscard]] core::Result<core::contracts::ProjectModelSymbolTextSearchPage>
    project_model_symbol_text_search_page(
        const core::contracts::ProjectModelSymbolTextSearchRequest& request) const override {
        using Page = core::contracts::ProjectModelSymbolTextSearchPage;
        using core::contracts::validate_project_model_symbol_text_search_page;
        if (request.query.size() > 4096U || request.limit == 0U ||
            request.limit > core::contracts::maximum_project_model_enumeration_page_size ||
            (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model symbol text search is outside its supported bounds"));

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->symbol_text_search_page(request);
            if (!selected) {
                log_entity_query_failure("symbol_text_search_page", selected.error());
                return std::unexpected(selected.error());
            }
            Page page{std::move(selected->category_counts), std::move(selected->rows)};
            if (const auto valid = validate_project_model_symbol_text_search_page(request, page); !valid) {
                log_entity_query_failure("symbol_text_search_page_validate", valid.error());
                return std::unexpected(valid.error());
            }
            return page;
        }
        if (pinned_entity_query_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite symbol search query is unavailable"));
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "Project-model symbol text search requires an indexed SQLite entity query"));
    }

    /// Selects type and field text matches in SQLite before hydrating only the result pages' parent types.
    /// @param request Search text, category/group selection, continuation cursor, and per-group result limit.
    /// @return Exact result-group counts and bounded matches with unique parent descriptors.
    [[nodiscard]] core::Result<core::contracts::ProjectModelTypeTextSearchPage>
    project_model_type_text_search_page(
        const core::contracts::ProjectModelTypeTextSearchRequest& request) const override {
        using Page = core::contracts::ProjectModelTypeTextSearchPage;
        using core::contracts::validate_project_model_type_text_search_page;
        if (request.query.size() > 4096U || request.limit == 0U ||
            request.limit > core::contracts::maximum_project_model_enumeration_page_size ||
            (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model type text search is outside its supported bounds"));

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->type_text_search_page(request);
            if (!selected) {
                log_entity_query_failure("type_text_search_page", selected.error());
                return std::unexpected(selected.error());
            }
            Page page;
            page.category_counts = std::move(selected->category_counts);
            page.matches.reserve(selected->matches.size());
            for (auto& match : selected->matches)
                page.matches.push_back({std::move(match.entity_id), std::move(match.type_id),
                                        std::move(match.category), std::move(match.relative_path),
                                        match.last_modified_at});
            page.types.reserve(selected->type_events.size());
            for (const auto& event : selected->type_events) {
                auto decoded = decode_entity_row<core::DataTypeDescriptor>(
                    event, [](const auto& model) { return model.data_types(); });
                if (!decoded) {
                    log_entity_query_failure("type_text_search_page_decode", decoded.error());
                    return std::unexpected(decoded.error());
                }
                page.types.push_back(std::move(*decoded));
            }
            if (const auto hydrated = hydrate_namespace_names(std::span{page.types}); !hydrated)
                return std::unexpected(hydrated.error());
            if (const auto valid = validate_project_model_type_text_search_page(request, page); !valid) {
                log_entity_query_failure("type_text_search_page_validate", valid.error());
                return std::unexpected(valid.error());
            }
            return page;
        }
        if (pinned_entity_query_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite type-search query is unavailable"));
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "Project-model type text search requires an indexed SQLite entity query"));
    }

    /// Selects a bounded typed-data string page from this revision's SQLite trigram index.
    /// @param request Literal search text, optional continuation cursor, and result limit.
    /// @return Exact match total and validated bounded rows, or a provider/storage diagnostic.
    [[nodiscard]] core::Result<core::contracts::ProjectModelStringTextSearchPage>
    project_model_string_text_search_page(
        const core::contracts::ProjectModelStringTextSearchRequest& request) const override {
        using Page = core::contracts::ProjectModelStringTextSearchPage;
        using core::contracts::validate_project_model_string_text_search_page;
        if (request.query.size() > 4096U || request.limit == 0U ||
            request.limit > core::contracts::maximum_project_model_enumeration_page_size ||
            (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model string text search is outside its supported bounds"));

        // The durable provider owns both the exact count and bounded page; the in-memory model is not a search fallback.
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->string_text_search_page(request);
            if (!selected) {
                log_entity_query_failure("string_text_search_page", selected.error());
                return std::unexpected(selected.error());
            }
            if (const auto valid = validate_project_model_string_text_search_page(request, *selected); !valid) {
                log_entity_query_failure("string_text_search_page_validate", valid.error());
                return std::unexpected(valid.error());
            }
            return Page{selected->total_count, std::move(selected->matches)};
        }
        // A pinned snapshot cannot safely switch to a live or whole-model read when its SQLite reader is missing.
        if (pinned_entity_query_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite string search query is unavailable"));
        // Search remains unavailable until a provider can satisfy it with bounded indexed pages.
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "Project-model string text search requires an indexed SQLite entity query"));
    }

    /// Delegates namespace prefix search to the revision-pinned SQLite entity query without materializing a catalog.
    /// @param request Prefix, optional stable-identity cursor, and bounded page limit.
    /// @return Exact count and selected current namespace rows, or an argument, storage, or integrity diagnostic.
    /// @throws No exception; query-provider failures are returned as diagnostics.
    [[nodiscard]] core::Result<core::contracts::ProjectModelNamespaceTextSearchPage>
    project_model_namespace_text_search_page(
        const core::contracts::ProjectModelNamespaceTextSearchRequest& request) const override {
        using Page = core::contracts::ProjectModelNamespaceTextSearchPage;
        if (request.query.size() > 4096U || request.cursor_namespace_id.size() > 256U || request.limit == 0U ||
            request.limit > core::contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model namespace text search is outside its supported bounds"));

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->namespace_text_search_page(request);
            if (!selected) {
                log_entity_query_failure("namespace_text_search_page", selected.error());
                return std::unexpected(selected.error());
            }
            if (selected->rows.size() > request.limit)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Namespace text-search page exceeded its row bound"));
            return Page{selected->total_count, std::move(selected->rows)};
        }
        if (pinned_entity_query_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite namespace search query is unavailable"));
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "Project-model namespace text search requires an indexed SQLite entity query"));
    }

    /// Returns the most recent durable event timestamp for one aggregate identity.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    [[nodiscard]] std::optional<std::uint64_t> last_modified_at(std::string_view entity_id) const override {
        if (auto query = entity_query_handle(); query) {
            auto modified = (*query)->last_modified_at(entity_id);
            if (modified)
                return std::move(*modified);
            log_entity_query_failure("last_modified_at", modified.error());
            if (pinned_entity_query_ || uses_durable_read_head())
                return std::nullopt;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::nullopt;
        return model_query::SoftwareModelQuery::last_modified_at(query_context(), entity_id);
    }

    /// Resolves latest event timestamps for a bounded identity batch without reopening the pinned SQLite reader.
    /// @param entity_ids Entity identities in the order expected in the result.
    /// @param aggregate_kind Stable event kind that leads the target-history index.
    /// @return One timestamp per input identity, with zero for identities without durable history.
    [[nodiscard]] core::Result<std::vector<std::uint64_t>>
    last_modified_at_batch(std::span<const std::string> entity_ids,
                           std::string_view aggregate_kind) const override {
        if (entity_ids.size() > core::contracts::maximum_entity_last_modified_batch_size ||
            aggregate_kind.empty() || aggregate_kind.size() > 64U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Project-model last-modified batch is outside its supported identity or aggregate-kind limits"));
        if (auto query = entity_query_handle(); query) {
            auto modified = (*query)->last_modified_at_batch(entity_ids, aggregate_kind);
            if (modified)
                return std::move(*modified);
            log_entity_query_failure("last_modified_at_batch", modified.error());
            if (pinned_entity_query_ || uses_durable_read_head())
                return std::unexpected(modified.error());
        } else if (pinned_entity_query_ || uses_durable_read_head()) {
            return std::unexpected(query.error());
        }
        std::vector<std::uint64_t> timestamps;
        timestamps.reserve(entity_ids.size());
        for (const auto& entity_id : entity_ids)
            timestamps.push_back(model_query::SoftwareModelQuery::last_modified_at(query_context(), entity_id)
                                     .value_or(0U));
        return timestamps;
    }

    /// Resolves current bookmark IDs through the same revision-pinned SQLite reader as this project query.
    /// @param bookmark_ids Stable candidate identities, capped at the shared project-query batch size.
    /// @return Only bookmark IDs currently present in this pinned snapshot.
    [[nodiscard]] core::Result<std::vector<std::string>>
    existing_listing_bookmark_ids(std::span<const std::string> bookmark_ids) const override {
        const auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->existing_bookmark_ids(bookmark_ids);
    }

    /// Returns a copy of one exact instruction.
    /// @param address Exact address of the instruction to retrieve.
    [[nodiscard]] std::optional<core::Instruction> instruction_at(core::Address address) const override {
        std::optional<core::Instruction> legacy;
        std::optional<std::uint64_t> legacy_sequence;
        if (auto entity_query = entity_query_handle(); entity_query) {
            const auto selected = (*entity_query)->instruction_at(address);
            if (!selected) {
                log_entity_query_failure("instruction_at", selected.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::nullopt;
            } else if (*selected) {
                auto decoded = decode_entity_row<core::Instruction>(
                    **selected, [](const auto& model) { return model.instructions(); });
                if (!decoded) {
                    log_entity_query_failure("instruction_at_decode", decoded.error());
                    if (pinned_entity_query_ || uses_durable_read_head())
                        return std::nullopt;
                } else {
                    legacy = std::move(*decoded);
                    legacy_sequence = (**selected).global_sequence;
                }
            }
        } else if (!pinned_entity_query_ && !uses_durable_read_head()) {
            legacy = model_query::SoftwareModelQuery::instruction_at(query_context(), address);
        }
        if (legacy && !legacy_sequence) {
            std::shared_lock lock(mutex_);
            if (const auto sequence = instruction_sequences_.find(address); sequence != instruction_sequences_.end())
                legacy_sequence = sequence->second;
        }
        if (!reference_store_)
            return legacy;
        auto query = listing_query_handle();
        if (!query) {
            log_listing_query_failure("instruction_at", query.error());
            return legacy;
        }
        auto lookup = (*query)->lookup(address);
        if (!lookup) {
            log_listing_query_failure("instruction_at", lookup.error());
            return legacy;
        }
        if (!lookup->instruction)
            return legacy;
        if (legacy) {
            if (!legacy_sequence) {
                log_listing_query_failure(
                    "instruction_at", core::Error::make(
                                          core::DiagnosticCode::event_corrupt,
                                          "A legacy instruction snapshot duplicates the active chunk instruction"));
                return std::nullopt;
            }
            // Direct legacy rows and chunk-backed instructions can overlap during incremental migration or a user
            // edit. The later event is the visible instruction; treating every overlap as corrupt rejected valid
            // interactive overrides and migration transitions.
            if (*legacy_sequence > lookup->instruction->publication_sequence)
                return legacy;
        }
        return lookup->instruction->instruction;
    }

    /// Returns reusable legacy p-code only when no newer active chunk publication shadows that address.
    /// @param address Exact code address whose already computed p-code may be reused during decompilation.
    /// @return Instruction with nonempty p-code, or empty when the caller should decode from immutable memory bytes.
    [[nodiscard]] std::optional<core::Instruction> instruction_with_pcode_at(core::Address address) const override {
        std::optional<core::Instruction> legacy;
        std::uint64_t legacy_sequence{};
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->instruction_at(address);
            if (!selected) {
                log_entity_query_failure("instruction_with_pcode_at", selected.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::nullopt;
            } else if (*selected) {
                auto decoded = decode_entity_row<core::Instruction>(
                    **selected, [](const auto& model) { return model.instructions(); });
                if (!decoded) {
                    log_entity_query_failure("instruction_with_pcode_at_decode", decoded.error());
                    if (pinned_entity_query_ || uses_durable_read_head())
                        return std::nullopt;
                } else {
                    legacy_sequence = (**selected).global_sequence;
                    legacy = std::move(*decoded);
                }
            }
        } else if (!pinned_entity_query_ && !uses_durable_read_head()) {
            legacy = model_query::SoftwareModelQuery::instruction_at(query_context(), address);
            std::shared_lock lock(mutex_);
            const auto found = instruction_sequences_.find(address);
            if (found != instruction_sequences_.end())
                legacy_sequence = found->second;
        }
        if (!legacy || legacy->pcode.operations.empty())
            return std::nullopt;
        if (!reference_store_)
            return legacy;
        auto query = listing_query_handle();
        if (!query) {
            log_listing_query_failure("instruction_with_pcode_at", query.error());
            return std::nullopt;
        }
        auto chunk_sequence = (*query)->latest_publication_sequence_covering(address);
        if (!chunk_sequence) {
            log_listing_query_failure("instruction_with_pcode_at", chunk_sequence.error());
            return std::nullopt;
        }
        // The current chunk format stores listing facts but no p-code operations, so a newer boundary must decode
        // from the pinned memory provider instead of reusing a stale legacy value at the same byte.
        return !*chunk_sequence || legacy_sequence >= **chunk_sequence ? legacy : std::nullopt;
    }

    /// Finds persisted p-code candidates with one indexed body-range query before provider callbacks request them.
    /// @param body Normalized function-body ranges to inspect.
    /// @return Candidate event addresses, or an unsupported/storage diagnostic so callers can retain point lookups.
    [[nodiscard]] core::Result<std::vector<core::Address>>
    instruction_pcode_candidates_in(const core::AddressRangeSet& body) const override {
        auto entity_query = entity_query_handle();
        if (!entity_query)
            return std::unexpected(entity_query.error());
        auto candidates = (*entity_query)->instruction_pcode_candidates_in(body);
        if (!candidates)
            log_entity_query_failure("instruction_pcode_candidates_in", candidates.error());
        return candidates;
    }

    /// Returns one bounded page from the active chunk candidate stream in stable address order.
    /// @param offset Zero-based candidate position, counted from the selected traversal end.
    /// @param limit Maximum candidate count; the provider rejects values above 512.
    /// @param direction Ascending or descending address/candidate traversal.
    /// @param cancellation Cooperative stop request checked by the SQLite and object reader.
    /// @param access Cache priority forwarded to SQLite-backed listing reads; the legacy fallback ignores it.
    /// @return Stable count and bounded candidate values, or a storage, validation, or cancellation diagnostic.
    [[nodiscard]] core::Result<core::contracts::ListingQueryPage>
    listing_page(std::size_t offset, std::size_t limit, core::contracts::ListingQueryDirection direction,
                 std::stop_token cancellation = {},
                 core::contracts::QueryAccessPattern access = core::contracts::QueryAccessPattern::interactive) const override {
        auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->page(offset, limit, direction, cancellation, access);
    }

    /// Returns one bounded keyset page without calculating a project-wide candidate total.
    /// @param start_address Optional inclusive address anchor for a new traversal.
    /// @param cursor Optional exclusive keyset continuation from the previous page.
    /// @param limit Maximum candidate count accepted by the listing query contract.
    /// @param direction Ascending or descending candidate traversal.
    /// @param cancellation Cooperative stop request checked by SQLite and object reads.
    /// @param access Cache priority forwarded to the bounded listing reader.
    /// @return Bounded candidate page and a cursor for the next request, or a storage/validation diagnostic.
    [[nodiscard]] core::Result<core::contracts::ListingQueryCursorPage>
    listing_cursor_page(std::optional<core::Address> start_address,
                        std::optional<core::contracts::ListingQueryCursor> cursor, std::size_t limit,
                        core::contracts::ListingQueryDirection direction, std::stop_token cancellation = {},
                        core::contracts::QueryAccessPattern access = core::contracts::QueryAccessPattern::interactive) const override {
        auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->cursor_page(std::move(start_address), std::move(cursor), limit, direction, cancellation,
                                     access);
    }

    /// Streams the active Listing once and passes ordered rows in bounded batches to the caller.
    /// @param visitor Receives ordered batches whose maximum size is the public 512-row query bound.
    /// @param cancellation Cooperative stop request forwarded to SQLite and checked before every batch.
    /// @return Success after one complete pass, or the first storage, callback, or cancellation diagnostic.
    [[nodiscard]] core::Result<void> for_each_listing_instruction_batch(
        const core::contracts::ListingInstructionBatchVisitor& visitor,
        std::stop_token cancellation = {}) const override {
        telemetry::Span span{"projection.listing.sequential_batch_scan", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        if (!visitor) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "A sequential Listing scan requires a batch visitor");
            span.fail(error, "validate_visitor");
            return std::unexpected(error);
        }
        auto query = listing_query_handle();
        if (!query) {
            log_listing_query_failure("for_each_listing_instruction_batch", query.error());
            span.fail(query.error(), "open_listing_query");
            return std::unexpected(query.error());
        }

        std::size_t visited_rows{};
        std::size_t batch_count{};
        const auto scanned = (*query)->for_each_instruction_batch(
            [&](std::span<core::contracts::ListingQueryRecord> batch) -> core::Result<void> {
                if (auto delivered = visitor(batch); !delivered)
                    return delivered;
                visited_rows += batch.size();
                ++batch_count;
                return {};
            },
            cancellation);
        if (!scanned) {
            log_listing_query_failure("for_each_listing_instruction_batch", scanned.error());
            span.fail(scanned.error(), "stream_listing_rows");
            return std::unexpected(scanned.error());
        }
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(visited_rows));
        span.attribute("recode.project_query.batch_count", static_cast<std::int64_t>(batch_count));
        span.result("listing_batches_streamed");
        return {};
    }

    /// Reads compact analysis facts from the same pinned SQLite Listing as the full-row stream.
    /// @param space Address space to scan without materializing other address-space records.
    /// @param visitor Receives ordered batches whose maximum size is the public 512-row query bound.
    /// @param cancellation Cooperative stop request checked by the SQLite and object reader.
    /// @return Success after one complete pass, or a storage, validation, callback, or cancellation diagnostic.
    [[nodiscard]] core::Result<void> for_each_listing_instruction_flow_batch(
        const core::AddressSpaceId& space, const core::contracts::ListingInstructionFlowBatchVisitor& visitor,
        std::stop_token cancellation = {}) const override {
        telemetry::Span span{"projection.listing.instruction_flow_batch_scan", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        if (!visitor) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "A Listing flow scan requires a batch visitor");
            span.fail(error, "validate_visitor");
            return std::unexpected(error);
        }
        auto query = listing_query_handle();
        if (!query) {
            span.fail(query.error(), "open_listing_query");
            return std::unexpected(query.error());
        }
        std::size_t visited_rows{};
        std::size_t batch_count{};
        const auto scanned = (*query)->for_each_instruction_flow_batch(
            space.name(),
            [&](std::span<const core::contracts::ListingInstructionFlowFact> batch) -> core::Result<void> {
                if (auto delivered = visitor(batch); !delivered)
                    return delivered;
                visited_rows += batch.size();
                ++batch_count;
                return {};
            },
            cancellation);
        if (!scanned) {
            log_listing_query_failure("for_each_listing_instruction_flow_batch", scanned.error());
            span.fail(scanned.error(), "stream_listing_flow");
            return std::unexpected(scanned.error());
        }
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(visited_rows));
        span.attribute("recode.project_query.batch_count", static_cast<std::int64_t>(batch_count));
        span.result("listing_flow_batches_streamed");
        return {};
    }

    /// Returns one bounded page for an exact address-space range, preserving all alternatives and overlaps.
    /// @param range Inclusive address and page selection contract.
    /// @param cancellation Cooperative stop request checked by the SQLite and object reader.
    /// @param access Cache priority forwarded to SQLite-backed listing reads; the legacy fallback ignores it.
    /// @return Stable matching count and bounded candidates, or a storage, validation, or cancellation diagnostic.
    [[nodiscard]] core::Result<core::contracts::ListingQueryPage>
    listing_range_page(const core::contracts::ListingQueryRange& range,
                       std::stop_token cancellation = {},
                       core::contracts::QueryAccessPattern access = core::contracts::QueryAccessPattern::interactive) const override {
        auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->range_page(range, cancellation, access);
    }

    /// Returns the exact mixed Listing length from compact SQLite per-scope counters.
    [[nodiscard]] core::Result<std::size_t> listing_view_count(bool expand_unknown_bytes) const override {
        if (!pinned_listing_query_ && reference_store_) {
            const auto snapshot = pinned_snapshot();
            if (snapshot && snapshot.get() != this)
                return snapshot->listing_view_count(expand_unknown_bytes);
        }
        const auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->view_count(expand_unknown_bytes);
    }

    /// Returns a position-addressed mixed Listing page by materializing semantic facts only for the selected 16 KiB
    /// scope(s). Expanded unknown bytes remain compressed as gaps until the requested page is emitted.
    [[nodiscard]] core::Result<core::contracts::ListingViewPage>
    listing_view_page(std::size_t offset, std::size_t limit, bool expand_unknown_bytes,
                      std::stop_token cancellation = {}) const override {
        using Page = core::contracts::ListingViewPage;
        if (limit == 0U || limit > core::contracts::maximum_listing_query_page_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "Mixed Listing page limit must be from 1 through 512"));
        if (!pinned_listing_query_ && reference_store_) {
            const auto snapshot = pinned_snapshot();
            if (snapshot && snapshot.get() != this)
                return snapshot->listing_view_page(offset, limit, expand_unknown_bytes, cancellation);
        }
        const auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        const auto total = (*query)->view_count(expand_unknown_bytes);
        if (!total)
            return std::unexpected(total.error());
        Page page{offset, *total, {}};
        if (offset > *total || offset == *total)
            return page;
        page.rows.reserve(std::min(limit, *total - offset));
        auto selected_scope = (*query)->view_scope_at_position(offset, expand_unknown_bytes);
        if (!selected_scope)
            return std::unexpected(selected_scope.error());
        if (!*selected_scope)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite mixed Listing ranks do not contain the requested absolute position"));
        auto scope = std::move(**selected_scope);
        auto local_prefix = static_cast<std::uint64_t>(offset) - scope.prefix_rows;
        while (page.rows.size() < limit) {
            if (cancellation.stop_requested())
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "Mixed Listing page was cancelled between address scopes"));
            // Always retain one descriptor per unknown-byte gap. Expanding a whole 16 KiB scope into up to 16,384
            // temporary rows for a 64-row viewport made every scroll position rebuild and sort hundreds of times
            // more rows than the client requested.
            auto rows = listing_view_scope_rows(scope.address_space, scope.scope_start, cancellation);
            if (!rows)
                return std::unexpected(rows.error());
            const auto& scope_rows = **rows;
            const auto compact_count = static_cast<std::size_t>(scope.compact_rows);
            if (scope_rows.size() != compact_count)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Mixed Listing scope rows disagree with the persisted exact count index"));
            std::vector<std::size_t> expanded_prefix;
            std::size_t expanded_count{};
            if (expand_unknown_bytes) {
                expanded_prefix.resize(scope_rows.size() + 1U);
                for (std::size_t index{}; index < scope_rows.size(); ++index) {
                    const auto& row = scope_rows[index];
                    const auto weight = row.kind == core::contracts::ListingViewRowKind::unknown_bytes
                                            ? row.byte_length
                                            : std::uint64_t{1};
                    if (weight > std::numeric_limits<std::size_t>::max() - expanded_count)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Expanded Listing scope row count exceeds the addressable page range"));
                    expanded_count += static_cast<std::size_t>(weight);
                    expanded_prefix[index + 1U] = expanded_count;
                }
                if (expanded_count != scope.expanded_rows)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Compressed Listing scope gaps disagree with the persisted expanded row count"));
            } else {
                expanded_count = compact_count;
            }
            if (local_prefix > expanded_count)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Listing scope prefix exceeds its persisted row count"));

            std::size_t row_index{};
            std::size_t offset_in_row{};
            if (expand_unknown_bytes && local_prefix < expanded_count) {
                const auto selected = std::upper_bound(expanded_prefix.begin(), expanded_prefix.end(),
                                                       static_cast<std::size_t>(local_prefix));
                row_index = static_cast<std::size_t>(selected - expanded_prefix.begin() - 1);
                offset_in_row = static_cast<std::size_t>(local_prefix) - expanded_prefix[row_index];
            } else {
                row_index = static_cast<std::size_t>(local_prefix);
            }
            while (row_index < scope_rows.size() && page.rows.size() < limit) {
                const auto& row = scope_rows[row_index];
                if (expand_unknown_bytes && row.kind == core::contracts::ListingViewRowKind::unknown_bytes) {
                    const auto gap_length = static_cast<std::size_t>(row.byte_length);
                    for (auto byte_offset = offset_in_row;
                         byte_offset < gap_length && page.rows.size() < limit; ++byte_offset) {
                        auto expanded_row = row;
                        expanded_row.address.offset += byte_offset;
                        expanded_row.byte_length = 1U;
                        page.rows.push_back(std::move(expanded_row));
                    }
                } else {
                    page.rows.push_back(row);
                }
                offset_in_row = 0U;
                ++row_index;
            }
            if (page.rows.size() == limit)
                break;
            const auto scope_count = expand_unknown_bytes ? scope.expanded_rows : scope.compact_rows;
            if (scope_count > std::numeric_limits<std::uint64_t>::max() - scope.prefix_rows)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Mixed Listing scope position overflowed uint64"));
            scope.prefix_rows += scope_count;
            const auto next = (*query)->next_view_scope(scope.address_space, scope.scope_start);
            if (!next)
                return std::unexpected(next.error());
            if (!*next)
                break;
            scope = std::move(**next);
            local_prefix = 0U;
        }
        if (const auto valid = core::contracts::validate_listing_view_page(page, offset, limit); !valid)
            return std::unexpected(valid.error());
        return page;
    }

    /// Resolves a bounded address batch against one pinned rank snapshot without one SQLite query per address.
    [[nodiscard]] core::Result<std::vector<std::optional<core::contracts::ListingViewResolvedPosition>>>
    listing_view_resolved_positions(std::span<const core::Address> addresses, bool expand_unknown_bytes,
                                    bool include_entity_identity = true) const {
        if (addresses.size() > core::contracts::maximum_listing_query_page_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "Listing address batch exceeds 512 addresses"));
        if (!pinned_listing_query_ && reference_store_) {
            const auto snapshot = pinned_snapshot();
            if (snapshot && snapshot.get() != this) {
                if (addresses.size() == 1U) {
                    const auto resolved = snapshot->listing_view_resolve_position(addresses.front(),
                                                                                   expand_unknown_bytes);
                    if (!resolved)
                        return std::unexpected(resolved.error());
                    std::vector<std::optional<core::contracts::ListingViewResolvedPosition>> result;
                    result.push_back(*resolved);
                    return result;
                }
                const auto positions = snapshot->listing_view_positions(addresses, expand_unknown_bytes);
                if (!positions)
                    return std::unexpected(positions.error());
                if (positions->size() != addresses.size())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Pinned Listing position query returned an invalid result count"));
                std::vector<std::optional<core::contracts::ListingViewResolvedPosition>> result;
                result.reserve(addresses.size());
                for (std::size_t index{}; index < addresses.size(); ++index) {
                    if ((*positions)[index])
                        result.emplace_back(core::contracts::ListingViewResolvedPosition{
                            *(*positions)[index], core::contracts::ListingViewRowKind::instruction, {},
                            addresses[index]});
                    else
                        result.emplace_back(std::nullopt);
                }
                return result;
            }
        }
        using Resolved = core::contracts::ListingViewResolvedPosition;
        std::vector<std::optional<Resolved>> positions(addresses.size());
        if (addresses.empty())
            return positions;
        const auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        using ScopeKey = std::pair<std::string, std::uint64_t>;
        std::map<ScopeKey, std::vector<std::pair<std::size_t, core::Address>>> requests_by_scope;
        for (std::size_t index{}; index < addresses.size(); ++index) {
            const auto& address = addresses[index];
            const auto scope_start = address.offset - (address.offset % listing::instruction_chunk_scope_size);
            requests_by_scope[{std::string{address.space.name()}, scope_start}].emplace_back(index, address);
        }
        std::vector<storage_listing::ListingScopeAddress> scope_addresses;
        scope_addresses.reserve(requests_by_scope.size());
        for (const auto& [key, _] : requests_by_scope)
            scope_addresses.push_back(storage_listing::ListingScopeAddress{key.first, key.second});
        telemetry::Span position_span{"projection.listing.position_scope_lookup",
                                      telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "projection"};
        position_span.attribute("recode.listing.position.address_count",
                                static_cast<std::int64_t>(addresses.size()));
        position_span.attribute("recode.listing.position.unique_scope_count",
                                static_cast<std::int64_t>(scope_addresses.size()));
        const auto ranks = (*query)->view_scope_prefixes(scope_addresses, expand_unknown_bytes);
        if (!ranks)
            return std::unexpected(ranks.error());
        std::vector<core::MemoryRegion> known_regions;
        if (!include_entity_identity) {
            using ScopeRange = std::pair<std::uint64_t, std::uint64_t>;
            std::map<std::string, ScopeRange> region_query_ranges;
            constexpr std::uint64_t scope_size = listing::instruction_chunk_scope_size;
            for (const auto& [key, _] : requests_by_scope) {
                const auto scope_end = key.second > std::numeric_limits<std::uint64_t>::max() - (scope_size - 1U)
                                           ? std::numeric_limits<std::uint64_t>::max()
                                           : key.second + scope_size - 1U;
                const auto [range, inserted] = region_query_ranges.try_emplace(
                    key.first, ScopeRange{key.second, scope_end});
                if (!inserted) {
                    range->second.first = std::min(range->second.first, key.second);
                    range->second.second = std::max(range->second.second, scope_end);
                }
            }
            for (const auto& [address_space, range] : region_query_ranges) {
                const core::AddressSpaceId space{address_space};
                const auto regions = memory_regions_in_range(
                    core::AddressRange{core::Address{space, range.first}, core::Address{space, range.second}},
                    core::contracts::maximum_project_model_enumeration_page_size);
                if (!regions)
                    return std::unexpected(regions.error());
                known_regions.insert(known_regions.end(), regions->begin(), regions->end());
            }
        }
        std::size_t scope_index{};
        for (const auto& [key, requested_addresses] : requests_by_scope) {
            if (!(*ranks)[scope_index]) {
                ++scope_index;
                continue;
            }
            const auto& rank = *(*ranks)[scope_index++];
            std::vector<core::contracts::ListingViewRow> position_rows;
            std::shared_ptr<const std::vector<core::contracts::ListingViewRow>> identity_rows;
            const std::vector<core::contracts::ListingViewRow>* scope_rows_pointer{};
            if (include_entity_identity) {
                auto rows = listing_view_scope_rows(key.first, key.second, {},
                                                    core::contracts::QueryAccessPattern::bounded_transient);
                if (!rows)
                    return std::unexpected(rows.error());
                identity_rows = std::move(*rows);
                if (identity_rows->size() != rank.compact_rows)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Mixed Listing scope rows disagree with the persisted exact count index"));
                scope_rows_pointer = identity_rows.get();
            } else {
                // Position-only callers need ordered addresses and instruction byte lengths. Hydrating every
                // instruction, function, and symbol event in each remote scope makes edge decoration scale with
                // entire 16 KiB scopes rather than with the selected endpoints.
                auto rows = listing_view_scope_position_rows(key.first, key.second, known_regions, true);
                if (!rows)
                    return std::unexpected(rows.error());
                position_rows = std::move(*rows);
                if (position_rows.size() != rank.compact_rows)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Position-only Listing scope rows disagree with the persisted exact count index"));
                scope_rows_pointer = std::addressof(position_rows);
            }
            const auto& scope_rows = *scope_rows_pointer;
            std::vector<std::size_t> expanded_prefix;
            if (expand_unknown_bytes) {
                expanded_prefix.resize(scope_rows.size() + 1U);
                std::size_t expanded_count{};
                for (std::size_t row_index{}; row_index < scope_rows.size(); ++row_index) {
                    const auto& row = scope_rows[row_index];
                    const auto weight = row.kind == core::contracts::ListingViewRowKind::unknown_bytes
                                            ? row.byte_length
                                            : std::uint64_t{1};
                    if (weight > std::numeric_limits<std::size_t>::max() - expanded_count)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Expanded Listing scope row count exceeds the addressable position range"));
                    expanded_count += static_cast<std::size_t>(weight);
                    expanded_prefix[row_index + 1U] = expanded_count;
                }
                if (expanded_count != rank.expanded_rows)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Compressed Listing scope gaps disagree with the persisted expanded row count"));
            }
            for (const auto& [input_index, address] : requested_addresses) {
                const auto local = listing_view_local_position(scope_rows, address);
                if (local) {
                    auto local_position = *local;
                    if (expand_unknown_bytes) {
                        local_position = expanded_prefix[*local];
                        const auto& row = scope_rows[*local];
                        if (row.kind == core::contracts::ListingViewRowKind::unknown_bytes &&
                            row.address.space == address.space && address.offset >= row.address.offset &&
                            address.offset - row.address.offset < row.byte_length)
                            local_position += static_cast<std::size_t>(address.offset - row.address.offset);
                    }
                    const auto absolute = rank.prefix_rows + local_position;
                    if (absolute > std::numeric_limits<std::size_t>::max())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Listing absolute position exceeds the addressable page range"));
                    const auto& row = scope_rows[*local];
                    auto resolved_address = row.address;
                    if (expand_unknown_bytes && row.kind == core::contracts::ListingViewRowKind::unknown_bytes &&
                        row.address.space == address.space && address.offset >= row.address.offset &&
                        address.offset - row.address.offset < row.byte_length)
                        resolved_address.offset += address.offset - row.address.offset;
                    Resolved resolved{static_cast<std::size_t>(absolute), row.kind, {}, std::move(resolved_address)};
                    if (include_entity_identity) {
                        switch (row.kind) {
                            case core::contracts::ListingViewRowKind::function_header:
                                if (const auto* function = std::get_if<core::FunctionSnapshot>(&row.payload))
                                    resolved.entity_id = function->key.entity.value();
                                else
                                    return std::unexpected(core::Error::make(
                                        core::DiagnosticCode::event_corrupt,
                                        "Function-header Listing row has no function identity"));
                                break;
                            case core::contracts::ListingViewRowKind::data_symbol:
                                if (const auto* symbol = std::get_if<core::Symbol>(&row.payload))
                                    resolved.entity_id = symbol->id.value();
                                else
                                    return std::unexpected(core::Error::make(
                                        core::DiagnosticCode::event_corrupt,
                                        "Data-symbol Listing row has no symbol identity"));
                                break;
                            case core::contracts::ListingViewRowKind::segment_header:
                                if (const auto* region = std::get_if<core::MemoryRegion>(&row.payload))
                                    resolved.entity_id = region->id.value();
                                else
                                    return std::unexpected(core::Error::make(
                                        core::DiagnosticCode::event_corrupt,
                                        "Segment-header Listing row has no memory-region identity"));
                                break;
                            case core::contracts::ListingViewRowKind::instruction:
                            case core::contracts::ListingViewRowKind::unknown_bytes:
                                break;
                        }
                    }
                    positions[input_index] = std::move(resolved);
                }
            }
        }
        position_span.attribute("recode.listing.position.completed_scope_count",
                                static_cast<std::int64_t>(scope_index));
        position_span.result("positions_resolved");
        return positions;
    }

    /// Resolves a bounded address batch to positions without hydrating full page rows a second time.
    [[nodiscard]] core::Result<std::vector<std::optional<std::size_t>>>
    listing_view_positions(std::span<const core::Address> addresses, bool expand_unknown_bytes) const override {
        const auto resolved = listing_view_resolved_positions(addresses, expand_unknown_bytes, false);
        if (!resolved)
            return std::unexpected(resolved.error());
        std::vector<std::optional<std::size_t>> positions;
        positions.reserve(resolved->size());
        for (const auto& row : *resolved)
            positions.push_back(row ? std::optional<std::size_t>{row->position} : std::nullopt);
        return positions;
    }

    /// Resolves exact instruction starts through scope-grouped Listing reads, never one lookup per address.
    [[nodiscard]] core::Result<std::vector<std::uint8_t>>
    listing_instruction_flags_batch(std::span<const core::Address> addresses) const override {
        if (addresses.size() > core::contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "Listing instruction flag batch exceeds 512 addresses"));
        const auto resolved = listing_view_resolved_positions(addresses, false, false);
        if (!resolved)
            return std::unexpected(resolved.error());
        if (resolved->size() != addresses.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Listing instruction flag lookup returned a misaligned address batch"));
        std::vector<std::uint8_t> flags(addresses.size(), 0U);
        for (std::size_t index{}; index < addresses.size(); ++index) {
            const auto& row = (*resolved)[index];
            if (row && row->kind == core::contracts::ListingViewRowKind::instruction &&
                row->address == addresses[index])
                flags[index] = 1U;
        }
        return flags;
    }

    /// Resolves one address and returns its compact row identity from the same bounded scope read.
    [[nodiscard]] core::Result<std::optional<core::contracts::ListingViewResolvedPosition>>
    listing_view_resolve_position(core::Address address, bool expand_unknown_bytes) const override {
        const std::array addresses{std::move(address)};
        auto resolved = listing_view_resolved_positions(addresses, expand_unknown_bytes);
        if (!resolved)
            return std::unexpected(resolved.error());
        if (resolved->size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing position query returned an invalid result count"));
        return std::move(resolved->front());
    }

    /// Resolves section headers and inclusive end positions using the same exact mixed-row rank layout.
    [[nodiscard]] core::Result<std::vector<core::contracts::ListingViewSegment>>
    listing_view_segments(bool expand_unknown_bytes) const override {
        if (!pinned_listing_query_ && reference_store_) {
            const auto snapshot = pinned_snapshot();
            if (snapshot && snapshot.get() != this)
                return snapshot->listing_view_segments(expand_unknown_bytes);
        }
        const auto region_page = project_model_enumeration_page(
            {core::contracts::ProjectModelEnumerationKind::memory_regions}, 0U,
            core::contracts::maximum_project_model_enumeration_page_size);
        if (!region_page)
            return std::unexpected(region_page.error());
        if (region_page->total_count > core::contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Listing segment metadata exceeds the 512-region page bound"));
        const auto* region_rows = std::get_if<std::vector<core::MemoryRegion>>(&region_page->rows);
        if (region_rows == nullptr)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Mapped-memory query returned the wrong row family"));
        auto regions = *region_rows;
        std::ranges::sort(regions, {}, [](const core::MemoryRegion& region) { return region.range.start; });
        if (regions.size() > core::contracts::maximum_listing_query_page_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Listing section metadata exceeds 512 mapped regions"));
        std::vector<core::contracts::ListingViewSegment> segments;
        segments.reserve(regions.size());
        if (regions.empty())
            return segments;
        const auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        using ScopeKey = std::pair<std::string, std::uint64_t>;
        std::map<ScopeKey, std::size_t> scope_index_by_key;
        std::vector<storage_listing::ListingScopeAddress> scope_addresses;
        const auto append_scope = [&](const core::Address& address) {
            const auto scope_start = address.offset - (address.offset % listing::instruction_chunk_scope_size);
            const ScopeKey key{std::string{address.space.name()}, scope_start};
            if (scope_index_by_key.contains(key))
                return;
            scope_index_by_key.emplace(key, scope_addresses.size());
            scope_addresses.push_back(storage_listing::ListingScopeAddress{key.first, key.second});
        };
        for (const auto& region : regions) {
            append_scope(region.range.start);
            append_scope(region.range.end);
        }
        const auto ranks = (*query)->view_scope_prefixes(scope_addresses, expand_unknown_bytes);
        if (!ranks)
            return std::unexpected(ranks.error());
        using ScopeRows = std::vector<core::contracts::ListingViewRow>;
        std::map<ScopeKey, ScopeRows> cached_scope_rows;
        const auto rows_for_scope = [&](const ScopeKey& key) -> core::Result<const ScopeRows*> {
            if (const auto found = cached_scope_rows.find(key); found != cached_scope_rows.end())
                return std::addressof(found->second);
            const auto publication = (*query)->scope_has_publications(key.first, key.second);
            if (!publication)
                return std::unexpected(publication.error());
            // Read chunk candidates from their authoritative immutable objects and function/symbol positions from
            // SQLite address indexes. Neither branch hydrates event payloads for this bounded boundary scope.
            auto rows = listing_view_scope_position_rows(key.first, key.second, regions, *publication);
            if (!rows)
                return std::unexpected(rows.error());
            return std::addressof(cached_scope_rows.emplace(key, std::move(*rows)).first->second);
        };
        for (const auto& region : regions) {
            const auto start_scope = region.range.start.offset -
                                     (region.range.start.offset % listing::instruction_chunk_scope_size);
            const ScopeKey start_key{std::string{region.range.start.space.name()}, start_scope};
            const auto start_index = scope_index_by_key.at(start_key);
            if (!(*ranks)[start_index])
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Mapped-region header has no row in the mixed Listing rank index"));
            const auto& start_rank = *(*ranks)[start_index];
            auto start_rows = rows_for_scope(start_key);
            if (!start_rows)
                return std::unexpected(start_rows.error());
            const auto start_expected = static_cast<std::size_t>(start_rank.compact_rows);
            if ((*start_rows)->size() != start_expected)
            {
                const auto instructions = std::ranges::count_if(**start_rows, [](const auto& row) {
                    return row.kind == core::contracts::ListingViewRowKind::instruction;
                });
                const auto functions = std::ranges::count_if(**start_rows, [](const auto& row) {
                    return row.kind == core::contracts::ListingViewRowKind::function_header;
                });
                const auto symbols = std::ranges::count_if(**start_rows, [](const auto& row) {
                    return row.kind == core::contracts::ListingViewRowKind::data_symbol;
                });
                const auto unknown = std::ranges::count_if(**start_rows, [](const auto& row) {
                    return row.kind == core::contracts::ListingViewRowKind::unknown_bytes;
                });
                const auto headers = std::ranges::count_if(**start_rows, [](const auto& row) {
                    return row.kind == core::contracts::ListingViewRowKind::segment_header;
                });
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Mapped-region header scope disagrees with its persisted Listing rank (space=" + start_key.first +
                        ", start=" + std::to_string(start_key.second) + ", expected=" +
                        std::to_string(start_expected) + ", actual=" + std::to_string((*start_rows)->size()) +
                        ", expanded=" + std::to_string(expand_unknown_bytes) + ", instruction_rows=" +
                        std::to_string(instructions) + ", function_rows=" + std::to_string(functions) +
                        ", symbol_rows=" + std::to_string(symbols) + ", unknown_rows=" + std::to_string(unknown) +
                        ", segment_rows=" + std::to_string(headers) + ")"));
            }
            const auto header = std::ranges::find_if(**start_rows, [&](const auto& row) {
                if (row.kind != core::contracts::ListingViewRowKind::segment_header)
                    return false;
                const auto* selected = std::get_if<core::MemoryRegion>(&row.payload);
                return selected != nullptr && selected->id == region.id;
            });
            if (header == (*start_rows)->end())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Mapped region has no canonical mixed Listing header"));
            const auto header_offset = static_cast<std::size_t>(header - (*start_rows)->begin());
            const auto header_local = listing_view_expanded_prefix(**start_rows, header_offset, expand_unknown_bytes);
            const auto header_position = start_rank.prefix_rows + header_local;
            if (header_position > std::numeric_limits<std::size_t>::max())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable, "Mapped-region header position overflows size_t"));

            const auto end_scope = region.range.end.offset -
                                   (region.range.end.offset % listing::instruction_chunk_scope_size);
            const ScopeKey end_key{std::string{region.range.end.space.name()}, end_scope};
            const auto end_index = scope_index_by_key.at(end_key);
            std::size_t end_position = static_cast<std::size_t>(header_position);
            core::Address end_row_address = region.range.start;
            if ((*ranks)[end_index]) {
                const auto& end_rank = *(*ranks)[end_index];
                auto end_rows = start_scope == end_scope ? start_rows : rows_for_scope(end_key);
                if (!end_rows)
                    return std::unexpected(end_rows.error());
                const auto end_expected = static_cast<std::size_t>(end_rank.compact_rows);
                if ((*end_rows)->size() != end_expected) {
                    const auto instructions = std::ranges::count_if(**end_rows, [](const auto& row) {
                        return row.kind == core::contracts::ListingViewRowKind::instruction;
                    });
                    const auto functions = std::ranges::count_if(**end_rows, [](const auto& row) {
                        return row.kind == core::contracts::ListingViewRowKind::function_header;
                    });
                    const auto symbols = std::ranges::count_if(**end_rows, [](const auto& row) {
                        return row.kind == core::contracts::ListingViewRowKind::data_symbol;
                    });
                    const auto unknown = std::ranges::count_if(**end_rows, [](const auto& row) {
                        return row.kind == core::contracts::ListingViewRowKind::unknown_bytes;
                    });
                    const auto headers = std::ranges::count_if(**end_rows, [](const auto& row) {
                        return row.kind == core::contracts::ListingViewRowKind::segment_header;
                    });
                    std::string stored_counts;
                    if (const auto counts = (*query)->view_scope_row_counts(end_key.first, end_key.second);
                        counts && *counts) {
                        const auto& values = **counts;
                        stored_counts = ", stored=[expanded:" + std::to_string(values[0U]) + ",compact:" +
                                        std::to_string(values[1U]) + ",instructions:" +
                                        std::to_string(values[2U]) + ",functions:" + std::to_string(values[3U]) +
                                        ",symbols:" + std::to_string(values[4U]) + ",unknown_bytes:" +
                                        std::to_string(values[5U]) + ",unknown_runs:" +
                                        std::to_string(values[6U]) + ",segments:" +
                                        std::to_string(values[7U]) + "]";
                    }
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Mapped-region end scope disagrees with its persisted Listing rank (space=" + end_key.first +
                            ", start=" + std::to_string(end_key.second) + ", expected=" +
                            std::to_string(end_expected) + ", actual=" + std::to_string((*end_rows)->size()) +
                            ", expanded=" + std::to_string(expand_unknown_bytes) + ", instruction_rows=" +
                            std::to_string(instructions) + ", function_rows=" + std::to_string(functions) +
                            ", symbol_rows=" + std::to_string(symbols) + ", unknown_rows=" + std::to_string(unknown) +
                            ", segment_rows=" + std::to_string(headers) + ", section_end=" +
                            std::to_string(region.range.end.offset) + stored_counts + ")"));
                }
                const auto compact_local = listing_view_local_position(**end_rows, region.range.end);
                const auto local = compact_local
                                       ? std::optional<std::size_t>{listing_view_expanded_position(
                                             **end_rows, *compact_local, region.range.end, expand_unknown_bytes)}
                                       : std::nullopt;
                if (!local)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Mapped-region end has no exact or containing mixed Listing row"));
                const auto absolute = end_rank.prefix_rows + *local;
                if (absolute > std::numeric_limits<std::size_t>::max())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Mapped-region end row position overflows size_t"));
                end_position = static_cast<std::size_t>(absolute);
                end_row_address = listing_view_expanded_row_address(
                    **end_rows, *compact_local, region.range.end, expand_unknown_bytes);
            }
            segments.push_back(core::contracts::ListingViewSegment{
                region.id, region.range.start, region.range.end, region.name,
                static_cast<std::size_t>(header_position), end_position, std::move(end_row_address)});
        }
        return segments;
    }

    /// Finds every chunk candidate covering an address and reports a known local undecoded gap.
    /// @param address Exact address-space identity and unsigned offset to inspect.
    /// @param cancellation Cooperative stop request checked by the SQLite and object reader.
    /// @param access Cache priority forwarded to SQLite-backed listing reads; the legacy fallback ignores it.
    /// @return Alternatives or known gap bounds, or a storage or cancellation diagnostic.
    [[nodiscard]] core::Result<core::contracts::ListingAddressLookup>
    lookup_listing_address(core::Address address, std::stop_token cancellation = {},
                           core::contracts::QueryAccessPattern access = core::contracts::QueryAccessPattern::interactive) const override {
        if (!reference_store_) {
            core::contracts::ListingAddressLookup result;
            result.address = address;
            const auto legacy = model_query::SoftwareModelQuery::instruction_at(query_context(), address);
            if (legacy) {
                result.instruction = core::contracts::ListingQueryRecord{
                    *legacy, {}, legacy->provenance, legacy->provenance, legacy->key.entity.value(),
                    current_revision().value};
            }
            return result;
        }
        auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->lookup(address, cancellation, access);
    }

    /// Returns a copy of one function at its entry.
    /// @param address Entry address of the function to retrieve.
    [[nodiscard]] std::optional<core::FunctionSnapshot> function_at(core::Address address) const override {
        if (auto query = entity_query_handle(); query) {
            auto selected = (*query)->function_at(address);
            if (!selected) {
                log_entity_query_failure("function_at", selected.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::nullopt;
            } else if (!*selected) {
                return std::nullopt;
            } else {
                auto decoded = decode_function_entity_row(**selected);
                if (decoded)
                    return std::move(*decoded);
                log_entity_query_failure("function_at_decode", decoded.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::nullopt;
            }
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::nullopt;
        return model_query::SoftwareModelQuery::function_at(query_context(), address);
    }

    /// Resolves compact ABI facts for a bounded set of function entries without repeating event-log reads.
    /// @param addresses Function entries in one address space; repeated offsets are collapsed by the query provider.
    /// @return Existing prototype metadata in entry order, or a storage/decode diagnostic.
    [[nodiscard]] core::Result<std::vector<core::contracts::FunctionPrototypeMetadata>>
    function_prototypes_at(std::span<const core::Address> addresses) const override {
        telemetry::Span span{"projection.function_prototypes_at", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(addresses.size()));
        if (addresses.size() > core::contracts::maximum_function_prototype_lookup_batch_size) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Function prototype lookup exceeds its 64-entry limit");
            span.fail(error, "validate_batch_size");
            return std::unexpected(error);
        }
        const auto query = entity_query_handle();
        if (!query) {
            if (pinned_entity_query_ || uses_durable_read_head()) {
                log_entity_query_failure("function_prototypes_at", query.error());
                span.fail(query.error(), "open_entity_query");
                return std::unexpected(query.error());
            }
            auto fallback = core::contracts::IProjectQuery::function_prototypes_at(addresses);
            if (!fallback)
                span.fail(fallback.error(), "fallback_lookup");
            else
                span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(fallback->size()));
            return fallback;
        }

        auto events = (*query)->function_prototypes_at(addresses);
        if (!events) {
            log_entity_query_failure("function_prototypes_at", events.error());
            span.fail(events.error(), "load_function_prototypes");
            return std::unexpected(events.error());
        }
        std::vector<core::contracts::FunctionPrototypeMetadata> result;
        result.reserve(events->size());
        for (const auto& event : *events) {
            auto decoded = decode_entity_row<core::FunctionSnapshot>(event, [](const auto& model) {
                return model.functions();
            });
            if (!decoded) {
                log_entity_query_failure("function_prototypes_at_decode", decoded.error());
                span.fail(decoded.error(), "decode_function_prototype");
                return std::unexpected(decoded.error());
            }
            if (std::ranges::none_of(addresses, [&](const core::Address& address) {
                    return address == decoded->key.entry;
                })) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Function prototype index returned an event outside the requested entry batch");
                log_entity_query_failure("function_prototypes_at_identity", error);
                span.fail(error, "validate_function_entry");
                return std::unexpected(error);
            }
            result.push_back(core::contracts::FunctionPrototypeMetadata{
                decoded->key.entity, decoded->key.entry, decoded->name, decoded->namespace_name, decoded->external,
                decoded->no_return, decoded->signature, decoded->thunk_target, decoded->namespace_id});
        }
        if (const auto hydrated = hydrate_namespace_names(std::span{result}); !hydrated) {
            span.fail(hydrated.error(), "resolve_function_namespace_names");
            return std::unexpected(hydrated.error());
        }
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(result.size()));
        span.result(result.empty() ? "no_matches" : "loaded_batch");
        return result;
    }

    /// Returns the current function snapshot using the indexed stable entity identity.
    /// @param entity_id Stable function identity supplied by a durable runtime task.
    /// @return Current snapshot, no value for a removed function, or an SQLite/event integrity diagnostic.
    [[nodiscard]] core::Result<std::optional<core::FunctionSnapshot>>
    function_by_identity(std::string_view entity_id) const override {
        if (const auto query = entity_query_handle(); query) {
            const auto event = (*query)->function_by_identity(entity_id);
            if (!event) {
                log_entity_query_failure("function_by_identity", event.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::unexpected(event.error());
            } else if (!*event) {
                return std::optional<core::FunctionSnapshot>{};
            } else {
                auto decoded = decode_function_entity_row(**event);
                if (decoded)
                    return std::optional<core::FunctionSnapshot>{std::move(*decoded)};
                log_entity_query_failure("function_by_identity_decode", decoded.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::unexpected(decoded.error());
            }
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "SQLite function identity query is unavailable for the durable read head"));
        return model_query::SoftwareModelQuery::function_by_identity(query_context(), entity_id);
    }

    /// Resolves a bounded set of full function snapshots from the stable-identity SQLite index.
    /// This lets CodeLens map a shared generated file without issuing one RPC or SQL lookup per function.
    [[nodiscard]] core::Result<std::vector<core::FunctionSnapshot>>
    function_snapshots_by_identity(std::span<const std::string> entity_ids) const override {
        telemetry::Span span{"projection.function_snapshots_by_identity", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(entity_ids.size()));
        if (entity_ids.size() > core::contracts::maximum_function_snapshot_identity_batch_size) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Function snapshot request exceeds its 64-identity limit");
            span.fail(error, "validate_identity_batch");
            return std::unexpected(error);
        }
        std::vector<std::string> identities;
        identities.reserve(entity_ids.size());
        std::unordered_set<std::string> seen;
        seen.reserve(entity_ids.size());
        for (const auto& identity : entity_ids) {
            if (identity.empty() || identity.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Function identity is outside its supported bounds");
                span.fail(error, "validate_function_identity");
                return std::unexpected(error);
            }
            if (seen.insert(identity).second)
                identities.push_back(identity);
        }
        if (identities.empty()) {
            span.result("empty_batch");
            return std::vector<core::FunctionSnapshot>{};
        }

        std::vector<core::FunctionSnapshot> result;
        result.reserve(identities.size());
        const auto query = entity_query_handle();
        if (!query) {
            if (pinned_entity_query_ || reference_store_ || uses_durable_read_head()) {
                log_entity_query_failure("function_snapshots_by_identity", query.error());
                span.fail(query.error(), "open_entity_reader");
                return std::unexpected(query.error());
            }
            for (const auto& identity : identities)
                if (auto function = model_query::SoftwareModelQuery::function_by_identity(query_context(), identity))
                    result.push_back(std::move(*function));
        } else {
            const auto events = (*query)->functions_by_identity(identities);
            if (!events) {
                log_entity_query_failure("function_snapshots_by_identity", events.error());
                span.fail(events.error(), "select_function_batch");
                return std::unexpected(events.error());
            }
            for (const auto& event : *events) {
                auto function = decode_function_entity_row(event, false);
                if (!function) {
                    log_entity_query_failure("function_snapshots_by_identity_decode", function.error());
                    span.fail(function.error(), "decode_function_batch");
                    return std::unexpected(function.error());
                }
                result.push_back(std::move(*function));
            }
        }
        if (const auto hydrated = hydrate_namespace_names(std::span{result}); !hydrated) {
            span.fail(hydrated.error(), "resolve_function_namespace_names");
            return std::unexpected(hydrated.error());
        }
        std::ranges::sort(result, {}, [](const auto& function) { return function.key.entity.value(); });
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(result.size()));
        span.result(result.empty() ? "empty" : "loaded_batch");
        return result;
    }

    /// Resolves current function snapshots for one bounded exact-name set in a set-oriented SQLite query.
    /// @param names Exact function names extracted from the current decompiled source buffer.
    /// @return Matching snapshots in stable name/identity order, or a bounded storage diagnostic.
    [[nodiscard]] core::Result<std::vector<core::FunctionSnapshot>>
    function_snapshots_by_name(std::span<const std::string> names) const override {
        telemetry::Span span{"projection.function_snapshots_by_name", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.project_query.requested_name_count", static_cast<std::int64_t>(names.size()));
        if (names.size() > core::contracts::maximum_function_name_lookup_batch_size) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Function name lookup exceeds its 64-name limit");
            span.fail(error, "validate_name_batch");
            return std::unexpected(error);
        }
        const auto query = entity_query_handle();
        if (!query) {
            log_entity_query_failure("function_snapshots_by_name", query.error());
            span.fail(query.error(), "open_entity_reader");
            return std::unexpected(query.error());
        }
        const auto events = (*query)->functions_by_name(names);
        if (!events) {
            log_entity_query_failure("function_snapshots_by_name", events.error());
            span.fail(events.error(), "select_function_names");
            return std::unexpected(events.error());
        }
        std::vector<core::FunctionSnapshot> result;
        result.reserve(events->size());
        for (const auto& event : *events) {
            auto function = decode_function_entity_row(event, false);
            if (!function) {
                log_entity_query_failure("function_snapshots_by_name_decode", function.error());
                span.fail(function.error(), "decode_function_names");
                return std::unexpected(function.error());
            }
            result.push_back(std::move(*function));
        }
        if (const auto hydrated = hydrate_namespace_names(std::span{result}); !hydrated) {
            span.fail(hydrated.error(), "resolve_function_namespace_names");
            return std::unexpected(hydrated.error());
        }
        std::ranges::sort(result, [](const auto& left, const auto& right) {
            return std::tie(left.name, left.key.entity.value()) < std::tie(right.name, right.key.entity.value());
        });
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(result.size()));
        span.result(result.empty() ? "no_matches" : "loaded_batch");
        return result;
    }

    /// Resolves one bounded set of function navigation metadata from the current entity index.
    /// @param entity_ids Stable function identities selected by the caller's bounded page.
    /// @return Existing functions ordered by identity, or a storage/event integrity diagnostic.
    [[nodiscard]] core::Result<std::vector<core::contracts::FunctionIdentityMetadata>>
    function_metadata_by_identity(std::span<const std::string> entity_ids) const override {
        telemetry::Span span{"projection.function_metadata_by_identity", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(entity_ids.size()));
        if (entity_ids.size() > core::contracts::maximum_function_identity_metadata_batch_size) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Function metadata request exceeds its 500-identity limit");
            span.fail(error, "validate_identity_batch");
            return std::unexpected(error);
        }
        std::vector<std::string> identities;
        identities.reserve(entity_ids.size());
        std::unordered_set<std::string> seen;
        seen.reserve(entity_ids.size());
        for (const auto& entity_id : entity_ids) {
            if (entity_id.empty() || entity_id.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Function identity is outside its supported bounds");
                span.fail(error, "validate_function_identity");
                return std::unexpected(error);
            }
            if (seen.insert(entity_id).second)
                identities.push_back(entity_id);
        }
        if (identities.empty()) {
            span.result("empty_batch");
            return std::vector<core::contracts::FunctionIdentityMetadata>{};
        }

        std::vector<core::contracts::FunctionIdentityMetadata> result;
        result.reserve(identities.size());
        const auto query = entity_query_handle();
        if (!query) {
            if (pinned_entity_query_ || reference_store_) {
                log_entity_query_failure("function_metadata_by_identity", query.error());
                span.fail(query.error(), "open_entity_reader");
                return std::unexpected(query.error());
            }
            for (const auto& entity_id : identities) {
                const auto function = model_query::SoftwareModelQuery::function_by_identity(query_context(), entity_id);
                if (function)
                    result.push_back({function->key.entity, function->name, function->key.entry,
                                      function->external, function->namespace_name, function->namespace_id});
            }
            std::ranges::sort(result, {}, [](const auto& metadata) { return metadata.identity.value(); });
            span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(result.size()));
            span.result(result.empty() ? "empty" : "loaded_in_memory");
            return result;
        }

        constexpr auto batch_size = core::contracts::function_identity_metadata_read_batch_size;
        for (std::size_t offset{}; offset < identities.size(); offset += batch_size) {
            const auto count = std::min(batch_size, identities.size() - offset);
            const auto batch = std::span<const std::string>{identities}.subspan(offset, count);
            const auto events = (*query)->functions_by_identity(batch);
            if (!events) {
                log_entity_query_failure("function_metadata_by_identity", events.error());
                span.fail(events.error(), "select_function_batch");
                return std::unexpected(events.error());
            }
            for (const auto& event : *events) {
                auto function = decode_function_entity_row(event, false);
                if (!function) {
                    log_entity_query_failure("function_metadata_by_identity_decode", function.error());
                    span.fail(function.error(), "decode_function_batch");
                    return std::unexpected(function.error());
                }
                result.push_back({function->key.entity, function->name, function->key.entry, function->external,
                                  function->namespace_name, function->namespace_id});
            }
        }
        if (const auto hydrated = hydrate_namespace_names(std::span{result}); !hydrated) {
            span.fail(hydrated.error(), "resolve_function_namespace_names");
            return std::unexpected(hydrated.error());
        }
        std::ranges::sort(result, {}, [](const auto& metadata) { return metadata.identity.value(); });
        span.attribute("recode.project_query.unique_count", static_cast<std::int64_t>(identities.size()));
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(result.size()));
        span.result(result.empty() ? "empty" : "loaded_batch");
        return result;
    }

    /// Returns all active function identities at an entry without forcing callers to scan the project collection.
    /// @param address Entry address whose current candidate snapshots are requested.
    /// @return Entry-ordered candidates, or a SQLite, event-hydration, or decode diagnostic.
    [[nodiscard]] core::Result<std::vector<core::FunctionSnapshot>>
    function_candidates_at(core::Address address) const override {
        const auto query = entity_query_handle();
        if (!query) {
            // A configured or pinned SQLite reader must fail visibly; only a projection with no SQL reader uses maps.
            if (pinned_entity_query_ || reference_store_) {
                log_entity_query_failure("function_candidates_at", query.error());
                return std::unexpected(query.error());
            }
            return model_query::SoftwareModelQuery::function_candidates_at(query_context(), address);
        }

        auto events = (*query)->function_candidates_at(address);
        if (!events) {
            log_entity_query_failure("function_candidates_at", events.error());
            return std::unexpected(events.error());
        }
        std::vector<core::FunctionSnapshot> result;
        result.reserve(events->size());
        for (const auto& event : *events) {
            auto decoded = decode_entity_row<core::FunctionSnapshot>(event, [](const auto& model) {
                return model.functions();
            });
            if (!decoded) {
                log_entity_query_failure("function_candidates_at_decode", decoded.error());
                return std::unexpected(decoded.error());
            }
            if (decoded->key.entry != address) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Function entry index returned an event for another address");
                log_entity_query_failure("function_candidates_at_identity", error);
                return std::unexpected(error);
            }
            result.push_back(std::move(*decoded));
        }
        if (const auto hydrated = hydrate_namespace_names(std::span{result}); !hydrated)
            return std::unexpected(hydrated.error());
        return result;
    }

    /// Returns active function bodies overlapping one address through the SQLite interval index.
    /// @param address Address whose body candidates are requested.
    /// @return At most 4,096 matching snapshots in stable entity-identity order, or a storage/decode diagnostic.
    [[nodiscard]] core::Result<std::vector<core::FunctionSnapshot>>
    function_candidates_containing(core::Address address) const override {
        const auto query = entity_query_handle();
        if (!query) {
            // A configured or pinned SQLite reader must fail visibly; only a projection with no SQL reader uses maps.
            if (pinned_entity_query_ || reference_store_) {
                log_entity_query_failure("function_candidates_containing", query.error());
                return std::unexpected(query.error());
            }
            return model_query::SoftwareModelQuery::function_candidates_containing(query_context(), address);
        }

        const auto events = (*query)->functions_containing(address);
        if (!events) {
            log_entity_query_failure("function_candidates_containing", events.error());
            return std::unexpected(events.error());
        }
        std::vector<core::FunctionSnapshot> result;
        result.reserve(events->size());
        for (const auto& event : *events) {
            auto decoded = decode_function_entity_row(event);
            if (!decoded) {
                log_entity_query_failure("function_candidates_containing_decode", decoded.error());
                return std::unexpected(decoded.error());
            }
            // The indexed end key is a coarse bound, so discontiguous bodies must be checked before exposing a match.
            if (decoded->body.contains(address))
                result.push_back(std::move(*decoded));
        }
        return result;
    }

    /// Resolves one stable function owner for each address in a bounded page using one set-oriented SQLite query.
    /// @param addresses Listing addresses whose exact body-range owners are requested.
    /// @return At most one earliest-entry function per input address, retaining the original input index.
    [[nodiscard]] core::Result<std::vector<core::contracts::ProjectModelFunctionContainmentMatch>>
    function_candidates_containing_batch(std::span<const core::Address> addresses) const override {
        using Match = core::contracts::ProjectModelFunctionContainmentMatch;
        telemetry::Span span{"projection.function_candidates_containing_batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(addresses.size()));
        if (addresses.size() > core::contracts::maximum_listing_query_page_size) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Function-owner lookup exceeds the 512-address page limit");
            span.fail(error, "validate_address_batch");
            return std::unexpected(error);
        }
        if (addresses.empty()) {
            span.result("empty_address_batch");
            return std::vector<Match>{};
        }

        std::vector<Match> result;
        result.reserve(addresses.size());
        const auto query = entity_query_handle();
        if (!query) {
            if (pinned_entity_query_ || reference_store_) {
                log_entity_query_failure("function_candidates_containing_batch", query.error());
                span.fail(query.error(), "open_entity_reader");
                return std::unexpected(query.error());
            }
            // The fallback shares one function walk across the requested page. Repeating the original single-address
            // scan here would turn a 512-row Listing page into 512 complete function walks.
            std::vector<std::size_t> address_order(addresses.size());
            std::iota(address_order.begin(), address_order.end(), std::size_t{});
            std::ranges::sort(address_order, [&](std::size_t left, std::size_t right) {
                if (addresses[left] != addresses[right])
                    return addresses[left] < addresses[right];
                return left < right;
            });
            std::vector<const core::FunctionSnapshot*> selected(addresses.size());
            const auto context = query_context();
            {
                const std::shared_lock lock(context.mutex);
                for (const auto& [unused, function] : context.functions) {
                    static_cast<void>(unused);
                    for (const auto& body_range : function.body.ranges()) {
                        auto address = std::lower_bound(
                            address_order.begin(), address_order.end(), body_range.start,
                            [&](std::size_t index, const core::Address& value) { return addresses[index] < value; });
                        for (; address != address_order.end() && !(body_range.end < addresses[*address]); ++address) {
                            const auto index = *address;
                            const auto* previous = selected[index];
                            if (previous == nullptr || function.key.entry < previous->key.entry ||
                                (function.key.entry == previous->key.entry &&
                                 function.key.entity.value() < previous->key.entity.value()))
                                selected[index] = &function;
                        }
                    }
                }
                for (std::size_t index{}; index < selected.size(); ++index)
                    if (selected[index] != nullptr)
                        result.push_back({index, *selected[index]});
            }
            span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(result.size()));
            span.result("owners_loaded_in_memory");
            return result;
        }

        const auto events = (*query)->functions_containing_batch(addresses);
        if (!events) {
            log_entity_query_failure("function_candidates_containing_batch", events.error());
            span.fail(events.error(), "select_owner_batch");
            return std::unexpected(events.error());
        }
        result.reserve(events->size());
        for (const auto& [index, event] : *events) {
            if (index >= addresses.size()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Function-owner batch returned an invalid input ordinal");
                span.fail(error, "validate_owner_ordinal");
                return std::unexpected(error);
            }
            auto decoded = decode_entity_row<core::FunctionSnapshot>(event, [](const auto& model) {
                return model.functions();
            });
            if (!decoded) {
                log_entity_query_failure("function_candidates_containing_batch_decode", decoded.error());
                span.fail(decoded.error(), "decode_owner_batch");
                return std::unexpected(decoded.error());
            }
            if (!decoded->body.contains(addresses[index])) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Function range index returned a snapshot whose body does not contain the requested address");
                log_entity_query_failure("function_candidates_containing_batch_identity", error);
                span.fail(error, "validate_owner_body");
                return std::unexpected(error);
            }
            result.push_back({index, std::move(*decoded)});
        }
        std::vector<core::FunctionSnapshot> namespace_rows;
        namespace_rows.reserve(result.size());
        for (auto& match : result)
            namespace_rows.push_back(std::move(match.function));
        if (const auto hydrated = hydrate_namespace_names(std::span{namespace_rows}); !hydrated) {
            span.fail(hydrated.error(), "resolve_function_namespace_names");
            return std::unexpected(hydrated.error());
        }
        for (std::size_t index{}; index < result.size(); ++index)
            result[index].function = std::move(namespace_rows[index]);
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(result.size()));
        span.result(result.empty() ? "no_owners" : "owners_loaded_in_batch");
        return result;
    }

    /// Resolves exact body ownership as compact flags without hydrating function snapshots.
    /// @param addresses Listing addresses whose current function-body owners are checked.
    /// @return One byte per input address, set when any current function body contains it.
    [[nodiscard]] core::Result<std::vector<std::uint8_t>>
    function_owner_flags_batch(std::span<const core::Address> addresses) const override {
        using Match = core::contracts::ProjectModelFunctionContainmentMatch;
        telemetry::Span span{"projection.function_owner_flags_batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(addresses.size()));
        if (addresses.size() > core::contracts::maximum_listing_query_page_size) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Function-owner flag lookup exceeds the 512-address page limit");
            span.fail(error, "validate_address_batch");
            return std::unexpected(error);
        }
        std::vector<std::uint8_t> flags(addresses.size(), 0U);
        if (addresses.empty()) {
            span.result("empty_address_batch");
            return flags;
        }

        const auto query = entity_query_handle();
        if (!query) {
            if (pinned_entity_query_ || reference_store_) {
                log_entity_query_failure("function_owner_flags_batch", query.error());
                span.fail(query.error(), "open_entity_reader");
                return std::unexpected(query.error());
            }
            // Test and ephemeral projections may not have SQLite; retain their bounded in-memory fallback.
            const auto matches = function_candidates_containing_batch(addresses);
            if (!matches) {
                span.fail(matches.error(), "resolve_in_memory_owners");
                return std::unexpected(matches.error());
            }
            for (const Match& match : *matches) {
                if (match.address_index >= flags.size()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Function-owner fallback returned an invalid address index");
                    span.fail(error, "validate_in_memory_owner_index");
                    return std::unexpected(error);
                }
                flags[match.address_index] = 1U;
            }
        } else {
            const auto result = (*query)->function_owner_flags_batch(addresses);
            if (!result) {
                log_entity_query_failure("function_owner_flags_batch", result.error());
                span.fail(result.error(), "select_owner_flags");
                return std::unexpected(result.error());
            }
            if (result->size() != flags.size()) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "SQLite function-owner flag query returned a misaligned result batch");
                span.fail(error, "validate_owner_flag_count");
                return std::unexpected(error);
            }
            flags = *result;
        }
        const auto owner_count = static_cast<std::int64_t>(std::ranges::count(flags, std::uint8_t{1U}));
        span.attribute("recode.project_query.returned_count", owner_count);
        span.result(owner_count == 0 ? "no_owners" : "owner_flags_loaded");
        return flags;
    }

    /// Resolves concrete function owners without decoding function events or enumerating all overlapping bodies.
    /// @param addresses Listing addresses whose non-undefined body ownership is queried.
    /// @return One aligned conflict flag per input address.
    [[nodiscard]] core::Result<std::vector<std::uint8_t>>
    function_non_undefined_owner_flags_batch(std::span<const core::Address> addresses) const override {
        telemetry::Span span{"projection.function_non_undefined_owner_flags_batch",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(addresses.size()));
        if (addresses.size() > core::contracts::maximum_listing_query_page_size) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Non-undefined owner lookup exceeds the 512-address page limit");
            span.fail(error, "validate_address_batch");
            return std::unexpected(error);
        }
        if (addresses.empty()) {
            span.result("empty_address_batch");
            return std::vector<std::uint8_t>{};
        }

        const auto query = entity_query_handle();
        if (!query) {
            if (pinned_entity_query_ || reference_store_) {
                log_entity_query_failure("function_non_undefined_owner_flags_batch", query.error());
                span.fail(query.error(), "open_entity_reader");
                return std::unexpected(query.error());
            }
            // Without the indexed undefined flag, conservatively treat any owner as concrete.
            const auto owners = function_owner_flags_batch(addresses);
            if (!owners) {
                span.fail(owners.error(), "resolve_conservative_owner_flags");
                return std::unexpected(owners.error());
            }
            span.attribute("recode.project_query.returned_count",
                           static_cast<std::int64_t>(std::ranges::count(*owners, std::uint8_t{1U})));
            span.result("conservative_in_memory_owner_flags_loaded");
            return *owners;
        }

        const auto flags = (*query)->function_non_undefined_owner_flags_batch(addresses);
        if (!flags) {
            log_entity_query_failure("function_non_undefined_owner_flags_batch", flags.error());
            span.fail(flags.error(), "select_non_undefined_owner_flags");
            return std::unexpected(flags.error());
        }
        if (flags->size() != addresses.size()) {
            const auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "SQLite non-undefined function-owner query returned a misaligned address batch");
            span.fail(error, "validate_owner_flag_count");
            return std::unexpected(error);
        }
        const auto conflicts = static_cast<std::int64_t>(std::ranges::count(*flags, std::uint8_t{1U}));
        span.attribute("recode.project_query.returned_count", conflicts);
        span.result(conflicts == 0 ? "no_concrete_owners" : "concrete_owner_flags_loaded");
        return *flags;
    }

    /// Returns compact exact-entry presence from the pinned current-function projection.
    /// @param addresses Candidate entries whose exact persisted existence should be checked.
    /// @return One aligned byte flag per entry; durable reads fail closed when SQLite cannot answer.
    [[nodiscard]] core::Result<std::vector<std::uint8_t>>
    function_entry_flags_batch(std::span<const core::Address> addresses) const override {
        telemetry::Span span{"projection.function_entry_flags_batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(addresses.size()));
        if (addresses.size() > core::contracts::maximum_function_entry_flags_batch_size) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Function-entry flags exceed the 512-address limit");
            span.fail(error, "validate_address_batch");
            return std::unexpected(error);
        }
        const auto query = entity_query_handle();
        if (!query) {
            if (pinned_entity_query_ || uses_durable_read_head()) {
                log_entity_query_failure("function_entry_flags_batch", query.error());
                span.fail(query.error(), "open_entity_reader");
                return std::unexpected(query.error());
            }
            auto fallback = core::contracts::IProjectQuery::function_entry_flags_batch(addresses);
            if (!fallback)
                span.fail(fallback.error(), "fallback_exact_entry_lookup");
            else
                span.attribute("recode.project_query.returned_count",
                               static_cast<std::int64_t>(std::ranges::count(*fallback, std::uint8_t{1U})));
            return fallback;
        }
        auto result = (*query)->function_entry_flags_batch(addresses);
        if (!result) {
            log_entity_query_failure("function_entry_flags_batch", result.error());
            span.fail(result.error(), "select_exact_entry_flags");
            return std::unexpected(result.error());
        }
        if (result->size() != addresses.size()) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite function-entry flags returned a misaligned result batch");
            span.fail(error, "validate_flag_count");
            return std::unexpected(error);
        }
        span.attribute("recode.project_query.returned_count",
                       static_cast<std::int64_t>(std::ranges::count(*result, std::uint8_t{1U})));
        span.result(result->empty() ? "empty_address_batch" : "function_entry_flags_loaded");
        return result;
    }

    /// Returns a copy of the function whose body contains an address.
    /// @param address Address to locate inside a function body.
    [[nodiscard]] std::optional<core::FunctionSnapshot> function_containing(core::Address address) const override {
        if (auto query = entity_query_handle(); query) {
            auto candidates = (*query)->functions_containing(address);
            if (!candidates) {
                log_entity_query_failure("function_containing", candidates.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::nullopt;
            } else {
                for (const auto& event : *candidates) {
                    auto decoded = decode_function_entity_row(event);
                    if (!decoded) {
                        log_entity_query_failure("function_containing_decode", decoded.error());
                        if (pinned_entity_query_ || uses_durable_read_head())
                            return std::nullopt;
                        break;
                    }
                    if (decoded->body.contains(address))
                        return std::move(*decoded);
                }
                if (pinned_entity_query_ || candidates->empty())
                    return std::nullopt;
            }
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::nullopt;
        return model_query::SoftwareModelQuery::function_containing(query_context(), address);
    }

    /// Returns all current function snapshots in stable entry order.
    /// @return Every canonical function; query failures are logged and yield an empty result.
    [[nodiscard]] std::vector<core::FunctionSnapshot> functions() const override {
        return read_all_enumeration_rows<core::FunctionSnapshot>(
            core::contracts::ProjectModelEnumerationKind::functions, "functions");
    }
    /// Returns all instruction snapshots in address order.
    [[nodiscard]] std::vector<core::Instruction> instructions() const override {
        telemetry::Span span{"projection.listing.compatibility_materialize", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(current_revision().value));
        if (!reference_store_) {
            auto result = model_query::SoftwareModelQuery::instructions(query_context());
            span.attribute("recode.projection.listing.materialized_instruction_count",
                           static_cast<std::int64_t>(result.size()));
            span.result("legacy_materialized");
            return result;
        }
        bool query_succeeded = true;
        std::vector<core::Instruction> result;
        auto query = listing_query_handle();
        if (!query) {
            log_listing_query_failure("instructions", query.error());
            query_succeeded = false;
        }

        using DirectPage = core::contracts::ProjectModelInstructionCursorPage;
        std::optional<DirectPage> direct_page;
        std::size_t direct_index{};
        bool direct_finished{};
        std::optional<core::contracts::ProjectModelAddressCursor> direct_cursor;
        std::size_t direct_instruction_count{};
        const auto ensure_direct_page = [&]() {
            while (!direct_finished && (!direct_page || direct_index >= direct_page->instructions.size())) {
                if (direct_page) {
                    if (!direct_page->has_more) {
                        direct_finished = true;
                        return false;
                    }
                    direct_cursor = direct_page->next_cursor;
                }
                auto selected = project_model_instruction_cursor_page(core::contracts::
                    ProjectModelInstructionCursorPageRequest{direct_cursor,
                                                             core::contracts::maximum_project_model_enumeration_page_size});
                if (!selected) {
                    log_entity_query_failure("instruction_cursor_page", selected.error());
                    query_succeeded = false;
                    direct_finished = true;
                    return false;
                }
                direct_page = std::move(*selected);
                direct_index = 0U;
                if (direct_page->instructions.empty()) {
                    direct_finished = true;
                    return false;
                }
            }
            return !direct_finished;
        };
        const auto direct_instruction = [&]() -> const core::Instruction* {
            return ensure_direct_page() ? &direct_page->instructions[direct_index] : nullptr;
        };
        const auto advance_direct = [&] {
            ++direct_index;
            ++direct_instruction_count;
        };

        const auto instruction_count = query ? (*query)->instruction_count()
                                             : core::Result<std::size_t>{std::size_t{0U}};
        if (query && !instruction_count)
            span.attribute("recode.projection.listing.count_prefetch_failed", true);
        span.attribute("recode.projection.listing.instruction_count",
                       static_cast<std::int64_t>(std::min<std::size_t>(
                           instruction_count.value_or(0U),
                           static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))));

        bool has_pending_instruction{};
        core::Address pending_address{};
        std::optional<core::Instruction> pending_instruction;
        std::uint64_t pending_publication_sequence{};
        const auto flush_instruction = [&] {
            if (!has_pending_instruction || !pending_instruction)
                return;
            const auto* direct = direct_instruction();
            while (direct != nullptr && direct->key.address < pending_address) {
                result.push_back(std::move(direct_page->instructions[direct_index]));
                advance_direct();
                direct = direct_instruction();
            }
            if (direct != nullptr && direct->key.address == pending_address) {
                // Direct rows and chunk publications can overlap during migration or user edits. Keep the event with
                // the later sequence while advancing both bounded cursors exactly once.
                if (direct_page->row_sequences[direct_index] > pending_publication_sequence)
                    result.push_back(std::move(direct_page->instructions[direct_index]));
                else
                    result.push_back(std::move(*pending_instruction));
                advance_direct();
                pending_instruction.reset();
                has_pending_instruction = false;
                return;
            }
            result.push_back(std::move(*pending_instruction));
            pending_instruction.reset();
            has_pending_instruction = false;
        };

        if (query) {
            // Pull direct SQL rows and chunk-backed instructions in address order. Only one 512-row SQL page,
            // one pending instruction, and the final compatibility vector are retained.
            const auto scanned = (*query)->for_each_instruction(
                [&](core::contracts::ListingQueryRecord&& record) -> core::Result<void> {
                    const auto& address = record.instruction.key.address;
                    if (has_pending_instruction && address < pending_address)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "SQLite instruction query violated its ordered-address contract"));
                    if (has_pending_instruction && address == pending_address)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "The active Listing contains more than one instruction at the same address"));
                    if (has_pending_instruction)
                        flush_instruction();
                    if (!has_pending_instruction) {
                        pending_address = address;
                        pending_publication_sequence = record.publication_sequence;
                        pending_instruction.emplace(std::move(record.instruction));
                        has_pending_instruction = true;
                    }
                    return {};
                });
            flush_instruction();
            if (!scanned) {
                log_listing_query_failure("instructions", scanned.error());
                query_succeeded = false;
            }
        }
        for (const auto* direct = direct_instruction(); direct != nullptr; direct = direct_instruction()) {
            result.push_back(std::move(direct_page->instructions[direct_index]));
            advance_direct();
        }
        span.attribute("recode.projection.listing.event_instruction_count",
                       static_cast<std::int64_t>(std::min<std::size_t>(
                           direct_instruction_count, static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))));
        span.attribute("recode.projection.listing.materialization_mode", "bounded_cursor_stream_merge");
        span.attribute("recode.projection.listing.materialized_instruction_count",
                       static_cast<std::int64_t>(result.size()));
        span.result(query_succeeded ? "cursor_stream_merged" : "materialized_with_query_failure");
        return result;
    }

    /// Copies only instructions within the requested normalized ranges under one projection lock.
    /// @param ranges Address ranges that bound the operation.
    [[nodiscard]] std::vector<core::Instruction> instructions_in(const core::AddressRangeSet& ranges) const override {
        if (!reference_store_)
            return model_query::SoftwareModelQuery::instructions_in(query_context(), ranges);
        std::map<core::Address, std::pair<core::Instruction, std::uint64_t>> selected;
        bool entity_query_failed{};
        if (auto entity_query = entity_query_handle(); entity_query) {
            if (!ranges.ranges().empty()) {
                std::size_t offset{};
                while (true) {
                    auto page = (*entity_query)->instruction_ranges_page(
                        ranges.ranges(), offset, core::contracts::maximum_project_model_enumeration_page_size);
                    if (!page) {
                        log_entity_query_failure("instructions_in", page.error());
                        entity_query_failed = true;
                        break;
                    }
                    for (const auto& event : page->events) {
                        auto decoded = decode_entity_row<core::Instruction>(
                            event, [](const auto& model) { return model.instructions(); });
                        if (!decoded) {
                            log_entity_query_failure("instructions_in_decode", decoded.error());
                            entity_query_failed = true;
                            break;
                        }
                        const auto address = decoded->key.address;
                        if (!selected.emplace(address, std::pair{std::move(*decoded), event.global_sequence}).second)
                            throw std::logic_error("Multiple direct instruction snapshots share one address");
                    }
                    if (entity_query_failed)
                        break;
                    if (page->events.empty() || offset + page->events.size() >= page->total_count)
                        break;
                    offset += page->events.size();
                }
            }
        } else if (!pinned_entity_query_ && !uses_durable_read_head()) {
            std::shared_lock lock(mutex_);
            // Seek directly to each normalized range so one function query does not scan every legacy instruction
            // retained in a large project-wide map.
            for (const auto& range : ranges.ranges()) {
                auto instruction = instructions_.lower_bound(range.start);
                while (instruction != instructions_.end() && instruction->first.space == range.start.space &&
                       instruction->first.offset <= range.end.offset) {
                    auto sequence_value = std::uint64_t{};
                    const auto sequence = instruction_sequences_.find(instruction->first);
                    if (sequence != instruction_sequences_.end())
                        sequence_value = sequence->second;
                    selected.emplace(instruction->first, std::pair{instruction->second, sequence_value});
                    ++instruction;
                }
            }
        } else {
            log_entity_query_failure(
                "instructions_in", core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                       "Pinned SQLite entity query is unavailable"));
            entity_query_failed = true;
        }
        if (entity_query_failed && uses_durable_read_head())
            return {};
        auto query = listing_query_handle();
        if (!query) {
            log_listing_query_failure("instructions_in", query.error());
        } else {
            const auto& normalized_ranges = ranges.ranges();
            bool use_bounded_range_batch =
                normalized_ranges.size() <= storage::maximum_listing_range_batch_count;
            std::uint64_t requested_byte_count{};
            if (use_bounded_range_batch) {
                for (const auto& range : normalized_ranges) {
                    if (range.start.space != range.end.space || range.start.offset > range.end.offset) {
                        use_bounded_range_batch = false;
                        break;
                    }
                    const std::uint64_t distance = range.end.offset - range.start.offset;
                    if (distance >= storage::maximum_listing_range_batch_bytes) {
                        use_bounded_range_batch = false;
                        break;
                    }
                    const std::uint64_t byte_count = distance + 1U;
                    if (byte_count > storage::maximum_listing_range_batch_bytes - requested_byte_count) {
                        use_bounded_range_batch = false;
                        break;
                    }
                    requested_byte_count += byte_count;
                }
            }
            bool range_batch_completed{};
            if (use_bounded_range_batch) {
                const std::span<const core::AddressRange> batch_ranges{normalized_ranges.data(),
                                                                        normalized_ranges.size()};
                const auto batch = (*query)->instructions_in_ranges(batch_ranges);
                if (!batch) {
                    log_listing_query_failure("instructions_in_ranges", batch.error());
                } else {
                    for (auto& record : *batch) {
                        const auto address = record.instruction.key.address;
                        const auto existing = selected.find(address);
                        if (existing == selected.end()) {
                            selected.insert_or_assign(
                                address,
                                std::pair{std::move(record.instruction), record.publication_sequence});
                        } else if (record.publication_sequence > existing->second.second) {
                            existing->second = std::pair{std::move(record.instruction), record.publication_sequence};
                        }
                    }
                    range_batch_completed = true;
                }
            }
            if (!range_batch_completed) {
                for (const auto& range : normalized_ranges) {
                    core::contracts::ListingQueryRange request{
                        range.start.space, range.start.offset, range.end.offset, 0U,
                        core::contracts::maximum_listing_query_page_size,
                        core::contracts::ListingQueryDirection::forward};
                    while (true) {
                        auto page = (*query)->range_page(request);
                        if (!page) {
                            log_listing_query_failure("instructions_in", page.error());
                            break;
                        }
                        for (auto& record : page->records) {
                            const auto address = record.instruction.key.address;
                            const auto existing = selected.find(address);
                            if (existing == selected.end()) {
                                selected.emplace(
                                    address,
                                    std::pair{std::move(record.instruction), record.publication_sequence});
                                continue;
                            }
                            if (record.publication_sequence > existing->second.second) {
                                existing->second.first = std::move(record.instruction);
                                existing->second.second = record.publication_sequence;
                            }
                        }
                        request.offset += page->records.size();
                        if (!page->has_more || page->records.empty())
                            break;
                    }
                }
            }
        }
        std::vector<core::Instruction> result;
        result.reserve(selected.size());
        for (auto& [address, instruction_and_sequence] : selected) {
            static_cast<void>(address);
            result.push_back(std::move(instruction_and_sequence.first));
        }
        return result;
    }

    /// Returns all current typed-data candidates without collapsing overlapping ranges.
    [[nodiscard]] std::vector<core::DataObject> data_objects() const override {
        return read_all_enumeration_rows<core::DataObject>(core::contracts::ProjectModelEnumerationKind::data_objects,
                                                           "data_objects");
    }

    /// Resolves selected data-object roots whose starts occur on one bounded Listing page.
    /// @param addresses Distinct or repeated addresses from a single Listing page.
    /// @param include_untyped Whether roots without a present type fact should also be returned.
    /// @return Unique address-ordered selected objects, or a projection/storage diagnostic.
    [[nodiscard]] core::Result<std::vector<core::DataObject>>
    data_objects_starting_at(std::span<const core::Address> addresses, bool include_untyped = false) const override {
        if (addresses.size() > core::contracts::maximum_listing_query_page_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Data-object root lookup cannot exceed one bounded Listing page"));
        if (addresses.empty())
            return std::vector<core::DataObject>{};

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto events = (*entity_query)->data_objects_starting_at(addresses, include_untyped);
            if (!events) {
                log_entity_query_failure("data_objects_starting_at", events.error());
                return std::unexpected(events.error());
            }
            std::vector<core::DataObject> rows;
            rows.reserve(events->size());
            for (const auto& event : *events) {
                auto data = decode_entity_row<core::DataObject>(
                    event, [](const auto& model) { return model.data_objects(); });
                if (!data)
                    return std::unexpected(data.error());
                rows.push_back(std::move(*data));
            }
            return rows;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Pinned data-object root query is unavailable for the selected SQLite revision"));

        // The in-memory provider is a small deterministic test/fallback model; production performs indexed SQL lookup.
        std::set<core::Address> requested(addresses.begin(), addresses.end());
        std::map<core::Address, core::DataObject> selected;
        std::shared_lock lock(mutex_);
        const auto last_modified = [this](const core::DataObject& data) {
            const auto found = last_modified_at_.find(data.id.value());
            return found == last_modified_at_.end() ? std::uint64_t{} : found->second;
        };
        const auto is_legacy_analysis = [](std::string_view provenance) {
            return provenance == "legacy-analysis" || provenance.starts_with("legacy-analysis:");
        };
        for (const auto& [id, data] : data_objects_) {
            static_cast<void>(id);
            if (data.selection == core::CandidateSelectionState::selected &&
                (include_untyped || data.type_state == core::FactState::present) &&
                requested.contains(data.range.start)) {
                const auto found = selected.find(data.range.start);
                if (found == selected.end() ||
                    (is_legacy_analysis(found->second.provenance) && !is_legacy_analysis(data.provenance)) ||
                    (found->second.provenance == data.provenance &&
                     (last_modified(data) > last_modified(found->second) ||
                      (last_modified(data) == last_modified(found->second) &&
                       data.id.value() < found->second.id.value()))))
                    selected.insert_or_assign(data.range.start, data);
            }
        }
        std::vector<core::DataObject> rows;
        rows.reserve(selected.size());
        for (auto& [address, data] : selected) {
            static_cast<void>(address);
            rows.push_back(std::move(data));
        }
        return rows;
    }

    /// Reads one bounded page of selected DataObject roots starting inside the requested address range.
    /// Production uses the selected-start SQLite index, then resolves each address through the same exact-root query
    /// used by Listing so competing interpretations retain Listing's established precedence.
    [[nodiscard]] core::Result<core::contracts::ProjectModelDataObjectRangePage>
    data_objects_in_range_page(core::AddressRange range, std::optional<core::Address> after_start,
                               std::size_t limit) const override {
        using Page = core::contracts::ProjectModelDataObjectRangePage;
        if (range.start.space.empty() || range.start.space != range.end.space ||
            range.start.offset > range.end.offset || limit == 0U ||
            limit > core::contracts::maximum_project_model_enumeration_page_size ||
            (after_start && (after_start->space != range.start.space || after_start->offset < range.start.offset ||
                             after_start->offset > range.end.offset)))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Selected data-object range page is outside its supported bounds"));

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto address_page = (*entity_query)->data_object_start_addresses_page(range, after_start, limit);
            if (!address_page) {
                log_entity_query_failure("data_object_start_addresses_page", address_page.error());
                return std::unexpected(address_page.error());
            }
            Page page;
            page.next_cursor = address_page->next_cursor;
            page.has_more = address_page->has_more;
            if (address_page->addresses.empty())
                return page;
            auto events = (*entity_query)->data_objects_starting_at(address_page->addresses, true);
            if (!events) {
                log_entity_query_failure("data_objects_in_range_page_roots", events.error());
                return std::unexpected(events.error());
            }
            page.objects.reserve(events->size());
            for (const auto& event : *events) {
                auto data = decode_entity_row<core::DataObject>(
                    event, [](const auto& model) { return model.data_objects(); });
                if (!data)
                    return std::unexpected(data.error());
                if (!range.contains(data->range.start) || data->selection != core::CandidateSelectionState::selected)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Selected data-object range page hydrated a root outside its indexed address range"));
                page.objects.push_back(std::move(*data));
            }
            std::ranges::sort(page.objects, {}, [](const core::DataObject& data) { return data.range.start; });
            return page;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Pinned SQLite data-object range query is unavailable for the selected project revision"));

        // The in-memory provider is retained for small deterministic tests; production uses the indexed page above.
        std::vector<core::Address> addresses;
        {
            std::set<core::Address> selected_starts;
            std::shared_lock lock(mutex_);
            for (const auto& [id, data] : data_objects_) {
                static_cast<void>(id);
                if (data.selection == core::CandidateSelectionState::selected && range.contains(data.range.start) &&
                    (!after_start || data.range.start > *after_start))
                    selected_starts.emplace(data.range.start);
            }
            addresses.reserve(std::min(limit + 1U, selected_starts.size()));
            for (const auto& address : selected_starts) {
                addresses.push_back(address);
                if (addresses.size() > limit)
                    break;
            }
        }
        Page page;
        page.has_more = addresses.size() > limit;
        if (page.has_more)
            addresses.resize(limit);
        if (!addresses.empty())
            page.next_cursor = addresses.back();
        auto roots = data_objects_starting_at(addresses, true);
        if (!roots)
            return std::unexpected(roots.error());
        page.objects = std::move(*roots);
        return page;
    }

    /// Resolves selected data objects covering a bounded address page.
    /// @param addresses Distinct or repeated canonical addresses from one image and address-space page.
    /// @return Unique selected data objects whose inclusive extents cover requested addresses.
    [[nodiscard]] core::Result<std::vector<core::DataObject>>
    data_objects_covering_addresses(std::span<const core::Address> addresses) const override {
        if (addresses.size() > core::contracts::maximum_listing_query_page_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Covering data-object lookup cannot exceed one bounded Listing page"));
        if (addresses.empty())
            return std::vector<core::DataObject>{};

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto events = (*entity_query)->data_objects_covering_addresses(addresses);
            if (!events) {
                log_entity_query_failure("data_objects_covering_addresses", events.error());
                return std::unexpected(events.error());
            }
            std::vector<core::DataObject> rows;
            rows.reserve(events->size());
            for (const auto& event : *events) {
                auto data = decode_entity_row<core::DataObject>(
                    event, [](const auto& model) { return model.data_objects(); });
                if (!data)
                    return std::unexpected(data.error());
                rows.push_back(std::move(*data));
            }
            return rows;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Pinned data-object covering query is unavailable for the selected SQLite revision"));

        // The in-memory provider is a deterministic test/fallback model; production uses the indexed SQL provider.
        std::set<core::Address> requested(addresses.begin(), addresses.end());
        std::map<std::string, core::DataObject, std::less<>> selected;
        std::shared_lock lock(mutex_);
        for (const auto& [id, data] : data_objects_) {
            static_cast<void>(id);
            if (data.selection != core::CandidateSelectionState::selected ||
                data.range.start.space != data.range.end.space ||
                data.range.start.offset > data.range.end.offset)
                continue;
            if (std::ranges::any_of(requested, [&](const core::Address& address) {
                    return address.space == data.range.start.space && address.offset >= data.range.start.offset &&
                           address.offset <= data.range.end.offset;
                }))
                selected.insert_or_assign(data.id.value(), data);
        }
        std::vector<core::DataObject> rows;
        rows.reserve(selected.size());
        for (auto& [id, data] : selected) {
            static_cast<void>(id);
            rows.push_back(std::move(data));
        }
        return rows;
    }

    /// Finds the nearest selected data-object root before a Listing boundary when its range covers that address.
    /// @param address First mapped Listing address in one bounded Listing page.
    /// @return The covering preceding selected object, no object when absent, or a projection/storage diagnostic.
    [[nodiscard]] core::Result<std::optional<core::DataObject>>
    data_object_covering_before(core::Address address) const override {
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto event = (*entity_query)->data_object_covering_before(address);
            if (!event) {
                log_entity_query_failure("data_object_covering_before", event.error());
                return std::unexpected(event.error());
            }
            if (!*event)
                return std::optional<core::DataObject>{};
            auto data = decode_entity_row<core::DataObject>(
                **event, [](const auto& model) { return model.data_objects(); });
            if (!data)
                return std::unexpected(data.error());
            if (data->range.start.space != address.space || data->range.end.space != address.space ||
                data->range.start.offset >= address.offset || data->range.end.offset < address.offset)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Selected data-object predecessor does not cover its requested Listing boundary"));
            return std::optional<core::DataObject>{std::move(*data)};
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Pinned typed-data boundary query is unavailable for the selected SQLite revision"));

        // The in-memory provider is a small deterministic test/fallback model; production performs an indexed seek.
        std::optional<core::DataObject> nearest;
        std::shared_lock lock(mutex_);
        for (const auto& [id, data] : data_objects_) {
            static_cast<void>(id);
            if (data.selection != core::CandidateSelectionState::selected ||
                data.range.start.space != address.space || data.range.start.offset >= address.offset)
                continue;
            if (!nearest || data.range.start.offset > nearest->range.start.offset ||
                (data.range.start.offset == nearest->range.start.offset &&
                 data.range.end.offset > nearest->range.end.offset))
                nearest = data;
        }
        if (!nearest || nearest->range.end.space != address.space || nearest->range.end.offset < address.offset)
            return std::optional<core::DataObject>{};
        return nearest;
    }

    /// Reads a bounded, entity-keyed page of data objects for one producer.
    /// @param provenance Exact data provenance owned by the producer.
    /// @param after_entity_id Exclusive cursor into stable entity-ID order.
    /// @param limit Maximum page size.
    /// @return Current matching data objects or a storage/argument diagnostic.
    [[nodiscard]] core::Result<std::vector<core::DataObject>>
    data_objects_by_provenance_page(std::string_view provenance, std::string_view after_entity_id,
                                    std::size_t limit) const override {
        if (provenance.empty() || limit == 0U ||
            limit > core::contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Data-object provenance page is outside its supported bounds"));
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto events = (*entity_query)->data_objects_by_provenance_page(provenance, after_entity_id, limit);
            if (!events) {
                log_entity_query_failure("data_objects_by_provenance_page", events.error());
                return std::unexpected(events.error());
            }
            std::vector<core::DataObject> rows;
            rows.reserve(events->size());
            for (const auto& event : *events) {
                auto data = decode_entity_row<core::DataObject>(event, [](const auto& model) { return model.data_objects(); });
                if (!data)
                    return std::unexpected(data.error());
                rows.push_back(std::move(*data));
            }
            return rows;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Pinned data-object provenance query is unavailable for the selected SQLite revision"));

        std::vector<core::DataObject> rows;
        rows.reserve(limit);
        std::shared_lock lock(mutex_);
        const auto first = after_entity_id.empty() ? data_objects_.begin()
                                                   : data_objects_.upper_bound(core::EntityId{std::string{after_entity_id}});
        for (auto row = first; row != data_objects_.end(); ++row) {
            const auto& [id, data] = *row;
            static_cast<void>(id);
            if (data.provenance != provenance)
                continue;
            rows.push_back(data);
            if (rows.size() == limit)
                break;
        }
        return rows;
    }

    /// Reads one provenance-prefix page while keeping fallback storage bounded to the requested rows.
    /// @param provenance_prefix Producer prefix stored in current data objects.
    /// @param after_provenance Exclusive first keyset cursor component.
    /// @param after_entity_id Exclusive entity cursor within the provenance component.
    /// @param limit Maximum page size, capped by the project-model enumeration contract.
    /// @return Current matching rows ordered by provenance and entity ID, or a storage/argument diagnostic.
    [[nodiscard]] core::Result<std::vector<core::DataObject>>
    data_objects_with_provenance_prefix_page(std::string_view provenance_prefix,
                                             std::string_view after_provenance,
                                             std::string_view after_entity_id, std::size_t limit) const override {
        const bool empty_cursor = after_provenance.empty() && after_entity_id.empty();
        const bool valid_cursor = empty_cursor ||
                                  (!after_provenance.empty() && after_provenance.starts_with(provenance_prefix) &&
                                   !after_entity_id.empty());
        if (provenance_prefix.empty() || provenance_prefix.size() > 4096U || !valid_cursor || limit == 0U ||
            limit > core::contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Data-object provenance-prefix page is outside its supported bounds"));
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto events = (*entity_query)->data_objects_with_provenance_prefix_page(
                provenance_prefix, after_provenance, after_entity_id, limit);
            if (!events) {
                log_entity_query_failure("data_objects_with_provenance_prefix_page", events.error());
                return std::unexpected(events.error());
            }
            std::vector<core::DataObject> rows;
            rows.reserve(events->size());
            for (const auto& event : *events) {
                auto data = decode_entity_row<core::DataObject>(event, [](const auto& model) { return model.data_objects(); });
                if (!data)
                    return std::unexpected(data.error());
                rows.push_back(std::move(*data));
            }
            return rows;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Pinned data-object provenance-prefix query is unavailable for the selected SQLite revision"));

        // The in-memory model is a bounded test fallback; retain only the earliest requested keys during its scan.
        std::vector<const core::DataObject*> selected;
        selected.reserve(limit);
        std::shared_lock lock(mutex_);
        const auto cursor = std::pair{std::string{after_provenance}, std::string{after_entity_id}};
        for (const auto& [id, data] : data_objects_) {
            if (!data.provenance.starts_with(provenance_prefix))
                continue;
            const auto key = std::pair{data.provenance, id.value()};
            if (!empty_cursor && key <= cursor)
                continue;
            const auto position = std::lower_bound(selected.begin(), selected.end(), key,
                                                   [](const auto* row, const auto& candidate) {
                                                       return std::pair{row->provenance, row->id.value()} < candidate;
                                                   });
            selected.insert(position, &data);
            if (selected.size() > limit)
                selected.pop_back();
        }
        std::vector<core::DataObject> rows;
        rows.reserve(selected.size());
        for (const auto* data : selected)
            rows.push_back(*data);
        return rows;
    }

    /// Returns copies of references from one address.
    /// @param address Source address whose outgoing references are requested.
    /// @return Owned rows in deterministic projection insertion order.
    /// @note On storage failure this compatibility method logs the failure and returns an empty vector; prefer the
    /// checked counterpart when the caller must distinguish a database failure from an empty reference set.
    [[nodiscard]] std::vector<core::Reference> references_from(core::Address address) const override {
        auto result = references_from_checked(address);
        if (!result) {
            log_reference_query_failure("references_from", result.error());
            return {};
        }
        return std::move(*result);
    }

    /// Returns references targeting one exact address through the reverse address index.
    /// @param address Destination address whose incoming references are requested.
    /// @return Owned rows in deterministic projection insertion order.
    /// @note On storage failure this compatibility method logs the failure and returns an empty vector; prefer a
    /// checked page query when the caller must distinguish a database failure from an empty reference set.
    [[nodiscard]] std::vector<core::Reference> references_to(core::Address address) const override {
        auto result = read_all_references(address, false);
        if (!result) {
            log_reference_query_failure("references_to", result.error());
            return {};
        }
        return std::move(*result);
    }

    /// Counts outgoing references without copying rows for high-fan-out Listing queries.
    /// @param address Source address whose outgoing reference count is requested.
    /// @return Number of active source-indexed rows.
    /// @note On storage failure this compatibility method logs the failure and returns zero; use the checked
    /// counterpart when zero must be distinguished from an unavailable database.
    [[nodiscard]] std::size_t reference_count_from(core::Address address) const override {
        auto result = reference_count_from_checked(address);
        if (!result) {
            log_reference_query_failure("reference_count_from", result.error());
            return 0U;
        }
        return *result;
    }

    /// Counts incoming references without copying rows for high-fan-in Listing XREF queries.
    /// @param address Destination address whose incoming reference count is requested.
    /// @return Number of active target-indexed rows.
    /// @note On storage failure this compatibility method logs the failure and returns zero; use the checked
    /// counterpart when zero must be distinguished from an unavailable database.
    [[nodiscard]] std::size_t reference_count_to(core::Address address) const override {
        auto result = reference_count_to_checked(address);
        if (!result) {
            log_reference_query_failure("reference_count_to", result.error());
            return 0U;
        }
        return *result;
    }

    /// Returns a bounded page of source-indexed reference rows.
    /// @param address Exact source address whose references are requested.
    /// @param offset Zero-based insertion-order page offset.
    /// @param limit Maximum number of references copied into the page.
    /// @return Stable total row count and bounded source-indexed copies.
    /// @note On storage failure this compatibility method logs the failure and returns an empty page; use the checked
    /// counterpart when the caller must distinguish a query error.
    [[nodiscard]] core::ReferencePage references_from_page(core::Address address, std::size_t offset,
                                                           std::size_t limit) const override {
        auto result = references_from_page_checked(address, offset, limit);
        if (!result) {
            log_reference_query_failure("references_from_page", result.error());
            return core::ReferencePage{offset, 0U, {}};
        }
        return std::move(*result);
    }

    /// Returns a bounded page of destination-indexed reference rows.
    /// @param address Exact destination address whose references are requested.
    /// @param offset Zero-based insertion-order page offset.
    /// @param limit Maximum number of references copied into the page.
    /// @return Stable total row count and bounded target-indexed copies.
    /// @note On storage failure this compatibility method logs the failure and returns an empty page; use the checked
    /// counterpart when the caller must distinguish a query error.
    [[nodiscard]] core::ReferencePage references_to_page(core::Address address, std::size_t offset,
                                                         std::size_t limit) const override {
        auto result = references_to_page_checked(address, offset, limit);
        if (!result) {
            log_reference_query_failure("references_to_page", result.error());
            return core::ReferencePage{offset, 0U, {}};
        }
        return std::move(*result);
    }

    /// Returns a bounded source page while preserving SQLite errors for analysis and RPC callers.
    /// @param address Exact source address whose outgoing references are requested.
    /// @param offset Zero-based event-order page offset.
    /// @param limit Maximum number of rows copied into the page.
    /// @return Stable total and bounded rows, or the underlying SQLite query error.
    [[nodiscard]] core::Result<core::ReferencePage>
    references_from_page_checked(core::Address address, std::size_t offset, std::size_t limit) const override {
        const auto query = reference_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->page_from(address, offset, limit);
    }

    /// Returns one bounded source page for an inclusive range through the persistent SQLite source index.
    [[nodiscard]] core::Result<core::ReferenceRangePage>
    references_from_range_page_checked(core::AddressRange range,
                                        std::optional<core::ReferenceRangeCursor> after,
                                        std::size_t limit) const override {
        const auto query = reference_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->page_from_range(range, std::move(after), limit);
    }

    /// Returns a bounded target page while preserving SQLite errors for RPC callers.
    /// @param address Exact target address whose incoming references are requested.
    /// @param offset Zero-based event-order page offset.
    /// @param limit Maximum number of rows copied into the page.
    /// @return Stable total and bounded rows, or the underlying SQLite query error.
    [[nodiscard]] core::Result<core::ReferencePage>
    references_to_page_checked(core::Address address, std::size_t offset, std::size_t limit) const override {
        const auto query = reference_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->page_to(address, offset, limit);
    }

    /// Returns aligned target pages using one SQLite window query for the complete address batch.
    /// @param addresses Target addresses whose incoming references are requested in input order.
    /// @param offset Zero-based event-order page offset shared by each target.
    /// @param limit Maximum references copied for each target, capped at 64.
    /// @return Aligned bounded pages, or the storage or argument error.
    [[nodiscard]] core::Result<std::vector<core::ReferencePage>>
    references_to_pages(std::span<const core::Address> addresses, std::size_t offset,
                        std::size_t limit) const override {
        const auto query = reference_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->pages_to(addresses, offset, limit);
    }

    /// Returns aligned source pages using one SQLite window query for the complete address batch.
    /// @param addresses Source addresses whose outgoing references are requested in input order.
    /// @param offset Zero-based event-order page offset shared by each source.
    /// @param limit Maximum references copied for each source, capped at 64.
    /// @return Aligned bounded pages, or the storage or argument error.
    [[nodiscard]] core::Result<std::vector<core::ReferencePage>>
    references_from_pages(std::span<const core::Address> addresses, std::size_t offset,
                          std::size_t limit) const override {
        const auto query = reference_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->pages_from(addresses, offset, limit);
    }

    /// Reads incoming call/jump edges without scanning data references in the selected address buckets.
    /// @param addresses Target addresses whose control-flow references are requested in input order.
    /// @param offset Zero-based page offset shared by each target.
    /// @param limit Maximum references copied per target, capped at 64.
    /// @return Aligned flow-reference pages, or the storage or argument error.
    [[nodiscard]] core::Result<std::vector<core::ReferencePage>>
    control_flow_references_to_pages(std::span<const core::Address> addresses, std::size_t offset,
                                     std::size_t limit) const override {
        const auto query = reference_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->flow_pages_to(addresses, offset, limit);
    }

    /// Reads outgoing call/jump edges without scanning data references in the selected address buckets.
    /// @param addresses Source addresses whose control-flow references are requested in input order.
    /// @param offset Zero-based page offset shared by each source.
    /// @param limit Maximum references copied per source, capped at 64.
    /// @return Aligned flow-reference pages, or the storage or argument error.
    [[nodiscard]] core::Result<std::vector<core::ReferencePage>>
    control_flow_references_from_pages(std::span<const core::Address> addresses, std::size_t offset,
                                       std::size_t limit) const override {
        const auto query = reference_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->flow_pages_from(addresses, offset, limit);
    }

    /// Copies every outgoing reference in bounded SQL pages for consumers that need a complete source set.
    /// @param address Exact source address whose complete reference set is requested.
    /// @return All rows in deterministic event order, or the first SQLite or row-decoding error.
    [[nodiscard]] core::Result<std::vector<core::Reference>> references_from_checked(core::Address address) const override {
        return read_all_references(address, true);
    }

    /// Counts source references through the indexed SQLite projection.
    /// @param address Exact source address whose row count is requested.
    /// @return Active row count, or a database query error.
    [[nodiscard]] core::Result<std::size_t> reference_count_from_checked(core::Address address) const override {
        const auto query = reference_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->count_from(address);
    }

    /// Counts destination references through the reverse SQLite index.
    /// @param address Exact target address whose row count is requested.
    /// @return Active row count, or a database query error.
    [[nodiscard]] core::Result<std::size_t> reference_count_to_checked(core::Address address) const override {
        const auto query = reference_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->count_to(address);
    }

    /// Returns all current symbols in stable entity order.
    /// @return Every canonical symbol; query failures are logged and yield an empty result.
    [[nodiscard]] std::vector<core::Symbol> symbols() const override {
        return read_all_enumeration_rows<core::Symbol>(
            core::contracts::ProjectModelEnumerationKind::symbols, "symbols");
    }

    /// Reads one bounded keyset page of current symbol IDs with a producer-owned prefix.
    /// @param id_prefix Exact symbol identity prefix.
    /// @param after_entity_id Exclusive cursor into identity order.
    /// @param limit Maximum page size.
    /// @return Current matching IDs or a storage/argument diagnostic.
    [[nodiscard]] core::Result<std::vector<std::string>>
    symbol_ids_with_prefix_page(std::string_view id_prefix, std::string_view after_entity_id,
                                std::size_t limit) const override {
        if (id_prefix.empty() || limit == 0U ||
            limit > core::contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Symbol prefix page is outside its supported bounds"));
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto ids = (*entity_query)->symbol_ids_with_prefix_page(id_prefix, after_entity_id, limit);
            if (!ids) {
                log_entity_query_failure("symbol_ids_with_prefix_page", ids.error());
                return std::unexpected(ids.error());
            }
            return ids;
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Pinned symbol prefix query is unavailable for the selected SQLite revision"));
        std::vector<std::string> rows;
        rows.reserve(limit);
        std::shared_lock lock(mutex_);
        const auto first = after_entity_id.empty() ? symbols_.begin()
                                                   : symbols_.upper_bound(core::EntityId{std::string{after_entity_id}});
        for (auto row = first; row != symbols_.end(); ++row) {
            const auto& [id, symbol] = *row;
            static_cast<void>(symbol);
            if (!id.value().starts_with(id_prefix))
                continue;
            rows.push_back(id.value());
            if (rows.size() == limit)
                break;
        }
        return rows;
    }
    /// Resolves one stable symbol row through the current entity-event index when the pinned query supports it.
    /// @param id Stable symbol entity identity from a data reference or dependency root.
    /// @return Matching row, no value when absent, or the projection fallback when the indexed reader is unavailable.
    [[nodiscard]] std::optional<core::Symbol> symbol_by_identity(std::string_view id) const override {
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto event = (*entity_query)->entity_event(core::contracts::ProjectModelEnumerationKind::symbols, id);
            if (!event) {
                log_entity_query_failure("symbol_by_identity", event.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::nullopt;
            } else if (*event) {
                auto decoded = decode_entity_row<core::Symbol>(
                    **event, [](const auto& model) { return model.symbols(); });
                if (decoded) {
                    std::array<core::Symbol, 1U> selected{std::move(*decoded)};
                    if (const auto hydrated = hydrate_namespace_names(std::span{selected}); !hydrated) {
                        log_entity_query_failure("symbol_by_identity_namespace", hydrated.error());
                        return std::nullopt;
                    }
                    return std::move(selected.front());
                }
                log_entity_query_failure("symbol_by_identity_decode", decoded.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::nullopt;
            } else {
                return std::nullopt;
            }
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::nullopt;
        const auto current = model_query::SoftwareModelQuery::symbols(query_context());
        const auto found = std::ranges::find(current, id, [](const auto& symbol) { return symbol.id.value(); });
        return found == current.end() ? std::nullopt : std::optional<core::Symbol>{*found};
    }

    /// Returns all mapped regions in stable entity order.
    [[nodiscard]] std::vector<core::MemoryRegion> memory_regions() const override {
        return read_all_enumeration_rows<core::MemoryRegion>(
            core::contracts::ProjectModelEnumerationKind::memory_regions, "memory_regions");
    }

    /// Reads one mapped region through SQLite's address index instead of hydrating the complete region catalog.
    [[nodiscard]] core::Result<std::optional<core::MemoryRegion>>
    memory_region_at(core::Address address) const override {
        if (reference_store_)
            return reference_store_->memory_region_at(std::move(address));
        std::shared_lock lock(mutex_);
        std::optional<core::MemoryRegion> selected;
        for (const auto& [id, region] : regions_) {
            static_cast<void>(id);
            if (!region.range.contains(address))
                continue;
            if (selected)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict, "More than one mapped memory region contains the address"));
            selected = region;
        }
        return selected;
    }

    /// Reads only mapped regions intersecting one bounded address scope.
    [[nodiscard]] core::Result<std::vector<core::MemoryRegion>>
    memory_regions_in_range(core::AddressRange range, std::size_t limit) const override {
        if (reference_store_)
            return reference_store_->memory_regions_in_range(std::move(range), limit);
        if (range.start.space.empty() || range.start.space != range.end.space ||
            range.end.offset < range.start.offset || limit == 0U ||
            limit > core::contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Mapped-memory query requires one valid bounded address range"));
        std::shared_lock lock(mutex_);
        std::vector<core::MemoryRegion> result;
        for (const auto& [id, region] : regions_) {
            static_cast<void>(id);
            if (region.range.start.space != range.start.space || region.range.end.offset < range.start.offset ||
                region.range.start.offset > range.end.offset)
                continue;
            if (result.size() == limit)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "One mapped-memory scope contains more regions than its bounded query allows"));
            result.push_back(region);
        }
        std::ranges::sort(result, {}, [](const core::MemoryRegion& region) { return region.range.start; });
        return result;
    }

    /// Returns all canonical data types in deterministic stable-ID order.
    [[nodiscard]] std::vector<core::DataTypeDescriptor> data_types() const override {
        return read_all_enumeration_rows<core::DataTypeDescriptor>(
            core::contracts::ProjectModelEnumerationKind::data_types, "data_types");
    }

    [[nodiscard]] core::Result<std::optional<std::string>>
    namespace_path_by_id_checked(const core::NamespaceId& namespace_id) const override {
        const auto query = entity_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->namespace_path_by_id(namespace_id);
    }

    [[nodiscard]] core::Result<std::optional<core::NamespaceId>>
    namespace_id_by_current_path_checked(std::string_view current_path) const override {
        const auto query = entity_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->namespace_id_by_current_path(current_path);
    }

    [[nodiscard]] core::Result<std::vector<core::NamespaceId>>
    namespace_ids_in_current_subtree_checked(std::string_view current_path, std::size_t limit) const override {
        const auto query = entity_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->namespace_ids_in_current_subtree(current_path, limit);
    }

    [[nodiscard]] core::Result<std::vector<core::NamespacePathMapping>>
    namespace_paths_by_identity_checked(std::span<const core::NamespaceId> namespace_ids) const override {
        const auto query = entity_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->namespace_paths_by_identity(namespace_ids);
    }

    [[nodiscard]] core::Result<std::vector<core::NamespacePathMapping>>
    namespace_ids_by_current_paths_checked(std::span<const std::string> current_paths) const override {
        const auto query = entity_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->namespace_ids_by_current_paths(current_paths);
    }

    [[nodiscard]] core::Result<std::vector<core::NamespacePathMapping>>
    namespace_ids_by_source_paths_checked(std::span<const std::string> source_paths) const override {
        const auto query = entity_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->namespace_ids_by_source_paths(source_paths);
    }

    /// Returns one canonical data type by stable identity.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] std::optional<core::DataTypeDescriptor> data_type(std::string_view id) const override {
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto event = (*entity_query)->entity_event(core::contracts::ProjectModelEnumerationKind::data_types, id);
            if (!event) {
                log_entity_query_failure("data_type", event.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::nullopt;
            } else if (*event) {
                auto decoded = decode_entity_row<core::DataTypeDescriptor>(
                    **event, [](const auto& model) { return model.data_types(); });
                if (!decoded) {
                    log_entity_query_failure("data_type_decode", decoded.error());
                    if (pinned_entity_query_ || uses_durable_read_head())
                        return std::nullopt;
                } else {
                    std::array<core::DataTypeDescriptor, 1U> selected{std::move(*decoded)};
                    const auto hydrated = hydrate_namespace_names(std::span{selected});
                    if (hydrated)
                        return std::move(selected.front());
                    log_entity_query_failure("data_type_namespace_decode", hydrated.error());
                    if (pinned_entity_query_ || uses_durable_read_head())
                        return std::nullopt;
                }
            }
        }
        if (pinned_entity_query_ || uses_durable_read_head())
            return std::nullopt;
        return model_query::SoftwareModelQuery::data_type(query_context(), id);
    }

    /// Decodes only a bounded set of selected type events through the pinned SQLite identity index.
    /// @param type_ids Stable identities required by a caller-side type dependency traversal.
    /// @return Existing canonical descriptors in request order, or a storage/event diagnostic.
    [[nodiscard]] core::Result<std::vector<core::DataTypeDescriptor>>
    data_types_by_identity_checked(std::span<const std::string> type_ids) const override {
        if (type_ids.size() > core::contracts::maximum_project_model_type_descriptor_lookup_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Data-type descriptor lookup exceeds its supported bounds"));
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto events = (*entity_query)->data_types_by_identity(type_ids);
            if (!events) {
                log_entity_query_failure("data_types_by_identity", events.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::unexpected(events.error());
            } else {
                std::vector<core::DataTypeDescriptor> descriptors;
                descriptors.reserve(events->size());
                for (const auto& event : *events) {
                    auto decoded = decode_entity_row<core::DataTypeDescriptor>(
                        event, [](const auto& model) { return model.data_types(); });
                    if (!decoded) {
                        log_entity_query_failure("data_types_by_identity_decode", decoded.error());
                        return std::unexpected(decoded.error());
                    }
                    descriptors.push_back(std::move(*decoded));
                }
                if (const auto hydrated = hydrate_namespace_names(std::span{descriptors}); !hydrated)
                    return std::unexpected(hydrated.error());
                return descriptors;
            }
        } else if (pinned_entity_query_ || uses_durable_read_head()) {
            return std::unexpected(entity_query.error());
        }

        std::vector<core::DataTypeDescriptor> descriptors;
        descriptors.reserve(type_ids.size());
        std::unordered_set<std::string> seen;
        for (const auto& type_id : type_ids) {
            if (type_id.empty() || !seen.emplace(type_id).second)
                continue;
            if (auto descriptor = model_query::SoftwareModelQuery::data_type(query_context(), type_id))
                descriptors.push_back(std::move(*descriptor));
        }
        return descriptors;
    }

    /// Reads compact sizes for a bounded type-ID batch from SQLite instead of hydrating full type events per symbol.
    /// @param type_ids Canonical type IDs whose declared byte sizes are needed by the caller.
    /// @return Current IDs and sizes, or an argument, storage, or unsupported diagnostic.
    [[nodiscard]] core::Result<std::vector<core::contracts::ProjectModelDataTypeSize>>
    data_type_sizes_checked(std::span<const std::string> type_ids) const override {
        if (type_ids.size() > core::contracts::maximum_project_model_type_size_lookup_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Data-type size lookup exceeds its supported bounds"));
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto sizes = (*entity_query)->data_type_sizes(type_ids);
            if (sizes)
                return std::move(*sizes);
            log_entity_query_failure("data_type_sizes", sizes.error());
            if (pinned_entity_query_ || uses_durable_read_head())
                return std::unexpected(sizes.error());
        } else if (pinned_entity_query_ || uses_durable_read_head()) {
            return std::unexpected(entity_query.error());
        }
        std::vector<core::contracts::ProjectModelDataTypeSize> result;
        result.reserve(type_ids.size());
        std::unordered_set<std::string> seen;
        for (const auto& type_id : type_ids) {
            if (type_id.empty() || !seen.emplace(type_id).second)
                continue;
            if (const auto type = model_query::SoftwareModelQuery::data_type(query_context(), type_id))
                result.push_back({type_id, type->size});
        }
        return result;
    }

    /// Resolves compact type display names through the current indexed SQLite type-name projection.
    /// @param type_ids Type IDs selected from one generated file's ordered membership.
    /// @return Existing IDs and names in first-input order, or a storage/currentness diagnostic.
    [[nodiscard]] core::Result<std::vector<core::contracts::ProjectModelDataTypeName>>
    data_type_names_checked(std::span<const std::string> type_ids) const override {
        if (type_ids.size() > core::contracts::maximum_project_model_type_name_lookup_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Data-type name lookup exceeds its supported bounds"));
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto names = (*entity_query)->data_type_names(type_ids);
            if (names)
                return std::move(*names);
            log_entity_query_failure("data_type_names", names.error());
            if (pinned_entity_query_ || uses_durable_read_head())
                return std::unexpected(names.error());
        } else if (pinned_entity_query_ || uses_durable_read_head()) {
            return std::unexpected(entity_query.error());
        }
        std::vector<core::contracts::ProjectModelDataTypeName> result;
        result.reserve(type_ids.size());
        std::unordered_set<std::string> seen;
        for (const auto& type_id : type_ids) {
            if (type_id.empty() || !seen.emplace(type_id).second)
                continue;
            if (const auto type = model_query::SoftwareModelQuery::data_type(query_context(), type_id))
                result.push_back({type_id, type->name, core::events::data_type_kind_name(type->kind)});
        }
        return result;
    }

    /// Reads one bounded page of indexed reverse references to a canonical type.
    [[nodiscard]] core::Result<std::vector<core::contracts::ProjectModelTypeReferenceOwner>>
    type_reference_owners_checked(std::string_view type_id, std::string_view owner_kind,
                                  std::string_view after_owner_id, std::size_t limit) const override {
        const auto entity_query = entity_query_handle();
        if (entity_query) {
            auto owners = (*entity_query)->type_reference_owners(type_id, owner_kind, after_owner_id, limit);
            if (owners)
                return std::move(*owners);
            log_entity_query_failure("type_reference_owners", owners.error());
            return std::unexpected(owners.error());
        }
        return std::unexpected(entity_query.error());
    }

    /// Resolves exact selected type names through one bounded SQLite name-index request.
    /// @param names Namespace/name pairs used by one selected source-header rendering context.
    /// @return Existing owners in first-input order, or an argument/storage/unsupported diagnostic.
    [[nodiscard]] core::Result<std::vector<core::contracts::ProjectModelDataTypeNameOwner>>
    data_type_name_owners_checked(
        std::span<const core::contracts::ProjectModelDataTypeNameOwnerCandidate> names) const override {
        if (names.size() > core::contracts::maximum_project_model_type_name_owner_lookup_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Type name-owner lookup exceeds its supported bounds"));
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto owners = (*entity_query)->data_type_name_owners(names);
            if (owners)
                return std::move(*owners);
            log_entity_query_failure("data_type_name_owners", owners.error());
            if (pinned_entity_query_ || uses_durable_read_head())
                return std::unexpected(owners.error());
        } else if (pinned_entity_query_ || uses_durable_read_head()) {
            return std::unexpected(entity_query.error());
        }
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "Exact type name-owner lookup requires the indexed SQLite entity query"));
    }

    /// Decodes only selected symbol events through the pinned SQLite identity index.
    /// @param symbol_ids Stable identities selected from one generated-file membership.
    /// @return Current symbol snapshots in request order, omitting deleted identities.
    [[nodiscard]] core::Result<std::vector<core::Symbol>>
    symbols_by_identity_checked(std::span<const std::string> symbol_ids) const override {
        if (symbol_ids.size() > core::contracts::maximum_project_model_symbol_descriptor_lookup_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Symbol descriptor lookup exceeds its supported bounds"));
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto events = (*entity_query)->symbols_by_identity(symbol_ids);
            if (!events) {
                log_entity_query_failure("symbols_by_identity", events.error());
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::unexpected(events.error());
            } else {
                std::vector<core::Symbol> symbols;
                symbols.reserve(events->size());
                for (const auto& event : *events) {
                    auto decoded = decode_entity_row<core::Symbol>(
                        event, [](const auto& model) { return model.symbols(); });
                    if (!decoded) {
                        log_entity_query_failure("symbols_by_identity_decode", decoded.error());
                        return std::unexpected(decoded.error());
                    }
                    symbols.push_back(std::move(*decoded));
                }
                if (const auto hydrated = hydrate_namespace_names(std::span{symbols}); !hydrated)
                    return std::unexpected(hydrated.error());
                return symbols;
            }
        } else if (pinned_entity_query_ || uses_durable_read_head()) {
            return std::unexpected(entity_query.error());
        }

        // Compatibility path for non-SQLite in-memory projections: enumerate once, then retain only requested rows.
        // Durable/pinned snapshots never take this project-wide fallback.
        std::unordered_set<std::string> requested;
        requested.reserve(symbol_ids.size());
        for (const auto& symbol_id : symbol_ids) {
            if (symbol_id.empty() || symbol_id.size() > 4096U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Symbol descriptor lookup contains an invalid identity"));
            requested.emplace(symbol_id);
        }
        std::unordered_map<std::string, core::Symbol> selected;
        selected.reserve(requested.size());
        for (auto& symbol : model_query::SoftwareModelQuery::symbols(query_context()))
            if (requested.contains(symbol.id.value()))
                selected.try_emplace(symbol.id.value(), std::move(symbol));
        std::vector<core::Symbol> result;
        result.reserve(selected.size());
        std::unordered_set<std::string> emitted;
        emitted.reserve(selected.size());
        for (const auto& symbol_id : symbol_ids) {
            const auto found = selected.find(symbol_id);
            if (found != selected.end() && emitted.emplace(symbol_id).second)
                result.push_back(found->second);
        }
        return result;
    }

    /// Resolves compact global display names through bounded indexed SQLite lookups.
    /// @param symbol_ids IDs selected from one generated file's global membership.
    /// @return Existing names in first-input order, or a storage/currentness diagnostic.
    [[nodiscard]] core::Result<std::vector<core::contracts::ProjectModelSymbolName>>
    symbol_names_checked(std::span<const std::string> symbol_ids) const override {
        if (symbol_ids.size() > core::contracts::maximum_project_model_symbol_name_lookup_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Symbol name lookup exceeds its supported bounds"));
        auto entity_query = entity_query_handle();
        if (entity_query) {
            auto names = (*entity_query)->symbol_names(symbol_ids);
            if (names)
                return std::move(*names);
            log_entity_query_failure("symbol_names", names.error());
            return std::unexpected(names.error());
        }
        return std::unexpected(entity_query.error());
    }

    /// Resolves current data-symbol collision members through bounded indexed SQLite queries.
    /// @param candidates Source-safe bases and exact legacy spellings selected by one commit chunk.
    /// @return Matching current data symbols without enumerating unrelated project globals.
    [[nodiscard]] core::Result<std::vector<core::contracts::ProjectModelSymbolCollisionMember>>
    symbol_collision_members_checked(
        std::span<const core::contracts::ProjectModelSymbolCollisionCandidate> candidates) const override {
        if (candidates.size() > core::contracts::maximum_project_model_symbol_collision_candidate_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Symbol collision lookup exceeds its supported bounds"));
        auto entity_query = entity_query_handle();
        if (!entity_query) {
            log_entity_query_failure("symbol_collision_members", entity_query.error());
            return std::unexpected(entity_query.error());
        }
        auto members = (*entity_query)->symbol_collision_members(candidates);
        if (!members)
            log_entity_query_failure("symbol_collision_members", members.error());
        return members;
    }

    /// Resolves exact current symbol-name owners through the indexed SQLite symbol-name key.
    /// @param names Candidate namespace/name pairs that one bounded commit may assign.
    /// @return Existing owners only; absent names do not appear in the result.
    [[nodiscard]] core::Result<std::vector<core::contracts::ProjectModelSymbolNameOwner>>
    symbol_name_owners_checked(
        std::span<const core::contracts::ProjectModelSymbolNameOwnerCandidate> names) const override {
        if (names.size() > core::contracts::maximum_project_model_symbol_name_owner_lookup_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Symbol name-owner lookup exceeds its supported bounds"));
        auto entity_query = entity_query_handle();
        if (!entity_query) {
            log_entity_query_failure("symbol_name_owners", entity_query.error());
            return std::unexpected(entity_query.error());
        }
        auto owners = (*entity_query)->symbol_name_owners(names);
        if (!owners)
            log_entity_query_failure("symbol_name_owners", owners.error());
        return owners;
    }

    /// Resolves exact current entity-name owners from one bounded SQLite query over the existing name indexes.
    /// @param names Exact source names scoped by stable namespace identity.
    /// @return Current functions, data types, and address-backed global symbols that own those names.
    [[nodiscard]] core::Result<std::vector<core::contracts::ProjectModelEntityNameOwner>>
    project_entity_name_owners_checked(
        std::span<const core::contracts::ProjectModelEntityNameOwnerCandidate> names) const override {
        if (names.size() > core::contracts::maximum_project_model_entity_name_owner_lookup_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Scoped entity-name lookup exceeds its supported bounds"));
        auto entity_query = entity_query_handle();
        if (!entity_query) {
            log_entity_query_failure("project_entity_name_owners", entity_query.error());
            return std::unexpected(entity_query.error());
        }
        auto owners = (*entity_query)->project_entity_name_owners(names);
        if (!owners)
            log_entity_query_failure("project_entity_name_owners", owners.error());
        return owners;
    }

    /// Resolves one exact canonical type name from the indexed SQLite type-name projection.
    /// @param name_space Exact namespace, empty for project-global types.
    /// @param name Exact unqualified type name.
    /// @return The current descriptor, no value when absent, or a storage/decode diagnostic.
    [[nodiscard]] core::Result<std::optional<core::DataTypeDescriptor>>
    data_type_by_name(std::string_view name_space, std::string_view name) const override {
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto event = (*entity_query)->data_type_by_name(name_space, name);
            if (!event) {
                log_entity_query_failure("data_type_by_name", event.error());
                return std::unexpected(event.error());
            }
            if (!*event)
                return std::optional<core::DataTypeDescriptor>{};
            auto decoded = decode_entity_row<core::DataTypeDescriptor>(
                **event, [](const auto& model) { return model.data_types(); });
            if (!decoded) {
                log_entity_query_failure("data_type_by_name_decode", decoded.error());
                return std::unexpected(decoded.error());
            }
            std::array<core::DataTypeDescriptor, 1U> selected{std::move(*decoded)};
            if (const auto hydrated = hydrate_namespace_names(std::span{selected}); !hydrated)
                return std::unexpected(hydrated.error());
            return std::optional<core::DataTypeDescriptor>{std::move(selected.front())};
        }
        if (pinned_entity_query_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite type-name query is unavailable"));
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "Exact type-name lookup requires the indexed SQLite entity query"));
    }

    /// Resolves one unique unqualified canonical type name through the current SQLite name index.
    /// @param name Exact source type name without a namespace.
    /// @return The unique descriptor, no value when absent/ambiguous, or a storage/decode diagnostic.
    [[nodiscard]] core::Result<std::optional<core::DataTypeDescriptor>>
    data_type_by_unqualified_name(std::string_view name) const override {
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto event = (*entity_query)->data_type_by_unqualified_name(name);
            if (!event) {
                log_entity_query_failure("data_type_by_unqualified_name", event.error());
                return std::unexpected(event.error());
            }
            if (!*event)
                return std::optional<core::DataTypeDescriptor>{};
            auto decoded = decode_entity_row<core::DataTypeDescriptor>(
                **event, [](const auto& model) { return model.data_types(); });
            if (!decoded) {
                log_entity_query_failure("data_type_by_unqualified_name_decode", decoded.error());
                return std::unexpected(decoded.error());
            }
            std::array<core::DataTypeDescriptor, 1U> selected{std::move(*decoded)};
            if (const auto hydrated = hydrate_namespace_names(std::span{selected}); !hydrated)
                return std::unexpected(hydrated.error());
            return std::optional<core::DataTypeDescriptor>{std::move(selected.front())};
        }
        if (pinned_entity_query_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite type-name query is unavailable"));
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "Unique unqualified type-name lookup requires the indexed SQLite entity query"));
    }

    /// Returns the largest current type size from SQLite without decoding any type events.
    /// @return Maximum declared type size or one for an empty catalog.
    [[nodiscard]] core::Result<std::uint64_t> maximum_data_type_size_checked() const override {
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto maximum = (*entity_query)->maximum_data_type_size();
            if (!maximum)
                log_entity_query_failure("maximum_data_type_size", maximum.error());
            return maximum;
        }
        if (pinned_entity_query_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite type-size query is unavailable"));
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "Maximum type-size lookup requires the indexed SQLite entity query"));
    }

    /// Resolves one generated-source file and its complete file-local layout from the indexed file identity.
    [[nodiscard]] core::Result<std::optional<core::GeneratedSourceFile>>
    generated_source_file(std::string_view id) const override {
        // Standalone reducer tests and explicitly in-memory projections have no durable provider; the exact-ID map
        // still supports a bounded lookup without copying the complete file inventory into the query path.
        if (!reference_store_ && !pinned_entity_query_) {
            std::shared_lock lock(mutex_);
            const auto file = generated_source_files_.find(std::string{id});
            if (file == generated_source_files_.end())
                return std::optional<core::GeneratedSourceFile>{};
            return std::optional<core::GeneratedSourceFile>{file->second};
        }
        const auto entity_query = entity_query_handle();
        if (!entity_query)
            return std::unexpected(entity_query.error());
        auto file = (*entity_query)->generated_source_file_by_id(id);
        if (!file)
            log_entity_query_failure("generated_source_file", file.error());
        return file;
    }

    /// Resolves a bounded file-ID batch using one indexed SQLite query and one event-store batch.
    [[nodiscard]] core::Result<std::vector<core::GeneratedSourceFile>>
    generated_source_files_by_identity(std::span<const std::string> ids) const override {
        const auto entity_query = entity_query_handle();
        if (!entity_query)
            return std::unexpected(entity_query.error());
        std::vector<core::GeneratedSourceFile> files;
        files.reserve(ids.size());
        constexpr auto maximum_batch_size = core::contracts::maximum_generated_source_file_identity_batch_size;
        constexpr std::string_view member_hydration_limit_message{
            "Generated-source file batch exceeds the 50000-member hydration bound"};
        const auto append_batch = [&](auto&& self, std::span<const std::string> batch) -> core::Result<void> {
            auto selected = (*entity_query)->generated_source_files_by_identity(batch);
            if (!selected) {
                const auto& error = selected.error();
                if (batch.size() > 1U && error.code == core::DiagnosticCode::invalid_argument &&
                    error.message == member_hydration_limit_message) {
                    // Split only the recoverable membership-cap failure. Logging each failed probe as ERROR
                    // obscures real storage failures when callers are deliberately hydrating large closures.
                    const auto middle = batch.size() / 2U;
                    if (const auto first = self(self, batch.first(middle)); !first)
                        return first;
                    return self(self, batch.subspan(middle));
                }
                return std::unexpected(error);
            }
            files.insert(files.end(), std::make_move_iterator(selected->begin()),
                         std::make_move_iterator(selected->end()));
            return {};
        };
        for (std::size_t offset{}; offset < ids.size(); offset += maximum_batch_size) {
            const auto count = std::min(maximum_batch_size, ids.size() - offset);
            if (const auto loaded = append_batch(append_batch, ids.subspan(offset, count)); !loaded) {
                log_entity_query_failure("generated_source_files_by_identity", loaded.error());
                return std::unexpected(loaded.error());
            }
        }
        return files;
    }

    /// Resolves one generated-source file by exact normalized path.
    [[nodiscard]] core::Result<std::optional<core::GeneratedSourceFile>>
    generated_source_file_by_path(std::string_view relative_path) const override {
        const auto entity_query = entity_query_handle();
        if (!entity_query)
            return std::unexpected(entity_query.error());
        auto file = (*entity_query)->generated_source_file_by_path(relative_path);
        if (!file)
            log_entity_query_failure("generated_source_file_by_path", file.error());
        return file;
    }

    /// Resolves a bounded set of generated-source paths with one pinned SQLite snapshot and one indexed batch query.
    [[nodiscard]] core::Result<std::vector<core::contracts::GeneratedSourceFileSummary>>
    generated_source_file_summaries_by_path(std::span<const std::string> relative_paths) const override {
        const auto entity_query = entity_query_handle();
        if (!entity_query)
            return std::unexpected(entity_query.error());
        auto summaries = (*entity_query)->generated_source_file_summaries_by_path(relative_paths);
        if (!summaries)
            log_entity_query_failure("generated_source_file_summaries_by_path", summaries.error());
        return summaries;
    }

    /// Resolves one entity role to its explicit generated-source file through the reverse-membership index.
    [[nodiscard]] core::Result<std::optional<core::GeneratedSourceFile>>
    generated_source_file_for_member(core::GeneratedSourceEntityKind entity_kind, std::string_view entity_id,
                                     core::GeneratedSourceEntityRole role) const override {
        const auto entity_query = entity_query_handle();
        if (!entity_query)
            return std::unexpected(entity_query.error());
        auto file = (*entity_query)->generated_source_file_for_member(entity_kind, entity_id, role);
        if (!file)
            log_entity_query_failure("generated_source_file_for_member", file.error());
        return file;
    }

    /// Resolves a bounded set of source owners through SQLite without hydrating each file independently.
    [[nodiscard]] core::Result<std::vector<core::contracts::GeneratedSourceMemberOwner>>
    generated_source_member_owners(std::span<const core::GeneratedSourceFileMember> members) const override {
        const auto entity_query = entity_query_handle();
        if (!entity_query)
            return std::unexpected(entity_query.error());
        auto owners = (*entity_query)->generated_source_member_owners(members);
        if (!owners)
            log_entity_query_failure("generated_source_member_owners", owners.error());
        return owners;
    }

    /// Returns a bounded path-prefix page for entity placement selectors.
    [[nodiscard]] core::Result<core::contracts::GeneratedSourceFilePage>
    generated_source_file_page(const core::contracts::GeneratedSourceFilePageRequest& request) const override {
        const auto entity_query = entity_query_handle();
        if (!entity_query)
            return std::unexpected(entity_query.error());
        auto page = (*entity_query)->generated_source_file_page(request);
        if (!page)
            log_entity_query_failure("generated_source_file_page", page.error());
        return page;
    }

    /// Returns the currently replayed chunk scopes owned by one producer/candidate for rerun invalidation.
    /// @param owner Address-space, module, producer, and candidate identity from the next publication.
    /// @return Stable ascending scope starts currently represented by this owner.
    [[nodiscard]] std::vector<std::uint64_t> listing_chunk_scopes(const listing::ListingChunkScopeOwner& owner) const {
        auto scopes = listing_chunk_scopes_checked(owner);
        if (!scopes)
            return {};
        return std::move(*scopes);
    }

    /// Reads prior producer scopes from the pinned SQLite manifest after the model stopped retaining duplicate rows.
    /// @param owner Address-space, module, producer, and candidate identity from the next publication.
    /// @return Stable ascending scope starts, or a listing-reader diagnostic.
    [[nodiscard]] core::Result<std::vector<std::uint64_t>>
    listing_chunk_scopes_checked(const listing::ListingChunkScopeOwner& owner) const {
        {
            std::shared_lock lock(mutex_);
            if (!reference_store_ && !durable_checkpoint_only_) {
                const auto found = listing_chunk_scopes_.find(owner);
                if (found == listing_chunk_scopes_.end())
                    return std::vector<std::uint64_t>{};
                return std::vector<std::uint64_t>{found->second.begin(), found->second.end()};
            }
        }
        auto query = listing_query_handle();
        if (!query) {
            log_listing_query_failure("listing_chunk_scopes", query.error());
            if (!uses_durable_read_head()) {
                std::shared_lock lock(mutex_);
                const auto found = listing_chunk_scopes_.find(owner);
                if (found == listing_chunk_scopes_.end())
                    return std::vector<std::uint64_t>{};
                return std::vector<std::uint64_t>{found->second.begin(), found->second.end()};
            }
            return std::unexpected(query.error());
        }
        auto scopes = (*query)->listing_chunk_scopes(owner);
        if (!scopes)
            log_listing_query_failure("listing_chunk_scopes", scopes.error());
        return scopes;
    }

    /// Owns one reversible associative-container change without cloning unrelated projection rows.
    class UndoAction {
    public:
        /// Releases a polymorphic undo record through its journal owner.
        virtual ~UndoAction() = default;

        /// Reverses one already captured container mutation without allocating a replacement node.
        virtual void undo() noexcept = 0;
    };

    /// Retains a changed row's prior map or set node so rollback can restore its exact value and stable key.
    /// @tparam Container Ordered map or set whose extracted nodes use the same allocator when restored.
    template <typename Container> class RestoreNode final : public UndoAction {
    public:
        /// Creates an inactive undo record before the associated container is mutated.
        /// @param container Container that owns the changed key.
        /// @param key Stable key copied before any row mutation begins.
        RestoreNode(Container& container, const typename Container::key_type& key)
            : container_(&container), key_(key) {}

        /// Captures the old node and activates restoration for both replacements and removals.
        /// @param previous Prior node extracted from the owning container; empty means the key was absent.
        void capture(typename Container::node_type previous) noexcept {
            previous_ = std::move(previous);
            active_ = true;
        }

        /// Activates removal of a newly inserted set member during rollback.
        void activate() noexcept {
            active_ = true;
        }

        /// Removes the replacement row and restores the original same-allocator node when one existed.
        void undo() noexcept override {
            if (!active_)
                return;
            container_->erase(key_);
            if (!previous_.empty()) {
                const auto restored = container_->insert(std::move(previous_));
                // A live row here would mean a later journal action was not reversed before this original node.
                if (!restored.inserted)
                    std::terminate();
            }
            active_ = false;
        }

    private:
        /// Container whose mutation this record reverses.
        Container* container_;
        /// Key used to remove a replacement before the prior node is reinserted.
        typename Container::key_type key_;
        /// Extracted original value, retaining its allocation and mapped object identity.
        typename Container::node_type previous_;
        /// Whether the container changed after the record was safely installed in the journal.
        bool active_{};
    };

    /// Reverses reducer mutations in last-in-first-out order while the projection write lock remains held.
    class ChangeJournal final {
    public:
        /// Rolls back automatically when a batch exits without an explicit commit.
        ~ChangeJournal() {
            rollback();
        }

        /// Allocates and registers a key-specific undo record before the caller mutates its container.
        /// @tparam Container Ordered map or set participating in one projection batch.
        /// @param container Container whose next change must be reversible.
        /// @param key Stable key copied before the mutation starts.
        /// @return The installed undo record that captures the prior node or inserted-member state.
        template <typename Container>
        RestoreNode<Container>& record(Container& container, const typename Container::key_type& key) {
            auto action = std::make_unique<RestoreNode<Container>>(container, key);
            auto* installed = action.get();
            actions_.push_back(std::move(action));
            return *installed;
        }

        /// Restores every captured row in reverse mutation order and disables destructor rollback.
        void rollback() noexcept {
            // Explicit rollback may be followed by scope exit; finished_ prevents a second restoration pass.
            if (finished_)
                return;
            // Later changes can replace or erase nodes captured by earlier actions, so reverse order rebuilds each
            // exact prior map/set state without allocating replacement nodes.
            for (auto action = actions_.rbegin(); action != actions_.rend(); ++action)
                (*action)->undo();
            actions_.clear();
            finished_ = true;
        }

        /// Keeps all applied rows and releases retained old nodes when this batch scope exits.
        void commit() noexcept {
            finished_ = true;
        }

    private:
        /// Per-change records; storage grows with reducer writes in this batch, not with the full model size.
        std::vector<std::unique_ptr<UndoAction>> actions_;
        /// Distinguishes a published batch from one that still requires rollback.
        bool finished_{};
    };

    /// Replaces a row directly during rebuild or records its prior node during an atomic live batch.
    /// @tparam Map Ordered model map keyed by stable row identity.
    /// @param rows Map that owns the row.
    /// @param key Stable identity whose value is being replaced.
    /// @param value Fully decoded replacement value moved into the map.
    /// @param journal Batch journal, or null during exclusive full-history rebuild.
    template <typename Map>
    static void replace_row(Map& rows, const typename Map::key_type& key, typename Map::mapped_type value,
                            ChangeJournal* journal) {
        if (!journal) {
            rows.insert_or_assign(key, std::move(value));
            return;
        }
        auto& undo = journal->record(rows, key);
        undo.capture(rows.extract(key));
        const auto inserted = rows.emplace(key, std::move(value));
        // Extraction under the exclusive projection lock makes a comparator-equal key impossible at this point.
        if (!inserted.second)
            throw std::logic_error("Projection row replacement collided with an existing stable key");
    }

    /// Removes one row directly during rebuild or retains its original node for batch rollback.
    /// @tparam Map Ordered model map keyed by stable row identity.
    /// @param rows Map that owns the row.
    /// @param key Stable identity whose value is being removed.
    /// @param journal Batch journal, or null during exclusive full-history rebuild.
    template <typename Map>
    static void erase_row(Map& rows, const typename Map::key_type& key, ChangeJournal* journal) {
        const auto existing = rows.find(key);
        if (existing == rows.end())
            return;
        if (!journal) {
            rows.erase(existing);
            return;
        }
        auto& undo = journal->record(rows, key);
        undo.capture(rows.extract(existing));
    }

    /// Inserts one idempotency member directly during rebuild or journals its removal for batch rollback.
    /// @tparam Set Ordered identity set owned by the projection.
    /// @param rows Set that records a successfully applied event identity.
    /// @param key Event identity to insert after the reducer succeeds.
    /// @param journal Batch journal, or null during exclusive full-history rebuild.
    template <typename Set>
    static void insert_member(Set& rows, const typename Set::key_type& key, ChangeJournal* journal) {
        if (!journal) {
            rows.insert(key);
            return;
        }
        if (rows.contains(key))
            return;
        auto& undo = journal->record(rows, key);
        const auto inserted = rows.insert(key);
        if (inserted.second)
            undo.activate();
    }

    /// Erases one idempotent membership without copying its containing set, retaining the removed node for rollback.
    /// @tparam Set Ordered identity set participating in one projection batch.
    /// @param rows Set that owns the member.
    /// @param key Stable member identity to remove.
    /// @param journal Batch journal, or null during exclusive full-history rebuild.
    template <typename Set>
    static void erase_member(Set& rows, const typename Set::key_type& key, ChangeJournal* journal) {
        const auto existing = rows.find(key);
        if (existing == rows.end())
            return;
        if (!journal) {
            rows.erase(existing);
            return;
        }
        auto& undo = journal->record(rows, key);
        undo.capture(rows.extract(existing));
    }

    /// Reports failures from compatibility lookups that cannot return a `Result` under the legacy query contract.
    /// @param operation Stable lookup name used for bounded telemetry grouping.
    /// @param error Storage or decoding diagnostic returned by the checked query path.
    static void log_reference_query_failure(std::string_view operation, const core::Error& error) {
        telemetry::log(telemetry::Severity::error, "analysis", "SQLite reference query failed",
                       std::array{telemetry::Field{"recode.reference.query.operation", std::string{operation}},
                                  telemetry::Field{"recode.error.code",
                                                   std::string{core::diagnostic_code_name(error.code)}}});
    }

    /// Reports lazy listing failures from legacy methods that cannot return a `Result` under their old signatures.
    /// @param operation Stable listing lookup name used for bounded telemetry grouping.
    /// @param error Storage, cancellation, or decoding diagnostic returned by the checked query path.
    static void log_listing_query_failure(std::string_view operation, const core::Error& error) {
        telemetry::log(telemetry::Severity::error, "analysis", "SQLite listing query failed",
                       std::array{telemetry::Field{"recode.listing.query.operation", std::string{operation}},
                                  telemetry::Field{"recode.error.code",
                                                   std::string{core::diagnostic_code_name(error.code)}}});
    }

    /// Reports failures from indexed entity reads whose public copy-returning contract has no error channel.
    /// @param operation Stable query name used for bounded telemetry grouping.
    /// @param error SQLite selection, event hydration, or reducer diagnostic.
    static void log_entity_query_failure(std::string_view operation, const core::Error& error) {
        telemetry::log(telemetry::Severity::error, "storage", "SQLite entity query failed",
                       std::array{telemetry::Field{"recode.entity.query.operation", std::string{operation}},
                                  telemetry::Field{"recode.error.code",
                                                   std::string{core::diagnostic_code_name(error.code)}}});
    }

    /// Returns the pinned SQLite reader or the live store reader used by this projection view.
    /// @return Reader whose lifetime is bounded by this query call or snapshot, or a storage configuration error.
    [[nodiscard]] core::Result<std::shared_ptr<storage::SqliteReferenceQuery>> reference_query_handle() const {
        if (reference_query_error_)
            return std::unexpected(*reference_query_error_);
        if (pinned_reference_query_)
            return pinned_reference_query_;
        if (!reference_store_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Project query has no SQLite reference projection"));
        auto query = reference_store_->reference_query();
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite reference projection is not open"));
        return query;
    }

    /// Returns this immutable snapshot's entity reader or opens a short-lived revision-pinned reader for a live query.
    /// @return SQLite entity provider for one exact model revision, or a storage/configuration diagnostic.
    [[nodiscard]] core::Result<std::shared_ptr<storage::SqliteEntityQuery>> entity_query_handle() const {
        if (pinned_entity_query_)
            return pinned_entity_query_;
        if (!reference_store_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project query has no SQLite entity projection"));
        // A live model revision may briefly lag the projection checkpoint while a commit is being published. Reuse
        // the same bounded pin/retry path as other query consumers instead of opening one exact-revision reader here.
        const auto snapshot = pinned_snapshot();
        const auto* projection = dynamic_cast<const SoftwareModelProjection*>(snapshot.get());
        if (projection == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Unable to pin the SQLite entity projection snapshot"));
        if (projection->reference_query_error_)
            return std::unexpected(*projection->reference_query_error_);
        if (!projection->pinned_entity_query_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project query has no authoritative event reader"));
        return projection->pinned_entity_query_;
    }

    /// Returns the pinned listing reader or opens one for this projection's exact current revision.
    /// @return Reader whose transaction pins active chunk visibility, or a storage/revision diagnostic.
    [[nodiscard]] core::Result<std::shared_ptr<storage_listing::SqliteListingQuery>> listing_query_handle() const {
        if (listing_query_error_)
            return std::unexpected(*listing_query_error_);
        if (pinned_listing_query_)
            return pinned_listing_query_;
        if (!reference_store_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                    "Project query has no SQLite listing manifest"));
        core::Revision revision;
        {
            std::shared_lock lock(mutex_);
            revision = revision_;
        }
        return reference_store_->listing_snapshot(revision);
    }

    /// Builds only row addresses for direct-entity scopes used to place section boundaries.
    /// Direct instruction coordinates come from SQLite indexes; chunked instruction candidates come from the
    /// authoritative listing objects without event hydration. Functions and symbols use SQLite indexes in both cases.
    [[nodiscard]] core::Result<std::vector<core::contracts::ListingViewRow>>
    listing_view_scope_position_rows(std::string_view address_space, std::uint64_t scope_start,
                                     const std::vector<core::MemoryRegion>& known_regions,
                                     bool chunked_instructions = false) const {
        using Kind = core::contracts::ListingViewRowKind;
        using Row = core::contracts::ListingViewRow;
        using AddressRow = storage_listing::ListingScopeAddressRow;
        constexpr std::size_t maximum_scope_fact_count{65'536U};
        constexpr std::uint64_t scope_size = listing::instruction_chunk_scope_size;
        const auto scope_end = scope_start > std::numeric_limits<std::uint64_t>::max() - (scope_size - 1U)
                                   ? std::numeric_limits<std::uint64_t>::max()
                                   : scope_start + scope_size - 1U;
        const auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        const auto facts = (*query)->view_scope_address_rows(address_space, scope_start, scope_end,
                                                             !chunked_instructions);
        if (!facts)
            return std::unexpected(facts.error());
        if (facts->size() > maximum_scope_fact_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "One Listing scope contains more than 65,536 indexed address facts"));

        std::vector<const core::MemoryRegion*> regions;
        regions.reserve(known_regions.size());
        for (const auto& region : known_regions)
            if (region.range.start.space.name() == address_space &&
                region.range.end.offset >= scope_start && region.range.start.offset <= scope_end)
                regions.push_back(std::addressof(region));
        const bool has_mapped_regions = !regions.empty();
        const auto region_for_address = [&](const core::Address& address) -> const core::MemoryRegion* {
            const auto found = std::ranges::find_if(regions, [&](const auto* region) {
                return region->range.contains(address);
            });
            return found == regions.end() ? nullptr : *found;
        };
        const auto executable_address = [&](const core::Address& address) {
            const auto* region = region_for_address(address);
            return region != nullptr && region->permissions.executable;
        };

        std::vector<AddressRow> instructions;
        std::vector<AddressRow> function_entries;
        std::vector<AddressRow> symbols;
        instructions.reserve(facts->size());
        function_entries.reserve(facts->size());
        symbols.reserve(facts->size());
        if (chunked_instructions) {
            const auto visited = (*query)->visit_scope_boundaries(
                address_space, scope_start,
                [&](std::uint64_t address, std::uint32_t byte_length) -> core::Result<void> {
                    if (address < scope_start || address > scope_end)
                        return {};
                    if (instructions.size() >= maximum_scope_fact_count)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "One chunk-backed Listing scope contains more than 65,536 active candidates"));
                    instructions.push_back(AddressRow{AddressRow::Kind::instruction, address,
                                                      byte_length, false});
                    return {};
                }, {}, core::contracts::QueryAccessPattern::bounded_transient);
            if (!visited)
                return std::unexpected(visited.error());
        }
        for (const auto& fact : *facts) {
            const core::Address address{core::AddressSpaceId{std::string{address_space}}, fact.address};
            if (fact.kind == AddressRow::Kind::instruction) {
                if (!chunked_instructions && (!has_mapped_regions || executable_address(address)))
                    instructions.push_back(fact);
            } else if (fact.kind == AddressRow::Kind::function_entry) {
                if (has_mapped_regions &&
                    (executable_address(address) || (fact.imported_external && region_for_address(address) != nullptr)))
                    function_entries.push_back(fact);
            } else if (has_mapped_regions || !fact.imported_external) {
                symbols.push_back(fact);
            }
        }
        if (instructions.size() + function_entries.size() + symbols.size() > maximum_scope_fact_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "One Listing scope exceeds the bounded section-position working set"));
        if (has_mapped_regions)
            std::erase_if(instructions, [&](const AddressRow& instruction) {
                return !executable_address(
                    core::Address{core::AddressSpaceId{std::string{address_space}}, instruction.address});
            });
        std::ranges::sort(function_entries, {}, [](const AddressRow& entry) { return entry.address; });

        struct AddressInterval final {
            std::uint64_t start{};
            std::uint64_t end{};
        };
        std::vector<AddressInterval> instruction_coverage;
        instruction_coverage.reserve(instructions.size());
        std::vector<Row> rows;
        rows.reserve(instructions.size() + function_entries.size() + symbols.size() + regions.size() + 16U);
        for (const auto& fact : instructions) {
            const auto length = std::max<std::uint64_t>(fact.byte_length, 1U);
            const auto last = fact.address > std::numeric_limits<std::uint64_t>::max() - (length - 1U)
                                  ? std::numeric_limits<std::uint64_t>::max()
                                  : fact.address + length - 1U;
            instruction_coverage.push_back(AddressInterval{fact.address, last});
            rows.push_back(Row{Kind::instruction,
                               core::Address{core::AddressSpaceId{std::string{address_space}}, fact.address},
                               fact.byte_length, std::monostate{}});
        }
        std::ranges::sort(instruction_coverage, [](const auto& left, const auto& right) {
            return std::tie(left.start, left.end) < std::tie(right.start, right.end);
        });
        std::vector<AddressInterval> merged_instruction_coverage;
        merged_instruction_coverage.reserve(instruction_coverage.size());
        for (const auto& interval : instruction_coverage) {
            if (!merged_instruction_coverage.empty() &&
                (interval.start <= merged_instruction_coverage.back().end ||
                 (merged_instruction_coverage.back().end != std::numeric_limits<std::uint64_t>::max() &&
                  interval.start == merged_instruction_coverage.back().end + 1U)))
                merged_instruction_coverage.back().end = std::max(merged_instruction_coverage.back().end, interval.end);
            else
                merged_instruction_coverage.push_back(interval);
        }
        const auto instruction_covers = [&](std::uint64_t address) {
            const auto found = std::upper_bound(
                merged_instruction_coverage.begin(), merged_instruction_coverage.end(), address,
                [](std::uint64_t selected, const AddressInterval& interval) { return selected < interval.start; });
            return found != merged_instruction_coverage.begin() && std::prev(found)->start <= address &&
                   address <= std::prev(found)->end;
        };
        for (const auto& function : function_entries)
            rows.push_back(Row{Kind::function_header,
                               core::Address{core::AddressSpaceId{std::string{address_space}}, function.address},
                               0U, std::monostate{}});
        for (std::size_t index{}; index < symbols.size();) {
            auto end = index + 1U;
            while (end < symbols.size() && symbols[end].address == symbols[index].address)
                ++end;
            const auto address = symbols[index].address;
            const bool has_imported_external = std::ranges::any_of(
                std::span<const AddressRow>{symbols}.subspan(index, end - index),
                [](const auto& symbol) { return symbol.imported_external; });
            const auto function_entry = std::ranges::lower_bound(
                function_entries, address, {}, [](const AddressRow& entry) { return entry.address; });
            const bool has_function_entry = function_entry != function_entries.end() &&
                                            function_entry->address == address;
            const bool imported_function_entry = has_function_entry && function_entry->imported_external;
            if (!instruction_covers(address) &&
                (!has_function_entry || has_imported_external || imported_function_entry))
                rows.push_back(Row{Kind::data_symbol,
                                   core::Address{core::AddressSpaceId{std::string{address_space}}, address},
                                   1U, std::monostate{}});
            index = end;
        }
        for (const auto* region : regions)
            if (region->range.start.offset >= scope_start && region->range.start.offset <= scope_end)
                rows.push_back(Row{Kind::segment_header, region->range.start, 0U, *region});

        for (const auto* region : regions) {
            const auto region_start = std::max(region->range.start.offset, scope_start);
            const auto region_end = std::min(region->range.end.offset, scope_end);
            if (region_start > region_end)
                continue;
            std::vector<AddressInterval> coverage;
            coverage.reserve(instruction_coverage.size() + symbols.size());
            if (region->permissions.executable)
                for (const auto& interval : merged_instruction_coverage)
                    if (interval.end >= region_start && interval.start <= region_end)
                        coverage.push_back(AddressInterval{std::max(interval.start, region_start),
                                                           std::min(interval.end, region_end)});
            for (const auto& symbol : symbols)
                if (symbol.address >= region_start && symbol.address <= region_end)
                    coverage.push_back(AddressInterval{symbol.address, symbol.address});
            std::ranges::sort(coverage, [](const auto& left, const auto& right) {
                return std::tie(left.start, left.end) < std::tie(right.start, right.end);
            });
            auto cursor = region_start;
            bool covered_to_end{};
            for (const auto& interval : coverage) {
                if (interval.end < cursor)
                    continue;
                if (interval.start > cursor)
                    rows.push_back(Row{Kind::unknown_bytes,
                                       core::Address{core::AddressSpaceId{std::string{address_space}}, cursor},
                                       interval.start - cursor, std::monostate{}});
                if (interval.end == std::numeric_limits<std::uint64_t>::max()) {
                    covered_to_end = true;
                    break;
                }
                cursor = std::max(cursor, interval.end + 1U);
                if (cursor > region_end) {
                    covered_to_end = true;
                    break;
                }
            }
            if (!covered_to_end && cursor <= region_end)
                rows.push_back(Row{Kind::unknown_bytes,
                                   core::Address{core::AddressSpaceId{std::string{address_space}}, cursor},
                                   region_end - cursor + 1U, std::monostate{}});
        }
        const auto row_priority = [](Kind kind) {
            switch (kind) {
                case Kind::segment_header: return 0;
                case Kind::function_header: return 1;
                case Kind::instruction: return 2;
                case Kind::data_symbol: return 3;
                case Kind::unknown_bytes: return 4;
            }
            return 5;
        };
        std::ranges::stable_sort(rows, [&](const Row& left, const Row& right) {
            if (left.address != right.address)
                return left.address < right.address;
            return row_priority(left.kind) < row_priority(right.kind);
        });
        for (auto first = rows.begin(); first != rows.end();) {
            auto last = first + 1;
            while (last != rows.end() && last->address == first->address)
                ++last;
            if (std::ranges::count_if(first, last, [](const Row& row) { return row.kind == Kind::instruction; }) > 1U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "The active Listing contains more than one instruction at the same address"));
            first = last;
        }
        if (rows.size() > maximum_scope_fact_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "One Listing scope exceeds the bounded section-position working set"));
        return rows;
    }

    /// Loads and orders presentation rows for one bounded Listing scope.
    /// Canonical functions, symbols, and direct instructions are selected through the existing SQLite address indexes;
    /// chunk-backed instructions are visited from their immutable scope objects. The temporary working set is limited
    /// to one 16 KiB scope and rejects pathological duplicate-candidate fan-out above the explicit row budget.
    [[nodiscard]] core::Result<std::vector<core::contracts::ListingViewRow>>
    build_listing_view_scope_rows(std::string_view address_space, std::uint64_t scope_start,
                                  std::stop_token cancellation,
                                  core::contracts::QueryAccessPattern access =
                                      core::contracts::QueryAccessPattern::interactive,
                                  const std::vector<core::MemoryRegion>* known_regions = nullptr) const {
        telemetry::Span span{"projection.listing.view_scope_rows", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "projection"};
        span.attribute("recode.listing.scope.address_space", std::string{address_space});
        span.attribute("recode.listing.scope.start", static_cast<std::int64_t>(scope_start));
        using Kind = core::contracts::ListingViewRowKind;
        using Row = core::contracts::ListingViewRow;
        using Record = core::contracts::ListingQueryRecord;
        constexpr std::size_t maximum_scope_fact_count{65'536U};
        constexpr std::size_t maximum_scope_semantic_rows{maximum_scope_fact_count * 2U + 512U};
        constexpr std::uint64_t scope_size = listing::instruction_chunk_scope_size;
        const auto scope_end = scope_start > std::numeric_limits<std::uint64_t>::max() - (scope_size - 1U)
                                   ? std::numeric_limits<std::uint64_t>::max()
                                   : scope_start + scope_size - 1U;
        const auto start_address = core::Address{core::AddressSpaceId{std::string{address_space}}, scope_start};
        const auto end_address = core::Address{core::AddressSpaceId{std::string{address_space}}, scope_end};
        const auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        const auto chunked = (*query)->scope_has_publications(address_space, scope_start);
        if (!chunked)
            return std::unexpected(chunked.error());

        std::vector<Record> instructions;
        const auto append_instruction = [&](Record record) -> core::Result<void> {
            if (record.instruction.key.address.space.name() != address_space ||
                record.instruction.key.address.offset < scope_start ||
                record.instruction.key.address.offset > scope_end)
                return {};
            if (instructions.size() >= maximum_scope_fact_count)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "One Listing scope contains more than 65,536 active instruction candidates"));
            instructions.push_back(std::move(record));
            return {};
        };
        if (*chunked) {
            const auto visited = (*query)->visit_scope_records(
                address_space, scope_start,
                [&](const Record& record) { return append_instruction(record); }, cancellation,
                access);
            if (!visited)
                return std::unexpected(visited.error());
        } else {
            std::optional<core::contracts::ProjectModelAddressCursor> cursor;
            do {
                if (cancellation.stop_requested())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                             "Listing scope query was cancelled"));
                const core::contracts::ProjectModelAddressCursorPageRequest request{
                    core::contracts::ProjectModelAddressPageKind::instruction_events,
                    cursor ? std::nullopt : std::optional{start_address}, cursor, 512U};
                const auto page = project_model_address_cursor_page(request);
                if (!page)
                    return std::unexpected(page.error());
                const auto& values = std::get<std::vector<core::Instruction>>(page->rows);
                for (std::size_t index{}; index < values.size(); ++index) {
                    const auto& instruction = values[index];
                    if (instruction.key.address.space.name() != address_space ||
                        instruction.key.address.offset > scope_end)
                        break;
                    Record record;
                    record.instruction = instruction;
                    record.module_id = instruction.provenance;
                    record.producer_id = instruction.provenance;
                    record.candidate_identity = instruction.key.entity.value();
                    record.publication_sequence = index < page->row_sequences.size() ? page->row_sequences[index] : 0U;
                    record.base_candidate_identity = record.candidate_identity;
                    record.base_producer_identity = record.producer_id;
                    if (const auto appended = append_instruction(std::move(record)); !appended)
                        return std::unexpected(appended.error());
                }
                if (page->has_more && !page->next_cursor)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Direct Listing instruction page has no continuation cursor"));
                cursor = page->next_cursor;
                if (!page->has_more || values.empty() || values.back().key.address.offset > scope_end)
                    break;
            } while (cursor.has_value());
        }

        const auto load_address_family = [&](core::contracts::ProjectModelAddressPageKind family,
                                             auto& destination) -> core::Result<void> {
            std::size_t offset{};
            std::size_t total_count{};
            do {
                if (cancellation.stop_requested())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                             "Listing scope entity query was cancelled"));
                // A forward cursor can hydrate 512 rows past this scope just to discover the 16 KiB boundary.
                // The range page keeps both SQLite selection and authoritative event hydration inside this scope.
                const core::contracts::ProjectModelAddressPageRequest request{
                    family, core::AddressRange{start_address, end_address}, offset, 512U};
                const auto page = project_model_address_page(request);
                if (!page)
                    return std::unexpected(page.error());
                if (page->rows.index() != (family == core::contracts::ProjectModelAddressPageKind::function_entries
                                               ? 1U
                                               : 2U))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Address-bounded Listing query returned an unexpected row family"));
                if (offset == 0U)
                    total_count = page->total_count;
                else if (page->total_count != total_count)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Listing scope entity count changed inside a pinned SQLite snapshot"));
                if (total_count == 0U)
                    break;
                if constexpr (std::same_as<std::remove_cvref_t<decltype(destination)>,
                                           std::vector<core::FunctionSnapshot>>) {
                    const auto& values = std::get<std::vector<core::FunctionSnapshot>>(page->rows);
                    for (const auto& value : values) {
                        if (destination.size() + instructions.size() >= maximum_scope_fact_count)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_unavailable,
                                "One Listing scope exceeds the bounded function working set"));
                        destination.push_back(value);
                    }
                } else {
                    const auto& values = std::get<std::vector<core::Symbol>>(page->rows);
                    for (const auto& value : values) {
                        if (!value.address)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "Address-bounded Listing symbol has no address"));
                        if (destination.size() + instructions.size() >= maximum_scope_fact_count)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_unavailable,
                                "One Listing scope exceeds the bounded symbol working set"));
                        destination.push_back(value);
                    }
                }
                const auto returned = std::visit([](const auto& values) { return values.size(); }, page->rows);
                if (returned == 0U || returned != std::min<std::size_t>(512U, total_count - offset))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Address-bounded Listing query returned incomplete scope coverage"));
                offset += returned;
                if (offset >= total_count)
                    break;
            } while (true);
            return {};
        };

        std::vector<core::FunctionSnapshot> functions;
        if (const auto loaded = load_address_family(core::contracts::ProjectModelAddressPageKind::function_entries,
                                                    functions);
            !loaded)
            return std::unexpected(loaded.error());
        std::vector<core::Symbol> symbols;
        if (const auto loaded = load_address_family(core::contracts::ProjectModelAddressPageKind::symbols, symbols);
            !loaded)
            return std::unexpected(loaded.error());
        if (functions.size() + symbols.size() + instructions.size() > maximum_scope_fact_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "One Listing scope exceeds the combined bounded entity working set"));

        std::vector<core::MemoryRegion> regions;
        if (known_regions != nullptr) {
            regions = *known_regions;
            std::erase_if(regions, [&](const core::MemoryRegion& region) {
                return region.range.start.space.name() != address_space || region.range.end.offset < scope_start ||
                       region.range.start.offset > scope_end;
            });
        } else {
            const auto scope_size = static_cast<std::uint64_t>(listing::instruction_chunk_scope_size);
            const auto scope_end_address = scope_start > std::numeric_limits<std::uint64_t>::max() - (scope_size - 1U)
                                               ? std::numeric_limits<std::uint64_t>::max()
                                               : scope_start + scope_size - 1U;
            auto scoped_regions = memory_regions_in_range(
                core::AddressRange{core::Address{core::AddressSpaceId{std::string{address_space}}, scope_start},
                                   core::Address{core::AddressSpaceId{std::string{address_space}},
                                                 scope_end_address}},
                core::contracts::maximum_project_model_enumeration_page_size);
            if (!scoped_regions)
                return std::unexpected(scoped_regions.error());
            regions = std::move(*scoped_regions);
        }
        const bool has_mapped_regions = !regions.empty();
        const auto region_for_address = [&](const core::Address& address) -> const core::MemoryRegion* {
            const auto region = std::ranges::find_if(regions, [&](const core::MemoryRegion& candidate) {
                return candidate.range.contains(address);
            });
            return region == regions.end() ? nullptr : std::addressof(*region);
        };
        const auto executable_address = [&](const core::Address& address) {
            const auto* region = region_for_address(address);
            return region != nullptr && region->permissions.executable;
        };
        if (has_mapped_regions) {
            std::erase_if(instructions, [&](const Record& record) {
                return !executable_address(record.instruction.key.address);
            });
            std::erase_if(functions, [&](const core::FunctionSnapshot& function) {
                return !executable_address(function.key.entry) &&
                       (!function.external || region_for_address(function.key.entry) == nullptr);
            });
        } else {
            // Address-only function declarations in unmapped spaces have no bytes or executable Listing location.
            functions.clear();
            std::erase_if(symbols, [](const core::Symbol& symbol) {
                return symbol.kind == core::SymbolKind::external && symbol.source == core::SymbolSource::import;
            });
        }

        std::vector<Row> rows;
        rows.reserve(instructions.size() + functions.size() + symbols.size() + regions.size() + 16U);
        for (auto& record : instructions)
            rows.push_back(Row{Kind::instruction, record.instruction.key.address, record.instruction.length,
                               std::move(record)});
        std::vector<core::Address> function_entry_addresses;
        std::vector<core::Address> imported_function_entry_addresses;
        function_entry_addresses.reserve(functions.size());
        imported_function_entry_addresses.reserve(functions.size());
        for (auto& function : functions) {
            function_entry_addresses.push_back(function.key.entry);
            if (function.external)
                imported_function_entry_addresses.push_back(function.key.entry);
            rows.push_back(Row{Kind::function_header, function.key.entry, 0U, std::move(function)});
        }
        std::ranges::sort(function_entry_addresses);
        std::ranges::sort(imported_function_entry_addresses);

        const auto imported_external = [](const core::Symbol& symbol) {
            return symbol.kind == core::SymbolKind::external && symbol.source == core::SymbolSource::import;
        };
        std::ranges::sort(symbols, [&](const core::Symbol& left, const core::Symbol& right) {
            if (left.address != right.address)
                return left.address < right.address;
            if (imported_external(left) != imported_external(right))
                return imported_external(left);
            if (left.data_type.has_value() != right.data_type.has_value())
                return left.data_type.has_value();
            if ((left.kind == core::SymbolKind::data) != (right.kind == core::SymbolKind::data))
                return left.kind == core::SymbolKind::data;
            if (left.primary != right.primary)
                return left.primary;
            if (left.source_priority != right.source_priority)
                return left.source_priority > right.source_priority;
            return left.id.value() < right.id.value();
        });
        struct AddressInterval final {
            std::uint64_t start{};
            std::uint64_t end{};
        };
        std::vector<AddressInterval> instruction_coverage;
        instruction_coverage.reserve(instructions.size());
        for (const auto& record : instructions) {
            const auto& instruction = record.instruction;
            const auto length = std::max<std::uint64_t>(instruction.length, 1U);
            const auto last = instruction.key.address.offset >
                                      std::numeric_limits<std::uint64_t>::max() - (length - 1U)
                                  ? std::numeric_limits<std::uint64_t>::max()
                                  : instruction.key.address.offset + length - 1U;
            instruction_coverage.push_back(AddressInterval{instruction.key.address.offset, last});
        }
        std::ranges::sort(instruction_coverage, [](const auto& left, const auto& right) {
            return std::tie(left.start, left.end) < std::tie(right.start, right.end);
        });
        std::vector<AddressInterval> merged_instruction_coverage;
        merged_instruction_coverage.reserve(instruction_coverage.size());
        for (const auto& interval : instruction_coverage) {
            if (!merged_instruction_coverage.empty() &&
                (interval.start <= merged_instruction_coverage.back().end ||
                 (merged_instruction_coverage.back().end != std::numeric_limits<std::uint64_t>::max() &&
                  interval.start == merged_instruction_coverage.back().end + 1U)))
                merged_instruction_coverage.back().end = std::max(merged_instruction_coverage.back().end, interval.end);
            else
                merged_instruction_coverage.push_back(interval);
        }
        const auto instruction_covers = [&](const core::Address& address) {
            const auto found = std::upper_bound(
                merged_instruction_coverage.begin(), merged_instruction_coverage.end(), address.offset,
                [](std::uint64_t selected, const AddressInterval& interval) { return selected < interval.start; });
            return found != merged_instruction_coverage.begin() &&
                   std::prev(found)->start <= address.offset && address.offset <= std::prev(found)->end;
        };
        for (std::size_t index{}; index < symbols.size();) {
            auto end = index + 1U;
            while (end < symbols.size() && symbols[end].address == symbols[index].address)
                ++end;
            const auto& symbol = symbols[index];
            if (symbol.address && !instruction_covers(*symbol.address)) {
                const bool function_entry =
                    std::ranges::binary_search(function_entry_addresses, *symbol.address);
                const bool imported_function_entry =
                    std::ranges::binary_search(imported_function_entry_addresses, *symbol.address);
                const bool has_imported_external = std::ranges::any_of(
                    symbols.begin() + static_cast<std::ptrdiff_t>(index),
                    symbols.begin() + static_cast<std::ptrdiff_t>(end), imported_external);
                if (!function_entry || has_imported_external || imported_function_entry)
                    rows.push_back(Row{Kind::data_symbol, *symbol.address, 1U, symbol});
            }
            index = end;
        }
        for (const auto& region : regions)
            if (region.range.start.offset >= scope_start && region.range.start.offset <= scope_end)
                rows.push_back(Row{Kind::segment_header, region.range.start, 0U, region});

        const auto append_unknown = [&](std::uint64_t start, std::uint64_t end) -> core::Result<void> {
            if (start > end)
                return {};
            if (rows.size() >= maximum_scope_semantic_rows)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "One Listing scope exceeds the bounded semantic row working set"));
            // Keep gaps as one interval regardless of UI mode. The exact expanded byte count remains in SQLite's
            // rank table; listing_view_page emits only the requested subset of bytes from these intervals.
            rows.push_back(Row{Kind::unknown_bytes,
                               core::Address{core::AddressSpaceId{std::string{address_space}}, start},
                               end - start + 1U, std::monostate{}});
            return {};
        };
        for (const auto& region : regions) {
            const auto region_start = std::max(region.range.start.offset, scope_start);
            const auto region_end = std::min(region.range.end.offset, scope_end);
            if (region_start > region_end)
                continue;
            std::vector<AddressInterval> coverage;
            coverage.reserve(instructions.size() + symbols.size());
            if (region.permissions.executable) {
                for (const auto& interval : merged_instruction_coverage)
                    if (interval.end >= region_start && interval.start <= region_end)
                        coverage.push_back(AddressInterval{std::max(interval.start, region_start),
                                                            std::min(interval.end, region_end)});
            }
            for (const auto& symbol : symbols)
                if (symbol.address && symbol.address->offset >= region_start && symbol.address->offset <= region_end)
                    coverage.push_back(AddressInterval{symbol.address->offset, symbol.address->offset});
            std::ranges::sort(coverage, [](const auto& left, const auto& right) {
                return std::tie(left.start, left.end) < std::tie(right.start, right.end);
            });
            auto cursor = region_start;
            bool covered_to_end{};
            for (const auto& interval : coverage) {
                if (interval.end < cursor)
                    continue;
                if (interval.start > cursor) {
                    if (const auto added = append_unknown(cursor, interval.start - 1U); !added)
                        return std::unexpected(added.error());
                }
                if (interval.end == std::numeric_limits<std::uint64_t>::max()) {
                    covered_to_end = true;
                    break;
                }
                cursor = std::max(cursor, interval.end + 1U);
                if (cursor > region_end) {
                    covered_to_end = true;
                    break;
                }
            }
            if (!covered_to_end && cursor <= region_end)
                if (const auto added = append_unknown(cursor, region_end); !added)
                    return std::unexpected(added.error());
        }

        const auto row_priority = [](Kind kind) {
            switch (kind) {
                case Kind::segment_header: return 0;
                case Kind::function_header: return 1;
                case Kind::instruction: return 2;
                case Kind::data_symbol: return 3;
                case Kind::unknown_bytes: return 4;
            }
            return 5;
        };
        std::ranges::stable_sort(rows, [&](const Row& left, const Row& right) {
            if (left.address != right.address)
                return left.address < right.address;
            return row_priority(left.kind) < row_priority(right.kind);
        });
        for (auto first = rows.begin(); first != rows.end();) {
            auto last = first + 1;
            while (last != rows.end() && last->address == first->address)
                ++last;
            if (std::ranges::count_if(first, last, [](const Row& row) { return row.kind == Kind::instruction; }) > 1U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "The active Listing contains more than one instruction at the same address"));
            first = last;
        }
        std::uint64_t expanded_row_count{};
        std::size_t unknown_run_count{};
        for (const auto& row : rows) {
            if (row.kind == Kind::unknown_bytes) {
                ++unknown_run_count;
                if (row.byte_length > std::numeric_limits<std::uint64_t>::max() - expanded_row_count)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Expanded Listing scope row count overflows uint64"));
                expanded_row_count += row.byte_length;
            } else {
                ++expanded_row_count;
            }
        }
        span.attribute("recode.listing.scope.semantic_row_count", static_cast<std::int64_t>(rows.size()));
        span.attribute("recode.listing.scope.expanded_row_count", static_cast<std::int64_t>(expanded_row_count));
        span.attribute("recode.listing.scope.unknown_run_count", static_cast<std::int64_t>(unknown_run_count));
        span.result("compressed_unknown_byte_runs");
        return rows;
    }

    /// Reuses a bounded immutable scope across RPC snapshots and charges its lifetime to the shared cache ledger.
    [[nodiscard]] core::Result<std::shared_ptr<const std::vector<core::contracts::ListingViewRow>>>
    listing_view_scope_rows(std::string_view address_space, std::uint64_t scope_start,
                            std::stop_token cancellation,
                            core::contracts::QueryAccessPattern access =
                                core::contracts::QueryAccessPattern::interactive,
                            const std::vector<core::MemoryRegion>* known_regions = nullptr) const {
        using Row = core::contracts::ListingViewRow;
        telemetry::Span span{"projection.listing.view_scope_cache", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "projection"};
        span.attribute("recode.listing.scope.address_space", std::string{address_space});
        span.attribute("recode.listing.scope.start", static_cast<std::int64_t>(scope_start));
        if (cancellation.stop_requested()) {
            const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                                                 "Listing scope rows were cancelled before lookup");
            span.fail(error, "cancelled");
            return std::unexpected(error);
        }

        std::uint64_t snapshot_revision{};
        {
            std::shared_lock lock(mutex_);
            snapshot_revision = revision_.value;
        }
        const bool cacheable = access == core::contracts::QueryAccessPattern::interactive && known_regions == nullptr;
        const ListingViewRowsCache::Key key{snapshot_revision, std::string{address_space}, scope_start};
        if (cacheable) {
            if (const auto cached = listing_view_rows_cache_->find(key, true)) {
                span.attribute("recode.listing.scope.cache_hit", true);
                span.attribute("recode.listing.scope.semantic_row_count", static_cast<std::int64_t>(cached->rows.size()));
                span.result("cached_scope_rows");
                return std::shared_ptr<const std::vector<Row>>{cached, std::addressof(cached->rows)};
            }
        }
        span.attribute("recode.listing.scope.cache_hit", false);
        auto rows = build_listing_view_scope_rows(address_space, scope_start, cancellation, access, known_regions);
        if (!rows) {
            span.fail(rows.error(), "scope_materialization_failed");
            return std::unexpected(rows.error());
        }
        span.attribute("recode.listing.scope.semantic_row_count", static_cast<std::int64_t>(rows->size()));
        if (cacheable) {
            auto [cached, admitted] = listing_view_rows_cache_->insert(key, std::move(*rows));
            span.attribute("recode.listing.scope.cache_admitted", admitted);
            span.attribute("recode.listing.scope.cache_estimated_bytes",
                           static_cast<std::int64_t>(cached->charged_bytes));
            span.result(admitted ? "scope_rows_cached" : "scope_rows_transient");
            return std::shared_ptr<const std::vector<Row>>{cached, std::addressof(cached->rows)};
        }
        auto transient = std::make_shared<const std::vector<Row>>(std::move(*rows));
        span.result("scope_rows_transient");
        return transient;
    }

    /// Resolves the local position of an exact, containing, or compact unknown-byte row in one ordered scope.
    [[nodiscard]] static std::optional<std::size_t> listing_view_local_position(
        const std::vector<core::contracts::ListingViewRow>& rows, const core::Address& address) {
        using Kind = core::contracts::ListingViewRowKind;
        std::optional<std::size_t> standalone_position;
        const auto first = std::ranges::lower_bound(rows, address, std::ranges::less{},
                                                    [](const auto& row) { return row.address; });
        for (auto row = first; row != rows.end() && row->address == address; ++row) {
            const auto index = static_cast<std::size_t>(row - rows.begin());
            if (row->kind == Kind::segment_header || row->kind == Kind::function_header) {
                if (!standalone_position)
                    standalone_position = index;
            } else if (row->kind == Kind::instruction) {
                const auto length = std::max<std::uint64_t>(row->byte_length, 1U);
                if (address.offset >= row->address.offset && address.offset - row->address.offset < length)
                    return index;
            } else if (row->kind == Kind::data_symbol) {
                return index;
            } else if (row->kind == Kind::unknown_bytes && row->byte_length != 0U) {
                if (address.offset >= row->address.offset &&
                    address.offset - row->address.offset < row->byte_length)
                    return index;
            }
        }
        if (standalone_position)
            return standalone_position;
        const auto first_after = std::ranges::upper_bound(rows, address, std::ranges::less{},
                                                          [](const auto& row) { return row.address; });
        for (auto row = first_after; row != rows.begin();) {
            --row;
            if (row->kind == Kind::unknown_bytes && row->byte_length != 0U &&
                row->address.space == address.space && address.offset >= row->address.offset &&
                address.offset - row->address.offset < row->byte_length)
                return static_cast<std::size_t>(row - rows.begin());
            if (row->kind == Kind::instruction && row->address.space == address.space) {
                const auto start = row->address.offset;
                const auto length = std::max<std::uint64_t>(row->byte_length, 1U);
                if (address.offset >= start && address.offset - start < length)
                    return static_cast<std::size_t>(row - rows.begin());
                if (row->address.space == address.space && row->address.offset < address.offset)
                    break;
            }
            if (row == rows.begin())
                break;
        }
        return std::nullopt;
    }

    /// Converts a compact local row prefix to expanded-byte mode without materializing every unknown byte.
    [[nodiscard]] static std::size_t listing_view_expanded_prefix(
        const std::vector<core::contracts::ListingViewRow>& compact_rows, std::size_t compact_prefix,
        bool expand_unknown_bytes) {
        if (!expand_unknown_bytes)
            return compact_prefix;
        auto expanded = compact_prefix;
        for (std::size_t index{}; index < compact_prefix; ++index) {
            const auto& row = compact_rows[index];
            if (row.kind == core::contracts::ListingViewRowKind::unknown_bytes && row.byte_length > 1U)
                expanded += static_cast<std::size_t>(row.byte_length - 1U);
        }
        return expanded;
    }

    /// Maps a selected compact row to the matching absolute local row in expanded-byte mode.
    [[nodiscard]] static std::size_t listing_view_expanded_position(
        const std::vector<core::contracts::ListingViewRow>& compact_rows, std::size_t compact_position,
        const core::Address& address, bool expand_unknown_bytes) {
        auto expanded = listing_view_expanded_prefix(compact_rows, compact_position, expand_unknown_bytes);
        if (expand_unknown_bytes && compact_position < compact_rows.size()) {
            const auto& row = compact_rows[compact_position];
            if (row.kind == core::contracts::ListingViewRowKind::unknown_bytes && address.space == row.address.space &&
                address.offset >= row.address.offset && address.offset - row.address.offset < row.byte_length)
                expanded += static_cast<std::size_t>(address.offset - row.address.offset);
        }
        return expanded;
    }

    /// Returns the address of a compact row after accounting for byte expansion when the selected row is a gap.
    [[nodiscard]] static core::Address listing_view_expanded_row_address(
        const std::vector<core::contracts::ListingViewRow>& compact_rows, std::size_t compact_position,
        const core::Address& address, bool expand_unknown_bytes) {
        if (compact_position >= compact_rows.size())
            return address;
        const auto& row = compact_rows[compact_position];
        if (expand_unknown_bytes && row.kind == core::contracts::ListingViewRowKind::unknown_bytes &&
            address.space == row.address.space && address.offset >= row.address.offset &&
            address.offset - row.address.offset < row.byte_length)
            return address;
        return row.address;
    }

    /// Copies one complete address bucket through bounded pages so callers do not retain a project-wide index.
    /// @param address Exact source or target address whose rows are requested.
    /// @param source True to query the source index; false to query the target index.
    /// @return All rows in deterministic event order, or the first SQLite or row-decoding error.
    [[nodiscard]] core::Result<std::vector<core::Reference>> read_all_references(const core::Address& address,
                                                                                 bool source) const {
        const auto query = reference_query_handle();
        if (!query)
            return std::unexpected(query.error());
        constexpr std::size_t page_size{256U};
        std::vector<core::Reference> references;
        std::size_t offset{};
        std::optional<std::size_t> expected_total;
        while (!expected_total || offset < *expected_total) {
            auto page = source ? (*query)->page_from(address, offset, page_size)
                               : (*query)->page_to(address, offset, page_size);
            if (!page)
                return std::unexpected(page.error());
            if (expected_total && page->total_count != *expected_total)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Reference bucket changed while a complete result was being paged"));
            expected_total = page->total_count;
            references.insert(references.end(), std::make_move_iterator(page->references.begin()),
                              std::make_move_iterator(page->references.end()));
            offset += page->references.size();
            if (page->references.empty() || offset >= *expected_total)
                break;
        }
        return references;
    }

    /// Copies a bounded page from an identity-ordered map without materializing unrelated rows.
    /// @tparam Map Ordered project-model row map whose key order is the canonical stable order.
    /// @param rows Complete immutable map owned by the pinned projection.
    /// @param offset Zero-based first row to copy.
    /// @param limit Maximum number of rows copied into the result.
    /// @return At most `limit` row copies beginning at `offset`.
    template <typename Map>
    [[nodiscard]] static std::vector<typename Map::mapped_type>
    copy_stable_map_page(const Map& rows, std::size_t offset, std::size_t limit) {
        std::vector<typename Map::mapped_type> result;
        const auto count = std::min(limit, rows.size() - offset);
        result.reserve(count);
        auto current = rows.begin();
        std::ranges::advance(current, static_cast<std::ptrdiff_t>(offset));
        for (std::size_t index = 0U; index < count; ++index, ++current)
            result.push_back(current->second);
        return result;
    }

    /// Copies one bounded page by value from maps that retain shared immutable type descriptors.
    /// @param rows Canonical descriptor map whose shared owners remain valid for the duration of the copy.
    /// @param offset Zero-based first descriptor to copy.
    /// @param limit Maximum number of descriptors copied into the result.
    /// @return At most `limit` owned descriptors beginning at `offset`.
    [[nodiscard]] static std::vector<core::DataTypeDescriptor>
    copy_type_map_page(
        const std::map<std::string, std::shared_ptr<const core::DataTypeDescriptor>>& rows,
        std::size_t offset, std::size_t limit) {
        std::vector<core::DataTypeDescriptor> result;
        const auto count = std::min(limit, rows.size() - offset);
        result.reserve(count);
        auto current = rows.begin();
        std::ranges::advance(current, static_cast<std::ptrdiff_t>(offset));
        for (std::size_t index = 0U; index < count; ++index, ++current)
            result.push_back(*current->second);
        return result;
    }

    /// Materializes a project-model collection by consuming bounded canonical pages.
    /// @tparam Row Owned row family returned by the enumeration.
    /// @param kind Collection family exposed by the project-query contract.
    /// @param operation Stable operation name used when logging a failed read.
    /// @return Every row in provider order, or an empty vector after a page or integrity failure.
    template <typename Row>
    [[nodiscard]] std::vector<Row> read_all_enumeration_rows(core::contracts::ProjectModelEnumerationKind kind,
                                                             std::string_view operation) const {
        const auto snapshot = pinned_snapshot();
        if (!snapshot) {
            log_entity_query_failure(operation, core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Unable to pin the requested project-model collection"));
            return {};
        }
        std::vector<Row> result;
        std::size_t offset{};
        std::optional<std::size_t> expected_total;
        while (!expected_total || offset < *expected_total) {
            auto page = snapshot->project_model_enumeration_page(
                {kind}, offset, core::contracts::maximum_project_model_enumeration_page_size);
            if (!page) {
                log_entity_query_failure(operation, page.error());
                return {};
            }
            if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                    *page, kind, offset, core::contracts::maximum_project_model_enumeration_page_size, expected_total);
                !valid) {
                log_entity_query_failure(operation, valid.error());
                return {};
            }
            const auto* rows = std::get_if<std::vector<Row>>(&page->rows);
            if (rows == nullptr) {
                log_entity_query_failure(operation, core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Project-model provider returned the wrong row family"));
                return {};
            }
            expected_total = page->total_count;
            result.insert(result.end(), std::make_move_iterator(rows->begin()), std::make_move_iterator(rows->end()));
            offset += rows->size();
        }
        return result;
    }

    /// Replays one authoritative full-state event through the canonical reducer and returns its single typed row.
    /// @tparam Row Typed project-model record reconstructed from the event.
    /// @tparam Reader Legacy selector retained at call sites while consumers move to direct typed decoding.
    /// @param event Verified event selected by the revision-pinned SQLite index.
    /// @param reader Collection selector that preserves the software-model reducer's decoding rules.
    /// @return Exactly one decoded row, or the reducer/integrity error when the event is invalid.
    template <typename Row, typename Reader>
    [[nodiscard]] static core::Result<Row> decode_entity_row(const core::events::EventEnvelope& event,
                                                             Reader&& reader) {
        static_cast<void>(reader);
        SoftwareModelProjection decoded{event.project};
        core::Result<void> applied;
        {
            // Page hydration already has an aggregate provider span; bypass the public instrumented batch entry point
            // so a large page does not create one projection span per selected row.
            std::scoped_lock lock{decoded.mutex_};
            try {
                applied = decoded.apply_locked(event);
            } catch (const std::exception&) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Projection reducer threw while applying a committed event",
                    "Inspect the committed event and retry projection replay; the prior query revision was restored."));
            } catch (...) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Projection reducer raised an unknown exception while applying a committed event",
                    "Inspect the committed event and retry projection replay; the prior query revision was restored."));
            }
        }
        if (!applied)
            return std::unexpected(applied.error());
        // A committed entity event contains one canonical row. Calling the public collection getters here would
        // route through read_all_enumeration_rows(), pin a new projection snapshot, and emit one snapshot per row.
        // Decode directly from the detached reducer state instead; this keeps bounded SQL pages from turning into
        // thousands of nested snapshots while preserving the same reducer semantics.
        const auto context = decoded.query_context();
        std::vector<Row> rows;
        if constexpr (std::same_as<Row, core::Instruction>)
            rows = model_query::SoftwareModelQuery::instructions(context);
        else if constexpr (std::same_as<Row, core::FunctionSnapshot>)
            rows = model_query::SoftwareModelQuery::functions(context);
        else if constexpr (std::same_as<Row, core::DataObject>)
            rows = model_query::SoftwareModelQuery::data_objects(context);
        else if constexpr (std::same_as<Row, core::Symbol>)
            rows = model_query::SoftwareModelQuery::symbols(context);
        else if constexpr (std::same_as<Row, core::MemoryRegion>)
            rows = model_query::SoftwareModelQuery::memory_regions(context);
        else if constexpr (std::same_as<Row, core::DataTypeDescriptor>)
            rows = model_query::SoftwareModelQuery::data_types(context);
        else
            static_assert(!sizeof(Row), "Unsupported project-model entity row type");
        if (rows.size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Current-entity event did not decode to exactly one project-model row"));
        return std::move(rows.front());
    }

    /// Hydrates current display paths for one bounded set of entity snapshots using indexed namespace-ID lookups.
    ///
    /// The query cost is proportional to the selected rows, in chunks of 400 IDs; it never scans namespace or entity
    /// catalogs. Detached in-memory projections may omit the SQLite namespace catalog and retain their stored names.
    template <typename Row, std::size_t Extent>
    [[nodiscard]] core::Result<void> hydrate_namespace_names(std::span<Row, Extent> rows) const {
        std::vector<core::NamespaceId> identities;
        identities.reserve(rows.size());
        std::unordered_set<std::string> seen;
        seen.reserve(rows.size());
        for (const auto& row : rows)
            if (!row.namespace_id.empty() && seen.insert(row.namespace_id.value()).second)
                identities.push_back(row.namespace_id);
        if (identities.empty())
            return {};

        std::unordered_map<std::string, std::string> current_path_by_id;
        constexpr std::size_t batch_size{400U};
        for (std::size_t offset{}; offset < identities.size(); offset += batch_size) {
            const auto count = std::min(batch_size, identities.size() - offset);
            const auto mappings = namespace_paths_by_identity_checked(
                std::span<const core::NamespaceId>{identities}.subspan(offset, count));
            if (!mappings) {
                if (pinned_entity_query_ || uses_durable_read_head())
                    return std::unexpected(mappings.error());
                return {};
            }
            for (const auto& mapping : *mappings)
                current_path_by_id.insert_or_assign(mapping.namespace_id.value(), mapping.current_path);
        }
        for (auto& row : rows)
            if (const auto current = current_path_by_id.find(row.namespace_id.value());
                current != current_path_by_id.end())
                row.namespace_name = current->second;
        return {};
    }

    /// Decodes just one current function row without invoking the whole-function enumeration compatibility API.
    /// @param event Verified function-state event selected by a pinned entity index.
    /// @return The current function snapshot, or a reducer/event-integrity diagnostic.
    [[nodiscard]] core::Result<core::FunctionSnapshot>
    decode_function_entity_row(const core::events::EventEnvelope& event, bool hydrate_namespace = true) const {
        auto decoded = decode_entity_row<core::FunctionSnapshot>(event, [&event](const auto& model) {
            std::vector<core::FunctionSnapshot> rows;
            if (const auto function = model_query::SoftwareModelQuery::function_by_identity(
                    model.query_context(), event.aggregate_id);
                function)
                rows.push_back(*function);
            return rows;
        });
        if (!decoded || !hydrate_namespace)
            return decoded;
        std::array<core::FunctionSnapshot, 1U> selected{std::move(*decoded)};
        if (const auto hydrated = hydrate_namespace_names(std::span{selected}); !hydrated)
            return std::unexpected(hydrated.error());
        return std::move(selected.front());
    }

    /// Copies reducer rows only for a detached query that has no event-backed entity reader.
    /// @param snapshot Snapshot whose revision already matches the caller's shared lock.
    /// @pre The source projection's `mutex_` is held in shared mode and its revision equals `snapshot.revision_`.
    void copy_model_rows_into(SoftwareModelProjection& snapshot) const {
        snapshot.instructions_ = instructions_;
        snapshot.instruction_sequences_ = instruction_sequences_;
        snapshot.listing_chunk_scopes_ = listing_chunk_scopes_;
        snapshot.functions_ = functions_;
        snapshot.data_objects_ = data_objects_;
        snapshot.regions_ = regions_;
        snapshot.symbols_ = symbols_;
        // Snapshot copies share immutable nested type graphs instead of duplicating every field and parameter vector.
        snapshot.types_ = types_;
        snapshot.generated_source_files_ = generated_source_files_;
        snapshot.last_modified_at_ = last_modified_at_;
    }

    /// Creates a borrowed read view for non-reference project rows protected by the projection lock.
    [[nodiscard]] model_query::QueryContext query_context() const {
        return {mutex_, revision_, last_modified_at_, instructions_, functions_, data_objects_, regions_, symbols_, types_,
                generated_source_files_};
    }

    /// Reports whether the live query head intentionally keeps canonical rows only in SQLite.
    [[nodiscard]] bool uses_durable_read_head() const {
        std::shared_lock lock{mutex_};
        return durable_checkpoint_only_;
    }

    /// Applies one publisher's replacement or invalidation as the sole instruction source for its address scope.
    /// @param event Committed version-one listing publication or invalidation.
    /// @param journal Batch rollback journal, or null while rebuilding a private projection.
    /// @return Success after the exact scope transition, or a validation/object diagnostic.
    [[nodiscard]] core::Result<void> apply_listing_chunk_locked(const core::events::EventEnvelope& event,
                                                                ChangeJournal* journal) {
        auto metadata = listing::decode_listing_chunk_event(event);
        if (!metadata)
            return std::unexpected(metadata.error());
        const auto address_space = core::AddressSpaceId{metadata->owner.address_space};
        // Replace direct point rows from this same producer so its chunk publication is the only stream for the scope.
        const auto erase_producer_instruction_rows = [&] {
            const auto first = instructions_.lower_bound(core::Address{address_space, metadata->scope_start});
            for (auto current = first; current != instructions_.end() && current->first.space == address_space &&
                                       current->first.offset <= metadata->scope_end_inclusive;) {
                const auto address = current->first;
                const bool owned_by_producer = current->second.provenance == metadata->owner.producer_id;
                ++current;
                if (owned_by_producer) {
                    erase_row(instructions_, address, journal);
                    erase_row(instruction_sequences_, address, journal);
                }
            }
        };
        // A producer replacement retires every candidate claim for the same logical module scope.
        const auto erase_scope_ownership = [&] {
            for (auto current = listing_chunk_scopes_.begin(); current != listing_chunk_scopes_.end();) {
                const bool same_producer_scope = current->first.address_space == metadata->owner.address_space &&
                                                 current->first.module_id == metadata->owner.module_id &&
                                                 current->first.producer_id == metadata->owner.producer_id &&
                                                 current->second.contains(metadata->scope_start);
                if (!same_producer_scope) {
                    ++current;
                    continue;
                }
                const auto owner = current->first;
                if (current->second.size() == 1U) {
                    ++current;
                    erase_row(listing_chunk_scopes_, owner, journal);
                } else {
                    erase_member(current->second, metadata->scope_start, journal);
                    ++current;
                }
            }
        };

        if (event.event_type == "ListingChunkUnpublished") {
            erase_producer_instruction_rows();
            erase_scope_ownership();
            return {};
        }

        std::vector<core::Instruction> instructions;
        if (!reference_store_) {
            if (!object_store_)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Project replay cannot resolve an instruction chunk without its object store"));
            auto chunk = listing::load_instruction_chunk(*object_store_, event);
            if (!chunk)
                return std::unexpected(chunk.error());
            instructions.reserve(chunk->records().size());
            for (const auto& record : chunk->records()) {
                auto payload = listing::listing_snapshot_payload(record);
                if (!payload)
                    return std::unexpected(payload.error());
                auto instruction = listing::decode_listing_snapshot(*payload, record.provenance);
                if (!instruction)
                    return std::unexpected(instruction.error());
                if (instruction->key.address.space.name() != metadata->owner.address_space ||
                    instruction->key.address.offset != record.address_offset || instruction->length != record.length)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Instruction chunk snapshot disagrees with its candidate boundary record"));
                instructions.push_back(std::move(*instruction));
            }
        }
        erase_producer_instruction_rows();
        erase_scope_ownership();
        // SQLite has already loaded and validated this immutable chunk in the same durable event transaction.
        // Persistent projects query it on demand, so repeating that full record walk here only duplicates the work;
        // detached reducers still decode into their bounded local view below.
        if (!reference_store_) {
            // Detached reducers have no durable query provider and keep the local view needed by isolated callers.
            for (auto& instruction : instructions) {
                const auto address = instruction.key.address;
                replace_row(instructions_, address, std::move(instruction), journal);
                replace_row(instruction_sequences_, address, event.global_sequence, journal);
            }
        }
        auto owner_scopes = listing_chunk_scopes_.find(metadata->owner);
        if (owner_scopes == listing_chunk_scopes_.end()) {
            replace_row(listing_chunk_scopes_, metadata->owner, std::set<std::uint64_t>{}, journal);
            owner_scopes = listing_chunk_scopes_.find(metadata->owner);
        }
        insert_member(owner_scopes->second, metadata->scope_start, journal);
        return {};
    }

    /// Applies one event while the projection mutex is held.
    /// @param event Committed event envelope to encode, apply, or inspect.
    /// @param journal Batch rollback journal, or null when rebuilding an unpublished projection from history.
    /// @return Success after the event transition, or the first project, sequence, or payload diagnostic.
    [[nodiscard]] core::Result<void> apply_locked(const core::events::EventEnvelope& event,
                                                  ChangeJournal* journal = nullptr) {
        if (event.project != project_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Projection received an event for another project"));
        // Validate before sequence shortcuts so a stale checkpoint cannot silently hide an unsupported event family.
        if (const auto active_schema = core::events::validate_active_event_schema(event.event_type, event.schema_version);
            !active_schema)
            return std::unexpected(active_schema.error());
        if (event.global_sequence < revision_.value)
            return {};
        if (event.global_sequence == revision_.value) {
            if (last_event_id_ && *last_event_id_ == event.event_id)
                return {};
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Projection event identity conflicts at the current sequence"));
        }
        if (event.event_type == "ListingChunkPublished" || event.event_type == "ListingChunkUnpublished") {
            if (const auto applied = apply_listing_chunk_locked(event, journal); !applied)
                return std::unexpected(applied.error());
            replace_row(last_modified_at_, event.aggregate_id, event.created_at, journal);
            revision_ = core::Revision{event.global_sequence};
            last_event_id_ = event.event_id;
            return {};
        }
        if (event.event_type == core::events::analyzer_reference_set_part_event_type) {
            if (event.source_service != "legacy_analysis" || event.aggregate_kind != "analyzer_reference_set")
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Analyzer reference-set event has an unexpected producer or aggregate family"));
            const auto part = core::events::decode_analyzer_reference_set_part(
                event.event_type, event.schema_version, event.payload);
            if (!part)
                return std::unexpected(part.error());
            // SQLite owns queryable reference rows. Keep the in-memory model projection bounded to the publication
            // envelope and skip decoding the same multi-megabyte row payload into a generic string-keyed map.
            replace_row(last_modified_at_, event.aggregate_id, event.created_at, journal);
            revision_ = core::Revision{event.global_sequence};
            last_event_id_ = event.event_id;
            return {};
        }
        const auto fields = core::events::decode_fields(event.payload);
        const auto require = [&](std::string_view name) -> core::Result<std::string> {
            const auto iterator = fields.find(std::string(name));
            if (iterator == fields.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Projection event is missing field " + std::string(name)));
            return iterator->second;
        };
        const auto number = [&](std::string_view name, std::uint64_t fallback = 0) -> core::Result<std::uint64_t> {
            const auto iterator = fields.find(std::string(name));
            if (iterator == fields.end())
                return fallback;
            std::uint64_t value{};
            const auto [end, error] =
                std::from_chars(iterator->second.data(), iterator->second.data() + iterator->second.size(), value);
            if (error != std::errc{} || end != iterator->second.data() + iterator->second.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Projection event contains an invalid numeric field"));
            return value;
        };
        const auto required_number = [&](std::string_view name) -> core::Result<std::uint64_t> {
            if (!fields.contains(std::string{name}))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "Projection event is missing numeric field " + std::string{name}));
            return number(name);
        };
        if (event.event_type == "ProjectMigrationImported") {
            if (event.aggregate_kind != "migration" || event.source_service != "project_migrator" ||
                !core::events::has_supported_project_migration_import_fields_v1(fields))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Project migration event has an invalid producer, aggregate, or snapshot reference"));
        }
        if (event.event_type == "NamespaceCreated") {
            if (event.aggregate_kind != "namespace" ||
                event.schema_version != core::events::namespace_created_event_schema_version ||
                !core::events::has_supported_namespace_created_fields_v1(fields) ||
                event.aggregate_id != fields.at("namespace_id"))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Namespace creation has an invalid aggregate or payload"));
            // The revision-pinned SQLite catalog owns namespace identity and path rows; this reducer stores no catalog.
        } else if (event.event_type == "NamespaceRenamed") {
            if (event.aggregate_kind != "namespace" ||
                event.schema_version != core::events::namespace_renamed_event_schema_version ||
                !core::events::has_supported_namespace_renamed_fields_v1(fields) ||
                event.aggregate_id != fields.at("namespace_id"))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Namespace rename has an invalid aggregate or payload"));
            // The revision-pinned SQLite catalog owns current paths; entity snapshots remain keyed by NamespaceId.
        } else if (event.event_type == core::events::analyzer_reference_set_state_changed_event_type ||
            event.event_type == core::events::analyzer_reference_set_part_event_type ||
            event.event_type == core::events::analyzer_reference_set_manifest_event_type) {
            if (event.source_service != "legacy_analysis" || event.aggregate_kind != "analyzer_reference_set")
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Analyzer reference-set event has an unexpected producer or aggregate family"));
            if (event.event_type == core::events::analyzer_reference_set_state_changed_event_type) {
                const auto replacement = core::events::decode_analyzer_reference_set(
                    event.event_type, event.schema_version, event.payload);
                if (!replacement)
                    return std::unexpected(replacement.error());
            } else if (event.event_type == core::events::analyzer_reference_set_part_event_type) {
                const auto part = core::events::decode_analyzer_reference_set_part(
                    event.event_type, event.schema_version, event.payload);
                if (!part)
                    return std::unexpected(part.error());
            } else {
                const auto manifest = core::events::decode_analyzer_reference_set_manifest(
                    event.event_type, event.schema_version, event.payload);
                if (!manifest)
                    return std::unexpected(manifest.error());
            }
            // SQLite owns the active rows; this reducer validates publication envelopes but retains no XREF payloads.
        } else if (event.event_type == "TypeRemoved") {
            auto id = require("id");
            if (!id)
                return std::unexpected(id.error());
            erase_row(types_, *id, journal);
            if (!reference_store_ || !durable_checkpoint_only_)
                for (auto source_file = generated_source_files_.begin(); source_file != generated_source_files_.end();) {
                    const auto current = source_file++;
                    const auto has_type = std::ranges::any_of(current->second.members, [&](const auto& member) {
                        return member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                               member.entity_id == *id;
                    });
                    if (!has_type)
                        continue;
                    // A type tombstone only adjusts matching member rows in the shared file model.
                    auto replacement = current->second;
                    std::erase_if(replacement.members, [&](const auto& member) {
                        return member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                               member.entity_id == *id;
                    });
                    const auto file_id = current->first;
                    replace_row(generated_source_files_, file_id, std::move(replacement), journal);
                }
        } else if (event.event_type == "TypeStateChanged") {
            if (!core::events::has_supported_type_event_schema(event.schema_version, fields))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Type event schema or field set is unsupported"));
            auto id = require("id");
            auto name = require("name");
            auto kind = require("kind");
            auto size = required_number("size");
            auto alignment = required_number("alignment");
            auto field_count = required_number("field_count");
            auto enum_count = required_number("enum_count");
            if (!id || !name || !kind || !size || !alignment || !field_count || !enum_count)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Invalid type state event"));
            const auto parsed_kind = core::events::parse_data_type_kind(*kind);
            if (!parsed_kind)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Type state event contains an unknown kind"));
            core::DataTypeDescriptor type;
            type.id = std::move(*id);
            type.source_name = fields.contains("source_name") ? fields.at("source_name") : *name;
            type.name = core::events::source_data_type_identifier(type.source_name, *parsed_kind);
            type.namespace_name = fields.contains("namespace") ? fields.at("namespace") : "";
            if (const auto namespace_id = fields.find("namespace_id"); namespace_id != fields.end())
                type.namespace_id = core::NamespaceId{namespace_id->second};
            type.kind = *parsed_kind;
            type.size = static_cast<std::uint32_t>(*size);
            type.alignment = static_cast<std::uint32_t>(*alignment);
            type.path = fields.contains("path") ? fields.at("path") : "";
            type.signed_value = fields.contains("signed") && fields.at("signed") == "1";
            type.element_type = fields.contains("element_type") ? fields.at("element_type") : "";
            if (fields.contains("element_count")) {
                const auto element_count = number("element_count");
                if (!element_count)
                    return std::unexpected(element_count.error());
                type.element_count = static_cast<std::uint32_t>(*element_count);
            }
            if (fields.contains("source_archive") && !fields.at("source_archive").empty())
                type.source_archive = fields.at("source_archive");
            if (fields.contains("dynamic_type_id"))
                type.dynamic_type_id = fields.at("dynamic_type_id");
            type.declaration = fields.contains("declaration") ? fields.at("declaration") : "";
            type.comment = fields.contains("comment") ? fields.at("comment") : "";
            if (fields.contains("source_priority")) {
                std::int64_t priority{};
                const auto value = fields.at("source_priority");
                const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), priority);
                if (error != std::errc{} || end != value.data() + value.size())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Type state event contains an invalid source priority"));
                type.source_priority = static_cast<std::int32_t>(priority);
            }
            if (fields.contains("revision")) {
                const auto revision = number("revision");
                if (!revision)
                    return std::unexpected(revision.error());
                type.revision = *revision;
            }
            const auto text = [&](std::string_view key) -> std::string {
                const auto iterator = fields.find(std::string{key});
                return iterator == fields.end() ? std::string{} : iterator->second;
            };
            const auto unsigned_value = [&](std::string_view key) -> core::Result<std::uint32_t> {
                const auto value = text(key);
                if (value.empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Type state event is missing " + std::string{key}));
                std::uint32_t result{};
                const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
                if (error != std::errc{} || end != value.data() + value.size())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Type state event contains an invalid number"));
                return result;
            };
            for (std::uint32_t index = 0; index < *field_count; ++index) {
                const auto prefix = "field." + std::to_string(index) + ".";
                auto offset = unsigned_value(prefix + "offset");
                auto length = unsigned_value(prefix + "length");
                auto bit_offset = unsigned_value(prefix + "bit_offset");
                auto bit_size = unsigned_value(prefix + "bit_size");
                auto ordinal = unsigned_value(prefix + "ordinal");
                if (!offset || !length || !bit_offset || !bit_size || !ordinal)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Type state event contains an invalid field"));
                type.fields.push_back(core::DataTypeField{text(prefix + "id"), text(prefix + "name"),
                                                          text(prefix + "type_id"), *offset, *length, *bit_offset,
                                                          *bit_size, *ordinal, text(prefix + "comment")});
            }
            for (std::uint32_t index = 0; index < *enum_count; ++index) {
                const auto prefix = "enum." + std::to_string(index) + ".";
                const auto value = text(prefix + "value");
                std::int64_t parsed_value{};
                const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed_value);
                auto ordinal = unsigned_value(prefix + "ordinal");
                if (value.empty() || error != std::errc{} || end != value.data() + value.size() || !ordinal)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Type state event contains an invalid enum value"));
                type.enum_values.push_back(core::DataTypeEnumValue{text(prefix + "id"), text(prefix + "name"),
                                                                   parsed_value, *ordinal, text(prefix + "comment")});
            }
            if (fields.contains("has_signature") && fields.at("has_signature") == "1") {
                core::DataTypeFunctionSignature signature;
                signature.return_type = text("signature.return_type");
                signature.calling_convention = text("signature.calling_convention");
                signature.variadic = text("signature.variadic") == "1";
                signature.no_return = text("signature.no_return") == "1";
                signature.inline_hint = text("signature.inline") == "1";
                signature.this_call = text("signature.this_call") == "1";
                signature.return_storage = text("signature.return_storage");
                const auto parameter_count = unsigned_value("signature.parameter_count");
                if (!parameter_count)
                    return std::unexpected(parameter_count.error());
                for (std::uint32_t index = 0; index < *parameter_count; ++index) {
                    const auto prefix = "signature.parameter." + std::to_string(index) + ".";
                    auto ordinal = unsigned_value(prefix + "ordinal");
                    if (!ordinal)
                        return std::unexpected(ordinal.error());
                    signature.parameters.push_back(
                        core::DataTypeParameter{text(prefix + "id"), text(prefix + "name"), text(prefix + "type_id"),
                                                *ordinal, text(prefix + "storage"), text(prefix + "comment")});
                }
                type.function_signature = std::move(signature);
            }
            const auto type_id = type.id;
            auto immutable_type = std::make_shared<const core::DataTypeDescriptor>(std::move(type));
            replace_row(types_, type_id, std::move(immutable_type), journal);
        } else if (event.event_type == "GeneratedSourceFileStateChanged") {
            if (event.aggregate_kind != "generated_source_file" ||
                event.schema_version != core::events::generated_source_file_event_schema_version)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source file event identity or schema is invalid"));
            auto file = core::events::decode_generated_source_file_fields(fields);
            if (!file || file->id != event.aggregate_id)
                return std::unexpected(file ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                 "Generated-source file event identity is inconsistent")
                                            : file.error());
            if (fields.at("membership_snapshot") == "0") {
                if (const auto current = generated_source_files_.find(file->id);
                    current != generated_source_files_.end())
                    file->members = current->second.members;
            }
            if (!reference_store_) {
                // Preserve the key before moving the decoded record; argument evaluation could otherwise observe its
                // moved-from ID and place the row under an empty identity.
                const auto file_id = file->id;
                replace_row(generated_source_files_, file_id, std::move(*file), journal);
            }
        } else if (event.event_type == "GeneratedSourceFileRemoved") {
            auto id = require("id");
            if (!id || event.aggregate_kind != "generated_source_file" ||
                event.schema_version != core::events::event_schema_versions::generated_source_file_removed ||
                fields.size() != 1U || *id != event.aggregate_id)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source removal identity or payload is invalid"));
            if (!reference_store_)
                erase_row(generated_source_files_, *id, journal);
        } else if (event.event_type == "GeneratedSourceMemberStateChanged" ||
                   event.event_type == "GeneratedSourceMemberRemoved") {
            const bool state_changed = event.event_type == "GeneratedSourceMemberStateChanged";
            const auto expected_schema = state_changed
                                             ? core::events::event_schema_versions::generated_source_member_state_changed
                                             : core::events::event_schema_versions::generated_source_member_removed;
            if (event.aggregate_kind != "generated_source_member" || event.schema_version != expected_schema ||
                !(state_changed ? core::events::has_supported_generated_source_member_state_fields_v1(fields)
                                : core::events::has_supported_generated_source_member_removed_fields_v1(fields)) ||
                fields.at("file_id") != event.aggregate_id)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source member event identity or payload is invalid"));
            if (!reference_store_) {
                const auto file = generated_source_files_.find(fields.at("file_id"));
                if (file == generated_source_files_.end())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        std::format("Generated-source member references missing file '{}' at event {} ({}).",
                                    fields.at("file_id"), event.global_sequence, event.event_type)));
                const auto kind = core::generated_source_entity_kind_from_name(fields.at("entity_kind"));
                const auto role = core::generated_source_entity_role_from_name(fields.at("role"));
                if (!kind || !role)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Generated-source member has an invalid kind or role"));
                const core::GeneratedSourceFileMember member{*kind, fields.at("entity_id"), *role};
                auto replacement = file->second;
                const auto current = std::ranges::find(replacement.members, member);
                std::size_t ordinal{};
                if (state_changed) {
                    auto parsed_ordinal = required_number("ordinal");
                    if (!parsed_ordinal || *parsed_ordinal > replacement.members.size())
                        return std::unexpected(parsed_ordinal ? core::Error::make(
                            core::DiagnosticCode::event_corrupt, "Generated-source member ordinal is out of range")
                                                              : parsed_ordinal.error());
                    ordinal = static_cast<std::size_t>(*parsed_ordinal);
                }
                if (current != replacement.members.end())
                    replacement.members.erase(current);
                if (state_changed)
                    replacement.members.insert(replacement.members.begin() + static_cast<std::ptrdiff_t>(ordinal),
                                               member);
                const auto file_id = replacement.id;
                replace_row(generated_source_files_, file_id, std::move(replacement), journal);
            }
        } else if (event.event_type == "DataObjectStateChanged") {
            if (event.schema_version != core::events::data_object_event_schema_version ||
                !core::events::has_supported_data_object_event_fields_v1(fields))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Typed-data event schema or field set is unsupported"));
            auto id = require("id");
            auto start_space = require("start_space");
            auto start = number("start");
            auto end_space = require("end_space");
            auto end = number("end");
            auto type_state = number("type_state");
            auto type = require("type");
            auto display = require("display");
            auto value_state = number("value_state");
            auto value = require("value");
            auto selection = number("selection");
            auto provenance = require("provenance");
            if (!id || !start_space || !start || !end_space || !end || !type_state || !type || !display ||
                !value_state || !value || !selection || !provenance || *start > *end || *start_space != *end_space ||
                *type_state > std::to_underlying(core::FactState::present) ||
                *value_state > std::to_underlying(core::FactState::present) ||
                *selection > std::to_underlying(core::CandidateSelectionState::selected))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Typed-data event contains an invalid range or state"));
            core::DataObject data;
            data.id = core::EntityId{std::move(*id)};
            data.range = core::AddressRange{core::Address{core::AddressSpaceId{std::move(*start_space)}, *start},
                                            core::Address{core::AddressSpaceId{std::move(*end_space)}, *end}};
            data.type_state = static_cast<core::FactState>(*type_state);
            data.type = core::DataTypeId{std::move(*type)};
            data.display = std::move(*display);
            data.value_state = static_cast<core::FactState>(*value_state);
            data.value = std::move(*value);
            data.read_only = fields.at("read_only") == "1";
            data.aligned = fields.at("aligned") == "1";
            data.string_value = fields.at("string_value") == "1";
            data.selection = static_cast<core::CandidateSelectionState>(*selection);
            data.provenance = std::move(*provenance);
            const auto data_id = data.id;
            replace_row(data_objects_, data_id, std::move(data), journal);
        } else if (event.event_type == "DataObjectRemoved") {
            if (event.schema_version != core::events::data_object_event_schema_version ||
                !core::events::has_supported_data_object_removed_fields_v1(fields))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Typed-data tombstone schema or fields are unsupported"));
            const core::EntityId id{fields.at("id")};
            erase_row(data_objects_, id, journal);
        } else if (event.event_type == "MemoryStateChanged") {
            const bool supported =
                (event.schema_version == 2U && core::events::has_supported_memory_event_fields_v2(fields)) ||
                (event.schema_version == core::events::memory_event_schema_version &&
                 core::events::has_supported_memory_event_fields_v3(fields));
            if (!supported)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Memory event schema or field set is unsupported"));
            auto id = require("id");
            auto space = require("space");
            auto start = number("start");
            auto end = number("end");
            auto name = require("name");
            auto artifact_state = number("artifact_range_state");
            if (!id || !space || !start || !end || !name || *start > *end)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Invalid memory state event"));
            if (!artifact_state || *artifact_state > std::to_underlying(core::FactState::present))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Memory artifact mapping state is invalid"));
            core::MemoryRegion region;
            region.id = core::EntityId{std::move(*id)};
            // Keep both bounds in the event space; region.range.start is still default-constructed here.
            const core::AddressSpaceId address_space{std::move(*space)};
            region.range = core::AddressRange{core::Address{address_space, *start},
                                              core::Address{address_space, *end}};
            region.name = std::move(*name);
            region.permissions.readable = fields.contains("r") && fields.at("r") == "1";
            region.permissions.writable = fields.contains("w") && fields.at("w") == "1";
            region.permissions.executable = fields.contains("x") && fields.at("x") == "1";
            region.initialized = fields.at("initialized") == "1";
            region.headers = fields.at("headers") == "1";
            region.file_backed = fields.at("file_backed") == "1";
            region.artifact_range_state = static_cast<core::FactState>(*artifact_state);
            if (region.artifact_range_state == core::FactState::present) {
                const auto artifact_start = number("artifact_range_start");
                const auto artifact_length = number("artifact_range_length");
                if (!artifact_start || !artifact_length)
                    return std::unexpected(!artifact_start ? artifact_start.error() : artifact_length.error());
                region.artifact_range = std::pair{*artifact_start, *artifact_length};
            }
            region.provenance = fields.at("provenance");
            if (event.schema_version >= 3U) {
                region.content_object_id = fields.at("content_object_id");
                region.content_object_namespace = fields.at("content_object_namespace");
                const auto content_schema = number("content_object_schema_version");
                const auto content_length = number("content_object_byte_length");
                if (!content_schema || !content_length ||
                    *content_schema > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected(!content_schema ? content_schema.error()
                                                           : !content_length ? content_length.error()
                                                                             : core::Error::make(
                                                                                   core::DiagnosticCode::event_corrupt,
                                                                                   "Memory content object schema is invalid"));
                region.content_object_schema_version = static_cast<std::uint32_t>(*content_schema);
                region.content_object_byte_length = *content_length;
            }
            const auto region_id = region.id;
            replace_row(regions_, region_id, std::move(region), journal);
        } else if (event.event_type == "InstructionOverrideChanged") {
            auto operation = require("operation");
            auto override_id = require("override_id");
            if (!operation || !override_id || override_id->empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction override event has no operation identity"));
            core::Address address;
            if (*operation == "revert" || *operation == "restore") {
                auto target_id = require("target_override_id");
                if (!target_id || target_id->empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Instruction history toggle has no target override"));
                const auto target = instruction_override_addresses_.find(*target_id);
                if (target == instruction_override_addresses_.end())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Instruction history toggle names an unknown override"));
                address = target->second;
            } else {
                auto space = require("space");
                auto offset = number("address");
                if (!space || !offset || space->empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Instruction override address is malformed"));
                address = core::Address{core::AddressSpaceId{std::move(*space)}, *offset};
                replace_row(instruction_override_addresses_, *override_id, address, journal);
            }

            // Boundary edits can change overlaps immediately before or after the edited start, so invalidate only
            // function snapshots whose body or instruction membership touches this bounded neighborhood.
            constexpr std::uint64_t maximum_boundary_lookaround{16U};
            const auto invalidation_start = address.offset > maximum_boundary_lookaround
                                                ? address.offset - maximum_boundary_lookaround
                                                : 0U;
            const auto invalidation_end = address.offset >
                                                  std::numeric_limits<std::uint64_t>::max() - maximum_boundary_lookaround
                                              ? std::numeric_limits<std::uint64_t>::max()
                                              : address.offset + maximum_boundary_lookaround;
            const core::AddressRange invalidation_range{
                core::Address{address.space, invalidation_start}, core::Address{address.space, invalidation_end}};
            for (const auto& [entity, current] : functions_) {
                if (current.key.entry.space != address.space)
                    continue;
                const bool body_overlaps = std::ranges::any_of(current.body.ranges(), [&](const auto& range) {
                    return range.start.space == address.space && range.start.offset <= invalidation_range.end.offset &&
                           invalidation_range.start.offset <= range.end.offset;
                });
                if (!body_overlaps)
                    continue;
                auto invalidated = current;
                // Clear producer-side transient caches and CFG ranges so edited listing facts are rebuilt on demand.
                invalidated.instruction_starts.clear();
                invalidated.blocks.clear();
                invalidated.listing_state_stale = true;
                replace_row(functions_, entity, std::move(invalidated), journal);
            }
        } else if (event.event_type == "ListingStateChanged") {
            if (event.schema_version != core::events::listing_state_event_schema_version)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Listing event schema is unsupported"));
            auto decoded = core::events::decode_listing_state_payload(event.payload);
            if (!decoded)
                return std::unexpected(decoded.error());
            if (decoded->key.entity.value() != event.aggregate_id || event.aggregate_kind != "instruction")
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Listing event identity does not match its snapshot"));
            auto instruction = std::move(*decoded);
            const auto instruction_address = instruction.key.address;
            replace_row(instructions_, instruction_address, std::move(instruction), journal);
            replace_row(instruction_sequences_, instruction_address, event.global_sequence, journal);
        } else if (event.event_type == "FunctionStateChanged") {
            if (!core::events::has_supported_function_event_schema(event.schema_version, fields))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Function event schema is unsupported"));
            auto id = require("id");
            auto space = require("space");
            auto entry = number("entry");
            auto end = number("end");
            auto name = require("name");
            auto name_space = require("namespace");
            auto status = require("status");
            auto no_return = require("no_return");
            auto external = require("external");
            auto external_state = number("external_state");
            auto thunk_target_state = number("thunk_target_state");
            auto stack_frame_state = number("stack_frame_state");
            auto signature_state = number("signature_state");
            auto variables_state = number("variables_state");
            auto has_signature = require("has_signature");
            auto signature_id = require("signature_id");
            if (!id || !space || !entry || !end || !name || !name_space || !status || !no_return || !external ||
                !external_state || !thunk_target_state || !stack_frame_state || !signature_state ||
                !variables_state || !has_signature || !signature_id || (*no_return != "0" && *no_return != "1") ||
                (*external != "0" && *external != "1") ||
                (*has_signature != "0" && *has_signature != "1"))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Invalid function state event"));
            if ((*has_signature == "1" && signature_id->size() != 64U) ||
                (*has_signature == "0" && !signature_id->empty()))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Function prototype identity is invalid"));
            core::FunctionSnapshot function;
            function.key = core::FunctionKey{core::EntityId{std::move(*id)},
                                             core::Address{core::AddressSpaceId{std::move(*space)}, *entry}};
            function.source_name = fields.contains("source_name") ? fields.at("source_name") : *name;
            function.name = core::source_symbol_identifier(function.source_name);
            function.namespace_name = std::move(*name_space);
            if (const auto namespace_id = fields.find("namespace_id"); namespace_id != fields.end())
                function.namespace_id = core::NamespaceId{namespace_id->second};
            function.analysis_status = std::move(*status);
            function.no_return = *no_return == "1";
            function.external = *external == "1";
            function.undefined = fields.contains("is_undefined") && fields.at("is_undefined") == "1";
            function.external_state = static_cast<core::FactState>(*external_state);
            function.thunk_target_state = static_cast<core::FactState>(*thunk_target_state);
            function.stack_frame_state = static_cast<core::FactState>(*stack_frame_state);
            function.signature_state = static_cast<core::FactState>(*signature_state);
            function.variables_state = static_cast<core::FactState>(*variables_state);
            function.source = event.source_service;
            // Collection sizes are bounded by the number of encoded fields before allocating any child vectors.
            const auto bounded_count = [&](std::string_view field) -> core::Result<std::uint64_t> {
                if (!fields.contains(std::string{field}))
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Function state event is missing " + std::string{field}));
                auto value = number(field);
                if (!value || *value > fields.size())
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::event_corrupt,
                                          "Function state event contains an invalid collection count"));
                return *value;
            };
            const auto parse_storage = [&](const std::string& prefix) -> std::optional<core::StorageLocation> {
                const auto storage_space = fields.find(prefix + "space");
                const auto storage_offset = fields.find(prefix + "offset");
                const auto storage_size = fields.find(prefix + "size");
                if (storage_space == fields.end() || storage_offset == fields.end() || storage_size == fields.end())
                    return std::nullopt;
                try {
                    const auto parsed_offset = std::stoull(storage_offset->second);
                    const auto parsed_size = std::stoul(storage_size->second);
                    if (parsed_size > std::numeric_limits<std::uint32_t>::max())
                        return std::nullopt;
                    return core::StorageLocation{storage_space->second, parsed_offset,
                                                 static_cast<std::uint32_t>(parsed_size)};
                } catch (const std::exception&) {
                    return std::nullopt;
                }
            };
            if (function.thunk_target_state == core::FactState::present) {
                auto target_id = require("thunk_target_id");
                auto target_space = require("thunk_target_space");
                auto target_entry = number("thunk_target_entry");
                if (!target_id || !target_space || !target_entry || target_id->empty() || target_space->empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Function thunk target metadata is invalid"));
                function.thunk_target = core::FunctionKey{
                    core::EntityId{std::move(*target_id)},
                    core::Address{core::AddressSpaceId{std::move(*target_space)}, *target_entry}};
            }
            auto stack_frame_piece_count = bounded_count("stack_frame_piece_count");
            if (!stack_frame_piece_count)
                return std::unexpected(stack_frame_piece_count.error());
            if (function.stack_frame_state == core::FactState::present) {
                core::VariableStorage frame;
                for (std::uint64_t index = 0; index < *stack_frame_piece_count; ++index) {
                    const auto piece = parse_storage("stack_frame.piece." + std::to_string(index) + ".");
                    if (!piece)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                 "Function stack-frame storage is invalid"));
                    frame.pieces.push_back(*piece);
                }
                function.stack_frame = std::move(frame);
            }
            auto variable_count = bounded_count("variable_count");
            if (!variable_count)
                return std::unexpected(variable_count.error());
            for (std::uint64_t index = 0; index < *variable_count; ++index) {
                const auto prefix = "variable." + std::to_string(index) + ".";
                auto id = require(prefix + "id");
                auto name_state = number(prefix + "name_state");
                auto name = require(prefix + "name");
                auto type_state = number(prefix + "type_state");
                auto type = require(prefix + "type");
                auto storage_state = number(prefix + "storage_state");
                auto storage_count = bounded_count(prefix + "storage_count");
                auto live_ranges_state = number(prefix + "live_ranges_state");
                auto live_range_count = bounded_count(prefix + "live_range_count");
                auto source = require(prefix + "source");
                auto isolated = require(prefix + "isolated");
                auto committed = require(prefix + "committed");
                auto first_use_state = number(prefix + "first_use_state");
                auto first_use = require(prefix + "first_use");
                if (!id || !name_state || !name || !type_state || !type || !storage_state || !storage_count ||
                    !live_ranges_state || !live_range_count || !source || !isolated || !committed ||
                    !first_use_state || !first_use || id->empty() ||
                    (*isolated != "0" && *isolated != "1") || *committed != "1")
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Committed function variable metadata is invalid"));
                core::VariableDescription variable;
                variable.id = core::EntityId{std::move(*id)};
                variable.name_state = static_cast<core::FactState>(*name_state);
                variable.name = std::move(*name);
                variable.type_state = static_cast<core::FactState>(*type_state);
                variable.type = core::DataTypeId{std::move(*type)};
                variable.storage_state = static_cast<core::FactState>(*storage_state);
                variable.live_ranges_state = static_cast<core::FactState>(*live_ranges_state);
                variable.source = std::move(*source);
                variable.isolated = *isolated == "1";
                variable.committed = true;
                for (std::uint64_t piece_index = 0; piece_index < *storage_count; ++piece_index) {
                    const auto piece = parse_storage(prefix + "storage." + std::to_string(piece_index) + ".");
                    if (!piece)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                 "Function variable storage is invalid"));
                    variable.storage.pieces.push_back(*piece);
                }
                for (std::uint64_t range_index = 0; range_index < *live_range_count; ++range_index) {
                    const auto range_prefix = prefix + "live_range." + std::to_string(range_index) + ".";
                    auto start_space = require(range_prefix + "start_space");
                    auto start = number(range_prefix + "start");
                    auto end_space = require(range_prefix + "end_space");
                    auto range_end = number(range_prefix + "end");
                    if (!start_space || !start || !end_space || !range_end || *start_space != *end_space ||
                        *start > *range_end)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                 "Function variable live range is invalid"));
                    variable.live_ranges.push_back(core::AddressRange{
                        core::Address{core::AddressSpaceId{std::move(*start_space)}, *start},
                        core::Address{core::AddressSpaceId{std::move(*end_space)}, *range_end}});
                }
                if (*first_use_state == std::to_underlying(core::FactState::present)) {
                    const auto parsed = number(prefix + "first_use");
                    if (!parsed)
                        return std::unexpected(parsed.error());
                    variable.first_use_address = *parsed;
                }
                function.variables.push_back(std::move(variable));
            }
            {
                auto count = bounded_count("body_range_count");
                if (!count)
                    return std::unexpected(count.error());
                std::optional<std::uint64_t> maximum_end;
                for (std::uint64_t index = 0; index < *count; ++index) {
                    const auto prefix = "body_range." + std::to_string(index) + ".";
                    auto start_space = require(prefix + "start_space");
                    auto start = number(prefix + "start");
                    auto end_space = require(prefix + "end_space");
                    auto range_end = number(prefix + "end");
                    if (!start_space || !start || !end_space || !range_end || *start > *range_end ||
                        *start_space != function.key.entry.space.name() ||
                        *end_space != function.key.entry.space.name())
                        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                 "Function body range is invalid"));
                    function.body.add(core::AddressRange{
                        core::Address{function.key.entry.space, *start},
                        core::Address{function.key.entry.space, *range_end}});
                    maximum_end = maximum_end ? std::max(*maximum_end, *range_end) : *range_end;
                }
                if ((maximum_end && *maximum_end != *end) || (!maximum_end && *end != 0U) ||
                    (maximum_end && *entry > *maximum_end))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Function body range summary disagrees with its serialized regions"));
            }
            {
                auto block_count = bounded_count("block_count");
                if (!block_count)
                    return std::unexpected(block_count.error());
                function.blocks.reserve(static_cast<std::size_t>(*block_count));
                for (std::uint64_t block_index = 0; block_index < *block_count; ++block_index) {
                    const auto prefix = "block." + std::to_string(block_index) + ".";
                    auto id = require(prefix + "id");
                    auto kind = number(prefix + "kind");
                    auto range_count = bounded_count(prefix + "range_count");
                    auto successor_count = bounded_count(prefix + "successor_count");
                    auto predecessor_count = bounded_count(prefix + "predecessor_count");
                    if (!id || !kind || !range_count || !successor_count || !predecessor_count ||
                        *kind > std::to_underlying(core::BasicBlockKind::unknown))
                        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                 "Function basic-block metadata is invalid"));
                    core::BasicBlock block;
                    block.id = core::EntityId{std::move(*id)};
                    block.kind = static_cast<core::BasicBlockKind>(*kind);
                    for (std::uint64_t range_index = 0; range_index < *range_count; ++range_index) {
                        const auto range_prefix = prefix + "range." + std::to_string(range_index) + ".";
                        auto start_space = require(range_prefix + "start_space");
                        auto start = number(range_prefix + "start");
                        auto end_space = require(range_prefix + "end_space");
                        auto range_end = number(range_prefix + "end");
                        if (!start_space || !start || !end_space || !range_end || *start > *range_end ||
                            *start_space != function.key.entry.space.name() ||
                            *end_space != function.key.entry.space.name())
                            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                     "Function basic-block range is invalid"));
                        block.ranges.add(
                            core::AddressRange{core::Address{function.key.entry.space, *start},
                                               core::Address{function.key.entry.space, *range_end}});
                    }
                    for (std::uint64_t index = 0; index < *successor_count; ++index) {
                        const auto field = prefix + "successor." + std::to_string(index);
                        auto successor = require(field);
                        if (!successor)
                            return std::unexpected(successor.error());
                        block.successors.push_back(core::EntityId{std::move(*successor)});
                    }
                    for (std::uint64_t index = 0; index < *predecessor_count; ++index) {
                        const auto field = prefix + "predecessor." + std::to_string(index);
                        auto predecessor = require(field);
                        if (!predecessor)
                            return std::unexpected(predecessor.error());
                        block.predecessors.push_back(core::EntityId{std::move(*predecessor)});
                    }
                    function.blocks.push_back(std::move(block));
                }
            }
            if (*has_signature == "1") {
                static constexpr std::array<std::string_view, 11> signature_fields{
                    "signature.comment", "signature.return_type", "signature.calling_convention",
                    "signature.compiler_spec_id", "signature.variadic", "signature.no_return",
                    "signature.inline", "signature.this_call", "signature.source", "signature.parameter_count",
                    "signature.return_storage_count"};
                for (const auto field : signature_fields) {
                    if (!fields.contains(std::string{field}))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt, "Function signature metadata is incomplete"));
                }
                core::FunctionSignature signature;
                signature.comment = fields.at("signature.comment");
                signature.return_type = core::DataTypeId{fields.at("signature.return_type")};
                signature.calling_convention.name = fields.at("signature.calling_convention");
                signature.calling_convention.compiler_spec_id = fields.at("signature.compiler_spec_id");
                if ((fields.at("signature.variadic") != "0" && fields.at("signature.variadic") != "1") ||
                    (fields.at("signature.no_return") != "0" && fields.at("signature.no_return") != "1") ||
                    (fields.at("signature.inline") != "0" && fields.at("signature.inline") != "1") ||
                    (fields.at("signature.this_call") != "0" && fields.at("signature.this_call") != "1"))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Function signature flags are invalid"));
                signature.variadic = fields.at("signature.variadic") == "1";
                signature.no_return = fields.at("signature.no_return") == "1";
                signature.inline_hint = fields.at("signature.inline") == "1";
                signature.this_call = fields.at("signature.this_call") == "1";
                signature.source = fields.at("signature.source");
                auto return_storage_count = bounded_count("signature.return_storage_count");
                if (!return_storage_count)
                    return std::unexpected(return_storage_count.error());
                for (std::uint64_t index = 0; index < *return_storage_count; ++index) {
                    const auto prefix = "signature.return_storage." + std::to_string(index) + ".";
                    const auto storage = parse_storage(prefix);
                    if (!storage)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                 "Function return storage is invalid"));
                    signature.return_storage.push_back(*storage);
                }
                auto parameter_count = bounded_count("signature.parameter_count");
                if (!parameter_count)
                    return std::unexpected(parameter_count.error());
                signature.parameters.reserve(static_cast<std::size_t>(*parameter_count));
                for (std::size_t index = 0; index < *parameter_count; ++index) {
                    const auto prefix = "signature.parameter." + std::to_string(index) + ".";
                    static constexpr std::array<std::string_view, 7> parameter_fields{
                        "name", "type", "id", "ordinal", "indirect", "comment", "storage_count"};
                    for (const auto field : parameter_fields) {
                        if (!fields.contains(prefix + std::string{field}))
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt, "Function parameter metadata is incomplete"));
                    }
                    auto ordinal = number(prefix + "ordinal");
                    auto storage_count = bounded_count(prefix + "storage_count");
                    if (!ordinal || !storage_count || *ordinal > std::numeric_limits<std::uint32_t>::max() ||
                        (fields.at(prefix + "indirect") != "0" && fields.at(prefix + "indirect") != "1"))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt, "Function parameter metadata is invalid"));
                    core::FunctionParameter parameter;
                    parameter.name = fields.at(prefix + "name");
                    parameter.type = core::DataTypeId{fields.at(prefix + "type")};
                    parameter.id = fields.at(prefix + "id");
                    parameter.ordinal = static_cast<std::uint32_t>(*ordinal);
                    parameter.indirect = fields.at(prefix + "indirect") == "1";
                    parameter.comment = fields.at(prefix + "comment");
                    for (std::uint64_t piece = 0; piece < *storage_count; ++piece) {
                        const auto storage_prefix = prefix + "storage." + std::to_string(piece) + ".";
                        const auto storage = parse_storage(storage_prefix);
                        if (!storage)
                            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                     "Function parameter storage is invalid"));
                        parameter.storage.push_back(*storage);
                    }
                    signature.parameters.push_back(std::move(parameter));
                }
                function.signature = std::move(signature);
            }
            if (function.variables_state == core::FactState::unknown ||
                function.variables_state == core::FactState::unavailable) {
                // Automatic snapshots often cannot assess committed locals; preserve explicit user edits in that case.
                if (const auto previous = functions_.find(function.key.entity); previous != functions_.end()) {
                    function.variables = previous->second.variables;
                    function.variables_state = previous->second.variables_state;
                }
            }
            const auto function_id = function.key.entity;
            replace_row(functions_, function_id, std::move(function), journal);
        } else if (event.event_type == "SymbolStateChanged") {
            if (!core::events::has_supported_symbol_event_schema(event.schema_version, fields))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Symbol event schema is unsupported"));
            auto id = require("id");
            auto name = require("name");
            auto serialized_address = require("address");
            auto serialized_space = require("address_space");
            auto serialized_external_identity = require("external_identity");
            auto serialized_kind = require("kind");
            auto serialized_primary = require("primary");
            auto serialized_source = require("source");
            auto serialized_priority = require("priority");
            auto serialized_data_type = require("data_type");
            auto serialized_supersedes = require("supersedes");
            if (!id || !name || !serialized_address || !serialized_space || !serialized_external_identity ||
                !serialized_kind || !serialized_primary || !serialized_source || !serialized_priority ||
                !serialized_data_type || !serialized_supersedes)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Invalid symbol state event"));
            core::Symbol symbol;
            symbol.id = core::EntityId{std::move(*id)};
            symbol.source_name = fields.contains("source_name") ? fields.at("source_name") : *name;
            symbol.name = core::source_symbol_identifier(*name);
            symbol.source_name_base = fields.contains("source_name_base")
                                          ? fields.at("source_name_base")
                                          : core::source_symbol_identifier(symbol.name);
            if (const auto suffix = fields.find("source_name_suffix"); suffix != fields.end()) {
                const auto [suffix_end, suffix_error] = std::from_chars(
                    suffix->second.data(), suffix->second.data() + suffix->second.size(), symbol.source_name_suffix);
                if (suffix_error != std::errc{} || suffix_end != suffix->second.data() + suffix->second.size())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Symbol collision suffix is invalid"));
            }
            symbol.namespace_name = fields.at("namespace");
            if (const auto namespace_id = fields.find("namespace_id"); namespace_id != fields.end())
                symbol.namespace_id = core::NamespaceId{namespace_id->second};
            if (const auto comment = fields.find("comment"); comment != fields.end())
                symbol.comment = comment->second;
            if (!serialized_address->empty()) {
                const auto offset = number("address");
                if (!offset)
                    return std::unexpected(offset.error());
                if (serialized_space->empty())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Addressed symbol event has no valid address space"));
                symbol.address = core::Address{core::AddressSpaceId{std::move(*serialized_space)}, *offset};
            } else if (!serialized_space->empty()) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Unaddressed symbol event has an address space"));
            }
            const auto kind = core::events::parse_symbol_kind_key(*serialized_kind);
            const auto source = core::events::parse_symbol_source_key(*serialized_source);
            if (!kind || !source || (*serialized_primary != "0" && *serialized_primary != "1"))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Symbol event metadata is invalid"));
            std::int32_t priority{};
            const auto [priority_end, priority_error] = std::from_chars(
                serialized_priority->data(), serialized_priority->data() + serialized_priority->size(), priority);
            if (priority_error != std::errc{} ||
                priority_end != serialized_priority->data() + serialized_priority->size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Symbol event priority is invalid"));
            symbol.external_identity = std::move(*serialized_external_identity);
            symbol.kind = *kind;
            symbol.primary = *serialized_primary == "1";
            symbol.source = *source;
            symbol.source_priority = priority;
            if (!serialized_data_type->empty())
                symbol.data_type = core::DataTypeId{*serialized_data_type};
            if (!serialized_supersedes->empty())
                symbol.supersedes_symbol_id = core::EntityId{*serialized_supersedes};
            const auto symbol_id = symbol.id;
            replace_row(symbols_, symbol_id, std::move(symbol), journal);
        } else if (event.event_type == "SymbolRemoved") {
            if (event.schema_version != core::events::symbol_removed_event_schema_version ||
                event.aggregate_kind != "symbol" || !core::events::has_supported_symbol_removed_fields_v1(fields) ||
                fields.at("id") != event.aggregate_id)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Symbol tombstone schema is unsupported"));
            erase_row(symbols_, core::EntityId{event.aggregate_id}, journal);
        }
        replace_row(last_modified_at_, event.aggregate_id, event.created_at, journal);
        revision_ = core::Revision{event.global_sequence};
        last_event_id_ = event.event_id;
        return {};
    }

    /// Project identity that scopes this value or operation.
    core::ProjectId project_;
    /// Mutex that protects the associated mutable state from concurrent access.
    mutable std::shared_mutex mutex_;
    /// Wakes snapshot readers when a durable commit's matching model revision is published.
    /// Project revision associated with this snapshot.
    core::Revision revision_;
    /// Last event identity applied, sufficient to make the ordered reducer idempotent without retaining all history
    /// IDs.
    std::optional<core::EventId> last_event_id_;
    /// True when a verified durable checkpoint is the authoritative read head and RAM rows were intentionally dropped.
    bool durable_checkpoint_only_{};
    /// Decoded instructions that make up the represented function or range.
    std::map<core::Address, core::Instruction> instructions_;
    /// Event sequence used to resolve a legacy point row against a newer or older chunk publication.
    std::map<core::Address, std::uint64_t> instruction_sequences_;
    /// Override identities mapped to edit addresses so history toggles invalidate the same function region.
    std::map<std::string, core::Address> instruction_override_addresses_;
    /// Current chunk publications indexed by exact producer/candidate owner and aligned scope.
    std::map<listing::ListingChunkScopeOwner, std::set<std::uint64_t>> listing_chunk_scopes_;
    /// Projected function records keyed by stable identity so candidates may share an entry address.
    std::map<core::EntityId, core::FunctionSnapshot> functions_;
    /// Current typed-data candidates indexed by stable identity so overlapping ranges never overwrite each other.
    std::map<core::EntityId, core::DataObject> data_objects_;
    /// Current memory regions indexed by their stable project entity identities.
    std::map<core::EntityId, core::MemoryRegion> regions_;
    /// Current symbol snapshots indexed by their stable project entity identities.
    std::map<core::EntityId, core::Symbol> symbols_;
    /// SQLite store that owns all current reference rows; immutable snapshots pin their own read transaction.
    std::shared_ptr<storage::SqliteProjectionStore> reference_store_;
    /// Immutable object store used to validate and load authoritative listing chunk publications.
    std::shared_ptr<storage_objects::ObjectStore> object_store_;
    /// Read transaction pinned to this snapshot's exact project revision, when this query is immutable.
    std::shared_ptr<storage::SqliteReferenceQuery> pinned_reference_query_;
    /// Current-entity pages pinned to the same transaction and revision as references and listing candidates.
    std::shared_ptr<storage::SqliteEntityQuery> pinned_entity_query_;
    /// Listing manifest and current-scope cache pinned to this snapshot's exact project revision.
    std::shared_ptr<storage_listing::SqliteListingQuery> pinned_listing_query_;
    /// Shared, revision-keyed semantic Listing-row cache retained across independent RPC query snapshots.
    std::shared_ptr<ListingViewRowsCache> listing_view_rows_cache_{std::make_shared<ListingViewRowsCache>()};
    /// Snapshot creation failure retained so reference reads report a revision mismatch instead of returning mixed
    /// data.
    std::optional<core::Error> reference_query_error_;
    /// Snapshot creation failure retained so listing reads do not report mixed active publications.
    std::optional<core::Error> listing_query_error_;
    /// Immutable data-type descriptors shared by projection snapshots and indexed by stable type identity.
    std::map<std::string, std::shared_ptr<const core::DataTypeDescriptor>> types_;
    /// Generic generated-source file records indexed by stable file identity.
    std::map<std::string, core::GeneratedSourceFile> generated_source_files_;
    /// Revision at which each data type was last modified.
    std::map<std::string, std::uint64_t> last_modified_at_;
};

} // namespace recode::runtime::projections
