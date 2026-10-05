// Module purpose: This partition owns ordered TTD scheduler replay, per-thread invocation pairing, mock effects, and
// consistency auditing. It consumes the path model and static instruction proofs from their neighboring partitions
// and emits only validated snapshots.
module;

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#if defined(RECODE_HAS_TTD_REPLAY)
#include <TTD/ErrorReporting.h>
#include <TTD/IReplayEngineRegisters.h>
#include <TTD/IReplayEngineStl.h>
#endif

export module recode.service.debugger.win_ttd.analysis.trace_test_snapshot_extractor:replay;

import std;
import recode.core;
import recode.runtime.telemetry;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_json;
import :model;
import :proof;

export namespace recode::services::debugger::win_ttd::analysis {

namespace snapshot_detail {
#if defined(RECODE_HAS_TTD_REPLAY)

/// Captures bounded TTD diagnostics for the engine lifetime without throwing through callbacks.
class ErrorReporting final : public TTD::ErrorReporting {
public:
    /// Stores the latest Replay diagnostic for reporting after native replay returns.
    void __fastcall VPrintError(const char* format, va_list arguments) noexcept override {
        char message[2048]{};
        std::vsnprintf(message, sizeof(message), format, arguments);
        message_ = message;
    }

    /// Returns the latest native error text without exposing the trace path.
    [[nodiscard]] const std::string& message() const noexcept {
        return message_;
    }

private:
    /// Bounded engine message captured during a native callback.
    std::string message_;
};

/// Marks one invocation non-hermetic when dynamic trace evidence cannot be represented by the current ABI model.
/// @param invocation Active invocation whose output must be withheld from runnable snapshot files.
/// @param reason Stable diagnostic describing the unsupported call or interval behavior.
void mark_invocation_unsupported(ActiveInvocation& invocation, core::SnapshotDiagnostic reason) {
    invocation.snapshot.hermetic = false;
    invocation.snapshot.diagnostics.push_back(std::move(reason));
}

/// Resolves a portable mock/global/argument path to its callback-local address for a consistency check.
/// @param invocation Active snapshot whose callback-only object map preserves original trace allocation identity.
/// @param target Loaded module metadata for resolving image-relative global roots.
/// @param path Stable root and traversal describing one captured memory value.
/// @param memory_view Independent process-wide memory cursor positioned at the current target boundary.
/// @return Original trace address for this validation pass, or no value for unsupported/unreadable paths.
[[nodiscard]] std::optional<std::uint64_t> resolve_snapshot_trace_path(const ActiveInvocation& invocation,
                                                                       const TargetRuntime& target,
                                                                       const core::SnapshotMemoryPath& path,
                                                                       const SnapshotCallbackMemoryView& memory_view) {
    std::uint64_t root_address{};
    switch (path.root.kind) {
        case core::SnapshotRootKind::module_global:
            if (path.root.module != target.result.target.module || path.root.relative_address >= target.module_size ||
                path.root.relative_address > std::numeric_limits<std::uint64_t>::max() - target.module_base)
                return std::nullopt;
            root_address = target.module_base + path.root.relative_address;
            break;
        case core::SnapshotRootKind::function_argument:
        case core::SnapshotRootKind::this_pointer: {
            const auto argument =
                path.root.kind == core::SnapshotRootKind::this_pointer ? 0U : path.root.argument_index;
            if (argument >= invocation.snapshot.arguments.size() || !invocation.snapshot.arguments[argument].object)
                return std::nullopt;
            const auto& reference = *invocation.snapshot.arguments[argument].object;
            const auto object_address = invocation.trace_object_addresses.find(reference.object_id);
            if (object_address == invocation.trace_object_addresses.end() ||
                reference.offset > std::numeric_limits<std::uint64_t>::max() - object_address->second)
                return std::nullopt;
            root_address = object_address->second + reference.offset;
            break;
        }
        case core::SnapshotRootKind::mock_argument: {
            const auto call = std::ranges::find(invocation.snapshot.mock_calls, path.root.call_ordinal,
                                                &core::SnapshotMockCall::call_ordinal);
            if (call == invocation.snapshot.mock_calls.end() ||
                path.root.call_argument_index >= call->arguments.size() ||
                !call->arguments[path.root.call_argument_index].object)
                return std::nullopt;
            const auto& reference = *call->arguments[path.root.call_argument_index].object;
            const auto object_address = invocation.trace_object_addresses.find(reference.object_id);
            if (object_address == invocation.trace_object_addresses.end() ||
                reference.offset > std::numeric_limits<std::uint64_t>::max() - object_address->second)
                return std::nullopt;
            root_address = object_address->second + reference.offset;
            break;
        }
        case core::SnapshotRootKind::thread_local_storage:
            return std::nullopt;
    }

    // Current portable pointer paths alternate a field displacement with a pointer dereference.
    std::vector<std::uint64_t> pointer_path;
    for (std::size_t step_index = 0U; step_index < path.steps.size(); ++step_index) {
        const auto& step = path.steps[step_index];
        if (step.kind != core::SnapshotPathStepKind::field_offset || step.displacement < 0 ||
            step_index + 1U >= path.steps.size() ||
            path.steps[step_index + 1U].kind != core::SnapshotPathStepKind::pointer_dereference)
            return std::nullopt;
        pointer_path.push_back(static_cast<std::uint64_t>(step.displacement));
        ++step_index;
    }
    return resolve_trace_memory_address(memory_view, root_address, pointer_path, path.byte_offset);
}

/// Rejects mock effects when the target later observes unmodeled bytes before returning.
/// @param invocation Active portable snapshot containing completed mock calls, object identities, and outputs.
/// @param target Loaded target metadata used to resolve module-relative roots.
/// @param memory_view Process-wide memory view at the target's normal return boundary.
/// @return No value; an unverifiable or inconsistent effect marks the invocation non-hermetic.
void validate_mock_effects_at_target_exit(ActiveInvocation& invocation, const TargetRuntime& target,
                                          const SnapshotCallbackMemoryView& memory_view) {
    for (std::size_t call_index = 0U; call_index < invocation.snapshot.mock_calls.size(); ++call_index) {
        const auto& call = invocation.snapshot.mock_calls[call_index];
        for (const auto& effect : call.effects) {
            if (effect.path.root.kind != core::SnapshotRootKind::module_global &&
                effect.path.root.kind != core::SnapshotRootKind::mock_argument)
                continue;
            const auto address = resolve_snapshot_trace_path(invocation, target, effect.path, memory_view);
            if (!address) {
                mark_invocation_unsupported(
                    invocation, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                           "TTD could not re-read a modeled mock memory effect at the tested "
                                           "function's return boundary.",
                                           "Select a trace with complete readable memory for the effect path."));
                return;
            }
            if (effect.bytes.size() > std::numeric_limits<std::uint64_t>::max() - *address) {
                mark_invocation_unsupported(
                    invocation, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                           "A modeled mock effect range overflows its trace address at function "
                                           "return.",
                                           "Regenerate from a bounded caller-visible object range."));
                return;
            }
            std::vector<std::uint8_t> final_bytes(effect.bytes.size());
            const auto read =
                memory_view.query_buffer(*address, TTD::BufferView{final_bytes.data(), final_bytes.size()});
            if (read.Memory.Size != final_bytes.size()) {
                mark_invocation_unsupported(
                    invocation,
                    diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                               "TTD could not read every byte needed to verify a modeled mock global "
                               "effect at function return.",
                               "Select a trace with complete module-global memory at the return boundary."));
                return;
            }

            // Later explicit effects and target-owned outputs legitimately replace earlier bytes in the same root.
            for (std::size_t byte_index = 0U; byte_index < effect.bytes.size(); ++byte_index) {
                const auto byte_address = *address + byte_index;
                const auto covers_address = [&](const core::SnapshotMemoryValue& value) {
                    const auto value_address = resolve_snapshot_trace_path(invocation, target, value.path, memory_view);
                    return value_address && byte_address >= *value_address &&
                           byte_address - *value_address < value.bytes.size();
                };
                const auto covered_by_target_output =
                    std::ranges::any_of(invocation.snapshot.expected_outputs, covers_address);
                if (covered_by_target_output)
                    continue;
                bool superseded_by_later_mock = false;
                for (std::size_t later_call_index = call_index + 1U;
                     later_call_index < invocation.snapshot.mock_calls.size() && !superseded_by_later_mock;
                     ++later_call_index)
                    superseded_by_later_mock =
                        std::ranges::any_of(invocation.snapshot.mock_calls[later_call_index].effects, covers_address);
                if (!superseded_by_later_mock && final_bytes[byte_index] != effect.bytes[byte_index]) {
                    mark_invocation_unsupported(
                        invocation,
                        diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "Caller-visible memory changed after its mock boundary and before the tested "
                                   "function returned, so the trace does not provide an isolated mock effect.",
                                   "Regenerate from a trace where observed memory remains stable or model the "
                                   "state change as an explicit direct mock effect."));
                    return;
                }
            }
        }
    }
}

/// Rejects entry-memory inputs that changed without a target output or explicit mock effect.
/// @param invocation Active portable snapshot containing entry input bytes, outputs, mock effects, and trace roots.
/// @param target Loaded target metadata used when an input path begins at a module-relative global.
/// @param memory_view Process-wide memory view at the target's normal return boundary.
/// @return No value; an unmodeled write to captured input memory marks the invocation non-hermetic.
void validate_input_memory_stability_at_target_exit(ActiveInvocation& invocation, const TargetRuntime& target,
                                                    const SnapshotCallbackMemoryView& memory_view) {
    const auto modeled_write_covers = [&](const std::vector<core::SnapshotMemoryValue>& values, std::uint64_t address) {
        return std::ranges::any_of(values, [&](const core::SnapshotMemoryValue& value) {
            const auto value_address = resolve_snapshot_trace_path(invocation, target, value.path, memory_view);
            return value_address && address >= *value_address && address - *value_address < value.bytes.size();
        });
    };
    for (const auto& input : invocation.snapshot.inputs) {
        const auto address = resolve_snapshot_trace_path(invocation, target, input.path, memory_view);
        if (!address || input.bytes.size() > std::numeric_limits<std::uint64_t>::max() - *address) {
            mark_invocation_unsupported(
                invocation,
                diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                           "An entry-memory input path cannot be verified at the target's return "
                           "boundary.",
                           "Regenerate from a trace with complete readable input objects and stable paths."));
            return;
        }
        std::vector<std::uint8_t> final_bytes(input.bytes.size());
        const auto read = memory_view.query_buffer(*address, TTD::BufferView{final_bytes.data(), final_bytes.size()});
        if (read.Memory.Size != final_bytes.size()) {
            mark_invocation_unsupported(
                invocation, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "TTD could not re-read every byte in an entry-memory input at function "
                                       "return.",
                                       "Select a trace with complete memory for the captured input object."));
            return;
        }
        for (std::size_t byte_index = 0U; byte_index < input.bytes.size(); ++byte_index) {
            const auto byte_address = *address + byte_index;
            if (modeled_write_covers(invocation.snapshot.expected_outputs, byte_address))
                continue;
            bool covered_by_mock = false;
            for (const auto& call : invocation.snapshot.mock_calls)
                if (modeled_write_covers(call.effects, byte_address)) {
                    covered_by_mock = true;
                    break;
                }
            if (!covered_by_mock && final_bytes[byte_index] != input.bytes[byte_index]) {
                mark_invocation_unsupported(
                    invocation, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                           "Entry-memory input changed during the tested function without a "
                                           "modeled target output or direct mock effect.",
                                           "Regenerate from a trace with stable inputs or model the writer as a "
                                           "direct external mock boundary."));
                return;
            }
        }
    }
}

