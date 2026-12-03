// Module purpose: This module coordinates native and legacy analysis, provider repair, and optional direct fact
// promotion while the project session retains commit serialization. It restarts the full profile when unlocked
// compatibility work observes stale inputs.
export module recode.runtime.project.analysis.coordinator;

import analyzer;
import recode.core;
import recode.runtime.analysis.scheduler;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.event_store.log;
import recode.runtime.project.analysis.legacy_analysis_adapter;
import recode.runtime.project.config;
import recode.runtime.project.state;
import recode.runtime.projections.software_model;
import recode.runtime.storage.objects.store;
import recode.runtime.workers.task;
import recode.observability.telemetry;
import recode.service.sleigh;
import std;

namespace recode::runtime::project::analysis {
namespace {

/// Persists a terminal outcome if any path exits after an analysis run has durably started.
/// @tparam Commit Session callback that serializes one lifecycle event and advances project revision.
template <typename Commit> class AnalysisRunTerminalGuard final {
public:
    /// Retains the run identity and commit lane until the coordinator confirms a terminal marker.
    /// @param state Mutable project state updated by the supplied commit callback.
    /// @param project Project identity that scopes the analysis run.
    /// @param run Durable run identity whose started state must be closed.
    /// @param correlation Correlation identity shared with the run's other lifecycle events.
    /// @param commit Session callback used to commit the fallback terminal state.
    AnalysisRunTerminalGuard(recode::runtime::project::ProjectState& state, const recode::core::ProjectId& project,
                             const recode::core::AnalysisRunId& run, const recode::core::CorrelationId& correlation,
                             Commit& commit)
        : state_(state), project_(project), run_(run), correlation_(correlation), commit_(commit) {}

    /// Attempts to persist failed/cancelled status without throwing during scope unwinding.
    ~AnalysisRunTerminalGuard() noexcept {
        if (terminal_committed_)
            return;
        const bool project_stopping = state_.status == recode::runtime::project::ProjectStatus::closed ||
                                      state_.status == recode::runtime::project::ProjectStatus::closing;
        if (!project_stopping)
            state_.status = recode::runtime::project::ProjectStatus::ready;
        try {
            std::string terminal_status{failure_status_};
            if (project_stopping)
                terminal_status = "cancelled";
            const auto terminal = recode::core::events::analysis_run_state_changed(
                project_, run_, std::move(terminal_status), correlation_);
            const auto result = commit_(std::span{&terminal, 1}, state_.revision);
            if (!result)
                recode::observability::telemetry::log(
                    recode::observability::telemetry::Severity::error, "analysis",
                    "Could not persist the terminal status for an incomplete analysis run",
                    std::array{recode::observability::telemetry::Field{"recode.program.id", project_.value()},
                               recode::observability::telemetry::Field{"recode.analysis.run_id", run_.value()},
                               recode::observability::telemetry::Field{"recode.error.code",
                                                                 static_cast<std::int64_t>(result.error().code)}});
        } catch (...) {
            recode::observability::telemetry::log(
                recode::observability::telemetry::Severity::error, "analysis",
                "Could not construct or commit the terminal status for an incomplete analysis run",
                std::array{recode::observability::telemetry::Field{"recode.program.id", project_.value()},
                           recode::observability::telemetry::Field{"recode.analysis.run_id", run_.value()}});
        }
    }

    /// Selects cancelled as the fallback terminal outcome for cooperative stop requests.
    void mark_cancelled() noexcept {
        failure_status_ = "cancelled";
    }

    /// Records that completed or superseded was already committed for this run.
    void mark_terminal_committed() noexcept {
        terminal_committed_ = true;
    }

private:
    /// Mutable project lifecycle state shared by the enclosing coordinator call.
    recode::runtime::project::ProjectState& state_;
    /// Project identity written into the fallback lifecycle event.
    recode::core::ProjectId project_;
    /// Run identity written into the fallback lifecycle event.
    recode::core::AnalysisRunId run_;
    /// Correlation identity retained across a failed or cancelled run.
    recode::core::CorrelationId correlation_;
    /// Commit callback owned by the enclosing coordinator invocation.
    Commit& commit_;
    /// Fallback terminal category used unless the project has already closed.
    std::string_view failure_status_{"failed"};
    /// Whether a normal terminal event is already durable and needs no fallback marker.
    bool terminal_committed_{};
};

} // namespace
} // namespace recode::runtime::project::analysis

