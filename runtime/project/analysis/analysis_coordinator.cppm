// Module purpose: This module coordinates native and legacy analysis, provider repair, and optional fact promotion
// while the project session retains commit serialization. It reads the resource's body-authority state so analyzer body
// proposals remain hypothesis-owned after cutover even while other legacy metadata continues through compatibility
// events.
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
    /// @param publish Session callback that atomically commits ordinary results with typed hypothesis publications.
    /// @return Completed run/revision information or the first lifecycle, scheduler, adapter, or commit diagnostic.
    template <typename Commit, typename Publish>
    [[nodiscard]] static core::Result<AnalysisSummary>
    run(const ProjectConfig& config, ProjectState& state, std::uint64_t& next_operation,
        event_store::AppendOnlyLog& log, recode::runtime::analysis::AnalysisScheduler& scheduler,
        const std::shared_ptr<const core::ArchitectureDescription>& architecture,
        const std::shared_ptr<projections::SoftwareModelProjection>& projection,
        const std::shared_ptr<pe_service::PeImage>& image,
        const std::shared_ptr<sleigh_service::SleighService>& decoder,
        std::optional<legacy::AnalysisOptions> selected_options, const core::OperationId& operation_id,
        telemetry::Span& span, Commit&& commit, Publish&& publish) {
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
        // One query object supplies every projected input and the matching hypothesis epoch for this run.
        const auto pinned_query = projection->pinned_snapshot();
        const auto pinned_revision = pinned_query->current_revision();
        if (pinned_revision != state.revision) {
            // A mismatched source means lifecycle state and projected inputs cannot be treated as one snapshot.
            span.attribute("recode.analysis.snapshot_status", "revision_mismatch");
            span.fail("Project query snapshot does not match the analysis revision");
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::projection_failure,
                                  "Project query snapshot revision does not match the current project revision"));
        }
        snapshot.revision = pinned_revision;
        snapshot.scope = core::contracts::AnalysisScope::project;
        snapshot.resources = core::ResourceSetIdentity{
            config.primary_artifact.sha256,
            {core::ResourceIdentity{"primary", config.primary_artifact.id.value(), config.primary_artifact.sha256, 0,
                                    "PE", "", true, config.primary_artifact.locator}}};
        snapshot.architecture = architecture;
        snapshot.query = pinned_query;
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
        if (!report->output_read_sets.empty()) {
            // Re-capture model rows and hypothesis state together; the session lock keeps the commit lane serialized
            // until every external provider also has snapshot and currentness semantics.
            const auto current_project_query = projection->pinned_snapshot();
            if (!current_project_query || current_project_query->current_revision() != snapshot.revision) {
                span.attribute("recode.analysis.read_set_status", "project_revision_changed");
                span.fail("Project revision changed before analyzer output validation");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict, "Project state changed before analyzer output could be published",
                    "Rerun analysis against a current pinned project snapshot."));
            }
            for (const auto& declaration : report->output_read_sets) {
                if (const auto current = recode::runtime::analysis::validate_analyzer_read_set_currentness(
                        declaration.read_set, *current_project_query);
                    !current) {
                    span.attribute("recode.analysis.read_set_status", "rejected");
                    span.fail("Analyzer output read set was not current at publication");
                    return std::unexpected(current.error());
                }
            }
            span.attribute("recode.analysis.read_set_status", "current");
        }
        const auto artifact_key = config.primary_artifact.sha256.empty()
                                      ? config.id.value() + ":" + config.primary_artifact.id.value()
                                      : config.primary_artifact.sha256;
        const bool hypothesis_body_authority =
            pinned_query->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body) ==
            core::contracts::SemanticAuthority::hypothesis;
        span.attribute("recode.semantic.function_body_authority", hypothesis_body_authority ? "hypothesis" : "legacy");
        const auto hypothesis_view = pinned_query->hypothesis_query();
        auto legacy_analysis = LegacyAnalysisAdapter::run(config, std::move(selected_options), correlation, span,
                                                          *hypothesis_view, hypothesis_body_authority);
        if (!legacy_analysis)
            return std::unexpected(legacy_analysis.error());
        auto legacy_output = std::move(*legacy_analysis);
        report->executed_analyzers.insert(report->executed_analyzers.end(), legacy_output.executed_analyzers.begin(),
                                          legacy_output.executed_analyzers.end());
        std::ranges::sort(report->executed_analyzers);
        report->executed_analyzers.erase(std::ranges::unique(report->executed_analyzers).begin(),
                                         report->executed_analyzers.end());
        std::vector<core::events::HypothesisEvent> hypothesis_events;
        hypothesis_events.reserve(report->hypothesis_events.size() + legacy_output.hypothesis_events.size());
        hypothesis_events.insert(hypothesis_events.end(), report->hypothesis_events.begin(),
                                 report->hypothesis_events.end());
        hypothesis_events.insert(hypothesis_events.end(), legacy_output.hypothesis_events.begin(),
                                 legacy_output.hypothesis_events.end());
        if (!report->commands.empty() || !legacy_output.promoted_mutations.empty() || !hypothesis_events.empty()) {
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
            // Ordinary compatibility facts and the completed set share one append boundary, so recovery cannot expose
            // the new legacy view while leaving its old producer output active.
            if (const auto committed = publish(mutations, hypothesis_events, state.revision, correlation); !committed) {
                state.status = ProjectStatus::failed;
                span.fail("Analysis result commit failed");
                return std::unexpected(committed.error());
            }
            span.attribute("recode.analysis.hypothesis_event_count",
                           static_cast<std::int64_t>(hypothesis_events.size()));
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
