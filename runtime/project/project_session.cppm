// Module purpose: This module owns one project's event history, commit lane, projections, lock, and analysis lifecycle
// so mutations remain serialized. It also routes user body writes through candidate hypotheses after the per-resource
// function-body authority cut and schedules bounded native analysis waves from newly committed trigger events.
export module recode.runtime.project.session;

import std;

import recode.core;
import analyzer;
import recode.runtime.event_bus;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.analysis.trigger_index;
import recode.runtime.event_store.log;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.projection;
import recode.runtime.workers.pool;
import recode.observability.telemetry;
import recode.service.decompiler;
import recode.service.pe_loader;
import recode.service.sleigh;
import recode.service.analyzers.entry_materialization;
import recode.runtime.project.config;
import recode.runtime.project.state;
import recode.runtime.project.loading.primary_binary_loader;
import recode.runtime.project.analysis.coordinator;
import recode.runtime.project.analysis.legacy_analysis_adapter;
// Make the native engine dependency explicit so MSVC's module scanner builds its interface partitions before the
// project session consumes the decompiler service's private engine imports.
import recode.decompiler;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

export namespace recode::runtime::project {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace pe_service = recode::services::pe_loader;
namespace sleigh_service = recode::services::sleigh;
namespace decompiler_service = recode::services::decompiler;
namespace project_loading = recode::runtime::project::loading;
namespace project_analysis = recode::runtime::project::analysis;

/// Stable event name for an atomic manifest that records which current legacy function rows were shadow-imported.
inline constexpr std::string_view legacy_function_migration_manifest_event_type{
    "LegacyFunctionStateMigrationManifestRecorded"};
/// Names the current migration reducer so opens can safely upgrade older shadow manifests without duplicate imports.
inline constexpr std::string_view legacy_function_import_reducer{"legacy-current-function-import.v4"};
/// Bounds committed trigger envelopes retained while automatic native analysis is waiting or running.
inline constexpr std::size_t maximum_automatic_analysis_pending_events{4096U};
/// Bounds retained payload bytes so a burst of large analysis events cannot exhaust session memory.
inline constexpr std::size_t maximum_automatic_analysis_pending_payload_bytes{32U * 1024U * 1024U};
/// Stops one automatic drain from looping forever if a producer feedback cycle does not reach quiescence.
inline constexpr std::size_t maximum_automatic_analysis_waves{8U};








/// Owns one project's lifecycle, services, authoritative history, and current projection.
class ProjectSession final : public core::contracts::ICommandHandler,
                             public std::enable_shared_from_this<ProjectSession> {
public:
    /// Opens/recover one project directory and rebuilds its current projection from history.
    /// @param config Durable project configuration used to open the session.
    /// @param workers Shared worker pool used to schedule asynchronous work.
    /// @param bus Event bus shared by the project sessions.
    static core::Result<std::shared_ptr<ProjectSession>>
    open(ProjectConfig config, std::shared_ptr<workers::WorkerPool> workers, std::shared_ptr<event_bus::EventBus> bus) {
        telemetry::Span open_span{"project.open", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                  "project"};
        open_span.attribute("recode.project.id", config.id.value());
        std::error_code error;
        const auto fail_open = [&open_span, &config](std::string_view stage, const core::Error& diagnostic)
            -> core::Result<std::shared_ptr<ProjectSession>> {
            open_span.attribute("recode.project.open.failure_stage", stage);
            open_span.attribute("recode.project.id", config.id.value());
            open_span.fail(diagnostic, stage);
            telemetry::log_diagnostic(telemetry::Severity::error, "project", stage, diagnostic);
            return std::unexpected(diagnostic);
        };
        const bool directory_existed = std::filesystem::exists(config.directory, error);
        if (error) {
            auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                "Unable to inspect the project directory",
                                                "Verify that the configured project path is accessible.");
            return fail_open("inspect_directory", diagnostic);
        }
        open_span.attribute("recode.project.directory_preexisting", directory_existed);
        std::filesystem::create_directories(config.directory, error);
        if (error) {
            auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                "Unable to create the project directory",
                                                "Verify the configured project path and available disk permissions.");
            return fail_open("create_directory", diagnostic);
        }
        telemetry::Span event_log_span{"project.open.event_log", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "project"};
        auto log = event_store::AppendOnlyLog::open(config.directory / "events.log");
        if (!log) {
            event_log_span.fail(log.error().message);
            return fail_open("event_log", log.error());
        }
        event_log_span.result("opened");
        auto projection_store =
            std::make_shared<storage::SqliteProjectionStore>(config.directory / "projection.sqlite");
        telemetry::Span sqlite_span{"project.open.sqlite", telemetry::current_operation_id(),
                                    telemetry::SpanKind::internal, "project"};
        if (const auto opened = projection_store->open(config.id); !opened) {
            sqlite_span.fail(opened.error().message);
            return fail_open("sqlite_open", opened.error());
        }
        sqlite_span.result("opened");
        auto projection = std::make_shared<projections::SoftwareModelProjection>(config.id);
        auto session = std::shared_ptr<ProjectSession>(
            new ProjectSession(std::move(config), std::move(workers), std::move(bus), std::move(*log),
                               std::move(projection_store), std::move(projection)));
        if (const auto registered = session->analyzer_registry_->register_analyzer(
                std::make_shared<recode::services::analyzers::EntryMaterializationAnalyzer>());
            !registered) {
            return fail_open("register_core_analyzer", registered.error());
        }
        telemetry::Span rebuild_span{"project.open.recovery", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "project"};
        if (const auto rebuilt = session->coordinator_.rebuild(session->config_.id); !rebuilt) {
            rebuild_span.fail(rebuilt.error().message);
            return fail_open("recovery", rebuilt.error());
        }
        rebuild_span.result("rebuilt");
        session->state_.status = ProjectStatus::open;
        session->state_.revision = session->projection_->checkpoint();
        const bool created = session->state_.revision.value == 0U;
        open_span.attribute("recode.project.open.recovery_revision",
                            static_cast<std::int64_t>(session->state_.revision.value));
        if (session->state_.revision.value == 0) {
            const auto correlation = core::CorrelationId{core::make_identifier("open", session->next_operation_++)};
            const auto created = core::events::project_created(session->config_.id, correlation);
            if (const auto committed = session->commit(std::span{&created, 1}, std::nullopt); !committed)
                return fail_open("create_initial_project_event", committed.error());
        }
        telemetry::Span migration_span{"project.open.legacy_import", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "project"};
        if (const auto migrated = session->import_current_legacy_function_state(); !migrated) {
            migration_span.fail(migrated.error().message);
            return fail_open("legacy_import", migrated.error());
        }
        migration_span.result("complete");
        if (const auto subscribed = session->subscribe_to_automatic_analysis(); !subscribed)
            return fail_open("analysis_trigger_subscription", subscribed.error());
        open_span.attribute("recode.project.open.created", created);
        open_span.attribute("recode.project.open.revision", static_cast<std::int64_t>(session->state_.revision.value));
        open_span.result(created ? "created" : "reopened");
        telemetry::log(telemetry::Severity::info, "project", "Project session opened",
                       std::array{telemetry::Field{"recode.project.id", session->config_.id.value()},
                                  telemetry::Field{"recode.project.open.created", created},
                                  telemetry::Field{"recode.project.open.directory_preexisting", directory_existed},
                                  telemetry::Field{"recode.project.open.revision",
                                                   static_cast<std::int64_t>(session->state_.revision.value)}});
        return session;
    }

    /// Closes services and makes all later mutation requests fail.
    void close() noexcept {
        telemetry::Span span{"project.close", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "project"};
        span.attribute("recode.project.id", config_.id.value());
        std::unique_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed) {
            span.result("already_closed");
            return;
        }
        const auto previous_status = state_.status;
        state_.status = ProjectStatus::closing;
        // Keep the journal writable until an in-flight coordinator can persist its cancelled terminal marker.
        if (active_analysis_operation_)
            active_analysis_operation_->request_cancel();
        {
            // A copied in-flight callback may outlive unsubscribe, so stop its mailbox before removing the observer.
            std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            automatic_analysis_stopping_ = true;
        }
        if (automatic_analysis_subscription_) {
            bus_->unsubscribe(*automatic_analysis_subscription_);
            automatic_analysis_subscription_.reset();
        }
        if (analysis_running_)
            analysis_finished_.wait(lock, [this] { return !analysis_running_; });
        if (log_)
            log_->close();
        state_.status = ProjectStatus::closed;
        span.attribute("recode.project.close.previous_status", project_status_name(previous_status));
        span.attribute("recode.project.close.revision", static_cast<std::int64_t>(state_.revision.value));
        span.result("closed");
        telemetry::log(telemetry::Severity::info, "project", "Project session closed",
                       std::array{telemetry::Field{"recode.project.id", config_.id.value()},
                                  telemetry::Field{"recode.project.close.revision",
                                                   static_cast<std::int64_t>(state_.revision.value)}});
    }

    /// Removes the weak event-bus observer if the owner releases this session without calling close.
    ~ProjectSession() {
        if (automatic_analysis_subscription_)
            bus_->unsubscribe(*automatic_analysis_subscription_);
    }

    /// Returns the stable project identity.
    [[nodiscard]] const core::ProjectId& id() const noexcept {
        return config_.id;
    }

    /// Returns the current lifecycle snapshot.
    [[nodiscard]] ProjectState state() const {
        std::scoped_lock lock(mutex_);
        return state_;
    }

    /// Reads one bounded project-history page from the durable SQLite event index.
    /// @param filter Backend-validated query, exact filters, snapshot watermark, and page boundary.
    /// @return Newest-first event metadata with a stable next sequence, or the storage diagnostic.
    [[nodiscard]] core::Result<core::events::EventHistoryPage>
    event_history_page(const core::events::EventHistoryFilter& filter) const {
        return projection_store_->event_history_page(filter);
    }

    /// Reads payload bytes only for one event selected in an existing immutable history view.
    /// @param event_id Stable event identity supplied by the selected list item.
    /// @param snapshot_sequence Maximum sequence recorded by the list view.
    /// @return Inspector detail when the item belongs to that view, or an empty optional after invalidation.
    [[nodiscard]] core::Result<std::optional<core::events::EventHistoryDetail>>
    event_history_detail(std::string_view event_id, std::uint64_t snapshot_sequence) const {
        return projection_store_->event_history_detail(event_id, snapshot_sequence);
    }

    /// Reads the complete-history kind/source/target choices without hydrating event pages.
    /// @return Sorted distinct facet values or a storage diagnostic.
    [[nodiscard]] core::Result<core::events::EventHistoryFacets> event_history_facets() const {
        return projection_store_->event_history_facets();
    }

    /// Returns the current revision-stamped project query.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> query() const noexcept {
        return projection_;
    }

    /// Returns a candidate catalogue using this session's stable primary-artifact identity.
    /// @param entry Space-aware function entry whose body alternatives are requested.
    /// @return Candidate bodies, body-owned names, selection state, and the captured event revision.
    [[nodiscard]] core::contracts::FunctionBodyCandidateListing
    function_body_candidates_at(const core::Address& entry) const {
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        return projection_->hypothesis_query()->function_body_candidate_listing(artifact_key, entry);
    }

    /// Commits immutable hypothesis operations through the project event lane, including complete producer-set replace.
    /// @param input_events Typed records, recipes, activations, withdrawals, and completed producer sets in dependency
    /// order.
    /// @param expected Expected current project revision for optimistic concurrency; producer replacements require it.
    /// @return Revision committed for the complete batch, or an error without publishing a prefix.
    [[nodiscard]] core::Result<core::Revision>
    publish_hypothesis_events(std::span<const core::events::HypothesisEvent> input_events,
                              std::optional<core::Revision> expected = std::nullopt) {
        return publish_analysis_batch({}, input_events, expected);
    }

    /// Commits ordinary analysis facts and typed hypothesis publications through one validated event batch.
    /// @param ordinary_drafts Compatibility or native event drafts that belong to the same completed analysis result.
    /// @param input_events Typed hypothesis records, recipes, assertions, withdrawals, and completed producer sets.
    /// @param expected Expected project revision for optimistic concurrency and producer read validation.
    /// @return Revision committed for the whole result, or an error before any event in the batch is appended.
    [[nodiscard]] core::Result<core::Revision>
    publish_analysis_batch(std::span<const core::events::EventDraft> ordinary_drafts,
                           std::span<const core::events::HypothesisEvent> input_events,
                           std::optional<core::Revision> expected,
                           std::optional<core::CorrelationId> correlation = std::nullopt) {
        std::scoped_lock lock(mutex_);
        return publish_analysis_batch_locked(ordinary_drafts, input_events, expected, correlation);
    }

