// Module purpose: This module runs triggered analyzers against revision-stamped snapshots and returns mutation
// proposals, leaving durable project commits to the serialized project commit lane.
export module recode.runtime.analysis.scheduler;

import std;
import recode.core;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.coalescer;
import recode.runtime.workers.pool;
import recode.runtime.telemetry;

export namespace recode::runtime::analysis {

namespace core = recode::core;
namespace workers = recode::runtime::workers;

/// Reports one deterministic scheduler run and all analyzer outcomes.
struct SchedulerReport {
    /// Project revision captured for consistent read-only work.
    core::Revision read_revision;
    /// Analyzer identifiers that completed during this run.
    std::vector<std::string> executed_analyzers;
    /// Typed mutation proposals produced by the analysis run.
    std::vector<core::contracts::MutationCommand> commands;
    /// Warnings and errors produced by this operation.
    std::vector<core::Diagnostic> diagnostics;
    /// Project entities changed by the proposed mutations.
    std::vector<core::EntityId> affected_entities;
};

/// Schedules read-only analyzer work and serializes mutation proposals for a project commit lane.
class AnalysisScheduler final {
public:
    /// Constructs a scheduler over a registry and shared worker pool.
    /// @param registry Analyzer registry that supplies the ordered analysis services.
    /// @param workers Shared worker pool used to schedule asynchronous work.
    AnalysisScheduler(std::shared_ptr<AnalyzerRegistry> registry, std::shared_ptr<workers::WorkerPool> workers)
        : registry_(std::move(registry)), workers_(std::move(workers)) {}

    /// Runs triggered analyzers in prerequisite/priority order with immutable inputs.
    /// @param snapshot Immutable project snapshot at the revision being analyzed.
    /// @param events Committed event envelopes considered by this operation.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] core::Result<SchedulerReport> run(const core::contracts::AnalysisSnapshot& snapshot,
                                                    const core::events::EventBatch& events,
                                                    core::contracts::OperationContext context) {
        telemetry::Span span{"analysis.scheduler", context.operation_id, telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", snapshot.project.value());
        span.attribute("recode.analysis.input_event_count", static_cast<std::int64_t>(events.events.size()));
        auto ordered = registry_->ordered();
        if (!ordered) {
            span.fail("Analyzer dependency order could not be resolved");
            return std::unexpected(ordered.error());
        }
        SchedulerReport report{snapshot.revision};
        for (const auto& analyzer : *ordered) {
            const auto descriptor = analyzer->descriptor();
            if (!triggered(descriptor, events))
                continue;
            telemetry::Span analyzer_span{"analysis.analyzer", context.operation_id, telemetry::SpanKind::internal,
                                          "analyzer"};
            analyzer_span.attribute("recode.analysis.analyzer_id", descriptor.stable_id);
            analyzer_span.attribute("recode.analysis.input_event_count",
                                    static_cast<std::int64_t>(events.events.size()));
            auto task = analyzer->analyze(snapshot, events, context);
            auto result = task.get();
            if (!result) {
                analyzer_span.fail("Analyzer returned an error");
                span.fail("Scheduled analyzer returned an error");
                return std::unexpected(result.error());
            }
            analyzer_span.attribute("recode.analysis.command_count",
                                    static_cast<std::int64_t>(result->commands.size()));
            analyzer_span.attribute("recode.analysis.diagnostic_count",
                                    static_cast<std::int64_t>(result->diagnostics.size()));
            analyzer_span.result("ok");
            report.executed_analyzers.push_back(descriptor.stable_id);
            report.commands.insert(report.commands.end(), result->commands.begin(), result->commands.end());
            report.diagnostics.insert(report.diagnostics.end(), result->diagnostics.begin(), result->diagnostics.end());
            report.affected_entities.insert(report.affected_entities.end(), result->affected_entities.begin(),
                                            result->affected_entities.end());
        }
        span.attribute("recode.analysis.analyzer_count", static_cast<std::int64_t>(report.executed_analyzers.size()));
        span.attribute("recode.analysis.command_count", static_cast<std::int64_t>(report.commands.size()));
        span.attribute("recode.analysis.diagnostic_count", static_cast<std::int64_t>(report.diagnostics.size()));
        span.result("ok");
        return report;
    }

private:
    /// Tests event-trigger intersection, with project analyzers running on an empty initial batch.
    /// @param descriptor Analyzer descriptor used to decide whether its implementation is triggered.
    /// @param events Committed event envelopes considered by this operation.
    [[nodiscard]] static bool triggered(const core::contracts::AnalyzerDescriptor& descriptor,
                                        const core::events::EventBatch& events) {
        if (descriptor.scope == core::contracts::AnalysisScope::project && events.events.empty())
            return true;
        return std::ranges::any_of(events.events,
                                   [&](const auto& event) { return descriptor.triggers.contains(event.event_type); });
    }

    /// Registry that owns registered analyzer or provider entries.
    std::shared_ptr<AnalyzerRegistry> registry_;
    /// Worker pool used to execute scheduled analyzers.
    std::shared_ptr<workers::WorkerPool> workers_;
};

} // namespace recode::runtime::analysis
