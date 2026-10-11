// Module purpose: This module materializes queryable memory, instruction, function, symbol, reference, and data-type
// state from committed events, and publishes a selected body compatibility view after a resource's authority cut.
// It also merges metadata-only legacy events without overwriting candidate-owned bodies and resolves unique candidate
// bodies even when no legacy function row exists for the entry.
export module recode.runtime.projections.software_model;

import std;
import recode.core;
import recode.core.contracts.projection;
import recode.core.contracts.project_query;
import recode.core.events.event;
import recode.core.events.symbol;
import recode.runtime.projections.software_model.query;
import recode.runtime.projections.software_model.model_fingerprint;
import recode.runtime.hypotheses.store;
import recode.runtime.telemetry;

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

/// Stores the small replay checkpoint needed to validate and avoid duplicate shadow-import retries.
struct LegacyFunctionMigrationCheckpoint final {
    /// Sequence of the latest manifest event for this resource.
    std::uint64_t event_sequence{};
    /// Manifest schema version carried by the event envelope.
    std::uint32_t schema_version{};
    /// Manifest payload version retained for compatibility checks by ProjectSession.
    std::string manifest_version;
    /// Import reducer version used to build this checkpoint, allowing compatible upgrades to resume.
    std::string reducer_version;
    /// Last import outcome, currently `complete` or `partial`.
    std::string import_status;
    /// Type IDs mapped by the manifest so a later reducer can retire no-longer-reachable imports.
    std::vector<std::string> data_type_ids;
};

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

/// Materializes the current software model as immutable-copy query values.
class SoftwareModelProjection final : public core::contracts::IProjection, public core::contracts::IProjectQuery {
public:
    /// Constructs an empty projection for one project identity.
    /// @param project Project identity that scopes this operation.
    explicit SoftwareModelProjection(core::ProjectId project) : project_(std::move(project)) {}

    /// Applies one event idempotently and advances the current revision.
    /// @param event Committed event envelope to encode, apply, or inspect.
    [[nodiscard]] core::Result<void> apply(const core::events::EventEnvelope& event) override {
        return apply_batch(std::span{&event, 1});
    }