/// Normalizes one observed pointer only when its destination belongs to a captured argument/global object.
/// @param invocation Active snapshot and callback-local trace object map for one invocation.
/// @param address TTD-observed native pointer value; it is never persisted.
/// @param minimum_size Minimum byte extent required for the returned typed pointer.
/// @return Stable object identity plus interior offset, or no value when the pointer escapes the graph.
[[nodiscard]] std::optional<core::SnapshotObjectReference>
normalize_observed_pointer(const ActiveInvocation& invocation, std::uint64_t address, std::uint32_t minimum_size) {
    for (const auto& object : invocation.snapshot.objects) {
        const auto traced = invocation.trace_object_addresses.find(object.object_id);
        if (traced == invocation.trace_object_addresses.end() || address < traced->second)
            continue;
        const auto offset = address - traced->second;
        if (offset <= object.byte_size && minimum_size <= object.byte_size - offset)
            return core::SnapshotObjectReference{.object_id = object.object_id, .offset = offset};
    }
    return std::nullopt;
}

/// Finds one live invocation by its replay-local identity after nested targets have completed.
/// @param run Ordered replay state containing the per-thread active stacks.
/// @param thread_identity TTD's stable identity for the callback thread.
/// @param invocation_id Unique token assigned when the target entry was observed.
/// @return Active invocation pointer, or null when its return was already consumed.
[[nodiscard]] ActiveInvocation* find_active_invocation(ReplayRun& run, std::uint32_t thread_identity,
                                                       std::uint64_t invocation_id) {
    const auto thread = run.active_by_thread.find(thread_identity);
    if (thread == run.active_by_thread.end())
        return nullptr;
    const auto found = std::ranges::find(thread->second, invocation_id, &ActiveInvocation::invocation_id);
    return found == thread->second.end() ? nullptr : std::addressof(*found);
}

/// Completes a matched target interval and publishes it only when every observed call boundary was represented.
/// @param run Ordered replay state containing active targets and output counters.
/// @param thread_identity TTD's stable identity for the callback thread.
/// @param active_index Matching target interval within that thread's nested frame stack.
/// @param thread_view Callback-scoped register and position state at the target return.
/// @param memory_view Independent process-wide memory cursor at the target return boundary.
void complete_invocation(ReplayRun& run, std::uint32_t thread_identity, std::size_t active_index,
                         const TTD::Replay::IThreadView& thread_view, const SnapshotCallbackMemoryView& memory_view) {
    const auto thread = run.active_by_thread.find(thread_identity);
    if (thread == run.active_by_thread.end())
        return;
    auto& stack = thread->second;
    if (active_index >= stack.size())
        return;
    // A still-open tracked frame above this return shows a lost or ambiguous nested boundary; preserve the outer
    // result as unsupported instead of pairing unrelated returns by nearest-address heuristics.
    for (std::size_t index = active_index + 1U; index < stack.size(); ++index) {
        auto& incomplete = run.targets[stack[index].target_runtime_index];
        incomplete.result.diagnostics.push_back(
            diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                       "A nested tracked invocation did not reach its own decoded return before the enclosing return.",
                       "Regenerate from a trace with complete call and return coverage or edit the target to avoid "
                       "this boundary."));
        ++incomplete.unsupported_invocations;
    }

    auto active = std::move(stack[active_index]);
    stack.resize(active_index);
    const auto target_runtime_index = active.target_runtime_index;
    auto& target = run.targets[target_runtime_index];
    if (const auto mocks = run.mock_calls_by_thread.find(thread_identity); mocks != run.mock_calls_by_thread.end()) {
        const auto has_incomplete_mock = std::ranges::any_of(mocks->second, [&](const ActiveMockCall& call) {
            return call.owner_invocation_id == active.invocation_id;
        });
        if (has_incomplete_mock) {
            mark_invocation_unsupported(
                active,
                diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                           "A direct callee did not return to its recorded call boundary before the target returned.",
                           "Record a normal returning call or remove the non-returning/exceptional dependency."));
            std::erase_if(mocks->second,
                          [&](const ActiveMockCall& call) { return call.owner_invocation_id == active.invocation_id; });
            if (mocks->second.empty())
                run.mock_calls_by_thread.erase(mocks);
        }
    }
    const auto& position = thread_view.GetPosition();
    active.snapshot.completion_position = {static_cast<std::uint64_t>(position.Sequence),
                                           static_cast<std::uint64_t>(position.Steps)};
    if (target.abi_plan->returns_pointer) {
        const auto address = thread_view.GetBasicReturnValue();
        if (address == 0U) {
            active.snapshot.expected_return = core::SnapshotValue{
                .kind = core::SnapshotValueKind::null_pointer,
                .type_fingerprint = target.abi_plan->return_fingerprint,
            };
        } else if (const auto normalized =
                       normalize_observed_pointer(active, address, target.abi_plan->return_pointee_size)) {
            active.snapshot.expected_return = core::SnapshotValue{
                .kind = core::SnapshotValueKind::object_pointer,
                .type_fingerprint = target.abi_plan->return_fingerprint,
                .object = *normalized,
            };
        } else {
            mark_invocation_unsupported(
                active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "The target returned a pointer outside every captured argument/global object.",
                                   "Return a modeled input pointer or add a stable object root before regenerating."));
        }
    } else if (active.snapshot.expected_return) {
        const auto return_bits =
            target.abi_plan->returns_float
                ? static_cast<std::uint64_t>(
                      static_cast<CROSS_PLATFORM_CONTEXT>(thread_view.GetCrossPlatformContext()).Amd64Context.Xmm0.Low)
                : thread_view.GetBasicReturnValue();
        active.snapshot.expected_return->bytes = integer_bytes(return_bits, target.abi_plan->return_size);
    }
    for (std::size_t argument = 0U; argument < target.abi_plan->output_memory_ranges.size(); ++argument) {
        for (const auto& range : target.abi_plan->output_memory_ranges[argument]) {
            if (argument >= active.pointer_root_addresses.size()) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                       "A target output range has no valid pointer argument root.",
                                       "Regenerate from a returning invocation with a bounded scalar pointer root."));
                continue;
            }
            const auto offset = resolve_snapshot_range_offset(range, active.snapshot.arguments);
            if (!offset) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A dynamic argument output index is negative, overflowing, or out of bounds.",
                                       "Use a nonnegative bounded index into the captured argument object."));
                continue;
            }
            const auto address = resolve_trace_memory_address(memory_view, active.pointer_root_addresses[argument],
                                                              range.pointer_path, *offset);
            if (!address) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A target output path is null or unreadable at the return boundary.",
                                       "Select a trace with complete readable memory for every nested output path."));
                continue;
            }
            std::vector<std::uint8_t> bytes(range.size);
            const auto read = memory_view.query_buffer(*address, TTD::BufferView{bytes.data(), bytes.size()});
            if (read.Memory.Size != bytes.size()) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "TTD could not read every byte in a pointer-derived final output range.",
                                       "Select a trace with complete readable memory at the target return boundary."));
                continue;
            }
            active.snapshot.expected_outputs.push_back(core::SnapshotMemoryValue{
                .path =
                    make_snapshot_path(core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::function_argument,
                                                                .argument_index = static_cast<std::uint32_t>(argument)},
                                       range.pointer_path, *offset),
                .bytes = std::move(bytes),
            });
        }
    }
    for (const auto& global : target.abi_plan->global_memory) {
        if (global.relative_address > std::numeric_limits<std::uint64_t>::max() - target.module_base) {
            mark_invocation_unsupported(active,
                                        diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                                   "A module-global output has an invalid loaded image address.",
                                                   "Refresh the analyzed image identity and regenerate the snapshot."));
            continue;
        }
        for (const auto& range : global.output_ranges) {
            const auto root_address = target.module_base + global.relative_address;
            const auto offset = resolve_snapshot_range_offset(range, active.snapshot.arguments);
            if (!offset) {
                mark_invocation_unsupported(
                    active,
                    diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                               "A dynamic module-global output index is negative, overflowing, or out of bounds.",
                               "Use a nonnegative bounded index into the captured global object."));
                continue;
            }
            const auto address = resolve_trace_memory_address(memory_view, root_address, range.pointer_path, *offset);
            if (!address) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A module-global output path is null or unreadable at the return boundary.",
                                       "Select a trace with complete readable memory for every nested global output."));
                continue;
            }
            std::vector<std::uint8_t> bytes(range.size);
            const auto read = memory_view.query_buffer(*address, TTD::BufferView{bytes.data(), bytes.size()});
            if (read.Memory.Size != bytes.size()) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "TTD could not read every byte in a direct module-global final output range.",
                                       "Select a trace with complete module-global memory at the target return."));
                continue;
            }
            active.snapshot.expected_outputs.push_back(core::SnapshotMemoryValue{
                .path = make_snapshot_path(core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::module_global,
                                                                    .module = target.result.target.module,
                                                                    .relative_address = global.relative_address},
                                           range.pointer_path, *offset),
                .bytes = std::move(bytes),
            });
        }
    }
    // A second actor may change a global after a mocked call; do not emit the stale boundary value as a valid snapshot.
    validate_mock_effects_at_target_exit(active, target, memory_view);
    validate_input_memory_stability_at_target_exit(active, target, memory_view);
    if (active.snapshot.hermetic) {
        ObservedInvocationMemory observation{
            .target_runtime_index = target_runtime_index,
            .snapshot_index = target.snapshots.size(),
            .invocation_ordinal = active.snapshot.invocation_index,
            .thread_identity = thread_identity,
            .entry_position = active.snapshot.entry_position,
            .completion_position = active.snapshot.completion_position,
        };
        observation.ranges.reserve(active.snapshot.objects.size());
        for (const auto& object : active.snapshot.objects) {
            const auto trace_address = active.trace_object_addresses.find(object.object_id);
            if (trace_address != active.trace_object_addresses.end() && object.byte_size != 0U)
                observation.ranges.push_back(TraceMemoryRange{trace_address->second, object.byte_size});
        }
        run.observed_invocations.push_back(std::move(observation));
        target.snapshots.push_back(std::move(active.snapshot));
    } else {
        ++target.unsupported_invocations;
        target.result.diagnostics.insert(target.result.diagnostics.end(), active.snapshot.diagnostics.begin(),
                                         active.snapshot.diagnostics.end());
    }
    if (stack.empty())
        run.active_by_thread.erase(thread_identity);
}

