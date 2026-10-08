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

/// Retains one analyzer's input dependencies alongside the report that carries its output proposals.
struct AnalyzerReadSetDeclaration {
    /// Stable scheduler identity of the analyzer that observed this dependency set.
    std::string analyzer_id;
    /// Exact hypothesis identities and partition tokens read while computing that analyzer's output.
    core::contracts::AnalyzerReadSet read_set;
};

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
    /// Typed hypothesis proposals collected only when every triggered analyzer succeeds at the pinned revision.
    std::vector<core::events::HypothesisEvent> hypothesis_events;
    /// Read sets for analyzers that proposed output and therefore require pre-publication currentness validation.
    std::vector<AnalyzerReadSetDeclaration> output_read_sets;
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
        span.attribute("recode.analysis.read_revision", static_cast<std::int64_t>(snapshot.revision.value));
        span.attribute("recode.analysis.input_event_count", static_cast<std::int64_t>(events.events.size()));
        auto ordered = registry_->ordered();
        if (!ordered) {
            span.fail("Analyzer dependency order could not be resolved");
            telemetry::log(
                telemetry::Severity::error, "analysis", "Hypothesis analysis could not order analyzers",
                std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                           telemetry::Field{"recode.analysis.read_revision",
                                            static_cast<std::int64_t>(snapshot.revision.value)},
                           telemetry::Field{"recode.error.code", static_cast<std::int64_t>(ordered.error().code)},
                           telemetry::Field{"recode.error.message", ordered.error().message.substr(0U, 512U)},
                           telemetry::Field{"recode.error.remediation", ordered.error().remediation.substr(0U, 512U)}});
            return std::unexpected(ordered.error());
        }
        span.attribute("recode.analysis.registered_analyzer_count", static_cast<std::int64_t>(ordered->size()));
        std::string analyzer_set_material{"native-analyzer-set.v1\n"};
        /// Length-frames ordered analyzer identities and declared versions so names cannot collide by concatenation.
        const auto append_identity = [&analyzer_set_material](std::string_view value) {
            analyzer_set_material += std::to_string(value.size()) + ":" + std::string{value} + "\n";
        };
        for (const auto& registration : *ordered) {
            append_identity(registration.descriptor.stable_id);
            append_identity(registration.descriptor.producer_namespace);
            append_identity(registration.descriptor.producer_version);
        }
        span.attribute("recode.analysis.analyzer_set_version_digest",
                       "native-analyzer-set-sha256-v1:" + core::hypothesis_digest_hex(analyzer_set_material));
        telemetry::log(
            telemetry::Severity::info, "analysis", "Dependency-aware analysis started",
            std::array{
                telemetry::Field{"recode.program.id", snapshot.project.value()},
                telemetry::Field{"recode.analysis.read_revision", static_cast<std::int64_t>(snapshot.revision.value)},
                telemetry::Field{"recode.analysis.input_event_count", static_cast<std::int64_t>(events.events.size())},
                telemetry::Field{"recode.analysis.registered_analyzer_count",
                                 static_cast<std::int64_t>(ordered->size())}});
        if (context.cancellation.stop_requested()) {
            span.result("cancelled");
            telemetry::log(telemetry::Severity::info, "analysis", "Analysis was cancelled before analyzer dispatch",
                           std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                                      telemetry::Field{"recode.analysis.read_revision",
                                                       static_cast<std::int64_t>(snapshot.revision.value)}});
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Analysis was cancelled before scheduler execution"));
        }
        SchedulerReport report{snapshot.revision};
        std::size_t triggered_analyzer_count{};
        std::size_t skipped_analyzer_count{};
        std::size_t complete_analyzer_count{};
        std::size_t partial_analyzer_count{};
        std::size_t budget_incomplete_analyzer_count{};
        std::size_t discarded_output_count{};
        for (const auto& registration : *ordered) {
            // A cancelled parent run must stop before starting later analyzers, since their output could otherwise
            // appear complete even though the owning operation has already been abandoned.
            if (context.cancellation.stop_requested()) {
                span.result("cancelled");
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "Analysis was cancelled before all analyzers completed"));
            }
            const auto& analyzer = registration.implementation;
            const auto& descriptor = registration.descriptor;
            if (!triggered(descriptor, events)) {
                ++skipped_analyzer_count;
                if (telemetry::enabled(telemetry::Severity::trace, "hypothesis"))
                    telemetry::log(telemetry::Severity::trace, "hypothesis", "Analyzer skipped by event triggers",
                                   std::array{telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                                              telemetry::Field{"recode.analysis.read_revision",
                                                               static_cast<std::int64_t>(snapshot.revision.value)},
                                              telemetry::Field{"recode.analysis.input_event_count",
                                                               static_cast<std::int64_t>(events.events.size())},
                                              telemetry::Field{"recode.analysis.skip_reason",
                                                               std::string{"no_matching_trigger"}}});
                continue;
            }
            ++triggered_analyzer_count;
            telemetry::Span analyzer_span{"analysis.analyzer", context.operation_id, telemetry::SpanKind::internal,
                                          "analyzer"};
            analyzer_span.attribute("recode.analysis.analyzer_id", descriptor.stable_id);
            analyzer_span.attribute("recode.analysis.read_revision",
                                    static_cast<std::int64_t>(snapshot.revision.value));
            analyzer_span.attribute("recode.analysis.input_event_count",
                                    static_cast<std::int64_t>(events.events.size()));
            telemetry::log(
                telemetry::Severity::debug, "hypothesis", "Triggered analyzer execution started",
                std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                           telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                           telemetry::Field{"recode.analysis.read_revision",
                                            static_cast<std::int64_t>(snapshot.revision.value)},
                           telemetry::Field{"recode.analysis.input_event_count",
                                            static_cast<std::int64_t>(events.events.size())},
                           telemetry::Field{"recode.analysis.producer_namespace", descriptor.producer_namespace},
                           telemetry::Field{"recode.analysis.producer_version", descriptor.producer_version}});
            core::contracts::Task<core::Result<core::contracts::AnalyzerResult>> task;
            try {
                task = analyzer->analyze(snapshot, events, context);
            } catch (const std::exception& error) {
                // Analyzer entry points are plugin boundaries and must not let implementation exceptions escape.
                analyzer_span.fail("Analyzer threw before returning its task");
                span.fail("Scheduled analyzer threw before returning its task");
                telemetry::log(
                    telemetry::Severity::error, "hypothesis",
                    "Analyzer threw while creating its hypothesis result task",
                    std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                               telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                               telemetry::Field{"recode.analysis.failure_stage", std::string{"task_creation"}},
                               telemetry::Field{"recode.error.type", std::string{"std::exception"}},
                               telemetry::Field{"recode.error.message", std::string{error.what()}.substr(0U, 512U)}});
                return std::unexpected(core::Error::make(core::DiagnosticCode::unknown,
                                                         "Analyzer threw before returning its task",
                                                         "Inspect the analyzer logs, then retry analysis."));
            } catch (...) {
                analyzer_span.fail("Analyzer threw a non-standard exception before returning its task");
                span.fail("Scheduled analyzer threw before returning its task");
                telemetry::log(
                    telemetry::Severity::error, "hypothesis",
                    "Analyzer threw a non-standard exception while creating its result task",
                    std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                               telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                               telemetry::Field{"recode.analysis.failure_stage", std::string{"task_creation"}},
                               telemetry::Field{"recode.error.type", std::string{"non_standard_exception"}}});
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unknown, "Analyzer threw a non-standard exception before returning its task",
                    "Inspect the analyzer logs, then retry analysis."));
            }
            if (!task.valid()) {
                analyzer_span.fail("Analyzer returned an invalid task");
                span.fail("Scheduled analyzer returned an invalid task");
                telemetry::log(
                    telemetry::Severity::error, "hypothesis", "Analyzer returned an invalid result task",
                    std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                               telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                               telemetry::Field{"recode.analysis.failure_stage", std::string{"task_validation"}}});
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::invalid_argument, "Analyzer returned an invalid task"));
            }
            auto result = [&]() -> core::Result<core::contracts::AnalyzerResult> {
                try {
                    return task.get();
                } catch (const std::exception& error) {
                    // The worker owns exception details; the project-facing diagnostic remains bounded and stable.
                    telemetry::log(
                        telemetry::Severity::error, "hypothesis",
                        "Analyzer task raised an exception while producing hypotheses",
                        std::array{
                            telemetry::Field{"recode.program.id", snapshot.project.value()},
                            telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                            telemetry::Field{"recode.analysis.failure_stage", std::string{"task_execution"}},
                            telemetry::Field{"recode.error.type", std::string{"std::exception"}},
                            telemetry::Field{"recode.error.message", std::string{error.what()}.substr(0U, 512U)}});
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::unknown, "Analyzer task raised an exception",
                                          "Inspect the analyzer and worker logs, then retry analysis."));
                } catch (...) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unknown, "Analyzer task raised a non-standard exception",
                        "Inspect the analyzer and worker logs, then retry analysis."));
                }
            }();
            const auto task_control = task.control();
            // A successful task value is still unusable if either its parent run or task was cancelled while it ran.
            if (context.cancellation.stop_requested() ||
                (task_control && task_control->status() == core::contracts::OperationStatus::cancelled)) {
                analyzer_span.result("cancelled");
                span.result("cancelled");
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "Analysis was cancelled before the result batch completed"));
            }
            if (!result) {
                analyzer_span.fail("Analyzer returned an error");
                span.fail("Scheduled analyzer returned an error");
                telemetry::log(
                    telemetry::Severity::error, "hypothesis", "Analyzer failed to produce hypotheses",
                    std::array{
                        telemetry::Field{"recode.program.id", snapshot.project.value()},
                        telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                        telemetry::Field{"recode.analysis.read_revision",
                                         static_cast<std::int64_t>(snapshot.revision.value)},
                        telemetry::Field{"recode.error.code", static_cast<std::int64_t>(result.error().code)},
                        telemetry::Field{"recode.error.message", result.error().message.substr(0U, 512U)},
                        telemetry::Field{"recode.error.remediation", result.error().remediation.substr(0U, 512U)}});
                return std::unexpected(result.error());
            }
            // The coordinator can revalidate the batch later, but it cannot repair a proposal made from a different
            // snapshot; fail here so no caller can accidentally mix stale and current analyzer outputs.
            if (result->read_revision != snapshot.revision) {
                analyzer_span.fail("Analyzer returned proposals for a different input revision");
                span.fail("Scheduled analyzer result did not match its pinned input revision");
                telemetry::log(telemetry::Severity::error, "hypothesis",
                               "Analyzer result revision did not match its pinned hypothesis inputs",
                               std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                                          telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                                          telemetry::Field{"recode.analysis.expected_revision",
                                                           static_cast<std::int64_t>(snapshot.revision.value)},
                                          telemetry::Field{"recode.analysis.actual_revision",
                                                           static_cast<std::int64_t>(result->read_revision.value)}});
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict, "Analyzer output was produced from a stale project revision",
                    "Rerun the analyzer against the current revision before publishing its proposals."));
            }
            if (result->completion_status != core::contracts::AnalyzerCompletionStatus::complete) {
                // A partial result cannot express which omitted outputs are truly absent, so discard every proposal
                // from it rather than allowing a completed-set event to retire the last known-good scope.
                const auto completion = result->completion_status == core::contracts::AnalyzerCompletionStatus::partial
                                            ? "partial"
                                            : "budget_incomplete";
                if (result->completion_status == core::contracts::AnalyzerCompletionStatus::partial)
                    ++partial_analyzer_count;
                else
                    ++budget_incomplete_analyzer_count;
                ++discarded_output_count;
                analyzer_span.attribute("recode.analysis.completion_status", completion);
                analyzer_span.attribute("recode.analysis.output_discarded", true);
                report.executed_analyzers.push_back(descriptor.stable_id);
                report.diagnostics.insert(report.diagnostics.end(), result->diagnostics.begin(),
                                          result->diagnostics.end());
                report.diagnostics.push_back(core::Diagnostic{
                    core::Severity::warning,
                    core::DiagnosticCode::resource_unavailable,
                    "Analyzer output was discarded because the declared scope was not completely analyzed",
                    {},
                    "Retry with a sufficient analysis budget; incomplete runs cannot replace completed producer "
                    "outputs."});
                analyzer_span.result(completion);
                telemetry::log(
                    telemetry::Severity::warning, "hypothesis",
                    "Incomplete analyzer output was discarded; prior producer output remains authoritative",
                    std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                               telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                               telemetry::Field{"recode.analysis.completion_status", std::string{completion}},
                               telemetry::Field{"recode.analysis.command_count",
                                                static_cast<std::int64_t>(result->commands.size())},
                               telemetry::Field{"recode.analysis.hypothesis_event_count",
                                                static_cast<std::int64_t>(result->hypothesis_events.size())},
                               telemetry::Field{"recode.analysis.diagnostic_count",
                                                static_cast<std::int64_t>(result->diagnostics.size())}});
                continue;
            }
            if (const auto valid = validate_read_set_and_publication_sets(descriptor, *result); !valid) {
                analyzer_span.attribute("recode.analysis.input_validation", "rejected");
                analyzer_span.fail("Analyzer read set or publication metadata failed validation");
                span.fail("Scheduled analyzer input or publication metadata failed validation");
                telemetry::log(
                    telemetry::Severity::error, "hypothesis",
                    "Analyzer publication metadata failed its read-set contract",
                    std::array{
                        telemetry::Field{"recode.program.id", snapshot.project.value()},
                        telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                        telemetry::Field{"recode.error.code", static_cast<std::int64_t>(valid.error().code)},
                        telemetry::Field{"recode.error.message", valid.error().message.substr(0U, 512U)},
                        telemetry::Field{"recode.error.remediation", valid.error().remediation.substr(0U, 512U)}});
                return std::unexpected(valid.error());
            }
            analyzer_span.attribute("recode.analysis.command_count",
                                    static_cast<std::int64_t>(result->commands.size()));
            analyzer_span.attribute("recode.analysis.diagnostic_count",
                                    static_cast<std::int64_t>(result->diagnostics.size()));
            analyzer_span.attribute("recode.analysis.hypothesis_event_count",
                                    static_cast<std::int64_t>(result->hypothesis_events.size()));
            analyzer_span.attribute("recode.analysis.read_item_count",
                                    static_cast<std::int64_t>(result->input_read_set.partitions.size() +
                                                              result->input_read_set.hypotheses.size()));
            analyzer_span.result("ok");
            ++complete_analyzer_count;
            telemetry::log(
                telemetry::Severity::debug, "hypothesis", "Analyzer produced a complete result",
                std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                           telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                           telemetry::Field{"recode.analysis.command_count",
                                            static_cast<std::int64_t>(result->commands.size())},
                           telemetry::Field{"recode.analysis.affected_entity_count",
                                            static_cast<std::int64_t>(result->affected_entities.size())},
                           telemetry::Field{"recode.analysis.hypothesis_event_count",
                                            static_cast<std::int64_t>(result->hypothesis_events.size())},
                           telemetry::Field{"recode.analysis.diagnostic_count",
                                            static_cast<std::int64_t>(result->diagnostics.size())},
                           telemetry::Field{"recode.analysis.read_partition_count",
                                            static_cast<std::int64_t>(result->input_read_set.partitions.size())},
                           telemetry::Field{"recode.analysis.read_hypothesis_count",
                                            static_cast<std::int64_t>(result->input_read_set.hypotheses.size())}});
            report.executed_analyzers.push_back(descriptor.stable_id);
            report.commands.insert(report.commands.end(), result->commands.begin(), result->commands.end());
            report.diagnostics.insert(report.diagnostics.end(), result->diagnostics.begin(), result->diagnostics.end());
            report.affected_entities.insert(report.affected_entities.end(), result->affected_entities.begin(),
                                            result->affected_entities.end());
            report.hypothesis_events.insert(report.hypothesis_events.end(), result->hypothesis_events.begin(),
                                            result->hypothesis_events.end());
            if (!result->commands.empty() || !result->affected_entities.empty() || !result->hypothesis_events.empty())
                report.output_read_sets.push_back(
                    AnalyzerReadSetDeclaration{descriptor.stable_id, result->input_read_set});
        }
        span.attribute("recode.analysis.analyzer_count", static_cast<std::int64_t>(report.executed_analyzers.size()));
        span.attribute("recode.analysis.registered_analyzer_count", static_cast<std::int64_t>(ordered->size()));
        span.attribute("recode.analysis.triggered_analyzer_count",
                       static_cast<std::int64_t>(triggered_analyzer_count));
        span.attribute("recode.analysis.skipped_analyzer_count", static_cast<std::int64_t>(skipped_analyzer_count));
        span.attribute("recode.analysis.complete_analyzer_count",
                       static_cast<std::int64_t>(complete_analyzer_count));
        span.attribute("recode.analysis.partial_analyzer_count", static_cast<std::int64_t>(partial_analyzer_count));
        span.attribute("recode.analysis.budget_incomplete_analyzer_count",
                       static_cast<std::int64_t>(budget_incomplete_analyzer_count));
        span.attribute("recode.analysis.discarded_output_count", static_cast<std::int64_t>(discarded_output_count));
        const bool has_incomplete_output = discarded_output_count != 0U;
        span.attribute("recode.analysis.quality", has_incomplete_output ? "incomplete_output_discarded" : "complete");
        span.attribute("recode.analysis.command_count", static_cast<std::int64_t>(report.commands.size()));
        span.attribute("recode.analysis.diagnostic_count", static_cast<std::int64_t>(report.diagnostics.size()));
        span.attribute("recode.analysis.hypothesis_event_count",
                       static_cast<std::int64_t>(report.hypothesis_events.size()));
        span.result("ok");
        telemetry::log(
            telemetry::Severity::info, "analysis", "Dependency-aware analysis completed",
            std::array{
                telemetry::Field{"recode.program.id", snapshot.project.value()},
                telemetry::Field{"recode.analysis.read_revision", static_cast<std::int64_t>(snapshot.revision.value)},
                telemetry::Field{"recode.analysis.executed_analyzer_count",
                                 static_cast<std::int64_t>(report.executed_analyzers.size())},
                telemetry::Field{"recode.analysis.registered_analyzer_count", static_cast<std::int64_t>(ordered->size())},
                telemetry::Field{"recode.analysis.triggered_analyzer_count",
                                 static_cast<std::int64_t>(triggered_analyzer_count)},
                telemetry::Field{"recode.analysis.skipped_analyzer_count",
                                 static_cast<std::int64_t>(skipped_analyzer_count)},
                telemetry::Field{"recode.analysis.complete_analyzer_count",
                                 static_cast<std::int64_t>(complete_analyzer_count)},
                telemetry::Field{"recode.analysis.partial_analyzer_count",
                                 static_cast<std::int64_t>(partial_analyzer_count)},
                telemetry::Field{"recode.analysis.budget_incomplete_analyzer_count",
                                 static_cast<std::int64_t>(budget_incomplete_analyzer_count)},
                telemetry::Field{"recode.analysis.discarded_output_count",
                                 static_cast<std::int64_t>(discarded_output_count)},
                telemetry::Field{"recode.analysis.quality",
                                 std::string{has_incomplete_output ? "incomplete_output_discarded" : "complete"}},
                telemetry::Field{"recode.analysis.command_count", static_cast<std::int64_t>(report.commands.size())},
                telemetry::Field{"recode.analysis.hypothesis_event_count",
                                 static_cast<std::int64_t>(report.hypothesis_events.size())},
                telemetry::Field{"recode.analysis.diagnostic_count",
                                 static_cast<std::int64_t>(report.diagnostics.size())}});
        return report;
    }