    /// Applies a batch atomically, restoring the prior copy on a validation failure.
    /// @param events Committed event envelopes considered by this operation.
    [[nodiscard]] core::Result<void> apply_batch(std::span<const core::events::EventEnvelope> events) override {
        telemetry::Span span{"projection.apply_batch", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "analysis"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.input_event_count", static_cast<std::int64_t>(events.size()));
        std::scoped_lock lock(mutex_);
        const auto instructions = instructions_;
        const auto functions = functions_;
        const auto regions = regions_;
        const auto symbols = symbols_;
        const auto references = references_;
        const auto types = types_;
        const auto type_files = type_files_;
        const auto last_modified_at = last_modified_at_;
        const auto latest_legacy_function_state_sequence = latest_legacy_function_state_sequence_;
        const auto latest_legacy_type_state_sequence = latest_legacy_type_state_sequence_;
        const auto legacy_function_migration_manifests = legacy_function_migration_manifests_;
        const auto semantic_authorities = semantic_authorities_;
        const auto applied = applied_events_;
        const auto revision = revision_;
        // Idempotent appends can splice older event identities into a new draft batch. Applying in caller order
        // would advance the revision watermark past an older, still-unprojected event before that event is visited.
        std::vector<const core::events::EventEnvelope*> ordered_events;
        ordered_events.reserve(events.size());
        for (const auto& event : events)
            ordered_events.push_back(&event);
        std::ranges::stable_sort(ordered_events, {}, [](const auto* event) { return event->global_sequence; });
        // Stage hypothesis mutations in a cloned registry so a later malformed event cannot expose a partial batch.
        auto staged_hypotheses = hypotheses_->clone();
        auto staged_revision = revision_.value;
        auto staged_event_ids = applied_events_;
        std::array<std::size_t, 5> hypothesis_event_counts{};
        std::size_t trace_event_samples{};
        std::size_t suppressed_trace_events{};
        for (std::size_t event_index = 0; event_index < ordered_events.size(); ++event_index) {
            const auto* event = ordered_events[event_index];
            if (event->project == project_ && !staged_event_ids.contains(event->event_id) &&
                event->global_sequence > staged_revision) {
                count_hypothesis_event(*event, hypothesis_event_counts);
                if (const auto applied_hypothesis = apply_hypothesis_event(
                        *staged_hypotheses, *event, span, event_index, trace_event_samples, suppressed_trace_events);
                    !applied_hypothesis) {
                    set_hypothesis_event_summary(span, hypothesis_event_counts, trace_event_samples,
                                                 suppressed_trace_events);
                    span.fail(applied_hypothesis.error(), "hypothesis_event_apply");
                    return std::unexpected(applied_hypothesis.error());
                }
                staged_event_ids.insert(event->event_id);
                staged_revision = event->global_sequence;
            }
        }
        for (std::size_t event_index = 0; event_index < ordered_events.size(); ++event_index) {
            const auto* event = ordered_events[event_index];
            if (const auto result = apply_locked(*event); !result) {
                instructions_ = instructions;
                functions_ = functions;
                regions_ = regions;
                symbols_ = symbols;
                references_ = references;
                types_ = types;
                type_files_ = type_files;
                last_modified_at_ = last_modified_at;
                latest_legacy_function_state_sequence_ = latest_legacy_function_state_sequence;
                latest_legacy_type_state_sequence_ = latest_legacy_type_state_sequence;
                legacy_function_migration_manifests_ = legacy_function_migration_manifests;
                semantic_authorities_ = semantic_authorities;
                applied_events_ = applied;
                revision_ = revision;
                set_hypothesis_event_summary(span, hypothesis_event_counts, trace_event_samples,
                                             suppressed_trace_events);
                span.attribute("recode.projection.failure_event_index", static_cast<std::int64_t>(event_index));
                span.attribute("recode.event.id", event->event_id.value());
                span.attribute("recode.event.type", event->event_type);
                span.fail(result.error(), "event_projection_apply");
                return std::unexpected(result.error());
            }
        }
        hypotheses_ = std::move(staged_hypotheses);
        set_hypothesis_event_summary(span, hypothesis_event_counts, trace_event_samples, suppressed_trace_events);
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
        functions_.clear();
        regions_.clear();
        symbols_.clear();
        references_.clear();
        types_.clear();
        type_files_.clear();
        last_modified_at_.clear();
        latest_legacy_function_state_sequence_ = 0;
        latest_legacy_type_state_sequence_ = 0;
        legacy_function_migration_manifests_.clear();
        semantic_authorities_.clear();
        applied_events_.clear();
        revision_ = core::Revision{0};
        hypotheses_ = std::make_shared<hypotheses::HypothesisStore>();
        auto staged_hypotheses = hypotheses_->clone();
        std::array<std::size_t, 5> hypothesis_event_counts{};
        std::size_t trace_event_samples{};
        std::size_t suppressed_trace_events{};
        for (std::size_t event_index = 0; event_index < events.size(); ++event_index) {
            const auto& event = events[event_index];
            count_hypothesis_event(event, hypothesis_event_counts);
            if (const auto applied_hypothesis = apply_hypothesis_event(
                    *staged_hypotheses, event, span, event_index, trace_event_samples, suppressed_trace_events);
                !applied_hypothesis) {
                set_hypothesis_event_summary(span, hypothesis_event_counts, trace_event_samples,
                                             suppressed_trace_events);
                span.fail(applied_hypothesis.error(), "hypothesis_event_rebuild");
                return std::unexpected(applied_hypothesis.error());
            }
            if (const auto result = apply_locked(event); !result) {
                set_hypothesis_event_summary(span, hypothesis_event_counts, trace_event_samples,
                                             suppressed_trace_events);
                span.attribute("recode.projection.failure_event_index", static_cast<std::int64_t>(event_index));
                span.attribute("recode.event.id", event.event_id.value());
                span.attribute("recode.event.type", event.event_type);
                span.fail(result.error(), "event_rebuild_apply");
                return std::unexpected(result.error());
            }
        }
        hypotheses_ = std::move(staged_hypotheses);
        set_hypothesis_event_summary(span, hypothesis_event_counts, trace_event_samples, suppressed_trace_events);
        span.attribute("recode.projection.final_revision", static_cast<std::int64_t>(revision_.value));
        span.result("rebuilt");
        return {};
    }

    /// Returns the current revision represented by this query view.
    [[nodiscard]] core::Revision current_revision() const override {
        return model_query::SoftwareModelQuery::checkpoint(query_context());
    }

    /// Copies every query-visible partition under one lock so later commits cannot mix revisions for a reader.
    /// @return Shared immutable project-query snapshot containing the same revision as its hypothesis query.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> pinned_snapshot() const override {
        telemetry::Span span{"projection.query_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        std::shared_lock lock(mutex_);
        auto snapshot = std::make_shared<SoftwareModelProjection>(project_);
        snapshot->revision_ = revision_;
        snapshot->applied_events_ = applied_events_;
        snapshot->instructions_ = instructions_;
        snapshot->functions_ = functions_;
        snapshot->regions_ = regions_;
        snapshot->symbols_ = symbols_;
        snapshot->references_ = references_;
        snapshot->types_ = types_;
        snapshot->type_files_ = type_files_;
        snapshot->hypotheses_ = hypotheses_->clone();
        snapshot->semantic_authorities_ = semantic_authorities_;
        snapshot->last_modified_at_ = last_modified_at_;
        snapshot->latest_legacy_function_state_sequence_ = latest_legacy_function_state_sequence_;
        snapshot->latest_legacy_type_state_sequence_ = latest_legacy_type_state_sequence_;
        snapshot->legacy_function_migration_manifests_ = legacy_function_migration_manifests_;
        span.attribute("recode.projection.snapshot_status", "captured");
        span.result("captured");
        return std::shared_ptr<const core::contracts::IProjectQuery>{std::move(snapshot)};
    }

    /// Captures one immutable hypothesis view without holding the software-model projection lock afterward.
    /// @return Shared query snapshot whose registry remains fixed across later committed batches.
    [[nodiscard]] std::shared_ptr<const core::contracts::IHypothesisQuery> hypothesis_query() const override {
        std::shared_lock lock(mutex_);
        return std::make_shared<HypothesisQuerySnapshot>(hypotheses_, revision_);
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
        return model_query::SoftwareModelQuery::partition_page(query_context(), partition, offset, limit);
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
    /// @return Exact page and stable total, or a resource error if function-overlay resolution exceeds its work bound.
    [[nodiscard]] core::Result<core::contracts::ProjectModelEnumerationPage>
    project_model_enumeration_page(const core::contracts::ProjectModelEnumeration& enumeration, std::size_t offset,
                                   std::size_t limit) const override {
        using Kind = core::contracts::ProjectModelEnumerationKind;
        using Page = core::contracts::ProjectModelEnumerationPage;
        using core::contracts::maximum_project_model_enumeration_page_size;
        if (limit == 0U || limit > maximum_project_model_enumeration_page_size)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                  "A project-model enumeration page limit must be from 1 through 64"));
        if (offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()))
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                  "Project-model enumeration page offset exceeds its supported iterator range"));

        std::shared_lock lock(mutex_);
        switch (enumeration.kind) {
            case Kind::functions: {
                Page page{Kind::functions, offset, functions_.size(), std::vector<core::FunctionSnapshot>{}};
                auto& rows = std::get<std::vector<core::FunctionSnapshot>>(page.rows);
                const auto resource = single_function_body_authority_resource_locked();
                if (!resource) {
                    if (hypothesis_function_body_authority_count_locked() > 1U) {
                        page.total_count = 0U;
                        if (offset != 0U)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "Project-model enumeration page offset is outside the empty function collection"));
                        return page;
                    }
                    page.total_count = functions_.size();
                    if (offset > page.total_count)
                        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                                 "Project-model function page offset is out of range"));
                    rows = copy_stable_map_page(functions_, offset, limit);
                    return page;
                }

                constexpr auto maximum_function_overlay_work_items =
                    core::contracts::maximum_project_model_enumeration_rows;
                const auto registry_work =
                    hypotheses_->bounded_query_work_item_count(maximum_function_overlay_work_items);
                if (functions_.size() > maximum_function_overlay_work_items ||
                    registry_work > maximum_function_overlay_work_items - functions_.size())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Function enumeration overlay exceeds its bounded candidate-work budget",
                        "Narrow the analyzer read to exact function entries or reduce the function-body hypothesis "
                        "history before requesting a whole-project enumeration."));

                const HypothesisQuerySnapshot query{hypotheses_, revision_};
                const auto eligible_values = query.eligible_hypotheses();
                if (eligible_values.size() > maximum_function_overlay_work_items)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Function enumeration overlay exceeds its bounded eligible-candidate budget"));
                const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
                const auto candidates = candidate_function_entries_locked(*resource, query, eligible);
                std::set<core::Address> entries;
                for (const auto& [entry, unused] : functions_) {
                    static_cast<void>(unused);
                    entries.insert(entry);
                }
                entries.insert(candidates.begin(), candidates.end());

                std::size_t resolved_count{};
                for (const auto& entry : entries) {
                    const auto stored = functions_.find(entry);
                    std::optional<core::FunctionSnapshot> resolved;
                    if (stored == functions_.end()) {
                        const auto base = candidate_function_shell(entry);
                        resolved = resolve_function_body_locked(base, *resource, query, eligible);
                    } else {
                        resolved = resolve_function_body_locked(stored->second, *resource, query, eligible);
                    }
                    if (!resolved)
                        continue;
                    if (resolved_count >= offset && rows.size() < limit)
                        rows.push_back(std::move(*resolved));
                    ++resolved_count;
                }
                if (offset > resolved_count)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Project-model function page offset is out of range"));
                page.total_count = resolved_count;
                return page;
            }
            case Kind::instructions: {
                Page page{Kind::instructions, offset, instructions_.size(), std::vector<core::Instruction>{}};
                auto& rows = std::get<std::vector<core::Instruction>>(page.rows);
                if (offset > page.total_count)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Project-model instruction page offset is out of range"));
                rows = copy_stable_map_page(instructions_, offset, limit);
                return page;
            }
            case Kind::data_objects: {
                Page page{Kind::data_objects, offset, 0U, std::vector<core::DataObject>{}};
                if (offset != 0U)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Project-model data-object page offset is out of range"));
                return page;
            }
            case Kind::symbols: {
                Page page{Kind::symbols, offset, symbols_.size(), std::vector<core::Symbol>{}};
                auto& rows = std::get<std::vector<core::Symbol>>(page.rows);
                if (offset > page.total_count)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Project-model symbol page offset is out of range"));
                rows = copy_stable_map_page(symbols_, offset, limit);
                return page;
            }
            case Kind::memory_regions: {
                Page page{Kind::memory_regions, offset, regions_.size(), std::vector<core::MemoryRegion>{}};
                auto& rows = std::get<std::vector<core::MemoryRegion>>(page.rows);
                if (offset > page.total_count)
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Project-model memory-region page offset is out of range"));
                rows = copy_stable_map_page(regions_, offset, limit);
                return page;
            }
            case Kind::data_types: {
                Page page{Kind::data_types, offset, types_.size(), std::vector<core::DataTypeDescriptor>{}};
                auto& rows = std::get<std::vector<core::DataTypeDescriptor>>(page.rows);
                if (offset > page.total_count)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Project-model data-type page offset is out of range"));
                rows = copy_stable_map_page(types_, offset, limit);
                return page;
            }
            case Kind::data_type_files: {
                Page page{Kind::data_type_files, offset, type_files_.size(), std::vector<core::DataTypeFileBinding>{}};
                auto& rows = std::get<std::vector<core::DataTypeFileBinding>>(page.rows);
                if (offset > page.total_count)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Project-model type-file page offset is out of range"));
                rows = copy_stable_map_page(type_files_, offset, limit);
                return page;
            }
            default:
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "Project-model enumeration page family is not supported"));
        }
    }

    /// Builds an isolated query epoch after typed hypothesis events without publishing them to project history.
    /// @param events Ordered immutable records, recipes, support operations, and completed producer sets to apply.
    /// @return A query snapshot of the staged support closure, or the first registry validation error.
    /// @sideeffects Clones registry state and emits bounded preview telemetry; project state and event history are
    /// unchanged.
    [[nodiscard]] core::Result<std::shared_ptr<const core::contracts::IHypothesisQuery>>
    preview_hypothesis_events(std::span<const core::events::HypothesisEvent> events) const {
        telemetry::Span span{"projection.hypothesis_preview", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        span.attribute("recode.event.preview_count", static_cast<std::int64_t>(events.size()));
        std::shared_lock lock(mutex_);
        auto staged_hypotheses = hypotheses_->clone();
        std::array<std::size_t, 5U> event_counts{};
        constexpr std::size_t maximum_preview_event_trace_count = 128U;
        span.attribute("recode.event.preview_trace_limit",
                       static_cast<std::int64_t>(maximum_preview_event_trace_count));
        // Keep the same dependency order as durable publication so premise records exist before their recipes and tags.
        for (std::size_t index = 0U; index < events.size(); ++index) {
            const auto& event = events[index];
            std::string_view family{"unknown"};
            const auto applied = std::visit(
                [&](const auto& value) -> core::Result<void> {
                    using Value = std::decay_t<decltype(value)>;
                    if constexpr (std::is_same_v<Value, core::HypothesisRecord>) {
                        family = "hypothesis_record";
                        ++event_counts[0U];
                        const auto result = staged_hypotheses->add_hypothesis(value);
                        if (!result)
                            return std::unexpected(result.error());
                    } else if constexpr (std::is_same_v<Value, core::DerivationRecord>) {
                        family = "derivation_record";
                        ++event_counts[1U];
                        const auto result = staged_hypotheses->add_derivation(value);
                        if (!result)
                            return std::unexpected(result.error());
                    } else if constexpr (std::is_same_v<Value, core::events::HypothesisSupportActivation>) {
                        family = "support_activation";
                        ++event_counts[2U];
                        const auto result = staged_hypotheses->activate(value.derivation_id, value.activation_id);
                        if (!result)
                            return std::unexpected(result.error());
                    } else if constexpr (std::is_same_v<Value, core::events::HypothesisSupportWithdrawal>) {
                        family = "support_withdrawal";
                        ++event_counts[3U];
                        const auto result = staged_hypotheses->withdraw(value.activation_id);
                        if (!result)
                            return std::unexpected(result.error());
                    } else if constexpr (std::is_same_v<Value, core::events::HypothesisProducerPublicationSet>) {
                        family = "producer_publication_set";
                        ++event_counts[4U];
                        const auto result = staged_hypotheses->replace_producer_publication_set(value);
                        if (!result)
                            return std::unexpected(result.error());
                    }
                    return {};
                },
                event);
            if (!applied) {
                span.fail("Hypothesis preview rejected an invalid staged event");
                telemetry::log(
                    telemetry::Severity::error, "hypothesis", "Hypothesis preview rejected a staged event",
                    std::array{
                        telemetry::Field{"recode.event.preview_index", static_cast<std::int64_t>(index)},
                        telemetry::Field{"recode.event.family", std::string{family}},
                        telemetry::Field{"recode.event.preview_count", static_cast<std::int64_t>(events.size())},
                        telemetry::Field{"recode.error.code", static_cast<std::int64_t>(applied.error().code)},
                        telemetry::Field{"recode.error.message", applied.error().message.substr(0U, 512U)},
                        telemetry::Field{"recode.error.remediation", applied.error().remediation.substr(0U, 512U)}});
                return std::unexpected(applied.error());
            }
            // Large preview batches must not turn one diagnostic request into an unbounded per-event log stream.
            if (index < maximum_preview_event_trace_count &&
                telemetry::enabled(telemetry::Severity::trace, "hypothesis"))
                telemetry::log(
                    telemetry::Severity::trace, "hypothesis", "Hypothesis preview staged one event",
                    std::array{telemetry::Field{"recode.event.preview_index", static_cast<std::int64_t>(index)},
                               telemetry::Field{"recode.event.family", std::string{family}}});
        }
        if (events.size() > maximum_preview_event_trace_count &&
            telemetry::enabled(telemetry::Severity::trace, "hypothesis"))
            telemetry::log(telemetry::Severity::trace, "hypothesis",
                           "Hypothesis preview event trace reached its bounded item limit",
                           std::array{telemetry::Field{"recode.event.preview_trace_limit",
                                                       static_cast<std::int64_t>(maximum_preview_event_trace_count)},
                                      telemetry::Field{"recode.event.unlogged_preview_count",
                                                       static_cast<std::int64_t>(events.size() -
                                                                                 maximum_preview_event_trace_count)}});
        auto preview = std::make_shared<HypothesisQuerySnapshot>(std::move(staged_hypotheses), revision_);
        span.result("staged");
        telemetry::log(
            telemetry::Severity::debug, "hypothesis", "Hypothesis preview snapshot was created",
            std::array{
                telemetry::Field{"recode.event.preview_count", static_cast<std::int64_t>(events.size())},
                telemetry::Field{"recode.event.hypothesis_record_count", static_cast<std::int64_t>(event_counts[0U])},
                telemetry::Field{"recode.event.derivation_record_count", static_cast<std::int64_t>(event_counts[1U])},
                telemetry::Field{"recode.event.support_activation_count", static_cast<std::int64_t>(event_counts[2U])},
                telemetry::Field{"recode.event.support_withdrawal_count", static_cast<std::int64_t>(event_counts[3U])},
                telemetry::Field{"recode.event.producer_publication_count",
                                 static_cast<std::int64_t>(event_counts[4U])},
                telemetry::Field{"recode.project.revision", static_cast<std::int64_t>(revision_.value)}});
        return std::shared_ptr<const core::contracts::IHypothesisQuery>{std::move(preview)};
    }

    /// Returns the durable authority mode for one semantic kind in a resource partition.
    /// @param resource_identity Stable artifact identity used by the relevant hypothesis subjects.
    /// @param kind Semantic category whose current migration authority is requested.
    /// @return Hypothesis authority after its recorded cut, otherwise the legacy default.
    [[nodiscard]] core::contracts::SemanticAuthority
    semantic_authority(std::string_view resource_identity, core::contracts::SemanticKind kind) const override {
        std::shared_lock lock(mutex_);
        const auto found = semantic_authorities_.find({std::string{resource_identity}, kind});
        return found == semantic_authorities_.end() ? core::contracts::SemanticAuthority::legacy : found->second;
    }

    /// Returns the most recent durable event timestamp for one aggregate identity.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    [[nodiscard]] std::optional<std::uint64_t> last_modified_at(std::string_view entity_id) const override {
        return model_query::SoftwareModelQuery::last_modified_at(query_context(), entity_id);
    }

    /// Returns a copy of one exact instruction.
    /// @param address Exact address of the instruction to retrieve.
    [[nodiscard]] std::optional<core::Instruction> instruction_at(core::Address address) const override {
        return model_query::SoftwareModelQuery::instruction_at(query_context(), address);
    }

    /// Returns a copy of one function at its entry.
    /// @param address Entry address of the function to retrieve.
    [[nodiscard]] std::optional<core::FunctionSnapshot> function_at(core::Address address) const override {
        std::shared_lock lock(mutex_);
        const auto found = functions_.find(address);
        const auto resource = single_function_body_authority_resource_locked();
        if (!resource) {
            if (hypothesis_function_body_authority_count_locked() > 1U)
                return std::nullopt;
            return found == functions_.end() ? std::nullopt : std::optional{found->second};
        }
        const HypothesisQuerySnapshot query{hypotheses_, revision_};
        const auto eligible_values = query.eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        // A body cut makes candidates sufficient for a read even when no legacy row ever anchored the entry.
        const auto base = found == functions_.end() ? candidate_function_shell(address) : found->second;
        return resolve_function_body_locked(base, *resource, query, eligible);
    }

    /// Returns durable function identity metadata independently from overlays that may make its body ambiguous.
    /// Callers can use its exact name for symbol recovery but must resolve the current snapshot before using its ABI.
    /// @param address Entry address of the legacy function row to retrieve.
    /// @return The stored legacy snapshot, or no value when that source row is absent.
    [[nodiscard]] std::optional<core::FunctionSnapshot> legacy_function_at(core::Address address) const override {
        std::shared_lock lock(mutex_);
        const auto found = functions_.find(address);
        return found == functions_.end() ? std::nullopt : std::optional{found->second};
    }

    /// Returns raw legacy function rows in entry order for shadow import and refresh.
    /// @return Copies of the stored legacy rows without hypothesis-backed body materialization.
    [[nodiscard]] std::vector<core::FunctionSnapshot> legacy_functions() const {
        return model_query::SoftwareModelQuery::functions(query_context());
    }

    /// Returns a copy of the function whose body contains an address.
    /// @param address Address to locate inside a function body.
    [[nodiscard]] std::optional<core::FunctionSnapshot> function_containing(core::Address address) const override {
        std::shared_lock lock(mutex_);
        const auto resource = single_function_body_authority_resource_locked();
        if (!resource && hypothesis_function_body_authority_count_locked() > 1U)
            return std::nullopt;
        const HypothesisQuerySnapshot query{hypotheses_, revision_};
        const auto eligible_values = query.eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        std::map<core::Address, core::FunctionSnapshot> bases = functions_;
        if (resource)
            for (const auto& entry : candidate_function_entries_locked(*resource, query, eligible))
                bases.try_emplace(entry, candidate_function_shell(entry));
        for (const auto& [unused, base] : bases) {
            static_cast<void>(unused);
            const auto function =
                resource ? resolve_function_body_locked(base, *resource, query, eligible) : std::optional{base};
            if (function && function->body.contains(address))
                return function;
        }
        return std::nullopt;
    }

    /// Returns all function snapshots in entry order.
    [[nodiscard]] std::vector<core::FunctionSnapshot> functions() const override {
        std::shared_lock lock(mutex_);
        std::vector<core::FunctionSnapshot> result;
        result.reserve(functions_.size());
        const auto resource = single_function_body_authority_resource_locked();
        if (!resource && hypothesis_function_body_authority_count_locked() > 1U)
            return result;
        const HypothesisQuerySnapshot query{hypotheses_, revision_};
        const auto eligible_values = query.eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        std::map<core::Address, core::FunctionSnapshot> bases = functions_;
        if (resource)
            for (const auto& entry : candidate_function_entries_locked(*resource, query, eligible))
                bases.try_emplace(entry, candidate_function_shell(entry));
        result.reserve(bases.size());
        for (const auto& [unused, base] : bases) {
            static_cast<void>(unused);
            auto function =
                resource ? resolve_function_body_locked(base, *resource, query, eligible) : std::optional{base};
            if (function)
                result.push_back(std::move(*function));
        }
        return result;
    }

    /// Returns all instruction snapshots in address order.
    [[nodiscard]] std::vector<core::Instruction> instructions() const override {
        return model_query::SoftwareModelQuery::instructions(query_context());
    }

    /// Copies only instructions within the requested normalized ranges under one projection lock.
    /// @param ranges Address ranges that bound the operation.
    [[nodiscard]] std::vector<core::Instruction> instructions_in(const core::AddressRangeSet& ranges) const override {
        return model_query::SoftwareModelQuery::instructions_in(query_context(), ranges);
    }

    /// Returns current data objects; data events can be added without changing this read contract.
    [[nodiscard]] std::vector<core::DataObject> data_objects() const override {
        return model_query::SoftwareModelQuery::data_objects(query_context());
    }

    /// Returns copies of references from one address.
    /// @param address Source address whose outgoing references are requested.
    [[nodiscard]] std::vector<core::Reference> references_from(core::Address address) const override {
        return model_query::SoftwareModelQuery::references_from(query_context(), address);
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

    /// Returns a stable read source for the hypothesis registry represented at the current project revision.
    /// @return Shared immutable registry snapshot; its own read views keep each multi-query operation coherent.
    [[nodiscard]] std::shared_ptr<const hypotheses::HypothesisStore> hypothesis_store() const {
        std::shared_lock lock(mutex_);
        return hypotheses_;
    }

    /// Returns the latest legacy function/listing event sequence seen during projection replay.
    /// @return Event sequence used to decide whether a shadow migration checkpoint is stale.
    [[nodiscard]] std::uint64_t latest_legacy_function_state_sequence() const {
        std::shared_lock lock(mutex_);
        return latest_legacy_function_state_sequence_;
    }

    /// Returns the latest legacy data-type event sequence seen during projection replay.
    /// @return Event sequence used to decide whether prototype type-link migration is stale.
    [[nodiscard]] std::uint64_t latest_legacy_type_state_sequence() const {
        std::shared_lock lock(mutex_);
        return latest_legacy_type_state_sequence_;
    }

    /// Returns the latest replayed shadow-import manifest for one resource aggregate.
    /// @param aggregate_id Stable migration aggregate key scoped to the resource identity.
    /// @return The latest manifest event, or no value before a migration has been checkpointed.
    [[nodiscard]] std::optional<LegacyFunctionMigrationCheckpoint>
    legacy_function_migration_manifest(std::string_view aggregate_id) const {
        std::shared_lock lock(mutex_);
        const auto found = legacy_function_migration_manifests_.find(std::string{aggregate_id});
        return found == legacy_function_migration_manifests_.end()
                   ? std::nullopt
                   : std::optional<LegacyFunctionMigrationCheckpoint>{found->second};
    }

private:
    /// Returns the stable reference class for a flow with an explicit address target.
    /// Indirect flow is omitted because its storage-location target is not an address-level cross-reference.
    /// @param kind Decoded instruction flow discriminator.
    /// @return Direct call/jump category, or no value for non-transfer and indirect operations.
    [[nodiscard]] static std::optional<core::ReferenceKind> direct_flow_reference_kind(core::FlowKind kind) noexcept {
        switch (kind) {
            case core::FlowKind::branch:
                return core::ReferenceKind::unconditional_jump;
            case core::FlowKind::conditional_branch:
                return core::ReferenceKind::conditional_jump;
            case core::FlowKind::conditional_call:
                return core::ReferenceKind::conditional_call;
            case core::FlowKind::call:
                return core::ReferenceKind::unconditional_call;
            case core::FlowKind::none:
            case core::FlowKind::indirect_branch:
            case core::FlowKind::indirect_call:
            case core::FlowKind::return_op:
                return std::nullopt;
        }
        return std::nullopt;
    }

    /// Returns a version-stable text key for generated flow-reference identities.
    /// @param kind Semantic reference category to encode into the derived row ID.
    /// @return Fixed schema text independent of enum declaration order.
    [[nodiscard]] static std::string_view reference_kind_key(core::ReferenceKind kind) noexcept {
        switch (kind) {
            case core::ReferenceKind::fallthrough:
                return "fallthrough";
            case core::ReferenceKind::conditional_jump:
                return "conditional-jump";
            case core::ReferenceKind::unconditional_jump:
                return "unconditional-jump";
            case core::ReferenceKind::conditional_call:
                return "conditional-call";
            case core::ReferenceKind::unconditional_call:
                return "unconditional-call";
            case core::ReferenceKind::computed_jump:
                return "computed-jump";
            case core::ReferenceKind::computed_call:
                return "computed-call";
            case core::ReferenceKind::data:
                return "data";
            case core::ReferenceKind::scalar:
                return "scalar";
            case core::ReferenceKind::stack:
                return "stack";
            case core::ReferenceKind::external:
                return "external";
        }
        return "unknown";
    }

    /// Replaces only listing-derived control-flow references for one instruction while preserving other producers.
    /// This deterministic materialization makes direct edges available to queries after replay without running an
    /// analyzer or inventing durable events; future data-reference producers can own separate reference identities.
    /// @param references Mutable projection collection whose matching source rows are replaced in place.
    /// @param instruction Complete decoded listing row whose direct flow facts define the replacement.
    static void replace_listing_flow_references(std::vector<core::Reference>& references,
                                                const core::Instruction& instruction) {
        const auto source = instruction.key.address;
        constexpr std::string_view generated_id_prefix{"listing-flow-reference.v1:"};
        std::erase_if(references, [&](const core::Reference& reference) {
            return reference.source == source && reference.id.value().starts_with(generated_id_prefix);
        });

        const auto append_component = [](std::string& destination, std::string_view value) {
            destination += std::to_string(value.size());
            destination.push_back(':');
            destination.append(value);
        };
        const auto append_reference = [&](core::ReferenceKind kind, const core::Address& target, bool primary) {
            std::string identity{generated_id_prefix};
            append_component(identity, source.space.name());
            append_component(identity, std::to_string(source.offset));
            append_component(identity, reference_kind_key(kind));
            append_component(identity, target.space.name());
            append_component(identity, std::to_string(target.offset));

            core::Reference reference;
            reference.id = core::EntityId{std::move(identity)};
            reference.source = source;
            reference.target = target;
            reference.kind = kind;
            reference.primary = primary;
            reference.provenance = instruction.provenance;
            references.push_back(std::move(reference));
        };

        if (const auto kind = direct_flow_reference_kind(instruction.flow.kind);
            kind && instruction.flow.target)
            append_reference(*kind, *instruction.flow.target, true);

        // Fallthrough is a real decoded edge, but overflow must not wrap into another address-space location.
        if (instruction.flow.has_fallthrough &&
            instruction.length <= std::numeric_limits<std::uint64_t>::max() - source.offset)
            append_reference(core::ReferenceKind::fallthrough,
                             core::Address{source.space, source.offset + instruction.length}, false);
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

    /// Adapts a copy-on-write registry epoch to the portable core query contract.
    class HypothesisQuerySnapshot final : public core::contracts::IHypothesisQuery {
    public:
        /// Retains one immutable registry epoch and its event-log revision for all later reads.
        /// @param store Registry state published at the captured revision.
        /// @param revision Project event revision represented by the registry.
        HypothesisQuerySnapshot(std::shared_ptr<const hypotheses::HypothesisStore> store, core::Revision revision)
            : store_(std::move(store)), revision_(revision) {}

        /// Returns the event revision represented by this registry epoch.
        [[nodiscard]] core::Revision revision() const override {
            return revision_;
        }

        /// Copies one immutable proposition from the captured registry epoch.
        /// @param id Stable proposition identity to look up.
        [[nodiscard]] std::optional<core::HypothesisRecord> hypothesis(const core::HypothesisId& id) const override {
            const auto view = store_->read_view();
            return view.get(id);
        }

        /// Copies one page directly from the captured registry epoch so large payloads are not recopied per page.
        /// @param id Stable proposition identity whose payload is requested.
        /// @param byte_offset First payload byte to copy.
        /// @param max_bytes Maximum payload bytes copied into the result.
        /// @return Small identity metadata and the exact page from this pinned revision, when available.
        [[nodiscard]] std::optional<core::HypothesisPayloadSlice>
        hypothesis_payload_slice(const core::HypothesisId& id, std::size_t byte_offset,
                                 std::size_t max_bytes) const override {
            return store_->payload_slice(id, byte_offset, max_bytes);
        }

        /// Returns a bounded typed graph section without exposing or copying the stored registry record.
        /// @param id Stable immutable CFG/DFG identity to read.
        /// @param section Native graph collection requested by the caller.
        /// @param offset Zero-based section item offset.
        /// @param limit Maximum section item count, bounded by the graph page decoder.
        /// @return Pinned graph page or a diagnostic for unknown graphs and invalid page requests.
        [[nodiscard]] core::Result<core::HighPcodeGraphPage> hypothesis_graph_page(const core::HypothesisId& id,
                                                                                   core::HighPcodeGraphSection section,
                                                                                   std::size_t offset,
                                                                                   std::size_t limit) const override {
            return store_->graph_page(id, section, offset, limit);
        }

        /// Copies one sufficient recipe from the captured registry epoch.
        /// @param id Stable recipe identity to look up.
        [[nodiscard]] std::optional<core::DerivationRecord> derivation(const core::DerivationId& id) const override {
            const auto view = store_->read_view();
            return view.get_derivation(id);
        }

        /// Uses the conclusion index to return one bounded alternative-proof page without scanning unrelated recipes.
        /// @param conclusion Immutable proposition whose direct support explanations are requested.
        /// @param offset Zero-based position in the stable conclusion index.
        /// @param limit Maximum recipe IDs copied; the store accepts values from 1 through 64.
        /// @return A bounded page of stable derivation IDs from the captured registry revision.
        [[nodiscard]] core::Result<core::SupportingDerivationPage>
        supporting_derivations(const core::HypothesisId& conclusion, std::size_t offset,
                               std::size_t limit) const override {
            const auto view = store_->read_view();
            return view.supporting_derivations(conclusion, offset, limit);
        }

        /// Uses direct ownership and premise indexes without crossing into later registry epochs.
        /// @param id Owner, conclusion, or evidence premise whose direct relation is requested.
        /// @param mode Selects owned children, supporting recipes, or recipes that consume this premise.
        /// @param offset Zero-based position in the relation-specific stable index.
        /// @param limit Maximum references copied; the registry accepts values from 1 through 64.
        /// @return Typed direct dependency references from this captured revision.
        [[nodiscard]] core::Result<core::HypothesisDependencyPage>
        hypothesis_dependencies(const core::HypothesisId& id, core::HypothesisDependencyMode mode, std::size_t offset,
                                std::size_t limit) const override {
            const auto view = store_->read_view();
            return view.hypothesis_dependencies(id, mode, offset, limit);
        }

        /// Uses the subject posting list to return a bounded, filtered proposition summary page.
        /// @param subject Stable question anchor whose alternatives are requested.
        /// @param kind Optional exact versioned-kind filter.
        /// @param scope Optional exact applicability-scope filter.
        /// @param offset Zero-based position in the stable filtered identity order.
        /// @param limit Maximum summaries copied; the registry accepts values from 1 through 64.
        /// @return Bounded identity/support summaries from the captured registry revision.
        [[nodiscard]] core::Result<core::HypothesisCandidatePage>
        hypothesis_candidates(const core::SubjectRef& subject, const std::optional<std::string>& kind,
                              const std::optional<core::ScopeRef>& scope, std::size_t offset,
                              std::size_t limit) const override {
            const auto view = store_->read_view();
            return view.hypothesis_candidates(subject, kind, scope, offset, limit);
        }

        /// Traverses supported SameType rows through the endpoint index in the captured registry epoch.
        /// @param source Stable occurrence and interpretation level used as the relation traversal origin.
        /// @param options Scope, condition context, and bounded traversal limits for this exact revision.
        /// @return Typed route view or a diagnostic when the pinned registry contains invalid relation data.
        [[nodiscard]] core::Result<core::SameTypeQueryResult>
        related_types(const core::TypeOccurrenceRef& source, const core::SameTypeQueryOptions& options) const override {
            auto view = store_->read_view();
            return view.related_types(source, options);
        }

        /// Resolves an eligible ABI argument endpoint to exact callee memory-access observations.
        /// @param endpoint Stable call-binding identity whose callee graph supplies the address value.
        /// @return Bounded access-only rows from the captured hypothesis epoch, or the store's validation diagnostic.
        [[nodiscard]] core::Result<core::AbiCallEndpointFieldAccessPage>
        abi_call_endpoint_field_accesses(const core::HypothesisId& endpoint, std::size_t offset,
                                         std::size_t limit) const override {
            const auto view = store_->read_view();
            return view.abi_call_endpoint_field_accesses(endpoint, offset, limit);
        }

        /// Resolves a typed field query entirely inside the captured hypothesis registry epoch.
        /// @param target Stable type occurrence, exact ABI endpoint, or graph-local SSA value to inspect.
        /// @param options Scope, caller context, and bounded page/traversal limits.
        /// @return Field hypotheses with live support provenance and type-equivalence routes.
        [[nodiscard]] core::Result<core::StructFieldQueryPage>
        struct_fields(core::StructFieldQueryTarget target,
                      const core::StructFieldQueryOptions& options) const override {
            auto view = store_->read_view();
            return view.struct_fields(std::move(target), options);
        }

        /// Returns all candidate IDs for one subject without exposing mutable registry storage.
        /// @param subject Stable question anchor whose candidate propositions are requested.
        [[nodiscard]] std::vector<core::HypothesisId> for_subject(const core::SubjectRef& subject) const override {
            const auto view = store_->read_view();
            return view.for_subject(subject);
        }

        /// Uses the registry's subject index to return every exact-entry body alternative.
        /// @param resource_identity Stable artifact/resource key used when the subjects were created.
        /// @param entry Space-aware entry shared by the body candidates.
        /// @return All matching hypothesis IDs in stable order, regardless of current eligibility.
        [[nodiscard]] std::vector<core::HypothesisId>
        function_body_candidates_at(std::string_view resource_identity, const core::Address& entry) const override {
            return for_subject(core::function_body_subject(resource_identity, entry));
        }

        /// Builds one candidate catalogue under a single registry read lease.
        /// @param resource_identity Stable artifact/resource key used when candidate subjects were created.
        /// @param entry Space-aware entry whose complete candidate alternatives are requested.
        /// @return Body payloads, body-owned names, eligibility, and selection state from this immutable epoch.
        [[nodiscard]] core::contracts::FunctionBodyCandidateListing
        function_body_candidate_listing(std::string_view resource_identity, const core::Address& entry) const override {
            core::contracts::FunctionBodyCandidateListing result;
            result.revision = revision_;
            result.selection = function_body_selection_at(resource_identity, entry);
            auto view = store_->read_view();
            const auto eligible_values = view.eligible_hypotheses();
            const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
            const auto body_subject = core::function_body_subject(resource_identity, entry);
            const auto name_subject = core::function_name_subject(resource_identity, entry);
            const auto body_ids = view.for_subject(body_subject);
            const auto name_ids = view.for_subject(name_subject);
            result.candidates.reserve(body_ids.size());
            for (const auto& body_id : body_ids) {
                const auto body_record = view.get(body_id);
                if (!body_record || body_record->identity.kind != "FunctionBodyHypothesis.v1")
                    continue;
                const auto body = core::decode_function_body_hypothesis_payload(body_record->identity.payload_key);
                if (!body || body->entry != entry)
                    continue;
                core::contracts::FunctionBodyCandidate candidate{body_id, *body, eligible.contains(body_id), {}};
                for (const auto& name_id : name_ids) {
                    const auto name = view.get(name_id);
                    if (!name || name->identity.kind != "FunctionNameHypothesis.v1" ||
                        name->identity.required_references != std::vector<core::HypothesisId>{body_id})
                        continue;
                    candidate.names.push_back(core::contracts::FunctionNameCandidate{
                        name_id, name->identity.payload_key, eligible.contains(name_id)});
                }
                std::ranges::sort(candidate.names, {}, &core::contracts::FunctionNameCandidate::id);
                result.candidates.push_back(std::move(candidate));
            }
            std::ranges::sort(result.candidates, {}, &core::contracts::FunctionBodyCandidate::id);
            return result;
        }

        /// Queries the immutable resource/space interval index captured by this snapshot.
        /// @param resource_identity Stable artifact/resource key used when body subjects were created.
        /// @param address Space-aware program address tested against candidate body claims.
        /// @return Every matching candidate identity, regardless of current eligibility.
        [[nodiscard]] std::vector<core::HypothesisId>
        function_body_candidates_containing(std::string_view resource_identity,
                                            const core::Address& address) const override {
            const auto view = store_->read_view();
            return view.function_body_candidates_containing(resource_identity, address);
        }

        /// Uses the registry's subject index to return every exact-entry name alternative.
        /// @param resource_identity Stable artifact/resource key used when the subjects were created.
        /// @param entry Space-aware entry whose names are queried independently from body candidates.
        /// @return All matching name-hypothesis IDs in stable order.
        [[nodiscard]] std::vector<core::HypothesisId>
        function_name_candidates_at(std::string_view resource_identity, const core::Address& entry) const override {
            return for_subject(core::function_name_subject(resource_identity, entry));
        }

        /// Resolves active preference propositions without ranking or mutating the captured candidate partition.
        /// @param resource_identity Stable resource key used by the body's canonical subject.
        /// @param entry Space-aware function entry whose durable selection is requested.
        /// @return One selected candidate, no preference, or an explicit conflicting candidate set.
        [[nodiscard]] core::contracts::FunctionBodySelection
        function_body_selection_at(std::string_view resource_identity, const core::Address& entry) const override {
            auto view = store_->read_view();
            const auto eligible_values = view.eligible_hypotheses();
            const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
            const auto selection_subject = core::function_selection_subject(resource_identity, entry);
            const auto body_subject = core::function_body_subject(resource_identity, entry);
            core::contracts::FunctionBodySelection result;
            for (const auto& preference_id : view.for_subject(selection_subject)) {
                const auto preference = view.get(preference_id);
                if (!preference || preference->identity.kind != "FunctionSelectionPreference.v1" ||
                    preference->identity.required_references.size() != 1U || !eligible.contains(preference_id))
                    continue;
                const core::HypothesisId candidate_id{preference->identity.payload_key};
                if (preference->identity.required_references.front() != candidate_id)
                    continue;
                const auto candidate = view.get(candidate_id);
                if (!candidate || candidate->identity.kind != "FunctionBodyHypothesis.v1" ||
                    candidate->identity.subject != body_subject || !eligible.contains(candidate_id))
                    continue;
                result.preference_hypotheses.push_back(preference_id);
                result.conflicting_candidates.push_back(candidate_id);
            }
            std::ranges::sort(result.preference_hypotheses);
            std::ranges::sort(result.conflicting_candidates);
            result.conflicting_candidates.erase(
                std::unique(result.conflicting_candidates.begin(), result.conflicting_candidates.end()),
                result.conflicting_candidates.end());
            if (result.conflicting_candidates.size() == 1U) {
                result.selected_candidate = result.conflicting_candidates.front();
                result.conflicting_candidates.clear();
            }
            return result;
        }

        /// Computes the grounded eligible set within the captured registry epoch.
        [[nodiscard]] std::vector<core::HypothesisId> eligible_hypotheses() const override {
            const auto view = store_->read_view();
            return view.eligible_hypotheses();
        }

        /// Computes supported recipes whose premises and exact owners are grounded at this revision.
        [[nodiscard]] std::vector<core::DerivationId> eligible_derivations() const override {
            const auto view = store_->read_view();
            return view.eligible_derivations();
        }

        /// Returns active assertion tags without consulting a later registry publication.
        /// @param id Stable recipe identity whose active support tags are requested.
        [[nodiscard]] std::vector<core::SupportActivationId>
        active_activations_of(const core::DerivationId& id) const override {
            const auto view = store_->read_view();
            return view.active_activations_of(id);
        }

        /// Returns the active output tags owned by a producer's prior completed run in this snapshot.
        /// @param producer_id Stable producer namespace used when the prior run was recorded.
        /// @param scope Exact resource partition used by that run.
        /// @return Live derivation/tag pairs in stable order, or an empty list before the first completed run.
        [[nodiscard]] std::vector<std::pair<core::DerivationId, core::SupportActivationId>>
        producer_publication_activations(std::string_view producer_id, const core::ScopeRef& scope) const override {
            const auto view = store_->read_view();
            return view.producer_publication_activations(producer_id, scope);
        }

        /// Resolves one durable assertion tag inside the registry epoch captured by this query.
        /// @param id Support tag whose activated recipe is being inspected.
        /// @return The immutable recipe owner, or no value when the tag is unknown in this snapshot.
        [[nodiscard]] std::optional<core::DerivationRecord>
        derivation_for_activation(const core::SupportActivationId& id) const override {
            const auto view = store_->read_view();
            return view.derivation_for_activation(id);
        }

    private:
        /// Shared ownership keeps the exact immutable registry epoch alive for callers of this query object.
        std::shared_ptr<const hypotheses::HypothesisStore> store_;
        /// Project event revision paired with the immutable registry value.
        core::Revision revision_;
    };

    /// Counts switched body resources so an address-only legacy query never guesses between artifacts.
    /// @return Number of resource partitions that have cut function-body authority to hypotheses.
    [[nodiscard]] std::size_t hypothesis_function_body_authority_count_locked() const {
        std::set<std::string> resources;
        for (const auto& [partition, authority] : semantic_authorities_)
            if (partition.second == core::contracts::SemanticKind::function_body &&
                authority == core::contracts::SemanticAuthority::hypothesis)
                resources.insert(partition.first);
        return resources.size();
    }

    /// Returns the unique switched resource used by this address-only project query contract.
    /// @return The sole hypothesis-backed body resource, or no value when none or multiple resources are switched.
    [[nodiscard]] std::optional<std::string> single_function_body_authority_resource_locked() const {
        std::optional<std::string> resource;
        for (const auto& [partition, authority] : semantic_authorities_)
            if (partition.second == core::contracts::SemanticKind::function_body &&
                authority == core::contracts::SemanticAuthority::hypothesis) {
                if (resource)
                    return std::nullopt;
                resource = partition.first;
            }
        return resource;
    }

    /// Builds a body-only compatibility anchor when an eligible candidate has no legacy function row.
    /// @param entry Space-aware function entry that identifies the candidate-only snapshot.
    /// @return Stable synthetic identity with no name, prototype, or body data from a legacy source.
    [[nodiscard]] static core::FunctionSnapshot candidate_function_shell(const core::Address& entry) {
        const auto space = entry.space.name();
        core::FunctionSnapshot function;
        function.key = core::FunctionKey{core::EntityId{"hypothesis-function.v1:" + std::to_string(space.size()) + ":" +
                                                        space + ":" + std::to_string(entry.offset)},
                                         entry};
        function.analysis_status = "hypothesis-body";
        return function;
    }

    /// Finds every grounded body entry in the selected resource, including entries never seen by a legacy writer.
    /// @param resource_identity Exact artifact identity selected by the authority-cut event.
    /// @param query Immutable hypothesis view captured with the projection lock.
    /// @param eligible Candidate IDs with grounded support in the captured registry epoch.
    /// @return Ordered unique entries whose eligible body records use canonical matching subjects and payloads.
    [[nodiscard]] static std::set<core::Address>
    candidate_function_entries_locked(std::string_view resource_identity, const HypothesisQuerySnapshot& query,
                                      const std::set<core::HypothesisId>& eligible) {
        std::set<core::Address> entries;
        for (const auto& id : eligible) {
            const auto record = query.hypothesis(id);
            if (!record || record->identity.kind != "FunctionBodyHypothesis.v1")
                continue;
            const auto subject = core::decode_function_body_subject(record->identity.subject);
            const auto body = core::decode_function_body_hypothesis_payload(record->identity.payload_key);
            if (!subject || !body || subject->resource_identity != resource_identity || subject->entry != body->entry ||
                record->identity.subject != core::function_body_subject(resource_identity, body->entry))
                continue;
            entries.insert(body->entry);
        }
        return entries;
    }

    /// Replaces only body-owned fields after the resolver finds one eligible body candidate.
    /// @param legacy_function Compatibility snapshot that still owns name and prototype while those kinds are legacy.
    /// @param resource_identity Resource key used to index the selected body's subject.
    /// @param query Immutable hypothesis view captured with the projection lock.
    /// @param eligible Candidate IDs with grounded support in the captured registry epoch.
    /// @return A body-resolved compatibility snapshot, or no value for an ambiguity, conflict, or stale candidate.
    [[nodiscard]] std::optional<core::FunctionSnapshot>
    resolve_function_body_locked(const core::FunctionSnapshot& legacy_function, std::string_view resource_identity,
                                 const HypothesisQuerySnapshot& query,
                                 const std::set<core::HypothesisId>& eligible) const {
        const auto selection = query.function_body_selection_at(resource_identity, legacy_function.key.entry);
        if (!selection.conflicting_candidates.empty())
            return std::nullopt;

        auto selected = selection.selected_candidate;
        if (!selected) {
            std::vector<core::HypothesisId> supported_candidates;
            for (const auto& id : query.function_body_candidates_at(resource_identity, legacy_function.key.entry))
                if (eligible.contains(id))
                    if (const auto record = query.hypothesis(id);
                        record && record->identity.kind == "FunctionBodyHypothesis.v1")
                        supported_candidates.push_back(id);
            // A unique supported interpretation needs no artificial preference; alternatives remain an explicit hole.
            if (supported_candidates.size() != 1U)
                return std::nullopt;
            selected = supported_candidates.front();
        }
        if (!eligible.contains(*selected))
            return std::nullopt;
        const auto record = query.hypothesis(*selected);
        if (!record || record->identity.kind != "FunctionBodyHypothesis.v1" ||
            record->identity.subject != core::function_body_subject(resource_identity, legacy_function.key.entry))
            return std::nullopt;
        const auto body = core::decode_function_body_hypothesis_payload(record->identity.payload_key);
        if (!body || body->entry != legacy_function.key.entry || body->body_ranges.empty())
            return std::nullopt;

        auto resolved = legacy_function;
        resolved.body = core::AddressRangeSet{};
        for (const auto& range : body->body_ranges) {
            if (range.end_exclusive <= range.start)
                return std::nullopt;
            resolved.body.add(core::AddressRange{core::Address{body->entry.space, range.start},
                                                 core::Address{body->entry.space, range.end_exclusive - 1U}});
        }
        resolved.instruction_starts = body->instruction_starts;
        std::vector<core::Instruction> instructions;
        if (!body->instruction_starts.empty()) {
            instructions.reserve(body->instruction_starts.size());
            for (const auto start : body->instruction_starts)
                if (const auto instruction = instructions_.find(core::Address{body->entry.space, start});
                    instruction != instructions_.end())
                    instructions.push_back(instruction->second);
        } else {
            // Older or partial candidates may lack an exact start list; range-bounded recovery avoids copying the
            // entire project listing while still letting the basic-block builder report available decode evidence.
            for (const auto& range : body->body_ranges) {
                auto instruction = instructions_.lower_bound(core::Address{body->entry.space, range.start});
                const auto last = core::Address{body->entry.space, range.end_exclusive - 1U};
                for (; instruction != instructions_.end() && instruction->first <= last; ++instruction)
                    if (instruction->first.space == body->entry.space)
                        instructions.push_back(instruction->second);
            }
        }
        resolved.blocks = core::build_basic_blocks(resolved, instructions);
        return resolved;
    }

    /// Counts the five supported hypothesis event families without retaining event-level identifiers.
    /// @param event Committed envelope whose family is added to the bounded aggregate.
    /// @param counts Fixed-order counters for hypothesis, derivation, activation, withdrawal, and publication-set events.
    static void count_hypothesis_event(const core::events::EventEnvelope& event, std::array<std::size_t, 5>& counts) {
        using namespace core::events;
        if (event.event_type == hypothesis_recorded_event_type)
            ++counts[0];
        else if (event.event_type == derivation_recorded_event_type)
            ++counts[1];
        else if (event.event_type == support_activated_event_type)
            ++counts[2];
        else if (event.event_type == support_withdrawn_event_type)
            ++counts[3];
        else if (event.event_type == producer_publication_set_recorded_event_type)
            ++counts[4];
    }

    /// Attaches bounded family totals and TRACE suppression counts to the owning projection operation.
    /// @param span Aggregate apply or rebuild span that owns the hypothesis replay.
    /// @param counts Fixed-order event-family counts collected during the operation.
    /// @param sampled Number of successful event details recorded at TRACE.
    /// @param suppressed Number of successful event details skipped after the sample cap.
    static void set_hypothesis_event_summary(telemetry::Span& span, const std::array<std::size_t, 5>& counts,
                                             std::size_t sampled, std::size_t suppressed) {
        span.attribute("recode.hypothesis.event.hypothesis_recorded_count", static_cast<std::int64_t>(counts[0]));
        span.attribute("recode.hypothesis.event.derivation_recorded_count", static_cast<std::int64_t>(counts[1]));
        span.attribute("recode.hypothesis.event.support_activated_count", static_cast<std::int64_t>(counts[2]));
        span.attribute("recode.hypothesis.event.support_withdrawn_count", static_cast<std::int64_t>(counts[3]));
        span.attribute("recode.hypothesis.event.publication_set_count", static_cast<std::int64_t>(counts[4]));
        span.attribute("recode.hypothesis.event.trace_sample_count", static_cast<std::int64_t>(sampled));
        span.attribute("recode.hypothesis.event.trace_suppressed_count", static_cast<std::int64_t>(suppressed));
    }

    /// Applies one typed hypothesis event to a privately staged registry before its project revision is published.
    /// @param store Candidate registry that becomes visible only after the enclosing event batch succeeds.
    /// @param event Committed envelope whose body belongs to the hypothesis event schema.
    /// @param batch_span Parent span retaining operation-level summary and decisive failure identity.
    /// @param event_index Zero-based position in the ordered apply or rebuild input.
    /// @param trace_samples Number of successful event details already emitted by this operation.
    /// @param trace_suppressed Number of successful event details suppressed after the operation-level cap.
    /// @return Success for non-hypothesis events or a verified registry mutation; otherwise a replay diagnostic.
    [[nodiscard]] static core::Result<void> apply_hypothesis_event(hypotheses::HypothesisStore& store,
                                                                   const core::events::EventEnvelope& event,
                                                                   telemetry::Span& batch_span, std::size_t event_index,
                                                                   std::size_t& trace_samples,
                                                                   std::size_t& trace_suppressed) {
        using namespace core::events;
        if (event.event_type != hypothesis_recorded_event_type && event.event_type != derivation_recorded_event_type &&
            event.event_type != support_activated_event_type && event.event_type != support_withdrawn_event_type &&
            event.event_type != producer_publication_set_recorded_event_type)
            return {};

        auto decoded = decode_hypothesis_event_payload(event.event_type, event.schema_version, event.payload);
        if (!decoded) {
            batch_span.attribute("recode.projection.failure_event_index", static_cast<std::int64_t>(event_index));
            batch_span.attribute("recode.project.id", event.project.value());
            batch_span.attribute("recode.project.revision", static_cast<std::int64_t>(event.global_sequence));
            batch_span.attribute("recode.event.id", event.event_id.value());
            batch_span.attribute("recode.event.type", event.event_type);
            batch_span.attribute("recode.event.schema_version", static_cast<std::int64_t>(event.schema_version));
            batch_span.attribute("recode.event.payload_bytes", static_cast<std::int64_t>(event.payload.size()));
            telemetry::log(
                telemetry::Severity::error, "hypothesis", "Durable hypothesis event payload failed schema decoding",
                std::array{
                    telemetry::Field{"recode.project.id", event.project.value()},
                    telemetry::Field{"recode.project.revision", static_cast<std::int64_t>(event.global_sequence)},
                    telemetry::Field{"recode.event.id", event.event_id.value()},
                    telemetry::Field{"recode.event.type", event.event_type},
                    telemetry::Field{"recode.event.schema_version", static_cast<std::int64_t>(event.schema_version)},
                    telemetry::Field{"recode.event.payload_bytes", static_cast<std::int64_t>(event.payload.size())},
                    telemetry::Field{"recode.error.code", static_cast<std::int64_t>(decoded.error().code)},
                    telemetry::Field{"recode.error.message", decoded.error().message.substr(0U, 512U)},
                    telemetry::Field{"recode.error.remediation", decoded.error().remediation.substr(0U, 512U)}});
            return std::unexpected(decoded.error());
        }
        auto applied = std::visit(
            [&](const auto& value) -> core::Result<void> {
                using Value = std::decay_t<decltype(value)>;
                if constexpr (std::is_same_v<Value, core::HypothesisRecord>) {
                    const auto registered = store.add_hypothesis(value);
                    if (!registered)
                        return std::unexpected(registered.error());
                } else if constexpr (std::is_same_v<Value, core::DerivationRecord>) {
                    const auto registered = store.add_derivation(value);
                    if (!registered)
                        return std::unexpected(registered.error());
                } else if constexpr (std::is_same_v<Value, HypothesisSupportActivation>) {
                    const auto activated = store.activate(value.derivation_id, value.activation_id);
                    if (!activated)
                        return std::unexpected(activated.error());
                } else if constexpr (std::is_same_v<Value, HypothesisSupportWithdrawal>) {
                    const auto withdrawn = store.withdraw(value.activation_id);
                    if (!withdrawn)
                        return std::unexpected(withdrawn.error());
                } else if constexpr (std::is_same_v<Value, HypothesisProducerPublicationSet>) {
                    const auto replaced = store.replace_producer_publication_set(value);
                    if (!replaced)
                        return std::unexpected(replaced.error());
                }
                return {};
            },
            *decoded);
        if (!applied) {
            batch_span.attribute("recode.projection.failure_event_index", static_cast<std::int64_t>(event_index));
            batch_span.attribute("recode.project.id", event.project.value());
            batch_span.attribute("recode.project.revision", static_cast<std::int64_t>(event.global_sequence));
            batch_span.attribute("recode.event.id", event.event_id.value());
            batch_span.attribute("recode.event.type", event.event_type);
            batch_span.attribute("recode.event.schema_version", static_cast<std::int64_t>(event.schema_version));
            telemetry::log(
                telemetry::Severity::error, "hypothesis", "Durable hypothesis event failed registry validation",
                std::array{
                    telemetry::Field{"recode.project.id", event.project.value()},
                    telemetry::Field{"recode.project.revision", static_cast<std::int64_t>(event.global_sequence)},
                    telemetry::Field{"recode.event.id", event.event_id.value()},
                    telemetry::Field{"recode.event.type", event.event_type},
                    telemetry::Field{"recode.error.code", static_cast<std::int64_t>(applied.error().code)},
                    telemetry::Field{"recode.error.message", applied.error().message.substr(0U, 512U)},
                    telemetry::Field{"recode.error.remediation", applied.error().remediation.substr(0U, 512U)}});
            return std::unexpected(applied.error());
        }
        constexpr std::size_t maximum_success_samples = 64U;
        if (telemetry::enabled(telemetry::Severity::trace, "hypothesis") && trace_samples < maximum_success_samples) {
            ++trace_samples;
            telemetry::log(telemetry::Severity::trace, "hypothesis", "Durable hypothesis event was applied",
                           std::array{telemetry::Field{"recode.project.id", event.project.value()},
                                      telemetry::Field{"recode.project.revision",
                                                       static_cast<std::int64_t>(event.global_sequence)},
                                      telemetry::Field{"recode.event.id", event.event_id.value()},
                                      telemetry::Field{"recode.event.type", event.event_type},
                                      telemetry::Field{"recode.projection.event_index",
                                                       static_cast<std::int64_t>(event_index)}});
        } else if (telemetry::enabled(telemetry::Severity::trace, "hypothesis")) {
            ++trace_suppressed;
        }
        return {};
    }

    /// Creates a borrowed read view whose references remain protected by the projection lock during each query.
    [[nodiscard]] model_query::QueryContext query_context() const {
        return {mutex_,   revision_, last_modified_at_, instructions_, functions_,
                regions_, symbols_,  references_,       types_,        type_files_};
    }

    /// Applies one event while the projection mutex is held.
    /// @param event Committed event envelope to encode, apply, or inspect.
    [[nodiscard]] core::Result<void> apply_locked(const core::events::EventEnvelope& event) {
        if (event.project != project_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Projection received an event for another project"));
        if (applied_events_.contains(event.event_id))
            return {};
        if (event.global_sequence <= revision_.value)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Projection event sequence is not strictly increasing"));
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
            const auto owned_provenance = core::events::analyzer_reference_provenance(
                replacement->scope, replacement->producer_id);
            // A complete set replaces only the exact resource and producer rows; listing flow and other producers
            // remain independent facts even when they share a source address.
            std::erase_if(references_, [&](const core::Reference& reference) {
                return reference.provenance == owned_provenance;
            });
            references_.insert(references_.end(), replacement->references.begin(), replacement->references.end());
        } else if (event.event_type == "TypeRemoved") {
            auto id = require("id");
            if (!id)
                return std::unexpected(id.error());
            types_.erase(*id);
            for (auto& [unused, file] : type_files_)
                file.type_ids.erase(std::remove(file.type_ids.begin(), file.type_ids.end(), *id), file.type_ids.end());
        } else if (event.event_type == "TypeFileRemoved") {
            auto id = require("id");
            if (!id)
                return std::unexpected(id.error());
            type_files_.erase(*id);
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
                types_[legacy.id] = std::move(legacy);
                last_modified_at_[event.aggregate_id] = event.created_at;
                applied_events_.insert(event.event_id);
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
            types_[type.id] = std::move(type);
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
            type_files_[file.id] = std::move(file);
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
            regions_[region.id] = std::move(region);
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
            replace_listing_flow_references(references_, instruction);
            instructions_[instruction.key.address] = std::move(instruction);
        } else if (event.event_type == "FunctionStateChanged" || event.event_type == "FunctionMetadataStateChanged") {
            const bool metadata_only = event.event_type == "FunctionMetadataStateChanged";
            auto id = require("id");
            auto space = require("space");
            auto entry = number("entry");
            auto end = number("end");
            auto name = require("name");
            if (!id || !space || !entry || !end || !name ||
                (!metadata_only && !fields.contains("body_range_count") && *entry > *end))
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
            if (!metadata_only) {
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
            if (metadata_only)
                if (const auto previous = functions_.find(function.key.entry); previous != functions_.end()) {
                    // Metadata changes replace the legacy name/prototype partition while preserving pre-cut body bytes.
                    function.body = previous->second.body;
                    function.instruction_starts = previous->second.instruction_starts;
                    function.blocks = previous->second.blocks;
                }
            functions_[function.key.entry] = std::move(function);
        } else if (event.event_type == core::events::semantic_authority_changed_event_type) {
            if (event.schema_version != core::events::hypothesis_event_schema_version)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Semantic authority event schema is unsupported"));
            auto resource = require("resource");
            auto kind = require("kind");
            auto authority = require("authority");
            if (!resource || resource->empty() || !kind || !authority)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt, "Semantic authority event is incomplete"));
            std::optional<core::contracts::SemanticKind> parsed_kind;
            for (const auto candidate :
                 {core::contracts::SemanticKind::function_body, core::contracts::SemanticKind::function_name,
                  core::contracts::SemanticKind::function_prototype, core::contracts::SemanticKind::data_type})
                if (core::contracts::semantic_kind_key(candidate) == *kind) {
                    parsed_kind = candidate;
                    break;
                }
            // Authority is monotonic in this first migration slice; rollback must use a preserving reader adapter.
            if (!parsed_kind || *authority != "hypothesis")
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Semantic authority event requests an unsupported cut"));
            semantic_authorities_[{*resource, *parsed_kind}] = core::contracts::SemanticAuthority::hypothesis;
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
            symbols_[symbol.id] = std::move(symbol);
        }
        // Migration freshness is derived from replayed source rows, not wall-clock time or unrelated project events.
        if (event.event_type == "ListingStateChanged" || event.event_type == "FunctionStateChanged" ||
            event.event_type == "FunctionMetadataStateChanged")
            latest_legacy_function_state_sequence_ = event.global_sequence;
        else if (event.event_type == "TypeStateChanged" || event.event_type == "TypeRemoved")
            latest_legacy_type_state_sequence_ = event.global_sequence;
        else if (event.event_type == "LegacyFunctionStateMigrationManifestRecorded") {
            LegacyFunctionMigrationCheckpoint checkpoint{
                event.global_sequence,
                event.schema_version,
                fields.contains("manifest_version") ? fields.at("manifest_version") : std::string{},
                fields.contains("reducer") ? fields.at("reducer") : std::string{},
                fields.contains("import_status") ? fields.at("import_status") : std::string{},
                {}};
            // The prior type map bounds cleanup to migrations this reducer previously owned.
            for (const auto& [field, value] : fields)
                if (field.starts_with("data_type_mapping.") && field.ends_with(".type_id") && !value.empty())
                    checkpoint.data_type_ids.push_back(value);
            std::ranges::sort(checkpoint.data_type_ids);
            checkpoint.data_type_ids.erase(
                std::unique(checkpoint.data_type_ids.begin(), checkpoint.data_type_ids.end()),
                checkpoint.data_type_ids.end());
            legacy_function_migration_manifests_[event.aggregate_id] = std::move(checkpoint);
        }
        last_modified_at_[event.aggregate_id] = event.created_at;
        applied_events_.insert(event.event_id);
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
    /// Projected function records owned or indexed by this value.
    std::map<core::Address, core::FunctionSnapshot> functions_;
    /// Current memory regions indexed by their stable project entity identities.
    std::map<core::EntityId, core::MemoryRegion> regions_;
    /// Current symbol snapshots indexed by their stable project entity identities.
    std::map<core::EntityId, core::Symbol> symbols_;
    /// Current cross-reference edges projected from committed events.
    std::vector<core::Reference> references_;
    /// Current data-type descriptors indexed by stable type identity.
    std::map<std::string, core::DataTypeDescriptor> types_;
    /// Generated data-type file bindings indexed by file identity.
    std::map<std::string, core::DataTypeFileBinding> type_files_;
    /// Event-backed semantic registry published atomically with the corresponding projection batch.
    std::shared_ptr<hypotheses::HypothesisStore> hypotheses_{std::make_shared<hypotheses::HypothesisStore>()};
    /// Durable per-resource, per-kind authority cuts; missing entries remain under the legacy event adapter.
    std::map<std::pair<std::string, core::contracts::SemanticKind>, core::contracts::SemanticAuthority>
        semantic_authorities_;
    /// Revision at which each data type was last modified.
    std::map<std::string, std::uint64_t> last_modified_at_;
    /// Last source event that can change the current legacy function/listing snapshot used by shadow import.
    std::uint64_t latest_legacy_function_state_sequence_{};
    /// Last source event that can change a type directly referenced by a current legacy function signature.
    std::uint64_t latest_legacy_type_state_sequence_{};
    /// Latest replayed migration manifests keyed by their stable resource aggregate.
    std::map<std::string, LegacyFunctionMigrationCheckpoint> legacy_function_migration_manifests_;
};

} // namespace recode::runtime::projections
