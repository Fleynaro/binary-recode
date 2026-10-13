// Module purpose: This module runs triggered analyzers against revision-stamped snapshots and returns mutation
// proposals, leaving durable project commits to the serialized project commit lane.
export module recode.runtime.analysis.scheduler;

import std;

import recode.core;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.coalescer;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.workers.pool;
import recode.observability.telemetry;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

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
    /// Number of analyzers whose exact completed read-only work was reused from the bounded in-memory cache.
    std::size_t reused_work_count{};
    /// Number of analyzers joined to an identical safe read-only execution already in flight.
    std::size_t coalesced_work_count{};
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
        std::size_t reused_work_count{};
        std::size_t coalesced_work_count{};
        // Sharing the trigger batch pins event ownership once while preserving the exact causative envelopes.
        const auto owned_events = std::make_shared<const core::events::EventBatch>(events);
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
            auto input = materialize_input(descriptor, snapshot, owned_events);
            if (!input) {
                analyzer_span.fail("Analyzer input partitions could not be materialized");
                span.fail("A triggered analyzer has an invalid or unavailable declared input partition");
                telemetry::log(
                    telemetry::Severity::error, "hypothesis", "Analyzer input materialization failed",
                    std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                               telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                               telemetry::Field{"recode.analysis.failure_stage", std::string{"input_materialization"}},
                               telemetry::Field{"recode.error.code", static_cast<std::int64_t>(input.error().code)},
                               telemetry::Field{"recode.error.message", input.error().message.substr(0U, 512U)},
                               telemetry::Field{"recode.error.remediation",
                                                input.error().remediation.substr(0U, 512U)}});
                return std::unexpected(input.error());
            }
            analyzer_span.attribute("recode.analysis.input_partition_count",
                                    static_cast<std::int64_t>(input->partitions.size()));
            analyzer_span.attribute("recode.analysis.work_key_available", !input->work_key.empty());
            bool work_cache_hit = reusable_read_only_work_cached(descriptor, *input);
            bool work_coalesced{};
            std::optional<ReusableWorkLease> in_flight_lease;
            if (!work_cache_hit && descriptor.reusable_read_only && !input->work_key.empty()) {
                // Only explicitly pure analyzers may ignore trigger payloads and join work by the declared input key.
                while (true) {
                    if (context.cancellation.stop_requested()) {
                        analyzer_span.result("cancelled");
                        span.result("cancelled");
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::cancelled,
                            "Analysis was cancelled before reusable work could be joined or retried"));
                    }
                    auto admission = admit_reusable_work(input->work_key);
                    if (admission.role == ReusableWorkAdmissionRole::completed) {
                        work_cache_hit = true;
                        break;
                    }
                    if (admission.role == ReusableWorkAdmissionRole::leader) {
                        in_flight_lease.emplace(*this, input->work_key, std::move(admission.flight));
                        break;
                    }
                    if (admission.role == ReusableWorkAdmissionRole::capacity_bypass)
                        break;

                    // A follower waits outside the worker pool and can abandon its wait without cancelling the leader.
                    while (admission.flight->completion.wait_for(std::chrono::milliseconds{25}) !=
                           std::future_status::ready) {
                        if (context.cancellation.stop_requested()) {
                            analyzer_span.result("cancelled");
                            span.result("cancelled");
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::cancelled,
                                "Analysis was cancelled while waiting for identical read-only work"));
                        }
                    }
                    bool leader_result_reusable{};
                    try {
                        leader_result_reusable = admission.flight->completion.get();
                    } catch (...) {
                        // A broken completion signal is treated as unsafe work so this caller can execute afresh.
                    }
                    if (leader_result_reusable) {
                        work_coalesced = true;
                        ++coalesced_work_count;
                        break;
                    }
                    // Failed, cancelled, or output-bearing work is not reusable; compete for a fresh leader slot.
                }
            }
            analyzer_span.attribute("recode.analysis.work_cache_hit", work_cache_hit);
            analyzer_span.attribute("recode.analysis.work_coalesced", work_coalesced);
            if (work_cache_hit)
                ++reused_work_count;
            telemetry::log(
                telemetry::Severity::debug, "hypothesis",
                work_cache_hit ? "Completed read-only analyzer work was reused"
                               : work_coalesced ? "Identical in-flight read-only analyzer work was coalesced"
                                                : "Triggered analyzer execution started",
                std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                           telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                           telemetry::Field{"recode.analysis.read_revision",
                                            static_cast<std::int64_t>(snapshot.revision.value)},
                           telemetry::Field{"recode.analysis.input_event_count",
                                            static_cast<std::int64_t>(events.events.size())},
                           telemetry::Field{"recode.analysis.work_cache_hit", work_cache_hit},
                           telemetry::Field{"recode.analysis.work_coalesced", work_coalesced},
                           telemetry::Field{"recode.analysis.producer_namespace", descriptor.producer_namespace},
                           telemetry::Field{"recode.analysis.producer_version", descriptor.producer_version}});
            core::contracts::Task<core::Result<core::contracts::AnalyzerResult>> task;
            if (work_cache_hit || work_coalesced) {
                task = ready_task(core::contracts::AnalyzerResult{snapshot.revision}, context.operation);
            } else {
                try {
                    task = analyzer->analyze(*input, context);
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
                        core::DiagnosticCode::unknown,
                        "Analyzer threw a non-standard exception before returning its result task",
                        "Inspect the analyzer logs, then retry analysis."));
                }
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
            if (const auto bound = bind_declared_input(*input, *result); !bound) {
                analyzer_span.attribute("recode.analysis.input_validation", "rejected");
                analyzer_span.fail("Analyzer result did not preserve its declared input partitions");
                span.fail("Scheduled analyzer output failed its declared-input binding");
                telemetry::log(
                    telemetry::Severity::error, "hypothesis", "Analyzer result conflicts with its declared input",
                    std::array{telemetry::Field{"recode.program.id", snapshot.project.value()},
                               telemetry::Field{"recode.analysis.analyzer_id", descriptor.stable_id},
                               telemetry::Field{"recode.error.code", static_cast<std::int64_t>(bound.error().code)},
                               telemetry::Field{"recode.error.message", bound.error().message.substr(0U, 512U)}});
                return std::unexpected(bound.error());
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
            const bool reusable_result = is_reusable_read_only_result(descriptor, *input, *result);
            if (reusable_result)
                remember_reusable_read_only_work(input->work_key);
            if (in_flight_lease)
                in_flight_lease->complete(reusable_result);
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
        span.attribute("recode.analysis.reused_work_count", static_cast<std::int64_t>(reused_work_count));
        span.attribute("recode.analysis.coalesced_work_count", static_cast<std::int64_t>(coalesced_work_count));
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
                telemetry::Field{"recode.analysis.reused_work_count", static_cast<std::int64_t>(reused_work_count)},
                telemetry::Field{"recode.analysis.coalesced_work_count",
                                 static_cast<std::int64_t>(coalesced_work_count)},
                telemetry::Field{"recode.analysis.quality",
                                 std::string{has_incomplete_output ? "incomplete_output_discarded" : "complete"}},
                telemetry::Field{"recode.analysis.command_count", static_cast<std::int64_t>(report.commands.size())},
                telemetry::Field{"recode.analysis.hypothesis_event_count",
                                 static_cast<std::int64_t>(report.hypothesis_events.size())},
                telemetry::Field{"recode.analysis.diagnostic_count",
                                 static_cast<std::int64_t>(report.diagnostics.size())}});
        report.reused_work_count = reused_work_count;
        report.coalesced_work_count = coalesced_work_count;
        return report;
    }

