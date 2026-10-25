// Module purpose: This module projects committed project events into queryable instruction, function, typed-data,
// memory, symbol, and data-type state. Reference facts live only in the shared SQLite materialized view, while
// immutable snapshots pin a read transaction to the same revision as the in-memory entities.
module;

#include <nlohmann/json.hpp>

export module recode.runtime.projections.software_model;

import std;

import recode.core;
import recode.core.contracts.projection;
import recode.core.contracts.project_query;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.events.function;
import recode.core.events.symbol;
import recode.core.events.type;
import recode.runtime.storage.projection;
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
namespace storage_objects = recode::runtime::storage::objects;
namespace storage_listing = recode::runtime::storage;

/// Materializes non-reference software-model values as immutable copies and delegates all reference reads to SQLite.
/// The reducer owns event order and rollback; the SQLite store owns the only persistent reference representation.
class SoftwareModelProjection final : public core::contracts::IProjection, public core::contracts::IProjectQuery {
public:
    /// Constructs an empty projection for one project and binds its reference store when project persistence exists.
    /// @param project Project identity that scopes this operation.
    /// @param reference_store Open SQLite projection store used for all reference reads; empty only for detached models.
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
        type_files_.clear();
        last_modified_at_.clear();
        last_event_id_.reset();
        revision_ = core::Revision{0};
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
    /// @param cancellation Stop request checked between events so an interrupted rebuild can be retried from durable batches.
    /// @return Success after every event is applied, or the first source or event-reducer diagnostic.
    /// @pre The caller serializes projection lifecycle changes; the projection mutex remains held for the full scan.
    [[nodiscard]] core::Result<void> rebuild_stream(
        const core::contracts::EventHistoryReader& read_history,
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
        type_files_.clear();
        last_modified_at_.clear();
        last_event_id_.reset();
        revision_ = core::Revision{0};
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
                if (!pinned_entity_query_)
                    copy_model_rows_into(*snapshot);
            }
            // A nested snapshot keeps the already-pinned transaction; reopening by its older revision would fail
            // after a later writer advances the live checkpoint.
            snapshot->pinned_reference_query_ = pinned_reference_query_;
            snapshot->pinned_listing_query_ = pinned_listing_query_;
            snapshot->pinned_entity_query_ = pinned_entity_query_;
            snapshot->reference_query_error_ = reference_query_error_;
            snapshot->listing_query_error_ = listing_query_error_;
            return std::shared_ptr<const core::contracts::IProjectQuery>{std::move(snapshot)};
        }
        telemetry::Span span{"projection.query_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        constexpr std::size_t maximum_revision_retries{64U};
        constexpr auto revision_retry_delay = std::chrono::milliseconds{5};
        for (std::size_t attempt = 0U; attempt < maximum_revision_retries; ++attempt) {
            auto snapshot = std::make_shared<SoftwareModelProjection>(project_, reference_store_, object_store_);
            {
                std::shared_lock lock(mutex_);
                snapshot->revision_ = revision_;
                snapshot->last_event_id_ = last_event_id_;
            }
            // One read transaction must pin both SQL providers: separate connections can straddle a later commit even
            // after a reference snapshot already matched this in-memory revision.
            if (reference_store_) {
                auto read_snapshot = reference_store_->query_snapshot(snapshot->revision_);
                if (read_snapshot) {
                    snapshot->pinned_reference_query_ = std::move(read_snapshot->references);
                    snapshot->pinned_listing_query_ = std::move(read_snapshot->listing);
                    snapshot->pinned_entity_query_ = std::move(read_snapshot->entities);
                    snapshot->listing_query_error_ = std::move(read_snapshot->listing_error);
                    if (!snapshot->pinned_entity_query_) {
                        // Detached tests and projects without an event reader still get one coherent in-memory copy.
                        std::shared_lock lock(mutex_);
                        if (revision_ != snapshot->revision_ && attempt + 1U < maximum_revision_retries) {
                            lock.unlock();
                            std::this_thread::sleep_for(revision_retry_delay);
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
                if (revision_mismatch && attempt + 1U < maximum_revision_retries) {
                    // SQLite commits before the reducer publishes its matching in-memory revision. Give the event
                    // applier a bounded retry window of roughly 320 ms under concurrent analysis load.
                    std::this_thread::sleep_for(revision_retry_delay);
                    continue;
                }
                std::shared_lock lock(mutex_);
                if (revision_ != snapshot->revision_ && attempt + 1U < maximum_revision_retries) {
                    lock.unlock();
                    std::this_thread::sleep_for(revision_retry_delay);
                    continue;
                }
                copy_model_rows_into(*snapshot);
            } else {
                snapshot->reference_query_error_ = core::Error::make(
                    core::DiagnosticCode::projection_failure, "Project query has no SQLite reference projection");
                std::shared_lock lock(mutex_);
                if (revision_ != snapshot->revision_ && attempt + 1U < maximum_revision_retries) {
                    lock.unlock();
                    std::this_thread::sleep_for(revision_retry_delay);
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
            if (auto entity_query = entity_query_handle(); entity_query) {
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
            if (pinned_entity_query_)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Pinned SQLite entity query is unavailable"));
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
    /// @param limit Maximum row copies requested by the caller; the core contract caps this at 64.
    /// @return Exact page and stable total, or a validation diagnostic for an invalid range.
    [[nodiscard]] core::Result<core::contracts::ProjectModelEnumerationPage>
    project_model_enumeration_page(const core::contracts::ProjectModelEnumeration& enumeration, std::size_t offset,
                                   std::size_t limit) const override {
        using Kind = core::contracts::ProjectModelEnumerationKind;
        using Page = core::contracts::ProjectModelEnumerationPage;
        using core::contracts::maximum_project_model_enumeration_page_size;
        if (limit == 0U || limit > maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A project-model enumeration page limit must be from 1 through 64"));
        if (offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model enumeration page offset exceeds its supported iterator range"));
        if (auto entity_query = entity_query_handle(); entity_query) {
            if (enumeration.kind == Kind::functions || enumeration.kind == Kind::symbols ||
                enumeration.kind == Kind::data_types || enumeration.kind == Kind::data_type_files) {
                // Migration-owned families can span many pages while the ordinary event index stays empty. Probe
                // their total from offset zero first: asking the event index for a later offset would reject that
                // offset before the migration fallback could serve it.
                const auto migration_kind = enumeration.kind == Kind::functions ? "function" :
                                            enumeration.kind == Kind::symbols ? "symbol" :
                                            enumeration.kind == Kind::data_types ? "data_type" : "data_type_file";
                auto imported = (*entity_query)->migration_entity_page(
                    migration_kind, 0U, offset == 0U ? limit : 1U);
                if (!imported)
                    return std::unexpected(imported.error());
                if (imported->total_count != 0U) {
                    if (offset != 0U) {
                        imported = (*entity_query)->migration_entity_page(migration_kind, offset, limit);
                        if (!imported)
                            return std::unexpected(imported.error());
                    }
                    const auto import_format = imported->format_id;
                    Page migration_page{enumeration.kind, offset, imported->total_count,
                                        enumeration.kind == Kind::functions
                                            ? decltype(Page::rows){std::vector<core::FunctionSnapshot>{}}
                                        : enumeration.kind == Kind::symbols
                                            ? decltype(Page::rows){std::vector<core::Symbol>{}}
                                        : enumeration.kind == Kind::data_types
                                            ? decltype(Page::rows){std::vector<core::DataTypeDescriptor>{}}
                                            : decltype(Page::rows){std::vector<core::DataTypeFileBinding>{}}};
                    for (const auto& entity : imported->entities) {
                        if (enumeration.kind == Kind::functions) {
                            auto function = decode_migration_function(entity, import_format);
                            if (!function)
                                return std::unexpected(function.error());
                            std::get<std::vector<core::FunctionSnapshot>>(migration_page.rows)
                                .push_back(std::move(*function));
                            continue;
                        }
                        nlohmann::json payload;
                        try {
                            payload = nlohmann::json::parse(entity.payload_json);
                        } catch (const nlohmann::json::exception&) {
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "A migrated model record contains malformed JSON"));
                        }
                        if (enumeration.kind == Kind::symbols) {
                            auto symbol = decode_migration_symbol(entity.source_id, payload);
                            if (!symbol)
                                return std::unexpected(symbol.error());
                            std::get<std::vector<core::Symbol>>(migration_page.rows).push_back(std::move(*symbol));
                        } else {
                            const auto model = payload.find("model");
                            if (model == payload.end())
                                return std::unexpected(core::Error::make(
                                    core::DiagnosticCode::event_corrupt, "A migrated model record has no normalized model"));
                            if (enumeration.kind == Kind::data_types) {
                                auto type = decode_migration_data_type(*model);
                                if (!type)
                                    return std::unexpected(type.error());
                                std::get<std::vector<core::DataTypeDescriptor>>(migration_page.rows).push_back(
                                    std::move(*type));
                            } else {
                                auto file = decode_migration_data_type_file(entity);
                                if (!file)
                                    return std::unexpected(file.error());
                                std::get<std::vector<core::DataTypeFileBinding>>(migration_page.rows).push_back(
                                    std::move(*file));
                            }
                        }
                    }
                    if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                            migration_page, enumeration.kind, offset, limit);
                        !valid)
                        return std::unexpected(valid.error());
                    return migration_page;
                }
            }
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
                case Kind::data_type_files: {
                    auto rows = decode_rows.template operator()<core::DataTypeFileBinding>(
                        [](const auto& model) { return model.data_type_files(); });
                    if (!rows) return std::unexpected(rows.error());
                    page.rows = std::move(*rows);
                    break;
                }
            }
            if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                    page, enumeration.kind, offset, limit);
                !valid)
                return std::unexpected(valid.error());
            return page;
        }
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
            case Kind::data_type_files: {
                Page page{Kind::data_type_files, offset, type_files_.size(), std::vector<core::DataTypeFileBinding>{}};
                if (offset > page.total_count) return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, "Project-model type-file page offset is out of range"));
                std::get<std::vector<core::DataTypeFileBinding>>(page.rows) = copy_stable_map_page(type_files_, offset, limit); return page;
            }
            default:
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported, "Project-model enumeration page family is not supported"));
        }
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
                    if (decoded->name != search.name || decoded->namespace_name != search.namespace_name)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "Function name index returned an entity outside the requested exact match"));
                    rows.push_back(std::move(*decoded));
                }
                page.rows = std::move(rows);
            } else if (search.kind == SearchKind::symbols) {
                std::vector<core::Symbol> rows;
                rows.reserve(selected->events.size());
                for (const auto& event : selected->events) {
                    auto decoded = decode_entity_row<core::Symbol>(
                        event, [](const auto& model) { return model.symbols(); });
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    if (decoded->name != search.name || decoded->namespace_name != search.namespace_name)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "Symbol name index returned an entity outside the requested exact match"));
                    rows.push_back(std::move(*decoded));
                }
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
        if (pinned_entity_query_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Pinned SQLite entity query is unavailable"));

        std::shared_lock lock(mutex_);
        Page page{search.kind, offset, 0U, std::vector<core::FunctionSnapshot>{}};
        if (search.kind == SearchKind::functions) {
            std::vector<core::FunctionSnapshot> matches;
            for (const auto& [entry, function] : functions_) {
                static_cast<void>(entry);
                if (function.name == search.name && function.namespace_name == search.namespace_name)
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
        } else if (search.kind == SearchKind::symbols) {
            std::vector<core::Symbol> matches;
            for (const auto& [id, symbol] : symbols_) {
                static_cast<void>(id);
                if (symbol.name == search.name && symbol.namespace_name == search.namespace_name)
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

    /// Reads one bounded page from the latest migration snapshot using the provider-neutral entity envelope.
    /// @param kind Stable normalized entity family recorded by the migration provider.
    /// @param offset Zero-based source-identity position requested from the pinned project revision.
    /// @param limit Maximum records requested, bounded by the migration-record page size.
    /// @return Import identity and normalized entities, or a query, bounds, or projection-integrity error.
    [[nodiscard]] core::Result<core::contracts::MigrationEntityPage>
    migration_entity_page(std::string_view kind, std::size_t offset, std::size_t limit) const override {
        const auto query = entity_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->migration_entity_page(kind, offset, limit);
    }

    /// Reads a bounded migration family page after its stable source identity.
    /// @param kind Normalized source family retained in the immutable migration snapshot.
    /// @param after_source_id Exclusive cursor from the last returned entity, or empty for the first page.
    /// @param limit Maximum owned entities requested, capped by the shared migration page limit.
    /// @return Import metadata and the next identity-ordered page, or a storage/projection diagnostic.
    [[nodiscard]] core::Result<core::contracts::MigrationEntityKeysetPage>
    migration_entity_page_after_source_id(std::string_view kind, std::string_view after_source_id,
                                          std::size_t limit) const override {
        const auto query = entity_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->migration_entity_page_after_source_id(kind, after_source_id, limit);
    }

    /// Reads imported source metadata as typed rows through the migration table's indexed keyset cursor.
    /// @param enumeration Typed collection family requested by the source metadata builder.
    /// @param after_source_id Exclusive source identity from the previous page.
    /// @param offset Number of rows already consumed, used to validate exact family coverage.
    /// @param limit Maximum rows to decode into one bounded working page.
    /// @return Typed page and next source cursor, or unsupported when no matching migration family exists.
    [[nodiscard]] core::Result<core::contracts::ProjectModelMigrationEnumerationPage>
    project_model_migration_enumeration_page_after_source_id(
        const core::contracts::ProjectModelEnumeration& enumeration, std::string_view after_source_id,
        std::size_t offset, std::size_t limit) const override {
        using Kind = core::contracts::ProjectModelEnumerationKind;
        using Page = core::contracts::ProjectModelMigrationEnumerationPage;
        using Rows = core::contracts::ProjectModelEnumerationPage::Rows;
        if (limit == 0U || limit > core::contracts::maximum_migration_entity_page_size ||
            offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()) ||
            after_source_id.size() > 4096U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Project-model migration enumeration page is outside its supported bounds"));

        std::string migration_kind;
        Rows rows;
        switch (enumeration.kind) {
            case Kind::functions:
                migration_kind = "function";
                rows = std::vector<core::FunctionSnapshot>{};
                break;
            case Kind::symbols:
                migration_kind = "symbol";
                rows = std::vector<core::Symbol>{};
                break;
            case Kind::data_types:
                migration_kind = "data_type";
                rows = std::vector<core::DataTypeDescriptor>{};
                break;
            case Kind::data_type_files:
                migration_kind = "data_type_file";
                rows = std::vector<core::DataTypeFileBinding>{};
                break;
            default:
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "This migration-backed query does not expose the requested typed collection family"));
        }

        const auto query = entity_query_handle();
        if (!query)
            return std::unexpected(query.error());
        auto imported = (*query)->migration_entity_page_after_source_id(migration_kind, after_source_id, limit);
        if (!imported)
            return std::unexpected(imported.error());
        if (imported->import_id.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "This project query has no normalized migration import for the requested collection"));
        if (imported->kind != migration_kind || imported->after_source_id != after_source_id ||
            imported->format_id.empty() || imported->entities.size() > limit || offset > imported->total_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "A typed migration model page disagrees with its import identity or source cursor"));

        std::string next_source_id{after_source_id};
        for (const auto& entity : imported->entities) {
            if (entity.kind != migration_kind || entity.source_id.empty() ||
                (!next_source_id.empty() && entity.source_id <= next_source_id))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A typed migration model page contains a non-advancing source identity"));
            next_source_id = entity.source_id;
            if (enumeration.kind == Kind::functions) {
                auto decoded = decode_migration_function(entity, imported->format_id);
                if (!decoded)
                    return std::unexpected(decoded.error());
                std::get<std::vector<core::FunctionSnapshot>>(rows).push_back(std::move(*decoded));
                continue;
            }
            if (enumeration.kind == Kind::data_type_files) {
                auto decoded = decode_migration_data_type_file(entity);
                if (!decoded)
                    return std::unexpected(decoded.error());
                std::get<std::vector<core::DataTypeFileBinding>>(rows).push_back(std::move(*decoded));
                continue;
            }

            nlohmann::json payload;
            try {
                payload = nlohmann::json::parse(entity.payload_json);
            } catch (const nlohmann::json::exception&) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A typed migration model record contains malformed JSON"));
            }
            if (enumeration.kind == Kind::symbols) {
                auto decoded = decode_migration_symbol(entity.source_id, payload);
                if (!decoded)
                    return std::unexpected(decoded.error());
                std::get<std::vector<core::Symbol>>(rows).push_back(std::move(*decoded));
                continue;
            }
            const auto model = payload.find("model");
            if (model == payload.end())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A typed migration data type record has no normalized model"));
            auto decoded = decode_migration_data_type(*model);
            if (!decoded)
                return std::unexpected(decoded.error());
            std::get<std::vector<core::DataTypeDescriptor>>(rows).push_back(std::move(*decoded));
        }

        Page page{imported->import_id, imported->format_id, enumeration.kind, offset, imported->total_count,
                  std::string{after_source_id}, std::move(next_source_id), std::move(rows)};
        if (const auto valid = core::contracts::validate_project_model_migration_enumeration_page(
                page, enumeration.kind, offset, after_source_id, limit);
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
                auto decoded = decode_entity_row<core::FunctionSnapshot>(
                    event, [](const auto& model) { return model.functions(); });
                if (!decoded) {
                    log_entity_query_failure("function_text_search_page_decode", decoded.error());
                    return std::unexpected(decoded.error());
                }
                page.rows.push_back({std::move(*decoded), event.created_at});
            }
            if (page.total_count == 0U && request.query.empty()) {
                // Compact migrations have no per-function events, so the durable queue scans their normalized
                // function rows through the same stable-ID cursor instead of treating the project as empty.
                const auto after_source_id = request.cursor_last_modified_at &&
                                                     *request.cursor_last_modified_at != 0U
                                                 ? std::string_view{}
                                                 : std::string_view{request.cursor_entity_id};
                auto imported = (*entity_query)->migration_entity_page_after_source_id(
                    "function", after_source_id, request.limit);
                if (!imported)
                    return std::unexpected(imported.error());
                if (imported->total_count != 0U) {
                    Page migrated_page{imported->total_count, {}};
                    migrated_page.rows.reserve(imported->entities.size());
                    for (const auto& entity : imported->entities) {
                        auto function = decode_migration_function(entity, imported->format_id);
                        if (!function)
                            return std::unexpected(function.error());
                        // Migration snapshots are immutable; zero is the shared ordering stamp and source ID is keyset.
                        migrated_page.rows.push_back({std::move(*function), 0U});
                    }
                    if (const auto valid = validate_project_model_function_text_search_page(request, migrated_page);
                        !valid)
                        return std::unexpected(valid.error());
                    return migrated_page;
                }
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
            // A compact migration owns one history event rather than SymbolStateChanged rows, so the ordinary symbol
            // index is empty even though the snapshot has complete saved symbol records.
            if (page.category_counts.empty() && (request.filter == "all" || request.filter == "globals")) {
                auto migrated = migration_symbol_text_search_page(**entity_query, request);
                if (!migrated)
                    return std::unexpected(migrated.error());
                if (!migrated->category_counts.empty())
                    page = std::move(*migrated);
            }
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
            if (const auto valid = validate_project_model_type_text_search_page(request, page); !valid) {
                log_entity_query_failure("type_text_search_page_validate", valid.error());
                return std::unexpected(valid.error());
            }
            // Compact imports keep type graphs in migration_entities instead of creating one native type event per
            // descriptor, so the ordinary SQLite search index can be empty while the project still owns many types.
            if (page.category_counts.empty() &&
                (request.filter == "all" || request.filter == "types" || request.filter == "fields")) {
                auto migrated = migration_type_text_search_page(**entity_query, request);
                if (!migrated)
                    return std::unexpected(migrated.error());
                if (!migrated->category_counts.empty()) {
                    if (const auto valid = validate_project_model_type_text_search_page(request, *migrated); !valid) {
                        log_entity_query_failure("migration_type_text_search_page_validate", valid.error());
                        return std::unexpected(valid.error());
                    }
                    page = std::move(*migrated);
                }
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

    /// Returns the most recent durable event timestamp for one aggregate identity.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    [[nodiscard]] std::optional<std::uint64_t> last_modified_at(std::string_view entity_id) const override {
        if (auto query = entity_query_handle(); query) {
            auto modified = (*query)->last_modified_at(entity_id);
            if (modified)
                return std::move(*modified);
            log_entity_query_failure("last_modified_at", modified.error());
            if (pinned_entity_query_)
                return std::nullopt;
        }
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
            if (pinned_entity_query_)
                return std::unexpected(modified.error());
        } else if (pinned_entity_query_) {
            return std::unexpected(query.error());
        }
        std::vector<std::uint64_t> timestamps;
        timestamps.reserve(entity_ids.size());
        for (const auto& entity_id : entity_ids)
            timestamps.push_back(model_query::SoftwareModelQuery::last_modified_at(query_context(), entity_id)
                                     .value_or(0U));
        return timestamps;
    }

    /// Returns a copy of one exact instruction.
    /// @param address Exact address of the instruction to retrieve.
    [[nodiscard]] std::optional<core::Instruction> instruction_at(core::Address address) const override {
        std::optional<core::Instruction> legacy;
        std::uint64_t legacy_sequence{};
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto selected = (*entity_query)->instruction_at(address);
            if (!selected) {
                log_entity_query_failure("instruction_at", selected.error());
                if (pinned_entity_query_)
                    return std::nullopt;
            } else if (*selected) {
                auto decoded = decode_entity_row<core::Instruction>(
                    **selected, [](const auto& model) { return model.instructions(); });
                if (!decoded) {
                    log_entity_query_failure("instruction_at_decode", decoded.error());
                    if (pinned_entity_query_)
                        return std::nullopt;
                } else {
                    legacy_sequence = (**selected).global_sequence;
                    legacy = std::move(*decoded);
                }
            }
        } else if (!pinned_entity_query_) {
            legacy = model_query::SoftwareModelQuery::instruction_at(query_context(), address);
            std::shared_lock lock(mutex_);
            const auto found = instruction_sequences_.find(address);
            if (found != instruction_sequences_.end())
                legacy_sequence = found->second;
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
        if (lookup->candidates.empty())
            return legacy;
        const auto selected = std::ranges::max_element(
            lookup->candidates, {}, &core::contracts::ListingQueryRecord::publication_sequence);
        return legacy && legacy_sequence >= selected->publication_sequence
                   ? legacy
                   : std::optional<core::Instruction>{selected->instruction};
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
                if (pinned_entity_query_)
                    return std::nullopt;
            } else if (*selected) {
                auto decoded = decode_entity_row<core::Instruction>(
                    **selected, [](const auto& model) { return model.instructions(); });
                if (!decoded) {
                    log_entity_query_failure("instruction_with_pcode_at_decode", decoded.error());
                    if (pinned_entity_query_)
                        return std::nullopt;
                } else {
                    legacy_sequence = (**selected).global_sequence;
                    legacy = std::move(*decoded);
                }
            }
        } else if (!pinned_entity_query_) {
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
                result.candidates.push_back(core::contracts::ListingQueryRecord{
                    *legacy, {}, legacy->provenance, legacy->provenance, legacy->key.entity.value(),
                    current_revision().value});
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
                if (pinned_entity_query_)
                    return std::nullopt;
            } else if (!*selected) {
                // Compact migration imports intentionally avoid one event per function, so the event index cannot
                // resolve a direct tail-call target until this query consults the bounded imported function family.
                if (pinned_entity_query_) {
                    auto migrated = migration_function_at(**query, address);
                    if (!migrated) {
                        log_entity_query_failure("function_at_migration", migrated.error());
                        return std::nullopt;
                    }
                    return std::move(*migrated);
                }
                return std::nullopt;
            } else {
                auto decoded = decode_entity_row<core::FunctionSnapshot>(
                    **selected, [](const auto& model) { return model.functions(); });
                if (decoded)
                    return std::move(*decoded);
                log_entity_query_failure("function_at_decode", decoded.error());
                if (pinned_entity_query_)
                    return std::nullopt;
            }
        }
        return model_query::SoftwareModelQuery::function_at(query_context(), address);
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
                if (pinned_entity_query_)
                    return std::unexpected(event.error());
            } else if (!*event) {
                if (pinned_entity_query_) {
                    const auto imported = (*query)->migration_entity_by_source_id("function", entity_id);
                    if (!imported)
                        return std::unexpected(imported.error());
                    if (imported->has_value()) {
                        const auto& [format_id, entity] = imported->value();
                        auto decoded = decode_migration_function(entity, format_id);
                        if (!decoded)
                            return std::unexpected(decoded.error());
                        return std::optional<core::FunctionSnapshot>{std::move(*decoded)};
                    }
                    return std::optional<core::FunctionSnapshot>{};
                }
                return std::optional<core::FunctionSnapshot>{};
            } else {
                auto decoded = decode_function_entity_row(**event);
                if (decoded)
                    return std::optional<core::FunctionSnapshot>{std::move(*decoded)};
                log_entity_query_failure("function_by_identity_decode", decoded.error());
                if (pinned_entity_query_)
                    return std::unexpected(decoded.error());
            }
        }
        return model_query::SoftwareModelQuery::function_by_identity(query_context(), entity_id);
    }

    /// Resolves one bounded set of function navigation metadata from batched current and migration indices.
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
                    result.push_back({function->key.entity, function->name, function->key.entry});
            }
            std::ranges::sort(result, {}, [](const auto& metadata) { return metadata.identity.value(); });
            span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(result.size()));
            span.result(result.empty() ? "empty" : "loaded_in_memory");
            return result;
        }

        std::unordered_set<std::string> resolved;
        resolved.reserve(identities.size());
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
                auto function = decode_function_entity_row(event);
                if (!function) {
                    log_entity_query_failure("function_metadata_by_identity_decode", function.error());
                    span.fail(function.error(), "decode_function_batch");
                    return std::unexpected(function.error());
                }
                resolved.insert(event.aggregate_id);
                result.push_back({function->key.entity, function->name, function->key.entry});
            }

            std::vector<std::string> missing;
            missing.reserve(count);
            for (const auto& entity_id : batch)
                if (!resolved.contains(entity_id))
                    missing.push_back(entity_id);
            if (missing.empty())
                continue;
            const auto migration = (*query)->migration_entities_by_source_ids("function", missing);
            if (!migration) {
                log_entity_query_failure("function_metadata_migration_fallback", migration.error());
                span.fail(migration.error(), "select_migration_batch");
                return std::unexpected(migration.error());
            }
            for (const auto& entity : migration->entities) {
                auto function = decode_migration_function(entity, migration->format_id);
                if (!function) {
                    span.fail(function.error(), "decode_migration_function");
                    return std::unexpected(function.error());
                }
                resolved.insert(entity.source_id);
                result.push_back({function->key.entity, function->name, function->key.entry});
            }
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
            auto decoded = decode_entity_row<core::FunctionSnapshot>(event, [](const auto& model) {
                return model.functions();
            });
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

    /// Returns a copy of the function whose body contains an address.
    /// @param address Address to locate inside a function body.
    [[nodiscard]] std::optional<core::FunctionSnapshot> function_containing(core::Address address) const override {
        if (auto query = entity_query_handle(); query) {
            auto candidates = (*query)->functions_containing(address);
            if (!candidates) {
                log_entity_query_failure("function_containing", candidates.error());
                if (pinned_entity_query_)
                    return std::nullopt;
            } else {
                for (const auto& event : *candidates) {
                    auto decoded = decode_entity_row<core::FunctionSnapshot>(
                        event, [](const auto& model) { return model.functions(); });
                    if (!decoded) {
                        log_entity_query_failure("function_containing_decode", decoded.error());
                        if (pinned_entity_query_)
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
        return model_query::SoftwareModelQuery::function_containing(query_context(), address);
    }

    /// Returns all function snapshots in stable entry order, using large keyset pages for compact imports.
    /// @return Every current function in deterministic order; query failures are logged and yield an empty result.
    [[nodiscard]] std::vector<core::FunctionSnapshot> functions() const override {
        if (auto entity_query = entity_query_handle(); entity_query) {
            std::vector<core::FunctionSnapshot> imported_functions;
            std::string after_source_id;
            std::optional<std::size_t> expected_total;
            std::optional<std::string> expected_import_id;
            std::optional<std::string> expected_format_id;
            std::size_t consumed{};

            while (!expected_total || consumed < *expected_total) {
                auto page = (*entity_query)->migration_entity_page_after_source_id(
                    "function", after_source_id, core::contracts::maximum_migration_entity_page_size);
                if (!page) {
                    log_entity_query_failure("functions_migration_keyset", page.error());
                    return {};
                }
                if (page->format_id.empty()) {
                    if (page->total_count != 0U || !page->entities.empty() || consumed != 0U) {
                        log_entity_query_failure(
                            "functions_migration_keyset", core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "The imported function keyset lost its migration identity"));
                        return {};
                    }
                    return read_all_enumeration_rows<core::FunctionSnapshot>(
                        core::contracts::ProjectModelEnumerationKind::functions, "functions");
                }
                if (page->kind != "function" || page->import_id.empty() ||
                    page->after_source_id != after_source_id ||
                    (expected_total && page->total_count != *expected_total) ||
                    (expected_import_id && page->import_id != *expected_import_id) ||
                    (expected_format_id && page->format_id != *expected_format_id)) {
                    log_entity_query_failure(
                        "functions_migration_keyset", core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "The imported function keyset changed its family, cursor, or snapshot metadata"));
                    return {};
                }
                expected_total = page->total_count;
                expected_import_id = page->import_id;
                expected_format_id = page->format_id;
                imported_functions.reserve(*expected_total);
                if (page->entities.empty()) {
                    if (consumed == *expected_total)
                        break;
                    log_entity_query_failure(
                        "functions_migration_keyset", core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "The imported function keyset ended before its declared family total"));
                    return {};
                }
                if (page->entities.size() > *expected_total - consumed) {
                    log_entity_query_failure(
                        "functions_migration_keyset", core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "The imported function keyset exceeded its declared family total"));
                    return {};
                }
                for (const auto& entity : page->entities) {
                    if (entity.kind != "function" || entity.source_id.empty() || entity.source_id <= after_source_id) {
                        log_entity_query_failure(
                            "functions_migration_keyset", core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "The imported function keyset contains a duplicate or unordered identity"));
                        return {};
                    }
                    auto function = decode_migration_function(entity, page->format_id);
                    if (!function) {
                        log_entity_query_failure("functions_migration_keyset_decode", function.error());
                        return {};
                    }
                    after_source_id = entity.source_id;
                    imported_functions.push_back(std::move(*function));
                }
                consumed += page->entities.size();
            }
            if (expected_format_id) {
                if (imported_functions.size() != *expected_total) {
                    log_entity_query_failure(
                        "functions_migration_keyset", core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "The imported function keyset did not return its declared family total"));
                    return {};
                }
                return imported_functions;
            }
        }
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
        std::map<core::Address, std::pair<std::uint64_t, core::Instruction>> selected;
        bool query_succeeded = true;
        if (auto entity_query = entity_query_handle(); entity_query) {
            std::size_t offset{};
            while (true) {
                auto page = (*entity_query)->page(core::contracts::ProjectModelEnumerationKind::instructions, offset,
                                                  core::contracts::maximum_project_model_enumeration_page_size);
                if (!page) {
                    log_entity_query_failure("instructions", page.error());
                    query_succeeded = false;
                    break;
                }
                for (const auto& event : page->events) {
                    auto decoded = decode_entity_row<core::Instruction>(
                        event, [](const auto& model) { return model.instructions(); });
                    if (!decoded) {
                        log_entity_query_failure("instructions_decode", decoded.error());
                        query_succeeded = false;
                        break;
                    }
                    selected[decoded->key.address] = {event.global_sequence, std::move(*decoded)};
                }
                if (!query_succeeded || page->events.empty() ||
                    offset + page->events.size() >= page->total_count)
                    break;
                offset += page->events.size();
            }
        } else if (pinned_entity_query_) {
            log_entity_query_failure(
                "instructions", core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                    "Pinned SQLite entity query is unavailable"));
            query_succeeded = false;
        } else {
            std::shared_lock lock(mutex_);
            for (const auto& [address, instruction] : instructions_) {
                const auto sequence = instruction_sequences_.find(address);
                selected.emplace(address, std::pair{sequence == instruction_sequences_.end() ? 0U : sequence->second,
                                                    instruction});
            }
        }
        auto query = listing_query_handle();
        if (!query) {
            log_listing_query_failure("instructions", query.error());
            query_succeeded = false;
        } else {
            // A one-pass storage scan loads each dense scope once while this canonical compatibility vector is built.
            const auto scanned = (*query)->for_each_candidate(
                [&selected](core::contracts::ListingQueryRecord&& record) -> core::Result<void> {
                    auto& current = selected[record.instruction.key.address];
                    // The chunk publication sequence decides whether a candidate supersedes a legacy row or an older
                    // alternative at the same address.
                    if (record.publication_sequence >= current.first)
                        current = {record.publication_sequence, std::move(record.instruction)};
                    return {};
                });
            if (!scanned) {
                log_listing_query_failure("instructions", scanned.error());
                query_succeeded = false;
            }
        }
        std::vector<core::Instruction> result;
        result.reserve(selected.size());
        for (auto& [address, value] : selected) {
            static_cast<void>(address);
            result.push_back(std::move(value.second));
        }
        span.attribute("recode.projection.listing.materialized_instruction_count",
                       static_cast<std::int64_t>(result.size()));
        span.result(query_succeeded ? "chunk_candidates_materialized" : "materialized_with_query_failure");
        return result;
    }

    /// Copies only instructions within the requested normalized ranges under one projection lock.
    /// @param ranges Address ranges that bound the operation.
    [[nodiscard]] std::vector<core::Instruction> instructions_in(const core::AddressRangeSet& ranges) const override {
        if (!reference_store_)
            return model_query::SoftwareModelQuery::instructions_in(query_context(), ranges);
        std::map<core::Address, std::pair<std::uint64_t, core::Instruction>> selected;
        if (auto entity_query = entity_query_handle(); entity_query) {
            if (!ranges.ranges().empty()) {
                std::size_t offset{};
                while (true) {
                    auto page = (*entity_query)->instruction_ranges_page(
                        ranges.ranges(), offset, core::contracts::maximum_project_model_enumeration_page_size);
                    if (!page) {
                        log_entity_query_failure("instructions_in", page.error());
                        break;
                    }
                    for (const auto& event : page->events) {
                        auto decoded = decode_entity_row<core::Instruction>(
                            event, [](const auto& model) { return model.instructions(); });
                        if (!decoded) {
                            log_entity_query_failure("instructions_in_decode", decoded.error());
                            break;
                        }
                        selected[decoded->key.address] = {event.global_sequence, std::move(*decoded)};
                    }
                    if (page->events.empty() || offset + page->events.size() >= page->total_count)
                        break;
                    offset += page->events.size();
                }
            }
        } else if (!pinned_entity_query_) {
            std::shared_lock lock(mutex_);
            // Seek directly to each normalized range so one function query does not scan every legacy instruction
            // retained in a large project-wide map.
            for (const auto& range : ranges.ranges()) {
                auto instruction = instructions_.lower_bound(range.start);
                while (instruction != instructions_.end() && instruction->first.space == range.start.space &&
                       instruction->first.offset <= range.end.offset) {
                    const auto sequence = instruction_sequences_.find(instruction->first);
                    selected.emplace(instruction->first,
                                     std::pair{sequence == instruction_sequences_.end() ? 0U : sequence->second,
                                               instruction->second});
                    ++instruction;
                }
            }
        } else {
            log_entity_query_failure(
                "instructions_in", core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                       "Pinned SQLite entity query is unavailable"));
        }
        auto query = listing_query_handle();
        if (!query) {
            log_listing_query_failure("instructions_in", query.error());
        } else {
            for (const auto& range : ranges.ranges()) {
                core::contracts::ListingQueryRange request{range.start.space, range.start.offset, range.end.offset, 0U,
                                                            core::contracts::maximum_listing_query_page_size,
                                                            core::contracts::ListingQueryDirection::forward};
                while (true) {
                    auto page = (*query)->range_page(request);
                    if (!page) {
                        log_listing_query_failure("instructions_in", page.error());
                        break;
                    }
                    for (auto& record : page->records) {
                        auto& current = selected[record.instruction.key.address];
                        if (record.publication_sequence >= current.first)
                            current = {record.publication_sequence, std::move(record.instruction)};
                    }
                    request.offset += page->records.size();
                    if (!page->has_more || page->records.empty())
                        break;
                }
            }
        }
        std::vector<core::Instruction> result;
        result.reserve(selected.size());
        for (auto& [address, value] : selected) {
            static_cast<void>(address);
            result.push_back(std::move(value.second));
        }
        return result;
    }

    /// Returns all current typed-data candidates without collapsing overlapping ranges.
    [[nodiscard]] std::vector<core::DataObject> data_objects() const override {
        return read_all_enumeration_rows<core::DataObject>(core::contracts::ProjectModelEnumerationKind::data_objects,
                                                           "data_objects");
    }

    /// Resolves only selected typed-data roots whose starts occur on one bounded Listing page.
    /// @param addresses Distinct or repeated addresses from a single Listing page.
    /// @return Unique address-ordered selected objects, or a projection/storage diagnostic.
    [[nodiscard]] core::Result<std::vector<core::DataObject>>
    data_objects_starting_at(std::span<const core::Address> addresses) const override {
        if (addresses.size() > core::contracts::maximum_listing_query_page_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Typed-data root lookup cannot exceed one bounded Listing page"));
        if (addresses.empty())
            return std::vector<core::DataObject>{};

        if (auto entity_query = entity_query_handle(); entity_query) {
            auto events = (*entity_query)->data_objects_starting_at(addresses);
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
        if (pinned_entity_query_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Pinned typed-data root query is unavailable for the selected SQLite revision"));

        // The in-memory provider is a small deterministic test/fallback model; production performs indexed SQL lookup.
        std::set<core::Address> requested(addresses.begin(), addresses.end());
        std::map<core::EntityId, core::DataObject> selected;
        std::shared_lock lock(mutex_);
        for (const auto& [id, data] : data_objects_) {
            static_cast<void>(id);
            if (data.selection == core::CandidateSelectionState::selected &&
                data.type_state == core::FactState::present && requested.contains(data.range.start))
                selected.try_emplace(data.id, data);
        }
        std::vector<core::DataObject> rows;
        rows.reserve(selected.size());
        for (auto& [id, data] : selected) {
            static_cast<void>(id);
            rows.push_back(std::move(data));
        }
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
    /// @note On storage failure this compatibility method logs the failure and returns an empty vector; prefer a checked
    /// page query when the caller must distinguish a database failure from an empty reference set.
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

    /// Returns all symbols in stable entity order, using indexed keyset pages for compact imports.
    /// @return Every current symbol; a query or decode failure is logged and yields an empty result.
    [[nodiscard]] std::vector<core::Symbol> symbols() const override {
        if (auto entity_query = entity_query_handle(); entity_query) {
            std::vector<core::Symbol> imported_symbols;
            std::string after_source_id;
            std::optional<std::size_t> expected_total;
            std::optional<std::string> expected_import_id;
            std::optional<std::string> expected_format_id;
            std::size_t consumed{};

            while (!expected_total || consumed < *expected_total) {
                auto page = (*entity_query)->migration_entity_page_after_source_id(
                    "symbol", after_source_id, core::contracts::maximum_migration_entity_page_size);
                if (!page) {
                    log_entity_query_failure("symbols_migration_keyset", page.error());
                    return {};
                }
                if (page->format_id.empty()) {
                    if (page->total_count != 0U || !page->entities.empty() || consumed != 0U) {
                        log_entity_query_failure(
                            "symbols_migration_keyset", core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "The imported symbol keyset lost its migration identity"));
                        return {};
                    }
                    return read_all_enumeration_rows<core::Symbol>(
                        core::contracts::ProjectModelEnumerationKind::symbols, "symbols");
                }
                if (page->kind != "symbol" || page->import_id.empty() ||
                    page->after_source_id != after_source_id ||
                    (expected_total && page->total_count != *expected_total) ||
                    (expected_import_id && page->import_id != *expected_import_id) ||
                    (expected_format_id && page->format_id != *expected_format_id)) {
                    log_entity_query_failure(
                        "symbols_migration_keyset", core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "The imported symbol keyset changed its family, cursor, or snapshot metadata"));
                    return {};
                }
                expected_total = page->total_count;
                expected_import_id = page->import_id;
                expected_format_id = page->format_id;
                imported_symbols.reserve(*expected_total);
                if (page->entities.empty()) {
                    if (consumed == *expected_total)
                        break;
                    log_entity_query_failure(
                        "symbols_migration_keyset", core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "The imported symbol keyset ended before its declared family total"));
                    return {};
                }
                if (page->entities.size() > *expected_total - consumed) {
                    log_entity_query_failure(
                        "symbols_migration_keyset", core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "The imported symbol keyset exceeded its declared family total"));
                    return {};
                }
                for (const auto& entity : page->entities) {
                    if (entity.kind != "symbol" || entity.source_id.empty() || entity.source_id <= after_source_id) {
                        log_entity_query_failure(
                            "symbols_migration_keyset", core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "The imported symbol keyset contains a duplicate or unordered identity"));
                        return {};
                    }
                    nlohmann::json payload;
                    try {
                        payload = nlohmann::json::parse(entity.payload_json);
                    } catch (const nlohmann::json::exception&) {
                        log_entity_query_failure(
                            "symbols_migration_keyset_decode", core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "An imported symbol keyset record contains malformed JSON"));
                        return {};
                    }
                    auto symbol = decode_migration_symbol(entity.source_id, payload);
                    if (!symbol) {
                        log_entity_query_failure("symbols_migration_keyset_decode", symbol.error());
                        return {};
                    }
                    after_source_id = entity.source_id;
                    imported_symbols.push_back(std::move(*symbol));
                }
                consumed += page->entities.size();
            }
            if (expected_format_id) {
                if (imported_symbols.size() != *expected_total) {
                    log_entity_query_failure(
                        "symbols_migration_keyset", core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "The imported symbol keyset did not return its declared family total"));
                    return {};
                }
                return imported_symbols;
            }
        }
        return read_all_enumeration_rows<core::Symbol>(core::contracts::ProjectModelEnumerationKind::symbols,
                                                       "symbols");
    }

    /// Resolves one stable symbol row through the current entity-event index when the pinned query supports it.
    /// @param id Stable symbol entity identity from a data reference or dependency root.
    /// @return Matching row, no value when absent, or the projection fallback when the indexed reader is unavailable.
    [[nodiscard]] std::optional<core::Symbol> symbol_by_identity(std::string_view id) const override {
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto event = (*entity_query)->entity_event(core::contracts::ProjectModelEnumerationKind::symbols, id);
            if (!event) {
                log_entity_query_failure("symbol_by_identity", event.error());
                if (pinned_entity_query_)
                    return std::nullopt;
            } else if (*event) {
                auto decoded = decode_entity_row<core::Symbol>(
                    **event, [](const auto& model) { return model.symbols(); });
                if (decoded)
                    return std::move(*decoded);
                log_entity_query_failure("symbol_by_identity_decode", decoded.error());
                if (pinned_entity_query_)
                    return std::nullopt;
            } else {
                return std::nullopt;
            }
        }
        const auto current = model_query::SoftwareModelQuery::symbols(query_context());
        const auto found = std::ranges::find(current, id, [](const auto& symbol) { return symbol.id.value(); });
        return found == current.end() ? std::nullopt : std::optional<core::Symbol>{*found};
    }

    /// Returns all mapped regions in stable entity order.
    [[nodiscard]] std::vector<core::MemoryRegion> memory_regions() const override {
        return read_all_enumeration_rows<core::MemoryRegion>(
            core::contracts::ProjectModelEnumerationKind::memory_regions, "memory_regions");
    }

    /// Returns all canonical data types in deterministic stable-ID order.
    [[nodiscard]] std::vector<core::DataTypeDescriptor> data_types() const override {
        return read_all_enumeration_rows<core::DataTypeDescriptor>(
            core::contracts::ProjectModelEnumerationKind::data_types, "data_types");
    }

    /// Returns one canonical data type by stable identity.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] std::optional<core::DataTypeDescriptor> data_type(std::string_view id) const override {
        if (auto entity_query = entity_query_handle(); entity_query) {
            auto event = (*entity_query)->entity_event(core::contracts::ProjectModelEnumerationKind::data_types, id);
            if (!event) {
                log_entity_query_failure("data_type", event.error());
                if (pinned_entity_query_)
                    return std::nullopt;
            } else if (*event) {
                auto decoded = decode_entity_row<core::DataTypeDescriptor>(
                    **event, [](const auto& model) { return model.data_types(); });
                if (decoded)
                    return std::move(*decoded);
                log_entity_query_failure("data_type_decode", decoded.error());
                if (pinned_entity_query_)
                    return std::nullopt;
            } else {
                // Field and signature rendering resolves many IDs while listing a type catalog. An indexed lookup
                // prevents each resolution from re-decoding all imported descriptors and turning that listing quadratic.
                auto imported = (*entity_query)->migration_entity_by_model_id("data_type", id);
                if (!imported) {
                    log_entity_query_failure("data_type_migration_lookup", imported.error());
                    if (pinned_entity_query_)
                        return std::nullopt;
                } else if (*imported) {
                    nlohmann::json payload;
                    try {
                        payload = nlohmann::json::parse((**imported).payload_json);
                    } catch (const nlohmann::json::exception&) {
                        log_entity_query_failure(
                            "data_type_migration_json",
                            core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "A migrated datatype payload contains malformed JSON"));
                        return std::nullopt;
                    }
                    const auto model = payload.find("model");
                    if (model == payload.end()) {
                        log_entity_query_failure(
                            "data_type_migration_model",
                            core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "A migrated datatype payload has no normalized descriptor"));
                        return std::nullopt;
                    }
                    auto decoded = decode_migration_data_type(*model);
                    if (decoded)
                        return std::move(*decoded);
                    log_entity_query_failure("data_type_migration_decode", decoded.error());
                    return std::nullopt;
                }
            }
        }
        return model_query::SoftwareModelQuery::data_type(query_context(), id);
    }

    /// Returns all generated type-file bindings in deterministic path order.
    [[nodiscard]] std::vector<core::DataTypeFileBinding> data_type_files() const override {
        return read_all_enumeration_rows<core::DataTypeFileBinding>(
            core::contracts::ProjectModelEnumerationKind::data_type_files, "data_type_files");
    }

    /// Resolves one generated type-file binding by stable identity through the current entity index.
    /// @param id Stable identity of the generated header binding selected by a type descriptor.
    /// @return The verified current binding, no value when absent, or an index/history/decode diagnostic.
    [[nodiscard]] core::Result<std::optional<core::DataTypeFileBinding>>
    data_type_file(std::string_view id) const override {
        if (id.empty() || id.size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model type-file identity is outside its supported bounds"));
        const auto entity_query = entity_query_handle();
        if (!entity_query)
            return std::unexpected(entity_query.error());
        auto event = (*entity_query)->entity_event(core::contracts::ProjectModelEnumerationKind::data_type_files, id);
        if (!event) {
            log_entity_query_failure("data_type_file", event.error());
            return std::unexpected(event.error());
        }
        if (!*event) {
            // Migration headers are immutable snapshot models rather than TypeFileStateChanged events, so consult the
            // provider-neutral family only after the native identity index confirms no edited file exists.
            auto imported = (*entity_query)->migration_entity_by_model_id("data_type_file", id);
            if (!imported) {
                log_entity_query_failure("data_type_file_migration_lookup", imported.error());
                return std::unexpected(imported.error());
            }
            if (!*imported)
                return std::optional<core::DataTypeFileBinding>{};
            auto decoded = decode_migration_data_type_file(**imported);
            if (!decoded) {
                log_entity_query_failure("data_type_file_migration_decode", decoded.error());
                return std::unexpected(decoded.error());
            }
            if (decoded->id != id)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Migration type-file identity lookup returned a binding outside the requested identity"));
            return std::optional<core::DataTypeFileBinding>{std::move(*decoded)};
        }
        auto decoded = decode_entity_row<core::DataTypeFileBinding>(
            **event, [](const auto& model) { return model.data_type_files(); });
        if (!decoded) {
            log_entity_query_failure("data_type_file_decode", decoded.error());
            return std::unexpected(decoded.error());
        }
        if (decoded->id != id)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Type-file identity index returned a binding outside the requested identity"));
        return std::optional<core::DataTypeFileBinding>{std::move(*decoded)};
    }

    /// Resolves one generated type-file binding through the indexed SQLite path lookup.
    /// @param relative_path Canonical project-relative header path selected by Global Search.
    /// @return The current binding, no value for an unbound path, or a storage/event diagnostic.
    [[nodiscard]] core::Result<std::optional<core::DataTypeFileBinding>>
    data_type_file_by_path(std::string_view relative_path) const override {
        if (relative_path.empty() || relative_path.size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project-model type-file path is outside its supported bounds"));
        const auto entity_query = entity_query_handle();
        if (!entity_query)
            return std::unexpected(entity_query.error());
        auto event = (*entity_query)->type_file_by_path(relative_path);
        if (!event) {
            log_entity_query_failure("data_type_file_by_path", event.error());
            return std::unexpected(event.error());
        }
        if (!*event) {
            // The SQLite path index covers native type-file events; immutable migration headers are resolved from
            // their compact family page, which is small compared with the imported descriptor collection.
            std::optional<core::DataTypeFileBinding> match;
            const auto scanned = for_each_migration_data_type_file(
                **entity_query, [&](const auto& entity) -> core::Result<void> {
                    auto decoded = decode_migration_data_type_file(entity);
                    if (!decoded)
                        return std::unexpected(decoded.error());
                    if (decoded->relative_path != relative_path)
                        return {};
                    if (match)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "Migration type-file path is bound to more than one model"));
                    match = std::move(*decoded);
                    return {};
                });
            if (!scanned) {
                log_entity_query_failure("data_type_file_path_migration_lookup", scanned.error());
                return std::unexpected(scanned.error());
            }
            if (match)
                return match;
            return std::optional<core::DataTypeFileBinding>{};
        }
        auto decoded = decode_entity_row<core::DataTypeFileBinding>(
            **event, [](const auto& model) { return model.data_type_files(); });
        if (!decoded) {
            log_entity_query_failure("data_type_file_by_path_decode", decoded.error());
            return std::unexpected(decoded.error());
        }
        if (decoded->relative_path != relative_path)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Type-file path index returned a binding outside the requested canonical path"));
        return std::optional<core::DataTypeFileBinding>{std::move(*decoded)};
    }

    /// Resolves only the generated-header memberships required by selected source descriptors.
    /// @param type_ids Type identities whose generated include paths are needed by the renderer.
    /// @return Indexed current type-to-header mappings, or an argument, storage, or integrity diagnostic.
    [[nodiscard]] core::Result<std::vector<core::contracts::ProjectModelTypeFilePath>>
    data_type_file_paths_for_types(std::span<const std::string> type_ids) const override {
        if (type_ids.size() > core::contracts::maximum_project_model_type_file_path_lookup_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Project-model generated-header lookup exceeds its supported type-identity bound"));
        const auto entity_query = entity_query_handle();
        if (!entity_query)
            return std::unexpected(entity_query.error());
        auto paths = (*entity_query)->type_file_paths_for_types(type_ids);
        if (!paths) {
            log_entity_query_failure("data_type_file_paths_for_types", paths.error());
            return std::unexpected(paths.error());
        }
        std::set<std::pair<std::string, std::string>> present;
        for (const auto& path : *paths)
            present.emplace(path.type_id, path.relative_path);
        const auto scanned = for_each_migration_data_type_file(
            **entity_query, [&](const auto& entity) -> core::Result<void> {
                auto binding = decode_migration_data_type_file(entity);
                if (!binding)
                    return std::unexpected(binding.error());
                for (const auto& type_id : binding->type_ids) {
                    if (std::ranges::find(type_ids, type_id) == type_ids.end() ||
                        !present.emplace(type_id, binding->relative_path).second)
                        continue;
                    if (paths->size() >= core::contracts::maximum_project_model_type_file_path_lookup_count)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "Migration type-file memberships exceed the bounded lookup result size"));
                    paths->push_back(core::contracts::ProjectModelTypeFilePath{type_id, binding->relative_path});
                }
                return {};
            });
        if (!scanned) {
            log_entity_query_failure("data_type_file_membership_migration_lookup", scanned.error());
            return std::unexpected(scanned.error());
        }
        std::ranges::sort(*paths, [](const auto& left, const auto& right) {
            return std::tie(left.type_id, left.relative_path) < std::tie(right.type_id, right.relative_path);
        });
        return paths;
    }

    /// Returns the currently replayed chunk scopes owned by one producer/candidate for rerun invalidation.
    /// @param owner Address-space, module, producer, and candidate identity from the next publication.
    /// @return Stable ascending scope starts currently represented by this owner.
    [[nodiscard]] std::vector<std::uint64_t> listing_chunk_scopes(const listing::ListingChunkScopeOwner& owner) const {
        std::shared_lock lock(mutex_);
        const auto found = listing_chunk_scopes_.find(owner);
        if (found == listing_chunk_scopes_.end())
            return {};
        return {found->second.begin(), found->second.end()};
    }