private:
    /// Replaces snapshot variables whose storage start is superseded by a source-selected local type.
    /// @param function Immutable function snapshot copied for one decompilation request.
    /// @param overrides Process-local local-variable descriptions derived from the selected source symbol. The function
    /// changes only in this request snapshot; canonical project state remains untouched.
    static void apply_local_variable_overrides(core::FunctionSnapshot& function,
                                               std::vector<core::VariableDescription> overrides) {
        for (auto& override : overrides) {
            if (override.storage.pieces.size() != 1U)
                continue;
            const auto& selected_storage = override.storage.pieces.front();
            std::erase_if(function.variables, [&](const core::VariableDescription& existing) {
                return existing.id == override.id ||
                       (existing.storage.pieces.size() == 1U &&
                        existing.storage.pieces.front().space == selected_storage.space &&
                        existing.storage.pieces.front().offset == selected_storage.offset);
            });
            function.variables.push_back(std::move(override));
        }
    }

    /// Wraps every typed/combined publication so callers receive one structured commit outcome in addition to the
    /// inner span's detailed validation events, including publication paths initiated outside analysis runs.
    /// @param ordinary_drafts Compatibility or native event drafts in this atomic publication.
    /// @param input_events Typed hypothesis records, recipes, activations, withdrawals, and producer replacements.
    /// @param expected Optional project revision that the publication must still match.
    /// @param correlation Optional operation identity shared by the event envelopes.
    /// @return New project revision or the exact preflight/append/projection diagnostic.
    /// @pre The caller owns mutex_ so state and durable publication remain serialized.
    [[nodiscard]] core::Result<core::Revision>
    publish_analysis_batch_locked(std::span<const core::events::EventDraft> ordinary_drafts,
                                  std::span<const core::events::HypothesisEvent> input_events,
                                  std::optional<core::Revision> expected,
                                  std::optional<core::CorrelationId> correlation) {
        telemetry::Span span{"project.hypothesis.publication", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "hypothesis"};
        const auto read_revision = state_.revision;
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.project.read_revision", static_cast<std::int64_t>(read_revision.value));
        span.attribute("recode.event.ordinary_input_count", static_cast<std::int64_t>(ordinary_drafts.size()));
        span.attribute("recode.event.hypothesis_input_count", static_cast<std::int64_t>(input_events.size()));
        if (expected)
            span.attribute("recode.project.expected_revision", static_cast<std::int64_t>(expected->value));
        if (correlation)
            span.attribute("recode.correlation.id", correlation->value());
        telemetry::log(
            telemetry::Severity::debug, "hypothesis", "Hypothesis publication preflight started",
            std::array{
                telemetry::Field{"recode.program.id", config_.id.value()},
                telemetry::Field{"recode.project.read_revision", static_cast<std::int64_t>(read_revision.value)},
                telemetry::Field{"recode.project.expected_revision",
                                 static_cast<std::int64_t>(expected ? expected->value : 0U)},
                telemetry::Field{"recode.project.expected_revision_present", expected.has_value()},
                telemetry::Field{"recode.event.ordinary_input_count",
                                 static_cast<std::int64_t>(ordinary_drafts.size())},
                telemetry::Field{"recode.event.hypothesis_input_count", static_cast<std::int64_t>(input_events.size())},
                telemetry::Field{"recode.correlation.id", correlation ? correlation->value() : std::string{}}});
        auto result = publish_analysis_batch_locked_impl(ordinary_drafts, input_events, expected, correlation);
        if (!result) {
            const auto& error = result.error();
            const bool recoverable = error.code == core::DiagnosticCode::invalid_argument ||
                                     error.code == core::DiagnosticCode::resource_mismatch ||
                                     error.code == core::DiagnosticCode::conflict ||
                                     error.code == core::DiagnosticCode::project_closed;
            span.fail("Hypothesis publication did not commit");
            span.attribute("recode.error.code", static_cast<std::int64_t>(error.code));
            telemetry::log(
                recoverable ? telemetry::Severity::warning : telemetry::Severity::error, "hypothesis",
                "Hypothesis publication failed before a revision was returned",
                std::array{
                    telemetry::Field{"recode.program.id", config_.id.value()},
                    telemetry::Field{"recode.project.revision", static_cast<std::int64_t>(state_.revision.value)},
                    telemetry::Field{"recode.project.read_revision", static_cast<std::int64_t>(read_revision.value)},
                    telemetry::Field{"recode.project.expected_revision",
                                     static_cast<std::int64_t>(expected ? expected->value : 0U)},
                    telemetry::Field{"recode.project.expected_revision_present", expected.has_value()},
                    telemetry::Field{"recode.event.ordinary_input_count",
                                     static_cast<std::int64_t>(ordinary_drafts.size())},
                    telemetry::Field{"recode.event.hypothesis_input_count",
                                     static_cast<std::int64_t>(input_events.size())},
                    telemetry::Field{"recode.correlation.id", correlation ? correlation->value() : std::string{}},
                    telemetry::Field{"recode.error.code", static_cast<std::int64_t>(error.code)},
                    telemetry::Field{"recode.error.message", error.message.substr(0U, 512U)},
                    telemetry::Field{"recode.error.remediation", error.remediation.substr(0U, 512U)}});
            return std::unexpected(error);
        }
        span.attribute("recode.project.committed_revision", static_cast<std::int64_t>(result->value));
        span.result("committed");
        telemetry::log(
            telemetry::Severity::info, "hypothesis", "Hypothesis publication committed atomically",
            std::array{
                telemetry::Field{"recode.program.id", config_.id.value()},
                telemetry::Field{"recode.project.read_revision", static_cast<std::int64_t>(read_revision.value)},
                telemetry::Field{"recode.project.expected_revision",
                                 static_cast<std::int64_t>(expected ? expected->value : 0U)},
                telemetry::Field{"recode.project.expected_revision_present", expected.has_value()},
                telemetry::Field{"recode.project.committed_revision", static_cast<std::int64_t>(result->value)},
                telemetry::Field{"recode.event.ordinary_input_count",
                                 static_cast<std::int64_t>(ordinary_drafts.size())},
                telemetry::Field{"recode.event.hypothesis_input_count", static_cast<std::int64_t>(input_events.size())},
                telemetry::Field{"recode.correlation.id", correlation ? correlation->value() : std::string{}}});
        return *result;
    }

    /// Validates and commits one mixed analysis result while the owning session mutation lock is already held.
    /// @param ordinary_drafts Compatibility or native event drafts that belong to the same completed analysis result.
    /// @param input_events Typed hypothesis records, recipes, assertions, withdrawals, and completed producer sets.
    /// @param expected Expected project revision for optimistic concurrency and producer read validation.
    /// @param correlation Optional operation identity shared by ordinary and typed event envelopes; absent means a
    /// fresh local publication identity is allocated.
    /// @return Revision committed for the whole result, or an error before any event in the batch is appended.
    /// @pre The caller owns mutex_; this avoids recursively locking when AnalysisCoordinator already owns the lane.
    [[nodiscard]] core::Result<core::Revision>
    publish_analysis_batch_locked_impl(std::span<const core::events::EventDraft> ordinary_drafts,
                                       std::span<const core::events::HypothesisEvent> input_events,
                                       std::optional<core::Revision> expected,
                                       std::optional<core::CorrelationId> correlation) {
        telemetry::Span span{"project.analysis_result_publish", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.event.ordinary_input_count", static_cast<std::int64_t>(ordinary_drafts.size()));
        span.attribute("recode.event.hypothesis_input_count", static_cast<std::int64_t>(input_events.size()));
        if (state_.status == ProjectStatus::closed || state_.status == ProjectStatus::closing) {
            span.fail("Project is closed");
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                     "Project is closed or closing"));
        }
        if (ordinary_drafts.empty() && input_events.empty()) {
            span.result("rejected");
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "An analysis publication batch cannot be empty"));
        }

        const auto event_correlation =
            correlation ? *correlation : core::CorrelationId{core::make_identifier("hypothesis", next_operation_++)};
        const auto existing_hypothesis_view = projection_->hypothesis_query();
        std::vector<core::events::HypothesisEvent> events(input_events.begin(), input_events.end());
        std::set<std::pair<std::string, std::string>> producer_scopes;
        bool contains_producer_publication{};
        for (const auto& event : events) {
            const auto* publication = std::get_if<core::events::HypothesisProducerPublicationSet>(&event);
            if (publication == nullptr)
                continue;
            contains_producer_publication = true;
            const auto key = std::pair{publication->producer_id, publication->scope.value()};
            if (publication->producer_id.empty() || publication->producer_version.empty() ||
                publication->scope.value().empty() || publication->read_set_fingerprint.empty() ||
                !producer_scopes.insert(key).second) {
                span.fail("Producer publication batch has an incomplete or duplicate scope identity");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A batch may contain one complete producer publication per non-empty producer/scope key"));
            }
        }
        if (contains_producer_publication && (!expected || *expected != existing_hypothesis_view->revision())) {
            span.fail("Producer publication was not pinned to the read revision");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "A completed producer replacement must pin its commit to the revision used for publication",
                "Rerun or revalidate the producer against the latest hypothesis snapshot, then pass that revision."));
        }

        // A completed producer replaces its whole scoped output set; mirror omitted outputs as withdrawals before
        // previewing the exact transition so old support remains active if the replacement is rejected.
        if (contains_producer_publication) {
            std::vector<core::events::HypothesisEvent> lifecycle_events;
            lifecycle_events.reserve(events.size());
            for (const auto& event : events) {
                const auto* publication = std::get_if<core::events::HypothesisProducerPublicationSet>(&event);
                if (publication == nullptr) {
                    lifecycle_events.push_back(event);
                    continue;
                }
                std::set<std::pair<core::DerivationId, core::SupportActivationId>> retained_outputs;
                for (const auto& activation : publication->activations)
                    retained_outputs.emplace(activation.derivation_id, activation.activation_id);
                const auto previous_outputs = existing_hypothesis_view->producer_publication_activations(
                    publication->producer_id, publication->scope);
                lifecycle_events.push_back(event);
                for (const auto& [derivation_id, activation_id] : previous_outputs)
                    if (!retained_outputs.contains({derivation_id, activation_id}))
                        lifecycle_events.emplace_back(core::events::HypothesisSupportWithdrawal{activation_id});
            }
            events = std::move(lifecycle_events);
        }

        // The projection's copy-on-write reducer validates payloads, ownership, derivations, and support transitions
        // on a private state. This keeps malformed typed events out of the append-only history.
        const auto preview = projection_->preview_hypothesis_events(events);
        if (!preview) {
            span.fail("Hypothesis publication failed staged registry validation");
            return std::unexpected(preview.error());
        }

        std::vector<core::events::EventDraft> drafts;
        drafts.reserve(ordinary_drafts.size() + events.size());
        drafts.insert(drafts.end(), ordinary_drafts.begin(), ordinary_drafts.end());
        for (const auto& event : events) {
            auto draft = std::visit(
                [&](const auto& value) -> core::Result<core::events::EventDraft> {
                    using EventType = std::remove_cvref_t<decltype(value)>;
                    if constexpr (std::is_same_v<EventType, core::HypothesisRecord>)
                        return core::events::hypothesis_recorded(config_.id, value, event_correlation);
                    else if constexpr (std::is_same_v<EventType, core::DerivationRecord>)
                        return core::events::derivation_recorded(config_.id, value, event_correlation);
                    else if constexpr (std::is_same_v<EventType, core::events::HypothesisSupportActivation>)
                        return core::events::support_activated(config_.id, value.derivation_id, value.activation_id,
                                                               event_correlation);
                    else if constexpr (std::is_same_v<EventType, core::events::HypothesisProducerPublicationSet>)
                        return core::events::producer_publication_set_recorded(config_.id, value, event_correlation,
                                                                               value.producer_id);
                    else
                        return core::events::support_withdrawn(config_.id, value.activation_id, event_correlation);
                },
                event);
            if (!draft) {
                span.fail("Hypothesis event validation failed");
                return std::unexpected(draft.error());
            }
            drafts.push_back(std::move(*draft));
        }

        auto committed = commit(drafts, expected);
        if (!committed) {
            span.fail("Hypothesis event batch commit failed");
            return std::unexpected(committed.error());
        }
        span.attribute("recode.event.committed_hypothesis_count", static_cast<std::int64_t>(events.size()));
        span.result("ok");
        return committed->committed_revision;
    }

public:







private:

