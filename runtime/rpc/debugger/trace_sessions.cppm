// Module purpose: This module serves replay-debugger trace-session operations over RPC, mapping trace navigation
// without mixing it with live process ownership.
export module recode.runtime.rpc.debugger.trace_sessions;

import recode.core;
import recode.runtime.rpc.debugger.dto;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.protocol.parameters;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::debugger {

namespace core = recode::core;
namespace model = recode::core::debugger;
namespace replay = recode::core::replay;
namespace protocol = recode::runtime::rpc::protocol;
namespace telemetry = recode::observability::telemetry;

/// Supplies one replay session and the narrow state operations shared with its registry.
/// Callbacks retain the registry's structured error mapping and synchronize record-owned breakpoint state.
struct TraceSessionContext final {
    /// Borrowed shared replay handle; it remains alive throughout the service call.
    std::shared_ptr<core::contracts::IReplayDebugSession> trace;
    /// Copies enabled breakpoints while holding the selected session's mutex.
    std::function<std::vector<core::Address>()> enabled_breakpoints;
    /// Applies the registry's one-shot/hit-count policy to a replayed breakpoint address.
    std::function<bool(core::Address)> consume_breakpoint_hit;
    /// Uses the registry's address parser so replay RPC diagnostics remain compatible.
    std::function<core::Address(std::string_view)> parse_address;
    /// Preserves the registry's typed conversion of trace metadata failures.
    std::function<replay::TraceInfo(core::Result<replay::TraceInfo>)> require_trace_info;
    /// Preserves the registry's typed conversion of cursor failures.
    std::function<replay::Position(core::Result<replay::Position>)> require_position;
    /// Preserves the registry's typed conversion of replay mutation failures.
    std::function<void(core::Result<void>)> require_success;
    /// Preserves the registry's typed conversion of replay-step failures.
    std::function<replay::StepResult(core::Result<replay::StepResult>)> require_step_result;
};

/// Owns replay-only debugger RPC validation, stepping, continuation, and result telemetry.
class TraceSessionService final {
public:
    /// Reports whether a method belongs to the replay-only session endpoint group.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    [[nodiscard]] static bool handles(std::string_view method) noexcept {
        return method == "debug/session/trace/info" || method == "debug/session/trace/position" ||
               method == "debug/session/trace/seek" || method == "debug/session/trace/step" ||
               method == "debug/session/trace/continue" || method == "debug/session/trace/watchpoint";
    }

    /// Dispatches one replay endpoint with the existing parameter, result, and event semantics.
    /// @param method Stable debugger RPC method name.
    /// @param params Validated JSON-RPC parameter object.
    /// @param context Replay handle and registry callbacks for shared session state.
    /// @return The established trace-session result DTO.
    /// @throws RpcError for unsupported sessions, invalid parameters, or failed replay operations.
    [[nodiscard]] static JsonValue handle(std::string_view method, const JsonValue& params,
                                          const TraceSessionContext& context) {
        if (method == "debug/session/trace/info")
            return trace_info(context);
        if (method == "debug/session/trace/position")
            return trace_position(context);
        if (method == "debug/session/trace/seek")
            return trace_seek(params, context);
        if (method == "debug/session/trace/step")
            return trace_step(params, context);
        if (method == "debug/session/trace/continue")
            return trace_continue(params, context);
        if (method == "debug/session/trace/watchpoint")
            return trace_watchpoint(params, context);
        throw RpcError{-32601, "Unknown trace-session method: " + std::string{method}};
    }

private:
    /// Requires an available replay handle and returns its serialized trace metadata.
    /// @param context Replay-session state used by the trace operation.
    [[nodiscard]] static JsonValue trace_info(const TraceSessionContext& context) {
        if (!context.trace)
            throw RpcError{-32002, "Trace metadata is available only for recorded sessions"};
        return recode::runtime::rpc::debugger::dto::serialize_trace_info(
            context.require_trace_info(context.trace->trace_info()));
    }

    /// Serializes the opaque cursor location returned by the replay engine.
    /// @param context Replay-session state used by the trace operation.
    [[nodiscard]] static JsonValue trace_position(const TraceSessionContext& context) {
        if (!context.trace)
            throw RpcError{-32002, "Trace positions are available only for recorded sessions"};
        return recode::runtime::rpc::debugger::dto::serialize_position(
            context.require_position(context.trace->position()));
    }

    /// Moves the replay cursor to an explicitly supplied opaque sequence/step pair.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param context Replay-session state used by the trace operation.
    [[nodiscard]] static JsonValue trace_seek(const JsonValue& params, const TraceSessionContext& context) {
        if (!context.trace)
            throw RpcError{-32002, "Trace seeking is available only for recorded sessions"};
        const auto sequence = protocol::optional_unsigned_decimal(params, "sequence", 0U);
        const auto steps = protocol::optional_unsigned_decimal(params, "steps", 0U);
        context.require_success(context.trace->seek(replay::Position{sequence, steps}));
        return trace_position(context);
    }

    /// Advances or reverses the replay cursor by a bounded number of positions and records the outcome.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param context Replay-session state used by the trace operation.
    [[nodiscard]] static JsonValue trace_step(const JsonValue& params, const TraceSessionContext& context) {
        if (!context.trace)
            throw RpcError{-32002, "Trace stepping is available only for recorded sessions"};
        telemetry::Span span{"debugger.trace.step", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        const auto direction = protocol::optional_string(params, "direction", "forward", 16U);
        const auto count = protocol::optional_bounded_integer(params, "count", 1U, 1'000'000U);
        if (count == 0U)
            throw RpcError{-32602, "count must be greater than zero"};
        if (direction != "forward" && direction != "backward")
            throw RpcError{-32602, "direction must be 'forward' or 'backward'"};
        const auto result = context.require_step_result(direction == "forward" ? context.trace->step_forward(count)
                                                                               : context.trace->step_backward(count));
        span.attribute("recode.debugger.trace.steps", static_cast<std::int64_t>(result.steps_executed));
        span.result(std::string{recode::runtime::rpc::debugger::dto::trace_stop_reason_name(result.reason)});
        return recode::runtime::rpc::debugger::dto::serialize_step_result(result);
    }

    /// Continues replay until an enabled breakpoint, exception, or trace boundary.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param context Replay-session state used by the trace operation.
    [[nodiscard]] static JsonValue trace_continue(const JsonValue& params, const TraceSessionContext& context) {
        if (!context.trace)
            throw RpcError{-32002, "Trace continuation is available only for recorded sessions"};
        telemetry::Span span{"debugger.trace.continue", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "debugger"};
        const auto direction = protocol::optional_string(params, "direction", "forward", 16U);
        if (direction != "forward" && direction != "backward")
            throw RpcError{-32602, "direction must be 'forward' or 'backward'"};
        const auto addresses = context.enabled_breakpoints();
        const auto result =
            context.require_step_result(context.trace->continue_to_breakpoint(addresses, direction == "forward"));
        if (result.reason == replay::StopReason::watchpoint) {
            const auto instruction = context.trace->instruction_pointer();
            if (instruction)
                static_cast<void>(context.consume_breakpoint_hit(*instruction));
        }
        span.attribute("recode.debugger.trace.breakpoint_count", static_cast<std::int64_t>(addresses.size()));
        span.attribute("recode.debugger.trace.steps", static_cast<std::int64_t>(result.steps_executed));
        span.result(std::string{recode::runtime::rpc::debugger::dto::trace_stop_reason_name(result.reason)});
        return recode::runtime::rpc::debugger::dto::serialize_step_result(result);
    }

    /// Searches one replay trace in either direction for a bounded memory access query.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param context Replay-session state used by the trace operation.
    [[nodiscard]] static JsonValue trace_watchpoint(const JsonValue& params, const TraceSessionContext& context) {
        if (!context.trace)
            throw RpcError{-32002, "Trace watchpoint search is available only for recorded sessions"};
        const auto address = context.parse_address(protocol::required_string(params, "address", 32U));
        const auto size = protocol::optional_bounded_integer(params, "size", 1U, 1U << 20U);
        if (size == 0U)
            throw RpcError{-32602, "size must be greater than zero"};
        const auto access_name = protocol::optional_string(params, "access", "write", 16U);
        const auto direction = protocol::optional_string(params, "direction", "forward", 16U);
        model::WatchpointAccess access{};
        if (access_name == "execute")
            access = model::WatchpointAccess::execute;
        else if (access_name == "read")
            access = model::WatchpointAccess::read;
        else if (access_name == "write")
            access = model::WatchpointAccess::write;
        else if (access_name == "readWrite")
            access = model::WatchpointAccess::read_write;
        else
            throw RpcError{-32602, "access must be execute, read, write, or readWrite"};
        if (direction != "forward" && direction != "backward")
            throw RpcError{-32602, "direction must be 'forward' or 'backward'"};
        const auto result = context.require_step_result(
            context.trace->seek_watchpoint(address, static_cast<std::size_t>(size), access, direction == "forward"));
        return recode::runtime::rpc::debugger::dto::serialize_step_result(result);
    }
};

} // namespace recode::runtime::rpc::debugger