private:
    /// Verifies output proposals have a complete typed read set and completed sets match the registered producer.
    /// @param descriptor Immutable producer identity/version declared at analyzer registration.
    /// @param result Successful analyzer result containing output proposals and typed input partitions.
    /// @return Success when output and read-set metadata are consistent, or a diagnostic before collection.
    [[nodiscard]] static core::Result<void>
    validate_read_set_and_publication_sets(const core::contracts::AnalyzerDescriptor& descriptor,
                                           const core::contracts::AnalyzerResult& result) {
        const bool has_completed_set = std::ranges::any_of(result.hypothesis_events, [](const auto& event) {
            return std::holds_alternative<core::events::HypothesisProducerPublicationSet>(event);
        });
        const bool has_output =
            !result.commands.empty() || !result.affected_entities.empty() || !result.hypothesis_events.empty();
        if (!has_output && result.input_read_set.partitions.empty() && result.input_read_set.hypotheses.empty())
            return {};
        // A completed collection depends on observed records and the complete partition that proved which records
        // were present; exact identities alone cannot detect an omitted or newly added output.
        if (has_completed_set && result.input_read_set.partitions.empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                  "Completed producer output must declare at least one typed partition read"));
        const auto read_set_fingerprint = core::contracts::analyzer_read_set_fingerprint(result.input_read_set);
        if (!read_set_fingerprint)
            return std::unexpected(read_set_fingerprint.error());
        if (!has_output)
            return {};
        for (const auto& event : result.hypothesis_events) {
            const auto* publication = std::get_if<core::events::HypothesisProducerPublicationSet>(&event);
            if (!publication)
                continue;
            if (descriptor.producer_namespace.empty() || descriptor.producer_version.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Analyzer emitted a completed producer set without declaring producer metadata",
                    "Declare a stable producer namespace and semantic version in the analyzer descriptor."));
            if (publication->producer_id != descriptor.producer_namespace ||
                publication->producer_version != descriptor.producer_version)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Analyzer completed producer set does not match its declared producer identity",
                    "Emit output only for the producer namespace and semantic version declared by this analyzer."));
            if (publication->read_set_fingerprint != *read_set_fingerprint)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Analyzer completed producer set does not match the canonical typed input read set",
                    "Build the publication fingerprint from the same complete typed partitions returned in the "
                    "analyzer result."));
        }
        return {};
    }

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