public:
    /// Persists a complete candidate decompilation's High CFG and DFG as exact-owner hypotheses.
    /// @param candidate_id Supported function-body candidate that owns the graph-local node IDs.
    /// @param decompilation Completed native result carrying that exact candidate identity.
    /// @param expected Expected project revision for the atomic graph/support publication.
    /// @return Graph IDs, extracted condition IDs, their shared export fingerprint, and committed revision.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode_instruction(const core::contracts::DecodeRequest& request) const {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed || !decoder_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable, "Sleigh decoder is not initialized"));
        return decoder_->decode(request);
    }

    /// Returns the processor register name for a project decoder storage range.
    /// @param space_name Address-space name to register or resolve.
    /// @param offset Register storage offset within the named address space.
    /// @param size Register storage width in bytes.
    [[nodiscard]] std::string register_name(std::string_view space_name, std::uint64_t offset,
                                            std::uint32_t size) const {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed || !decoder_)
            return {};
        return decoder_->register_name(space_name, offset, size);
    }

    /// Commits a complete canonical data-type snapshot through the event log.
    /// @param type Data type descriptor to validate, persist, or render.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision> upsert_data_type(core::DataTypeDescriptor type,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        // Type revisions are optimistic-concurrency revisions of the canonical
        // DTO, not the global event-log sequence. Native seeded types may have
        // a DTO revision ahead of the project command sequence.
        const auto requested_name = type.name;
        const auto current_type = projection_->data_type(type.id);
        type.revision = current_type ? current_type->revision + 1 : state_.revision.value + 1;
        type.name = requested_name;
        const auto correlation = core::CorrelationId{core::make_identifier("type", next_operation_++)};
        const auto event = core::events::type_state_changed(config_.id, type, correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits a type snapshot and its generated-file binding in one event batch.
    /// @param type Data type descriptor to validate, persist, or render.
    /// @param file Generated data-type file binding to create, update, or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision>
    upsert_data_type_with_file(core::DataTypeDescriptor type, std::optional<core::DataTypeFileBinding> file,
                               std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        const auto correlation = core::CorrelationId{core::make_identifier("type-batch", next_operation_++)};
        const auto count = file ? 2U : 1U;
        const auto requested_name = type.name;
        const auto current_type = projection_->data_type(type.id);
        type.revision = current_type ? current_type->revision + 1 : state_.revision.value + 1;
        type.name = requested_name;
        if (file) {
            const auto current_file = projection_->data_type_files();
            const auto existing =
                std::ranges::find_if(current_file, [&](const auto& candidate) { return candidate.id == file->id; });
            file->revision = existing == current_file.end() ? state_.revision.value + count : existing->revision + 1;
        }
        std::vector<core::events::EventDraft> events;
        events.push_back(core::events::type_state_changed(config_.id, type, correlation));
        if (file)
            events.push_back(core::events::type_file_state_changed(config_.id, *file, correlation));
        const auto committed = commit(events, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits an ordered generated type-file binding through the event log.
    /// @param file Generated data-type file binding to create, update, or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision>
    upsert_data_type_file(core::DataTypeFileBinding file, std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        file.revision = state_.revision.value + 1;
        const auto correlation = core::CorrelationId{core::make_identifier("type-file", next_operation_++)};
        const auto event = core::events::type_file_state_changed(config_.id, file, correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits a canonical data-type removal through the event log.
    /// @param type_id Stable type identity to resolve.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision> remove_data_type(std::string type_id,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        const auto correlation = core::CorrelationId{core::make_identifier("type-remove", next_operation_++)};
        const auto event = core::events::type_removed(config_.id, std::move(type_id), correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits a generated type-file removal through the event log.
    /// @param file_id Stable identity of the generated file to update or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision>
    remove_data_type_file(std::string file_id, std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        const auto correlation = core::CorrelationId{core::make_identifier("type-file-remove", next_operation_++)};
        const auto event = core::events::type_file_removed(config_.id, std::move(file_id), correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Loads the primary PE, materializes regions, decodes the entry body, and commits all state changes.
    [[nodiscard]] core::Result<LoadSummary> load_primary_binary() {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.load", operation_id, telemetry::SpanKind::internal, "project"};
        span.attribute("recode.program.id", config_.id.value());
        std::scoped_lock lock(mutex_);
        // Event drafts must pass through this session's coordinator so revision updates stay serialized.
        const auto commit_callback = [this](std::span<const core::events::EventDraft> drafts,
                                            std::optional<core::Revision> expected) {
            return commit(drafts, expected);
        };
        // Entry/export bodies use the decoder callback after the loader installs the project's Sleigh instance.
        const auto decode_entry_callback = [this](core::Address entry, const core::CorrelationId& correlation,
                                                  std::optional<core::Address> upper_bound) {
            return decode_entry(entry, correlation, upper_bound);
        };
        return project_loading::PrimaryBinaryLoader::load(config_, state_, next_operation_, loader_, workers_, image_,
                                                          decoder_, decompiler_, architecture_, projection_, span,
                                                          commit_callback, decode_entry_callback);
    }

    /// Starts analysis with the established complete native profile.
    [[nodiscard]] core::Result<AnalysisSummary> analyze() {
        return analyze_impl(std::nullopt);
    }

    /// Starts analysis with one caller-selected analyzer option profile.
    /// @param options Options that configure how this operation runs.
    [[nodiscard]] core::Result<AnalysisSummary> analyze(legacy::AnalysisOptions options) {
        return analyze_impl(std::move(options));
    }

    /// Runs the selected analyzer profile while forwarding best-effort progress to its RPC owner.
    /// @param options Effective native analyzer settings selected by the caller.
    /// @param progress_handler Callback for bounded analyzer and project-publication snapshots.
    [[nodiscard]] core::Result<AnalysisSummary>
    analyze(legacy::AnalysisOptions options, legacy::AnalysisProgressHandler progress_handler) {
        return analyze_impl(std::move(options), std::nullopt, true, std::move(progress_handler));
    }

    /// Runs the project analysis lifecycle and commits the selected analyzer results.
    /// @param selected_options Optional compatibility-profile settings selected by the caller.
    /// @param trigger_batch Optional new-event batch for native-only incremental scheduling.
    /// @param include_legacy_profile Whether this run also executes compatibility analyzers.
    /// @param progress_handler Best-effort observer for manual RPC analysis progress.
    [[nodiscard]] core::Result<AnalysisSummary>
    analyze_impl(std::optional<legacy::AnalysisOptions> selected_options,
                 std::optional<core::events::EventBatch> trigger_batch = std::nullopt,
                 bool include_legacy_profile = true,
                 legacy::AnalysisProgressHandler progress_handler = {}) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.analysis", operation_id, telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        std::unique_lock lock(mutex_);
        // The coordinator releases this mutex during native and legacy analysis, so one lifecycle status prevents a
        // second run from racing publication against the first run's pinned inputs.
        if (state_.status == ProjectStatus::analyzing) {
            const auto error = core::Error::make(
                core::DiagnosticCode::conflict, "Another project analysis run is still active",
                "Wait for the current analysis run to finish before starting another run.");
            span.fail(error, "analysis_already_active");
            return std::unexpected(error);
        }
        if (state_.status == ProjectStatus::closing || state_.status == ProjectStatus::closed) {
            const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                 "Project is closing or closed",
                                                 "Open the project again before starting analysis.");
            span.fail(error, "project_closing");
            return std::unexpected(error);
        }
        {
            const std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            span.attribute("recode.analysis.automatic_scheduler.enabled", automatic_analysis_enabled_);
        }
        // The coordinator borrows this callback so every analysis mutation uses the session commit lane.
        const auto commit_callback = [this, &lock](std::span<const core::events::EventDraft> drafts,
                                                   std::optional<core::Revision> expected) {
            // The terminal-state guard can run during exception unwinding after analyzer work released this lane.
            if (!lock.owns_lock())
                lock.lock();
            return commit(drafts, expected);
        };
        // Analysis results use the typed hypothesis preflight but append alongside compatibility facts only once.
        const auto publish_callback = [this](std::span<const core::events::EventDraft> drafts,
                                             std::span<const core::events::HypothesisEvent> events,
                                             std::optional<core::Revision> expected,
                                             const core::CorrelationId& correlation) {
            return publish_analysis_batch_locked(drafts, events, expected, correlation);
        };
        const auto unlock_commit_lane = [&lock] {
            if (lock.owns_lock())
                lock.unlock();
        };
        const auto relock_commit_lane = [&lock] {
            if (!lock.owns_lock())
                lock.lock();
        };
        auto operation = std::make_shared<core::contracts::OperationControl>();
        active_analysis_operation_ = operation;
        analysis_running_ = true;
        core::Result<AnalysisSummary> result = std::unexpected(
            core::Error::make(core::DiagnosticCode::unknown, "Analysis coordinator did not return a result"));
        try {
            result = project_analysis::AnalysisCoordinator::run(
                config_, state_, next_operation_, *log_, scheduler_, architecture_, projection_, image_, decoder_,
                std::move(selected_options), operation_id, span, unlock_commit_lane, relock_commit_lane,
                commit_callback, publish_callback, std::move(trigger_batch), include_legacy_profile, 0U, operation,
                std::move(progress_handler));
        } catch (const std::exception& error) {
            if (!lock.owns_lock())
                lock.lock();
            span.exception("std.exception", error.what());
            result = std::unexpected(core::Error::make(
                core::DiagnosticCode::unknown, "Analysis coordinator raised an exception",
                std::string{error.what()}.substr(0U, 512U)));
        } catch (...) {
            if (!lock.owns_lock())
                lock.lock();
            span.exception("unknown", "Analysis coordinator raised a non-standard exception");
            result = std::unexpected(
                core::Error::make(core::DiagnosticCode::unknown, "Analysis coordinator raised a non-standard exception"));
        }
        analysis_running_ = false;
        active_analysis_operation_.reset();
        analysis_finished_.notify_all();
        // A failed attempt is retryable once the coordinator has returned and this caller again owns the session lane.
        if (!result && state_.status == ProjectStatus::analyzing)
            state_.status = ProjectStatus::ready;
        bool automatic_analysis_activated{};
        bool automatic_analysis_enabled_after_run{};
        if (include_legacy_profile && result) {
            // Do not schedule load deltas while the user's first full profile is still publishing its own changes.
            std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            if (!automatic_analysis_stopping_ && !automatic_analysis_enabled_) {
                automatic_analysis_enabled_ = true;
                automatic_analysis_activated = true;
            }
            automatic_analysis_enabled_after_run = automatic_analysis_enabled_;
        } else {
            const std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            automatic_analysis_enabled_after_run = automatic_analysis_enabled_;
        }
        span.attribute("recode.analysis.automatic_scheduler.enabled_after_run", automatic_analysis_enabled_after_run);
        if (automatic_analysis_activated)
            telemetry::log(telemetry::Severity::info, "analysis",
                           "Automatic native delta analysis enabled after explicit analysis completed",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()}});
        // A manual pass may have overlapped a queued delta and caused that worker to defer its retained trigger batch.
        if (include_legacy_profile)
            schedule_pending_automatic_analysis();
        return result;
    }
    /// Queues native decompilation of one current function snapshot at the requested priority.
    ///
    /// `function` identifies the current snapshot; `priority` controls worker scheduling, and
    /// `wait_for_capacity` blocks only this caller while a full queue drains.
    /// It returns a task; a missing function snapshot produces a failed task.
    /// The request is queued as one worker operation and may outlive this method call.
    /// @param function Function identity or snapshot to process.
    /// @param priority Scheduling priority assigned to the work.
    /// @param wait_for_capacity Whether submission waits for queue capacity before returning.
    /// @param local_variable_overrides Function-scoped local type selections applied only to this native request.
    /// @param signature_override Optional ABI snapshot to keep local type edits from changing an inferred function
    /// prototype.
    /// @return A queued decompilation task, or a failed task when the current function is unavailable.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::FunctionKey function,
              core::contracts::WorkPriority priority = core::contracts::WorkPriority::interactive,
              bool wait_for_capacity = false,
              std::vector<core::VariableDescription> local_variable_overrides = {},
              std::optional<core::FunctionSignature> signature_override = std::nullopt) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.decompile.prepare", operation_id, telemetry::SpanKind::internal, "project"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.address", core::format_address(function.entry));
        span.attribute("recode.function.address_space", function.entry.space.name());
        span.attribute("recode.function.address_offset_hex", std::format("0x{:x}", function.entry.offset));
        span.attribute("recode.decompile.priority",
                       priority == core::contracts::WorkPriority::interactive ? "interactive"
                       : priority == core::contracts::WorkPriority::analysis  ? "analysis"
                                                                              : "background");
        span.attribute("recode.decompile.wait_for_capacity", wait_for_capacity);
        span.attribute("recode.decompile.signature_override", signature_override.has_value());
        auto current = projection_->function_at(function.entry);
        if (!current || !decompiler_) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "No decoded function/decompiler is available");
            span.fail(error, "prepare_snapshot");
            return submit_error<core::Result<core::Decompilation>>(error);
        }
        // The root snapshot is the native prototype input, including on exact-body candidate routes below.
        if (signature_override)
            current->signature = std::move(signature_override);

        const auto hypothesis_view = projection_->hypothesis_query();
        const auto artifact_identity = config_.primary_artifact.sha256.empty()
                                           ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                           : config_.primary_artifact.sha256;
        const auto candidates = hypothesis_view->function_body_candidate_listing(artifact_identity, function.entry);
        std::vector<core::HypothesisId> exact_candidate_ids;
        for (const auto& candidate : candidates.candidates) {
            if (!candidate.eligible || candidate.body.entry != current->key.entry ||
                candidate.body.entry.space != current->key.entry.space ||
                candidate.body.body_ranges.size() != current->body.ranges().size())
                continue;
            const bool ranges_match = std::ranges::equal(
                candidate.body.body_ranges, current->body.ranges(), [](const auto& claim, const auto& projected) {
                    return projected.end.offset != std::numeric_limits<std::uint64_t>::max() &&
                           projected.start.space == projected.end.space && claim.start == projected.start.offset &&
                           claim.end_exclusive == projected.end.offset + 1U;
                });
            if (!ranges_match)
                continue;
            exact_candidate_ids.push_back(candidate.id);
        }
        std::optional<core::HypothesisId> exact_candidate;
        if (exact_candidate_ids.size() == 1U)
            exact_candidate = exact_candidate_ids.front();
        else if (candidates.selection.selected_candidate &&
                 std::ranges::contains(exact_candidate_ids, *candidates.selection.selected_candidate))
            exact_candidate = candidates.selection.selected_candidate;
        if (exact_candidate) {
            // Route the compatibility request through the candidate completion hook so native graph hypotheses are
            // committed from this one expensive decompilation result, never by scheduling a second decompiler pass.
            span.attribute("recode.hypothesis.candidate_decompile", true);
            span.attribute("recode.hypothesis.graph_publication", "same_decompilation_completion");
            span.attribute("recode.decompile.route", "exact_body_candidate");
            span.attribute("recode.hypothesis.candidate_id", exact_candidate->value());
            span.result("delegated_candidate");
            return decompile_candidate(*exact_candidate, priority, wait_for_capacity, *current,
                                       std::move(local_variable_overrides));
        }

        core::contracts::DecompileRequest request;
        request.function = *current;
        apply_local_variable_overrides(request.function, std::move(local_variable_overrides));
        request.read_revision = projection_->checkpoint();
        request.providers =
            core::contracts::ProviderContext{std::static_pointer_cast<const core::contracts::IPCodeDecoder>(decoder_),
                                             image_, projection_, architecture_};
        auto operation = std::make_shared<core::contracts::OperationControl>();
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.id", current->key.entity.value());
        span.attribute("recode.function.address", core::format_address(current->key.entry));
        span.attribute("recode.decompile.route", "compatibility_snapshot");
        try {
            auto task = decompiler_->decompile(std::move(request),
                                               core::contracts::OperationContext{config_.id, projection_->checkpoint(),
                                                                                 operation->cancellation(), operation,
                                                                                 operation_id},
                                               priority, wait_for_capacity);
            // The service returns a task only after the worker accepts it, so this result names admission accurately.
            span.result("queued");
            return task;
        } catch (const std::exception& error) {
            span.exception("std.exception", error.what());
            throw;
        } catch (...) {
            span.exception("unknown", "Decompilation submission threw a non-standard exception");
            throw;
        }
    }

    /// Queues one supported body hypothesis without replacing the compatibility function projection.
    /// @param candidate_id Durable identity of an eligible FunctionBodyHypothesis.v1 record.
    /// @param priority Scheduling priority assigned to the candidate-specific work.
    /// @param wait_for_capacity Whether submission waits for queue capacity before returning.
    /// @param compatibility_function Optional current function metadata whose body exactly matches this selected
    /// candidate; it is preserved only for compatibility decompilation, while direct candidate requests stay isolated.
    /// @param local_variable_overrides Function-scoped local type selections applied to this candidate request.
    /// @return A task tagged with the exact body hypothesis, or a failed task when ownership/evidence is stale.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile_candidate(core::HypothesisId candidate_id,
                        core::contracts::WorkPriority priority = core::contracts::WorkPriority::interactive,
                        bool wait_for_capacity = false,
                        std::optional<core::FunctionSnapshot> compatibility_function = std::nullopt,
                        std::vector<core::VariableDescription> local_variable_overrides = {}) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.decompile.candidate.prepare", operation_id, telemetry::SpanKind::internal,
                             "project"};
        const auto hypothesis_view = projection_->hypothesis_query();
        const auto eligible_values = hypothesis_view->eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        const auto candidate = hypothesis_view->hypothesis(candidate_id);
        if (!candidate || candidate->identity.kind != "FunctionBodyHypothesis.v1" || !eligible.contains(candidate_id)) {
            span.fail("Candidate body is missing or unsupported");
            return submit_error<core::Result<core::Decompilation>>(core::Error::make(
                core::DiagnosticCode::conflict, "The requested function-body candidate is not currently supported",
                "Refresh function candidates and select a supported body before decompiling it."));
        }

        const auto subject = core::decode_function_body_subject(candidate->identity.subject);
        const auto body = core::decode_function_body_hypothesis_payload(candidate->identity.payload_key);
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        if (!subject || !body || subject->resource_identity != artifact_key || subject->entry != body->entry ||
            candidate->identity.subject != core::function_body_subject(artifact_key, body->entry)) {
            span.fail("Candidate body subject or payload does not belong to the open primary artifact");
            return submit_error<core::Result<core::Decompilation>>(core::Error::make(
                core::DiagnosticCode::conflict,
                "The requested body candidate does not match the open artifact and its canonical entry",
                "Refresh analysis for the active artifact and retry with one of its candidate IDs."));
        }
        auto function = projection_->function_at(body->entry);
        if (!function || !decompiler_) {
            span.fail("No current function/decompiler is available for the candidate entry");
            return submit_error<core::Result<core::Decompilation>>(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "No decoded function/decompiler is available",
                "Load and analyze the primary binary before requesting candidate decompilation."));
        }

        function->body = {};
        for (const auto& range : body->body_ranges)
            function->body.add(core::AddressRange{core::Address{body->entry.space, range.start},
                                                  core::Address{body->entry.space, range.end_exclusive - 1U}});
        function->instruction_starts = body->instruction_starts;
        function->blocks.clear();
        function->signature.reset();
        function->variables.clear();
        function->stack_frame.reset();
        function->no_return = false;
        function->thunk_target.reset();
        function->external = false;
        function->source = "hypothesis:" + candidate_id.value();

        if (compatibility_function && compatibility_function->key == function->key) {
            // A matching body candidate supplies immutable code evidence, but the compatibility caller still owns
            // the current user prototype and variable names needed for typed native rendering.
            function->name = compatibility_function->name;
            function->signature = compatibility_function->signature;
            function->variables = compatibility_function->variables;
            function->stack_frame = compatibility_function->stack_frame;
            function->no_return = compatibility_function->no_return;
            function->thunk_target = compatibility_function->thunk_target;
            function->external = compatibility_function->external;
        }

        // Reusing a current decode is safe only when its exact bytes agree with the immutable candidate evidence.
        for (const auto& evidence : body->instruction_evidence)
            if (const auto decoded = projection_->instruction_at(core::Address{body->entry.space, evidence.start});
                decoded && decoded->bytes.values() != evidence.bytes) {
                span.fail("Candidate instruction bytes differ from the currently loaded artifact");
                return submit_error<core::Result<core::Decompilation>>(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "The candidate's decoder evidence no longer matches the loaded instruction bytes",
                    "Reload the matching artifact and refresh candidate analysis before decompiling."));
            }

        std::set<std::string> supported_names;
        for (const auto& name_id : hypothesis_view->function_name_candidates_at(artifact_key, body->entry))
            if (eligible.contains(name_id))
                if (const auto name = hypothesis_view->hypothesis(name_id);
                    name && name->identity.kind == "FunctionNameHypothesis.v1" &&
                    name->identity.required_references == std::vector<core::HypothesisId>{candidate_id} &&
                    !name->identity.payload_key.empty())
                    supported_names.insert(name->identity.payload_key);
        if (supported_names.size() == 1U)
            function->name = *supported_names.begin();
        else
            // A shared legacy name may belong to another body; use a stable generated spelling until one name is
            // supported uniquely by this exact candidate.
            function->name = "FUN_" + std::format("{:X}", body->entry.offset);
        const auto candidate_instructions = projection_->instructions_in(function->body);
        function->blocks = core::build_basic_blocks(*function, candidate_instructions);
        apply_local_variable_overrides(*function, std::move(local_variable_overrides));

        core::contracts::DecompileRequest request;
        request.function = std::move(*function);
        request.body_hypothesis = candidate_id;
        request.read_revision = hypothesis_view->revision();
        request.providers =
            core::contracts::ProviderContext{std::static_pointer_cast<const core::contracts::IPCodeDecoder>(decoder_),
                                             image_, projection_, architecture_};
        auto operation = std::make_shared<core::contracts::OperationControl>();
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.address", static_cast<std::int64_t>(body->entry.offset));
        span.attribute("recode.hypothesis.candidate_decompile", true);
        span.result("queued");
        return decompiler_->decompile(std::move(request),
                                      core::contracts::OperationContext{config_.id, hypothesis_view->revision(),
                                                                        operation->cancellation(), operation,
                                                                        operation_id},
                                      priority, wait_for_capacity);
    }

    /// Decompiles function keys in bounded worker-pool waves and preserves their input order.
    ///
    /// `functions` are submitted in order and `consume_wave` receives each bounded result span with its first index.
    /// It returns an error on submission, worker, or consumer failure after draining the active wave.
    /// The consumer span is valid only for its call, so no project-sized result vector is retained.
    /// @param functions Function identities or snapshots to decompile as one batch.
    /// @param consume_wave Callback that consumes one coalesced trigger wave.
    [[nodiscard]] core::Result<void> decompile_batch(std::span<const core::FunctionKey> functions,
                                                     const core::contracts::DecompilationBatchConsumer& consume_wave) {
        telemetry::Span span{"project.decompile.batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.decompiler.batch_function_count", static_cast<std::int64_t>(functions.size()));
        if (functions.empty()) {
            span.result("empty");
            return {};
        }
        if (!consume_wave) {
            span.fail("Batch result consumer is unavailable");
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Batch decompilation requires a result consumer"));
        }
        const auto wave_size = std::max<std::size_t>(1, std::min(workers_->worker_count(), workers_->queue_capacity()));
        span.attribute("recode.decompiler.batch_wave_size", static_cast<std::int64_t>(wave_size));
        std::size_t non_complete_count{};
        std::array<std::size_t, 4> status_counts{};
        std::size_t returned_error_count{};
        std::size_t task_exception_count{};
        std::size_t submission_exception_count{};
        std::size_t consumer_failure_count{};
        double consume_wave_duration_ms{};
        std::uint64_t aggregate_c_output_bytes{};
        std::uint64_t aggregate_high_pcode_bytes{};
        std::uint64_t aggregate_control_flow_bytes{};
        std::uint64_t aggregate_instruction_count{};
        std::uint64_t aggregate_markup_node_count{};
        std::uint64_t aggregate_warning_record_count{};
        std::uint64_t aggregate_warning_comment_count{};
        std::uint64_t aggregate_error_count{};
        std::size_t functions_with_warnings{};
        std::size_t functions_with_errors{};
        std::uint64_t maximum_function_c_output_bytes{};
        bool aggregate_size_saturated{};
        const auto add_saturated = [&aggregate_size_saturated](std::uint64_t& total, std::uint64_t increment) {
            if (increment > std::numeric_limits<std::uint64_t>::max() - total) {
                total = std::numeric_limits<std::uint64_t>::max();
                aggregate_size_saturated = true;
            } else {
                total += increment;
            }
        };
        std::string failure_stage{"none"};
        const auto status_index = [](core::DecompilationStatus status) {
            switch (status) {
                case core::DecompilationStatus::complete:
                    return 0U;
                case core::DecompilationStatus::timeout:
                    return 1U;
                case core::DecompilationStatus::cancelled:
                    return 2U;
                case core::DecompilationStatus::failed:
                    return 3U;
            }
            return 3U;
        };
        for (std::size_t offset = 0; offset < functions.size(); offset += wave_size) {
            const auto count = std::min(wave_size, functions.size() - offset);
            std::vector<core::contracts::Task<core::Result<core::Decompilation>>> tasks;
            tasks.reserve(count);
            std::optional<core::Error> submission_error;
            for (std::size_t index = 0; index < count; ++index) {
                try {
                    tasks.push_back(
                        decompile(functions[offset + index], core::contracts::WorkPriority::background, true));
                } catch (const std::exception& error) {
                    submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable, error.what());
                    ++submission_exception_count;
                    failure_stage = "submission_exception";
                    break;
                } catch (...) {
                    submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Batch decompilation could not queue a worker task");
                    ++submission_exception_count;
                    failure_stage = "submission_exception";
                    break;
                }
            }
            std::vector<core::Result<core::Decompilation>> wave_results;
            wave_results.reserve(tasks.size());
            for (const auto& task : tasks) {
                try {
                    auto result = task.get();
                    if (!result) {
                        ++returned_error_count;
                        if (failure_stage == "none")
                            failure_stage = "task_returned_error";
                    }
                    if (!result && !submission_error)
                        submission_error = result.error();
                    wave_results.push_back(std::move(result));
                } catch (const std::exception& error) {
                    ++task_exception_count;
                    if (failure_stage == "none")
                        failure_stage = "task_exception";
                    if (!submission_error)
                        submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable, error.what());
                    wave_results.push_back(std::unexpected(*submission_error));
                } catch (...) {
                    ++task_exception_count;
                    if (failure_stage == "none")
                        failure_stage = "task_exception";
                    if (!submission_error)
                        submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Batch decompilation worker raised an unknown exception");
                    wave_results.push_back(std::unexpected(*submission_error));
                }
            }
            // Shared futures retain their results until destruction, so release them before conversion/output work.
            tasks.clear();
            if (submission_error) {
                span.attribute("recode.decompiler.batch.failure_stage", failure_stage);
                span.attribute("recode.decompiler.batch.returned_error_count",
                               static_cast<std::int64_t>(returned_error_count));
                span.attribute("recode.decompiler.batch.task_exception_count",
                               static_cast<std::int64_t>(task_exception_count));
                span.attribute("recode.decompiler.batch.submission_exception_count",
                               static_cast<std::int64_t>(submission_exception_count));
                span.fail(*submission_error, failure_stage);
                return std::unexpected(std::move(*submission_error));
            }
            std::vector<core::Decompilation> completed_wave;
            completed_wave.reserve(wave_results.size());
            for (auto& result : wave_results) {
                completed_wave.push_back(std::move(*result));
                const auto& decompilation = completed_wave.back();
                ++status_counts[status_index(decompilation.status)];
                add_saturated(aggregate_c_output_bytes, decompilation.c_source.size());
                add_saturated(aggregate_high_pcode_bytes, decompilation.high_pcode.size());
                add_saturated(aggregate_control_flow_bytes, decompilation.control_flow_text.size());
                add_saturated(aggregate_instruction_count, decompilation.raw_instructions.size());
                add_saturated(aggregate_markup_node_count, decompilation.markup_nodes.size());
                add_saturated(aggregate_warning_record_count, decompilation.output_warning_record_count);
                add_saturated(aggregate_warning_comment_count, decompilation.output_warning_comment_count);
                add_saturated(aggregate_error_count, decompilation.output_error_count);
                maximum_function_c_output_bytes =
                    std::max<std::uint64_t>(maximum_function_c_output_bytes, decompilation.c_source.size());
                functions_with_warnings += static_cast<std::size_t>(decompilation.output_warning_comment_count != 0U);
                functions_with_errors += static_cast<std::size_t>(decompilation.output_error_count != 0U);
                if (decompilation.status != core::DecompilationStatus::complete)
                    ++non_complete_count;
            }
            const auto consume_started_at = std::chrono::steady_clock::now();
            auto consumed = consume_wave(offset, completed_wave);
            consume_wave_duration_ms +=
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - consume_started_at)
                    .count();
            if (!consumed) {
                ++consumer_failure_count;
                failure_stage = "consume_wave";
                span.attribute("recode.decompiler.batch.failure_stage", failure_stage);
                span.fail(consumed.error(), failure_stage);
                return std::unexpected(consumed.error());
            }
        }
        span.attribute("recode.decompiler.batch_completed_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.decompiler.batch_non_complete_count", static_cast<std::int64_t>(non_complete_count));
        span.attribute("recode.decompiler.batch_status.complete_count", static_cast<std::int64_t>(status_counts[0]));
        span.attribute("recode.decompiler.batch_status.timeout_count", static_cast<std::int64_t>(status_counts[1]));
        span.attribute("recode.decompiler.batch_status.cancelled_count", static_cast<std::int64_t>(status_counts[2]));
        span.attribute("recode.decompiler.batch_status.failed_count", static_cast<std::int64_t>(status_counts[3]));
        span.attribute("recode.decompiler.batch.returned_error_count",
                       static_cast<std::int64_t>(returned_error_count));
        span.attribute("recode.decompiler.batch.task_exception_count",
                       static_cast<std::int64_t>(task_exception_count));
        span.attribute("recode.decompiler.batch.submission_exception_count",
                       static_cast<std::int64_t>(submission_exception_count));
        span.attribute("recode.decompiler.batch.consumer_failure_count",
                       static_cast<std::int64_t>(consumer_failure_count));
        span.attribute("recode.decompiler.batch.consume_wave_duration_ms", consume_wave_duration_ms);
        span.attribute("recode.decompiler.batch.aggregate_c_output_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_c_output_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_high_pcode_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_high_pcode_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_control_flow_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_control_flow_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_instruction_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_instruction_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_markup_node_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_markup_node_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_warning_record_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_warning_record_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_warning_comment_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_warning_comment_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_error_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_error_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.functions_with_warnings",
                       static_cast<std::int64_t>(functions_with_warnings));
        span.attribute("recode.decompiler.batch.functions_with_errors",
                       static_cast<std::int64_t>(functions_with_errors));
        span.attribute("recode.decompiler.batch.maximum_function_c_output_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(maximum_function_c_output_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_size_saturated", aggregate_size_saturated);
        span.result(non_complete_count == 0 ? "completed" : "completed_with_non_complete_results");
        telemetry::log(
            telemetry::Severity::info, "decompiler", "Function decompilation batch returned all function results",
            std::array{
                telemetry::Field{"recode.decompiler.batch_function_count", static_cast<std::int64_t>(functions.size())},
                telemetry::Field{"recode.decompiler.batch_wave_size", static_cast<std::int64_t>(wave_size)},
                telemetry::Field{"recode.decompiler.batch_non_complete_count",
                                 static_cast<std::int64_t>(non_complete_count)},
                telemetry::Field{"recode.decompiler.batch_status.complete_count",
                                 static_cast<std::int64_t>(status_counts[0])},
                telemetry::Field{"recode.decompiler.batch_status.timeout_count",
                                 static_cast<std::int64_t>(status_counts[1])},
                telemetry::Field{"recode.decompiler.batch_status.cancelled_count",
                                 static_cast<std::int64_t>(status_counts[2])},
                telemetry::Field{"recode.decompiler.batch_status.failed_count",
                                 static_cast<std::int64_t>(status_counts[3])},
                telemetry::Field{"recode.decompiler.batch.consume_wave_duration_ms", consume_wave_duration_ms},
                telemetry::Field{"recode.decompiler.batch.aggregate_c_output_bytes",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_c_output_bytes,
                                                                                   std::numeric_limits<std::int64_t>::max()))},
                telemetry::Field{"recode.decompiler.batch.aggregate_warning_comment_count",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_warning_comment_count,
                                                                                   std::numeric_limits<std::int64_t>::max()))},
                telemetry::Field{"recode.decompiler.batch.aggregate_error_count",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_error_count,
                                                                                   std::numeric_limits<std::int64_t>::max()))},
                telemetry::Field{"recode.decompiler.batch.functions_with_warnings",
                                 static_cast<std::int64_t>(functions_with_warnings)},
                telemetry::Field{"recode.decompiler.batch.functions_with_errors",
                                 static_cast<std::int64_t>(functions_with_errors)}});
        return {};
    }

    /// Executes the command contract through the same project commit lane used by facade calls.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle(const core::contracts::CommandRequest& request) override {
        telemetry::Span span{"command.handle", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "project"};
        const auto command_kind = core::contracts::command_kind_name(request.payload);
        span.attribute("recode.project.id", request.project.value());
        span.attribute("recode.command.id", request.id.value());
        span.attribute("recode.command.correlation_id", request.correlation.value());
        span.attribute("recode.command.kind", command_kind);
        span.attribute("recode.command.execution_mode",
                       request.mode == core::contracts::ExecutionMode::queued ? "queued" : "inline");
        span.attribute("recode.command.priority",
                       request.priority == core::contracts::WorkPriority::interactive ? "interactive"
                       : request.priority == core::contracts::WorkPriority::analysis  ? "analysis"
                                                                                      : "background");
        if (request.causation)
            span.attribute("recode.command.causation_id", request.causation->value());
        if (request.expected_revision)
            span.attribute("recode.command.expected_revision",
                           static_cast<std::int64_t>(request.expected_revision->value));
        try {
            auto response = std::visit([&](const auto& command) { return handle_command(command, request); },
                                       request.payload);
            if (!response) {
                span.fail(response.error(), "command_execution");
                telemetry::log_diagnostic(telemetry::Severity::warning, "project", "command_execution",
                                          response.error());
                return std::unexpected(response.error());
            }
            const auto status = core::contracts::command_status_name(response->status);
            span.attribute("recode.command.status", status);
            span.attribute("recode.command.appended_event_count",
                           static_cast<std::int64_t>(response->appended_events.size()));
            span.attribute("recode.command.diagnostic_count", static_cast<std::int64_t>(response->diagnostics.size()));
            if (response->committed_revision)
                span.attribute("recode.command.committed_revision",
                               static_cast<std::int64_t>(response->committed_revision->value));
            span.result(status);
            const auto severity = response->status == core::contracts::CommandStatus::failed ||
                                          response->status == core::contracts::CommandStatus::rejected
                                      ? telemetry::Severity::warning
                                  : response->appended_events.empty() ? telemetry::Severity::debug
                                                                      : telemetry::Severity::info;
            std::vector<telemetry::Field> completion_fields{
                telemetry::Field{"recode.project.id", request.project.value()},
                telemetry::Field{"recode.command.id", request.id.value()},
                telemetry::Field{"recode.command.kind", std::string{command_kind}},
                telemetry::Field{"recode.command.execution_mode",
                                 std::string{request.mode == core::contracts::ExecutionMode::queued ? "queued"
                                                                                                    : "inline"}},
                telemetry::Field{"recode.command.status", std::string{status}},
                telemetry::Field{"recode.command.appended_event_count",
                                 static_cast<std::int64_t>(response->appended_events.size())},
                telemetry::Field{"recode.command.diagnostic_count",
                                 static_cast<std::int64_t>(response->diagnostics.size())}};
            if (response->committed_revision)
                completion_fields.emplace_back(telemetry::Field{
                    "recode.command.committed_revision", static_cast<std::int64_t>(response->committed_revision->value)});
            telemetry::log(severity, "project", "Typed project command completed", completion_fields);
            return response;
        } catch (const std::exception& error) {
            span.exception("std.exception", error.what());
            throw;
        } catch (...) {
            span.exception("unknown", "Typed command handler threw a non-standard exception");
            throw;
        }
    }