/// Reads the Windows x64 return address left at RSP by an optimized indirect tail jump.
/// @param thread_view Callback-local thread state positioned at the indirect jump boundary.
/// @return Nonzero return PC at the current stack pointer, or no value if the boundary has no readable return slot.
[[nodiscard]] std::optional<std::uint64_t>
read_tail_jump_return_address(const TTD::Replay::IThreadView& thread_view) noexcept {
    const auto stack_pointer = static_cast<std::uint64_t>(thread_view.GetStackPointer());
    // Only the normal Windows x64 tail-call shape leaves the original caller PC at the current stack pointer.
    if (stack_pointer == 0U || stack_pointer > std::numeric_limits<std::uint64_t>::max() - sizeof(std::uint64_t))
        return std::nullopt;
    std::uint64_t return_address{};
    const auto read =
        thread_view.QueryMemoryBuffer(static_cast<TTD::GuestAddress>(stack_pointer),
                                      TTD::BufferView{std::addressof(return_address), sizeof(return_address)});
    if (read.Memory.Size != sizeof(return_address) || return_address == 0U)
        return std::nullopt;
    return return_address;
}

/// Creates one active snapshot frame from a call boundary or a proven returning tail-jump entry.
/// @param run Ordered replay state containing the request, target plans, and per-thread active frames.
/// @param target_runtime_index Index of the selected target whose entry was observed.
/// @param thread_identity TTD's stable identity for the callback thread.
/// @param return_address CALL fallthrough or the value read from RSP for a tail jump; missing values fail closed.
/// @param tail_jump True when the return PC came from the stack at an indirect-jump callback.
/// @param thread_view Callback-local register state containing the positional arguments at function entry.
/// @param memory_view Independent process-wide memory view used to capture modeled object roots.
/// @return No value; the target count, invocation frame, or unsupported diagnostic is updated in place.
void begin_target_invocation(ReplayRun& run, std::size_t target_runtime_index, std::uint32_t thread_identity,
                             std::optional<std::uint64_t> return_address, bool tail_jump,
                             const TTD::Replay::IThreadView& thread_view,
                             const SnapshotCallbackMemoryView& memory_view) {
    auto& target = run.targets[target_runtime_index];
    const auto limit = run.request->invocation_limit_per_target;
    if (limit != 0U && target.result.invocations_scanned >= limit)
        return;
    ++target.result.invocations_scanned;
    if (!target.abi_plan) {
        ++target.unsupported_invocations;
        return;
    }
    // Without a proven return boundary we cannot delimit memory effects or safely finish this frame later.
    if (!return_address || *return_address == 0U) {
        target.result.diagnostics.push_back(
            diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                       tail_jump ? "The TTD indirect-jump callback had no readable Windows x64 stack return address."
                                 : "The TTD call event did not provide a return address for this invocation.",
                       "Use a returning call or a standard Windows x64 tail-call sequence with a readable caller "
                       "return address."));
        ++target.unsupported_invocations;
        return;
    }

    std::vector<std::uint64_t> pointer_root_addresses;
    std::map<std::uint64_t, std::uint64_t> trace_object_addresses;
    auto snapshot =
        make_invocation_snapshot(run.request->targets[target.request_index], *target.abi_plan, thread_view, memory_view,
                                 target.next_invocation_index++, trace_identity(run.request->trace_path),
                                 target.module_base, pointer_root_addresses, trace_object_addresses);
    auto& active = run.active_by_thread[thread_identity];
    active.push_back(ActiveInvocation{.invocation_id = run.next_invocation_id++,
                                      .target_runtime_index = target_runtime_index,
                                      .return_address = *return_address,
                                      .snapshot = std::move(snapshot),
                                      .pointer_root_addresses = std::move(pointer_root_addresses),
                                      .trace_object_addresses = std::move(trace_object_addresses)});
}

/// Starts one audit frame for a target entry that was observed during the first extraction pass.
/// @param run Ordered replay state containing completed invocation observations and audit-local stacks.
/// @param target_runtime_index Index of the selected target whose entry was observed.
/// @param thread_identity TTD's stable identity for the callback thread.
/// @param return_address CALL fallthrough or the value read from RSP at an indirect tail-jump boundary.
/// @return No value; advances the matching snapshot ordinal and stores a frame only when the return boundary is usable.
void begin_audit_target_invocation(ReplayRun& run, std::size_t target_runtime_index, std::uint32_t thread_identity,
                                   std::optional<std::uint64_t> return_address) {
    auto& target = run.targets[target_runtime_index];
    if (!target.abi_plan)
        return;
    const auto existing_stack = run.audit_active_by_thread.find(thread_identity);
    if (existing_stack != run.audit_active_by_thread.end() &&
        std::ranges::any_of(existing_stack->second, [&](const ActiveAuditInvocation& active) {
            return active.target_runtime_index == target_runtime_index;
        }))
        return;
    // Only pairable entries consume an ordinal because the first pass assigns snapshot indices after validating return.
    if (!return_address || *return_address == 0U)
        return;
    auto& next_ordinal = run.audit_next_invocation_indices[target_runtime_index];
    const auto limit = run.request->invocation_limit_per_target;
    if (limit != 0U && next_ordinal >= limit)
        return;
    const auto invocation_ordinal = next_ordinal++;
    auto& stack = run.audit_active_by_thread[thread_identity];
    const auto observation = std::ranges::find_if(run.observed_invocations, [&](const auto& candidate) {
        return candidate.target_runtime_index == target_runtime_index &&
               candidate.invocation_ordinal == invocation_ordinal;
    });
    stack.push_back(ActiveAuditInvocation{
        .target_runtime_index = target_runtime_index,
        .return_address = *return_address,
        .observation_index =
            observation == run.observed_invocations.end()
                ? std::nullopt
                : std::optional<std::size_t>{static_cast<std::size_t>(observation - run.observed_invocations.begin())},
    });
}

/// Rebuilds selected function call stacks so the second pass can identify which snapshots are actively executing.
/// @param context Extraction state with first-pass observation ranges and audit-local active call stacks.
/// @param guest_instruction_address Address of the CALL or return instruction observed by TTD.
/// @param guest_fallthrough_instruction_address Non-null CALL fallthrough, or null for a return event.
/// @param thread_view Callback-local thread and current instruction state supplied by the Replay API.
void __fastcall audit_call_return_callback(std::uintptr_t context, TTD::GuestAddress guest_instruction_address,
                                           TTD::GuestAddress guest_fallthrough_instruction_address,
                                           const TTD::Replay::IThreadView* thread_view) noexcept {
    try {
        if (thread_view == nullptr)
            return;
        auto& run = *reinterpret_cast<ReplayRun*>(context);
        const auto thread_identity = static_cast<std::uint32_t>(thread_view->GetThreadInfo().UniqueId);
        const auto address = static_cast<std::uint64_t>(guest_instruction_address);
        if (guest_fallthrough_instruction_address != TTD::GuestAddress::Null) {
            if (const auto active_thread = run.audit_active_by_thread.find(thread_identity);
                active_thread != run.audit_active_by_thread.end()) {
                for (auto& active : active_thread->second) {
                    if (active.nested_call_depth_overflowed)
                        continue;
                    if (active.nested_call_depth == std::numeric_limits<std::size_t>::max()) {
                        active.nested_call_depth_overflowed = true;
                        continue;
                    }
                    // The audit must preserve target ancestry so equal recursive PCs do not shorten its time range.
                    ++active.nested_call_depth;
                }
            }
            const auto entry = run.entries.find(address);
            if (entry != run.entries.end())
                begin_audit_target_invocation(run, entry->second, thread_identity,
                                              static_cast<std::uint64_t>(guest_fallthrough_instruction_address));
            return;
        }
        const auto thread = run.audit_active_by_thread.find(thread_identity);
        if (thread == run.audit_active_by_thread.end())
            return;
        auto& stack = thread->second;
        std::optional<std::size_t> returning_index;
        for (std::size_t index = stack.size(); index > 0U; --index) {
            auto& active = stack[index - 1U];
            const bool owns_direct_return = !active.nested_call_depth_overflowed && active.nested_call_depth == 0U;
            if (!active.nested_call_depth_overflowed && active.nested_call_depth != 0U)
                --active.nested_call_depth;
            if (!returning_index && owns_direct_return && active.return_address == address)
                returning_index = index - 1U;
        }
        if (returning_index)
            stack.resize(*returning_index);
        if (stack.empty())
            run.audit_active_by_thread.erase(thread);
    } catch (...) {
        reinterpret_cast<ReplayRun*>(context)->callback_failed.store(true, std::memory_order_release);
    }
}

/// Tracks an indirect tail jump in the mutation-audit pass using the original caller return address on the stack.
/// @param context Extraction state with first-pass observations and audit-local active stacks.
/// @param target_address Indirect jump destination that may be a selected target function entry.
/// @param thread_view Callback-local registers, position, stack pointer, and memory supplied by TTD.
void __fastcall audit_indirect_jump_callback(std::uintptr_t context, TTD::GuestAddress target_address,
                                             const TTD::Replay::IThreadView* thread_view) noexcept {
    try {
        if (thread_view == nullptr)
            return;
        auto& run = *reinterpret_cast<ReplayRun*>(context);
        const auto entry = run.entries.find(static_cast<std::uint64_t>(target_address));
        if (entry == run.entries.end())
            return;
        const auto thread_identity = static_cast<std::uint32_t>(thread_view->GetThreadInfo().UniqueId);
        begin_audit_target_invocation(run, entry->second, thread_identity, read_tail_jump_return_address(*thread_view));
    } catch (...) {
        reinterpret_cast<ReplayRun*>(context)->callback_failed.store(true, std::memory_order_release);
    }
}