export namespace recode::runtime::project::analysis {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace event_store = recode::runtime::event_store;
namespace projections = recode::runtime::projections;
namespace telemetry = recode::observability::telemetry;
namespace sleigh_service = recode::services::sleigh;
namespace storage_objects = recode::runtime::storage::objects;

/// Coordinates full native/compatibility analysis and native post-commit delta waves while borrowing the session's
/// lifecycle and commit lane.
/// The caller holds the project mutation lock and owns the log, scheduler, providers, and span for this call.
class AnalysisCoordinator final {
public:
    /// Runs one project analysis, commits its events, and returns the stable run/revision summary.
    /// @param config Immutable project identity and artifact/resource settings for the analysis snapshot.
    /// @param state Mutable project lifecycle state; commits update its revision through the supplied callback.
    /// @param next_operation Monotonic identity sequence used to derive run and correlation IDs.
    /// @param log Authoritative event history used only to refresh bounded post-commit trigger deltas on retry.
    /// @param scheduler Native dependency-aware analysis scheduler.
    /// @param architecture Loaded architecture description shared with the native providers.
    /// @param projection Current query projection used by native analyzers.
    /// @param decoder Initialized Sleigh decoder used as the native instruction provider.
    /// @param selected_options Optional caller-selected legacy profile; empty selects the established complete profile.
    /// @param operation_id Correlation identity propagated to the native operation context.
    /// @param span Active project analysis span receiving errors, bounded attributes, and result state.
    /// @param commit Session callback that serializes durable event commits and advances project revision.
    /// @param trigger_batch Optional post-commit delta used instead of the full historical trigger stream.
    /// @param include_legacy_profile Whether to run the compatibility profile after native scheduling.
    /// @param stale_profile_retry_attempt Number of full-profile restarts already used for stale compatibility inputs.
    /// @param operation_control Optional session-owned cancellation state shared with project close.
    /// @param progress_handler Best-effort observer for analyzer and project-publication milestones.
    /// @param object_store Project-local immutable object store shared with event replay and SQLite reducers.
    /// @param generated_source_events_only Proves a bounded revision interval contains only derived source-file events.
    /// @return Completed run/revision information or the first lifecycle, scheduler, adapter, or commit diagnostic.
    template <typename UnlockCommitLane, typename RelockCommitLane, typename Commit, typename MemoryProviderFactory>
    [[nodiscard]] static core::Result<AnalysisSummary>
    run(const ProjectConfig& config, ProjectState& state, std::uint64_t& next_operation,
        event_store::AppendOnlyLog& log, recode::runtime::analysis::AnalysisScheduler& scheduler,
        const std::shared_ptr<const core::ArchitectureDescription>& architecture,
        const std::shared_ptr<projections::SoftwareModelProjection>& projection,
        const std::shared_ptr<sleigh_service::SleighService>& decoder,
        std::optional<legacy::AnalysisOptions> selected_options, const core::OperationId& operation_id,
        telemetry::Span& span, UnlockCommitLane&& unlock_commit_lane, RelockCommitLane&& relock_commit_lane,
        Commit&& commit, MemoryProviderFactory&& memory_provider_factory,
        std::optional<core::events::EventBatch> trigger_batch = std::nullopt, bool include_legacy_profile = true,
        std::size_t stale_profile_retry_attempt = 0U,
        std::shared_ptr<recode::runtime::workers::OperationControl> operation_control = {},
        legacy::AnalysisProgressHandler progress_handler = {},
        std::shared_ptr<storage_objects::ObjectStore> object_store = {},
        LegacyPeImageCache* legacy_pe_image_cache = nullptr,
        std::function<core::Result<bool>(core::Revision, core::Revision)> generated_source_events_only = {}) {
        LegacyPeImageCache local_legacy_pe_image_cache;
        if (legacy_pe_image_cache == nullptr)
            legacy_pe_image_cache = &local_legacy_pe_image_cache;
        span.attribute("recode.program.id", config.id.value());
        bool progress_observer_available = static_cast<bool>(progress_handler);
        const auto report_progress = [&](legacy::AnalysisProgressSnapshot progress) {
            if (!progress_observer_available)
                return;
            try {
                progress_handler(progress);
            } catch (const std::exception&) {
                // Progress delivery is observational and must not change a validated project's commit outcome.
                progress_observer_available = false;
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Analysis progress observer failed; continuing without further updates",
                               std::array{telemetry::Field{"recode.analysis.progress_observer_status",
                                                          std::string{"disabled_after_exception"}}});
            } catch (...) {
                // Disable observers with unknown failures instead of repeating an unsafe delivery attempt.
                progress_observer_available = false;
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Analysis progress observer failed; continuing without further updates",
                               std::array{telemetry::Field{"recode.analysis.progress_observer_status",
                                                          std::string{"disabled_after_unknown_exception"}}});
            }
        };
        span.attribute("recode.project.revision", static_cast<std::int64_t>(state.revision.value));
        span.attribute("recode.analysis.primary_artifact.id", config.primary_artifact.id.value());
        span.attribute("recode.analysis.primary_artifact.digest",
                       config.primary_artifact.sha256.empty() ? "unavailable" : config.primary_artifact.sha256);
        span.attribute("recode.analysis.primary_artifact.format",
                       config.primary_artifact.format.empty() ? "unknown" : config.primary_artifact.format);
        span.attribute("recode.analysis.primary_artifact.byte_size_bytes",
                       static_cast<std::int64_t>(config.primary_artifact.byte_size));
        span.attribute("recode.analysis.trigger_mode", trigger_batch ? "post_commit_delta" : "full_project_state");
        span.attribute("recode.analysis.compatibility_profile_enabled", include_legacy_profile);
        span.attribute("recode.analysis.processor.language_id",
                       architecture ? architecture->language_id : "unavailable");
        span.attribute("recode.analysis.processor.compiler_spec_id",
                       architecture ? architecture->compiler_spec_id : "unavailable");
        span.attribute("recode.analysis.processor.architecture_id",
                       architecture ? architecture->architecture_id : "unavailable");
        span.attribute("recode.analysis.processor.pointer_size_bytes",
                       architecture ? static_cast<std::int64_t>(architecture->pointer_size) : std::int64_t{0});
        span.attribute("recode.analysis.processor.big_endian", architecture && architecture->big_endian);
        const auto sla_filename = config.sleigh_specification.filename().string();
        span.attribute("recode.analysis.decoder.sla_filename", sla_filename.empty() ? "unavailable" : sla_filename);
        const auto project_stopping = [&state] {
            return state.status == ProjectStatus::closed || state.status == ProjectStatus::closing;
        };
        if (project_stopping()) {
            span.fail("Project is closed or closing");
            const auto error = core::Error::make(core::DiagnosticCode::project_closed, "Project is closed");
            telemetry::log(
                telemetry::Severity::warning, "analysis", "Analysis was rejected for a closed project",
                std::array{telemetry::Field{"recode.program.id", config.id.value()},
                           telemetry::Field{"recode.project.revision", static_cast<std::int64_t>(state.revision.value)},
                           telemetry::Field{"recode.error.code", static_cast<std::int64_t>(error.code)},
                           telemetry::Field{"recode.error.message", error.message}});
            return std::unexpected(error);
        }
        // Reconcile workspace-seeded type events before optimistic analysis markers use the session revision.
        const auto current_revision = log.last_revision(config.id);
        if (!current_revision) {
            span.fail("Project revision could not be read");
            telemetry::log(
                telemetry::Severity::error, "analysis", "Could not read the project revision before analysis",
                std::array{
                    telemetry::Field{"recode.program.id", config.id.value()},
                    telemetry::Field{"recode.error.code", static_cast<std::int64_t>(current_revision.error().code)},
                    telemetry::Field{"recode.error.message", current_revision.error().message.substr(0U, 512U)},
                    telemetry::Field{"recode.error.remediation",
                                     current_revision.error().remediation.substr(0U, 512U)}});
            return std::unexpected(current_revision.error());
        }
        if (state.revision.value != current_revision->value) {
            telemetry::log(telemetry::Severity::debug, "analysis",
                           "Reconciled the project lifecycle revision with durable event history",
                           std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                      telemetry::Field{"recode.project.previous_revision",
                                                       static_cast<std::int64_t>(state.revision.value)},
                                      telemetry::Field{"recode.project.durable_revision",
                                                       static_cast<std::int64_t>(current_revision->value)}});
            state.revision = *current_revision;
        }
        state.status = ProjectStatus::analyzing;
        const auto run_id = core::AnalysisRunId{core::make_identifier("analysis", next_operation++)};
        const auto correlation = core::CorrelationId{core::make_identifier("analysis-correlation", next_operation++)};
        span.attribute("recode.analysis.run_id", run_id.value());
        span.attribute("recode.correlation.id", correlation.value());
        // Keep diagnostics stage-oriented so one failed run can be followed across scheduling, validation, and commit.
        const auto log_failure = [&](std::string_view stage, const core::Error& error) {
            span.attribute("recode.analysis.failure_stage", stage);
            telemetry::log(
                telemetry::Severity::error, "analysis", "Analysis stage failed",
                std::array{telemetry::Field{"recode.program.id", config.id.value()},
                           telemetry::Field{"recode.analysis.run_id", run_id.value()},
                           telemetry::Field{"recode.correlation.id", correlation.value()},
                           telemetry::Field{"recode.analysis.failure_stage", std::string{stage}},
                           telemetry::Field{"recode.project.revision", static_cast<std::int64_t>(state.revision.value)},
                           telemetry::Field{"recode.error.code", static_cast<std::int64_t>(error.code)},
                           telemetry::Field{"recode.error.message", error.message.substr(0U, 512U)},
                           telemetry::Field{"recode.error.remediation", error.remediation.substr(0U, 512U)}});
        };
        const auto started = core::events::analysis_run_state_changed(config.id, run_id, "started", correlation);
        if (const auto committed = commit(std::span{&started, 1}, state.revision); !committed) {
            span.fail("Analysis start could not be committed");
            log_failure("run_start_commit", committed.error());
            return std::unexpected(committed.error());
        }
        // Once `started` is durable, every later exit must write a terminal outcome or report that write failure.
        AnalysisRunTerminalGuard terminal_guard{state, config.id, run_id, correlation, commit};
        telemetry::log(
            telemetry::Severity::info, "analysis", "Project analysis run started",
            std::array{telemetry::Field{"recode.program.id", config.id.value()},
                       telemetry::Field{"recode.analysis.run_id", run_id.value()},
                       telemetry::Field{"recode.correlation.id", correlation.value()},
                       telemetry::Field{"recode.project.revision", static_cast<std::int64_t>(state.revision.value)},
                       telemetry::Field{"recode.analysis.profile_selected", selected_options.has_value()}});
        core::Result<core::contracts::EventStream> history = core::contracts::EventStream{};
        // Full/manual analysis evaluates the current revision-pinned project model. Replaying every historical event
        // would make the input grow with project age and repeat past derived mutations. The legacy compatibility
        // profile already performs its complete pass against the same current project snapshot.
        span.attribute("recode.analysis.history_read_duration_ms", 0.0);
        span.attribute("recode.analysis.history_read_status",
                       trigger_batch ? "skipped_for_post_commit_delta" : "skipped_for_full_project_snapshot");
        core::contracts::AnalysisSnapshot snapshot;
        snapshot.project = config.id;
        // One immutable query object supplies every projected input for this run.
        const auto snapshot_pin_started = std::chrono::steady_clock::now();
        auto pinned_query = projection->pinned_snapshot();
        const auto pinned_revision = pinned_query->current_revision();
        span.attribute("recode.analysis.snapshot_pin_duration_ms",
                       std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - snapshot_pin_started)
                           .count());
        span.attribute("recode.analysis.snapshot_revision", static_cast<std::int64_t>(pinned_revision.value));
        span.attribute("recode.analysis.history_event_count", std::int64_t{0});
        span.attribute("recode.analysis.trigger_event_count",
                       static_cast<std::int64_t>(trigger_batch ? trigger_batch->events.size() : 0U));
        if (pinned_revision != state.revision) {
            // A mismatched source means lifecycle state and projected inputs cannot be treated as one snapshot.
            span.attribute("recode.analysis.snapshot_status", "revision_mismatch");
            span.fail("Project query snapshot does not match the analysis revision");
            const auto error =
                core::Error::make(core::DiagnosticCode::projection_failure,
                                  "Project query snapshot revision does not match the current project revision",
                                  "Rebuild the projection from durable history before retrying analysis.");
            log_failure("snapshot_revision_validation", error);
            return std::unexpected(error);
        }
        snapshot.revision = pinned_revision;
        snapshot.scope = core::contracts::AnalysisScope::project;
        const auto capture_analysis_resources = [&]() -> core::Result<core::ResourceSetIdentity> {
            std::vector<core::ResourceIdentity> analysis_resources{
                core::ResourceIdentity{"primary", config.primary_artifact.id.value(), config.primary_artifact.sha256,
                                       config.primary_artifact.byte_size, "PE", "", true,
                                       config.primary_input_content_path().string()}};
            const auto capture_external_resource = [&](std::string_view kind, std::string logical_id,
                                                       const std::filesystem::path& path,
                                                       std::string_view format) -> core::Result<void> {
                auto resource =
                    recode::runtime::analysis::capture_external_file_resource(kind, logical_id, path, format);
                if (!resource)
                    return std::unexpected(resource.error());
                analysis_resources.push_back(std::move(*resource));
                return {};
            };
            std::optional<std::filesystem::path> pdb_input_path;
            if (selected_options) {
                // Selected PDB analyzers consume only their caller-provided path; the complete profile resolves its
                // sibling sidecar separately to keep the established user-selection contract.
                if ((selected_options->pdb_universal || selected_options->pdb_msdia) &&
                    !selected_options->pdb_path.empty())
                    pdb_input_path = selected_options->pdb_path;
            } else {
                auto sibling_pdb = std::filesystem::path{config.primary_artifact.locator};
                sibling_pdb.replace_extension(".pdb");
                std::error_code pdb_status_error;
                if (std::filesystem::is_regular_file(sibling_pdb, pdb_status_error))
                    pdb_input_path = std::move(sibling_pdb);
            }
            if (pdb_input_path) {
                const auto logical_id = config.primary_artifact.id.value() + ":pdb";
                if (const auto captured = capture_external_resource("pdb", logical_id, *pdb_input_path, "PDB.v1");
                    !captured)
                    return std::unexpected(captured.error());
            }
            if (selected_options && selected_options->apply_data_archives) {
                for (std::size_t index{}; index < selected_options->data_archive_paths.size(); ++index) {
                    const auto& archive_path = selected_options->data_archive_paths[index];
                    if (archive_path.empty())
                        continue;
                    const auto logical_id = config.primary_artifact.id.value() + ":data-archive:" +
                                            std::to_string(index);
                    if (const auto captured = capture_external_resource(
                            "data_archive", logical_id, archive_path, "GDT.v1"); !captured)
                        return std::unexpected(captured.error());
                }
            }
            return core::ResourceSetIdentity{config.primary_artifact.sha256, std::move(analysis_resources)};
        };
        auto analysis_resources = capture_analysis_resources();
        if (!analysis_resources) {
            state.status = ProjectStatus::ready;
            span.fail(analysis_resources.error(), "legacy_external_input_capture");
            log_failure("legacy_external_input_capture", analysis_resources.error());
            return std::unexpected(analysis_resources.error());
        }
        snapshot.resources = std::move(*analysis_resources);
        snapshot.architecture = architecture;
        snapshot.query = pinned_query;
        snapshot.memory = memory_provider_factory(pinned_query);
        snapshot.decoder = decoder;
        // In the in-memory SQLite backend, each pinned query holds the database read gate until its last shared
        // reference is released; analyzer publication must drop both coordinator and snapshot references first.
        const auto release_query_snapshot = [&] {
            snapshot.query.reset();
            pinned_query.reset();
        };
        // The session shares this handle with close() so a closing project can stop queued analysis cooperatively.
        auto operation = operation_control ? std::move(operation_control)
                                           : std::make_shared<recode::runtime::workers::OperationControl>();
        constexpr std::size_t maximum_stale_retries{2U};
        std::size_t stale_retry_count{};
        std::size_t failed_read_set_index{};
        std::uint64_t trigger_sequence_watermark{};
        if (trigger_batch)
            for (const auto& event : trigger_batch->events)
                trigger_sequence_watermark = std::max(trigger_sequence_watermark, event.global_sequence);
        core::Result<recode::runtime::analysis::SchedulerReport> report = std::unexpected(
            core::Error::make(core::DiagnosticCode::unknown, "Dependency-aware analysis did not start"));
        const auto scheduler_started = std::chrono::steady_clock::now();
        std::chrono::duration<double, std::milli> currentness_duration{};
        for (std::size_t attempt{}; attempt <= maximum_stale_retries; ++attempt) {
            if (attempt != 0U) {
                // Refresh the projection, but preserve a delta run's original causes while adding only events
                // committed after those causes; full runs use the current project-scoped analyzer inputs directly.
                pinned_query = projection->pinned_snapshot();
                if (!pinned_query || pinned_query->current_revision() != state.revision) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Project query snapshot did not catch up to the durable revision before analyzer retry",
                        "Rebuild the projection from durable history before retrying analysis.");
                    span.attribute("recode.analysis.read_set_status", "retry_snapshot_unavailable");
                    span.fail("A current project snapshot could not be captured for analyzer retry");
                    log_failure("stale_retry_snapshot", error);
                    return std::unexpected(error);
                }
                snapshot.revision = pinned_query->current_revision();
                snapshot.query = pinned_query;
                history = core::contracts::EventStream{};
                if (trigger_batch) {
                    // Saturation avoids wrapping to sequence zero if a valid future format ever reaches UINT64_MAX.
                    const auto retry_from_sequence =
                        trigger_sequence_watermark > 0U
                            ? (trigger_sequence_watermark == std::numeric_limits<std::uint64_t>::max()
                                   ? trigger_sequence_watermark
                                   : trigger_sequence_watermark + 1U)
                            : std::uint64_t{1U};
                    history = log.read(config.id, core::Revision{retry_from_sequence});
                    if (!history) {
                        span.attribute("recode.analysis.read_set_status", "retry_history_unavailable");
                        span.fail("Committed event changes could not be refreshed for analyzer retry");
                        log_failure("stale_retry_history", history.error());
                        return std::unexpected(history.error());
                    }
                }
                span.attribute("recode.analysis.retry_event_count", static_cast<std::int64_t>(history->events.size()));
                telemetry::log(
                    telemetry::Severity::info, "analysis", "Retrying analyzers after a stale declared input",
                    std::array{telemetry::Field{"recode.program.id", config.id.value()},
                               telemetry::Field{"recode.analysis.run_id", run_id.value()},
                               telemetry::Field{"recode.analysis.retry_count",
                                                static_cast<std::int64_t>(stale_retry_count)},
                               telemetry::Field{"recode.project.revision",
                                                static_cast<std::int64_t>(snapshot.revision.value)}});
            }
            telemetry::log(
                telemetry::Severity::debug, "analysis", "Dispatching dependency-aware analyzers",
                std::array{telemetry::Field{"recode.program.id", config.id.value()},
                           telemetry::Field{"recode.analysis.run_id", run_id.value()},
                           telemetry::Field{"recode.project.revision", static_cast<std::int64_t>(snapshot.revision.value)},
                           telemetry::Field{"recode.analysis.history_event_count",
                                            static_cast<std::int64_t>(history->events.size())}});
            core::events::EventBatch event_batch;
            if (trigger_batch) {
                event_batch.events = trigger_batch->events;
                if (attempt != 0U)
                    for (const auto& event : history->events)
                        if (event.global_sequence > trigger_sequence_watermark)
                            event_batch.events.push_back(event);
            }
            // Analyzer work sees immutable shared providers while unrelated project operations may commit.
            unlock_commit_lane();
            try {
                report = scheduler.run(
                    snapshot, std::move(event_batch),
                    core::contracts::OperationContext{
                        config.id, snapshot.revision,
                        core::contracts::CancellationQuery{[operation] {
                            return operation->cancellation().stop_requested();
                        }},
                        operation_id});
            } catch (const std::exception& error) {
                report = std::unexpected(core::Error::make(
                    core::DiagnosticCode::unknown, "Dependency-aware analyzer scheduler raised an exception",
                    std::string{error.what()}.substr(0U, 512U)));
            } catch (...) {
                report = std::unexpected(core::Error::make(
                    core::DiagnosticCode::unknown,
                    "Dependency-aware analyzer scheduler raised a non-standard exception"));
            }
            // Relock after both success and contained exceptions before touching session-owned state again.
            relock_commit_lane();
            if (!report) {
                span.attribute("recode.analysis.scheduler_duration_ms",
                               std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - scheduler_started)
                                   .count());
                span.fail("Dependency-aware analysis scheduler failed");
                log_failure("analyzer_scheduler", report.error());
                if (report.error().code == core::DiagnosticCode::cancelled)
                    terminal_guard.mark_cancelled();
                return std::unexpected(report.error());
            }
            if (project_stopping()) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::project_closed,
                    "Project closed while dependency-aware analyzers were running",
                    "Open the project again before starting analysis.");
                span.fail("Project closed while analyzer work was in flight");
                log_failure("analyzer_project_closed", error);
                terminal_guard.mark_cancelled();
                return std::unexpected(error);
            }
            state.status = ProjectStatus::analyzing;
            const auto currentness_attempt_started = std::chrono::steady_clock::now();
            pinned_query = projection->pinned_snapshot();
            if (!pinned_query || pinned_query->current_revision() != state.revision) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Current project query does not match the durable revision after analyzer work",
                    "Rebuild the projection from durable history before publishing analysis output.");
                span.attribute("recode.analysis.read_set_status", "current_snapshot_unavailable");
                span.fail("A consistent current project query could not be captured after analyzer work");
                log_failure("read_set_revision_revalidation", error);
                return std::unexpected(error);
            }
            bool stale_input{};
            if (!report->output_read_sets.empty()) {
                for (std::size_t index{}; index < report->output_read_sets.size(); ++index) {
                    const auto& declaration = report->output_read_sets[index];
                    const auto current = recode::runtime::analysis::validate_analyzer_read_set_currentness(
                        declaration.read_set, *pinned_query, snapshot);
                    if (!current) {
                        if (current.error().code == core::DiagnosticCode::conflict) {
                            stale_input = true;
                            failed_read_set_index = index;
                            telemetry::log(
                                telemetry::Severity::warning, "analysis",
                                "Analyzer input changed while its project lock was released",
                                std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                           telemetry::Field{"recode.analysis.run_id", run_id.value()},
                                           telemetry::Field{"recode.analysis.analyzer_id", declaration.analyzer_id},
                                           telemetry::Field{"recode.analysis.read_set_index",
                                                            static_cast<std::int64_t>(index)},
                                           telemetry::Field{"recode.project.revision",
                                                            static_cast<std::int64_t>(state.revision.value)}});
                            break;
                        }
                        span.attribute("recode.analysis.read_set_status", "rejected");
                        span.attribute("recode.analysis.read_set_failure_index", static_cast<std::int64_t>(index));
                        span.fail("Analyzer output read set could not be validated before publication");
                        telemetry::log(
                            telemetry::Severity::error, "analysis",
                            "Analyzer output read set failed publication-time validation",
                            std::array{
                                telemetry::Field{"recode.program.id", config.id.value()},
                                telemetry::Field{"recode.analysis.run_id", run_id.value()},
                                telemetry::Field{"recode.analysis.analyzer_id", declaration.analyzer_id},
                                telemetry::Field{"recode.analysis.read_set_index", static_cast<std::int64_t>(index)},
                                telemetry::Field{"recode.error.code", static_cast<std::int64_t>(current.error().code)},
                                telemetry::Field{"recode.error.message", current.error().message.substr(0U, 512U)},
                                telemetry::Field{"recode.error.remediation",
                                                 current.error().remediation.substr(0U, 512U)}});
                        return std::unexpected(current.error());
                    }
                    if (telemetry::enabled(telemetry::Severity::trace, "analysis"))
                        telemetry::log(telemetry::Severity::trace, "analysis",
                                       "Analyzer read set remained current at publication time",
                                       std::array{telemetry::Field{"recode.analysis.run_id", run_id.value()},
                                                  telemetry::Field{"recode.analysis.analyzer_id", declaration.analyzer_id},
                                                  telemetry::Field{"recode.analysis.read_set_index",
                                                                   static_cast<std::int64_t>(index)}});
                }
            }
            currentness_duration += std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - currentness_attempt_started);
            if (!stale_input)
                break;
            ++stale_retry_count;
            if (attempt == maximum_stale_retries) {
                span.attribute("recode.analysis.read_set_status", "retry_exhausted");
                span.attribute("recode.analysis.read_set_failure_index",
                               static_cast<std::int64_t>(failed_read_set_index));
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Analyzer inputs changed during every bounded retry attempt",
                    "Retry analysis after concurrent project updates have settled.");
                span.fail("Analyzer stale-input retry limit was exhausted");
                log_failure("stale_input_retry_exhausted", error);
                return std::unexpected(error);
            }
        }
        span.attribute("recode.analysis.scheduler_duration_ms",
                       std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - scheduler_started)
                           .count());
        span.attribute("recode.analysis.currentness_validation_duration_ms", currentness_duration.count());
        span.attribute("recode.analysis.stale_retry_count", static_cast<std::int64_t>(stale_retry_count));
        span.attribute("recode.analysis.read_set_status", "current");
        telemetry::log(telemetry::Severity::info, "analysis", "Dependency-aware analyzer pass completed",
                       std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                  telemetry::Field{"recode.analysis.run_id", run_id.value()},
                                  telemetry::Field{"recode.analysis.executed_analyzer_count",
                                                   static_cast<std::int64_t>(report->executed_analyzers.size())},
                                  telemetry::Field{"recode.analysis.command_count",
                                                   static_cast<std::int64_t>(report->commands.size())},
                                  telemetry::Field{"recode.analysis.read_set_count",
                                                   static_cast<std::int64_t>(report->output_read_sets.size())},
                                  telemetry::Field{"recode.analysis.stale_retry_count",
                                                   static_cast<std::int64_t>(stale_retry_count)},
                                  telemetry::Field{"recode.analysis.diagnostic_count",
                                                   static_cast<std::int64_t>(report->diagnostics.size())}});
        telemetry::Span legacy_span{"analysis.legacy_profile", operation_id, telemetry::SpanKind::internal, "analyzer"};
        legacy_span.attribute("recode.program.id", config.id.value());
        legacy_span.attribute("recode.analysis.run_id", run_id.value());
        const auto legacy_input_revision = state.revision;
        span.attribute("recode.analysis.legacy_input_revision",
                       static_cast<std::int64_t>(legacy_input_revision.value));
        const auto legacy_started = std::chrono::steady_clock::now();
        // ProjectConfig owns the digest and length established by the primary load/migration. Rehashing the retained
        // PE mapping here would reread the complete raw input for every manual analysis run.
        const auto& expected_primary_sha256 = config.primary_artifact.sha256;
        const auto expected_primary_byte_size = config.primary_artifact.byte_size;
        const auto expected_sla_fingerprint = decoder ? decoder->specification_fingerprint() : std::string{};
        core::Result<LegacyAnalysisOutput> legacy_analysis = LegacyAnalysisOutput{};
        constexpr std::size_t maximum_stale_profile_restarts{2U};
        // Restart the complete native-plus-compatibility operation so a changed event trigger cannot leave native
        // work from the abandoned revision combined with fresh legacy output. The superseded marker closes the old run
        // in the durable lifecycle stream before a fresh current-state snapshot is captured.
        const auto restart_stale_profile = [&](std::string_view stale_reason) -> core::Result<AnalysisSummary> {
            // The superseded marker is itself a projection write, so it cannot run while this attempt owns a reader.
            release_query_snapshot();
            state.status = ProjectStatus::ready;
            const auto superseded =
                core::events::analysis_run_state_changed(config.id, run_id, "superseded", correlation);
            if (const auto committed = commit(std::span{&superseded, 1}, state.revision); !committed) {
                span.fail("Stale analysis run could not be marked superseded");
                log_failure("stale_profile_supersede_commit", committed.error());
                return std::unexpected(committed.error());
            }
            terminal_guard.mark_terminal_committed();
            legacy_span.attribute("recode.analysis.retry_reason", std::string{stale_reason});
            legacy_span.result("stale_retry");
            span.attribute("recode.analysis.stale_profile_retry_count",
                           static_cast<std::int64_t>(stale_profile_retry_attempt + 1U));
            telemetry::log(
                telemetry::Severity::warning, "analysis",
                stale_profile_retry_attempt < maximum_stale_profile_restarts
                    ? "Restarting the complete profile after compatibility inputs changed"
                    : "Compatibility inputs remained stale after bounded full-profile restarts",
                std::array{telemetry::Field{"recode.program.id", config.id.value()},
                           telemetry::Field{"recode.analysis.run_id", run_id.value()},
                           telemetry::Field{"recode.analysis.retry_reason", std::string{stale_reason}},
                           telemetry::Field{"recode.analysis.retry_attempt",
                                            static_cast<std::int64_t>(stale_profile_retry_attempt + 1U)},
                           telemetry::Field{"recode.analysis.retry_limit",
                                            static_cast<std::int64_t>(maximum_stale_profile_restarts)},
                           telemetry::Field{"recode.project.revision", static_cast<std::int64_t>(state.revision.value)}});
            if (stale_profile_retry_attempt >= maximum_stale_profile_restarts) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Compatibility inputs kept changing during every bounded full-profile restart: " +
                        std::string{stale_reason},
                    "Retry analysis after project and external artifact updates have settled.");
                span.fail("Stale compatibility input restart limit was exhausted");
                log_failure("stale_profile_retry_exhausted", error);
                return std::unexpected(error);
            }
            // A retry starts from the full current project state even when the abandoned call was a delta, ensuring
            // project-scoped native checks and compatibility inputs use the same latest snapshot.
            return run(config, state, next_operation, log, scheduler, architecture, projection, decoder,
                       selected_options, operation_id, span, unlock_commit_lane, relock_commit_lane, commit,
                       memory_provider_factory, std::nullopt, true, stale_profile_retry_attempt + 1U, operation,
                       report_progress, object_store, legacy_pe_image_cache, generated_source_events_only);
        };
        if (include_legacy_profile && config.has_pe_input_artifact) {
            // Compatibility analyzers have no general typed reads yet, so only full/manual runs invoke them and retain
            // the conservative revision fence. Automatic delta waves stay on the native typed-input path.
            unlock_commit_lane();
            try {
                legacy_analysis = LegacyAnalysisAdapter::run(config, selected_options, correlation,
                                                             legacy_span, snapshot,
                                                             expected_primary_sha256, expected_primary_byte_size,
                                                             expected_sla_fingerprint, report_progress,
                                                             object_store, projection, *legacy_pe_image_cache);
            } catch (const std::exception& error) {
                legacy_analysis = std::unexpected(core::Error::make(
                    core::DiagnosticCode::unknown, "Compatibility analyzer adapter raised an exception",
                    std::string{error.what()}.substr(0U, 512U)));
            } catch (...) {
                legacy_analysis = std::unexpected(core::Error::make(
                    core::DiagnosticCode::unknown, "Compatibility analyzer adapter raised a non-standard exception"));
            }
            relock_commit_lane();
        } else {
            legacy_span.attribute("recode.analysis.legacy_profile_status",
                                  include_legacy_profile ? "skipped_without_pe_input" : "skipped_for_native_delta");
            legacy_span.result("skipped");
        }
        const auto legacy_duration_ms =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - legacy_started).count();
        legacy_span.attribute("recode.analysis.legacy_profile_duration_ms", legacy_duration_ms);
        span.attribute("recode.analysis.legacy_profile_duration_ms", legacy_duration_ms);
        if (legacy_analysis) {
            telemetry::log(
                telemetry::Severity::info, "analysis", "Compatibility analysis adapter completed",
                std::array{telemetry::Field{"recode.program.id", config.id.value()},
                           telemetry::Field{"recode.analysis.run_id", run_id.value()},
                           telemetry::Field{"recode.analysis.legacy_profile_duration_ms", legacy_duration_ms},
                           telemetry::Field{"recode.analysis.unique_legacy_analyzer_count",
                                            static_cast<std::int64_t>(legacy_analysis->unique_analyzer_count)},
                           telemetry::Field{"recode.analysis.promoted_mutation_count",
                                            static_cast<std::int64_t>(legacy_analysis->promoted_mutations.size())},
                           telemetry::Field{"recode.analysis.reference_count",
                                            static_cast<std::int64_t>(legacy_analysis->reference_publication
                                                                          ? legacy_analysis->reference_publication
                                                                                ->references.size()
                                                                          : 0U)}});
        }
        if (project_stopping()) {
            const auto error = core::Error::make(
                core::DiagnosticCode::project_closed,
                "Project closed before analysis output could be prepared",
                "Open the project again before starting analysis.");
            if (include_legacy_profile)
                legacy_span.fail(error, "legacy_project_closed");
            span.fail("Project closed before analysis output preparation completed");
            log_failure("analysis_project_closed", error);
            terminal_guard.mark_cancelled();
            return std::unexpected(error);
        }
        bool safe_generated_source_rebase{};
        if (include_legacy_profile && state.revision != legacy_input_revision) {
            if (state.revision.value > legacy_input_revision.value && generated_source_events_only) {
                const auto safe = generated_source_events_only(legacy_input_revision, state.revision);
                if (safe)
                    safe_generated_source_rebase = *safe;
                else
                    telemetry::log(telemetry::Severity::warning, "analysis",
                                   "Could not prove analysis revision changes were limited to generated-source state",
                                   std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                              telemetry::Field{"recode.project.revision.original_expected",
                                                               static_cast<std::int64_t>(legacy_input_revision.value)},
                                              telemetry::Field{"recode.project.revision.current",
                                                               static_cast<std::int64_t>(state.revision.value)},
                                              telemetry::Field{"recode.error.message",
                                                               safe.error().message.substr(0U, 256U)}});
            }
            if (safe_generated_source_rebase) {
                span.attribute("recode.analysis.legacy_read_set_status", "rebased_over_generated_source_events");
                span.attribute("recode.analysis.legacy_revision_intervening_event_count",
                               static_cast<std::int64_t>(state.revision.value - legacy_input_revision.value));
                telemetry::log(
                    telemetry::Severity::info, "analysis",
                    "Analysis inputs remained current across generated-source state updates",
                    std::array{telemetry::Field{"recode.program.id", config.id.value()},
                               telemetry::Field{"recode.project.revision.original_expected",
                                                static_cast<std::int64_t>(legacy_input_revision.value)},
                               telemetry::Field{"recode.project.revision.current",
                                                static_cast<std::int64_t>(state.revision.value)},
                               telemetry::Field{"recode.project.revision.intervening_event_count",
                                                static_cast<std::int64_t>(state.revision.value -
                                                                         legacy_input_revision.value)}});
            } else {
                span.attribute("recode.analysis.legacy_read_set_status", "stale_project_revision");
                return restart_stale_profile("project_revision_changed");
            }
        }
        if (operation->cancellation().stop_requested()) {
            state.status = ProjectStatus::ready;
            terminal_guard.mark_cancelled();
            const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                                                 "Analysis was cancelled while output preparation was in progress");
            if (include_legacy_profile)
                legacy_span.fail(error, "legacy_analysis_cancelled");
            span.fail("Analysis output was discarded after cancellation");
            log_failure("analysis_cancelled", error);
            return std::unexpected(error);
        }
        if (!legacy_analysis) {
            if (include_legacy_profile && legacy_analysis.error().code == core::DiagnosticCode::conflict)
                return restart_stale_profile("legacy_adapter_conflict: " + legacy_analysis.error().message);
            legacy_span.fail(legacy_analysis.error(), "legacy_analysis_adapter");
            span.attribute("recode.analysis.failure_stage", "legacy_analysis_adapter");
            log_failure("legacy_analysis_adapter", legacy_analysis.error());
            return std::unexpected(legacy_analysis.error());
        }
        report_progress(legacy::AnalysisProgressSnapshot{
            .phase = legacy::AnalysisProgressPhase::finalizing,
            .stage = "validating_analysis_results",
            .message = "Validating analyzer results against the current project revision",
        });
        const auto& legacy_input_read_set = legacy_analysis->input_read_set;
        // Compatibility analysis runs without the project lane; validate its typed external inputs against both a
        // fresh query and the immutable providers before merging any promoted result into the commit batch.
        if (!legacy_input_read_set.partitions.empty()) {
            // Scope the validation snapshot so retry commits do not inherit its in-memory read gate.
            bool legacy_snapshot_unavailable{};
            const auto current = [&]() -> core::Result<void> {
                const auto current_query = projection->pinned_snapshot();
                if (!current_query || current_query->current_revision() != state.revision) {
                    legacy_snapshot_unavailable = true;
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Project query changed before compatibility output read-set validation",
                        "Rebuild the projection from durable history before retrying analysis."));
                }
                return recode::runtime::analysis::validate_analyzer_read_set_currentness(
                    legacy_input_read_set, *current_query, snapshot, safe_generated_source_rebase);
            }();
            if (!current) {
                if (legacy_snapshot_unavailable) {
                    state.status = ProjectStatus::ready;
                    span.attribute("recode.analysis.legacy_read_set_status", "current_snapshot_unavailable");
                    legacy_span.fail(current.error(), "legacy_read_set_snapshot");
                    log_failure("legacy_read_set_snapshot", current.error());
                    return std::unexpected(current.error());
                }
                // Conflicts are retryable stale evidence; malformed or unsupported contracts indicate rejected output.
                const auto stale = current.error().code == core::DiagnosticCode::conflict;
                if (stale)
                    return restart_stale_profile("legacy_typed_read_set_changed");
                state.status = ProjectStatus::ready;
                span.attribute("recode.analysis.legacy_read_set_status", stale ? "stale" : "rejected");
                legacy_span.fail(current.error(), stale ? "legacy_read_set_stale" : "legacy_read_set_rejected");
                span.fail("Compatibility analyzer output failed typed read-set validation");
                log_failure(stale ? "legacy_read_set_stale" : "legacy_read_set_rejected", current.error());
                return std::unexpected(current.error());
            }
            span.attribute("recode.analysis.legacy_read_set_status", "current");
            span.attribute("recode.analysis.legacy_read_partition_count",
                           static_cast<std::int64_t>(legacy_input_read_set.partitions.size()));
        }
        // Every input freshness check is complete; releasing these pins lets bounded result batches commit safely.
        release_query_snapshot();
        if (include_legacy_profile)
            legacy_span.result("completed");
        const auto merge_started = std::chrono::steady_clock::now();
        auto legacy_output = std::move(*legacy_analysis);
        telemetry::log(telemetry::Severity::info, "analysis", "Compatibility contribution prepared",
                       std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                  telemetry::Field{"recode.analysis.run_id", run_id.value()},
                                  telemetry::Field{"recode.analysis.legacy_profile_status",
                                                   std::string{include_legacy_profile ? "completed" : "skipped_delta"}},
                                  telemetry::Field{"recode.analysis.unique_legacy_analyzer_count",
                                                   static_cast<std::int64_t>(legacy_output.unique_analyzer_count)},
                                  telemetry::Field{"recode.analysis.promoted_mutation_count",
                                                   static_cast<std::int64_t>(legacy_output.promoted_mutations.size())},
                                  telemetry::Field{"recode.analysis.reference_count",
                                                   static_cast<std::int64_t>(legacy_output.reference_publication
                                                                                ? legacy_output.reference_publication->references.size()
                                                                                : 0U)},
                                  telemetry::Field{"recode.analysis.unique_legacy_analyzer_count",
                                                   static_cast<std::int64_t>(legacy_output.unique_analyzer_count)}});
        report->executed_analyzers.insert(report->executed_analyzers.end(), legacy_output.executed_analyzers.begin(),
                                          legacy_output.executed_analyzers.end());
        std::ranges::sort(report->executed_analyzers);
        report->executed_analyzers.erase(std::ranges::unique(report->executed_analyzers).begin(),
                                         report->executed_analyzers.end());
        span.attribute("recode.analysis.merge_duration_ms",
                       std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - merge_started)
                           .count());
        span.attribute("recode.analysis.combined_command_count",
                       static_cast<std::int64_t>(report->commands.size() + legacy_output.promoted_mutations.size() +
                                                 (legacy_output.reference_publication ? 1U : 0U)));
        if (!report->commands.empty() || !legacy_output.promoted_mutations.empty() ||
            legacy_output.reference_publication.has_value()) {
            report_progress(legacy::AnalysisProgressSnapshot{
                .phase = legacy::AnalysisProgressPhase::finalizing,
                .stage = "publishing_analysis_results",
                .message = "Publishing validated analyzer results to the project",
            });
            const auto publication_started = std::chrono::steady_clock::now();
            constexpr std::size_t maximum_automatic_events_per_commit{128U};
            std::vector<core::events::EventDraft> mutation_batch;
            mutation_batch.reserve(maximum_automatic_events_per_commit);
            std::size_t published_mutation_count{};
            std::size_t publication_batch_count{};
            const auto commit_mutation_batch = [&]() -> core::Result<void> {
                if (mutation_batch.empty())
                    return {};
                // Automatic upserts are independently replayable facts; bounded batches cap SQLite and envelope
                // staging memory while the run-complete event remains behind every successful batch.
                const auto committed = commit(mutation_batch, state.revision);
                if (!committed)
                    return std::unexpected(committed.error());
                published_mutation_count += mutation_batch.size();
                ++publication_batch_count;
                mutation_batch.clear();
                return {};
            };
            const auto append_mutation = [&](core::events::EventDraft event) -> core::Result<void> {
                mutation_batch.push_back(std::move(event));
                if (mutation_batch.size() == maximum_automatic_events_per_commit)
                    return commit_mutation_batch();
                return {};
            };
            core::Result<void> publication_result;
            for (auto& command : report->commands) {
                // Move serialized payloads into the bounded commit buffer so the full result does not retain a second copy.
                auto appended = append_mutation(core::events::EventDraft{
                    config.id, command.aggregate_kind, command.aggregate_id, command.event_type, 1, correlation,
                    std::nullopt, command.source_service,
                    "mutation-" + command.aggregate_kind + "-" + command.aggregate_id + "-" + command.event_type,
                    std::move(command.payload)});
                if (!appended) {
                    publication_result = std::unexpected(appended.error());
                    break;
                }
            }
            if (publication_result)
                for (auto& mutation : legacy_output.promoted_mutations) {
                    auto appended = append_mutation(std::move(mutation));
                    if (!appended) {
                        publication_result = std::unexpected(appended.error());
                        break;
                    }
                }
            if (publication_result && legacy_output.reference_publication) {
                const auto& reference_set = *legacy_output.reference_publication;
                constexpr std::size_t part_row_limit = core::events::maximum_analyzer_reference_set_part_rows;
                constexpr std::size_t maximum_reference_parts_per_commit{4U};
                const auto reference_count = reference_set.references.size();
                const auto part_count = reference_count == 0U ? 0U : 1U + (reference_count - 1U) / part_row_limit;
                if (part_count > core::events::maximum_analyzer_reference_set_parts) {
                    publication_result = std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "The complete analyzer reference set exceeds the bounded manifest part count"));
                } else {
                    std::vector<std::string> part_digests;
                    part_digests.reserve(part_count);
                    for (std::size_t part_index = 0; part_index < part_count; ++part_index) {
                        auto part = LegacyAnalysisAdapter::make_reference_set_part(
                            reference_set, part_index, part_count, correlation);
                        if (!part) {
                            publication_result = std::unexpected(part.error());
                            break;
                        }
                        part_digests.push_back(core::sha256_digest_hex(part->payload));
                        auto appended = append_mutation(std::move(*part));
                        if (!appended) {
                            publication_result = std::unexpected(appended.error());
                            break;
                        }
                        // A small part batch bounds retained serialized payloads even when each row carries long names.
                        if ((part_index + 1U) % maximum_reference_parts_per_commit == 0U ||
                            part_index + 1U == part_count) {
                            publication_result = commit_mutation_batch();
                            if (!publication_result)
                                break;
                        }
                    }
                    if (publication_result) {
                        auto manifest = LegacyAnalysisAdapter::make_reference_set_manifest(
                            reference_set, part_digests, correlation);
                        if (!manifest)
                            publication_result = std::unexpected(manifest.error());
                        else
                            publication_result = append_mutation(std::move(*manifest));
                    }
                }
            }
            if (publication_result)
                publication_result = commit_mutation_batch();
            span.attribute("recode.analysis.reference_set.part_count",
                           static_cast<std::int64_t>(legacy_output.reference_publication
                                                         ? (legacy_output.reference_publication->references.empty()
                                                                ? 0U
                                                                : 1U + (legacy_output.reference_publication->references.size() - 1U) /
                                                                           core::events::maximum_analyzer_reference_set_part_rows)
                                                         : 0U));
            span.attribute("recode.analysis.publication_mutation_count",
                           static_cast<std::int64_t>(published_mutation_count));
            span.attribute("recode.analysis.publication_batch_count",
                           static_cast<std::int64_t>(publication_batch_count));
            if (!publication_result) {
                span.attribute("recode.analysis.publication_duration_ms",
                               std::chrono::duration<double, std::milli>(
                                   std::chrono::steady_clock::now() - publication_started)
                                   .count());
                state.status = ProjectStatus::failed;
                span.fail("Analysis result commit failed");
                log_failure("combined_result_publication", publication_result.error());
                return std::unexpected(publication_result.error());
            }
            const auto publication_duration_ms = std::chrono::duration<double, std::milli>(
                                                     std::chrono::steady_clock::now() - publication_started)
                                                     .count();
            span.attribute("recode.analysis.publication_duration_ms", publication_duration_ms);
            telemetry::log(
                telemetry::Severity::info, "analysis", "Analysis result publication completed",
                std::array{telemetry::Field{"recode.program.id", config.id.value()},
                           telemetry::Field{"recode.analysis.run_id", run_id.value()},
                           telemetry::Field{"recode.analysis.publication_duration_ms", publication_duration_ms},
                           telemetry::Field{"recode.analysis.publication_mutation_count",
                                            static_cast<std::int64_t>(published_mutation_count)},
                           telemetry::Field{"recode.analysis.publication_batch_count",
                                            static_cast<std::int64_t>(publication_batch_count)}});
        } else {
            telemetry::log(telemetry::Severity::debug, "analysis", "Analysis produced no publishable proposals",
                           std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                      telemetry::Field{"recode.analysis.run_id", run_id.value()},
                                      telemetry::Field{"recode.analysis.executed_analyzer_count",
                                                       static_cast<std::int64_t>(report->executed_analyzers.size())}});
        }
        report_progress(legacy::AnalysisProgressSnapshot{
            .phase = legacy::AnalysisProgressPhase::finalizing,
            .stage = "committing_analysis_completion",
            .message = "Saving the completed analysis revision",
        });
        const auto finished = core::events::analysis_run_state_changed(config.id, run_id, "completed", correlation);
        const auto completion_commit_started = std::chrono::steady_clock::now();
        if (const auto committed = commit(std::span{&finished, 1}, state.revision); !committed) {
            span.attribute("recode.analysis.completion_commit_duration_ms",
                           std::chrono::duration<double, std::milli>(
                               std::chrono::steady_clock::now() - completion_commit_started)
                               .count());
            span.fail("Analysis completion could not be committed");
            log_failure("run_completion_commit", committed.error());
            return std::unexpected(committed.error());
        }
        terminal_guard.mark_terminal_committed();
        span.attribute("recode.analysis.completion_commit_duration_ms",
                       std::chrono::duration<double, std::milli>(
                           std::chrono::steady_clock::now() - completion_commit_started)
                           .count());
        state.status = ProjectStatus::ready;
        span.attribute("recode.analysis.analyzer_count", static_cast<std::int64_t>(report->executed_analyzers.size()));
        span.attribute("recode.analysis.diagnostic_count", static_cast<std::int64_t>(report->diagnostics.size()));
        span.attribute("recode.analysis.legacy_analyzer_count",
                       static_cast<std::int64_t>(legacy_output.unique_analyzer_count));
        span.result("ok");
        telemetry::log(
            telemetry::Severity::info, "analysis", "Project analysis completed",
            std::array{
                telemetry::Field{"recode.program.id", config.id.value()},
                telemetry::Field{"recode.analysis.analyzer_count",
                                 static_cast<std::int64_t>(report->executed_analyzers.size())},
                telemetry::Field{"recode.analysis.diagnostic_count",
                                 static_cast<std::int64_t>(report->diagnostics.size())},
                telemetry::Field{"recode.analysis.legacy_analyzer_count",
                                 static_cast<std::int64_t>(legacy_output.unique_analyzer_count)},
                telemetry::Field{"recode.analysis.command_count", static_cast<std::int64_t>(report->commands.size())},
                telemetry::Field{"recode.project.read_revision",
                                 static_cast<std::int64_t>(report->read_revision.value)},
                telemetry::Field{"recode.project.committed_revision", static_cast<std::int64_t>(state.revision.value)},
                telemetry::Field{"recode.analysis.run_id", run_id.value()},
                telemetry::Field{"recode.correlation.id", correlation.value()}});
        return AnalysisSummary{run_id, report->read_revision, state.revision, report->executed_analyzers,
                               report->diagnostics};
    }
};

} // namespace recode::runtime::project::analysis