private:
    /// Constructs a session from already-open infrastructure components.
    /// @param config Durable project configuration used to open the session.
    /// @param workers Shared worker pool used to schedule asynchronous work.
    /// @param bus Event bus shared by the project sessions.
    /// @param log Append-only event log that persists project changes.
    /// @param projection_store SQLite projection store used by the project commit coordinator.
    /// @param projection Projection that receives committed event state.
    ProjectSession(ProjectConfig config, std::shared_ptr<workers::WorkerPool> workers,
                   std::shared_ptr<event_bus::EventBus> bus, std::shared_ptr<event_store::AppendOnlyLog> log,
                   std::shared_ptr<storage::SqliteProjectionStore> projection_store,
                   std::shared_ptr<projections::SoftwareModelProjection> projection)
        : config_(std::move(config)), workers_(std::move(workers)), bus_(std::move(bus)), log_(std::move(log)),
          projection_store_(std::move(projection_store)), projection_(std::move(projection)),
          coordinator_(log_, projection_, projection_store_, bus_),
          analyzer_registry_(std::make_shared<recode::runtime::analysis::AnalyzerRegistry>()),
          scheduler_(analyzer_registry_, workers_) {
        automatic_analysis_enabled_ = config_.automatic_analysis_enabled;
    }

    /// Builds the stable event trigger index and subscribes only after recovery and migration have completed.
    /// @return Success after the project-scoped subscription is installed, or the registry validation error.
    [[nodiscard]] core::Result<void> subscribe_to_automatic_analysis() {
        telemetry::Span span{"project.analysis.trigger_subscription", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        const auto ordered = analyzer_registry_->ordered();
        // A broken prerequisite graph must keep the session from opening with silent or partial automatic coverage.
        if (!ordered) {
            span.fail("Automatic analysis trigger registry is invalid");
            return std::unexpected(ordered.error());
        }
        for (const auto& analyzer : *ordered)
            automatic_analysis_trigger_index_.add(analyzer.descriptor);

        // The event bus retains only a weak capture so a subscriber cannot keep a closed project alive.
        const std::weak_ptr<ProjectSession> weak_session = weak_from_this();
        automatic_analysis_subscription_ = bus_->subscribe(
            config_.id, [weak_session](const core::events::EventEnvelope& event) {
                if (const auto session = weak_session.lock())
                    session->accept_automatic_analysis_event(event);
            });
        span.attribute("recode.analysis.automatic_scheduler.enabled", automatic_analysis_enabled_);
        span.result(automatic_analysis_enabled_ ? "enabled" : "deferred_until_explicit_analysis");
        return {};
    }

    /// Coalesces a newly committed envelope into the bounded automatic-analysis mailbox.
    /// @param event One committed event envelope delivered after durable append and projection application.
    void accept_automatic_analysis_event(const core::events::EventEnvelope& event) {
        bool trigger_overflow{};
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            // Unsubscribe cannot retract callbacks already copied for delivery, so close wins at the mailbox boundary.
            if (automatic_analysis_stopping_ || !automatic_analysis_enabled_)
                return;

            // Project commits are serialized, so the global sequence is a compact at-least-once delivery cursor.
            if (event.global_sequence > automatic_analysis_last_seen_sequence_) {
                automatic_analysis_last_seen_sequence_ = event.global_sequence;
                if (!automatic_analysis_trigger_index_.triggered(std::span{&event, 1U}).empty()) {
                    automatic_analysis_last_trigger_sequence_ = event.global_sequence;
                    const auto event_payload_size = event.payload.size();
                    if (automatic_analysis_pending_events_.size() < maximum_automatic_analysis_pending_events &&
                        event_payload_size <= maximum_automatic_analysis_pending_payload_bytes -
                                                  automatic_analysis_pending_payload_bytes_) {
                        automatic_analysis_pending_events_.push_back(event);
                        automatic_analysis_pending_payload_bytes_ += event_payload_size;
                    } else {
                        // A full-history native refresh is safer than silently dropping a causative trigger.
                        automatic_analysis_pending_events_.clear();
                        automatic_analysis_pending_payload_bytes_ = 0U;
                        automatic_analysis_full_refresh_required_ = true;
                        trigger_overflow = true;
                    }
                }
            }
        }
        if (trigger_overflow)
            telemetry::log(telemetry::Severity::warning, "analysis",
                           "Automatic analysis trigger mailbox overflowed; a full native refresh was retained",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                      telemetry::Field{"recode.analysis.pending_event_limit",
                                                       static_cast<std::int64_t>(
                                                           maximum_automatic_analysis_pending_events)}});
        schedule_pending_automatic_analysis();
    }

    /// Submits at most one mailbox drain without blocking the project commit lane.
    void schedule_pending_automatic_analysis() {
        std::uint64_t submission_sequence{};
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            // Only one job owns draining; arrivals during that job stay in the mailbox for its next wave.
            if (automatic_analysis_stopping_ || automatic_analysis_worker_scheduled_ ||
                (automatic_analysis_pending_events_.empty() && !automatic_analysis_full_refresh_required_))
                return;
            automatic_analysis_worker_scheduled_ = true;
            submission_sequence = automatic_analysis_last_seen_sequence_;
        }

        // The bounded deferred lane absorbs ordinary queue saturation without blocking the event callback; if both
        // lanes reject work, a later event or manual analysis completion retries the retained mailbox.
        const std::weak_ptr<ProjectSession> weak_session = weak_from_this();
        auto submitted = workers_->submit(
            config_.id, core::contracts::WorkPriority::background,
            [weak_session](core::contracts::CancellationToken cancellation) {
                if (const auto session = weak_session.lock())
                    session->run_automatic_analysis_waves(cancellation);
            },
            telemetry::capture_context(), false, true);
        if (!submitted) {
            bool retry_after_concurrent_delivery{};
            {
                std::scoped_lock lock(automatic_analysis_mutex_);
                automatic_analysis_worker_scheduled_ = false;
                retry_after_concurrent_delivery =
                    !automatic_analysis_stopping_ &&
                    automatic_analysis_last_seen_sequence_ > submission_sequence &&
                    (!automatic_analysis_pending_events_.empty() || automatic_analysis_full_refresh_required_);
            }
            telemetry::log(telemetry::Severity::warning, "analysis",
                           "Automatic analysis was deferred by worker queue backpressure",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                      telemetry::Field{"recode.error.code",
                                                       static_cast<std::int64_t>(submitted.error().code)}});
            // A new commit that arrived while the bounded queue rejected this submission is a fresh retry signal.
            if (retry_after_concurrent_delivery)
                schedule_pending_automatic_analysis();
        }
    }

    /// Drains bounded delta waves until no registered analyzer matches a newly committed event.
    /// @param cancellation Worker-pool cancellation token checked between complete analysis waves.
    void run_automatic_analysis_waves(core::contracts::CancellationToken cancellation) {
        const auto operation_id = telemetry::make_operation_id();
        telemetry::Span span{"project.analysis.post_commit_delta", operation_id, telemetry::SpanKind::internal,
                             "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        std::size_t completed_waves{};

        while (completed_waves < maximum_automatic_analysis_waves) {
            if (cancellation.stop_requested()) {
                // Do not consume a pending delta after pool shutdown; close owns final cleanup of this session.
                std::scoped_lock lock(automatic_analysis_mutex_);
                automatic_analysis_worker_scheduled_ = false;
                span.result("cancelled_between_waves");
                return;
            }

            core::events::EventBatch batch;
            bool full_refresh{};
            std::uint64_t drained_through_trigger_sequence{};
            {
                std::scoped_lock lock(automatic_analysis_mutex_);
                if (automatic_analysis_stopping_) {
                    automatic_analysis_worker_scheduled_ = false;
                    span.result("session_closing");
                    return;
                }
                if (automatic_analysis_pending_events_.empty() && !automatic_analysis_full_refresh_required_) {
                    automatic_analysis_worker_scheduled_ = false;
                    span.attribute("recode.analysis.wave_count", static_cast<std::int64_t>(completed_waves));
                    span.result("quiescent");
                    return;
                }
                full_refresh = std::exchange(automatic_analysis_full_refresh_required_, false);
                if (full_refresh) {
                    // The full-history refresh subsumes every queued envelope and avoids an unbounded retained batch.
                    automatic_analysis_pending_events_.clear();
                    automatic_analysis_pending_payload_bytes_ = 0U;
                } else {
                    batch.events.swap(automatic_analysis_pending_events_);
                    automatic_analysis_pending_payload_bytes_ = 0U;
                }
                drained_through_trigger_sequence = automatic_analysis_last_trigger_sequence_;
            }

            span.attribute("recode.analysis.wave.event_count", static_cast<std::int64_t>(batch.events.size()));
            auto trigger_batch = full_refresh ? std::optional<core::events::EventBatch>{}
                                              : std::optional<core::events::EventBatch>{batch};
            auto result = analyze_impl(std::nullopt, std::move(trigger_batch), false);
            if (!result) {
                bool retry_after_newer_triggers{};
                {
                    std::scoped_lock lock(automatic_analysis_mutex_);
                    if (full_refresh) {
                        automatic_analysis_full_refresh_required_ = true;
                        automatic_analysis_pending_events_.clear();
                        automatic_analysis_pending_payload_bytes_ = 0U;
                    } else {
                        std::size_t restored_payload_bytes{};
                        for (const auto& event : batch.events)
                            restored_payload_bytes += event.payload.size();
                        if (automatic_analysis_pending_events_.size() + batch.events.size() <=
                                maximum_automatic_analysis_pending_events &&
                            restored_payload_bytes <= maximum_automatic_analysis_pending_payload_bytes -
                                                          automatic_analysis_pending_payload_bytes_) {
                            // Put the failed earlier wave before newer arrivals to retain causal event order.
                            automatic_analysis_pending_events_.insert(automatic_analysis_pending_events_.begin(),
                                                                      std::make_move_iterator(batch.events.begin()),
                                                                      std::make_move_iterator(batch.events.end()));
                            automatic_analysis_pending_payload_bytes_ += restored_payload_bytes;
                        } else {
                            automatic_analysis_pending_events_.clear();
                            automatic_analysis_pending_payload_bytes_ = 0U;
                            automatic_analysis_full_refresh_required_ = true;
                        }
                    }
                    // Retry once when a newer causative commit arrived during this failed wave; otherwise leave the
                    // failed trigger retained for the next external/manual retry instead of spinning on one error.
                    retry_after_newer_triggers =
                        automatic_analysis_last_trigger_sequence_ > drained_through_trigger_sequence;
                    automatic_analysis_worker_scheduled_ = false;
                }
                span.fail(result.error(), "delta_wave");
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Automatic analysis wave failed and its trigger batch was retained",
                               std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                          telemetry::Field{"recode.error.code",
                                                           static_cast<std::int64_t>(result.error().code)},
                                          telemetry::Field{"recode.analysis.wave_index",
                                                           static_cast<std::int64_t>(completed_waves)}});
                if (retry_after_newer_triggers)
                    schedule_pending_automatic_analysis();
                return;
            }
            ++completed_waves;
        }

        bool pending_work{};
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            automatic_analysis_worker_scheduled_ = false;
            pending_work = !automatic_analysis_pending_events_.empty() || automatic_analysis_full_refresh_required_;
        }
        span.attribute("recode.analysis.wave_count", static_cast<std::int64_t>(completed_waves));
        span.attribute("recode.analysis.pending_after_wave_limit", pending_work);
        if (pending_work)
            telemetry::log(telemetry::Severity::warning, "analysis",
                           "Automatic analysis reached its bounded wave limit with triggers retained",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                      telemetry::Field{"recode.analysis.wave_limit",
                                                       static_cast<std::int64_t>(maximum_automatic_analysis_waves)}});
        span.result(pending_work ? "wave_limit" : "quiescent");
        // Continue a finite causal chain in another worker task so one drain never monopolizes a worker indefinitely.
        if (pending_work)
            schedule_pending_automatic_analysis();
    }

    /// Shadow-imports the latest replayed legacy function rows once, preserving deterministic IDs and exact mappings.
    /// @return Success when no current legacy rows need import or an atomic candidate/manifest batch commits.
    [[nodiscard]] core::Result<void> import_current_legacy_function_state() {
        telemetry::Span span{"project.migration.legacy_function_state", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        const auto functions = projection_->legacy_functions();
        if (functions.empty()) {
            span.result("no_legacy_functions");
            return {};
        }
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto migration_aggregate = "function-state:" + artifact_key;
        const auto prior_manifest = projection_->legacy_function_migration_manifest(migration_aggregate);
        if (prior_manifest) {
            if (prior_manifest->schema_version != 1U || prior_manifest->manifest_version != "1") {
                span.fail("Legacy migration manifest is malformed or uses an unsupported version");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "The current-function migration manifest is malformed or unsupported",
                                      "Restore a compatible project backup or open the project with a reader that "
                                      "supports this schema."));
            }
            if (prior_manifest->reducer_version != "legacy-current-function-import.v1" &&
                prior_manifest->reducer_version != "legacy-current-function-import.v2" &&
                prior_manifest->reducer_version != "legacy-current-function-import.v3" &&
                prior_manifest->reducer_version != legacy_function_import_reducer) {
                span.fail("Legacy migration manifest was produced by an unsupported reducer");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "The current-function migration manifest names an unsupported reducer",
                                      "Open the project with a reader that supports its recorded migration reducer."));
            }
            if (prior_manifest->import_status != "complete" && prior_manifest->import_status != "partial") {
                span.fail("Legacy migration manifest has an unknown import status");
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::event_corrupt,
                                      "The current-function migration manifest has an unknown status"));
            }
            // Replay records the latest source and manifest sequence, avoiding a second full-history scan on open.
            const auto latest_source_sequence = std::max(projection_->latest_legacy_function_state_sequence(),
                                                         projection_->latest_legacy_type_state_sequence());
            if (prior_manifest->reducer_version == legacy_function_import_reducer &&
                latest_source_sequence <= prior_manifest->event_sequence) {
                span.result(prior_manifest->import_status == "complete" ? "already_imported" : "partial_unchanged");
                return {};
            }
        }

        const auto source_revision = projection_->checkpoint();
        const auto correlation = core::CorrelationId{
            "legacy-function-import:" +
            core::hypothesis_digest_hex(artifact_key + ":" + std::to_string(source_revision.value))};
        const auto current_hypotheses = projection_->hypothesis_query();
        const std::span<const std::string> previously_imported_type_ids =
            prior_manifest ? std::span<const std::string>{prior_manifest->data_type_ids}
                           : std::span<const std::string>{};
        const auto imported = project_analysis::LegacyAnalysisAdapter::import_current_function_state(
            config_, functions, projection_->instructions(), projection_->data_types(), *current_hypotheses,
            previously_imported_type_ids, correlation);
        if (!imported) {
            span.fail("Current legacy functions could not be encoded as shadow candidates");
            return std::unexpected(imported.error());
        }

        std::map<std::string, std::string> manifest_fields{
            {"manifest_version", "1"},
            {"reducer", std::string{legacy_function_import_reducer}},
            {"artifact_key", artifact_key},
            {"source_revision", std::to_string(source_revision.value)},
            {"authority.function_body",
             projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body) ==
                     core::contracts::SemanticAuthority::hypothesis
                 ? "hypothesis"
                 : "shadow"},
            {"authority.function_name",
             projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_name) ==
                     core::contracts::SemanticAuthority::hypothesis
                 ? "hypothesis"
                 : "shadow"},
            {"authority.function_prototype",
             projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_prototype) ==
                     core::contracts::SemanticAuthority::hypothesis
                 ? "hypothesis"
                 : "shadow"},
            {"authority.data_type",
             projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::data_type) ==
                     core::contracts::SemanticAuthority::hypothesis
                 ? "hypothesis"
                 : "shadow"},
            {"import_status",
             imported->skipped.empty() && imported->unresolved_type_reference_count == 0U ? "complete" : "partial"},
            {"mapping_count", std::to_string(imported->mappings.size())},
            {"data_type_mapping_count", std::to_string(imported->data_type_mappings.size())},
            {"unresolved_type_reference_count", std::to_string(imported->unresolved_type_reference_count)},
            {"withdrawn_support_count", std::to_string(imported->withdrawn_support_count)},
            {"skipped_count", std::to_string(imported->skipped.size())}};
        for (std::size_t index = 0; index < imported->mappings.size(); ++index) {
            const auto prefix = "mapping." + std::to_string(index) + ".";
            const auto& mapping = imported->mappings[index];
            manifest_fields.emplace(prefix + "legacy_entity", mapping.legacy_entity.value());
            manifest_fields.emplace(prefix + "entry_space", mapping.entry.space.name());
            manifest_fields.emplace(prefix + "entry_offset", std::to_string(mapping.entry.offset));
            manifest_fields.emplace(prefix + "body_hypothesis", mapping.body_candidate.value());
            manifest_fields.emplace(prefix + "name_hypothesis",
                                    mapping.name_candidate ? mapping.name_candidate->value() : "");
            manifest_fields.emplace(prefix + "prototype_hypothesis",
                                    mapping.prototype_candidate ? mapping.prototype_candidate->value() : "");
        }
        for (std::size_t index = 0; index < imported->skipped.size(); ++index) {
            const auto prefix = "skipped." + std::to_string(index) + ".";
            manifest_fields.emplace(prefix + "legacy_entity", imported->skipped[index].legacy_entity.value());
            manifest_fields.emplace(prefix + "reason", imported->skipped[index].reason);
        }
        for (std::size_t index = 0; index < imported->data_type_mappings.size(); ++index) {
            const auto prefix = "data_type_mapping." + std::to_string(index) + ".";
            const auto& mapping = imported->data_type_mappings[index];
            manifest_fields.emplace(prefix + "type_id", mapping.type_id);
            manifest_fields.emplace(prefix + "hypothesis", mapping.candidate.value());
        }
        for (std::size_t index = 0; index < imported->unresolved_type_ids.size(); ++index)
            manifest_fields.emplace("unresolved_type." + std::to_string(index) + ".type_id",
                                    imported->unresolved_type_ids[index]);

        auto drafts = std::move(imported->candidate_events);
        const auto manifest_payload = core::events::encode_fields(manifest_fields);
        const auto manifest_digest = core::hypothesis_digest_hex(manifest_payload);
        drafts.push_back(core::events::EventDraft{config_.id, "project-migration", "function-state:" + artifact_key,
                                                  std::string{legacy_function_migration_manifest_event_type}, 1,
                                                  correlation, std::nullopt, "legacy-migration",
                                                  "legacy-function-import.v2:" + manifest_digest, manifest_payload});
        span.attribute("recode.migration.source_revision", static_cast<std::int64_t>(source_revision.value));
        span.attribute("recode.migration.imported_function_count",
                       static_cast<std::int64_t>(imported->mappings.size()));
        const auto imported_prototype_count = static_cast<std::size_t>(std::ranges::count_if(
            imported->mappings, [](const auto& mapping) { return mapping.prototype_candidate.has_value(); }));
        span.attribute("recode.migration.imported_prototype_count",
                       static_cast<std::int64_t>(imported_prototype_count));
        span.attribute("recode.migration.imported_data_type_count",
                       static_cast<std::int64_t>(imported->data_type_mappings.size()));
        span.attribute("recode.migration.unresolved_type_reference_count",
                       static_cast<std::int64_t>(imported->unresolved_type_reference_count));
        span.attribute("recode.migration.withdrawn_support_count",
                       static_cast<std::int64_t>(imported->withdrawn_support_count));
        span.attribute("recode.migration.skipped_function_count", static_cast<std::int64_t>(imported->skipped.size()));
        const auto committed = commit(drafts, source_revision);
        if (!committed) {
            span.fail("Legacy function shadow-import commit failed");
            return std::unexpected(committed.error());
        }
        telemetry::log(
            telemetry::Severity::info, "project",
            "Imported the current legacy function and referenced type snapshots into shadow hypotheses",
            std::array{telemetry::Field{"recode.migration.import_status",
                                        imported->skipped.empty() && imported->unresolved_type_reference_count == 0U
                                            ? std::string{"complete"}
                                            : std::string{"partial"}},
                       telemetry::Field{"recode.migration.imported_function_count",
                                        static_cast<std::int64_t>(imported->mappings.size())},
                       telemetry::Field{"recode.migration.imported_prototype_count",
                                        static_cast<std::int64_t>(imported_prototype_count)},
                       telemetry::Field{"recode.migration.imported_data_type_count",
                                        static_cast<std::int64_t>(imported->data_type_mappings.size())},
                       telemetry::Field{"recode.migration.unresolved_type_reference_count",
                                        static_cast<std::int64_t>(imported->unresolved_type_reference_count)},
                       telemetry::Field{"recode.migration.withdrawn_support_count",
                                        static_cast<std::int64_t>(imported->withdrawn_support_count)},
                       telemetry::Field{"recode.migration.skipped_function_count",
                                        static_cast<std::int64_t>(imported->skipped.size())}});
        span.result(imported->skipped.empty() && imported->unresolved_type_reference_count == 0U ? "complete"
                                                                                                 : "partial");
        return {};
    }

    /// Appends drafts and applies them through the coordinator while updating lifecycle revision.
    /// @param drafts Event drafts to append and apply in one commit.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::contracts::AppendResult> commit(std::span<const core::events::EventDraft> drafts,
                                                                     std::optional<core::Revision> expected) {
        telemetry::Span span{"project.event_commit", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "event_bus"};
        span.attribute("recode.event.count", static_cast<std::int64_t>(drafts.size()));
        // Shutdown rejects user/project writes but keeps exactly one cancelled run marker writable until analysis exits.
        const bool cancelled_run_terminal = drafts.size() == 1U &&
                                            drafts.front().event_type == "AnalysisRunStateChanged" &&
                                            drafts.front().idempotency_key.ends_with("-cancelled");
        if (state_.status == ProjectStatus::closed ||
            (state_.status == ProjectStatus::closing && !cancelled_run_terminal)) {
            const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                 "Project is closed or closing",
                                                 "Retry the operation after opening the project again.");
            span.fail(error, "project_shutdown");
            return std::unexpected(error);
        }
        auto committed = coordinator_.commit(config_.id, drafts, expected);
        if (committed) {
            state_.revision = committed->committed_revision;
            span.result("ok");
        } else {
            span.fail("Project event batch commit failed");
        }
        return committed;
    }

    /// Decodes a bounded entry-point window using the canonical Sleigh service.
    /// @param entry Function entry address to decode.
    /// @param upper_bound Optional exclusive address bound for the decode range.
    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult> decode_entry(
        core::Address entry,
        const core::CorrelationId& /* Correlation identity attached to decoded instructions and emitted events. */,
        std::optional<core::Address> upper_bound) const {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.decode_entry", operation_id, telemetry::SpanKind::internal, "sleigh"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.decode.entry", core::format_address(entry));
        span.attribute("recode.decode.entry_space", entry.space.name());
        span.attribute("recode.decode.entry_offset_hex", std::format("0x{:x}", entry.offset));
        span.attribute("recode.decode.upper_bound", upper_bound ? core::format_address(*upper_bound) : "unbounded");
        if (upper_bound) {
            span.attribute("recode.decode.upper_bound_space", upper_bound->space.name());
            span.attribute("recode.decode.upper_bound_offset_hex", std::format("0x{:x}", upper_bound->offset));
        }
        span.attribute("recode.decode.processor_context", "x86_64_pe32_plus");
        span.attribute("recode.decode.instruction_limit", std::int64_t{256});
        if (!decoder_) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Sleigh decoder is not initialized");
            span.fail(error, "decoder_acquisition");
            return std::unexpected(error);
        }
        core::contracts::DecodeBatchResult result;
        // The x86-64 SLA requires the same processor context used by the
        // Sleigh contract tests; an empty context silently selects legacy
        // 16-bit decoding for a PE32+ image.
        const core::ProcessorContext context{{{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}}};
        std::set<core::Address> pending{entry};
        std::set<core::Address> visited;
        std::size_t image_read_failures{};
        std::size_t decode_failures{};
        std::size_t upper_bound_rejections{};
        std::size_t lower_bound_rejections{};
        std::size_t terminal_stops{};
        std::size_t zero_length_stops{};
        std::size_t trace_sample_count{};
        std::size_t trace_samples_suppressed{};
        std::string trace_samples;
        constexpr std::size_t maximum_trace_samples = 12U;
        const auto sample_address = [&](std::string_view reason, const core::Address& address) {
            if (!telemetry::enabled(telemetry::Severity::trace, "sleigh"))
                return;
            if (trace_sample_count >= maximum_trace_samples) {
                ++trace_samples_suppressed;
                return;
            }
            if (!trace_samples.empty())
                trace_samples.push_back(';');
            trace_samples.append(reason);
            trace_samples.push_back(':');
            trace_samples.append(core::format_address(address));
            ++trace_sample_count;
        };
        while (!pending.empty() && result.instructions.size() < 256U) {
            const auto address = *pending.begin();
            pending.erase(pending.begin());
            if (!visited.insert(address).second)
                continue;
            if (upper_bound && address >= *upper_bound) {
                ++upper_bound_rejections;
                sample_address("upper_bound", address);
                continue;
            }
            auto bytes = image_->read(address, 16);
            if (!bytes) {
                ++image_read_failures;
                sample_address("image_read_failed", address);
                continue;
            }
            core::contracts::DecodeRequest request{address, std::move(*bytes), context};
            auto decoded = decoder_->decode(request);
            if (!decoded) {
                ++decode_failures;
                sample_address("decode_failed", address);
                continue;
            }
            result.instructions.push_back(std::move(*decoded));
            const auto& instruction = result.instructions.back();
            if (instruction.flow.terminal) {
                ++terminal_stops;
                continue;
            }
            if (instruction.length == 0) {
                ++zero_length_stops;
                continue;
            }
            const auto next = instruction.address + instruction.length;
            if (instruction.flow.has_fallthrough) {
                const core::Address fallthrough{entry.space, next};
                if (!upper_bound || fallthrough < *upper_bound)
                    pending.insert(fallthrough);
                else {
                    ++upper_bound_rejections;
                    sample_address("fallthrough_upper_bound", fallthrough);
                }
            }
            if (instruction.flow.target && (instruction.flow.kind == core::FlowKind::branch ||
                                            instruction.flow.kind == core::FlowKind::conditional_branch)) {
                const core::Address target{entry.space, instruction.flow.target->offset};
                if (upper_bound && target >= *upper_bound) {
                    ++upper_bound_rejections;
                    sample_address("branch_upper_bound", target);
                } else if (target.offset < entry.offset) {
                    ++lower_bound_rejections;
                    sample_address("branch_before_entry", target);
                } else {
                    pending.insert(target);
                }
            }
        }
        const bool instruction_limit_reached = result.instructions.size() >= 256U && !pending.empty();
        const auto stop_reason = result.instructions.empty() ? "no_decoded_instructions"
                                 : instruction_limit_reached ? "instruction_cap_reached"
                                                             : "window_exhausted";
        std::ranges::sort(result.instructions,
                          [](const auto& left, const auto& right) { return left.address < right.address; });
        span.attribute("recode.decode.visited_address_count", static_cast<std::int64_t>(visited.size()));
        span.attribute("recode.decode.instruction_count", static_cast<std::int64_t>(result.instructions.size()));
        span.attribute("recode.decode.image_read_failure_count", static_cast<std::int64_t>(image_read_failures));
        span.attribute("recode.decode.instruction_decode_failure_count", static_cast<std::int64_t>(decode_failures));
        span.attribute("recode.decode.upper_bound_rejection_count", static_cast<std::int64_t>(upper_bound_rejections));
        span.attribute("recode.decode.lower_bound_rejection_count", static_cast<std::int64_t>(lower_bound_rejections));
        span.attribute("recode.decode.terminal_stop_count", static_cast<std::int64_t>(terminal_stops));
        span.attribute("recode.decode.zero_length_stop_count", static_cast<std::int64_t>(zero_length_stops));
        span.attribute("recode.decode.pending_address_count", static_cast<std::int64_t>(pending.size()));
        span.attribute("recode.decode.instruction_limit_reached", instruction_limit_reached);
        span.attribute("recode.decode.stop_reason", stop_reason);
        span.result(result.instructions.empty() ? "no_decoded_instructions" : stop_reason);
        telemetry::log(telemetry::Severity::debug, "sleigh", "Entry-point decode window completed",
                       std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                  telemetry::Field{"recode.decode.entry", core::format_address(entry)},
                                  telemetry::Field{"recode.decode.stop_reason", std::string{stop_reason}},
                                  telemetry::Field{"recode.decode.visited_address_count",
                                                   static_cast<std::int64_t>(visited.size())},
                                  telemetry::Field{"recode.decode.instruction_count",
                                                   static_cast<std::int64_t>(result.instructions.size())},
                                  telemetry::Field{"recode.decode.image_read_failure_count",
                                                   static_cast<std::int64_t>(image_read_failures)},
                                  telemetry::Field{"recode.decode.instruction_decode_failure_count",
                                                   static_cast<std::int64_t>(decode_failures)},
                                  telemetry::Field{"recode.decode.pending_address_count",
                                                   static_cast<std::int64_t>(pending.size())},
                                  telemetry::Field{"recode.decode.instruction_limit_reached",
                                                   instruction_limit_reached}});
        telemetry::log(telemetry::Severity::trace, "sleigh", "Entry-point decode decision samples",
                       std::array{telemetry::Field{"recode.decode.decision_samples", std::move(trace_samples)},
                                  telemetry::Field{"recode.decode.decision_sample_limit",
                                                   static_cast<std::int64_t>(maximum_trace_samples)},
                                  telemetry::Field{"recode.decode.decision_samples_suppressed",
                                                   static_cast<std::int64_t>(trace_samples_suppressed)},
                                  telemetry::Field{"recode.decode.decision_samples_truncated",
                                                   trace_samples_suppressed > 0U}});
        return result;
    }

    /// Returns a completed task containing a deterministic error without exposing a null task.
    /// @param error Failure value to format or propagate.
    template <class T> [[nodiscard]] core::contracts::Task<T> submit_error(core::Error error) {
        auto submitted = workers_->submit(
            config_.id, core::contracts::WorkPriority::interactive,
            [error = std::move(error)](core::contracts::CancellationToken) { return T{std::unexpected(error)}; });
        if (!submitted)
            throw std::runtime_error(submitted.error().message);
        return std::move(*submitted);
    }

    /// Handles one typed command payload and maps the result into a response.
    /// @param request Typed request containing the caller's inputs for this operation.
    template <class Command>
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const Command& /* Command variant rejected when no specialized handler is available. */,
                   const core::contracts::CommandRequest& request) {
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::rejected,
                                                std::nullopt,
                                                {},
                                                std::nullopt,
                                                {core::Diagnostic{core::Severity::warning,
                                                                  core::DiagnosticCode::unsupported,
                                                                  "Command is not enabled by this project session",
                                                                  {},
                                                                  {}}}};
    }

    /// Dispatches the primary-load command through the lifecycle method.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse> handle_command(
        const core::contracts::LoadPrimaryBinary& /* Request to load the project's primary binary artifact. */,
        const core::contracts::CommandRequest& request) {
        auto loaded = load_primary_binary();
        if (!loaded)
            return std::unexpected(loaded.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{loaded->revision},
                                                {},
                                                loaded->revision,
                                                {}};
    }

    /// Dispatches the analysis-start command through the lifecycle method.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::StartAnalysis& /* Request to start the project's configured analysis run. */,
                   const core::contracts::CommandRequest& request) {
        auto summary = analyze();
        if (!summary)
            return std::unexpected(summary.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{summary->committed_revision},
                                                {},
                                                summary->committed_revision,
                                                {}};
    }

    /// Persists a user-selected body candidate and atomically cuts body reads to hypotheses for its resource.
    /// Names, prototypes, and types remain under their legacy authority until their own cuts are implemented.
    /// @param command Exact candidate ID and function entry selected by the user.
    /// @param request Typed request carrying the expected revision and durable command identity.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::SelectFunctionCandidate& command,
                   const core::contracts::CommandRequest& request) {
        telemetry::Span span{"project.hypothesis.function_selection", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto query = projection_->hypothesis_query();
        if (request.expected_revision && *request.expected_revision != query->revision()) {
            span.fail("Function selection request used a stale project revision");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "The project changed before the function candidate selection could be applied",
                "Refresh the project snapshot and retry the selection against its current revision."));
        }
        const auto body_subject = core::function_body_subject(artifact_key, command.function.entry);
        const auto candidates = query->function_body_candidates_at(artifact_key, command.function.entry);
        const auto eligible_values = query->eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        const auto candidate = query->hypothesis(command.candidate);
        if (command.candidate.empty() || !candidate || candidate->identity.kind != "FunctionBodyHypothesis.v1" ||
            candidate->identity.subject != body_subject || !eligible.contains(command.candidate) ||
            std::ranges::find(candidates, command.candidate) == candidates.end()) {
            span.fail("Selected function-body candidate is unavailable");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "The requested function-body candidate is missing, unsupported, or belongs to another entry",
                "Refresh the candidate list and select a currently supported candidate for this exact resource "
                "entry."));
        }
        const auto selected_before = query->function_body_selection_at(artifact_key, command.function.entry);
        const auto body_authority =
            projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body);
        if (selected_before.selected_candidate == command.candidate &&
            body_authority == core::contracts::SemanticAuthority::hypothesis) {
            span.result("unchanged");
            return core::contracts::CommandResponse{request.id,
                                                    core::contracts::CommandStatus::completed,
                                                    core::contracts::CommandResult{command.candidate.value()},
                                                    {},
                                                    query->revision(),
                                                    {}};
        }

        const core::ScopeRef scope{"resource:" + artifact_key};
        const auto preference_subject = core::function_selection_subject(artifact_key, command.function.entry);
        const auto preference =
            core::HypothesisRecord::create(core::HypothesisIdentity{"FunctionSelectionPreference.v1",
                                                                    preference_subject,
                                                                    command.candidate.value(),
                                                                    scope,
                                                                    {command.candidate}});
        const auto recipe = core::DerivationRecord::create(
            preference.id, "user-function-selection.v1:" + request.id.value(), {}, scope);
        std::vector<core::events::EventDraft> drafts;
        const auto eligible_derivations = query->eligible_derivations();
        for (const auto& old_preference : selected_before.preference_hypotheses)
            for (const auto& derivation_id : eligible_derivations) {
                const auto derivation = query->derivation(derivation_id);
                if (!derivation || derivation->conclusion != old_preference)
                    continue;
                for (const auto& activation_id : query->active_activations_of(derivation_id)) {
                    auto withdrawn = core::events::support_withdrawn(config_.id, activation_id, request.correlation,
                                                                     "user-selection");
                    if (!withdrawn) {
                        span.fail("Prior function selection could not be encoded for withdrawal");
                        return std::unexpected(withdrawn.error());
                    }
                    drafts.push_back(std::move(*withdrawn));
                }
            }

        // Historical preference records remain inspectable; only their active assertions are withdrawn.
        if (!query->hypothesis(preference.id)) {
            auto record_event =
                core::events::hypothesis_recorded(config_.id, preference, request.correlation, "user-selection");
            if (!record_event) {
                span.fail("Function selection preference failed validation");
                return std::unexpected(record_event.error());
            }
            drafts.push_back(std::move(*record_event));
        }
        if (!query->derivation(recipe.id)) {
            auto recipe_event =
                core::events::derivation_recorded(config_.id, recipe, request.correlation, "user-selection");
            if (!recipe_event) {
                span.fail("Function selection recipe failed validation");
                return std::unexpected(recipe_event.error());
            }
            drafts.push_back(std::move(*recipe_event));
        }
        const core::SupportActivationId activation_id{"user-function-selection:v1:" + request.id.value()};
        auto activation_event = core::events::support_activated(config_.id, recipe.id, activation_id,
                                                                request.correlation, "user-selection");
        if (!activation_event) {
            span.fail("Function selection activation failed validation");
            return std::unexpected(activation_event.error());
        }
        drafts.push_back(std::move(*activation_event));

        auto current = projection_->legacy_function_at(command.function.entry);
        if (!current) {
            // Candidate-only projects still need a compatibility anchor so the new body-authority read path can
            // resolve the selected entry after this atomic preference/cut commit.
            current.emplace();
            current->key = command.function;
            current->analysis_status = "candidate-selected";
        }
        {
            std::vector<std::string> candidate_names;
            for (const auto& name_id : query->function_name_candidates_at(artifact_key, command.function.entry))
                if (eligible.contains(name_id))
                    if (const auto name = query->hypothesis(name_id);
                        name && name->identity.kind == "FunctionNameHypothesis.v1" &&
                        name->identity.required_references == std::vector<core::HypothesisId>{candidate->id})
                        candidate_names.push_back(name->identity.payload_key);
            if (std::ranges::find(candidate_names, current->name) == candidate_names.end())
                // A name supported by another body cannot leak across selection; multiple owned names stay unresolved.
                current->name = candidate_names.size() == 1U ? candidate_names.front() : std::string{};
            const auto function_event = core::events::function_metadata_changed(
                config_.id, *current, request.correlation, "hypothesis-selection", request.id.value());
            drafts.push_back(function_event);
        }

        if (body_authority == core::contracts::SemanticAuthority::legacy) {
            auto authority_event = core::events::semantic_authority_changed(
                config_.id, artifact_key, core::contracts::SemanticKind::function_body, request.correlation,
                "user-selection", "function-body-authority:v1:" + request.id.value());
            if (!authority_event) {
                span.fail("Function-body authority cut failed validation");
                return std::unexpected(authority_event.error());
            }
            drafts.push_back(std::move(*authority_event));
        }

        const auto committed = commit(drafts, request.expected_revision);
        if (!committed) {
            span.fail("Function candidate selection commit failed");
            return std::unexpected(committed.error());
        }
        span.attribute("recode.hypothesis.selection_conflict_count",
                       static_cast<std::int64_t>(selected_before.conflicting_candidates.size()));
        span.attribute("recode.migration.function_body_authority_cut",
                       body_authority == core::contracts::SemanticAuthority::legacy);
        span.result("selected");
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{command.candidate.value()},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Persists a function rename in compatibility state and, when identifiable, as a body-owned name hypothesis.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::RenameFunction& command, const core::contracts::CommandRequest& request) {
        telemetry::Span span{"project.hypothesis.function_rename", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        auto current = projection_->function_at(command.function.entry);
        if (!current) {
            span.fail("Function rename target was not found");
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Cannot rename an unknown function"));
        }
        if (command.name.empty()) {
            span.fail("Function rename used an empty name");
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A function name cannot be empty",
                                                     "Provide a non-empty name and retry the rename."));
        }

        std::vector<core::events::EventDraft> drafts;
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto query = projection_->hypothesis_query();
        const auto eligible_values = query->eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        std::vector<core::FunctionBodyAddressRange> current_ranges;
        bool representable_ranges = true;
        for (const auto& range : current->body.ranges()) {
            if (range.start.space != current->key.entry.space || range.end.space != current->key.entry.space ||
                range.end.offset == std::numeric_limits<std::uint64_t>::max()) {
                representable_ranges = false;
                break;
            }
            current_ranges.push_back(core::FunctionBodyAddressRange{range.start.offset, range.end.offset + 1U});
        }

        std::vector<core::HypothesisRecord> body_candidates;
        if (representable_ranges && !current_ranges.empty())
            for (const auto& candidate_id : query->function_body_candidates_at(artifact_key, current->key.entry))
                if (eligible.contains(candidate_id))
                    if (const auto candidate = query->hypothesis(candidate_id);
                        candidate && candidate->identity.kind == "FunctionBodyHypothesis.v1") {
                        const auto payload =
                            core::decode_function_body_hypothesis_payload(candidate->identity.payload_key);
                        if (payload && payload->entry == current->key.entry && payload->body_ranges == current_ranges)
                            body_candidates.push_back(*candidate);
                    }

        std::optional<core::HypothesisRecord> selected_body;
        if (!body_candidates.empty()) {
            std::set<core::HypothesisId> current_name_owners;
            // A legacy name candidate can disambiguate equal body ranges that came from different decoder evidence.
            for (const auto& name_id : query->function_name_candidates_at(artifact_key, current->key.entry))
                if (const auto name = query->hypothesis(name_id);
                    name && name->identity.kind == "FunctionNameHypothesis.v1" &&
                    name->identity.payload_key == current->name && name->identity.required_references.size() == 1U &&
                    eligible.contains(name_id))
                    current_name_owners.insert(name->identity.required_references.front());

            std::vector<core::HypothesisRecord> name_matched_candidates;
            for (const auto& candidate : body_candidates)
                if (current_name_owners.contains(candidate.id))
                    name_matched_candidates.push_back(candidate);
            if (name_matched_candidates.size() == 1U)
                selected_body = name_matched_candidates.front();
            else if (body_candidates.size() == 1U)
                selected_body = body_candidates.front();
            else {
                span.fail("Rename target maps to multiple supported function bodies");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "The legacy function view does not identify one exact body candidate for this rename",
                    "Select the intended function-body candidate before assigning its name."));
            }
        }

        // Projects without a promoted candidate model keep the established durable function-event behavior.
        if (selected_body) {
            const auto name = core::HypothesisRecord::create(
                core::HypothesisIdentity{"FunctionNameHypothesis.v1",
                                         core::function_name_subject(artifact_key, current->key.entry),
                                         command.name,
                                         selected_body->identity.scope,
                                         {selected_body->id}});
            if (!query->hypothesis(name.id)) {
                auto name_event =
                    core::events::hypothesis_recorded(config_.id, name, request.correlation, command.source);
                if (!name_event) {
                    span.fail("Function name hypothesis failed validation");
                    return std::unexpected(name_event.error());
                }
                drafts.push_back(std::move(*name_event));
            }
            const auto recipe = core::DerivationRecord::create(name.id, "user-function-rename.v1:" + request.id.value(),
                                                               {}, selected_body->identity.scope);
            if (!query->derivation(recipe.id)) {
                auto recipe_event =
                    core::events::derivation_recorded(config_.id, recipe, request.correlation, command.source);
                if (!recipe_event) {
                    span.fail("Function name support recipe failed validation");
                    return std::unexpected(recipe_event.error());
                }
                drafts.push_back(std::move(*recipe_event));
            }
            const core::SupportActivationId activation_id{"user-function-rename:v1:" + request.id.value()};
            auto activation_event = core::events::support_activated(config_.id, recipe.id, activation_id,
                                                                    request.correlation, command.source);
            if (!activation_event) {
                span.fail("Function name support activation failed validation");
                return std::unexpected(activation_event.error());
            }
            drafts.push_back(std::move(*activation_event));
        }

        current->name = command.name;
        const auto body_authority =
            projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body);
        const auto draft = body_authority == core::contracts::SemanticAuthority::hypothesis
                               ? core::events::function_metadata_changed(config_.id, *current, request.correlation,
                                                                         command.source, request.id.value())
                               : core::events::function_state_changed(config_.id, *current, request.correlation,
                                                                      command.source, request.id.value());
        drafts.push_back(draft);
        const auto committed = commit(drafts, request.expected_revision);
        if (!committed) {
            span.fail("Function rename commit failed");
            return std::unexpected(committed.error());
        }
        span.attribute("recode.hypothesis.function_name_candidate_published", selected_body.has_value());
        span.result("renamed");
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{*current},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Persists a user-assigned function signature so subsequent decompilations receive the updated prototype.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::AssignFunctionSignature& command,
                   const core::contracts::CommandRequest& request) {
        auto current = projection_->function_at(command.function.entry);
        if (!current)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Cannot update an unknown function"));
        current->signature = command.signature;
        current->no_return = command.signature.no_return;
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto body_authority =
            projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body);
        const auto draft = body_authority == core::contracts::SemanticAuthority::hypothesis
                               ? core::events::function_metadata_changed(config_.id, *current, request.correlation,
                                                                         "user", request.id.value())
                               : core::events::function_state_changed(config_.id, *current, request.correlation, "user",
                                                                      request.id.value());
        const auto committed = commit(std::span{&draft, 1}, request.expected_revision);
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{*current},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Builds a hypothesis-ready proposal from a user function snapshot and exact retained decode bytes.
    /// @param function Function interpretation supplied to the user command.
    /// @param producer Stable command provenance attached to independent candidate support.
    /// @return Canonical pre-carving body proposal or a diagnostic when byte-level evidence is missing or conflicting.
    [[nodiscard]] core::Result<legacy::FunctionCandidateProposal>
    make_function_candidate_proposal(const core::FunctionSnapshot& function, std::string producer) const {
        if (function.body.empty() || function.instruction_starts.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A post-cut function body needs at least one body range and decoded instruction start",
                "Decode the intended function entry and include its exact instruction starts before creating it."));

        std::vector<legacy::AddressRange> ranges;
        ranges.reserve(function.body.ranges().size());
        for (const auto& range : function.body.ranges()) {
            if (range.start.space != function.key.entry.space || range.end.space != function.key.entry.space ||
                range.start.offset > range.end.offset || range.end.offset == std::numeric_limits<std::uint64_t>::max())
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "A post-cut function body contains an unrepresentable address range",
                                      "Keep every range in the function entry space and below the address-space end."));
            ranges.push_back(legacy::AddressRange{range.start.offset, range.end.offset});
        }

        auto starts = function.instruction_starts;
        std::ranges::sort(starts);
        starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
        std::set<std::uint64_t> requested_starts{starts.begin(), starts.end()};
        std::map<std::uint64_t, std::vector<std::uint8_t>> evidence_by_start;
        const auto add_evidence = [&](std::uint64_t start,
                                      const std::vector<std::uint8_t>& bytes) -> core::Result<void> {
            if (!requested_starts.contains(start) || bytes.empty())
                return {};
            const auto [found, inserted] = evidence_by_start.try_emplace(start, bytes);
            if (!inserted && found->second != bytes)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Available decoders disagree on exact bytes for a post-cut function instruction",
                    "Refresh the listing or select a body candidate whose instruction-byte evidence is consistent."));
            return {};
        };

        // Prefer committed listing rows, then reuse exact bytes already retained by supported body candidates.
        for (const auto& instruction : projection_->instructions())
            if (instruction.key.address.space == function.key.entry.space &&
                requested_starts.contains(instruction.key.address.offset) && instruction.length > 0U &&
                instruction.bytes.size() == instruction.length)
                if (const auto added = add_evidence(instruction.key.address.offset, instruction.bytes.values()); !added)
                    return std::unexpected(added.error());

        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto query = projection_->hypothesis_query();
        const auto eligible_values = query->eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        for (const auto& id : query->function_body_candidates_at(artifact_key, function.key.entry))
            if (eligible.contains(id))
                if (const auto record = query->hypothesis(id);
                    record && record->identity.kind == "FunctionBodyHypothesis.v1") {
                    const auto body = core::decode_function_body_hypothesis_payload(record->identity.payload_key);
                    if (!body || body->entry != function.key.entry)
                        continue;
                    for (const auto& evidence : body->instruction_evidence)
                        if (const auto added = add_evidence(evidence.start, evidence.bytes); !added)
                            return std::unexpected(added.error());
                }

        std::vector<core::FunctionInstructionEvidence> evidence;
        evidence.reserve(starts.size());
        for (const auto start : starts) {
            const auto bytes = evidence_by_start.find(start);
            if (bytes == evidence_by_start.end())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A post-cut function body is missing exact decoded bytes for an instruction start",
                    "Refresh the decoded listing or reuse a supported candidate that retains bytes for every start."));
            evidence.push_back(core::FunctionInstructionEvidence{start, bytes->second});
        }
        return legacy::FunctionCandidateProposal{
            function.key.entry.offset, function.name,       std::move(ranges),
            std::move(starts),         std::move(producer), "projected-listing-or-retained-candidate-bytes.v1",
            std::move(evidence)};
    }

    /// Routes a user-created body to hypotheses after its resource body-authority cut.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::CreateFunction& command, const core::contracts::CommandRequest& request) {
        telemetry::Span span{"project.hypothesis.function_create", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        const auto artifact_key = config_.primary_artifact.sha256.empty()
                                      ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                      : config_.primary_artifact.sha256;
        const auto body_authority =
            projection_->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body);
        span.attribute("recode.semantic.function_body_authority",
                       body_authority == core::contracts::SemanticAuthority::hypothesis ? "hypothesis" : "legacy");
        std::vector<core::events::EventDraft> drafts;
        if (body_authority == core::contracts::SemanticAuthority::legacy) {
            drafts.push_back(core::events::function_state_changed(config_.id, command.function, request.correlation,
                                                                  "user", request.id.value()));
        } else {
            auto proposal =
                make_function_candidate_proposal(command.function, "user-create-function:" + request.id.value());
            if (!proposal) {
                span.fail("Post-cut function body did not carry complete candidate evidence");
                return std::unexpected(proposal.error());
            }
            const auto candidate_drafts = analysis::LegacyAnalysisAdapter::candidate_events(
                config_, std::span{&*proposal, 1U}, request.correlation);
            if (!candidate_drafts) {
                span.fail("Post-cut function candidate could not be encoded");
                return std::unexpected(candidate_drafts.error());
            }
            drafts.push_back(core::events::function_metadata_changed(config_.id, command.function, request.correlation,
                                                                     "user", request.id.value()));
            drafts.insert(drafts.end(), candidate_drafts->begin(), candidate_drafts->end());
            span.attribute("recode.hypothesis.function_candidate_event_count",
                           static_cast<std::int64_t>(candidate_drafts->size()));
        }
        const auto committed = commit(drafts, request.expected_revision);
        if (!committed) {
            span.fail("Function creation commit failed");
            return std::unexpected(committed.error());
        }
        span.result(body_authority == core::contracts::SemanticAuthority::hypothesis ? "candidate_added" : "created");
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{command.function},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Runs a selected decompilation synchronously when explicitly requested as an inline command.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::DecompileFunction& command, const core::contracts::CommandRequest& request) {
        auto result = decompile(command.function).get();
        if (!result)
            return std::unexpected(result.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::move(*result)},
                                                {},
                                                projection_->checkpoint(),
                                                {}};
    }

    /// Closes a session only after the command has passed through its owning project handler.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::CloseProject& /* Request to close this project session. */,
                   const core::contracts::CommandRequest& request) {
        close();
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::monostate{}},
                                                {},
                                                projection_->checkpoint(),
                                                {}};
    }

    /// The config associated with this project session.
    ProjectConfig config_;
    /// Mutex that protects the associated mutable state from concurrent access.
    mutable std::mutex mutex_;
    /// Wakes close() after the active coordinator commits a terminal state and releases its shared operation handle.
    std::condition_variable analysis_finished_;
    /// True from coordinator entry until analyze_impl has reacquired the session lock after every exit.
    bool analysis_running_{};
    /// Cancellation handle shared with the coordinator so close() can stop unlocked analyzer work.
    std::shared_ptr<core::contracts::OperationControl> active_analysis_operation_;
    /// Mutable project state updated as events are committed.
    ProjectState state_;
    /// Worker pool that runs analysis and decompilation work for the project.
    std::shared_ptr<workers::WorkerPool> workers_;
    /// Event bus used to publish committed project changes.
    std::shared_ptr<event_bus::EventBus> bus_;
    /// Project-scoped observer identity removed when this session closes or is destroyed.
    std::optional<core::contracts::SubscriptionId> automatic_analysis_subscription_;
    /// Maps committed event types to registered native analyzers that should run after a commit.
    recode::runtime::analysis::TriggerIndex automatic_analysis_trigger_index_;
    /// Mutex that protects the bounded pending-trigger mailbox and its scheduling lifecycle.
    mutable std::mutex automatic_analysis_mutex_;
    /// Newly committed trigger envelopes waiting for one native analysis delta wave.
    std::vector<core::events::EventEnvelope> automatic_analysis_pending_events_;
    /// Sum of payload bytes retained by the pending automatic trigger mailbox.
    std::size_t automatic_analysis_pending_payload_bytes_{};
    /// Highest project event sequence already considered by the trigger observer for at-least-once deduplication.
    std::uint64_t automatic_analysis_last_seen_sequence_{};
    /// Latest matching trigger accepted by the mailbox, used to detect new work without retrying one failed wave forever.
    std::uint64_t automatic_analysis_last_trigger_sequence_{};
    /// Requests one full native refresh after the bounded pending mailbox cannot retain every causative event.
    bool automatic_analysis_full_refresh_required_{};
    /// Indicates that a worker currently owns or is queued to drain the trigger mailbox.
    bool automatic_analysis_worker_scheduled_{};
    /// Keeps a fresh onboarding project idle until its first explicit full analysis profile.
    bool automatic_analysis_enabled_{true};
    /// Prevents new scheduling after close even when EventBus already copied a callback for delivery.
    bool automatic_analysis_stopping_{};
    /// Append-only event log that persists committed project changes.
    std::shared_ptr<event_store::AppendOnlyLog> log_;
    /// SQLite store that persists the current project projections.
    std::shared_ptr<storage::SqliteProjectionStore> projection_store_;
    /// Software-model projection updated by committed events.
    std::shared_ptr<projections::SoftwareModelProjection> projection_;
    /// Commit coordinator that serializes event and projection updates.
    projections::ProjectionCoordinator coordinator_;
    /// Registry used to look up project analyzers.
    std::shared_ptr<recode::runtime::analysis::AnalyzerRegistry> analyzer_registry_;
    /// Analysis scheduler that runs registered analyzers.
    recode::runtime::analysis::AnalysisScheduler scheduler_;
    /// PE loader used to materialize the primary binary.
    pe_service::PeLoaderService loader_;
    /// Binary image associated with the selected process or project.
    std::shared_ptr<pe_service::PeImage> image_;
    /// P-code decoder used to interpret instruction bytes.
    std::shared_ptr<sleigh_service::SleighService> decoder_;
    /// Decompiler service used to lift analyzed functions.
    std::shared_ptr<decompiler_service::DecompilerService> decompiler_;
    /// Architecture resolved for the active project image.
    std::shared_ptr<const core::ArchitectureDescription> architecture_;
    /// Next operation sequence number allocated by this project session.
    std::uint64_t next_operation_{1};
};

} // namespace recode::runtime::project
