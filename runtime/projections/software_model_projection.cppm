// Module purpose: This module projects committed project events into queryable instruction, function, symbol, and
// data-type state. Reference facts live only in the shared SQLite materialized view, while immutable snapshots pin a
// read transaction to the same revision as the in-memory entities.
export module recode.runtime.projections.software_model;

import std;

import recode.core;
import recode.core.contracts.projection;
import recode.core.contracts.project_query;
import recode.core.events.event;
import recode.core.events.symbol;
import recode.runtime.storage.projection;
import recode.runtime.storage.sqlite_reference_query;
import recode.runtime.storage.sqlite_listing_query;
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

/// Decodes the hexadecimal byte representation persisted by ListingStateChanged.
/// @param encoded Encoded event record to validate or append.
[[nodiscard]] core::Result<std::vector<std::uint8_t>> decode_hex(std::string_view encoded) {
    if (encoded.size() % 2U != 0)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Listing event contains an odd-length hexadecimal field"));
    std::vector<std::uint8_t> result;
    result.reserve(encoded.size() / 2U);
    const auto digit = [](char value) -> std::optional<std::uint8_t> {
        if (value >= '0' && value <= '9')
            return static_cast<std::uint8_t>(value - '0');
        if (value >= 'a' && value <= 'f')
            return static_cast<std::uint8_t>(value - 'a' + 10);
        if (value >= 'A' && value <= 'F')
            return static_cast<std::uint8_t>(value - 'A' + 10);
        return std::nullopt;
    };
    for (std::size_t index = 0; index < encoded.size(); index += 2U) {
        const auto high = digit(encoded[index]);
        const auto low = digit(encoded[index + 1U]);
        if (!high || !low)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing event contains invalid hexadecimal bytes"));
        result.push_back(static_cast<std::uint8_t>((*high << 4U) | *low));
    }
    return result;
}

/// Splits a compact decimal field without allocating a second serialization format.
/// @param value Compact decimal field whose components are being split.
/// @param separator Delimiter used to split the configured component list.
[[nodiscard]] std::vector<std::string_view> split_field(std::string_view value, char separator) {
    std::vector<std::string_view> result;
    while (true) {
        const auto position = value.find(separator);
        result.push_back(value.substr(0, position));
        if (position == std::string_view::npos)
            return result;
        value.remove_prefix(position + 1U);
    }
}