/// Audits writes that intersect captured objects while another trace thread owns the tested invocation.
/// @param context Ordered extraction state whose completed snapshots and observed ranges are stable.
/// @param result TTD write event address and extent, limited to exact ranges discovered during extraction.
/// @param thread_view Callback-local thread and position state supplied by the Replay API.
/// @return False to continue replay after recording an unsupported cross-thread mutation.
bool __fastcall concurrent_memory_write_callback(std::uintptr_t context,
                                                 const TTD::Replay::ICursorView::MemoryWatchpointResult& result,
                                                 const TTD::Replay::IThreadView* thread_view) noexcept {
    try {
        if (thread_view == nullptr)
            return false;
        if (result.AccessType != TTD::Replay::DataAccessType::Write)
            return false;
        auto& run = *reinterpret_cast<ReplayRun*>(context);
        const auto writer_thread = static_cast<std::uint32_t>(thread_view->GetThreadInfo().UniqueId);
        const auto write_address = static_cast<std::uint64_t>(result.Address);
        const auto write_size = static_cast<std::uint64_t>(result.Size);
        if (write_size == 0U)
            return false;
        const auto& position = thread_view->GetPosition();
        const core::SnapshotPosition write_position{static_cast<std::uint64_t>(position.Sequence),
                                                    static_cast<std::uint64_t>(position.Steps)};
        for (auto& observation : run.observed_invocations) {
            // Compare scheduler positions rather than relying on per-thread call stacks: a target can remain active
            // while another thread writes during a blocking helper, even when TTD omits a matching callback boundary.
            if (writer_thread == observation.thread_identity || write_position <= observation.entry_position ||
                write_position > observation.completion_position)
                continue;
            if (observation.concurrent_mutation)
                continue;
            const bool overlaps = std::ranges::any_of(observation.ranges, [&](const TraceMemoryRange& range) {
                return write_address < range.address ? range.address - write_address < write_size
                                                     : write_address - range.address < range.size;
            });
            if (overlaps)
                observation.concurrent_mutation = true;
        }
        return false;
    } catch (...) {
        reinterpret_cast<ReplayRun*>(context)->callback_failed.store(true, std::memory_order_release);
        return false;
    }
}

/// Normalizes one mock pointer argument only when it points into an object rooted by the target snapshot.
/// @param invocation Active target record containing argument and global object identities.
/// @param target Loaded module information for resolving module-global roots.
/// @param address Callback-local pointer value from the callee ABI register.
/// @param pointee_size Minimum pointee extent required by the analyzed callee prototype.
/// @return Stable arena object and interior offset, or no value when the pointer escapes modeled roots.
[[nodiscard]] std::optional<core::SnapshotObjectReference> normalize_mock_pointer(const ActiveInvocation& invocation,
                                                                                  const TargetRuntime& target,
                                                                                  std::uint64_t address,
                                                                                  std::uint32_t pointee_size) {
    static_cast<void>(target);
    for (const auto& object : invocation.snapshot.objects) {
        const auto traced = invocation.trace_object_addresses.find(object.object_id);
        if (traced == invocation.trace_object_addresses.end() || address < traced->second)
            continue;
        const auto offset = address - traced->second;
        if (offset > object.byte_size || pointee_size > object.byte_size - offset)
            continue;
        return core::SnapshotObjectReference{.object_id = object.object_id, .offset = offset};
    }
    return std::nullopt;
}

/// Starts a typed direct-callee mock for the currently active parent invocation, or a fail-closed opaque frame.
/// @param run Ordered replay state containing resolved same-image callee ABIs.
/// @param thread_identity TTD's stable identity for the callback thread.
/// @param callee_entry Loaded entry address reported by a TTD call callback or resolved from a tail-JMP plan.
/// @param return_address Exact caller fallthrough used to match this dynamic return.
/// @param thread_view Callback-scoped registers containing scalar callee arguments.
/// @param planned_tail_call Static tail-JMP site whose arguments were proven unchanged from target entry, or null for
/// an ordinary dynamic CALL.
void begin_mock_call(ReplayRun& run, std::uint32_t thread_identity, std::uint64_t callee_entry,
                     std::uint64_t return_address, const TTD::Replay::IThreadView& thread_view,
                     const SnapshotMockCallPlan* planned_tail_call = nullptr) {
    const auto active_thread = run.active_by_thread.find(thread_identity);
    if (active_thread == run.active_by_thread.end() || active_thread->second.empty())
        return;
    auto& owner = active_thread->second.back();
    const auto& owner_target = run.targets[owner.target_runtime_index];
    ActiveMockCall frame{.owner_invocation_id = owner.invocation_id,
                         .owner_target_runtime_index = owner.target_runtime_index,
                         .return_address = return_address,
                         .tail_call = planned_tail_call != nullptr};
    if (return_address == 0U) {
        mark_invocation_unsupported(
            owner, diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                              "The TTD call event did not provide a caller fallthrough for an external call.",
                              "Regenerate from a trace with a complete direct-call boundary."));
    } else if (const auto callee = owner_target.callees.find(callee_entry); callee != owner_target.callees.end()) {
        const auto context = static_cast<CROSS_PLATFORM_CONTEXT>(thread_view.GetCrossPlatformContext());
        frame.supported = true;
        frame.call.callee = callee->second.identity;
        frame.call.call_ordinal = static_cast<std::uint32_t>(owner.snapshot.mock_calls.size());
        frame.call.callee_occurrence = static_cast<std::uint32_t>(
            std::ranges::count_if(owner.snapshot.mock_calls, [&](const core::SnapshotMockCall& prior) {
                return prior.callee == callee->second.identity;
            }));
        const auto return_rva = return_address >= owner_target.module_base ? return_address - owner_target.module_base
                                                                           : std::numeric_limits<std::uint64_t>::max();
        const SnapshotMockCallPlan* matched_call_site{};
        if (planned_tail_call != nullptr) {
            if (planned_tail_call->tail_call && planned_tail_call->callee == callee->second.identity)
                matched_call_site = planned_tail_call;
            else {
                mark_invocation_unsupported(
                    owner, diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                                      "A prepared tail-JMP mock does not match its analyzed same-image callee.",
                                      "Refresh the tail-JMP target identity and regenerate the function snapshot."));
                frame.supported = false;
            }
        } else if (owner_target.abi_plan) {
            auto call_site =
                std::ranges::find_if(owner_target.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                    return !candidate.tail_call && candidate.return_rva == return_rva &&
                           candidate.callee == callee->second.identity;
                });
            if (call_site == owner_target.abi_plan->mock_calls.end()) {
                const auto first_for_callee =
                    std::ranges::find_if(owner_target.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                        return !candidate.tail_call && candidate.callee == callee->second.identity;
                    });
                const auto another_for_callee =
                    first_for_callee == owner_target.abi_plan->mock_calls.end()
                        ? owner_target.abi_plan->mock_calls.end()
                        : std::ranges::find_if(std::next(first_for_callee), owner_target.abi_plan->mock_calls.end(),
                                               [&](const SnapshotMockCallPlan& item) {
                                                   return !item.tail_call && item.callee == callee->second.identity;
                                               });
                // One same-callee direct CALL can be identified by its observed entry; repeated sites still require
                // exact fallthrough pairing so effects cannot be assigned to the wrong dynamic occurrence.
                if (first_for_callee != owner_target.abi_plan->mock_calls.end() &&
                    another_for_callee == owner_target.abi_plan->mock_calls.end())
                    call_site = first_for_callee;
            }
            if (call_site != owner_target.abi_plan->mock_calls.end())
                matched_call_site = std::addressof(*call_site);
            else if (!owner_target.abi_plan->global_memory.empty() ||
                     std::ranges::any_of(owner_target.abi_plan->pointer_object_sizes,
                                         [](std::uint64_t size) { return size != 0U; })) {
                mark_invocation_unsupported(
                    owner, diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                                      "A memory-target call did not match a unique analyzed callsite fallthrough.",
                                      "Regenerate from complete decoded direct-call instructions and matching TTD "
                                      "return positions."));
                frame.supported = false;
            }
        }
        if (matched_call_site != nullptr) {
            frame.call_site_rva = matched_call_site->call_site_rva;
            frame.effect_ranges_by_argument = matched_call_site->effects_by_argument;
            frame.effect_ranges_by_global = matched_call_site->effects_by_global;
        }
        frame.call.arguments.reserve(callee->second.abi.parameter_sizes.size());
        frame.pointer_argument_addresses.resize(callee->second.abi.parameter_sizes.size());
        for (std::size_t ordinal = 0U; ordinal < callee->second.abi.parameter_sizes.size(); ++ordinal) {
            const auto value = argument_register_value(context.Amd64Context, ordinal,
                                                       callee->second.abi.parameter_floating_point[ordinal]);
            auto pointee_size = ordinal < callee->second.abi.pointer_pointee_sizes.size()
                                    ? callee->second.abi.pointer_pointee_sizes[ordinal]
                                    : 0U;
            const bool pcode_proven_pointer =
                matched_call_site && std::ranges::find(matched_call_site->pcode_proven_pointer_arguments,
                                                       static_cast<std::uint32_t>(ordinal)) !=
                                         matched_call_site->pcode_proven_pointer_arguments.end();
            if (pointee_size == 0U && pcode_proven_pointer) {
                // The callee prototype may call an address-shaped parameter an integer; callsite provenance proves
                // that this dynamic register value aliases a captured root, so normalize one byte to that object.
                pointee_size = 1U;
            }
            if (pointee_size == 0U) {
                frame.call.arguments.push_back(core::SnapshotValue{
                    .kind = core::SnapshotValueKind::scalar,
                    .type_fingerprint = callee->second.abi.parameter_fingerprints[ordinal],
                    .bytes = integer_bytes(value, callee->second.abi.parameter_sizes[ordinal]),
                });
                continue;
            }
            frame.pointer_argument_addresses[ordinal] = value;
            if (value == 0U) {
                frame.call.arguments.push_back(core::SnapshotValue{
                    .kind = core::SnapshotValueKind::null_pointer,
                    .type_fingerprint = callee->second.abi.parameter_fingerprints[ordinal],
                });
                if (frame.effect_ranges_by_argument.contains(static_cast<std::uint32_t>(ordinal))) {
                    mark_invocation_unsupported(
                        owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                          "A mock call has caller-observed effects through a null pointer argument.",
                                          "Select a trace invocation with a non-null modeled object pointer."));
                    frame.supported = false;
                }
                continue;
            }
            const auto normalized = normalize_mock_pointer(owner, owner_target, value, pointee_size);
            if (!normalized) {
                mark_invocation_unsupported(
                    owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                      "A direct mock receives a pointer outside every modeled argument/global object.",
                                      "Pass a pointer rooted in a captured function argument or supported module "
                                      "global, then regenerate the snapshot."));
                frame.supported = false;
                continue;
            }
            frame.call.arguments.push_back(core::SnapshotValue{
                .kind = core::SnapshotValueKind::object_pointer,
                .type_fingerprint = callee->second.abi.parameter_fingerprints[ordinal],
                .object = *normalized,
            });
            if (!frame.call_site_rva) {
                const auto object =
                    std::ranges::find(owner.snapshot.objects, normalized->object_id, &core::SnapshotObject::object_id);
                if (object != owner.snapshot.objects.end())
                    object->aliases.push_back(core::SnapshotMemoryPath{
                        .root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::mock_argument,
                                                         .call_ordinal = frame.call.call_ordinal,
                                                         .call_argument_index = static_cast<std::uint32_t>(ordinal)},
                        .byte_offset = normalized->offset});
            }
        }
        frame.abi = callee->second.abi;
    } else {
        mark_invocation_unsupported(
            owner,
            diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                       "A call executed inside the target has no analyzed same-image scalar callee identity.",
                       "Refresh the callee prototype and use a direct Windows x64 call with a supported scalar ABI."));
    }
    run.mock_calls_by_thread[thread_identity].push_back(std::move(frame));
}

