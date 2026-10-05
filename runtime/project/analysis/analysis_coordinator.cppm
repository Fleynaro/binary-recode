// Module purpose: This module coordinates native and legacy analysis, provider repair, and optional fact promotion
// while the project session retains commit serialization. It reads the resource's body-authority state so analyzer body
// proposals remain hypothesis-owned after cutover even while other legacy metadata continues through compatibility
// events.
export module recode.runtime.project.analysis.coordinator;

import analyzer;
import recode.core;
import recode.runtime.analysis.scheduler;
import recode.runtime.event_store.log;
import recode.runtime.project.analysis.legacy_analysis_adapter;
import recode.runtime.project.config;
import recode.runtime.project.state;
import recode.runtime.projections.software_model;
import recode.runtime.telemetry;
import recode.service.pe_loader;
import recode.service.sleigh;
import std;

export namespace recode::runtime::project::analysis {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace event_store = recode::runtime::event_store;
namespace projections = recode::runtime::projections;
namespace telemetry = recode::runtime::telemetry;
namespace pe_service = recode::services::pe_loader;
namespace sleigh_service = recode::services::sleigh;

/// Coordinates native and compatibility analysis while borrowing the session's lifecycle and commit lane.
/// The caller holds the project mutation lock and owns the log, scheduler, providers, and span for this call.
class AnalysisCoordinator final {
public:
    /// Runs one project analysis, commits its events, and returns the stable run/revision summary.
    /// @param config Immutable project identity and artifact/resource settings for the analysis snapshot.
    /// @param state Mutable project lifecycle state; commits update its revision through the supplied callback.
    /// @param next_operation Monotonic identity sequence used to derive run and correlation IDs.
    /// @param log Authoritative event history read to construct the analyzer input batch.
    /// @param scheduler Native dependency-aware analysis scheduler.
    /// @param architecture Loaded architecture description shared with the native providers.
    /// @param projection Current query projection used by native analyzers.
    /// @param image Loaded PE image used as the native memory provider.
    /// @param decoder Initialized Sleigh decoder used as the native instruction provider.
    /// @param selected_options Optional caller-selected legacy profile; empty selects the established complete profile.
    /// @param operation_id Correlation identity propagated to the native operation context.
    /// @param span Active project analysis span receiving errors, bounded attributes, and result state.
    /// @param commit Session callback that serializes durable event commits and advances project revision.
    /// @return Completed run/revision information or the first lifecycle, scheduler, adapter, or commit diagnostic.
    template <typename Commit>
    [[nodiscard]] static core::Result<AnalysisSummary>
    run(const ProjectConfig& config, ProjectState& state, std::uint64_t& next_operation,
        event_store::AppendOnlyLog& log, recode::runtime::analysis::AnalysisScheduler& scheduler,
        const std::shared_ptr<const core::ArchitectureDescription>& architecture,
        const std::shared_ptr<projections::SoftwareModelProjection>& projection,
        const std::shared_ptr<pe_service::PeImage>& image,
        const std::shared_ptr<sleigh_service::SleighService>& decoder,
        std::optional<legacy::AnalysisOptions> selected_options, const core::OperationId& operation_id,
        telemetry::Span& span, Commit&& commit) {
        if (state.status == ProjectStatus::closed) {
            span.fail("Project is closed");
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        }
        // Reconcile workspace-seeded type events before optimistic analysis markers use the session revision.
        const auto current_revision = log.last_revision(config.id);
        if (!current_revision) {
            span.fail("Project revision could not be read");
            return std::unexpected(current_revision.error());
        }
        if (state.revision.value != current_revision->value)
            state.revision = *current_revision;
        state.status = ProjectStatus::analyzing;
        const auto run_id = core::AnalysisRunId{core::make_identifier("analysis", next_operation++)};
        const auto correlation = core::CorrelationId{core::make_identifier("analysis-correlation", next_operation++)};
        const auto started = core::events::analysis_run_state_changed(config.id, run_id, "started", correlation);
        if (const auto committed = commit(std::span{&started, 1}, state.revision); !committed) {
            span.fail("Analysis start could not be committed");
            return std::unexpected(committed.error());
        }
        auto history = log.read(config.id, core::Revision{1});
        if (!history) {
            span.fail("Project event history could not be read");
            return std::unexpected(history.error());
        }
        core::contracts::AnalysisSnapshot snapshot;
        snapshot.project = config.id;
        snapshot.revision = state.revision;
        snapshot.scope = core::contracts::AnalysisScope::project;
        snapshot.resources = core::ResourceSetIdentity{
            config.primary_artifact.sha256,
            {core::ResourceIdentity{"primary", config.primary_artifact.id.value(), config.primary_artifact.sha256, 0,
                                    "PE", "", true, config.primary_artifact.locator}}};
        snapshot.architecture = architecture;
        snapshot.query = projection;
        snapshot.memory = image;
        snapshot.decoder = decoder;
        auto operation = std::make_shared<core::contracts::OperationControl>();
        auto report = scheduler.run(snapshot, core::events::EventBatch{history->events},
                                    core::contracts::OperationContext{
                                        config.id, state.revision, operation->cancellation(), operation, operation_id});
        if (!report) {
            span.fail("Dependency-aware analysis scheduler failed");
            return std::unexpected(report.error());
        }
        const auto artifact_key = config.primary_artifact.sha256.empty()
                                      ? config.id.value() + ":" + config.primary_artifact.id.value()
                                      : config.primary_artifact.sha256;
        const bool hypothesis_body_authority =
            projection->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body) ==
            core::contracts::SemanticAuthority::hypothesis;
        span.attribute("recode.semantic.function_body_authority", hypothesis_body_authority ? "hypothesis" : "legacy");
        auto legacy_analysis = LegacyAnalysisAdapter::run(config, std::move(selected_options), correlation, span,
                                                          hypothesis_body_authority);
        if (!legacy_analysis)
            return std::unexpected(legacy_analysis.error());
        auto legacy_output = std::move(*legacy_analysis);
        report->executed_analyzers.insert(report->executed_analyzers.end(), legacy_output.executed_analyzers.begin(),
                                          legacy_output.executed_analyzers.end());
        std::ranges::sort(report->executed_analyzers);
        report->executed_analyzers.erase(std::ranges::unique(report->executed_analyzers).begin(),
                                         report->executed_analyzers.end());
        if (!report->commands.empty() || !legacy_output.promoted_mutations.empty()) {
            std::vector<core::events::EventDraft> mutations;
            mutations.reserve(report->commands.size() + legacy_output.promoted_mutations.size());
            for (const auto& command : report->commands)
                mutations.push_back(core::events::EventDraft{
                    config.id, command.aggregate_kind, command.aggregate_id, command.event_type, 1, correlation,
                    std::nullopt, command.source_service,
                    "mutation-" + command.aggregate_kind + "-" + command.aggregate_id + "-" + command.event_type,
                    command.payload});
            mutations.insert(mutations.end(), std::make_move_iterator(legacy_output.promoted_mutations.begin()),
                             std::make_move_iterator(legacy_output.promoted_mutations.end()));
            if (const auto committed = commit(mutations, state.revision); !committed) {
                state.status = ProjectStatus::failed;
                span.fail("Analysis result commit failed");
                return std::unexpected(committed.error());
            }
        }
        const auto finished = core::events::analysis_run_state_changed(config.id, run_id, "completed", correlation);
        if (const auto committed = commit(std::span{&finished, 1}, state.revision); !committed) {
            span.fail("Analysis completion could not be committed");
            return std::unexpected(committed.error());
        }
        state.status = ProjectStatus::ready;
        span.attribute("recode.analysis.analyzer_count", static_cast<std::int64_t>(report->executed_analyzers.size()));
        span.attribute("recode.analysis.diagnostic_count", static_cast<std::int64_t>(report->diagnostics.size()));
        span.attribute("recode.analysis.legacy_analyzer_count",
                       static_cast<std::int64_t>(legacy_output.unique_analyzer_count));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "analysis", "Project analysis completed",
                       std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                  telemetry::Field{"recode.analysis.analyzer_count",
                                                   static_cast<std::int64_t>(report->executed_analyzers.size())},
                                  telemetry::Field{"recode.analysis.diagnostic_count",
                                                   static_cast<std::int64_t>(report->diagnostics.size())},
                                  telemetry::Field{"recode.analysis.legacy_analyzer_count",
                                                   static_cast<std::int64_t>(legacy_output.unique_analyzer_count)}});
        return AnalysisSummary{run_id, report->read_revision, state.revision, report->executed_analyzers,
                               report->diagnostics};
    }
};

} // namespace recode::runtime::project::analysis