/// Decodes operand object facts required by the Function ID hashing projection.
/// @param encoded Encoded event record to validate or append.
[[nodiscard]] core::Result<std::vector<core::InstructionOperand>> decode_operands(std::string_view encoded) {
    std::vector<core::InstructionOperand> result;
    if (encoded.empty())
        return result;
    try {
        for (const auto operand_text : split_field(encoded, ';')) {
            const auto first_separator = operand_text.find(':');
            const auto second_separator = first_separator == std::string_view::npos
                                              ? std::string_view::npos
                                              : operand_text.find(':', first_separator + 1U);
            if (first_separator == std::string_view::npos || second_separator == std::string_view::npos)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Listing event contains an invalid operand field"));
            const auto kind_field = operand_text.substr(0, first_separator);
            const auto value_field = operand_text.substr(first_separator + 1U, second_separator - first_separator - 1U);
            const auto objects_field = operand_text.substr(second_separator + 1U);
            core::InstructionOperand operand;
            operand.kind = static_cast<core::OperandKind>(std::stoul(std::string{kind_field}));
            if (value_field != "_")
                operand.scalar = core::Scalar{std::stoull(std::string{value_field}), 64, false,
                                              operand.kind == core::OperandKind::address, false};
            if (!objects_field.empty())
                for (const auto object_text : split_field(objects_field, ',')) {
                    const auto object = split_field(object_text, ':');
                    if (object.size() != 5)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                 "Listing event contains an invalid operand object"));
                    operand.objects.push_back(core::OperandObject{
                        static_cast<core::OperandObject::Kind>(std::stoul(std::string{object[0]})),
                        std::stoll(std::string{object[1]}), object[2] == "1", object[3] == "1", object[4] == "1"});
                }
            result.push_back(std::move(operand));
        }
    } catch (const std::exception& error) {
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::event_corrupt,
                              std::string("Listing event contains invalid operand numbers: ") + error.what()));
    }
    return result;
}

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
    /// @param cancellation Cooperative stop request observed before and between event reducers; an empty token never
    /// requests cancellation.
    /// @return Success after the complete revision transition, or a diagnostic after rolling the entire batch back.
    [[nodiscard]] core::Result<void> apply_batch(std::span<const core::events::EventEnvelope> events,
                                                core::contracts::CancellationToken cancellation = {}) override {
        telemetry::Span span{"projection.apply_batch", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "analysis"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.input_event_count", static_cast<std::int64_t>(events.size()));
        std::scoped_lock lock(mutex_);
        const auto previous_revision = revision_;
        ChangeJournal journal;
        std::size_t event_index{};
        const core::events::EventEnvelope* active_event{};
        // Readers remain blocked until both the rows and this revision are either committed or fully restored.
        const auto rollback = [&] {
            journal.rollback();
            revision_ = previous_revision;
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
        applied_events_.clear();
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
    /// @return Success after every event is applied, or the first source or event-reducer diagnostic.
    /// @pre The caller serializes projection lifecycle changes; the projection mutex remains held for the full scan.
    [[nodiscard]] core::Result<void> rebuild_stream(const core::contracts::EventHistoryReader& read_history) override {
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
        applied_events_.clear();
        revision_ = core::Revision{0};
        std::size_t event_count{};
        const core::contracts::EventBatchVisitor apply_batch = [&](
            std::span<const core::events::EventEnvelope> batch) -> core::Result<void> {
            for (const auto& event : batch) {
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

    /// Copies every query-visible partition under one lock so later commits cannot mix revisions for a reader.
    /// @return Immutable project-query snapshot containing the captured revision.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> pinned_snapshot() const override {
        telemetry::Span span{"projection.query_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        constexpr std::size_t maximum_revision_retries{16U};
        for (std::size_t attempt = 0U; attempt < maximum_revision_retries; ++attempt) {
            auto snapshot = std::make_shared<SoftwareModelProjection>(project_, reference_store_, object_store_);
            {
                std::shared_lock lock(mutex_);
                snapshot->revision_ = revision_;
                snapshot->applied_events_ = applied_events_;
                snapshot->instructions_ = instructions_;
                snapshot->instruction_sequences_ = instruction_sequences_;
                snapshot->listing_chunk_scopes_ = listing_chunk_scopes_;
                snapshot->functions_ = functions_;
                snapshot->regions_ = regions_;
                snapshot->symbols_ = symbols_;
                snapshot->types_ = types_;
                snapshot->type_files_ = type_files_;
                snapshot->last_modified_at_ = last_modified_at_;
            }
            // One read transaction must pin both SQL providers: separate connections can straddle a later commit even
            // after a reference snapshot already matched this in-memory revision.
            if (reference_store_) {
                auto read_snapshot = reference_store_->query_snapshot(snapshot->revision_);
                if (read_snapshot) {
                    snapshot->pinned_reference_query_ = std::move(read_snapshot->references);
                    snapshot->pinned_listing_query_ = std::move(read_snapshot->listing);
                    snapshot->listing_query_error_ = std::move(read_snapshot->listing_error);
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
                    // A committed SQLite batch precedes its in-memory reducer update; give that short handoff window
                    // time to close before copying a replacement snapshot instead of spinning on the stale revision.
                    std::this_thread::sleep_for(std::chrono::milliseconds{1});
                    continue;
                }
            } else {
                snapshot->reference_query_error_ = core::Error::make(
                    core::DiagnosticCode::projection_failure, "Project query has no SQLite reference projection");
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
                Page page{Kind::data_objects, offset, 0U, std::vector<core::DataObject>{}};
                if (offset != 0U) return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, "Project-model data-object page offset is out of range"));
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
                std::get<std::vector<core::DataTypeDescriptor>>(page.rows) = copy_stable_map_page(types_, offset, limit); return page;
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

    /// Returns the most recent durable event timestamp for one aggregate identity.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    [[nodiscard]] std::optional<std::uint64_t> last_modified_at(std::string_view entity_id) const override {
        return model_query::SoftwareModelQuery::last_modified_at(query_context(), entity_id);
    }

    /// Returns a copy of one exact instruction.
    /// @param address Exact address of the instruction to retrieve.
    [[nodiscard]] std::optional<core::Instruction> instruction_at(core::Address address) const override {
        auto legacy = model_query::SoftwareModelQuery::instruction_at(query_context(), address);
        if (!reference_store_)
            return legacy;
        std::uint64_t legacy_sequence{};
        {
            std::shared_lock lock(mutex_);
            const auto found = instruction_sequences_.find(address);
            if (found != instruction_sequences_.end())
                legacy_sequence = found->second;
        }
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
        auto legacy = model_query::SoftwareModelQuery::instruction_at(query_context(), address);
        if (!legacy || legacy->pcode.operations.empty())
            return std::nullopt;
        if (!reference_store_)
            return legacy;
        std::uint64_t legacy_sequence{};
        {
            std::shared_lock lock(mutex_);
            const auto found = instruction_sequences_.find(address);
            if (found != instruction_sequences_.end())
                legacy_sequence = found->second;
        }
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
    /// @return Stable count and bounded candidate values, or a storage, validation, or cancellation diagnostic.
    [[nodiscard]] core::Result<core::contracts::ListingQueryPage>
    listing_page(std::size_t offset, std::size_t limit, core::contracts::ListingQueryDirection direction,
                 std::stop_token cancellation = {}) const override {
        auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->page(offset, limit, direction, cancellation);
    }

    /// Returns one bounded page for an exact address-space range, preserving all alternatives and overlaps.
    /// @param range Inclusive address and page selection contract.
    /// @param cancellation Cooperative stop request checked by the SQLite and object reader.
    /// @return Stable matching count and bounded candidates, or a storage, validation, or cancellation diagnostic.
    [[nodiscard]] core::Result<core::contracts::ListingQueryPage>
    listing_range_page(const core::contracts::ListingQueryRange& range,
                       std::stop_token cancellation = {}) const override {
        auto query = listing_query_handle();
        if (!query)
            return std::unexpected(query.error());
        return (*query)->range_page(range, cancellation);
    }

    /// Finds every chunk candidate covering an address and reports a known local undecoded gap.
    /// @param address Exact address-space identity and unsigned offset to inspect.
    /// @param cancellation Cooperative stop request checked by the SQLite and object reader.
    /// @return Alternatives or known gap bounds, or a storage or cancellation diagnostic.
    [[nodiscard]] core::Result<core::contracts::ListingAddressLookup>
    lookup_listing_address(core::Address address, std::stop_token cancellation = {}) const override {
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
        return (*query)->lookup(address, cancellation);
    }

    /// Returns a copy of one function at its entry.
    /// @param address Entry address of the function to retrieve.
    [[nodiscard]] std::optional<core::FunctionSnapshot> function_at(core::Address address) const override {
        return model_query::SoftwareModelQuery::function_at(query_context(), address);
    }

    /// Returns a copy of the function whose body contains an address.
    /// @param address Address to locate inside a function body.
    [[nodiscard]] std::optional<core::FunctionSnapshot> function_containing(core::Address address) const override {
        return model_query::SoftwareModelQuery::function_containing(query_context(), address);
    }

    /// Returns all function snapshots in entry order.
    [[nodiscard]] std::vector<core::FunctionSnapshot> functions() const override {
        return model_query::SoftwareModelQuery::functions(query_context());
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
        {
            std::shared_lock lock(mutex_);
            for (const auto& [address, instruction] : instructions_) {
                const auto sequence = instruction_sequences_.find(address);
                selected.emplace(address, std::pair{sequence == instruction_sequences_.end() ? 0U : sequence->second,
                                                    instruction});
            }
        }
        bool query_succeeded = true;
        auto query = listing_query_handle();
        if (!query) {
            log_listing_query_failure("instructions", query.error());
            query_succeeded = false;
        } else {
            std::size_t offset{};
            while (true) {
                auto page = (*query)->page(offset, core::contracts::maximum_listing_query_page_size,
                                           core::contracts::ListingQueryDirection::forward);
                if (!page) {
                    log_listing_query_failure("instructions", page.error());
                    query_succeeded = false;
                    break;
                }
                for (auto& record : page->records) {
                    auto& current = selected[record.instruction.key.address];
                    if (record.publication_sequence >= current.first)
                        current = {record.publication_sequence, std::move(record.instruction)};
                }
                offset += page->records.size();
                if (!page->has_more || page->records.empty())
                    break;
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
        {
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

    /// Returns current data objects; data events can be added without changing this read contract.
    [[nodiscard]] std::vector<core::DataObject> data_objects() const override {
        return model_query::SoftwareModelQuery::data_objects(query_context());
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

    /// Returns all symbols in stable entity order.
    [[nodiscard]] std::vector<core::Symbol> symbols() const override {
        return model_query::SoftwareModelQuery::symbols(query_context());
    }

    /// Returns all mapped regions in stable entity order.
    [[nodiscard]] std::vector<core::MemoryRegion> memory_regions() const override {
        return model_query::SoftwareModelQuery::memory_regions(query_context());
    }

    /// Returns all canonical data types in deterministic stable-ID order.
    [[nodiscard]] std::vector<core::DataTypeDescriptor> data_types() const override {
        return model_query::SoftwareModelQuery::data_types(query_context());
    }

    /// Returns one canonical data type by stable identity.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] std::optional<core::DataTypeDescriptor> data_type(std::string_view id) const override {
        return model_query::SoftwareModelQuery::data_type(query_context(), id);
    }

    /// Returns all generated type-file bindings in deterministic path order.
    [[nodiscard]] std::vector<core::DataTypeFileBinding> data_type_files() const override {
        return model_query::SoftwareModelQuery::data_type_files(query_context());
    }

    /// Finds the earliest aligned scope that still contains a legacy point-event listing row.
    /// @return Address-space and scope-start identity, or empty when all selected legacy rows were compacted.
    [[nodiscard]] std::optional<std::pair<core::AddressSpaceId, std::uint64_t>>
    next_legacy_listing_scope() const {
        std::shared_lock lock(mutex_);
        if (instructions_.empty())
            return std::nullopt;
        const auto& address = instructions_.begin()->first;
        const auto scope_start = address.offset - address.offset % listing::instruction_chunk_scope_size;
        return std::pair{address.space, scope_start};
    }

    /// Copies one bounded legacy scope together with the event sequence that selected every address row.
    /// @param address_space Exact space whose old point events are being migrated.
    /// @param scope_start Inclusive 256 KiB aligned start of the requested migration scope.
    /// @return Ordered instruction snapshots paired with their winning legacy event sequences.
    [[nodiscard]] std::vector<std::pair<core::Instruction, std::uint64_t>>
    legacy_listing_scope(const core::AddressSpaceId& address_space, std::uint64_t scope_start) const {
        std::vector<std::pair<core::Instruction, std::uint64_t>> result;
        const auto maximum = scope_start > std::numeric_limits<std::uint64_t>::max() -
                                                   (listing::instruction_chunk_scope_size - 1U)
                                ? std::numeric_limits<std::uint64_t>::max()
                                : scope_start + listing::instruction_chunk_scope_size - 1U;
        std::shared_lock lock(mutex_);
        auto current = instructions_.lower_bound(core::Address{address_space, scope_start});
        while (current != instructions_.end() && current->first.space == address_space &&
               current->first.offset <= maximum) {
            const auto sequence = instruction_sequences_.find(current->first);
            result.emplace_back(current->second, sequence == instruction_sequences_.end() ? 0U : sequence->second);
            ++current;
        }
        return result;
    }

    /// Releases migrated point rows after their immutable chunk and checkpoint have passed validation.
    /// @param address_space Exact space owning the source rows.
    /// @param scope_start Inclusive 256 KiB aligned start of the verified migration scope.
    /// @param source_sequence Maximum source event sequence represented by the verified chunk.
    /// @return Number of selected in-memory rows released; newer concurrent point events remain untouched.
    [[nodiscard]] std::size_t discard_legacy_listing_scope(const core::AddressSpaceId& address_space,
                                                           std::uint64_t scope_start,
                                                           std::uint64_t source_sequence) {
        const auto maximum = scope_start > std::numeric_limits<std::uint64_t>::max() -
                                                   (listing::instruction_chunk_scope_size - 1U)
                                ? std::numeric_limits<std::uint64_t>::max()
                                : scope_start + listing::instruction_chunk_scope_size - 1U;
        std::unique_lock lock(mutex_);
        std::size_t removed{};
        auto current = instructions_.lower_bound(core::Address{address_space, scope_start});
        while (current != instructions_.end() && current->first.space == address_space &&
               current->first.offset <= maximum) {
            const auto address = current->first;
            const auto sequence = instruction_sequences_.find(address);
            if (sequence != instruction_sequences_.end() && sequence->second > source_sequence) {
                ++current;
                continue;
            }
            ++current;
            erase_row(instructions_, address, nullptr);
            erase_row(instruction_sequences_, address, nullptr);
            ++removed;
        }
        return removed;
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

    /// Creates a borrowed read view for non-reference project rows protected by the projection lock.
    [[nodiscard]] model_query::QueryContext query_context() const {
        return {mutex_, revision_, last_modified_at_, instructions_, functions_, regions_, symbols_, types_,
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
        const bool legacy_migration = metadata->owner.producer_id == listing::legacy_listing_migration_producer;
        // Remove only visible rows still attributed to this producer; later legacy point events remain authoritative.
        const auto erase_owned_rows = [&] {
            // A migration publication must retain the old current rows until ProjectSession verifies its lazy view.
            if (legacy_migration)
                return;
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
                // Migration rows are retired only after their checkpointed object passes a separate query check.
                if (!legacy_migration) {
                    const core::Address address{address_space, record.address_offset};
                    erase_row(instructions_, address, journal);
                    erase_row(instruction_sequences_, address, journal);
                }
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
        // Detached projections have no durable manifest, so retain their bounded test/local compatibility view;
        // persistent projects resolve chunk rows lazily and keep only legacy point events in this map.
        for (auto& instruction : instructions) {
            const auto address = instruction.key.address;
            replace_row(instructions_, address, std::move(instruction), journal);
            replace_row(instruction_sequences_, address, event.global_sequence, journal);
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
        if (applied_events_.contains(event.event_id))
            return {};
        if (event.global_sequence <= revision_.value)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Projection event sequence is not strictly increasing"));
        if (event.event_type == "ListingChunkPublished" || event.event_type == "ListingChunkUnpublished") {
            if (const auto applied = apply_listing_chunk_locked(event, journal); !applied)
                return std::unexpected(applied.error());
            replace_row(last_modified_at_, event.aggregate_id, event.created_at, journal);
            insert_member(applied_events_, event.event_id, journal);
            revision_ = core::Revision{event.global_sequence};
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
        if (event.event_type == core::events::analyzer_reference_set_state_changed_event_type) {
            if (event.source_service != "legacy_analysis" || event.aggregate_kind != "analyzer_reference_set")
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Analyzer reference-set event has an unexpected producer or aggregate family"));
            const auto replacement = core::events::decode_analyzer_reference_set(
                event.event_type, event.schema_version, event.payload);
            if (!replacement)
                return std::unexpected(replacement.error());
            // SQLite has already replaced this exact owner in the event transaction; the reducer only advances its
            // entity revision and deliberately retains no reference payloads or lookup buckets in RAM.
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
            if (event.schema_version == 1) {
                auto id = require("id");
                auto name = require("name");
                auto size = required_number("size");
                if (!id || !name || !size)
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::event_corrupt, "Invalid legacy type state event"));
                core::DataTypeDescriptor legacy;
                legacy.id = std::move(*id);
                legacy.name = std::move(*name);
                legacy.kind = core::DataTypeKind::unknown;
                legacy.size = static_cast<std::uint32_t>(*size);
                legacy.alignment = legacy.size == 0 ? 1 : std::min<std::uint32_t>(legacy.size, 8);
                const auto legacy_id = legacy.id;
                replace_row(types_, legacy_id, std::move(legacy), journal);
                replace_row(last_modified_at_, event.aggregate_id, event.created_at, journal);
                insert_member(applied_events_, event.event_id, journal);
                revision_ = core::Revision{event.global_sequence};
                return {};
            }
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
            replace_row(types_, type_id, std::move(type), journal);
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
        } else if (event.event_type == "MemoryStateChanged") {
            auto id = require("id");
            auto space = require("space");
            auto start = number("start");
            auto end = number("end");
            auto name = require("name");
            if (!id || !space || !start || !end || !name || *start > *end)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Invalid memory state event"));
            core::MemoryRegion region;
            region.id = core::EntityId{std::move(*id)};
            region.range =
                core::AddressRange{core::Address{core::AddressSpaceId{std::move(*space)}, *start},
                                   core::Address{core::AddressSpaceId{region.range.start.space.name()}, *end}};
            region.name = std::move(*name);
            region.permissions.readable = fields.contains("r") && fields.at("r") == "1";
            region.permissions.writable = fields.contains("w") && fields.at("w") == "1";
            region.permissions.executable = fields.contains("x") && fields.at("x") == "1";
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
            for (const auto& [entry, current] : functions_) {
                if (entry.space != address.space)
                    continue;
                const bool body_overlaps = std::ranges::any_of(current.body.ranges(), [&](const auto& range) {
                    return range.start.space == address.space && range.start.offset <= invalidation_range.end.offset &&
                           invalidation_range.start.offset <= range.end.offset;
                });
                const bool membership_overlaps = std::ranges::any_of(current.instruction_starts, [&](std::uint64_t start) {
                    return invalidation_start <= start && start <= invalidation_end;
                });
                if (!body_overlaps && !membership_overlaps)
                    continue;
                auto invalidated = current;
                invalidated.instruction_starts.clear();
                invalidated.blocks.clear();
                invalidated.listing_state_stale = true;
                replace_row(functions_, entry, std::move(invalidated), journal);
            }
        } else if (event.event_type == "ListingStateChanged") {
            auto id = require("id");
            auto space = require("space");
            auto address = number("address");
            auto length = number("length");
            auto mnemonic = require("mnemonic");
            auto assembly = require("assembly");
            if (!id || !space || !address || !length || !mnemonic || !assembly)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Invalid listing state event"));
            core::Instruction instruction;
            instruction.key = core::InstructionKey{core::EntityId{std::move(*id)},
                                                   core::Address{core::AddressSpaceId{std::move(*space)}, *address}};
            instruction.length = static_cast<std::size_t>(*length);
            if (fields.contains("bytes")) {
                auto bytes = decode_hex(fields.at("bytes"));
                if (!bytes)
                    return std::unexpected(bytes.error());
                instruction.bytes = core::Bytes{std::move(*bytes)};
            }
            if (fields.contains("instruction_mask")) {
                auto mask = decode_hex(fields.at("instruction_mask"));
                if (!mask)
                    return std::unexpected(mask.error());
                instruction.instruction_mask = std::move(*mask);
            }
            if (fields.contains("operands")) {
                auto operands = decode_operands(fields.at("operands"));
                if (!operands)
                    return std::unexpected(operands.error());
                instruction.operands = std::move(*operands);
            }
            if (fields.contains("flow_kind")) {
                auto flow_kind = number("flow_kind");
                if (!flow_kind || *flow_kind > std::to_underlying(core::FlowKind::return_op))
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::event_corrupt, "Invalid listing flow kind"));
                instruction.flow.kind = static_cast<core::FlowKind>(*flow_kind);
            }
            if (fields.contains("flow_fallthrough"))
                instruction.flow.has_fallthrough = fields.at("flow_fallthrough") == "1";
            if (fields.contains("flow_terminal"))
                instruction.flow.terminal = fields.at("flow_terminal") == "1";
            if (fields.contains("flow_target") && !fields.at("flow_target").empty()) {
                auto target = number("flow_target");
                if (!target)
                    return std::unexpected(target.error());
                instruction.flow.target = core::Address{instruction.key.address.space, *target};
            }
            instruction.mnemonic = std::move(*mnemonic);
            instruction.assembly = std::move(*assembly);
            instruction.pcode.instruction = instruction.key.address;
            instruction.provenance = event.source_service;
            const auto instruction_address = instruction.key.address;
            replace_row(instructions_, instruction_address, std::move(instruction), journal);
            replace_row(instruction_sequences_, instruction_address, event.global_sequence, journal);
        } else if (event.event_type == "FunctionStateChanged") {
            auto id = require("id");
            auto space = require("space");
            auto entry = number("entry");
            auto end = number("end");
            auto name = require("name");
            if (!id || !space || !entry || !end || !name ||
                (!fields.contains("body_range_count") && *entry > *end))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Invalid function state event"));
            core::FunctionSnapshot function;
            function.key = core::FunctionKey{core::EntityId{std::move(*id)},
                                             core::Address{core::AddressSpaceId{std::move(*space)}, *entry}};
            function.name = std::move(*name);
            // Historical function events had no namespace field, so absence remains the global namespace.
            function.namespace_name = fields.contains("namespace") ? fields.at("namespace") : std::string{};
            function.analysis_status = fields.contains("status") ? fields.at("status") : "materialized";
            function.no_return = fields.contains("no_return") && fields.at("no_return") == "1";
            // Old snapshots omit these optional fields; new ones replay the complete CFG instead of losing it.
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
            {
                if (fields.contains("body_range_count")) {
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
                            *end_space != function.key.entry.space.name() || !fields.contains(prefix + "start") ||
                            !fields.contains(prefix + "end"))
                            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                     "Function body range is invalid"));
                        function.body.add(core::AddressRange{
                            core::Address{function.key.entry.space, *start},
                            core::Address{function.key.entry.space, *range_end}});
                        maximum_end = maximum_end ? std::max(*maximum_end, *range_end) : *range_end;
                    }
                    if ((maximum_end && *maximum_end != *end) || (!maximum_end && *end != 0U))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "Function body range summary disagrees with its serialized regions"));
                } else {
                    // Historical schema-1 snapshots stored only the maximum end and necessarily implied one range.
                    function.body.add(
                        core::AddressRange{function.key.entry, core::Address{function.key.entry.space, *end}});
                }
            }
            if (fields.contains("instruction_start_count")) {
                auto count = bounded_count("instruction_start_count");
                if (!count)
                    return std::unexpected(count.error());
                function.instruction_starts.reserve(static_cast<std::size_t>(*count));
                for (std::uint64_t index = 0; index < *count; ++index) {
                    const auto field = "instruction_start." + std::to_string(index);
                    auto start = number(field);
                    if (!fields.contains(field) || !start)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                 "Function instruction-start list is incomplete"));
                    function.instruction_starts.push_back(*start);
                }
            }
            if (fields.contains("block_count")) {
                auto block_count = bounded_count("block_count");
                if (!block_count)
                    return std::unexpected(block_count.error());
                function.blocks.reserve(static_cast<std::size_t>(*block_count));
                for (std::uint64_t block_index = 0; block_index < *block_count; ++block_index) {
                    const auto prefix = "block." + std::to_string(block_index) + ".";
                    auto id = require(prefix + "id");
                    auto kind = number(prefix + "kind");
                    auto range_count = bounded_count(prefix + "range_count");
                    auto instruction_count = bounded_count(prefix + "instruction_count");
                    auto successor_count = bounded_count(prefix + "successor_count");
                    auto predecessor_count = bounded_count(prefix + "predecessor_count");
                    if (!id || !kind || !range_count || !instruction_count || !successor_count || !predecessor_count ||
                        !fields.contains(prefix + "kind") || !fields.contains(prefix + "range_count") ||
                        !fields.contains(prefix + "instruction_count") ||
                        !fields.contains(prefix + "successor_count") ||
                        !fields.contains(prefix + "predecessor_count") ||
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
                            !fields.contains(range_prefix + "start") || !fields.contains(range_prefix + "end"))
                            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                     "Function basic-block range is invalid"));
                        block.ranges.add(
                            core::AddressRange{core::Address{core::AddressSpaceId{std::move(*start_space)}, *start},
                                               core::Address{core::AddressSpaceId{std::move(*end_space)}, *range_end}});
                    }
                    for (std::uint64_t index = 0; index < *instruction_count; ++index) {
                        const auto field = prefix + "instruction." + std::to_string(index);
                        auto address = number(field);
                        if (!fields.contains(field) || !address)
                            return std::unexpected(
                                core::Error::make(core::DiagnosticCode::event_corrupt,
                                                  "Function basic-block instruction list is incomplete"));
                        block.instruction_starts.push_back(*address);
                    }
                    for (std::uint64_t index = 0; index < *successor_count; ++index) {
                        auto successor = require(prefix + "successor." + std::to_string(index));
                        if (!successor)
                            return std::unexpected(successor.error());
                        block.successors.push_back(core::EntityId{std::move(*successor)});
                    }
                    for (std::uint64_t index = 0; index < *predecessor_count; ++index) {
                        auto predecessor = require(prefix + "predecessor." + std::to_string(index));
                        if (!predecessor)
                            return std::unexpected(predecessor.error());
                        block.predecessors.push_back(core::EntityId{std::move(*predecessor)});
                    }
                    function.blocks.push_back(std::move(block));
                }
            }
            if (fields.contains("has_signature") && fields.at("has_signature") == "1") {
                core::FunctionSignature signature;
                if (fields.contains("signature.comment"))
                    signature.comment = fields.at("signature.comment");
                signature.return_type = core::DataTypeId{fields.at("signature.return_type")};
                signature.calling_convention.name = fields.at("signature.calling_convention");
                if (fields.contains("signature.compiler_spec_id"))
                    signature.calling_convention.compiler_spec_id = fields.at("signature.compiler_spec_id");
                signature.variadic = fields.at("signature.variadic") == "1";
                signature.no_return = fields.at("signature.no_return") == "1";
                signature.inline_hint = fields.contains("signature.inline") && fields.at("signature.inline") == "1";
                signature.this_call = fields.contains("signature.this_call") && fields.at("signature.this_call") == "1";
                signature.source = fields.at("signature.source");
                const auto parse_storage = [&](const std::string& prefix) -> std::optional<core::StorageLocation> {
                    const auto space = fields.find(prefix + "space");
                    const auto offset = fields.find(prefix + "offset");
                    const auto size = fields.find(prefix + "size");
                    if (space == fields.end() || offset == fields.end() || size == fields.end())
                        return std::nullopt;
                    try {
                        const auto parsed_offset = std::stoull(offset->second);
                        const auto parsed_size = std::stoul(size->second);
                        if (parsed_size > std::numeric_limits<std::uint32_t>::max())
                            return std::nullopt;
                        return core::StorageLocation{space->second, parsed_offset,
                                                     static_cast<std::uint32_t>(parsed_size)};
                    } catch (const std::exception&) {
                        return std::nullopt;
                    }
                };
                if (fields.contains("signature.return_storage_count")) {
                    const auto count = std::stoull(fields.at("signature.return_storage_count"));
                    for (std::uint64_t index = 0; index < count; ++index) {
                        const auto storage = parse_storage("signature.return_storage." + std::to_string(index) + ".");
                        if (!storage)
                            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                     "Function return storage is invalid"));
                        signature.return_storage.push_back(*storage);
                    }
                }
                const auto parameter_count =
                    static_cast<std::size_t>(std::stoull(fields.at("signature.parameter_count")));
                for (std::size_t index = 0; index < parameter_count; ++index) {
                    const auto prefix = "signature.parameter." + std::to_string(index) + ".";
                    core::FunctionParameter parameter{
                        fields.at(prefix + "name"),
                        core::DataTypeId{fields.at(prefix + "type")},
                        {},
                        static_cast<std::uint32_t>(std::stoul(fields.at(prefix + "ordinal"))),
                        fields.contains(prefix + "indirect") && fields.at(prefix + "indirect") == "1",
                        fields.contains(prefix + "comment") ? fields.at(prefix + "comment") : std::string{}};
                    parameter.id = fields.contains(prefix + "id") ? fields.at(prefix + "id") : std::string{};
                    if (fields.contains(prefix + "storage_count")) {
                        const auto count = std::stoull(fields.at(prefix + "storage_count"));
                        for (std::uint64_t piece = 0; piece < count; ++piece) {
                            const auto storage = parse_storage(prefix + "storage." + std::to_string(piece) + ".");
                            if (!storage)
                                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                         "Function parameter storage is invalid"));
                            parameter.storage.push_back(*storage);
                        }
                    }
                    signature.parameters.push_back(std::move(parameter));
                }
                function.signature = std::move(signature);
            }
            const auto function_entry = function.key.entry;
            replace_row(functions_, function_entry, std::move(function), journal);
        } else if (event.event_type == "SymbolStateChanged") {
            if (event.schema_version != 1U && event.schema_version != 2U && event.schema_version != core::events::symbol_event_schema_version)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Symbol event schema is unsupported"));
            auto id = require("id");
            auto name = require("name");
            if (!id || !name)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Invalid symbol state event"));
            core::Symbol symbol;
            symbol.id = core::EntityId{std::move(*id)};
            symbol.name = std::move(*name);
            symbol.namespace_name = fields.contains("namespace") ? fields.at("namespace") : "";
            if (const auto address = fields.find("address"); address != fields.end() && !address->second.empty()) {
                const auto offset = number("address");
                if (!offset)
                    return std::unexpected(offset.error());
                std::string address_space{"ram"};
                if (event.schema_version >= 2U) {
                    const auto serialized_space = require("address_space");
                    if (!serialized_space || serialized_space->empty())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt, "Addressed symbol event has no address space"));
                    address_space = *serialized_space;
                }
                symbol.address = core::Address{core::AddressSpaceId{std::move(address_space)}, *offset};
            }
            if (const auto priority = fields.find("priority"); priority != fields.end())
                symbol.source_priority = std::stoi(priority->second);
            if (event.schema_version == 1U) {
                // Historical symbol rows omitted classification; stable PE/PDB identity prefixes recover the two
                // imported categories whose consumers require trusted origin metadata during legacy replay.
                if (symbol.id.value().starts_with("import-")) {
                    symbol.kind = core::SymbolKind::external;
                    symbol.primary = true;
                    symbol.source = core::SymbolSource::import;
                } else if (symbol.id.value().starts_with("pdb-")) {
                    symbol.kind = core::SymbolKind::data;
                    symbol.primary = true;
                    symbol.source = core::SymbolSource::pdb;
                }
            } else {
                const auto serialized_external_identity = require("external_identity");
                const auto serialized_kind = require("kind");
                const auto serialized_primary = require("primary");
                const auto serialized_source = require("source");
                const auto serialized_supersedes = require("supersedes");
                if (!serialized_external_identity || !serialized_kind || !serialized_primary || !serialized_source ||
                    !serialized_supersedes)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Symbol event metadata is incomplete"));
                const auto kind = core::events::parse_symbol_kind_key(*serialized_kind);
                const auto source = core::events::parse_symbol_source_key(*serialized_source);
                if (!kind || !source || (*serialized_primary != "0" && *serialized_primary != "1"))
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::event_corrupt, "Symbol event metadata is invalid"));
                symbol.external_identity = *serialized_external_identity;
                symbol.kind = *kind;
                symbol.primary = *serialized_primary == "1";
                symbol.source = *source;
                if (!serialized_supersedes->empty())
                    symbol.supersedes_symbol_id = core::EntityId{*serialized_supersedes};
            }
            // Only v3 symbol events carry type identity; older durable rows replay as untyped symbols.
            if (event.schema_version >= 3U) {
                const auto serialized_data_type = require("data_type");
                if (!serialized_data_type)
                    return std::unexpected(serialized_data_type.error());
                if (!serialized_data_type->empty())
                    symbol.data_type = core::DataTypeId{*serialized_data_type};
            }
            const auto symbol_id = symbol.id;
            replace_row(symbols_, symbol_id, std::move(symbol), journal);
        }
        replace_row(last_modified_at_, event.aggregate_id, event.created_at, journal);
        insert_member(applied_events_, event.event_id, journal);
        revision_ = core::Revision{event.global_sequence};
        return {};
    }

    /// Project identity that scopes this value or operation.
    core::ProjectId project_;
    /// Mutex that protects the associated mutable state from concurrent access.
    mutable std::shared_mutex mutex_;
    /// Project revision associated with this snapshot.
    core::Revision revision_;
    /// Event identities already applied, used to keep replay idempotent.
    std::set<core::EventId> applied_events_;
    /// Decoded instructions that make up the represented function or range.
    std::map<core::Address, core::Instruction> instructions_;
    /// Event sequence used to resolve a legacy point row against a newer or older chunk publication.
    std::map<core::Address, std::uint64_t> instruction_sequences_;
    /// Override identities mapped to edit addresses so history toggles invalidate the same function region.
    std::map<std::string, core::Address> instruction_override_addresses_;
    /// Current chunk publications indexed by exact producer/candidate owner and aligned scope.
    std::map<listing::ListingChunkScopeOwner, std::set<std::uint64_t>> listing_chunk_scopes_;
    /// Projected function records owned or indexed by this value.
    std::map<core::Address, core::FunctionSnapshot> functions_;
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
    /// Listing manifest and current-scope cache pinned to this snapshot's exact project revision.
    std::shared_ptr<storage_listing::SqliteListingQuery> pinned_listing_query_;
    /// Snapshot creation failure retained so reference reads report a revision mismatch instead of returning mixed data.
    std::optional<core::Error> reference_query_error_;
    /// Snapshot creation failure retained so listing reads do not report mixed active publications.
    std::optional<core::Error> listing_query_error_;
    /// Current data-type descriptors indexed by stable type identity.
    std::map<std::string, core::DataTypeDescriptor> types_;
    /// Generated data-type file bindings indexed by file identity.
    std::map<std::string, core::DataTypeFileBinding> type_files_;
    /// Revision at which each data type was last modified.
    std::map<std::string, std::uint64_t> last_modified_at_;
};

} // namespace recode::runtime::projections