/// Prepares a terminal tail-JMP mock from the owning target's entry registers before TTD loses the callee arguments.
/// @param run Ordered replay state containing validated tail-JMP plans and active target frames.
/// @param target_runtime_index Runtime target whose terminal transfer is represented by this mock.
/// @param thread_identity TTD's stable trace thread identity for the active target.
/// @param thread_view Callback-local entry register state; proof requires the tail callee's positional inputs to match
/// the target's unchanged entry registers.
/// @post Adds one pending mock frame that is completed at the owning target's original caller return boundary.
void begin_terminal_tail_mock(ReplayRun& run, std::size_t target_runtime_index, std::uint32_t thread_identity,
                              const TTD::Replay::IThreadView& thread_view) {
    const auto active_thread = run.active_by_thread.find(thread_identity);
    if (active_thread == run.active_by_thread.end() || active_thread->second.empty())
        return;
    auto& owner = active_thread->second.back();
    if (owner.target_runtime_index != target_runtime_index)
        return;
    const auto& target = run.targets[target_runtime_index];
    if (!target.abi_plan)
        return;
    const auto tail_call = std::ranges::find_if(
        target.abi_plan->mock_calls, [](const SnapshotMockCallPlan& candidate) { return candidate.tail_call; });
    if (tail_call == target.abi_plan->mock_calls.end())
        return;
    if (tail_call->callee.relative_entry >= target.module_size ||
        tail_call->callee.relative_entry > std::numeric_limits<std::uint64_t>::max() - target.module_base) {
        mark_invocation_unsupported(
            owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                              "A terminal tail-JMP callee entry lies outside the loaded target module.",
                              "Refresh the analyzed same-image callee identity and regenerate the snapshot."));
        return;
    }
    // Direct JMP has no TTD call event, so the tail mock shares the target's verified caller return PC.
    begin_mock_call(run, thread_identity, target.module_base + tail_call->callee.relative_entry, owner.return_address,
                    thread_view, std::addressof(*tail_call));
}

/// Counts a TTD call as a descendant of every target and mock frame already open on the current thread.
/// @param run Ordered replay state containing active target frames, pending mocks, and their owners.
/// @param thread_identity TTD's stable identity for the thread reporting this call.
/// @post Advances every open descendant depth; an unrepresentable depth marks its owner unsupported and fail-closed.
void observe_nested_call(ReplayRun& run, std::uint32_t thread_identity) {
    if (const auto active = run.active_by_thread.find(thread_identity); active != run.active_by_thread.end()) {
        for (auto& invocation : active->second) {
            if (invocation.nested_call_depth_overflowed)
                continue;
            if (invocation.nested_call_depth == std::numeric_limits<std::size_t>::max()) {
                invocation.nested_call_depth_overflowed = true;
                mark_invocation_unsupported(
                    invocation,
                    diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                               "The nested TTD call depth exceeded the replay counter's representable range.",
                               "Reduce pathological call nesting or regenerate from a trace with bounded recursion."));
                continue;
            }
            // A target remains an ancestor while any synchronous call beneath it is still executing.
            ++invocation.nested_call_depth;
        }
    }
    const auto thread = run.mock_calls_by_thread.find(thread_identity);
    if (thread == run.mock_calls_by_thread.end())
        return;
    for (auto& frame : thread->second) {
        if (frame.nested_call_depth_overflowed)
            continue;
        if (frame.nested_call_depth == std::numeric_limits<std::size_t>::max()) {
            frame.nested_call_depth_overflowed = true;
            if (auto* owner = find_active_invocation(run, thread_identity, frame.owner_invocation_id); owner != nullptr)
                mark_invocation_unsupported(
                    *owner,
                    diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                               "The nested TTD call depth exceeded the replay counter's representable range.",
                               "Reduce pathological call nesting or regenerate from a trace with bounded recursion."));
            continue;
        }
        // Count calls before callback routing can classify their bodies as opaque or recursive and return early.
        ++frame.nested_call_depth;
    }
}

/// Completes a mock only when its own RET arrives with no descendant calls still open.
/// @param run Ordered replay state containing active mock and function invocation stacks.
/// @param thread_identity TTD's stable identity for the callback thread.
/// @param return_address Address reported by the TTD return event.
/// @param thread_view Callback-scoped return register state for the finished callee.
/// @param memory_view Independent process-wide memory cursor at the callee return boundary.
/// @param required_tail_owner Invocation identity when finishing a terminal tail-JMP before its target frame closes;
/// null preserves ordinary dynamic CALL return handling.
/// @post A matching direct-frame return is attached to its owner; child returns only reduce pending nesting depth.
void finish_mock_call(ReplayRun& run, std::uint32_t thread_identity, std::uint64_t return_address,
                      const TTD::Replay::IThreadView& thread_view, const SnapshotCallbackMemoryView& memory_view,
                      std::optional<std::uint64_t> required_tail_owner = std::nullopt) {
    const auto thread = run.mock_calls_by_thread.find(thread_identity);
    if (thread == run.mock_calls_by_thread.end() || thread->second.empty())
        return;
    auto& pending_calls = thread->second;
    if (required_tail_owner) {
        const auto& tail_frame = pending_calls.back();
        // The terminal callee and tested target share one RET address; finish only that proven tail mock before
        // completing its owner, without consuming depth owed by enclosing ordinary CALL frames.
        if (!tail_frame.tail_call || tail_frame.owner_invocation_id != *required_tail_owner ||
            tail_frame.nested_call_depth_overflowed || tail_frame.nested_call_depth != 0U ||
            tail_frame.return_address != return_address)
            return;
    } else {
        const bool top_frame_owns_this_return =
            !pending_calls.back().nested_call_depth_overflowed && pending_calls.back().nested_call_depth == 0U;
        for (auto& pending : pending_calls)
            if (!pending.nested_call_depth_overflowed && pending.nested_call_depth != 0U)
                --pending.nested_call_depth;
        // Recursive frames can return to the same static PC. Only a frame already at depth zero before this RET owns
        // it.
        if (!top_frame_owns_this_return || pending_calls.back().return_address != return_address)
            return;
    }
    auto frame = std::move(thread->second.back());
    thread->second.pop_back();
    if (thread->second.empty())
        run.mock_calls_by_thread.erase(thread);
    if (!frame.supported)
        return;
    auto* owner = find_active_invocation(run, thread_identity, frame.owner_invocation_id);
    if (owner == nullptr)
        return;
    const auto& owner_target = run.targets[frame.owner_target_runtime_index];
    // This raw trace address is retained for diagnostics only; test dispatch still matches stable callee identity and
    // invocation-local order so ASLR and regenerated instruction layouts cannot affect replay.
    if (frame.call_site_rva &&
        *frame.call_site_rva <= std::numeric_limits<std::uint64_t>::max() - owner_target.module_base)
        frame.call.diagnostic_callsite_address = owner_target.module_base + *frame.call_site_rva;
    if (!frame.abi.returns_void) {
        const auto return_context = static_cast<CROSS_PLATFORM_CONTEXT>(thread_view.GetCrossPlatformContext());
        const auto value = frame.abi.returns_float ? static_cast<std::uint64_t>(return_context.Amd64Context.Xmm0.Low)
                                                   : thread_view.GetBasicReturnValue();
        if (frame.abi.returns_pointer) {
            if (value == 0U) {
                frame.call.result = core::SnapshotValue{
                    .kind = core::SnapshotValueKind::null_pointer,
                    .type_fingerprint = frame.abi.return_fingerprint,
                };
            } else if (const auto normalized =
                           normalize_observed_pointer(*owner, value, frame.abi.return_pointee_size)) {
                frame.call.result = core::SnapshotValue{
                    .kind = core::SnapshotValueKind::object_pointer,
                    .type_fingerprint = frame.abi.return_fingerprint,
                    .object = *normalized,
                };
            } else {
                mark_invocation_unsupported(
                    *owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A mock returned a pointer outside every object captured for its caller.",
                                       "Return an argument/global-backed pointer or add the missing object path and "
                                       "regenerate the caller snapshot."));
                return;
            }
        } else {
            frame.call.result = core::SnapshotValue{
                .kind = core::SnapshotValueKind::scalar,
                .type_fingerprint = frame.abi.return_fingerprint,
                .bytes = integer_bytes(value, frame.abi.return_size),
            };
        }
    }
    for (const auto& [argument, ranges] : frame.effect_ranges_by_argument) {
        if (argument >= frame.pointer_argument_addresses.size() || frame.pointer_argument_addresses[argument] == 0U) {
            mark_invocation_unsupported(
                *owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "A modeled mock memory effect has no non-null caller pointer value.",
                                   "Regenerate after refreshing the callee ABI and caller pointer provenance."));
            return;
        }
        for (const auto& range : ranges) {
            const auto offset = resolve_snapshot_range_offset(range, owner->snapshot.arguments);
            if (!offset) {
                mark_invocation_unsupported(
                    *owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A dynamic mock effect index is negative, overflowing, or out of bounds.",
                                       "Use a nonnegative bounded index into the modeled mock pointer argument."));
                return;
            }
            const auto address = frame.pointer_argument_addresses[argument];
            if (address > std::numeric_limits<std::uint64_t>::max() - *offset) {
                mark_invocation_unsupported(
                    *owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                       "A mock effect range overflows its callback-local pointer value.",
                                       "Regenerate from a valid bounded object pointer."));
                return;
            }
            std::vector<std::uint8_t> bytes(range.size);
            const auto read = memory_view.query_buffer(address + *offset, TTD::BufferView{bytes.data(), bytes.size()});
            if (read.Memory.Size != bytes.size()) {
                mark_invocation_unsupported(
                    *owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "TTD could not read every byte in a caller-observed mock effect range.",
                                       "Select a trace with complete readable pointee memory at the call return."));
                return;
            }
            frame.call.effects.push_back(core::SnapshotMemoryValue{
                .path =
                    core::SnapshotMemoryPath{.root =
                                                 core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::mock_argument,
                                                                          .call_ordinal = frame.call.call_ordinal,
                                                                          .call_argument_index = argument},
                                             .byte_offset = *offset},
                .bytes = std::move(bytes),
            });
        }
    }
    for (const auto& [relative_address, ranges] : frame.effect_ranges_by_global) {
        if (relative_address >= owner_target.module_size ||
            relative_address > std::numeric_limits<std::uint64_t>::max() - owner_target.module_base) {
            mark_invocation_unsupported(
                *owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                   "A modeled mock global effect has no valid loaded module-relative root.",
                                   "Refresh the analyzed image identity and regenerate the snapshot."));
            return;
        }
        const auto root_address = owner_target.module_base + relative_address;
        for (const auto& range : ranges) {
            const auto offset = resolve_snapshot_range_offset(range, owner->snapshot.arguments);
            if (!offset) {
                mark_invocation_unsupported(
                    *owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A dynamic mock global effect index is negative, overflowing, or out of bounds.",
                                       "Use a nonnegative bounded index into the modeled global object."));
                return;
            }
            const auto address = resolve_trace_memory_address(memory_view, root_address, range.pointer_path, *offset);
            if (!address) {
                mark_invocation_unsupported(
                    *owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A caller-observed mock global path is null or unreadable at the call return.",
                                       "Select a trace with complete global memory at the modeled mock boundary."));
                return;
            }
            std::vector<std::uint8_t> bytes(range.size);
            const auto read = memory_view.query_buffer(*address, TTD::BufferView{bytes.data(), bytes.size()});
            if (read.Memory.Size != bytes.size()) {
                mark_invocation_unsupported(
                    *owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "TTD could not read every byte in a caller-observed mock global effect.",
                                       "Select a trace with complete module-global memory at the call return."));
                return;
            }
            frame.call.effects.push_back(core::SnapshotMemoryValue{
                .path = make_snapshot_path(core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::module_global,
                                                                    .module = owner_target.result.target.module,
                                                                    .relative_address = relative_address},
                                           range.pointer_path, *offset),
                .bytes = std::move(bytes),
            });
        }
    }
    owner->snapshot.mock_calls.push_back(std::move(frame.call));
}