private:
    /// Searches compactly stored migrated global symbols while retaining only one bounded result page.
    /// @param entity_query Pinned SQLite reader that owns the durable migration snapshot rows.
    /// @param request Literal query, global/all filter, continuation cursor, and per-group page limit.
    /// @return Exact global match count and bounded stable rows, or a snapshot/query integrity diagnostic.
    [[nodiscard]] static core::Result<core::contracts::ProjectModelSymbolTextSearchPage>
    migration_symbol_text_search_page(
        recode::runtime::storage::SqliteEntityQuery& entity_query,
        const core::contracts::ProjectModelSymbolTextSearchRequest& request) {
        using Page = core::contracts::ProjectModelSymbolTextSearchPage;
        using Match = core::contracts::ProjectModelSymbolTextSearchMatch;
        Page page;
        const auto first = entity_query.migration_entity_page_after_source_id(
            "symbol", {}, core::contracts::maximum_migration_entity_page_size);
        if (!first)
            return std::unexpected(first.error());
        if (first->total_count == 0U || first->format_id.empty())
            return page;

        const auto lower = [](std::string value) {
            for (auto& character : value)
                character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
            return value;
        };
        const auto query = lower(request.query);
        std::map<std::pair<std::string, std::uint64_t>, Match> locations;
        std::string after_source_id;
        std::size_t consumed{};
        while (consumed < first->total_count) {
            auto selected = consumed == 0U ? core::Result<core::contracts::MigrationEntityKeysetPage>{*first}
                                           : entity_query.migration_entity_page_after_source_id(
                                                 "symbol", after_source_id,
                                                 core::contracts::maximum_migration_entity_page_size);
            if (!selected)
                return std::unexpected(selected.error());
            if (selected->kind != "symbol" || selected->import_id != first->import_id ||
                selected->format_id != first->format_id || selected->total_count != first->total_count ||
                selected->after_source_id != after_source_id || selected->entities.empty() ||
                selected->entities.size() > first->total_count - consumed)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migrated symbol keyset disagrees with its manifest"));
            for (const auto& entity : selected->entities) {
                if (entity.kind != "symbol" || entity.source_id.empty() || entity.source_id <= after_source_id)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated symbol keyset has an invalid cursor order"));
                after_source_id = entity.source_id;
                nlohmann::json payload;
                try {
                    payload = nlohmann::json::parse(entity.payload_json);
                } catch (const nlohmann::json::exception&) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated symbol record contains malformed JSON"));
                }
                if (!payload.is_object())
                    continue;
                const auto symbol_type = payload.value("symbol_type", std::string{});
                if (symbol_type != "GLOBAL_VAR" && symbol_type != "LABEL")
                    continue;
                auto symbol = decode_migration_symbol(entity.source_id, payload);
                if (!symbol)
                    return std::unexpected(symbol.error());
                if (!symbol->address)
                    continue;
                const auto address_text = payload.value("address", std::string{});
                const auto searchable = lower(symbol->name + " " + symbol->namespace_name + " " +
                                              entity.source_id + " " + address_text);
                if (!query.empty() && searchable.find(query) == std::string::npos)
                    continue;
                Match match{entity.source_id, symbol->name, symbol->address, "global", "globals", 0U};
                const auto key = std::pair{symbol->address->space.name(), symbol->address->offset};
                const auto existing = locations.find(key);
                if (existing == locations.end() || (!existing->second.entity_id.empty() && symbol->primary))
                    locations.insert_or_assign(key, std::move(match));
            }
            consumed += selected->entities.size();
        }

        std::vector<Match> ordered;
        ordered.reserve(locations.size());
        for (auto& [address, match] : locations) {
            static_cast<void>(address);
            ordered.push_back(std::move(match));
        }
        std::ranges::sort(ordered, {}, &Match::entity_id);
        page.category_counts.emplace("globals", ordered.size());
        if (request.cursor_last_modified_at && *request.cursor_last_modified_at != 0U)
            return page;
        const auto visible_group_requested = request.page_category.empty() || request.page_category == "globals";
        if (visible_group_requested) {
            auto begin = ordered.begin();
            if (request.cursor_last_modified_at)
                begin = std::upper_bound(begin, ordered.end(), request.cursor_entity_id,
                                         [](std::string_view id, const Match& match) {
                                             return id < match.entity_id;
                                         });
            const auto remaining = static_cast<std::size_t>(ordered.end() - begin);
            const auto end = begin + static_cast<std::ptrdiff_t>(std::min(request.limit, remaining));
            page.rows.insert(page.rows.end(), std::make_move_iterator(begin), std::make_move_iterator(end));
        }
        return page;
    }

    /// Searches the normalized datatype family when compact migration imports have no native type-event index rows.
    /// @param entity_query Revision-pinned SQLite reader that owns the imported type and generated-file records.
    /// @param request Literal query, result grouping, cursor, category selection, and bounded per-group limit.
    /// @return Exact category counts and bounded matching descriptors, or a snapshot-integrity diagnostic.
    [[nodiscard]] static core::Result<core::contracts::ProjectModelTypeTextSearchPage>
    migration_type_text_search_page(
        recode::runtime::storage::SqliteEntityQuery& entity_query,
        const core::contracts::ProjectModelTypeTextSearchRequest& request) {
        using Page = core::contracts::ProjectModelTypeTextSearchPage;
        using Match = core::contracts::ProjectModelTypeTextSearchMatch;
        struct Candidate final {
            /// Search identity and source path retained for one bounded result row.
            Match match;
            /// Shared parent descriptor retained only while one of its result rows remains on a result page.
            std::shared_ptr<const core::DataTypeDescriptor> type;
        };

        Page page;
        const auto first = entity_query.migration_entity_page("data_type", 0U, 64U);
        if (!first)
            return std::unexpected(first.error());
        if (first->total_count == 0U)
            return page;

        // Case-fold search text once per comparison while converting through unsigned bytes so high-bit input is safe.
        const auto lower = [](std::string_view value) {
            std::string result{value};
            for (auto& character : result)
                character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
            return result;
        };
        const auto query = lower(request.query);
        // Map persisted type kinds to the category tokens consumed by the frontend's type filter.
        const auto category_for_kind = [](core::DataTypeKind kind) -> std::string_view {
            switch (kind) {
                case core::DataTypeKind::pointer:
                    return "pointer";
                case core::DataTypeKind::array:
                    return "array";
                case core::DataTypeKind::structure:
                    return "struct";
                case core::DataTypeKind::union_type:
                    return "union";
                case core::DataTypeKind::enumeration:
                    return "enum";
                case core::DataTypeKind::typedef_type:
                    return "typedef";
                case core::DataTypeKind::function_definition:
                    return "function-signature";
                default:
                    return "primitive";
            }
        };
        // Field results share the types group unless the caller explicitly requests field-only search.
        const auto type_category = [](std::string_view category) {
            return category == "fields" ? std::string_view{"fields"} : std::string_view{"types"};
        };

        // Compact snapshots intentionally avoid synthesizing one event/index row for each imported type. Build only
        // the small name lookup required to preserve field searches by referenced-type name; descriptors remain
        // paged and only the requested result rows are retained below.
        std::unordered_map<std::string, std::string> type_names;
        for (std::size_t offset{}; offset < first->total_count; offset += 64U) {
            auto selected = offset == 0U ? core::Result<core::contracts::MigrationEntityPage>{*first}
                                         : entity_query.migration_entity_page("data_type", offset, 64U);
            if (!selected)
                return std::unexpected(selected.error());
            if (selected->kind != "data_type" || selected->offset != offset ||
                selected->total_count != first->total_count)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migrated datatype name page disagrees with its manifest"));
            for (const auto& entity : selected->entities) {
                nlohmann::json payload;
                try {
                    payload = nlohmann::json::parse(entity.payload_json);
                } catch (const nlohmann::json::exception&) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated datatype payload contains malformed JSON"));
                }
                const auto model = payload.find("model");
                if (!payload.is_object() || model == payload.end() || !model->is_object() ||
                    !model->contains("id") || !model->at("id").is_string() ||
                    !model->contains("name") || !model->at("name").is_string())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated datatype is missing its searchable identity"));
                const auto [existing, inserted] = type_names.emplace(
                    model->at("id").get<std::string>(), model->at("name").get<std::string>());
                if (!inserted)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        existing->second == model->at("name").get<std::string>()
                            ? "A migrated datatype identity is duplicated"
                            : "A migrated datatype identity has conflicting names"));
            }
        }

        std::unordered_map<std::string, std::string> file_paths;
        if (const auto files_read = for_each_migration_data_type_file(
                entity_query, [&](const auto& entity) -> core::Result<void> {
                    auto binding = decode_migration_data_type_file(entity);
                    if (!binding)
                        return std::unexpected(binding.error());
                    const auto [existing, inserted] = file_paths.emplace(binding->id, binding->relative_path);
                    if (!inserted && existing->second != binding->relative_path)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "A migrated datatype file identity has conflicting relative paths"));
                    return {};
                });
            !files_read)
            return std::unexpected(files_read.error());

        std::map<std::string, std::vector<Candidate>> candidates_by_group;
        // Keep page ordering deterministic and consistent with the native search index's recency/identity order.
        const auto candidate_precedes = [](const Candidate& left, const Candidate& right) {
            if (left.match.last_modified_at != right.match.last_modified_at)
                return left.match.last_modified_at > right.match.last_modified_at;
            return left.match.entity_id < right.match.entity_id;
        };
        // Count every category match, then retain only rows eligible for the requested page and cursor.
        const auto record_match = [&](std::string category, std::string result_id,
                                      const std::shared_ptr<const core::DataTypeDescriptor>& type,
                                      const std::string& relative_path) {
            const std::string group = request.filter == "types" ? category :
                                                               std::string{type_category(category)};
            ++page.category_counts[group];
            // Category counts describe the whole search even when this page selects just one group.
            if ((!request.page_category.empty() && request.page_category != group) ||
                (request.filter == "types" && request.category_filter != "all" &&
                 request.category_filter != category))
                return;
            // Apply the stable keyset cursor before considering rows for the bounded result page.
            if (request.cursor_last_modified_at &&
                (*request.cursor_last_modified_at > 0U ||
                 (*request.cursor_last_modified_at == 0U && result_id <= request.cursor_entity_id)))
                return;

            Candidate candidate{Match{std::move(result_id), type->id, std::move(category), relative_path, 0U}, type};
            auto& selected = candidates_by_group[group];
            const auto position = std::ranges::lower_bound(selected, candidate, candidate_precedes);
            // Keep at most the requested number of best matches per group so archive size cannot inflate results.
            if (position == selected.end() && selected.size() >= request.limit)
                return;
            selected.insert(position, std::move(candidate));
            if (selected.size() > request.limit)
                selected.pop_back();
        };
        // An empty query deliberately means browse all imported types, matching the native type-search contract.
        const auto matches_query = [&](std::string_view value) {
            return query.empty() || lower(value).find(query) != std::string::npos;
        };

        for (std::size_t offset{}; offset < first->total_count; offset += 64U) {
            auto selected = offset == 0U ? core::Result<core::contracts::MigrationEntityPage>{*first}
                                         : entity_query.migration_entity_page("data_type", offset, 64U);
            if (!selected)
                return std::unexpected(selected.error());
            if (selected->kind != "data_type" || selected->offset != offset ||
                selected->total_count != first->total_count)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migrated datatype page disagrees with its manifest"));
            for (const auto& entity : selected->entities) {
                nlohmann::json payload;
                try {
                    payload = nlohmann::json::parse(entity.payload_json);
                } catch (const nlohmann::json::exception&) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated datatype payload contains malformed JSON"));
                }
                const auto model = payload.find("model");
                if (!payload.is_object() || model == payload.end())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated datatype has no normalized model"));
                auto decoded = decode_migration_data_type(*model);
                if (!decoded)
                    return std::unexpected(decoded.error());
                auto type = std::make_shared<const core::DataTypeDescriptor>(std::move(*decoded));
                const auto file = file_paths.find(type->file_id);
                const auto relative_path = file != file_paths.end()
                                               ? file->second
                                               : !type->path.empty() ? type->path
                                                                     : "types/" + type->name + ".h";
                const auto kind = model->at("kind").get<std::string>();
                std::string type_text = type->id + " " + type->name + " " + type->namespace_name + " " +
                                        type->path + " " + type->comment + " " + kind + " " +
                                        std::to_string(type->size) + " types/ " + type->name + ".h " +
                                        relative_path + " " + std::to_string(type->fields.size());
                if (request.filter != "fields" && matches_query(type_text))
                    record_match(std::string{category_for_kind(type->kind)}, type->id, type, relative_path);

                if (request.filter == "types")
                    continue;
                for (const auto& field : type->fields) {
                    const auto referenced = type_names.find(field.type_id);
                    const auto referenced_name = referenced == type_names.end() ? std::string_view{} :
                                                                                  std::string_view{referenced->second};
                    const auto field_text = field.id + " " + field.name + " " + field.type_id + " " + field.comment +
                                            " " + type->id + " " + type->name + " " + type->namespace_name + " " +
                                            type->path + " " + relative_path + " " + std::string{referenced_name};
                    if (matches_query(field_text))
                        record_match("field", field.id, type, relative_path);
                }
            }
        }

        std::unordered_map<std::string, std::shared_ptr<const core::DataTypeDescriptor>> unique_types;
        for (auto& [group, selected] : candidates_by_group) {
            static_cast<void>(group);
            for (auto& candidate : selected) {
                if (unique_types.emplace(candidate.type->id, candidate.type).second)
                    page.types.push_back(*candidate.type);
                page.matches.push_back(std::move(candidate.match));
            }
        }
        return page;
    }

    /// Decodes one lossless imported function record into the shared snapshot consumed by project queries.
    /// @param entity Normalized migration row whose source ID remains the stable function identity.
    /// @param format_id Provider format that owns the saved function and signature facts.
    /// @return Function name, exact body ranges, ABI signature, and a stable external-space key when needed, or a
    /// corrupt-record diagnostic.
    [[nodiscard]] static core::Result<core::FunctionSnapshot> decode_migration_function(
        const core::contracts::MigrationEntity& entity, std::string_view format_id) {
        if (entity.kind != "function" || entity.source_id.empty() || format_id.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A migrated function row has no stable family identity"));
        nlohmann::json payload;
        try {
            payload = nlohmann::json::parse(entity.payload_json);
        } catch (const nlohmann::json::exception&) {
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A migrated function payload contains malformed JSON"));
        }
        if (!payload.is_object() || !payload.contains("name") || !payload["name"].is_string() ||
            payload["name"].get_ref<const std::string&>().empty() || !payload.contains("entry") ||
            !payload["entry"].is_string() || !payload.contains("namespace") ||
            !payload["namespace"].is_string() || !payload.contains("body_ranges") ||
            !payload["body_ranges"].is_array())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A migrated function is missing its name, entry, or body ranges"));
        bool external_function{};
        if (const auto external = payload.find("external"); external != payload.end()) {
            if (!external->is_boolean())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migrated function external flag is invalid"));
            external_function = external->get<bool>();
        }
        const auto entry = parse_migration_function_entry_address(
            payload["entry"].get_ref<const std::string&>(), external_function);
        if (!entry)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "A migrated function entry is neither a mapped address nor a valid external Ghidra key"));

        core::FunctionSnapshot function;
        function.key = core::FunctionKey{core::EntityId{entity.source_id}, *entry};
        function.name = payload["name"].get<std::string>();
        function.namespace_name = payload["namespace"].get<std::string>();
        function.source = std::string{format_id};
        function.analysis_status = "migrated";
        if (payload.contains("external")) {
            function.external = external_function;
            function.external_state = core::FactState::present;
        }
        const auto read_flag = [&](std::string_view key, bool& target) -> core::Result<void> {
            const auto value = payload.find(std::string{key});
            if (value == payload.end())
                return {};
            if (!value->is_boolean())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migrated function ABI flag is invalid"));
            target = value->get<bool>();
            return {};
        };
        if (const auto read = read_flag("no_return", function.no_return); !read)
            return std::unexpected(read.error());

        // The normalized GZF body map stores inclusive endpoints, matching the core range contract exactly.
        for (const auto& value : payload["body_ranges"]) {
            if (!value.is_object() || !value.contains("start") || !value["start"].is_string() ||
                !value.contains("end") || !value["end"].is_string())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migrated function body range is malformed"));
            const auto start = parse_migration_model_address(value["start"].get_ref<const std::string&>());
            const auto end = parse_migration_model_address(value["end"].get_ref<const std::string&>());
            if (!start || !end || start->space != end->space || start->offset > end->offset)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migrated function body range has invalid endpoints"));
            function.body.add(core::AddressRange{*start, *end});
        }

        const auto return_type = payload.find("return_type_id");
        if (return_type != payload.end()) {
            if (!return_type->is_string() || return_type->get_ref<const std::string&>().empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migrated function return type identity is invalid"));
            core::FunctionSignature signature;
            signature.return_type = core::DataTypeId{return_type->get<std::string>()};
            signature.source = std::string{format_id};
            if (const auto convention = payload.find("calling_convention"); convention != payload.end()) {
                if (!convention->is_string())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated function calling convention is invalid"));
                signature.calling_convention.name = convention->get<std::string>();
            }
            if (const auto read = read_flag("no_return", signature.no_return); !read)
                return std::unexpected(read.error());
            if (const auto read = read_flag("variadic", signature.variadic); !read)
                return std::unexpected(read.error());
            if (const auto read = read_flag("inline_hint", signature.inline_hint); !read)
                return std::unexpected(read.error());
            if (const auto read = read_flag("this_call", signature.this_call); !read)
                return std::unexpected(read.error());
            if (const auto parameters = payload.find("parameters"); parameters != payload.end()) {
                if (!parameters->is_array())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated function parameter collection is invalid"));
                for (const auto& value : *parameters) {
                    if (!value.is_object() || !value.contains("name") || !value["name"].is_string() ||
                        !value.contains("type_id") || !value["type_id"].is_string() ||
                        value["type_id"].get_ref<const std::string&>().empty() || !value.contains("ordinal") ||
                        !value["ordinal"].is_number_integer())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "A migrated function parameter is missing its name, type, or ordinal"));
                    const auto ordinal_value = value["ordinal"].get<std::int64_t>();
                    if (ordinal_value < 0 || ordinal_value > std::numeric_limits<std::uint32_t>::max())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt, "A migrated function parameter ordinal is invalid"));
                    core::FunctionParameter parameter;
                    parameter.name = value["name"].get<std::string>();
                    parameter.type = core::DataTypeId{value["type_id"].get<std::string>()};
                    parameter.ordinal = static_cast<std::uint32_t>(ordinal_value);
                    if (const auto id = value.find("id"); id != value.end()) {
                        if (!id->is_string())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt, "A migrated function parameter identity is invalid"));
                        parameter.id = id->get<std::string>();
                    }
                    if (const auto comment = value.find("comment"); comment != value.end()) {
                        if (!comment->is_string())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt, "A migrated function parameter comment is invalid"));
                        parameter.comment = comment->get<std::string>();
                    }
                    if (const auto indirect = value.find("indirect"); indirect != value.end()) {
                        if (!indirect->is_boolean())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt, "A migrated function parameter mode is invalid"));
                        parameter.indirect = indirect->get<bool>();
                    }
                    signature.parameters.push_back(std::move(parameter));
                }
                std::ranges::sort(signature.parameters, {}, &core::FunctionParameter::ordinal);
            }
            function.signature = std::move(signature);
            function.signature_state = core::FactState::present;
        }
        return function;
    }

    /// Looks up one compactly imported function without expanding it into ordinary per-function events.
    /// @param query Revision-pinned SQLite reader that owns the immutable migration snapshot.
    /// @param address Function entry whose migrated identity is requested.
    /// @return Matching snapshot, no value when the import has no such entry, or a page/record diagnostic.
    [[nodiscard]] static core::Result<std::optional<core::FunctionSnapshot>> migration_function_at(
        const storage::SqliteEntityQuery& query, const core::Address& address) {
        std::size_t offset{};
        std::optional<std::size_t> expected_total;
        std::optional<std::string> expected_format;
        while (!expected_total || offset < *expected_total) {
            const auto page = query.migration_entity_page(
                "function", offset, core::contracts::maximum_migration_entity_page_size);
            if (!page)
                return std::unexpected(page.error());
            if (page->kind != "function" || page->offset != offset ||
                (expected_total && page->total_count != *expected_total) ||
                (expected_format && page->format_id != *expected_format))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "The migrated function page changed during entry lookup"));
            expected_total = page->total_count;
            expected_format = page->format_id;
            for (const auto& entity : page->entities) {
                auto function = decode_migration_function(entity, page->format_id);
                if (!function)
                    return std::unexpected(function.error());
                if (function->key.entry == address)
                    return std::optional<core::FunctionSnapshot>{std::move(*function)};
            }
            if (page->entities.empty()) {
                if (offset == *expected_total)
                    break;
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "The migrated function page ended before its declared total"));
            }
            if (page->entities.size() > *expected_total - offset)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "The migrated function page exceeds its declared total"));
            offset += page->entities.size();
        }
        return std::optional<core::FunctionSnapshot>{};
    }

    /// Decodes one GZF symbol payload into the common symbol view used by decompilation and navigation.
    /// @param source_id Stable migration identity retained from the source symbol table.
    /// @param payload Normalized GZF symbol data, including the optional datatype relationship.
    /// @return A typed symbol, or an integrity diagnostic when required fields are malformed.
    [[nodiscard]] static core::Result<core::Symbol> decode_migration_symbol(
        std::string_view source_id, const nlohmann::json& payload) {
        if (source_id.empty() || !payload.is_object() || !payload.contains("name") || !payload["name"].is_string() ||
            !payload.contains("namespace") || !payload["namespace"].is_string() ||
            !payload.contains("symbol_type") || !payload["symbol_type"].is_string() ||
            !payload.contains("source") || !payload["source"].is_string())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A migrated symbol is missing its normalized identity fields"));
        core::Symbol symbol;
        symbol.id = core::EntityId{std::string{source_id}};
        symbol.name = payload["name"].get<std::string>();
        symbol.namespace_name = payload["namespace"].get<std::string>();
        const auto& symbol_type = payload["symbol_type"].get_ref<const std::string&>();
        const bool label_has_data_type = symbol_type == "LABEL" && payload.contains("data_type_id") &&
                                         payload["data_type_id"].is_string() &&
                                         !payload["data_type_id"].get_ref<const std::string&>().empty();
        // Ghidra stores labels for named defined data in the same Symbols table; its Data row supplies the canonical
        // type relationship that distinguishes a global variable from a code or navigation label.
        symbol.kind = symbol_type == "FUNCTION" ? core::SymbolKind::function
                      : symbol_type == "LABEL" ? (label_has_data_type ? core::SymbolKind::data : core::SymbolKind::label)
                      : symbol_type == "NAMESPACE" || symbol_type == "CLASS" ? core::SymbolKind::namespace_scope
                      : symbol_type == "GLOBAL_VAR" || symbol_type == "LOCAL_VAR" ? core::SymbolKind::data
                                                                                   : core::SymbolKind::unknown;
        if (payload.contains("external") && payload["external"].is_boolean() && payload["external"].get<bool>())
            // External GZF functions keep a FUNCTION source type but must remain distinguishable from local bodies.
            symbol.kind = core::SymbolKind::external;
        const auto& source = payload["source"].get_ref<const std::string&>();
        symbol.source = source == "USER_DEFINED" ? core::SymbolSource::user
                        : source == "IMPORTED" ? core::SymbolSource::import
                        : source == "DEFAULT" ? core::SymbolSource::default_name
                                               : core::SymbolSource::analysis;
        if (payload.contains("primary") && payload["primary"].is_boolean())
            symbol.primary = payload["primary"].get<bool>();
        if (payload.contains("address") && payload["address"].is_string()) {
            const auto& encoded_address = payload["address"].get_ref<const std::string&>();
            const auto parsed = parse_migration_model_address(encoded_address);
            if (parsed)
                symbol.address = *parsed;
            else if (encoded_address.starts_with("ghidra-key:"))
                // Opaque external program keys are not RAM addresses; retain them so imported IAT references can
                // resolve the original external symbol name during decompilation.
                symbol.external_identity = encoded_address;
        }
        if (payload.contains("data_type_id") && payload["data_type_id"].is_string())
            symbol.data_type = core::DataTypeId{payload["data_type_id"].get<std::string>()};
        return symbol;
    }

    /// Decodes one normalized descriptor graph into the core type model used by rendering and source lookup.
    /// @param model GZF descriptor JSON nested in its lossless migration entity payload.
    /// @return Typed descriptor, or an integrity diagnostic when nested fields do not match the common schema.
    [[nodiscard]] static core::Result<core::DataTypeDescriptor> decode_migration_data_type(
        const nlohmann::json& model) {
        if (!model.is_object() || !model.contains("id") || !model["id"].is_string() ||
            !model.contains("name") || !model["name"].is_string() || !model.contains("kind") ||
            !model["kind"].is_string())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A migrated datatype descriptor is missing its identity"));
        static const std::map<std::string_view, core::DataTypeKind> kinds{
            {"void", core::DataTypeKind::void_type}, {"boolean", core::DataTypeKind::boolean},
            {"signed_integer", core::DataTypeKind::signed_integer},
            {"unsigned_integer", core::DataTypeKind::unsigned_integer},
            {"floating_point", core::DataTypeKind::floating_point}, {"pointer", core::DataTypeKind::pointer},
            {"array", core::DataTypeKind::array}, {"structure", core::DataTypeKind::structure},
            {"union", core::DataTypeKind::union_type}, {"typedef", core::DataTypeKind::typedef_type},
            {"enumeration", core::DataTypeKind::enumeration},
            {"function_definition", core::DataTypeKind::function_definition}, {"unknown", core::DataTypeKind::unknown}};
        const auto kind = kinds.find(model["kind"].get_ref<const std::string&>());
        if (kind == kinds.end())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A migrated datatype descriptor has an unknown kind"));
        core::DataTypeDescriptor type;
        type.id = model["id"].get<std::string>();
        type.name = model["name"].get<std::string>();
        type.path = model.value("path", std::string{});
        type.namespace_name = model.value("namespace_name", std::string{});
        type.kind = kind->second;
        type.size = model.value("size", 0U);
        type.alignment = model.value("alignment", 0U);
        type.signed_value = model.value("signed_value", false);
        if (model.contains("source_archive") && model["source_archive"].is_string())
            type.source_archive = model["source_archive"].get<std::string>();
        type.element_type = model.value("element_type", std::string{});
        type.element_count = model.value("element_count", 0U);
        type.declaration = model.value("declaration", std::string{});
        type.comment = model.value("comment", std::string{});
        type.file_id = model.value("file_id", std::string{});
        if (model.contains("fields") && model["fields"].is_array()) {
            for (const auto& field : model["fields"]) {
                if (!field.is_object() || !field.contains("id") || !field["id"].is_string() ||
                    !field.contains("name") || !field["name"].is_string() ||
                    !field.contains("type_id") || !field["type_id"].is_string())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated datatype field is malformed"));
                type.fields.push_back(core::DataTypeField{
                    field["id"].get<std::string>(), field["name"].get<std::string>(),
                    field["type_id"].get<std::string>(), field.value("offset", 0U), field.value("length", 0U),
                    field.value("bit_offset", 0U), field.value("bit_size", 0U), field.value("ordinal", 0U),
                    field.value("comment", std::string{})});
            }
        }
        if (model.contains("enum_values") && model["enum_values"].is_array()) {
            for (const auto& value : model["enum_values"]) {
                if (!value.is_object() || !value.contains("id") || !value["id"].is_string() ||
                    !value.contains("name") || !value["name"].is_string() ||
                    !value.contains("value") || !value["value"].is_number_integer())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated datatype enumeration value is malformed"));
                type.enum_values.push_back(core::DataTypeEnumValue{
                    value["id"].get<std::string>(), value["name"].get<std::string>(),
                    value["value"].get<std::int64_t>(), value.value("ordinal", 0U),
                    value.value("comment", std::string{})});
            }
        }
        if (model.contains("function_signature") && model["function_signature"].is_object()) {
            const auto& source_signature = model["function_signature"];
            if (!source_signature.contains("return_type") || !source_signature["return_type"].is_string() ||
                !source_signature.contains("parameters") || !source_signature["parameters"].is_array())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migrated function type signature is malformed"));
            core::DataTypeFunctionSignature signature;
            signature.return_type = source_signature["return_type"].get<std::string>();
            signature.calling_convention = source_signature.value("calling_convention", std::string{});
            signature.variadic = source_signature.value("variadic", false);
            signature.no_return = source_signature.value("no_return", false);
            signature.inline_hint = source_signature.value("inline_hint", false);
            signature.this_call = source_signature.value("this_call", false);
            signature.return_storage = source_signature.value("return_storage", std::string{});
            for (const auto& parameter : source_signature["parameters"]) {
                if (!parameter.is_object() || !parameter.contains("id") || !parameter["id"].is_string() ||
                    !parameter.contains("name") || !parameter["name"].is_string() ||
                    !parameter.contains("type_id") || !parameter["type_id"].is_string())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated function type parameter is malformed"));
                signature.parameters.push_back(core::DataTypeParameter{
                    parameter["id"].get<std::string>(), parameter["name"].get<std::string>(),
                    parameter["type_id"].get<std::string>(), parameter.value("ordinal", 0U),
                    parameter.value("storage", std::string{}), parameter.value("comment", std::string{})});
            }
            type.function_signature = std::move(signature);
        }
        return type;
    }

    /// Decodes one provider-neutral imported header binding without consulting the native type-file event reducer.
    /// @param entity Lossless migration entity whose normalized model identifies the generated header and members.
    /// @return Typed binding, or an integrity diagnostic when its payload is malformed or ambiguous.
    [[nodiscard]] static core::Result<core::DataTypeFileBinding> decode_migration_data_type_file(
        const core::contracts::MigrationEntity& entity) {
        if (entity.kind != "data_type_file")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A migration type-file page contains a different entity family"));
        nlohmann::json payload;
        try {
            payload = nlohmann::json::parse(entity.payload_json);
        } catch (const nlohmann::json::exception&) {
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A migrated type-file payload contains malformed JSON"));
        }
        const auto model = payload.find("model");
        if (!payload.is_object() || model == payload.end() || !model->is_object() ||
            !model->contains("id") || !model->at("id").is_string() || model->at("id").get<std::string>().empty() ||
            !model->contains("relative_path") || !model->at("relative_path").is_string() ||
            model->at("relative_path").get<std::string>().empty() || !model->contains("type_ids") ||
            !model->at("type_ids").is_array())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A migrated type-file binding is missing its identity or members"));

        core::DataTypeFileBinding binding;
        binding.id = model->at("id").get<std::string>();
        binding.relative_path = model->at("relative_path").get<std::string>();
        if (model->contains("readonly") && !model->at("readonly").is_boolean())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A migrated type-file readonly flag is invalid"));
        binding.readonly = model->value("readonly", true);
        const auto revision = model->find("revision");
        if (revision != model->end()) {
            if (!revision->is_number_integer())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migrated type-file revision is invalid"));
            if (revision->is_number_unsigned()) {
                binding.revision = revision->get<std::uint64_t>();
            } else {
                const auto signed_revision = revision->get<std::int64_t>();
                if (signed_revision < 0)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "A migrated type-file revision is invalid"));
                binding.revision = static_cast<std::uint64_t>(signed_revision);
            }
        }
        std::set<std::string> unique_type_ids;
        for (const auto& type_id : model->at("type_ids")) {
            if (!type_id.is_string() || type_id.get<std::string>().empty() ||
                !unique_type_ids.emplace(type_id.get<std::string>()).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migrated type-file binding has an invalid or duplicate member"));
            binding.type_ids.push_back(type_id.get<std::string>());
        }
        if (binding.type_ids.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "A migrated type-file binding contains no datatype members"));
        return binding;
    }

    /// Visits every bounded page of the latest imported generated-header family in stable source-ID order.
    /// @param query Revision-pinned SQLite reader that owns the migration snapshot rows.
    /// @param handler Callback for each type-file entity; returning an error stops the scan immediately.
    /// @return Success after the complete family is visited, or a page, storage, or callback diagnostic.
    template <typename Handler>
    [[nodiscard]] static core::Result<void> for_each_migration_data_type_file(
        const storage::SqliteEntityQuery& query, Handler&& handler) {
        std::size_t offset{};
        std::optional<std::size_t> total_count;
        while (!total_count || offset < *total_count) {
            auto page = query.migration_entity_page(
                "data_type_file", offset, core::contracts::maximum_project_model_enumeration_page_size);
            if (!page)
                return std::unexpected(page.error());
            if (page->kind != "data_type_file" || page->offset != offset ||
                (total_count && page->total_count != *total_count))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A migration type-file page disagrees with its stable family manifest"));
            total_count = page->total_count;
            if (page->entities.empty()) {
                if (offset == *total_count)
                    break;
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migration type-file family ended before its declared total"));
            }
            if (page->entities.size() > *total_count - offset)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "A migration type-file page exceeds its declared family total"));
            for (const auto& entity : page->entities) {
                if (const auto visited = handler(entity); !visited)
                    return std::unexpected(visited.error());
            }
            offset += page->entities.size();
        }
        return {};
    }

    /// Maps an external Ghidra program key to a stable, non-memory entry for the generic function snapshot model.
    /// @param text Entry emitted by the migration address-map decoder.
    /// @param external Whether the imported record explicitly identifies this function as external.
    /// @return Mapped program address or an opaque-key address in `ghidra-external`, when the record is external.
    [[nodiscard]] static std::optional<core::Address> parse_migration_function_entry_address(
        std::string_view text, bool external) {
        if (const auto mapped = parse_migration_model_address(text); mapped)
            return mapped;
        constexpr std::string_view external_key_prefix{"ghidra-key:0x"};
        if (!external || !text.starts_with(external_key_prefix))
            return std::nullopt;

        // Ghidra external addresses are ProgramDB identities rather than byte locations; keeping their raw key in a
        // dedicated space preserves search/function identity while making accidental memory-based decompilation fail.
        const auto digits = text.substr(external_key_prefix.size());
        std::uint64_t key{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), key, 16);
        if (error != std::errc{} || end != digits.data() + digits.size())
            return std::nullopt;
        return core::Address{core::AddressSpaceId{"ghidra-external"}, key};
    }

    /// Parses a saved default-space or named-space address without treating opaque source keys as RAM addresses.
    /// @param text Address emitted by the GZF address-map decoder.
    /// @return Typed address for hexadecimal keys, or no value for opaque/unparseable addresses.
    [[nodiscard]] static std::optional<core::Address> parse_migration_model_address(std::string_view text) {
        if (text.starts_with("ghidra-key:"))
            return std::nullopt;
        const auto marker = text.rfind("0x");
        if (marker == std::string_view::npos)
            return std::nullopt;
        const auto digits = text.substr(marker + 2U);
        std::uint64_t offset{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), offset, 16);
        if (error != std::errc{} || end != digits.data() + digits.size())
            return std::nullopt;
        auto space = std::string{text.substr(0U, marker)};
        if (space.ends_with(':'))
            space.pop_back();
        if (space.empty())
            space = "ram";
        return core::Address{core::AddressSpaceId{std::move(space)}, offset};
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
        const auto snapshot = reference_store_->query_snapshot(current_revision());
        if (!snapshot)
            return std::unexpected(snapshot.error());
        if (!snapshot->entities)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project query has no authoritative event reader"));
        return snapshot->entities;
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

    /// Materializes a legacy whole-collection result by consuming one stable provider page at a time.
    /// @tparam Row Owned row family returned by the requested enumeration.
    /// @param kind Collection identity exposed by the semantic project-query contract.
    /// @param operation Stable operation name used if the copy-returning API cannot report a query failure.
    /// @return Every row in provider order, or an empty vector after logging a page or integrity failure.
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
        if (kind == core::contracts::ProjectModelEnumerationKind::symbols ||
            kind == core::contracts::ProjectModelEnumerationKind::data_types ||
            kind == core::contracts::ProjectModelEnumerationKind::data_type_files) {
            constexpr std::size_t migration_page_size{512U};
            std::string cursor;
            std::string import_id;
            std::string format_id;
            std::optional<std::size_t> expected_total;
            std::size_t offset{};
            bool first_page = true;
            bool migration_pages_available{};
            while (first_page || (expected_total && offset < *expected_total)) {
                auto page = snapshot->project_model_migration_enumeration_page_after_source_id(
                    {kind}, cursor, offset, migration_page_size);
                if (!page) {
                    if (first_page && (page.error().code == core::DiagnosticCode::unsupported ||
                                       page.error().code == core::DiagnosticCode::resource_unavailable))
                        break;
                    log_entity_query_failure(operation, page.error());
                    return {};
                }
                first_page = false;
                migration_pages_available = true;
                if (!expected_total) {
                    expected_total = page->total_count;
                    import_id = page->import_id;
                    format_id = page->format_id;
                } else if (page->total_count != *expected_total || page->import_id != import_id ||
                           page->format_id != format_id) {
                    log_entity_query_failure(operation, core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Typed migration enumeration changed its pinned import identity"));
                    return {};
                }
                if (const auto valid = core::contracts::validate_project_model_migration_enumeration_page(
                        *page, kind, offset, cursor, migration_page_size, expected_total);
                    !valid) {
                    log_entity_query_failure(operation, valid.error());
                    return {};
                }
                auto* rows = std::get_if<std::vector<Row>>(&page->rows);
                if (rows == nullptr) {
                    log_entity_query_failure(operation, core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Typed migration enumeration returned a different project-model row family"));
                    return {};
                }
                if (rows->empty())
                    break;
                offset += rows->size();
                cursor = std::move(page->next_source_id);
                result.insert(result.end(), std::make_move_iterator(rows->begin()),
                              std::make_move_iterator(rows->end()));
            }
            if (migration_pages_available) {
                if (!expected_total || offset != *expected_total || result.size() != *expected_total) {
                    log_entity_query_failure(operation, core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Typed migration enumeration did not cover its declared family total"));
                    return {};
                }
                return result;
            }
        }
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
                    *page, kind, offset, core::contracts::maximum_project_model_enumeration_page_size,
                    expected_total);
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
    /// @tparam Reader Selector that reads the matching detached projection collection.
    /// @param event Verified event selected by the revision-pinned SQLite index.
    /// @param reader Collection selector that preserves the software-model reducer's decoding rules.
    /// @return Exactly one decoded row, or the reducer/integrity error when the event is invalid.
    template <typename Row, typename Reader>
    [[nodiscard]] static core::Result<Row> decode_entity_row(const core::events::EventEnvelope& event,
                                                             Reader&& reader) {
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
        auto rows = std::invoke(std::forward<Reader>(reader), decoded);
        if (rows.size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Current-entity event did not decode to exactly one project-model row"));
        return std::move(rows.front());
    }

    /// Decodes just one current function row without invoking the whole-function enumeration compatibility API.
    /// @param event Verified function-state event selected by a pinned entity index.
    /// @return The current function snapshot, or a reducer/event-integrity diagnostic.
    [[nodiscard]] static core::Result<core::FunctionSnapshot>
    decode_function_entity_row(const core::events::EventEnvelope& event) {
        return decode_entity_row<core::FunctionSnapshot>(event, [&event](const auto& model) {
            std::vector<core::FunctionSnapshot> rows;
            if (const auto function = model_query::SoftwareModelQuery::function_by_identity(
                    model.query_context(), event.aggregate_id);
                function)
                rows.push_back(*function);
            return rows;
        });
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
        snapshot.type_files_ = type_files_;
        snapshot.last_modified_at_ = last_modified_at_;
    }

    /// Creates a borrowed read view for non-reference project rows protected by the projection lock.
    [[nodiscard]] model_query::QueryContext query_context() const {
        return {mutex_, revision_, last_modified_at_, instructions_, functions_, data_objects_, regions_, symbols_, types_,
                type_files_};
    }

    /// Applies one publisher's replacement or invalidation without changing other producer-owned instruction rows.
    /// @param event Committed version-one listing publication or invalidation.
    /// @param journal Batch rollback journal, or null while rebuilding a private projection.
    /// @return Success after the exact scope transition, or a validation/object diagnostic.
    [[nodiscard]] core::Result<void> apply_listing_chunk_locked(const core::events::EventEnvelope& event,
                                                                ChangeJournal* journal) {
        auto metadata = listing::decode_listing_chunk_event(event);
        if (!metadata)
            return std::unexpected(metadata.error());
        const auto address_space = core::AddressSpaceId{metadata->owner.address_space};
        // Remove only visible rows still attributed to this producer; later legacy point events remain authoritative.
        const auto erase_owned_rows = [&] {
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
                auto scopes = current->second;
                scopes.erase(metadata->scope_start);
                ++current;
                if (scopes.empty())
                    erase_row(listing_chunk_scopes_, owner, journal);
                else
                    replace_row(listing_chunk_scopes_, owner, std::move(scopes), journal);
            }
        };

        if (event.event_type == "ListingChunkUnpublished") {
            erase_owned_rows();
            erase_scope_ownership();
            return {};
        }

        if (!object_store_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Project replay cannot resolve an instruction chunk without its object store"));
        auto chunk = listing::load_instruction_chunk(*object_store_, event);
        if (!chunk)
            return std::unexpected(chunk.error());
        std::vector<core::Instruction> instructions;
        if (!reference_store_)
            instructions.reserve(chunk->records().size());
        for (const auto& record : chunk->records()) {
            if (reference_store_) {
                // Durable projects validate snapshot boundaries and flow fields in the SQLite event transaction.
                // Keep replay lazy by checking only that the required compatibility extension exists here; decoding
                // every extension into a temporary Instruction would expand the whole chunk just to discard it.
                if (const auto payload = listing::listing_snapshot_payload(record); !payload)
                    return std::unexpected(payload.error());
                // Preserve the legacy map's last-writer rule without constructing a temporary Instruction value.
                const core::Address address{address_space, record.address_offset};
                erase_row(instructions_, address, journal);
                erase_row(instruction_sequences_, address, journal);
                continue;
            }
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
        if (metadata->semantics == core::events::ListingChunkReplacementSemantics::replace_producer_scope) {
            erase_owned_rows();
            erase_scope_ownership();
        }
        // Persistent projects resolve immutable chunks from SQLite and object storage, so retaining their decoded
        // instructions here would turn one bounded publication page back into an unbounded project-wide map.
        if (!reference_store_) {
            // Detached reducers have no durable query provider and keep the local view needed by isolated callers.
            for (auto& instruction : instructions) {
                const auto address = instruction.key.address;
                replace_row(instructions_, address, std::move(instruction), journal);
                replace_row(instruction_sequences_, address, event.global_sequence, journal);
            }
        }
        auto scopes = listing_chunk_scopes_.contains(metadata->owner)
                          ? listing_chunk_scopes_.at(metadata->owner)
                          : std::set<std::uint64_t>{};
        scopes.insert(metadata->scope_start);
        replace_row(listing_chunk_scopes_, metadata->owner, std::move(scopes), journal);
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
        if (event.event_type == core::events::analyzer_reference_set_state_changed_event_type ||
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
            for (auto binding = type_files_.begin(); binding != type_files_.end();) {
                const auto current = binding++;
                if (std::ranges::find(current->second.type_ids, *id) == current->second.type_ids.end())
                    continue;
                // Type removal updates only bindings that actually mention the type, preserving every unrelated row.
                auto replacement = current->second;
                replacement.type_ids.erase(
                    std::remove(replacement.type_ids.begin(), replacement.type_ids.end(), *id),
                    replacement.type_ids.end());
                const auto binding_id = current->first;
                replace_row(type_files_, binding_id, std::move(replacement), journal);
            }
        } else if (event.event_type == "TypeFileRemoved") {
            auto id = require("id");
            if (!id)
                return std::unexpected(id.error());
            erase_row(type_files_, *id, journal);
        } else if (event.event_type == "TypeStateChanged") {
            if (event.schema_version != core::events::type_event_schema_version ||
                !core::events::has_supported_type_event_fields_v2(fields))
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
            const auto parse_kind = [](std::string_view value) -> std::optional<core::DataTypeKind> {
                static const std::map<std::string_view, core::DataTypeKind> values{
                    {"void", core::DataTypeKind::void_type},
                    {"boolean", core::DataTypeKind::boolean},
                    {"signed_integer", core::DataTypeKind::signed_integer},
                    {"unsigned_integer", core::DataTypeKind::unsigned_integer},
                    {"floating_point", core::DataTypeKind::floating_point},
                    {"pointer", core::DataTypeKind::pointer},
                    {"array", core::DataTypeKind::array},
                    {"structure", core::DataTypeKind::structure},
                    {"union", core::DataTypeKind::union_type},
                    {"typedef", core::DataTypeKind::typedef_type},
                    {"enumeration", core::DataTypeKind::enumeration},
                    {"function_definition", core::DataTypeKind::function_definition},
                    {"unknown", core::DataTypeKind::unknown},
                };
                const auto iterator = values.find(value);
                return iterator == values.end() ? std::nullopt : std::optional{iterator->second};
            };
            const auto parsed_kind = parse_kind(*kind);
            if (!parsed_kind)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Type state event contains an unknown kind"));
            core::DataTypeDescriptor type;
            type.id = std::move(*id);
            type.name = std::move(*name);
            type.namespace_name = fields.contains("namespace") ? fields.at("namespace") : "";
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
            type.declaration = fields.contains("declaration") ? fields.at("declaration") : "";
            type.comment = fields.contains("comment") ? fields.at("comment") : "";
            type.file_id = fields.contains("file_id") ? fields.at("file_id") : "";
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
        } else if (event.event_type == "TypeFileStateChanged") {
            auto id = require("id");
            auto path = require("relative_path");
            auto count = number("type_count");
            if (!id || !path || !count)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Invalid type-file state event"));
            core::DataTypeFileBinding file;
            file.id = std::move(*id);
            file.relative_path = std::move(*path);
            file.readonly = !fields.contains("readonly") || fields.at("readonly") == "1";
            if (fields.contains("revision")) {
                const auto revision = number("revision");
                if (!revision)
                    return std::unexpected(revision.error());
                file.revision = *revision;
            }
            for (std::uint64_t index = 0; index < *count; ++index) {
                const auto iterator = fields.find("type." + std::to_string(index));
                if (iterator == fields.end())
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::event_corrupt, "Type-file event is missing a member"));
                file.type_ids.push_back(iterator->second);
            }
            const auto file_id = file.id;
            replace_row(type_files_, file_id, std::move(file), journal);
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
            if (event.schema_version != core::events::memory_event_schema_version ||
                !core::events::has_supported_memory_event_fields_v2(fields))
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
            if (event.schema_version != core::events::function_event_schema_version ||
                !core::events::has_supported_function_event_fields_v3(fields))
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
            function.name = std::move(*name);
            function.namespace_name = std::move(*name_space);
            function.analysis_status = std::move(*status);
            function.no_return = *no_return == "1";
            function.external = *external == "1";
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
            if (event.schema_version != core::events::symbol_event_schema_version ||
                !core::events::has_supported_symbol_event_fields_v3(fields))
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
            symbol.name = std::move(*name);
            symbol.namespace_name = fields.at("namespace");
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
    /// Project revision associated with this snapshot.
    core::Revision revision_;
    /// Last event identity applied, sufficient to make the ordered reducer idempotent without retaining all history IDs.
    std::optional<core::EventId> last_event_id_;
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
    /// Snapshot creation failure retained so reference reads report a revision mismatch instead of returning mixed data.
    std::optional<core::Error> reference_query_error_;
    /// Snapshot creation failure retained so listing reads do not report mixed active publications.
    std::optional<core::Error> listing_query_error_;
    /// Immutable data-type descriptors shared by projection snapshots and indexed by stable type identity.
    std::map<std::string, std::shared_ptr<const core::DataTypeDescriptor>> types_;
    /// Generated data-type file bindings indexed by file identity.
    std::map<std::string, core::DataTypeFileBinding> type_files_;
    /// Revision at which each data type was last modified.
    std::map<std::string, std::uint64_t> last_modified_at_;
};

} // namespace recode::runtime::projections
