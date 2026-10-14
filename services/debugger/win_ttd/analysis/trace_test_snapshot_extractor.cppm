// Module purpose: This interface binds the portable snapshot service contract to the native replay partition.
// It owns asynchronous operation context and telemetry while leaving p-code proof and trace replay in focused
// partitions.
export module recode.service.debugger.win_ttd.analysis.trace_test_snapshot_extractor;

import std;
import recode.core;
import recode.observability.telemetry;
import :replay;

export namespace recode::services::debugger::win_ttd::analysis {

namespace snapshot_core = recode::core;
namespace operation_telemetry = recode::observability::telemetry;
/// Implements one ordered TTD replay operation for one or many generated function-test targets.
class WinTtdFunctionTestSnapshotService final : public snapshot_core::contracts::ITraceTestSnapshotService {
public:
    /// Creates a stateless service; each request owns its engine, cursor, and result buffers.
    WinTtdFunctionTestSnapshotService() = default;

    /// Schedules bulk trace work while preserving the caller's cancellation and operation identity.
    /// @param request Finalized trace, analyzed tested-function targets, and per-target invocation bound.
    /// @param context Logical operation identity and cancellation token propagated into replay work.
    /// @return Shareable asynchronous per-target extraction result with cancellation control.
    [[nodiscard]] snapshot_core::contracts::Task<
        snapshot_core::Result<snapshot_core::contracts::TraceTestSnapshotBatchResult>>
    create_function_test_snapshots(snapshot_core::contracts::TraceTestSnapshotRequest request,
                                   snapshot_core::contracts::OperationContext context) override {
        operation_telemetry::Span schedule_span{"debugger.trace_test_snapshot.schedule", context.operation_id,
                                                operation_telemetry::SpanKind::internal, "debugger"};
        const auto captured_context = operation_telemetry::capture_context(context.operation_id);
        auto control = std::make_shared<snapshot_core::contracts::OperationControl>();
        const auto task_cancellation = control->cancellation();
        const auto operation_cancellation = context.cancellation;
        auto worker = std::async(
            std::launch::async,
            [request = std::move(request), context = std::move(context), task_cancellation, operation_cancellation,
             captured_context,
             control]() mutable -> snapshot_core::Result<snapshot_core::contracts::TraceTestSnapshotBatchResult> {
                operation_telemetry::ContextScope active_context{captured_context};
                operation_telemetry::Span worker_span{"debugger.trace_test_snapshot", captured_context.operation_id(),
                                                      operation_telemetry::SpanKind::internal, "debugger"};
                control->set_status(snapshot_core::contracts::OperationStatus::running);
#if !defined(RECODE_HAS_TTD_REPLAY)
                static_cast<void>(request);
                static_cast<void>(context);
                static_cast<void>(task_cancellation);
                static_cast<void>(operation_cancellation);
                control->set_status(snapshot_core::contracts::OperationStatus::failed);
                worker_span.result("unsupported");
                return std::unexpected(snapshot_core::Error::make(
                    snapshot_core::DiagnosticCode::unsupported,
                    "Windows TTD snapshot extraction is unavailable in this build.",
                    "Build with Microsoft.TimeTravelDebugging.Apis and the TTD Replay runtime DLLs."));
#else
                if (task_cancellation.stop_requested() || operation_cancellation.stop_requested()) {
                    control->set_status(snapshot_core::contracts::OperationStatus::cancelled);
                    worker_span.result("cancelled");
                    return std::unexpected(snapshot_core::Error::make(
                        snapshot_core::DiagnosticCode::cancelled, "Snapshot extraction was cancelled before replay."));
                }
                auto result = snapshot_detail::run_snapshot_extraction(request, task_cancellation,
                                                                       operation_cancellation, control);
                if (!result) {
                    const bool cancelled = result.error().code == snapshot_core::DiagnosticCode::cancelled;
                    control->set_status(cancelled ? snapshot_core::contracts::OperationStatus::cancelled
                                                  : snapshot_core::contracts::OperationStatus::failed);
                    if (cancelled)
                        worker_span.result("cancelled");
                    else
                        worker_span.fail("TTD function-test snapshot extraction failed");
                    return std::unexpected(result.error());
                }
                control->set_status(snapshot_core::contracts::OperationStatus::completed);
                worker_span.attribute("recode.trace_test_snapshot.target_count",
                                      static_cast<std::int64_t>(result->targets_processed));
                worker_span.attribute("recode.trace_test_snapshot.invocation_count",
                                      static_cast<std::int64_t>(result->invocations_scanned));
                worker_span.attribute("recode.trace_test_snapshot.created_count",
                                      static_cast<std::int64_t>(result->snapshots_created));
                worker_span.attribute("recode.trace_test_snapshot.function_pointer_slots_captured",
                                      static_cast<std::int64_t>(result->function_pointer_slots_captured));
                worker_span.attribute("recode.trace_test_snapshot.function_pointer_arguments_captured",
                                      static_cast<std::int64_t>(result->function_pointer_arguments_captured));
                worker_span.attribute("recode.trace_test_snapshot.unsupported_count",
                                      static_cast<std::int64_t>(result->invocations_unsupported));
                std::size_t unsupported_target_count{};
                std::size_t failed_target_count{};
                const snapshot_core::SnapshotDiagnostic* first_diagnostic{};
                // Aggregate target outcomes once so a completed task can report unsupported work as its own result.
                for (const auto& target : result->targets) {
                    if (target.status == snapshot_core::contracts::TraceTestSnapshotTargetStatus::unsupported)
                        ++unsupported_target_count;
                    else if (target.status == snapshot_core::contracts::TraceTestSnapshotTargetStatus::failed)
                        ++failed_target_count;
                    if (first_diagnostic == nullptr && !target.diagnostics.empty())
                        first_diagnostic = std::addressof(target.diagnostics.front());
                }
                // Keep extraction outcome distinct from worker completion and RPC transport status.
                const std::string_view result_category =
                    failed_target_count > 0U            ? "partial_failure"
                    : unsupported_target_count > 0U     ? (result->snapshots_created == 0U ? "unsupported" : "partial")
                    : result->invocations_scanned == 0U ? "no_invocations"
                    : result->snapshots_created == 0U   ? "no_snapshots"
                                                        : "ok";
                // Stable sentinels preserve a bounded attribute shape when the batch has no diagnostic.
                const auto diagnostic_code =
                    first_diagnostic == nullptr ? std::int64_t{0} : static_cast<std::int64_t>(first_diagnostic->code);
                const auto diagnostic_parameter_ordinal =
                    first_diagnostic == nullptr || !first_diagnostic->parameter_ordinal
                        ? std::int64_t{-1}
                        : static_cast<std::int64_t>(*first_diagnostic->parameter_ordinal);
                const auto diagnostic_parameter_type =
                    first_diagnostic == nullptr || !first_diagnostic->parameter_type_kind
                        ? std::string{"none"}
                        : snapshot_core::events::data_type_kind_name(*first_diagnostic->parameter_type_kind);
                const auto diagnostic_parameter_width =
                    first_diagnostic == nullptr || !first_diagnostic->parameter_width
                        ? std::int64_t{0}
                        : static_cast<std::int64_t>(*first_diagnostic->parameter_width);
                worker_span.attribute("recode.trace_test_snapshot.unsupported_target_count",
                                      static_cast<std::int64_t>(unsupported_target_count));
                worker_span.attribute("recode.trace_test_snapshot.failed_target_count",
                                      static_cast<std::int64_t>(failed_target_count));
                worker_span.attribute("recode.trace_test_snapshot.result_category", result_category);
                worker_span.attribute("recode.trace_test_snapshot.first_diagnostic_code", diagnostic_code);
                worker_span.attribute("recode.trace_test_snapshot.first_diagnostic_parameter_ordinal",
                                      diagnostic_parameter_ordinal);
                worker_span.attribute("recode.trace_test_snapshot.first_diagnostic_parameter_type",
                                      diagnostic_parameter_type);
                worker_span.attribute("recode.trace_test_snapshot.first_diagnostic_parameter_width",
                                      diagnostic_parameter_width);
                worker_span.result(result_category);
                // One bounded warning summarizes a degraded batch; per-invocation values and trace contents stay out
                // of telemetry so repeated calls cannot create high-cardinality attributes.
                if (unsupported_target_count > 0U || failed_target_count > 0U)
                    operation_telemetry::log(
                        operation_telemetry::Severity::warning, "trace_test_snapshot",
                        "TTD snapshot batch completed with unsupported or failed targets",
                        std::array{
                            operation_telemetry::Field{"recode.trace_test_snapshot.result_category",
                                                       std::string{result_category}},
                            operation_telemetry::Field{"recode.trace_test_snapshot.unsupported_target_count",
                                                       static_cast<std::int64_t>(unsupported_target_count)},
                            operation_telemetry::Field{"recode.trace_test_snapshot.failed_target_count",
                                                       static_cast<std::int64_t>(failed_target_count)},
                            operation_telemetry::Field{
                                "recode.trace_test_snapshot.function_pointer_slots_captured",
                                static_cast<std::int64_t>(result->function_pointer_slots_captured)},
                            operation_telemetry::Field{
                                "recode.trace_test_snapshot.function_pointer_arguments_captured",
                                static_cast<std::int64_t>(result->function_pointer_arguments_captured)},
                            operation_telemetry::Field{"recode.trace_test_snapshot.first_diagnostic_code",
                                                       diagnostic_code},
                            operation_telemetry::Field{"recode.trace_test_snapshot.first_diagnostic_parameter_ordinal",
                                                       diagnostic_parameter_ordinal},
                            operation_telemetry::Field{"recode.trace_test_snapshot.first_diagnostic_parameter_type",
                                                       diagnostic_parameter_type},
                            operation_telemetry::Field{"recode.trace_test_snapshot.first_diagnostic_parameter_width",
                                                       diagnostic_parameter_width}});
                return result;
#endif
            });
        schedule_span.result("queued");
        return snapshot_core::contracts::Task<
            snapshot_core::Result<snapshot_core::contracts::TraceTestSnapshotBatchResult>>{worker.share(),
                                                                                           std::move(control)};
    }
};

/// Creates the native TTD snapshot service behind its platform-independent contract.
[[nodiscard]] inline snapshot_core::Result<std::shared_ptr<snapshot_core::contracts::ITraceTestSnapshotService>>
create_win_ttd_function_test_snapshot_service() {
    return std::shared_ptr<snapshot_core::contracts::ITraceTestSnapshotService>{
        std::make_shared<WinTtdFunctionTestSnapshotService>()};
}
} // namespace recode::services::debugger::win_ttd::analysis