/// Withholds a target frame whose control flow was replaced by an unmodeled tail call.
/// @param run Ordered replay state containing the current thread's active target frames.
/// @param thread_identity TTD's stable identity for the callback thread.
/// @return No value; the replaced frame is discarded with an explicit unsupported-completion diagnostic.
void discard_tail_called_target(ReplayRun& run, std::uint32_t thread_identity) {
    const auto thread = run.active_by_thread.find(thread_identity);
    if (thread == run.active_by_thread.end() || thread->second.empty())
        return;
    auto invocation = std::move(thread->second.back());
    thread->second.pop_back();
    auto& target = run.targets[invocation.target_runtime_index];
    mark_invocation_unsupported(
        invocation,
        diagnostic(core::SnapshotDiagnosticCode::unsupported_completion,
                   "An indirect tail jump replaced an active target without a modeled call boundary.",
                   "Capture the tail-jump destination separately or represent the caller's indirect dependency "
                   "before generating its snapshot."));
    ++target.unsupported_invocations;
    target.result.diagnostics.insert(target.result.diagnostics.end(), invocation.snapshot.diagnostics.begin(),
                                     invocation.snapshot.diagnostics.end());
    if (thread->second.empty())
        run.active_by_thread.erase(thread);
}

/// Observes call and return boundaries, keeping registers callback-local and querying memory on an isolated cursor.
/// @param context Ordered replay state shared by TTD callbacks for this extraction task.
/// @param guest_instruction_address Called-to address or return PC supplied by the TTD call/return callback.
/// @param guest_fallthrough_instruction_address Non-null CALL fallthrough, or null for a return event.
/// @param thread_view Callback-local registers, memory, and position supplied by the Replay API.
void __fastcall call_return_callback(std::uintptr_t context, TTD::GuestAddress guest_instruction_address,
                                     TTD::GuestAddress guest_fallthrough_instruction_address,
                                     TTD::Replay::IThreadView const* thread_view) noexcept {
    try {
        auto& run = *reinterpret_cast<ReplayRun*>(context);
        if (thread_view == nullptr)
            return;
        if (run.memory_cursor == nullptr)
            throw std::runtime_error("The process-wide TTD snapshot memory cursor is unavailable.");
        // Reposition only the dedicated memory cursor; mutating the cursor driving ReplayForward would invalidate
        // scheduler order and callback state.
        SnapshotCallbackMemoryView memory_view{*run.memory_cursor, *thread_view};
        const auto thread_identity = static_cast<std::uint32_t>(thread_view->GetThreadInfo().UniqueId);
        const auto address = static_cast<std::uint64_t>(guest_instruction_address);
        if (guest_fallthrough_instruction_address != TTD::GuestAddress::Null) {
            // Update the dynamic ancestry before recursive-target and opaque-callee paths can return early.
            observe_nested_call(run, thread_identity);
            const auto entry = run.entries.find(address);
            const auto active_thread = run.active_by_thread.find(thread_identity);
            const bool has_active_target =
                active_thread != run.active_by_thread.end() && !active_thread->second.empty();
            const bool recursive_target_event =
                entry != run.entries.end() && has_active_target &&
                std::ranges::any_of(active_thread->second, [&](const ActiveInvocation& invocation) {
                    return invocation.target_runtime_index == entry->second;
                });
            const auto mock_thread = run.mock_calls_by_thread.find(thread_identity);
            const bool inside_opaque_callee = mock_thread != run.mock_calls_by_thread.end() &&
                                              !mock_thread->second.empty() &&
                                              (!has_active_target || mock_thread->second.back().owner_invocation_id ==
                                                                         active_thread->second.back().invocation_id);
            // Opaque callee internals do not belong to the caller's effect model. A selected target nested inside
            // that callee is still recorded as its own invocation, without attaching the callee's private call to
            // the suspended parent snapshot.
            if (inside_opaque_callee && entry == run.entries.end())
                return;
            // Re-entering a scalar target stays inside the same isolated C++ call; there is no external mock record
            // and no independent root snapshot for a recursive frame.
            if (recursive_target_event)
                return;
            if (has_active_target && !inside_opaque_callee) {
                begin_mock_call(run, thread_identity, address,
                                static_cast<std::uint64_t>(guest_fallthrough_instruction_address), *thread_view);
            }
            if (entry == run.entries.end())
                return;
            begin_target_invocation(run, entry->second, thread_identity,
                                    static_cast<std::uint64_t>(guest_fallthrough_instruction_address), false,
                                    *thread_view, memory_view);
            begin_terminal_tail_mock(run, entry->second, thread_identity, *thread_view);
            return;
        }

        const auto active_thread = run.active_by_thread.find(thread_identity);
        if (active_thread != run.active_by_thread.end()) {
            auto& invocations = active_thread->second;
            std::optional<std::size_t> completing_index;
            for (std::size_t index = invocations.size(); index > 0U; --index) {
                auto& invocation = invocations[index - 1U];
                const bool owns_direct_return =
                    !invocation.nested_call_depth_overflowed && invocation.nested_call_depth == 0U;
                if (!invocation.nested_call_depth_overflowed && invocation.nested_call_depth != 0U)
                    --invocation.nested_call_depth;
                // Keep unwinding every ancestor's depth even when a nested target owns this return address.
                if (!completing_index && owns_direct_return && invocation.return_address == address)
                    completing_index = index - 1U;
            }
            if (completing_index) {
                const auto owner_invocation_id = invocations[*completing_index].invocation_id;
                finish_mock_call(run, thread_identity, address, *thread_view, memory_view, owner_invocation_id);
                complete_invocation(run, thread_identity, *completing_index, *thread_view, memory_view);
            }
        }
        // A tested target called by another target closes both nested records at the same caller fallthrough.
        finish_mock_call(run, thread_identity, address, *thread_view, memory_view);
    } catch (...) {
        reinterpret_cast<ReplayRun*>(context)->callback_failed.store(true, std::memory_order_release);
    }
}

/// Starts snapshots for selected functions entered by an optimized indirect tail jump.
/// @param context Ordered replay state shared by TTD callbacks for this extraction task.
/// @param target_address Destination address reported for the indirect jump.
/// @param thread_view Callback-local arguments, stack pointer, position, and memory supplied by TTD.
void __fastcall indirect_jump_callback(std::uintptr_t context, TTD::GuestAddress target_address,
                                       const TTD::Replay::IThreadView* thread_view) noexcept {
    try {
        if (thread_view == nullptr)
            return;
        auto& run = *reinterpret_cast<ReplayRun*>(context);
        const auto entry = run.entries.find(static_cast<std::uint64_t>(target_address));
        if (entry == run.entries.end())
            return;
        if (run.memory_cursor == nullptr)
            throw std::runtime_error("The process-wide TTD snapshot memory cursor is unavailable.");
        const auto thread_identity = static_cast<std::uint32_t>(thread_view->GetThreadInfo().UniqueId);
        const auto active_thread = run.active_by_thread.find(thread_identity);
        const bool has_active_target = active_thread != run.active_by_thread.end() && !active_thread->second.empty();
        const bool recursive_target_event =
            has_active_target && std::ranges::any_of(active_thread->second, [&](const ActiveInvocation& invocation) {
                return invocation.target_runtime_index == entry->second;
            });
        // The ordinary CALL/RET handler already owns recursive entries, so a matching JMP is not a new invocation.
        if (recursive_target_event)
            return;
        const auto mock_thread = run.mock_calls_by_thread.find(thread_identity);
        const bool inside_opaque_callee = mock_thread != run.mock_calls_by_thread.end() &&
                                          !mock_thread->second.empty() &&
                                          (!has_active_target || mock_thread->second.back().owner_invocation_id ==
                                                                     active_thread->second.back().invocation_id);
        // A selected destination inside a modeled caller's own indirect tail call can still be captured, but the
        // caller frame has no separately observable return boundary and must not be emitted as a valid snapshot.
        if (has_active_target && !inside_opaque_callee)
            discard_tail_called_target(run, thread_identity);

        SnapshotCallbackMemoryView memory_view{*run.memory_cursor, *thread_view};
        begin_target_invocation(run, entry->second, thread_identity, read_tail_jump_return_address(*thread_view), true,
                                *thread_view, memory_view);
        begin_terminal_tail_mock(run, entry->second, thread_identity, *thread_view);
    } catch (...) {
        reinterpret_cast<ReplayRun*>(context)->callback_failed.store(true, std::memory_order_release);
    }
}