private:
    /// Shares whether one active pure read-only analyzer completed a result eligible for later reuse.
    struct ReusableWorkFlight final {
        /// Promise that resolves after the leader result passes the exact read-only reuse contract.
        std::promise<bool> completion_promise;
        /// Shared signal observed by concurrent scheduler runs waiting on the same WorkKey.
        std::shared_future<bool> completion;
        /// Prevents multiple terminal paths from resolving one shared promise twice.
        std::atomic_bool resolved{};

        /// Creates a completion future before any scheduler can register the flight.
        ReusableWorkFlight() : completion(completion_promise.get_future().share()) {}

        /// Resolves the shared completion exactly once, converting promise misuse into a closed signal.
        /// @param reusable True only when the completed result is safe to replace with an empty keyed result.
        void resolve(bool reusable) noexcept {
            if (resolved.exchange(true, std::memory_order_acq_rel))
                return;
            try {
                completion_promise.set_value(reusable);
            } catch (...) {
                // A completion-signal error is treated as an unsafe result by followers, which then retry the work.
            }
        }
    };

    /// Distinguishes leader, follower, completed-cache race, and bounded-capacity scheduling outcomes.
    enum class ReusableWorkAdmissionRole {
        /// This call owns the sole active execution registered for the WorkKey.
        leader,
        /// This call waits for the existing leader and reuses only a validated empty result.
        follower,
        /// A successful completed marker appeared after the caller's initial cache check.
        completed,
        /// The active-key table is full, so this call runs without adding retained scheduler state.
        capacity_bypass
    };

    /// Carries the active result signal and the caller's role for one reusable WorkKey.
    struct ReusableWorkAdmission {
        /// Admission outcome selected while holding the in-flight registry lock.
        ReusableWorkAdmissionRole role{ReusableWorkAdmissionRole::capacity_bypass};
        /// Shared result signal present for leader and follower admissions.
        std::shared_ptr<ReusableWorkFlight> flight;
    };

    /// Owns the leader slot until a reusable result is proven or every failure path resolves it as unsafe.
    class ReusableWorkLease final {
    public:
        /// Begins cleanup ownership for one newly registered analyzer WorkKey.
        /// @param scheduler Scheduler that owns the active-work registry.
        /// @param work_key Exact key that identifies the active result.
        /// @param flight Shared signal retained by any follower already waiting for the leader.
        ReusableWorkLease(AnalysisScheduler& scheduler, std::string work_key,
                          std::shared_ptr<ReusableWorkFlight> flight)
            : scheduler_(&scheduler), work_key_(std::move(work_key)), flight_(std::move(flight)) {}

        /// Releases an unresolved leader as non-reusable so followers can retry independently.
        ~ReusableWorkLease() {
            complete(false);
        }

        /// Prevents two guards from resolving one active leader slot.
        ReusableWorkLease(const ReusableWorkLease&) = delete;

        /// Prevents two guards from resolving one active leader slot.
        ReusableWorkLease& operator=(const ReusableWorkLease&) = delete;

        /// Marks the leader outcome and removes its key from the active registry.
        /// @param reusable True only after the complete keyed read-only contract passed validation.
        void complete(bool reusable) {
            // The normal result path may complete the lease before scope exit, so the destructor then becomes a no-op.
            if (!scheduler_)
                return;
            auto* scheduler = std::exchange(scheduler_, nullptr);
            scheduler->finish_reusable_work(work_key_, flight_, reusable);
        }

    private:
        /// Scheduler whose in-flight registry owns this leader slot.
        AnalysisScheduler* scheduler_{};
        /// Exact analyzer input identity removed when this leader finishes.
        std::string work_key_;
        /// Shared state required to notify followers even after registry removal.
        std::shared_ptr<ReusableWorkFlight> flight_;
    };

    /// Creates a ready task for a validated cached result while retaining the caller's operation state.
    /// @param result Analyzer result reconstructed from the exact completed read-only work key.
    /// @param operation Caller operation whose cancellation remains authoritative for this scheduler invocation.
    /// @return A valid shared-future task with the supplied result already available.
    [[nodiscard]] static core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    ready_task(core::contracts::AnalyzerResult result,
               std::shared_ptr<core::contracts::OperationControl> operation) {
        auto promise = std::make_shared<std::promise<core::Result<core::contracts::AnalyzerResult>>>();
        auto future = promise->get_future().share();
        promise->set_value(std::move(result));
        return core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>{std::move(future),
                                                                                    std::move(operation)};
    }

    /// Looks up a completed work marker only for descriptors that opted into pure read-only reuse.
    /// @param descriptor Registered policy controlling whether this analyzer may reuse work.
    /// @param input Exact scoped inputs whose deterministic key selects reusable work.
    /// @return True when the bounded cache contains a successful empty result for this exact key.
    [[nodiscard]] bool reusable_read_only_work_cached(const core::contracts::AnalyzerDescriptor& descriptor,
                                                       const core::contracts::AnalyzerInput& input) const {
        if (!descriptor.reusable_read_only || input.work_key.empty())
            return false;
        std::scoped_lock lock{reusable_work_mutex_};
        return reusable_work_cache_.contains(input.work_key);
    }

    /// Reserves one bounded active slot or attaches a caller to the identical pure-work completion signal.
    /// @param work_key Deterministic identity derived from analyzer semantics, scope, and complete input partitions.
    /// @return The cache-race, leader, follower, or capacity-bypass role selected for this key.
    [[nodiscard]] ReusableWorkAdmission admit_reusable_work(const std::string& work_key) {
        std::scoped_lock in_flight_lock{in_flight_reusable_work_mutex_};
        {
            // Recheck the completed marker under the admission lock to close the miss-before-leader-finish race.
            std::scoped_lock completed_lock{reusable_work_mutex_};
            if (reusable_work_cache_.contains(work_key))
                return ReusableWorkAdmission{ReusableWorkAdmissionRole::completed, {}};
        }
        const auto found = in_flight_reusable_work_.find(work_key);
        if (found != in_flight_reusable_work_.end())
            return ReusableWorkAdmission{ReusableWorkAdmissionRole::follower, found->second};
        constexpr std::size_t maximum_in_flight_reusable_keys = 256U;
        if (in_flight_reusable_work_.size() >= maximum_in_flight_reusable_keys)
            return ReusableWorkAdmission{ReusableWorkAdmissionRole::capacity_bypass, {}};
        auto flight = std::make_shared<ReusableWorkFlight>();
        in_flight_reusable_work_.emplace(work_key, flight);
        return ReusableWorkAdmission{ReusableWorkAdmissionRole::leader, std::move(flight)};
    }

    /// Removes a completed leader slot before waking followers so failed leaders can be retried cleanly.
    /// @param work_key Exact key registered by the leader.
    /// @param flight Shared leader completion held by followers.
    /// @param reusable Whether the result passed the complete empty read-only reuse contract.
    void finish_reusable_work(const std::string& work_key, const std::shared_ptr<ReusableWorkFlight>& flight,
                              bool reusable) {
        {
            std::scoped_lock lock{in_flight_reusable_work_mutex_};
            const auto found = in_flight_reusable_work_.find(work_key);
            if (found != in_flight_reusable_work_.end() && found->second == flight)
                in_flight_reusable_work_.erase(found);
        }
        flight->resolve(reusable);
    }

    /// Remembers one safe completed result and evicts the oldest marker when the cache reaches its fixed bound.
    /// @param work_key Stable versioned key derived from the analyzer's complete declared input slice.
    void remember_reusable_read_only_work(const std::string& work_key) {
        if (work_key.empty())
            return;
        constexpr std::size_t maximum_reusable_work_entries = 256U;
        std::scoped_lock lock{reusable_work_mutex_};
        if (!reusable_work_cache_.insert(work_key).second)
            return;
        reusable_work_order_.push_back(work_key);
        while (reusable_work_order_.size() > maximum_reusable_work_entries) {
            reusable_work_cache_.erase(reusable_work_order_.front());
            reusable_work_order_.pop_front();
        }
    }

    /// Ensures a result has no unkeyed reads, side effects, diagnostics, or partial-completion semantics.
    /// @param descriptor Registered analyzer policy captured before scheduling.
    /// @param input Complete scheduler-owned partition slice used to derive the WorkKey.
    /// @param result Successful result after the scheduler merged declared partition reads.
    /// @return True only for an empty, deterministic read-only result whose full read set matches its WorkKey.
    [[nodiscard]] static bool is_reusable_read_only_result(const core::contracts::AnalyzerDescriptor& descriptor,
                                                           const core::contracts::AnalyzerInput& input,
                                                           const core::contracts::AnalyzerResult& result) {
        if (!descriptor.reusable_read_only || input.work_key.empty() ||
            result.completion_status != core::contracts::AnalyzerCompletionStatus::complete ||
            !result.commands.empty() || !result.affected_entities.empty() || !result.hypothesis_events.empty() ||
            !result.diagnostics.empty() || !result.input_read_set.hypotheses.empty() ||
            result.input_read_set.partitions.size() != input.partitions.size())
            return false;
        return std::ranges::all_of(input.partitions, [&](const auto& expected) {
            return std::ranges::any_of(result.input_read_set.partitions, [&](const auto& actual) {
                return actual.kind == expected.read.kind && actual.stable_key == expected.read.stable_key &&
                       actual.content_fingerprint == expected.read.content_fingerprint && actual.complete;
            });
        });
    }

    /// Materializes the descriptor's complete partition reads and a deterministic key before analyzer dispatch.
    /// @param descriptor Immutable registration metadata declaring the analyzer's reusable inputs.
    /// @param snapshot Pinned provider set from which each declared partition is captured.
    /// @param events Owned-by-caller trigger batch copied into the resulting analyzer input.
    /// @return An owning per-analyzer input, or a diagnostic when any declared partition is unavailable or malformed.
    [[nodiscard]] static core::Result<core::contracts::AnalyzerInput>
    materialize_input(const core::contracts::AnalyzerDescriptor& descriptor,
                      const core::contracts::AnalysisSnapshot& snapshot,
                      const std::shared_ptr<const core::events::EventBatch>& events) {
        core::contracts::AnalyzerInput input;
        input.snapshot = snapshot;
        input.events = events;
        input.scope = descriptor.scope;
        input.target_scope_key = descriptor.target_scope_key;
        std::set<std::pair<core::contracts::AnalyzerPartitionKind, std::string>> seen;
        input.partitions.reserve(descriptor.input_partitions.size());
        for (const auto& specification : descriptor.input_partitions) {
            if (specification.stable_key.empty() || !seen.emplace(specification.kind, specification.stable_key).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Analyzer descriptor contains an empty or duplicate input partition specification"));
            core::contracts::AnalyzerInputPartition materialized;
            materialized.read.kind = specification.kind;
            materialized.read.stable_key = specification.stable_key;
            core::Result<std::string> fingerprint = std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported, "Analyzer input partition provider is unavailable"));
            if (specification.kind == core::contracts::AnalyzerPartitionKind::artifact_content ||
                specification.kind == core::contracts::AnalyzerPartitionKind::decoder_configuration) {
                fingerprint = current_analyzer_partition_fingerprint(materialized.read, snapshot);
            } else {
                if (!snapshot.query)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Analyzer input materialization requires the pinned project query",
                        "Capture a pinned project query before scheduling analyzers."));
                if (snapshot.query->current_revision() != snapshot.revision)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "Analyzer input project query does not match the pinned snapshot revision"));
                fingerprint = current_analyzer_partition_fingerprint(materialized.read, *snapshot.query);
            }
            if (!fingerprint)
                return std::unexpected(fingerprint.error());
            materialized.read.content_fingerprint = std::move(*fingerprint);
            materialized.read.complete = true;

            // Whole-collection consumers receive only bounded owned pages for their declared collection slice.
            if (specification.kind == core::contracts::AnalyzerPartitionKind::project_model && snapshot.query &&
                specification.stable_key.starts_with("project-model-enumeration.v1")) {
                const auto enumeration =
                    core::contracts::decode_project_model_enumeration_key(specification.stable_key);
                if (!enumeration)
                    return std::unexpected(enumeration.error());
                constexpr auto page_limit = core::contracts::maximum_project_model_enumeration_page_size;
                auto page = snapshot.query->project_model_enumeration_page(*enumeration, 0U, page_limit);
                if (!page)
                    return std::unexpected(page.error());
                if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                        *page, enumeration->kind, 0U, page_limit);
                    !valid)
                    return std::unexpected(valid.error());
                if (page->total_count > core::contracts::maximum_project_model_enumeration_rows)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Analyzer input collection exceeds its bounded materialization limit"));
                const auto total = page->total_count;
                std::size_t offset{};
                do {
                    if (page->offset != offset || page->total_count != total ||
                        (offset != 0U && page->total_count == 0U))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "Analyzer input collection pages changed identity or total during materialization"));
                    const auto row_count = std::visit([](const auto& rows) { return rows.size(); }, page->rows);
                    materialized.project_model_enumeration_pages.push_back(std::move(*page));
                    offset += row_count;
                    if (offset >= total)
                        break;
                    page = snapshot.query->project_model_enumeration_page(*enumeration, offset, page_limit);
                    if (!page)
                        return std::unexpected(page.error());
                    if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                            *page, enumeration->kind, offset, page_limit, total);
                        !valid)
                        return std::unexpected(valid.error());
                } while (true);
                if (offset != total)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Analyzer input collection did not cover its declared stable total"));
            }
            input.partitions.push_back(std::move(materialized));
        }

        if (!input.partitions.empty()) {
            if (descriptor.stable_id.size() > 4096U || descriptor.producer_namespace.size() > 4096U ||
                descriptor.producer_version.size() > 4096U || descriptor.semantic_version.size() > 4096U ||
                descriptor.target_scope_key.size() > 4096U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Analyzer identity metadata exceeds the reusable work-key field limit"));
            core::contracts::AnalyzerReadSet read_set;
            read_set.partitions.reserve(input.partitions.size());
            for (const auto& partition : input.partitions)
                read_set.partitions.push_back(partition.read);
            const auto fingerprint = core::contracts::analyzer_read_set_fingerprint(read_set);
            if (!fingerprint)
                return std::unexpected(fingerprint.error());
            std::string key_material{"analyzer-work-key.v2"};
            const auto append = [&key_material](std::string_view value) {
                key_material += std::to_string(value.size()) + ":" + std::string{value};
            };
            const auto scope = descriptor.scope == core::contracts::AnalysisScope::entity ? "entity"
                               : descriptor.scope == core::contracts::AnalysisScope::range ? "range"
                                                                                           : "project";
            append(descriptor.stable_id);
            append(descriptor.producer_namespace);
            append(descriptor.producer_version);
            append(descriptor.semantic_version);
            append(scope);
            append(descriptor.target_scope_key);
            append(snapshot.project.value());
            append(*fingerprint);
            input.work_key = "analyzer-work-key-sha256-v2-" + core::hypothesis_digest_hex(key_material);
        }
        return input;
    }

    /// Binds scheduler-captured partitions into a result and preserves the producer's original token check.
    /// @param input Per-analyzer input containing the descriptor-owned partition reads.
    /// @param result Analyzer output whose own reads may add dynamic dependencies.
    /// @return Success after unioning identical reads, or a conflict for a re-declared partition with another token.
    [[nodiscard]] static core::Result<void> bind_declared_input(const core::contracts::AnalyzerInput& input,
                                                                core::contracts::AnalyzerResult& result) {
        if (input.partitions.empty())
            return {};
        const auto original_fingerprint = core::contracts::analyzer_read_set_fingerprint(result.input_read_set);
        for (const auto& declared : input.partitions) {
            const auto existing = std::ranges::find_if(result.input_read_set.partitions, [&](const auto& read) {
                return read.kind == declared.read.kind && read.stable_key == declared.read.stable_key;
            });
            if (existing == result.input_read_set.partitions.end()) {
                result.input_read_set.partitions.push_back(declared.read);
            } else if (existing->content_fingerprint != declared.read.content_fingerprint || !existing->complete) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Analyzer output re-declared a scheduler-owned input partition with different content"));
            }
        }
        const auto merged_fingerprint = core::contracts::analyzer_read_set_fingerprint(result.input_read_set);
        if (!merged_fingerprint)
            return std::unexpected(merged_fingerprint.error());
        if (original_fingerprint && *original_fingerprint != *merged_fingerprint) {
            for (auto& event : result.hypothesis_events) {
                auto* publication = std::get_if<core::events::HypothesisProducerPublicationSet>(&event);
                if (publication && publication->read_set_fingerprint == *original_fingerprint)
                    publication->read_set_fingerprint = *merged_fingerprint;
            }
        }
        return {};
    }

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
    /// Serializes access to the bounded cache of opted-in completed read-only work markers.
    mutable std::mutex reusable_work_mutex_;
    /// Exact WorkKeys whose analyzers proved they returned an empty, complete, fully keyed result.
    std::set<std::string> reusable_work_cache_;
    /// FIFO order that caps cached work markers without retaining output payloads or unbounded project state.
    std::deque<std::string> reusable_work_order_;
    /// Serializes the bounded map of pure read-only WorkKeys that currently have a leader task.
    mutable std::mutex in_flight_reusable_work_mutex_;
    /// Active pure read-only computations shared by concurrent scheduler invocations; this retains no results.
    std::unordered_map<std::string, std::shared_ptr<ReusableWorkFlight>> in_flight_reusable_work_;
};

} // namespace recode::runtime::analysis