/// Records replay progress and interrupts the sequential pass at a scheduler boundary when cancellation is observed.
/// @param context Opaque pointer to the active replay run installed as TTD callback context.
/// @param position Latest TTD scheduler position used for progress and boundary reporting.
/// @post Updates the run's progress and cancellation atomics; requests a replay cancellation on either stop source.
void __stdcall progress_callback(std::uintptr_t context, TTD::Replay::Position const& position) noexcept {
    auto& run = *reinterpret_cast<ReplayRun*>(context);
    run.latest_progress = {static_cast<std::uint64_t>(position.Sequence), static_cast<std::uint64_t>(position.Steps)};
    if (run.task_cancellation.stop_requested() || run.operation_cancellation.stop_requested()) {
        run.cancellation_observed.store(true, std::memory_order_release);
        if (run.cursor != nullptr)
            run.cursor->InterruptReplay();
    }
}

/// Resolves each target module by basename and registers its loaded RVA entry and decoded return PCs.
/// @param run Replay request whose target identities and ABI proofs are being initialized.
/// @param engine Active TTD view used to resolve loaded module ranges and image-relative entries.
/// @return Success after every target has a stable runtime identity; individual unsupported ABIs remain per-target
/// diagnostics.
[[nodiscard]] core::Result<void> resolve_targets(ReplayRun& run, TTD::Replay::IReplayEngineView& engine) {
    std::unordered_map<std::string, std::vector<std::pair<std::uint64_t, std::uint64_t>>> modules;
    for (std::size_t index = 0; index < engine.GetModuleCount(); ++index) {
        const auto& module = engine.GetModuleList()[index];
        const std::string name{
            std::filesystem::path{std::wstring{module.pName, module.NameLength}}.filename().string()};
        modules[module_identity(name)].push_back(
            {static_cast<std::uint64_t>(module.Address), static_cast<std::uint64_t>(module.Size)});
    }
    for (std::size_t index = 0; index < run.request->targets.size(); ++index) {
        const auto& request_target = run.request->targets[index];
        TargetRuntime target;
        target.request_index = index;
        target.result.target = request_target.identity;
        const auto module = modules.find(module_identity(request_target.identity.module));
        if (module == modules.end() || module->second.size() != 1U ||
            request_target.identity.relative_entry >= module->second.front().second ||
            request_target.identity.relative_entry >
                std::numeric_limits<std::uint64_t>::max() - module->second.front().first) {
            target.result.status = core::contracts::TraceTestSnapshotTargetStatus::failed;
            target.result.diagnostics.push_back(diagnostic(
                core::SnapshotDiagnosticCode::ambiguous_call,
                module == modules.end()
                    ? "The target module is not loaded in the selected trace."
                    : "The target module identity is ambiguous or its RVA is outside the loaded image.",
                "Select a trace containing exactly one matching module and refresh the analyzed function identity."));
            run.targets.push_back(std::move(target));
            continue;
        }
        target.result.status = core::contracts::TraceTestSnapshotTargetStatus::no_invocations;
        target.module_base = module->second.front().first;
        target.module_size = module->second.front().second;
        target.absolute_entry = target.module_base + request_target.identity.relative_entry;
        auto plan = validate_scalar_abi(request_target, target.module_size);
        if (plan) {
            target.abi_plan = std::move(*plan);
            if (target.abi_plan->inferred_parameter_storage_count > 0U || target.abi_plan->inferred_return_storage ||
                target.abi_plan->inferred_pcode_pointer_root_count > 0U ||
                target.abi_plan->inferred_pcode_mock_pointer_argument_count > 0U ||
                target.abi_plan->inferred_opaque_pointer_return) {
                // This bounded debug record shows inferred ABI locations and p-code-proven address roots/returns
                // without exporting target identity, source text, or invocation argument values.
                recode::runtime::telemetry::log(
                    recode::runtime::telemetry::Severity::debug, "trace_test_snapshot",
                    "Inferred Windows x64 snapshot ABI facts for a recovered function signature",
                    std::array{
                        recode::runtime::telemetry::Field{
                            "recode.trace_test_snapshot.inferred_parameter_storage_count",
                            static_cast<std::int64_t>(target.abi_plan->inferred_parameter_storage_count)},
                        recode::runtime::telemetry::Field{"recode.trace_test_snapshot.inferred_return_storage",
                                                          target.abi_plan->inferred_return_storage},
                        recode::runtime::telemetry::Field{
                            "recode.trace_test_snapshot.inferred_pcode_pointer_root_count",
                            static_cast<std::int64_t>(target.abi_plan->inferred_pcode_pointer_root_count)},
                        recode::runtime::telemetry::Field{
                            "recode.trace_test_snapshot.inferred_pcode_mock_pointer_argument_count",
                            static_cast<std::int64_t>(target.abi_plan->inferred_pcode_mock_pointer_argument_count)},
                        recode::runtime::telemetry::Field{"recode.trace_test_snapshot.inferred_opaque_pointer_return",
                                                          target.abi_plan->inferred_opaque_pointer_return}});
            }
        } else {
            target.unsupported_reason = std::move(plan.error());
        }
        std::uint64_t inferred_callee_parameter_storage_count{};
        std::uint64_t inferred_callee_return_storage_count{};
        for (const auto& callee : request_target.call_targets) {
            if (module_identity(callee.identity.module) != module_identity(request_target.identity.module) ||
                callee.identity.relative_entry >= target.module_size ||
                callee.identity.relative_entry > std::numeric_limits<std::uint64_t>::max() - target.module_base)
                continue;
            auto callee_abi = validate_scalar_callee_abi(request_target, callee);
            if (!callee_abi)
                continue;
            inferred_callee_parameter_storage_count += callee_abi->inferred_parameter_storage_count;
            inferred_callee_return_storage_count += callee_abi->inferred_return_storage ? 1U : 0U;
            target.callees.emplace(target.module_base + callee.identity.relative_entry,
                                   ResolvedCallee{callee.identity, std::move(*callee_abi)});
        }
        if (inferred_callee_parameter_storage_count > 0U || inferred_callee_return_storage_count > 0U) {
            // Summarize recovered direct-callee ABI facts without adding callee identities or values to telemetry.
            recode::runtime::telemetry::log(
                recode::runtime::telemetry::Severity::debug, "trace_test_snapshot",
                "Inferred Windows x64 ABI locations for recovered direct callees",
                std::array{recode::runtime::telemetry::Field{
                               "recode.trace_test_snapshot.inferred_callee_parameter_count",
                               static_cast<std::int64_t>(inferred_callee_parameter_storage_count)},
                           recode::runtime::telemetry::Field{
                               "recode.trace_test_snapshot.inferred_callee_return_count",
                               static_cast<std::int64_t>(inferred_callee_return_storage_count)}});
        }
        if (!run.entries.emplace(target.absolute_entry, run.targets.size()).second) {
            target.result.status = core::contracts::TraceTestSnapshotTargetStatus::failed;
            target.result.diagnostics.push_back(
                diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                           "More than one requested target maps to the same loaded trace entry.",
                           "Submit each module-relative function identity only once per snapshot operation."));
            run.targets.push_back(std::move(target));
            continue;
        }
        if (target.unsupported_reason)
            target.result.diagnostics.push_back(*target.unsupported_reason);
        run.targets.push_back(std::move(target));
    }
    return {};
}

/// Appends exact-length integer bytes to an atomic same-directory file and refuses to replace existing snapshots.
[[nodiscard]] core::Result<void> write_snapshot_atomically(const std::filesystem::path& directory,
                                                           const std::filesystem::path& filename,
                                                           std::string_view contents) {
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Snapshot destination directory could not be created.",
                                                 "Verify the generated test project is writable."));
    static std::atomic_uint64_t temporary_sequence{};
    std::filesystem::path temporary;
    HANDLE file = INVALID_HANDLE_VALUE;
    for (unsigned attempt = 0; attempt < 16U && file == INVALID_HANDLE_VALUE; ++attempt) {
        temporary = directory / (filename.native() + L".tmp." + std::to_wstring(GetCurrentProcessId()) + L"." +
                                 std::to_wstring(temporary_sequence.fetch_add(1U, std::memory_order_relaxed)));
        file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY, nullptr);
        if (file == INVALID_HANDLE_VALUE && GetLastError() != ERROR_FILE_EXISTS &&
            GetLastError() != ERROR_ALREADY_EXISTS)
            break;
    }
    if (file == INVALID_HANDLE_VALUE)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "A unique temporary snapshot file could not be created.",
                                                 "Verify the test snapshot directory permissions and free space."));
    bool success = true;
    std::size_t offset = 0;
    while (offset < contents.size()) {
        const auto chunk = static_cast<DWORD>(std::min<std::size_t>(contents.size() - offset, MAXDWORD));
        DWORD written{};
        if (!WriteFile(file, contents.data() + offset, chunk, &written, nullptr) || written != chunk) {
            success = false;
            break;
        }
        offset += written;
    }
    success = success && FlushFileBuffers(file) != FALSE;
    CloseHandle(file);
    const auto final_path = directory / filename;
    if (success && MoveFileExW(temporary.c_str(), final_path.c_str(), MOVEFILE_WRITE_THROUGH) != FALSE)
        return {};
    DeleteFileW(temporary.c_str());
    return std::unexpected(core::Error::make(
        core::DiagnosticCode::io_failure,
        std::filesystem::exists(final_path) ? "A snapshot with the deterministic invocation name already exists."
                                            : "The snapshot could not be committed atomically.",
        "Review existing generated snapshots, then regenerate into an empty snapshot directory."));
}

/// Replays one trace in TTD scheduler order and writes only invocations accepted by the static scalar proof.
[[nodiscard]] core::Result<core::contracts::TraceTestSnapshotBatchResult>
run_snapshot_extraction(const core::contracts::TraceTestSnapshotRequest& request,
                        const api::CancellationToken& task_cancellation,
                        const api::CancellationToken& operation_cancellation,
                        const std::shared_ptr<api::OperationControl>& operation_control) {
    if (request.trace_path.empty() || !std::filesystem::is_regular_file(request.trace_path))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Snapshot extraction requires an existing .run trace file.",
                                                 "Select a finalized TTD trace and verify its paired .idx file."));
    if (request.targets.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Snapshot extraction requires at least one tested function.",
                                                 "Select an editable function with a generated test project."));
    if (task_cancellation.stop_requested() || operation_cancellation.stop_requested())
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::cancelled, "Snapshot extraction was cancelled."));

    ReplayRun run{.request = &request,
                  .task_cancellation = task_cancellation,
                  .operation_cancellation = operation_cancellation,
                  .operation_control = operation_control};
    for (const auto& target : request.targets) {
        if (target.snapshot_directory.empty() || target.identity.module.empty() || target.prototype_fingerprint.empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                  "A snapshot target is missing its identity, prototype, or output directory.",
                                  "Refresh backend project metadata and select a generated test folder."));
    }

    ErrorReporting error_reporting;
    auto [engine, creation_result] = TTD::Replay::MakeReplayEngine();
    if (creation_result != 0 || engine == nullptr)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable, "The Microsoft TTD replay engine could not be created.",
            "Install the TTD Replay runtime and rerun the repository dependency setup."));
    engine->RegisterDebugModeAndLogging(TTD::Replay::DebugModeType::None, &error_reporting);
    engine->Initialize(request.trace_path.wstring().c_str());
    if (!error_reporting.message().empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The TTD trace could not be opened: " + error_reporting.message(),
                                                 "Verify the selected .run/.idx pair and TTD Replay runtime."));
    TTD::Replay::UniqueCursor cursor{engine->NewCursor()};
    if (!cursor)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The TTD engine did not provide a replay cursor.",
                                                 "Reinstall the Replay API package and runtime DLLs."));
    TTD::Replay::UniqueCursor memory_cursor{engine->NewCursor()};
    if (!memory_cursor)
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::resource_unavailable,
                              "The TTD engine did not provide the independent process-wide snapshot memory cursor.",
                              "Reinstall the Replay API package and runtime DLLs, then retry snapshot extraction."));
    if (auto resolved = resolve_targets(run, *engine); !resolved)
        return std::unexpected(resolved.error());
    run.audit_next_invocation_indices.resize(run.targets.size());
    run.cursor = cursor.get();
    run.memory_cursor = memory_cursor.get();
    cursor->SetReplayFlags(TTD::Replay::ReplayFlags::ReplayAllSegmentsWithoutFiltering |
                           TTD::Replay::ReplayFlags::ReplaySegmentsSequentially);
    cursor->SetReplayProgressCallback(progress_callback, reinterpret_cast<std::uintptr_t>(&run));
    cursor->SetCallReturnCallback(call_return_callback, reinterpret_cast<std::uintptr_t>(&run));
    cursor->SetIndirectJumpCallback(indirect_jump_callback, reinterpret_cast<std::uintptr_t>(&run));
    cursor->SetPosition(TTD::Replay::Position::Min);
    const auto started = std::chrono::steady_clock::now();
    const auto replay_result = cursor->ReplayForward();
    // The mutation-audit pass uses its own callbacks and does not need snapshot reads. Clear the pointer before it
    // starts so a future callback wiring change cannot accidentally query stale first-pass memory state.
    run.memory_cursor = nullptr;
    if (task_cancellation.stop_requested() || operation_cancellation.stop_requested() ||
        run.cancellation_observed.load(std::memory_order_acquire))
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::cancelled, "Snapshot extraction was cancelled."));
    if (replay_result.StopReason == TTD::Replay::EventType::Error ||
        replay_result.StopReason == TTD::Replay::EventType::Interrupted || !error_reporting.message().empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Ordered TTD snapshot replay failed: " + error_reporting.message(),
                                                 "Verify the trace integrity and the installed TTD Replay runtime."));
    if (run.callback_failed.load(std::memory_order_acquire))
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::resource_unavailable,
                              "A snapshot callback failed while collecting bounded trace state.",
                              "Refresh the function snapshot and rerun extraction against the same trace."));

    for (auto& [thread, stack] : run.active_by_thread) {
        static_cast<void>(thread);
        for (auto& invocation : stack) {
            auto& target = run.targets[invocation.target_runtime_index];
            target.result.diagnostics.push_back(diagnostic(
                core::SnapshotDiagnosticCode::incomplete_interval,
                "The trace ended before the target reached a decoded return instruction.",
                "Record the target through a normal return or select a trace with complete function execution."));
            ++target.unsupported_invocations;
        }
    }

    if (!run.observed_invocations.empty()) {
        std::vector<TraceMemoryRange> watch_ranges;
        for (const auto& observation : run.observed_invocations)
            watch_ranges.insert(watch_ranges.end(), observation.ranges.begin(), observation.ranges.end());
        std::ranges::sort(watch_ranges, [](const TraceMemoryRange& left, const TraceMemoryRange& right) {
            return std::tie(left.address, left.size) < std::tie(right.address, right.size);
        });
        std::vector<TraceMemoryRange> merged_watch_ranges;
        for (const auto& range : watch_ranges) {
            if (range.size == 0U)
                continue;
            if (merged_watch_ranges.empty()) {
                merged_watch_ranges.push_back(range);
                continue;
            }
            auto& previous = merged_watch_ranges.back();
            const auto delta = range.address - previous.address;
            if (range.address >= previous.address && delta <= previous.size) {
                previous.size = std::max(previous.size, delta + range.size);
            } else {
                merged_watch_ranges.push_back(range);
            }
        }
        for (const auto& range : merged_watch_ranges) {
            if (!cursor->AddMemoryWatchpoint(TTD::Replay::MemoryWatchpointData{
                    .Address = TTD::GuestAddress{range.address},
                    .Size = range.size,
                    .AccessMask = TTD::Replay::DataAccessMask::Write,
                })) {
                run.cursor = nullptr;
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "TTD rejected an observed-object write watchpoint required for hermetic snapshot validation.",
                    "Reduce the tested-function batch or regenerate against a trace with fewer distinct live "
                    "objects."));
            }
        }

        // The first pass identifies exact object ranges; the second pass audits only those addresses against each
        // completed invocation's global trace interval, so unrelated writes elsewhere in the process are ignored.
        cursor->SetCallReturnCallback(audit_call_return_callback, reinterpret_cast<std::uintptr_t>(&run));
        cursor->SetIndirectJumpCallback(audit_indirect_jump_callback, reinterpret_cast<std::uintptr_t>(&run));
        cursor->SetMemoryWatchpointCallback(concurrent_memory_write_callback, reinterpret_cast<std::uintptr_t>(&run));
        cursor->SetEventMask(TTD::Replay::EventMask::MemoryWatchpoint);
        cursor->SetPosition(TTD::Replay::Position::Min);
        const auto mutation_audit = cursor->ReplayForward();
        run.cursor = nullptr;
        if (task_cancellation.stop_requested() || operation_cancellation.stop_requested() ||
            run.cancellation_observed.load(std::memory_order_acquire))
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::cancelled, "Snapshot extraction was cancelled."));
        if (mutation_audit.StopReason == TTD::Replay::EventType::Error ||
            mutation_audit.StopReason == TTD::Replay::EventType::Interrupted || !error_reporting.message().empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable,
                                  "The TTD observed-object mutation audit failed: " + error_reporting.message(),
                                  "Verify the trace integrity and the installed TTD Replay runtime."));
        if (run.callback_failed.load(std::memory_order_acquire))
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable,
                                  "A snapshot callback failed while auditing concurrent writes to observed state.",
                                  "Refresh the function snapshot and rerun extraction against the same trace."));
        for (const auto& observation : run.observed_invocations) {
            if (!observation.concurrent_mutation)
                continue;
            auto& target = run.targets[observation.target_runtime_index];
            auto& snapshot = target.snapshots[observation.snapshot_index];
            snapshot.hermetic = false;
            snapshot.diagnostics.push_back(diagnostic(
                core::SnapshotDiagnosticCode::non_hermetic_state,
                "Another trace thread wrote memory reachable from the tested function during its invocation.",
                "Use a trace with stable observed objects or model the synchronization boundary before generating "
                "isolated snapshots."));
            ++target.unsupported_invocations;
            target.result.diagnostics.push_back(snapshot.diagnostics.back());
        }
        for (auto& target : run.targets)
            std::erase_if(target.snapshots,
                          [](const core::FunctionTestSnapshot& snapshot) { return !snapshot.hermetic; });
    } else {
        run.cursor = nullptr;
    }

    core::contracts::TraceTestSnapshotBatchResult result;
    result.trace_identity = trace_identity(request.trace_path);
    result.targets_processed = run.targets.size();
    result.elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - started);
    for (auto& target : run.targets) {
        const auto& request_target = request.targets[target.request_index];
        std::ranges::sort(target.snapshots,
                          [](const core::FunctionTestSnapshot& left, const core::FunctionTestSnapshot& right) {
                              return std::tie(left.entry_position, left.thread_identity) <
                                     std::tie(right.entry_position, right.thread_identity);
                          });
        for (std::size_t index = 0; index < target.snapshots.size(); ++index) {
            auto& snapshot = target.snapshots[index];
            snapshot.invocation_index = index;
            if (const auto valid = core::validate_function_test_snapshot(snapshot); !valid) {
                target.result.diagnostics.push_back(
                    diagnostic(core::SnapshotDiagnosticCode::unsupported_abi, valid.error().message,
                               "Refresh the analyzed signature or p-code before creating isolated tests."));
                ++target.unsupported_invocations;
                continue;
            }
            const auto contents = serialize_function_test_snapshot(snapshot);
            if (!contents) {
                target.result.diagnostics.push_back(
                    diagnostic(core::SnapshotDiagnosticCode::unsupported_abi, contents.error().message,
                               "Refresh the analyzed signature or p-code before creating isolated tests."));
                ++target.unsupported_invocations;
                continue;
            }
            // Prefix filenames with the path-free trace identity so same-index invocations from different traces
            // coexist in the function's test directory without replacing one another.
            const auto filename = std::filesystem::path{std::format(
                "{}_snapshot_{:08}_thread_{:08}.json", snapshot.trace_identity, index, snapshot.thread_identity)};
            if (auto written = write_snapshot_atomically(request_target.snapshot_directory, filename, *contents);
                !written) {
                target.result.status = core::contracts::TraceTestSnapshotTargetStatus::failed;
                target.result.diagnostics.push_back(diagnostic(core::SnapshotDiagnosticCode::io_failure,
                                                               written.error().message, written.error().remediation));
                continue;
            }
            target.result.snapshot_files.push_back(filename);
            ++target.result.snapshots_created;
        }
        if (target.result.status != core::contracts::TraceTestSnapshotTargetStatus::failed) {
            if (target.result.snapshots_created != 0U)
                target.result.status = core::contracts::TraceTestSnapshotTargetStatus::created;
            else if (target.result.invocations_scanned == 0U)
                target.result.status = core::contracts::TraceTestSnapshotTargetStatus::no_invocations;
            else
                target.result.status = core::contracts::TraceTestSnapshotTargetStatus::unsupported;
        }
        if (target.result.snapshots_created != 0U)
            ++result.targets_created;
        result.target_failures += target.result.status == core::contracts::TraceTestSnapshotTargetStatus::failed;
        result.invocations_scanned += target.result.invocations_scanned;
        result.snapshots_created += target.result.snapshots_created;
        result.invocations_unsupported += target.unsupported_invocations;
        result.targets.push_back(std::move(target.result));
    }
    return result;
}

#endif

} // namespace snapshot_detail
} // namespace recode::services::debugger::win_ttd::analysis
