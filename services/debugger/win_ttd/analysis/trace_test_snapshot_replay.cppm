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
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_abi;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_json;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_interpreter;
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

/// Determines whether a target needs concrete execute events for path memory or direct tail-call boundaries.
/// @param target Resolved target and ABI plan whose executed instruction sites affect snapshot state.
/// @return True for dynamic memory proofs or direct tail mocks whose final argument values are only known at JMP.
[[nodiscard]] bool target_needs_dynamic_instruction_observation(const TargetRuntime& target) {
    if (!target.abi_plan)
        return false;
    return target.abi_plan->requires_dynamic_memory_plan ||
           std::ranges::any_of(target.abi_plan->mock_calls, [](const SnapshotMockCallPlan& candidate) {
               return candidate.indirect_call || candidate.tail_call;
           });
}

/// Tells replay whether an indirect transfer needs its executed pointer load retained for relocation metadata.
/// @param target Resolved target whose ABI plan identifies call and tail-transfer sites.
/// @return True when memory-bearing execution or any indirect transfer needs an ordered instruction proof.
[[nodiscard]] bool target_requires_dynamic_path_proof(const TargetRuntime& target) {
    return target.abi_plan &&
           (target.abi_plan->requires_dynamic_memory_plan ||
            std::ranges::any_of(target.abi_plan->mock_calls,
                                [](const SnapshotMockCallPlan& candidate) { return candidate.indirect_call; }));
}

/// Finds the nearest observed pointer-sized load that produced one TTD-resolved indirect-call destination.
/// @param invocation Active caller with ordered instruction-local memory observations.
/// @param target Loaded caller module used to bound the decoded callsite.
/// @param call_site_rva Image-relative indirect CALL address selected by the ABI proof.
/// @param callee_entry Concrete executable address reported by TTD at callee entry.
/// @return Source storage address for the matching function pointer, or no value when neither replay nor the captured
/// pointer graph identifies one unique slot.
[[nodiscard]] std::optional<std::uint64_t> observed_executable_pointer_slot(const ActiveInvocation& invocation,
                                                                            const TargetRuntime& target,
                                                                            std::uint64_t preferred_image_base,
                                                                            std::uint64_t call_site_rva,
                                                                            std::uint64_t callee_entry) {
    if (call_site_rva > std::numeric_limits<std::uint64_t>::max() - preferred_image_base)
        return std::nullopt;
    const auto call_site_address = preferred_image_base + call_site_rva;
    for (auto observation = invocation.dynamic_instruction_observations.rbegin();
         observation != invocation.dynamic_instruction_observations.rend(); ++observation) {
        if (observation->instruction_address > call_site_address ||
            call_site_address - observation->instruction_address > 64U)
            continue;
        for (auto access = observation->memory_accesses.rbegin(); access != observation->memory_accesses.rend();
             ++access) {
            if (access->kind != SnapshotPcodeAccessKind::read || access->bytes.size() != sizeof(std::uint64_t))
                continue;
            std::uint64_t observed_target{};
            std::memcpy(std::addressof(observed_target), access->bytes.data(), sizeof(observed_target));
            if (observed_target == callee_entry)
                return access->address;
        }
    }
    // Tail-JMP callbacks can enter their destination without a CALL memory event. The entry object graph already
    // captured the selected indexed table slot, so recover its exact address by matching the stable target address.
    std::optional<std::uint64_t> captured_slot;
    for (const auto& edge : invocation.snapshot.pointer_edges) {
        if (!edge.target)
            continue;
        const auto source = invocation.trace_object_addresses.find(edge.source_object_id);
        const auto destination = invocation.trace_object_addresses.find(edge.target->object_id);
        if (source == invocation.trace_object_addresses.end() ||
            destination == invocation.trace_object_addresses.end() ||
            edge.target->offset > std::numeric_limits<std::uint64_t>::max() - destination->second ||
            destination->second + edge.target->offset != callee_entry ||
            edge.source_offset > std::numeric_limits<std::uint64_t>::max() - source->second)
            continue;
        if (captured_slot)
            return std::nullopt;
        captured_slot = source->second + edge.source_offset;
    }
    return captured_slot;
}

/// Converts observed trace-only executable values into bounded portable object-slot relocations.
/// @param invocation Active snapshot whose object graph maps trace allocation bases to invocation-local IDs.
/// @param target Loaded image bounds used only to normalize direct module-global code-pointer storage.
/// @return True after every observed indirect call has a valid function-pointer slot; false marks the invocation.
[[nodiscard]] bool materialize_executable_references(ActiveInvocation& invocation, const TargetRuntime& target) {
    constexpr std::uint64_t maximum_slot_object_extent = 64U * 1024U;
    for (const auto& observed : invocation.executable_reference_observations) {
        if (observed.slot_address > std::numeric_limits<std::uint64_t>::max() - sizeof(std::uint64_t)) {
            mark_invocation_unsupported(
                invocation,
                diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                           "An indirect function-pointer slot exceeds the trace address width.",
                           "Use a trace whose indirect-call pointer storage is a readable bounded object."));
            return false;
        }
        std::optional<std::pair<std::uint64_t, std::uint64_t>> source;
        std::uint64_t nearest_base{};
        std::uint64_t nearest_distance = std::numeric_limits<std::uint64_t>::max();
        bool ambiguous_base{};
        for (const auto& [identity, base] : invocation.trace_object_addresses) {
            if (base > observed.slot_address)
                continue;
            const auto offset = observed.slot_address - base;
            if (offset > maximum_slot_object_extent - sizeof(std::uint64_t))
                continue;
            if (offset < nearest_distance) {
                nearest_base = base;
                nearest_distance = offset;
                source = std::pair{identity, offset};
                ambiguous_base = false;
            } else if (offset == nearest_distance && base != nearest_base) {
                ambiguous_base = true;
            }
        }
        if (ambiguous_base)
            source.reset();
        if (source) {
            const auto source_end = observed.slot_address + sizeof(std::uint64_t);
            for (const auto& [identity, base] : invocation.trace_object_addresses) {
                if (identity != source->first && base > nearest_base && base < source_end) {
                    source.reset();
                    break;
                }
            }
        }
        if (source) {
            auto object =
                std::ranges::find(invocation.snapshot.objects, source->first, &core::SnapshotObject::object_id);
            if (object == invocation.snapshot.objects.end() ||
                source->second > maximum_slot_object_extent - sizeof(std::uint64_t))
                source.reset();
            else {
                object->byte_size = std::max(object->byte_size, source->second + sizeof(std::uint64_t));
                object->alignment = std::max<std::uint32_t>(object->alignment, alignof(std::uint64_t));
            }
        }
        if (!source) {
            if (observed.slot_address < target.module_base ||
                observed.slot_address - target.module_base >= target.module_size ||
                sizeof(std::uint64_t) > target.module_size - (observed.slot_address - target.module_base)) {
                mark_invocation_unsupported(
                    invocation,
                    diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                               "An indirect function pointer is stored outside captured objects and the target image.",
                               "Capture the owning object or use a same-image module-global function-pointer slot."));
                return false;
            }
            const auto rva = observed.slot_address - target.module_base;
            auto global_alias =
                std::ranges::find_if(invocation.snapshot.objects, [&](const core::SnapshotObject& object) {
                    return std::ranges::any_of(object.aliases, [&](const core::SnapshotMemoryPath& alias) {
                        return alias.root.kind == core::SnapshotRootKind::module_global &&
                               alias.root.module == target.result.target.module && alias.root.relative_address == rva &&
                               alias.steps.empty() && alias.byte_offset == 0U;
                    });
                });
            if (global_alias == invocation.snapshot.objects.end()) {
                const auto next_identity =
                    std::ranges::max_element(invocation.snapshot.objects, {}, &core::SnapshotObject::object_id);
                const auto object_id = next_identity == invocation.snapshot.objects.end()
                                           ? std::uint64_t{1U}
                                           : next_identity->object_id + 1U;
                invocation.snapshot.objects.push_back(core::SnapshotObject{
                    .object_id = object_id,
                    .byte_size = sizeof(std::uint64_t),
                    .alignment = alignof(std::uint64_t),
                    .aliases = {core::SnapshotMemoryPath{
                        .root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::module_global,
                                                         .module = target.result.target.module,
                                                         .relative_address = rva}}}});
                invocation.trace_object_addresses.emplace(object_id, observed.slot_address);
                source = std::pair{object_id, std::uint64_t{0U}};
            } else {
                source = std::pair{global_alias->object_id, std::uint64_t{0U}};
                invocation.trace_object_addresses.insert_or_assign(global_alias->object_id, observed.slot_address);
            }
        }
        const auto duplicate = std::ranges::find_if(invocation.snapshot.function_pointers, [&](const auto& existing) {
            return existing.source_object_id == source->first && existing.source_offset == source->second;
        });
        if (duplicate != invocation.snapshot.function_pointers.end()) {
            if (duplicate->target != observed.target) {
                mark_invocation_unsupported(
                    invocation,
                    diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                               "One executable pointer slot selected different callees during this invocation.",
                               "Capture stable function-pointer storage or model pointer-slot mutation explicitly."));
                return false;
            }
        } else {
            invocation.snapshot.function_pointers.push_back(core::SnapshotFunctionPointer{
                .source_object_id = source->first,
                .source_offset = source->second,
                .target = observed.target,
            });
        }
    }
    return true;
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
        case core::SnapshotRootKind::mock_return: {
            const auto call = std::ranges::find(invocation.snapshot.mock_calls, path.root.call_ordinal,
                                                &core::SnapshotMockCall::call_ordinal);
            if (call == invocation.snapshot.mock_calls.end() || !call->result ||
                call->result->kind != core::SnapshotValueKind::object_pointer || !call->result->object)
                return std::nullopt;
            const auto& reference = *call->result->object;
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
                effect.path.root.kind != core::SnapshotRootKind::mock_argument &&
                effect.path.root.kind != core::SnapshotRootKind::mock_return)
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

/// Normalizes one observed pointer only when its destination belongs to an already captured snapshot object.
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

/// Adds a bounded anonymous object for a validated mock pointer result that is outside the target's entry roots.
/// @param invocation Active snapshot whose portable object table and callback-only address map are being extended.
/// @param address Nonzero pointer returned by an ABI-validated mock; this trace address is never serialized.
/// @param minimum_size Callee-prototype pointee width, or zero when the caller's observed accesses set the extent.
/// @return Stable reference to the new object or an existing captured object, or no value on overflow/extent failure.
/// @post New objects have no portable aliases and are reachable only through the corresponding mock result.
[[nodiscard]] std::optional<core::SnapshotObjectReference>
capture_mock_return_pointer(ActiveInvocation& invocation, std::uint64_t address, std::uint32_t minimum_size) {
    constexpr std::uint64_t maximum_object_extent = 64U * 1024U;
    if (address == 0U || address > std::numeric_limits<std::uint64_t>::max() - maximum_object_extent)
        return std::nullopt;
    const auto bounded_size = std::max<std::uint64_t>(minimum_size, 1U);
    if (bounded_size > maximum_object_extent)
        return std::nullopt;
    if (const auto normalized = normalize_observed_pointer(invocation, address, 0U)) {
        const auto object =
            std::ranges::find(invocation.snapshot.objects, normalized->object_id, &core::SnapshotObject::object_id);
        if (object == invocation.snapshot.objects.end() || normalized->offset > maximum_object_extent - bounded_size)
            return std::nullopt;
        object->byte_size = std::max(object->byte_size, normalized->offset + bounded_size);
        return normalized;
    }

    const auto last_object =
        std::ranges::max_element(invocation.snapshot.objects, {}, &core::SnapshotObject::object_id);
    if (last_object != invocation.snapshot.objects.end() &&
        last_object->object_id == std::numeric_limits<std::uint64_t>::max())
        return std::nullopt;
    const auto object_id =
        last_object == invocation.snapshot.objects.end() ? std::uint64_t{1U} : last_object->object_id + 1U;
    invocation.snapshot.objects.push_back(core::SnapshotObject{
        .object_id = object_id,
        .byte_size = bounded_size,
        .alignment = 1U,
    });
    invocation.trace_object_addresses.emplace(object_id, address);
    return core::SnapshotObjectReference{.object_id = object_id, .offset = 0U};
}

/// Rebinds one callback-captured mock pointer after path-specific planning rebuilds the target object graph.
/// @param invocation Rebuilt snapshot and callback-local address map receiving the normalized reference.
/// @param value Mock argument or pointer result whose old object identity must be translated.
/// @param previous_objects Object metadata from the pre-rebuild invocation graph.
/// @param previous_addresses Trace-local base addresses paired with the previous object identities.
/// @param allow_unrooted_result True only for a mock pointer result that may be the caller's new memory root.
/// @return True when the pointer is safely rebound, or false when required argument provenance was lost.
/// @post An allowed unrooted result receives an aliasless bounded object; no trace address enters the JSON model.
[[nodiscard]] bool rebind_snapshot_pointer_value(ActiveInvocation& invocation, core::SnapshotValue& value,
                                                 const std::vector<core::SnapshotObject>& previous_objects,
                                                 const std::map<std::uint64_t, std::uint64_t>& previous_addresses,
                                                 bool allow_unrooted_result) {
    if (value.kind != core::SnapshotValueKind::object_pointer || !value.object)
        return false;
    const auto& previous_reference = *value.object;
    const auto previous_object =
        std::ranges::find(previous_objects, previous_reference.object_id, &core::SnapshotObject::object_id);
    const auto previous_address = previous_addresses.find(previous_reference.object_id);
    if (previous_object == previous_objects.end() || previous_address == previous_addresses.end() ||
        previous_reference.offset > std::numeric_limits<std::uint64_t>::max() - previous_address->second)
        return false;
    const auto raw_address = previous_address->second + previous_reference.offset;
    if (const auto normalized = normalize_observed_pointer(invocation, raw_address, 0U)) {
        value.object = *normalized;
        return true;
    }
    if (!allow_unrooted_result || previous_object->byte_size == 0U || previous_object->byte_size > 64U * 1024U ||
        previous_object->byte_size > std::numeric_limits<std::uint64_t>::max() - previous_address->second)
        return false;

    // The caller's result pointer is a valid root even when it aliases no entry argument or module global; retain
    // only its bounded allocation metadata and keep the executable trace address in the private replay map.
    const auto last_object =
        std::ranges::max_element(invocation.snapshot.objects, {}, &core::SnapshotObject::object_id);
    if (last_object != invocation.snapshot.objects.end() &&
        last_object->object_id == std::numeric_limits<std::uint64_t>::max())
        return false;
    const auto object_id =
        last_object == invocation.snapshot.objects.end() ? std::uint64_t{1U} : last_object->object_id + 1U;
    auto object = *previous_object;
    object.object_id = object_id;
    object.aliases.clear();
    invocation.snapshot.objects.push_back(std::move(object));
    invocation.trace_object_addresses.emplace(object_id, previous_address->second);
    value.object = core::SnapshotObjectReference{.object_id = object_id, .offset = previous_reference.offset};
    return true;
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

/// Captures branch/loop mock effects after dynamic P-code proves which caller-visible bytes belong to each call.
/// @param invocation Active snapshot whose completed calls and saved mock return positions are being updated.
/// @param target Loaded target image metadata used for module-relative global roots and bounded reads.
/// @param plan Per-invocation memory and mock plan computed from the observed instruction path.
/// @param memory_cursor Independent cursor used to query process-wide memory at each saved mock return.
/// @post Appends only the bytes the caller subsequently observes; unresolved ranges mark the invocation unsupported.
void capture_dynamic_mock_effects(ActiveInvocation& invocation, const TargetRuntime& target, const ScalarAbiPlan& plan,
                                  TTD::Replay::ICursorView& memory_cursor) {
    if (invocation.pending_dynamic_mock_effects.size() != invocation.snapshot.mock_calls.size()) {
        mark_invocation_unsupported(
            invocation, diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                                   "The dynamic target path has mock records without matching saved return boundaries.",
                                   "Regenerate from a trace with complete, ordered CALL and return callbacks."));
        return;
    }

    for (const auto& pending : invocation.pending_dynamic_mock_effects) {
        if (pending.call_ordinal >= invocation.snapshot.mock_calls.size() || !pending.call_site_rva) {
            mark_invocation_unsupported(
                invocation, diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                                       "A dynamic mock effect boundary has no analyzed caller callsite identity.",
                                       "Refresh the decoded callsite and regenerate the snapshot."));
            return;
        }
        auto& call = invocation.snapshot.mock_calls[pending.call_ordinal];
        if (call.call_ordinal != pending.call_ordinal || call.callee != pending.callee) {
            mark_invocation_unsupported(
                invocation,
                diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                           "A saved dynamic mock return boundary no longer matches the ordered call record.",
                           "Regenerate from a trace with stable per-thread call and return pairing."));
            return;
        }
        const auto call_plan = std::ranges::find_if(plan.mock_calls, [&](const SnapshotMockCallPlan& candidate) {
            return !candidate.tail_call && candidate.call_site_rva == *pending.call_site_rva &&
                   (candidate.indirect_call || candidate.callee == pending.callee);
        });
        if (call_plan == plan.mock_calls.end()) {
            mark_invocation_unsupported(
                invocation,
                diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                           "The executed mock has no P-code memory plan for its analyzed callsite and callee.",
                           "Refresh the caller's decoded Low-P-code call target and callee prototype."));
            return;
        }

        SnapshotCallbackMemoryView memory_view{memory_cursor, pending.thread_identity, pending.return_position};
        for (const auto& [argument, ranges] : call_plan->effects_by_argument) {
            if (argument >= pending.pointer_argument_addresses.size() ||
                pending.pointer_argument_addresses[argument] == 0U) {
                mark_invocation_unsupported(
                    invocation,
                    diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                               "A dynamically observed mock effect has no non-null pointer argument at its return.",
                               "Use a trace invocation whose caller-visible effect is rooted in a modeled object."));
                return;
            }
            for (const auto& range : ranges) {
                const auto offset = resolve_snapshot_range_offset(range, invocation.snapshot.arguments);
                const auto root_address = pending.pointer_argument_addresses[argument];
                if (!offset || *offset > std::numeric_limits<std::uint64_t>::max() - root_address || range.size == 0U ||
                    range.size > std::numeric_limits<std::uint64_t>::max() - (root_address + *offset)) {
                    mark_invocation_unsupported(
                        invocation,
                        diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                   "A dynamic mock effect range has an invalid index, size, or trace address.",
                                   "Use a bounded modeled pointer range and regenerate the invocation."));
                    return;
                }
                std::vector<std::uint8_t> bytes(range.size);
                const auto read =
                    memory_view.query_buffer(root_address + *offset, TTD::BufferView{bytes.data(), bytes.size()});
                if (read.Memory.Size != bytes.size()) {
                    mark_invocation_unsupported(
                        invocation,
                        diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "TTD could not read a complete pointer-rooted mock effect at its dynamic return "
                                   "boundary.",
                                   "Select a trace with complete memory for the caller-observed effect range."));
                    return;
                }
                call.effects.push_back(core::SnapshotMemoryValue{
                    .path =
                        core::SnapshotMemoryPath{
                            .root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::mock_argument,
                                                             .call_ordinal = pending.call_ordinal,
                                                             .call_argument_index = argument},
                            .byte_offset = *offset,
                        },
                    .bytes = std::move(bytes),
                });
            }
        }
        for (const auto& [relative_address, ranges] : call_plan->effects_by_global) {
            if (relative_address >= target.module_size ||
                relative_address > std::numeric_limits<std::uint64_t>::max() - target.module_base) {
                mark_invocation_unsupported(
                    invocation, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                           "A dynamic mock effect has a module-global root outside the loaded image.",
                                           "Refresh the loaded image identity and global reference metadata."));
                return;
            }
            const auto global_address = target.module_base + relative_address;
            for (const auto& range : ranges) {
                const auto offset = resolve_snapshot_range_offset(range, invocation.snapshot.arguments);
                const auto address =
                    offset ? resolve_trace_memory_address(memory_view, global_address, range.pointer_path, *offset)
                           : std::nullopt;
                if (!address || range.size == 0U || range.size > std::numeric_limits<std::uint64_t>::max() - *address) {
                    mark_invocation_unsupported(
                        invocation,
                        diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "A dynamic mock global effect cannot be resolved to a bounded return-time "
                                   "address.",
                                   "Use a stable module-global pointer path and regenerate the snapshot."));
                    return;
                }
                std::vector<std::uint8_t> bytes(range.size);
                const auto read = memory_view.query_buffer(*address, TTD::BufferView{bytes.data(), bytes.size()});
                if (read.Memory.Size != bytes.size()) {
                    mark_invocation_unsupported(
                        invocation,
                        diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "TTD could not read a complete dynamic mock global effect at its return "
                                   "boundary.",
                                   "Select a trace with complete module-global memory at the modeled mock return."));
                    return;
                }
                call.effects.push_back(core::SnapshotMemoryValue{
                    .path = make_snapshot_path(core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::module_global,
                                                                        .module = target.result.target.module,
                                                                        .relative_address = relative_address},
                                               range.pointer_path, *offset),
                    .bytes = std::move(bytes),
                });
            }
        }
        if (pending.call_ordinal < plan.mock_return_memory.size()) {
            const auto& return_plan = plan.mock_return_memory[pending.call_ordinal];
            if (!return_plan.input_ranges.empty()) {
                if (return_plan.call_site_rva != *pending.call_site_rva || return_plan.callee != pending.callee ||
                    pending.result_pointer_address == 0U || !call.result ||
                    call.result->kind != core::SnapshotValueKind::object_pointer || !call.result->object) {
                    mark_invocation_unsupported(
                        invocation,
                        diagnostic(
                            core::SnapshotDiagnosticCode::non_hermetic_state,
                            "Caller-observed memory through a mock pointer result has no matching non-null "
                            "return object.",
                            "Select a trace with a stable pointer-returning callee and readable pointee bytes."));
                    return;
                }
                const auto object = std::ranges::find(invocation.snapshot.objects, call.result->object->object_id,
                                                      &core::SnapshotObject::object_id);
                if (object == invocation.snapshot.objects.end()) {
                    mark_invocation_unsupported(
                        invocation,
                        diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "A mock pointer result lost its normalized object during dynamic snapshot "
                                   "rebuilding.",
                                   "Regenerate after capturing the callee's returned object identity."));
                    return;
                }
                for (const auto& range : return_plan.input_ranges) {
                    const auto offset = resolve_snapshot_range_offset(range, invocation.snapshot.arguments);
                    if (!offset || range.size == 0U || *offset > 64U * 1024U || range.size > 64U * 1024U - *offset ||
                        call.result->object->offset > 64U * 1024U - *offset ||
                        range.size > 64U * 1024U - call.result->object->offset - *offset ||
                        *offset > std::numeric_limits<std::uint64_t>::max() - pending.result_pointer_address ||
                        range.size >
                            std::numeric_limits<std::uint64_t>::max() - (pending.result_pointer_address + *offset)) {
                        mark_invocation_unsupported(
                            invocation,
                            diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                       "A mock-return input range exceeds its bounded object or trace address.",
                                       "Use a nonnegative, bounded access through the returned pointer."));
                        return;
                    }
                    const auto object_extent = call.result->object->offset + *offset + range.size;
                    object->byte_size = std::max(object->byte_size, object_extent);
                    std::vector<std::uint8_t> bytes(range.size);
                    const auto read = memory_view.query_buffer(pending.result_pointer_address + *offset,
                                                               TTD::BufferView{bytes.data(), bytes.size()});
                    if (read.Memory.Size != bytes.size()) {
                        mark_invocation_unsupported(
                            invocation,
                            diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "TTD could not read every caller-observed byte through a mock pointer "
                                       "result at its return boundary.",
                                       "Select a trace with readable pointee memory at the call return."));
                        return;
                    }
                    call.effects.push_back(core::SnapshotMemoryValue{
                        .path =
                            core::SnapshotMemoryPath{
                                .root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::mock_return,
                                                                 .call_ordinal = pending.call_ordinal},
                                .byte_offset = *offset,
                            },
                        .bytes = std::move(bytes),
                    });
                }
            }
        }
    }
}

/// Checks whether one concrete TTD access falls inside an analyzed snapshot range at the tested entry boundary.
/// @param invocation Rebuilt invocation whose portable object IDs retain their temporary trace-address mappings.
/// @param target Loaded module metadata for resolving module-relative global roots.
/// @param range Proven byte range and nested pointer route produced by Low-P-code provenance analysis.
/// @param access Concrete memory address and byte width observed while interpreting one executed instruction.
/// @param entry_memory Process-wide TTD memory view at the target entry, used to follow stable pointer edges.
/// @return True only when the entire access is contained in the resolved range without address overflow.
[[nodiscard]] bool dynamic_access_within_range(const ActiveInvocation& invocation, const TargetRuntime& target,
                                               const SnapshotMemoryRangePlan& range,
                                               const SnapshotPcodeMemoryAccess& access,
                                               const SnapshotCallbackMemoryView& entry_memory,
                                               core::SnapshotMemoryRoot root) {
    if (range.size == 0U || access.bytes.empty())
        return false;
    const auto offset = resolve_snapshot_range_offset(range, invocation.snapshot.arguments);
    if (!offset)
        return false;
    const auto path = make_snapshot_path(std::move(root), range.pointer_path, *offset);
    const auto start = resolve_snapshot_trace_path(invocation, target, path, entry_memory);
    if (!start || range.size > std::numeric_limits<std::uint64_t>::max() - *start || access.address < *start)
        return false;
    const auto relative = access.address - *start;
    return relative <= range.size && access.bytes.size() <= range.size - relative;
}

/// Confirms that a loaded pointer edge still contains its function-entry value when the executed path revisits it.
/// @param invocation Rebuilt snapshot and temporary object map for the active target interval.
/// @param target Loaded image identity used to resolve module-global pointer-edge roots.
/// @param plan Dynamic memory plan containing only pointer edges proven by executed Low-P-code operations.
/// @param entry_memory Process-wide TTD view fixed at the selected invocation's entry boundary.
/// @param access Concrete read access whose width and address may identify one captured pointer edge.
/// @return No value when the access is not a captured pointer edge; otherwise whether entry bytes still match.
[[nodiscard]] std::optional<bool> dynamic_pointer_edge_matches_entry(const ActiveInvocation& invocation,
                                                                     const TargetRuntime& target,
                                                                     const ScalarAbiPlan& plan,
                                                                     const SnapshotCallbackMemoryView& entry_memory,
                                                                     const SnapshotPcodeMemoryAccess& access) {
    if (access.kind != SnapshotPcodeAccessKind::read || access.bytes.size() != sizeof(std::uint64_t))
        return std::nullopt;
    const auto covered = [&](const auto& ranges, const core::SnapshotMemoryRoot& root) {
        return std::ranges::any_of(ranges, [&](const SnapshotMemoryRangePlan& range) {
            return dynamic_access_within_range(invocation, target, range, access, entry_memory, root);
        });
    };
    bool is_pointer_edge{};
    for (std::size_t argument = 0U; argument < plan.pointer_edges_by_argument.size(); ++argument) {
        const core::SnapshotMemoryRoot root{.kind = core::SnapshotRootKind::function_argument,
                                            .argument_index = static_cast<std::uint32_t>(argument)};
        is_pointer_edge |= covered(plan.pointer_edges_by_argument[argument], root);
    }
    for (const auto& global : plan.global_memory) {
        const core::SnapshotMemoryRoot root{.kind = core::SnapshotRootKind::module_global,
                                            .module = target.result.target.module,
                                            .relative_address = global.relative_address};
        is_pointer_edge |= covered(global.pointer_edges, root);
    }
    if (!is_pointer_edge)
        return std::nullopt;

    // A mock may run arbitrary code, so a later pointer-edge read is portable only if its exact source bytes still
    // match the invocation-entry object graph that will be materialized and used by the isolated test.
    std::vector<std::uint8_t> entry_bytes(access.bytes.size());
    const auto read = entry_memory.query_buffer(
        access.address, TTD::BufferView{entry_bytes.data(), static_cast<std::uint32_t>(entry_bytes.size())});
    if (read.Memory.Size != entry_bytes.size())
        return false;
    return std::ranges::equal(entry_bytes, access.bytes);
}

/// Verifies that a concrete dynamic-path access is covered by a proven argument, global, or mock-effect route.
/// @param invocation Rebuilt snapshot and temporary object map for the active target interval.
/// @param target Loaded target identity and module metadata used to normalize global routes.
/// @param plan Static provenance proof for the exact instruction path observed in this invocation.
/// @param entry_memory Process-wide TTD view at target entry for resolving pointer paths consistently.
/// @param access Concrete effective address, direction, width, and Low-P-code operation index.
/// @return True when every accessed byte belongs to a stable target range or an explicit caller-visible mock effect.
[[nodiscard]] bool dynamic_access_has_portable_route(const ActiveInvocation& invocation, const TargetRuntime& target,
                                                     const ScalarAbiPlan& plan,
                                                     const SnapshotCallbackMemoryView& entry_memory,
                                                     const SnapshotPcodeMemoryAccess& access) {
    if (access.bytes.empty())
        return false;
    const bool read_access = access.kind == SnapshotPcodeAccessKind::read;
    // Incoming stack arguments are already copied into the snapshot's scalar/object argument list; their ABI slots
    // are not target-owned stack-local objects and therefore do not need a second memory root.
    if (read_access) {
        for (std::size_t argument = 0U; argument < plan.parameter_sizes.size(); ++argument) {
            const auto location =
                locate_windows_x64_argument(argument, plan.parameter_floating_point[argument],
                                            plan.parameter_sizes[argument], WindowsX64ArgumentBoundary::callee_entry);
            if (!location || location->kind != WindowsX64ArgumentLocationKind::stack_slot ||
                invocation.entry_boundary.stack_pointer >
                    std::numeric_limits<std::uint64_t>::max() - location->stack_pointer_displacement)
                continue;
            const auto slot = invocation.entry_boundary.stack_pointer + location->stack_pointer_displacement;
            if (access.address == slot && access.bytes.size() == location->value_size)
                return true;
        }
    }
    for (std::size_t argument = 0U; argument < plan.input_memory_ranges.size(); ++argument) {
        const core::SnapshotMemoryRoot root{.kind = core::SnapshotRootKind::function_argument,
                                            .argument_index = static_cast<std::uint32_t>(argument)};
        const auto covered = [&](const auto& ranges) {
            return std::ranges::any_of(ranges, [&](const SnapshotMemoryRangePlan& range) {
                return dynamic_access_within_range(invocation, target, range, access, entry_memory, root);
            });
        };
        if ((read_access && covered(plan.input_memory_ranges[argument])) ||
            covered(plan.output_memory_ranges[argument]) ||
            (read_access && covered(plan.pointer_edges_by_argument[argument])))
            return true;
    }
    // The original binary and the isolated C++ implementation own different stack frames. Accept only addresses
    // that match an exact entry-RSP-relative interval proven from this invocation's executed Low-P-code path.
    for (const auto& range : plan.stack_memory_ranges) {
        std::uint64_t start{};
        if (range.entry_stack_displacement >= 0) {
            const auto displacement = static_cast<std::uint64_t>(range.entry_stack_displacement);
            if (invocation.entry_boundary.stack_pointer > std::numeric_limits<std::uint64_t>::max() - displacement)
                continue;
            start = invocation.entry_boundary.stack_pointer + displacement;
        } else {
            const auto magnitude = static_cast<std::uint64_t>(-(range.entry_stack_displacement + 1)) + 1U;
            if (invocation.entry_boundary.stack_pointer < magnitude)
                continue;
            start = invocation.entry_boundary.stack_pointer - magnitude;
        }
        if (range.size > std::numeric_limits<std::uint64_t>::max() - start || access.address < start)
            continue;
        const auto relative = access.address - start;
        if (relative <= range.size && access.bytes.size() <= range.size - relative)
            return true;
    }
    for (const auto& global : plan.global_memory) {
        const core::SnapshotMemoryRoot root{.kind = core::SnapshotRootKind::module_global,
                                            .module = target.result.target.module,
                                            .relative_address = global.relative_address};
        const auto covered = [&](const auto& ranges) {
            return std::ranges::any_of(ranges, [&](const SnapshotMemoryRangePlan& range) {
                return dynamic_access_within_range(invocation, target, range, access, entry_memory, root);
            });
        };
        if ((read_access && covered(global.input_ranges)) || covered(global.output_ranges) ||
            (read_access && covered(global.pointer_edges)))
            return true;
    }
    for (std::size_t call_ordinal = 0U; call_ordinal < plan.mock_return_memory.size(); ++call_ordinal) {
        const auto& mock_return = plan.mock_return_memory[call_ordinal];
        const core::SnapshotMemoryRoot root{.kind = core::SnapshotRootKind::mock_return,
                                            .call_ordinal = static_cast<std::uint32_t>(call_ordinal)};
        const auto covered = [&](const auto& ranges) {
            return std::ranges::any_of(ranges, [&](const SnapshotMemoryRangePlan& range) {
                return dynamic_access_within_range(invocation, target, range, access, entry_memory, root);
            });
        };
        if ((read_access && covered(mock_return.input_ranges)) || covered(mock_return.output_ranges))
            return true;
    }
    if (read_access) {
        for (const auto& call : invocation.snapshot.mock_calls)
            for (const auto& effect : call.effects) {
                const auto start = resolve_snapshot_trace_path(invocation, target, effect.path, entry_memory);
                if (!start || access.address < *start)
                    continue;
                const auto relative = access.address - *start;
                if (relative <= effect.bytes.size() && access.bytes.size() <= effect.bytes.size() - relative)
                    return true;
            }
    }
    return false;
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
    const ScalarAbiPlan* invocation_abi_plan = target.abi_plan ? std::addressof(*target.abi_plan) : nullptr;
    std::optional<ScalarAbiPlan> dynamic_abi_plan;
    if (target_requires_dynamic_path_proof(target)) {
        if (active.executed_instruction_addresses.empty()) {
            mark_invocation_unsupported(
                active,
                diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                           "TTD did not report any decoded target instructions for the dynamic memory interval.",
                           "Use a replay runtime that delivers position watchpoints for the selected invocation."));
        } else {
            const auto& requested_target = run.request->targets[target.request_index];
            auto dynamic_target = requested_target;
            const auto& normalized_instructions = run.normalized_instructions_by_target[target.request_index];
            const auto& instruction_indexes = run.instruction_indexes_by_target_address[target.request_index];
            dynamic_target.instructions.clear();
            dynamic_target.instructions.reserve(active.executed_instruction_addresses.size());
            bool missing_instruction{};
            for (const auto address : active.executed_instruction_addresses) {
                const auto index = instruction_indexes.find(address);
                if (index == instruction_indexes.end() || index->second >= normalized_instructions.size()) {
                    missing_instruction = true;
                    break;
                }
                dynamic_target.instructions.push_back(normalized_instructions[index->second]);
            }
            if (missing_instruction) {
                mark_invocation_unsupported(
                    active,
                    diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                               "The dynamic TTD path contains an instruction without matching decoded Low p-code.",
                               "Refresh the function's Sleigh instruction listing and regenerate the snapshot."));
            } else {
                bool observations_consistent =
                    active.dynamic_instruction_observations.size() == active.executed_instruction_addresses.size();
                for (std::size_t index = 0U; observations_consistent && index < dynamic_target.instructions.size();
                     ++index) {
                    const auto& observation = active.dynamic_instruction_observations[index];
                    const auto& instruction = dynamic_target.instructions[index];
                    if (observation.instruction_address != active.executed_instruction_addresses[index] ||
                        observation.instruction_address != instruction.key.address.offset ||
                        (index != 0U &&
                         observation.position < active.dynamic_instruction_observations[index - 1U].position)) {
                        observations_consistent = false;
                        break;
                    }
                    if (active.dynamic_pcode_failure)
                        continue;
                    const auto expected_access_count =
                        std::ranges::count_if(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                            return operation.opcode == core::PcodeOpcode::load ||
                                   operation.opcode == core::PcodeOpcode::store ||
                                   (operation.opcode == core::PcodeOpcode::copy && operation.output &&
                                    operation.output->space.name() == "ram");
                        });
                    if (observation.memory_accesses.size() != static_cast<std::size_t>(expected_access_count))
                        observations_consistent = false;
                }
                if (!observations_consistent) {
                    mark_invocation_unsupported(
                        active,
                        diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                                   "The observed instruction path does not match its callback-positioned concrete "
                                   "Low-P-code memory observations.",
                                   "Regenerate after refreshing the TTD Replay runtime and decoded instruction body."));
                }
                dynamic_abi_plan = *invocation_abi_plan;
                for (auto& ranges : dynamic_abi_plan->input_memory_ranges)
                    ranges.clear();
                for (auto& ranges : dynamic_abi_plan->output_memory_ranges)
                    ranges.clear();
                std::ranges::fill(dynamic_abi_plan->pointer_object_sizes, 0U);
                for (std::size_t argument = 0U; argument < dynamic_abi_plan->pointer_pointee_sizes.size(); ++argument)
                    dynamic_abi_plan->pointer_object_sizes[argument] =
                        dynamic_abi_plan->pointer_pointee_sizes[argument];
                for (auto& objects : dynamic_abi_plan->nested_pointer_objects)
                    objects.clear();
                for (auto& edges : dynamic_abi_plan->pointer_edges_by_argument)
                    edges.clear();
                dynamic_abi_plan->global_memory.clear();
                dynamic_abi_plan->stack_memory_ranges.clear();
                // Opaque root identity is proven from the complete static body and remains valid for each observed
                // path.
                const auto memory_proof = analyze_pointer_memory_accesses(
                    dynamic_target, *dynamic_abi_plan, target.module_size, true, active.snapshot.mock_calls);
                if (active.dynamic_pcode_failure) {
                    const auto& failure = *active.dynamic_pcode_failure;
                    const auto preferred_image_base = run.preferred_image_bases_by_target[target.request_index];
                    const auto failure_rva = failure.instruction_address >= preferred_image_base
                                                 ? failure.instruction_address - preferred_image_base
                                                 : failure.instruction_address;
                    mark_invocation_unsupported(
                        active,
                        diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                   std::format("Concrete Low-P-code evaluation failed at target instruction RVA "
                                               "0x{:X}, operation {} ({}): {}",
                                               failure_rva, failure.operation_index,
                                               core::pcode_opcode_name(failure.opcode), failure.reason),
                                   "Use a supported p-code memory operation with a readable, fully resolved "
                                   "effective address and value."));
                } else if (!memory_proof) {
                    auto proof_diagnostic = memory_proof.error();
                    mark_invocation_unsupported(active, std::move(proof_diagnostic));
                } else if (!observations_consistent) {
                    // A path that disagrees with its callback observations cannot become a portable oracle.
                } else {
                    const auto invocation_index = active.snapshot.invocation_index;
                    const auto earlier_diagnostics = std::move(active.snapshot.diagnostics);
                    const auto prior_objects = std::move(active.snapshot.objects);
                    const auto prior_trace_object_addresses = std::move(active.trace_object_addresses);
                    auto prior_mock_calls = std::move(active.snapshot.mock_calls);
                    std::vector<std::uint64_t> pointer_root_addresses;
                    std::map<std::uint64_t, std::uint64_t> trace_object_addresses;
                    SnapshotCallbackMemoryView entry_memory_view{
                        *run.memory_cursor, active.entry_boundary.thread_identity, active.entry_boundary.position};
                    auto rebuilt_snapshot = make_invocation_snapshot(
                        requested_target, *dynamic_abi_plan, active.entry_boundary, entry_memory_view,
                        active.argument_boundary, invocation_index, trace_identity(run.request->trace_path),
                        target.module_base, pointer_root_addresses, trace_object_addresses);
                    rebuilt_snapshot.diagnostics.insert(rebuilt_snapshot.diagnostics.begin(),
                                                        earlier_diagnostics.begin(), earlier_diagnostics.end());
                    rebuilt_snapshot.mock_calls = std::move(prior_mock_calls);
                    active.snapshot = std::move(rebuilt_snapshot);
                    active.pointer_root_addresses = std::move(pointer_root_addresses);
                    active.trace_object_addresses = std::move(trace_object_addresses);
                    // Dynamic planning rebuilds the entry object graph. Rebind mock pointers to that graph, retaining
                    // anonymous return objects only when the observed return itself is the sole stable root.
                    for (auto& call : active.snapshot.mock_calls) {
                        for (auto& argument : call.arguments)
                            if (argument.kind == core::SnapshotValueKind::object_pointer &&
                                !rebind_snapshot_pointer_value(active, argument, prior_objects,
                                                               prior_trace_object_addresses, false))
                                mark_invocation_unsupported(
                                    active,
                                    diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                               "A dynamic mock argument no longer resolves to the rebuilt target "
                                               "object graph.",
                                               "Regenerate with the complete pointer path captured at function "
                                               "entry."));
                        if (call.result && call.result->kind == core::SnapshotValueKind::object_pointer &&
                            !rebind_snapshot_pointer_value(active, *call.result, prior_objects,
                                                           prior_trace_object_addresses, true))
                            mark_invocation_unsupported(
                                active,
                                diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                           "A dynamic mock pointer result could not be rebound to a captured or "
                                           "bounded return object.",
                                           "Select a trace where the returned pointer references readable memory "
                                           "and retry."));
                    }
                    invocation_abi_plan = std::addressof(*dynamic_abi_plan);
                    const bool has_dynamic_mock_effects =
                        target.abi_plan->requires_dynamic_memory_plan ||
                        std::ranges::any_of(target.abi_plan->mock_calls, [](const SnapshotMockCallPlan& candidate) {
                            return candidate.indirect_call && !candidate.tail_call;
                        });
                    if (has_dynamic_mock_effects && run.memory_cursor != nullptr)
                        capture_dynamic_mock_effects(active, target, *dynamic_abi_plan, *run.memory_cursor);
                    else if (has_dynamic_mock_effects)
                        mark_invocation_unsupported(
                            active,
                            diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                                       "The independent memory cursor was unavailable while rebuilding dynamic mock "
                                       "effects.",
                                       "Retry snapshot extraction with the configured TTD Replay runtime."));
                    if (active.snapshot.hermetic && materialize_executable_references(active, target)) {
                        for (const auto& observation : active.dynamic_instruction_observations) {
                            for (const auto& access : observation.memory_accesses) {
                                if (const auto pointer_edge_stable = dynamic_pointer_edge_matches_entry(
                                        active, target, *dynamic_abi_plan, entry_memory_view, access);
                                    pointer_edge_stable && !*pointer_edge_stable) {
                                    const auto preferred_image_base =
                                        run.preferred_image_bases_by_target[target.request_index];
                                    const auto instruction_rva =
                                        observation.instruction_address >= preferred_image_base
                                            ? observation.instruction_address - preferred_image_base
                                            : observation.instruction_address;
                                    mark_invocation_unsupported(
                                        active,
                                        diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                                   std::format("Captured pointer edge bytes changed after function "
                                                               "entry at target instruction RVA 0x{:X}, operation "
                                                               "{}; the isolated object graph would dispatch "
                                                               "through a different pointer.",
                                                               instruction_rva, access.operation_index),
                                                   "Model the pointer-edge mutation as an explicit mock effect or "
                                                   "select an invocation where the edge remains stable."));
                                    break;
                                }
                                if (dynamic_access_has_portable_route(active, target, *dynamic_abi_plan,
                                                                      entry_memory_view, access))
                                    continue;
                                const auto executable_reference = std::ranges::find_if(
                                    active.executable_reference_observations, [&](const auto& reference) {
                                        return reference.slot_address == access.address &&
                                               access.kind == SnapshotPcodeAccessKind::read &&
                                               access.bytes.size() == sizeof(std::uint64_t) &&
                                               std::ranges::equal(
                                                   access.bytes,
                                                   std::span{reinterpret_cast<const std::uint8_t*>(
                                                                 std::addressof(reference.target_address)),
                                                             sizeof(reference.target_address)});
                                    });
                                if (executable_reference != active.executable_reference_observations.end())
                                    continue;
                                const auto preferred_image_base =
                                    run.preferred_image_bases_by_target[target.request_index];
                                const auto instruction_rva =
                                    observation.instruction_address >= preferred_image_base
                                        ? observation.instruction_address - preferred_image_base
                                        : observation.instruction_address;
                                mark_invocation_unsupported(
                                    active,
                                    diagnostic(
                                        core::SnapshotDiagnosticCode::unsupported_abi,
                                        std::format("Concrete Low-P-code {} at target instruction RVA "
                                                    "0x{:X}, operation {}, is not covered by any proven "
                                                    "argument, global, or caller-observed mock-effect range.",
                                                    access.kind == SnapshotPcodeAccessKind::read ? "read" : "write",
                                                    instruction_rva, access.operation_index),
                                        "Add a supported pointer/global provenance path or remove the "
                                        "unmodeled memory access before generating an isolated snapshot."));
                                break;
                            }
                            if (!active.snapshot.hermetic)
                                break;
                        }
                    }
                }
            }
        }
    }
    if (const auto mocks = run.mock_calls_by_thread.find(thread_identity); mocks != run.mock_calls_by_thread.end()) {
        const auto has_incomplete_mock = std::ranges::any_of(mocks->second, [&](const ActiveMockCall& call) {
            return call.owner_invocation_id == active.invocation_id;
        });
        if (has_incomplete_mock) {
            mark_invocation_unsupported(
                active,
                diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                           "A modeled callee did not return to its recorded call boundary before the target returned.",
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
    if (invocation_abi_plan == nullptr) {
        mark_invocation_unsupported(
            active, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                               "The active target lost its validated Windows x64 ABI plan before return capture.",
                               "Refresh the target prototype and regenerate the function snapshot."));
    } else if (invocation_abi_plan->returns_pointer) {
        const auto address = thread_view.GetBasicReturnValue();
        if (address == 0U) {
            active.snapshot.expected_return = core::SnapshotValue{
                .kind = core::SnapshotValueKind::null_pointer,
                .type_fingerprint = invocation_abi_plan->return_fingerprint,
            };
        } else if (const auto normalized =
                       normalize_observed_pointer(active, address, target.abi_plan->return_pointee_size)) {
            active.snapshot.expected_return = core::SnapshotValue{
                .kind = core::SnapshotValueKind::object_pointer,
                .type_fingerprint = invocation_abi_plan->return_fingerprint,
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
            invocation_abi_plan->returns_float
                ? static_cast<std::uint64_t>(
                      static_cast<CROSS_PLATFORM_CONTEXT>(thread_view.GetCrossPlatformContext()).Amd64Context.Xmm0.Low)
                : thread_view.GetBasicReturnValue();
        active.snapshot.expected_return->bytes = integer_bytes(return_bits, invocation_abi_plan->return_size);
    }
    if (invocation_abi_plan == nullptr)
        return;
    for (std::size_t argument = 0U; argument < invocation_abi_plan->output_memory_ranges.size(); ++argument) {
        for (const auto& range : invocation_abi_plan->output_memory_ranges[argument]) {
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
    for (const auto& global : invocation_abi_plan->global_memory) {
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
    for (std::size_t call_ordinal = 0U; call_ordinal < invocation_abi_plan->mock_return_memory.size(); ++call_ordinal) {
        const auto& mock_return = invocation_abi_plan->mock_return_memory[call_ordinal];
        for (const auto& range : mock_return.output_ranges) {
            if (call_ordinal > std::numeric_limits<std::uint32_t>::max() ||
                call_ordinal >= active.snapshot.mock_calls.size()) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                                       "A mock-return output has no matching invocation-local call record.",
                                       "Regenerate with complete ordered call and return callbacks."));
                continue;
            }
            const auto& call = active.snapshot.mock_calls[call_ordinal];
            if (call.call_ordinal != call_ordinal || !call.result ||
                call.result->kind != core::SnapshotValueKind::object_pointer || !call.result->object) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A caller-written mock-return range has no normalized pointer result.",
                                       "Select a trace with a non-null pointer-returning callee."));
                continue;
            }
            const auto offset = resolve_snapshot_range_offset(range, active.snapshot.arguments);
            if (!offset || range.size == 0U || *offset > 64U * 1024U || range.size > 64U * 1024U - *offset ||
                call.result->object->offset > 64U * 1024U - *offset ||
                range.size > 64U * 1024U - call.result->object->offset - *offset) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                       "A mock-return output exceeds its bounded pointer object extent.",
                                       "Use a nonnegative bounded write through the returned pointer."));
                continue;
            }
            const auto object = std::ranges::find(active.snapshot.objects, call.result->object->object_id,
                                                  &core::SnapshotObject::object_id);
            if (object == active.snapshot.objects.end()) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A mock pointer result lost its object while capturing caller-written output.",
                                       "Regenerate after retaining the returned object's bounded allocation."));
                continue;
            }
            object->byte_size = std::max(object->byte_size, call.result->object->offset + *offset + range.size);
            const auto address = resolve_snapshot_trace_path(
                active, target,
                core::SnapshotMemoryPath{
                    .root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::mock_return,
                                                     .call_ordinal = static_cast<std::uint32_t>(call_ordinal)},
                    .byte_offset = *offset,
                },
                memory_view);
            if (!address) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A caller-written mock-return output path is unreadable at target return.",
                                       "Select a trace with readable pointee memory at the target's return boundary."));
                continue;
            }
            std::vector<std::uint8_t> bytes(range.size);
            const auto read = memory_view.query_buffer(*address, TTD::BufferView{bytes.data(), bytes.size()});
            if (read.Memory.Size != bytes.size()) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "TTD could not read every byte in a caller-written mock-return output range.",
                                       "Select a trace with complete memory at the target return boundary."));
                continue;
            }
            active.snapshot.expected_outputs.push_back(core::SnapshotMemoryValue{
                .path =
                    core::SnapshotMemoryPath{
                        .root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::mock_return,
                                                         .call_ordinal = static_cast<std::uint32_t>(call_ordinal)},
                        .byte_offset = *offset,
                    },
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

/// Reads the Windows x64 return address left at RSP by a tail transfer that has no CALL event.
/// @param thread_view Callback-local thread state positioned at the destination's first instruction.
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

/// Creates one active snapshot frame from a call boundary or a returning tail-transfer entry observation.
/// @param run Ordered replay state containing the request, target plans, and per-thread active frames.
/// @param target_runtime_index Index of the selected target whose entry was observed.
/// @param thread_identity TTD's stable identity for the callback thread.
/// @param return_address CALL fallthrough or the value read from RSP for a tail transfer; missing values fail closed.
/// @param tail_transfer True when the return PC came from the entry stack rather than a CALL callback.
/// @param thread_view Callback-local register state containing the positional arguments at function entry.
/// @param memory_view Independent process-wide memory view used to capture modeled object roots.
/// @return No value; the target count, invocation frame, or unsupported diagnostic is updated in place.
void begin_target_invocation(ReplayRun& run, std::size_t target_runtime_index, std::uint32_t thread_identity,
                             std::optional<std::uint64_t> return_address, bool tail_transfer,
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
        target.result.diagnostics.push_back(diagnostic(
            core::SnapshotDiagnosticCode::ambiguous_call,
            tail_transfer ? "The observed tail-transfer entry had no readable Windows x64 stack return address."
                          : "The TTD call event did not provide a return address for this invocation.",
            "Use a returning call or a standard Windows x64 tail-call sequence with a readable caller "
            "return address."));
        ++target.unsupported_invocations;
        return;
    }

    const auto register_context = static_cast<CROSS_PLATFORM_CONTEXT>(thread_view.GetCrossPlatformContext());
    ActiveInvocation::EntryBoundary entry_boundary{
        .register_context = register_context.Amd64Context,
        .stack_pointer = static_cast<std::uint64_t>(thread_view.GetStackPointer()),
        .thread_identity = thread_identity,
        .position = thread_view.GetPosition(),
    };
    std::vector<std::uint64_t> pointer_root_addresses;
    std::map<std::uint64_t, std::uint64_t> trace_object_addresses;
    const auto argument_boundary = WindowsX64ArgumentBoundary::callee_entry;
    auto snapshot = make_invocation_snapshot(run.request->targets[target.request_index], *target.abi_plan,
                                             entry_boundary, memory_view, argument_boundary,
                                             target.next_invocation_index++, trace_identity(run.request->trace_path),
                                             target.module_base, pointer_root_addresses, trace_object_addresses);
    auto& active = run.active_by_thread[thread_identity];
    active.push_back(ActiveInvocation{.invocation_id = run.next_invocation_id++,
                                      .target_runtime_index = target_runtime_index,
                                      .return_address = *return_address,
                                      .snapshot = std::move(snapshot),
                                      .entry_boundary = entry_boundary,
                                      .argument_boundary = argument_boundary,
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
        auto& run = *reinterpret_cast<ReplayRun*>(context);
        if (result.AccessType == TTD::Replay::DataAccessType::Execute) {
            // The audit pass mirrors entry discovery from the extraction pass so tail-JMP invocations retain the
            // same interval boundaries even though TTD exposes no CALL event for their target entry.
            const auto entry = run.entries.find(static_cast<std::uint64_t>(result.Address));
            if (entry != run.entries.end()) {
                const auto thread_identity = static_cast<std::uint32_t>(thread_view->GetThreadInfo().UniqueId);
                begin_audit_target_invocation(run, entry->second, thread_identity,
                                              read_tail_jump_return_address(*thread_view));
            }
            return false;
        }
        if (result.AccessType != TTD::Replay::DataAccessType::Write)
            return false;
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

/// Prepares a same-image indirect call whose observed destination has no recovered function prototype.
/// @param run Replay state containing the loaded module and the target's caller-side call plans.
/// @param owner Active caller invocation receiving the portable mock and executable-slot records.
/// @param owner_target Loaded caller module used to normalize the concrete destination into an RVA.
/// @param callee_entry TTD-observed executable destination; only addresses inside the same loaded image are accepted.
/// @param return_address TTD-observed caller fallthrough used to identify one decoded CALLIND site.
/// @param frame Mock frame being initialized; its argument list remains empty because no callee arity is known.
/// @return True when a unique indirect callsite accepted the destination, even if it marked the owner unsupported.
/// @post Successful frames retain the exact module-relative target and caller-inferred return-register shape.
[[nodiscard]] bool try_begin_unanalyzed_indirect_mock_call(ReplayRun& run, ActiveInvocation& owner,
                                                           const TargetRuntime& owner_target,
                                                           std::uint64_t callee_entry, std::uint64_t return_address,
                                                           ActiveMockCall& frame) {
    if (!owner_target.abi_plan || callee_entry < owner_target.module_base)
        return false;
    const auto callee_rva = callee_entry - owner_target.module_base;
    if (callee_rva >= owner_target.module_size)
        return false;
    const auto return_rva = return_address >= owner_target.module_base ? return_address - owner_target.module_base
                                                                       : std::numeric_limits<std::uint64_t>::max();
    const auto call_site =
        std::ranges::find_if(owner_target.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& candidate) {
            return !candidate.tail_call && candidate.indirect_call && candidate.return_rva == return_rva;
        });
    if (call_site == owner_target.abi_plan->mock_calls.end())
        return false;

    const auto result_plan = owner_target.abi_plan->indirect_call_results.find(call_site->call_site_rva);
    if (result_plan == owner_target.abi_plan->indirect_call_results.end()) {
        mark_invocation_unsupported(
            owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                              std::format("The unprototyped indirect target at RVA 0x{:X} has no caller-side "
                                          "return plan for CALLIND RVA 0x{:X}.",
                                          callee_rva, call_site->call_site_rva),
                              "Refresh the decoded instructions after the indirect call so its result use is "
                              "observable."));
        return true;
    }

    const core::SnapshotFunctionIdentity identity{.module = owner_target.result.target.module,
                                                  .relative_entry = callee_rva};
    frame.supported = true;
    frame.call.callee = identity;
    frame.call.call_ordinal = static_cast<std::uint32_t>(owner.snapshot.mock_calls.size());
    frame.call.verify_arguments = call_site->verify_arguments;
    frame.call.callee_occurrence = static_cast<std::uint32_t>(std::ranges::count_if(
        owner.snapshot.mock_calls, [&](const core::SnapshotMockCall& prior) { return prior.callee == identity; }));
    frame.call_site_rva = call_site->call_site_rva;
    // Do not fabricate callee arguments from residual caller registers. The generated expression still passes its
    // original machine arguments; the dispatcher skips argument comparison when prototype evidence is absent.
    frame.abi.return_fingerprint = result_plan->second.type_fingerprint;
    frame.abi.return_size = result_plan->second.size;
    frame.abi.return_pointee_size = result_plan->second.pointee_size;
    switch (result_plan->second.kind) {
        case SnapshotIndirectResultKind::ignored:
            frame.abi.returns_void = true;
            break;
        case SnapshotIndirectResultKind::integer_scalar:
            break;
        case SnapshotIndirectResultKind::floating_scalar:
            frame.abi.returns_float = true;
            break;
        case SnapshotIndirectResultKind::object_pointer:
            frame.abi.returns_pointer = true;
            break;
    }

    const auto preferred_image_base = run.preferred_image_bases_by_target[owner_target.request_index];
    const auto slot = observed_executable_pointer_slot(owner, owner_target, preferred_image_base,
                                                       call_site->call_site_rva, callee_entry);
    if (!slot) {
        mark_invocation_unsupported(
            owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                              "TTD resolved an unprototyped indirect target but no preceding pointer-sized load "
                              "contained that executable destination.",
                              "Record the vtable or function-pointer storage read in the selected invocation."));
        frame.supported = false;
        return true;
    }
    owner.executable_reference_observations.push_back(SnapshotExecutableReferenceObservation{
        .slot_address = *slot,
        .target_address = callee_entry,
        .target = identity,
        .call_site_rva = call_site->call_site_rva,
    });
    return true;
}

/// Starts a typed same-image callee mock for the active parent invocation, or a fail-closed opaque frame.
/// @param run Ordered replay state containing resolved same-image callee ABIs.
/// @param thread_identity TTD's stable identity for the callback thread.
/// @param callee_entry Loaded entry address reported by a TTD call callback or resolved from a tail-JMP plan.
/// @param return_address Exact caller fallthrough used to match this dynamic return.
/// @param thread_view Callback-scoped registers containing scalar callee arguments.
/// @param planned_tail_call Static tail-JMP site whose arguments were proven unchanged from target entry, or null for
/// an ordinary dynamic CALL.
void begin_mock_call(ReplayRun& run, std::uint32_t thread_identity, std::uint64_t callee_entry,
                     std::uint64_t return_address, const TTD::Replay::IThreadView& thread_view,
                     const SnapshotCallbackMemoryView& memory_view,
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
        const auto stack_pointer = static_cast<std::uint64_t>(thread_view.GetStackPointer());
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
            frame.call.verify_arguments = matched_call_site->verify_arguments;
            frame.effect_ranges_by_argument = matched_call_site->effects_by_argument;
            frame.effect_ranges_by_global = matched_call_site->effects_by_global;
            if (matched_call_site->indirect_call) {
                const auto preferred_image_base = run.preferred_image_bases_by_target[owner_target.request_index];
                const auto slot = observed_executable_pointer_slot(owner, owner_target, preferred_image_base,
                                                                   matched_call_site->call_site_rva, callee_entry);
                if (!slot) {
                    mark_invocation_unsupported(
                        owner,
                        diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "TTD resolved an indirect callee but no preceding pointer-sized load contained "
                                   "that executable destination.",
                                   "Record the function-pointer or vtable slot read in the selected invocation."));
                    frame.supported = false;
                } else {
                    owner.executable_reference_observations.push_back(SnapshotExecutableReferenceObservation{
                        .slot_address = *slot,
                        .target_address = callee_entry,
                        .target = callee->second.identity,
                        .call_site_rva = matched_call_site->call_site_rva,
                    });
                }
            }
        }
        frame.call.arguments.reserve(callee->second.abi.parameter_sizes.size());
        frame.pointer_argument_addresses.resize(callee->second.abi.parameter_sizes.size());
        for (std::size_t ordinal = 0U; ordinal < callee->second.abi.parameter_sizes.size(); ++ordinal) {
            // Direct-tail execute watchpoints run at the JMP after stack/frame restoration, so stack slots are now
            // observed using the callee-entry RSP contract just like register arguments are read from transfer state.
            const auto observed_value = snapshot_argument_value(
                context.Amd64Context, stack_pointer, memory_view, ordinal,
                callee->second.abi.parameter_floating_point[ordinal], callee->second.abi.parameter_sizes[ordinal],
                WindowsX64ArgumentBoundary::callee_entry);
            if (!observed_value) {
                mark_invocation_unsupported(
                    owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                      std::format("TTD could not read positional mock argument {} at the call "
                                                  "boundary.",
                                                  ordinal),
                                      "Use an observable Windows x64 call boundary with readable positional "
                                      "arguments."));
                frame.supported = false;
            }
            const auto value = observed_value.value_or(0U);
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
    } else if (!try_begin_unanalyzed_indirect_mock_call(run, owner, owner_target, callee_entry, return_address,
                                                        frame)) {
        const auto& request_target = run.request->targets[owner_target.request_index];
        const auto callee_rva = callee_entry >= owner_target.module_base ? callee_entry - owner_target.module_base
                                                                         : std::numeric_limits<std::uint64_t>::max();
        const auto analyzed_callee_count = std::ranges::count_if(
            request_target.call_targets, [&](const core::contracts::TraceTestSnapshotCallTarget& candidate) {
                return candidate.identity.relative_entry == callee_rva &&
                       module_identity(candidate.identity.module) == module_identity(owner_target.result.target.module);
            });
        const auto direct_tail_plan_count =
            owner_target.abi_plan ? std::ranges::count_if(owner_target.abi_plan->mock_calls,
                                                          [](const SnapshotMockCallPlan& candidate) {
                                                              return candidate.tail_call && !candidate.indirect_call;
                                                          })
                                  : 0;
        mark_invocation_unsupported(
            owner,
            diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                       std::format("A TTD-observed transfer to module RVA 0x{:X} inside target '{}' at RVA 0x{:X} "
                                   "has no analyzed same-image scalar callee identity (matching analyzed prototypes "
                                   "{}, validated callees {}, planned direct tail calls {}).",
                                   callee_rva, owner_target.result.target.module,
                                   owner_target.result.target.relative_entry, analyzed_callee_count,
                                   owner_target.callees.size(), direct_tail_plan_count),
                       "Refresh the callee prototype, and ensure terminal direct JMPs are classified as "
                       "tail boundaries before replay."));
    }
    run.mock_calls_by_thread[thread_identity].push_back(std::move(frame));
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
    std::uint64_t mock_return_pointer_address{};
    if (!frame.abi.returns_void) {
        const auto return_context = static_cast<CROSS_PLATFORM_CONTEXT>(thread_view.GetCrossPlatformContext());
        const auto value = frame.abi.returns_float ? static_cast<std::uint64_t>(return_context.Amd64Context.Xmm0.Low)
                                                   : thread_view.GetBasicReturnValue();
        if (frame.abi.returns_pointer) {
            mock_return_pointer_address = value;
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
            } else if (const auto captured =
                           capture_mock_return_pointer(*owner, value, frame.abi.return_pointee_size)) {
                // A validated pointer result can introduce a pointee that was not reachable from target inputs.
                // Keep its trace address callback-local and let observed caller accesses determine the copied bytes.
                frame.call.result = core::SnapshotValue{
                    .kind = core::SnapshotValueKind::object_pointer,
                    .type_fingerprint = frame.abi.return_fingerprint,
                    .object = *captured,
                };
            } else {
                mark_invocation_unsupported(
                    *owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A mock returned a pointer whose bounded snapshot object could not be created.",
                                       "Return a readable object pointer with a representable extent, then retry "
                                       "snapshot creation."));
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
    const bool indirect_call_requires_dynamic_effects =
        owner_target.abi_plan &&
        (owner_target.abi_plan->requires_dynamic_memory_plan ||
         std::ranges::any_of(owner_target.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& candidate) {
             return candidate.indirect_call && !candidate.tail_call && candidate.call_site_rva == frame.call_site_rva;
         }));
    if (indirect_call_requires_dynamic_effects) {
        if (!frame.call_site_rva) {
            mark_invocation_unsupported(
                *owner,
                diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                           "A dynamic-path mock returned without a matching decoded caller callsite.",
                           "Refresh the caller's Low-P-code call instruction and regenerate the trace snapshot."));
            return;
        }
        // The selected path determines which bytes the caller observes, so retain the return position and read only
        // those bytes after the path-specific memory proof has produced its mock effect ranges.
        owner->pending_dynamic_mock_effects.push_back(PendingDynamicMockEffectCapture{
            .call_ordinal = frame.call.call_ordinal,
            .callee = frame.call.callee,
            .call_site_rva = frame.call_site_rva,
            .thread_identity = thread_identity,
            .return_position = thread_view.GetPosition(),
            .result_pointer_address = mock_return_pointer_address,
            .pointer_argument_addresses = std::move(frame.pointer_argument_addresses),
        });
    } else {
        for (const auto& [argument, ranges] : frame.effect_ranges_by_argument) {
            if (argument >= frame.pointer_argument_addresses.size() ||
                frame.pointer_argument_addresses[argument] == 0U) {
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
                const auto read =
                    memory_view.query_buffer(address + *offset, TTD::BufferView{bytes.data(), bytes.size()});
                if (read.Memory.Size != bytes.size()) {
                    mark_invocation_unsupported(
                        *owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                           "TTD could not read every byte in a caller-observed mock effect range.",
                                           "Select a trace with complete readable pointee memory at the call return."));
                    return;
                }
                frame.call.effects.push_back(core::SnapshotMemoryValue{
                    .path =
                        core::SnapshotMemoryPath{
                            .root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::mock_argument,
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
                        *owner,
                        diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "A dynamic mock global effect index is negative, overflowing, or out of bounds.",
                                   "Use a nonnegative bounded index into the modeled global object."));
                    return;
                }
                const auto address =
                    resolve_trace_memory_address(memory_view, root_address, range.pointer_path, *offset);
                if (!address) {
                    mark_invocation_unsupported(
                        *owner,
                        diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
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
                                static_cast<std::uint64_t>(guest_fallthrough_instruction_address), *thread_view,
                                memory_view);
            }
            if (entry == run.entries.end())
                return;
            begin_target_invocation(run, entry->second, thread_identity,
                                    static_cast<std::uint64_t>(guest_fallthrough_instruction_address), false,
                                    *thread_view, memory_view);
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

/// Captures terminal indirect tail callees as mocks or starts separately selected indirect-jump targets.
/// @param context Ordered replay state shared by TTD callbacks for this extraction task.
/// @param target_address Destination address reported for the indirect jump.
/// @param thread_view Callback-local arguments, stack pointer, position, and memory supplied by TTD.
void __fastcall indirect_jump_callback(std::uintptr_t context, TTD::GuestAddress target_address,
                                       const TTD::Replay::IThreadView* thread_view) noexcept {
    try {
        if (thread_view == nullptr)
            return;
        auto& run = *reinterpret_cast<ReplayRun*>(context);
        const auto destination = static_cast<std::uint64_t>(target_address);
        const auto thread_identity = static_cast<std::uint32_t>(thread_view->GetThreadInfo().UniqueId);
        const auto active_thread = run.active_by_thread.find(thread_identity);
        const bool has_active_target = active_thread != run.active_by_thread.end() && !active_thread->second.empty();
        const auto mock_thread = run.mock_calls_by_thread.find(thread_identity);
        const bool inside_opaque_callee = mock_thread != run.mock_calls_by_thread.end() &&
                                          !mock_thread->second.empty() &&
                                          (!has_active_target || mock_thread->second.back().owner_invocation_id ==
                                                                     active_thread->second.back().invocation_id);

        if (has_active_target && !inside_opaque_callee) {
            auto& owner = active_thread->second.back();
            const auto& owner_target = run.targets[owner.target_runtime_index];
            if (owner_target.abi_plan) {
                const auto has_indirect_tail_plan =
                    std::ranges::any_of(owner_target.abi_plan->mock_calls, [](const SnapshotMockCallPlan& candidate) {
                        return candidate.tail_call && candidate.indirect_call;
                    });
                if (has_indirect_tail_plan && !run.entries.contains(destination)) {
                    if (run.memory_cursor == nullptr)
                        throw std::runtime_error("The process-wide TTD snapshot memory cursor is unavailable.");
                    const auto callee = owner_target.callees.find(destination);
                    if (callee == owner_target.callees.end()) {
                        mark_invocation_unsupported(
                            owner,
                            diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                                       "TTD observed a terminal indirect tail JMP outside the analyzed same-image "
                                       "callee set.",
                                       "Refresh the terminal indirect transfer candidate set and regenerate the "
                                       "snapshot."));
                        return;
                    }
                    const auto planned_tail_call = std::ranges::find_if(
                        owner_target.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                            return candidate.tail_call && candidate.indirect_call &&
                                   candidate.callee == callee->second.identity;
                        });
                    if (planned_tail_call == owner_target.abi_plan->mock_calls.end()) {
                        const auto callee_rva = destination >= owner_target.module_base
                                                    ? destination - owner_target.module_base
                                                    : std::uint64_t{0U};
                        const auto indirect_tail_candidate_count = std::ranges::count_if(
                            owner_target.abi_plan->mock_calls, [](const SnapshotMockCallPlan& candidate) {
                                return candidate.tail_call && candidate.indirect_call;
                            });
                        const auto relative_entry_candidate_count = std::ranges::count_if(
                            owner_target.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                                return candidate.tail_call && candidate.indirect_call &&
                                       candidate.callee.relative_entry == callee_rva;
                            });
                        const auto callee_pointer_argument_count = std::ranges::count_if(
                            callee->second.abi.pointer_pointee_sizes, [](std::uint32_t size) { return size != 0U; });
                        mark_invocation_unsupported(
                            owner,
                            diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                                       std::format(
                                           "The TTD-resolved terminal indirect callee from '{}' RVA "
                                           "0x{:X} has no matching validated tail-JMP ABI plan (candidate count {}, "
                                           "same-RVA count {}, callee args {}, return {}B/float={}, pointer return={}, "
                                           "pointer args={}, caller return {}B/float={}).",
                                           std::filesystem::path{callee->second.identity.module}.filename().string(),
                                           callee_rva, indirect_tail_candidate_count, relative_entry_candidate_count,
                                           callee->second.abi.parameter_sizes.size(), callee->second.abi.return_size,
                                           callee->second.abi.returns_float, callee->second.abi.returns_pointer,
                                           callee_pointer_argument_count, owner_target.abi_plan->return_size,
                                           owner_target.abi_plan->returns_float),
                                       "Refresh the callback table's analyzed same-image ABI candidates."));
                        return;
                    }
                    SnapshotCallbackMemoryView memory_view{*run.memory_cursor, *thread_view};
                    const auto return_address = read_tail_jump_return_address(*thread_view);
                    if (!return_address) {
                        mark_invocation_unsupported(
                            owner, diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                                              "TTD could not read the owning caller return address at an indirect tail "
                                              "JMP boundary.",
                                              "Regenerate from a trace with a readable Windows x64 entry stack."));
                        return;
                    }
                    begin_mock_call(run, thread_identity, destination, *return_address, *thread_view, memory_view,
                                    std::addressof(*planned_tail_call));
                    return;
                }
            }
        }

        const auto entry = run.entries.find(destination);
        if (entry == run.entries.end())
            return;
        if (run.memory_cursor == nullptr)
            throw std::runtime_error("The process-wide TTD snapshot memory cursor is unavailable.");
        const bool recursive_target_event =
            has_active_target && std::ranges::any_of(active_thread->second, [&](const ActiveInvocation& invocation) {
                return invocation.target_runtime_index == entry->second;
            });
        // The ordinary CALL/RET handler already owns recursive entries, so a matching JMP is not a new invocation.
        if (recursive_target_event)
            return;
        // A selected destination inside a modeled caller's own indirect tail call can still be captured, but the
        // caller frame has no separately observable return boundary and must not be emitted as a valid snapshot.
        if (has_active_target && !inside_opaque_callee)
            discard_tail_called_target(run, thread_identity);

        SnapshotCallbackMemoryView memory_view{*run.memory_cursor, *thread_view};
        begin_target_invocation(run, entry->second, thread_identity, read_tail_jump_return_address(*thread_view), true,
                                *thread_view, memory_view);
    } catch (...) {
        reinterpret_cast<ReplayRun*>(context)->callback_failed.store(true, std::memory_order_release);
    }
}

/// Retains the concrete instruction order for active memory-bearing CFG snapshots without recording branch choices.
/// @param context Ordered replay state shared by callbacks for this extraction operation.
/// @param access Execute-watchpoint event identifying the machine instruction currently being executed.
/// @param thread_view Callback-local register state used to identify the executed instruction and owning thread.
/// @return False to reject each stop event after observing it, allowing the full trace replay to continue.
bool __fastcall dynamic_instruction_callback(std::uintptr_t context,
                                             const TTD::Replay::ICursorView::MemoryWatchpointResult& access,
                                             const TTD::Replay::IThreadView* thread_view) noexcept {
    try {
        if (thread_view == nullptr)
            return false;
        auto& run = *reinterpret_cast<ReplayRun*>(context);
        const auto thread_identity = static_cast<std::uint32_t>(thread_view->GetThreadInfo().UniqueId);
        const auto runtime_instruction = static_cast<std::uint64_t>(access.Address);
        const auto selected_entry = run.entries.find(runtime_instruction);
        const auto active_thread = run.active_by_thread.find(thread_identity);
        const bool selected_entry_is_active =
            selected_entry != run.entries.end() && active_thread != run.active_by_thread.end() &&
            std::ranges::any_of(active_thread->second, [&](const ActiveInvocation& invocation) {
                return invocation.target_runtime_index == selected_entry->second;
            });
        if (selected_entry != run.entries.end() && !selected_entry_is_active) {
            // Optimized tail calls have no CALL event, so the selected function's own first instruction is the
            // only reliable entry boundary. Its Windows x64 stack still contains the original caller return PC.
            if (run.memory_cursor == nullptr)
                throw std::runtime_error("The process-wide TTD snapshot memory cursor is unavailable.");
            SnapshotCallbackMemoryView memory_view{*run.memory_cursor, *thread_view};
            begin_target_invocation(run, selected_entry->second, thread_identity,
                                    read_tail_jump_return_address(*thread_view), true, *thread_view, memory_view);
            ++run.execute_observed_target_entry_count;
        }

        const auto updated_active_thread = run.active_by_thread.find(thread_identity);
        if (updated_active_thread == run.active_by_thread.end() || updated_active_thread->second.empty())
            return false;

        // Nested selected invocations own their own instructions; otherwise only a path-enabled top frame records.
        for (auto invocation = updated_active_thread->second.rbegin();
             invocation != updated_active_thread->second.rend(); ++invocation) {
            const auto& target_runtime = run.targets[invocation->target_runtime_index];
            if (!target_needs_dynamic_instruction_observation(target_runtime))
                continue;
            if (runtime_instruction < target_runtime.module_base)
                continue;
            const auto runtime_rva = runtime_instruction - target_runtime.module_base;
            const auto& analyzed_target = run.request->targets[target_runtime.request_index];
            const auto& instruction_indexes = run.instruction_indexes_by_target_rva[target_runtime.request_index];
            const auto instruction_index = instruction_indexes.find(runtime_rva);
            if (instruction_index == instruction_indexes.end() ||
                instruction_index->second >= run.normalized_instructions_by_target[target_runtime.request_index].size())
                continue;
            const auto& instruction =
                run.normalized_instructions_by_target[target_runtime.request_index][instruction_index->second];
            const auto tail_call =
                std::ranges::find_if(target_runtime.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                    return candidate.tail_call && candidate.call_site_rva == runtime_rva;
                });
            const auto indirect_call =
                std::ranges::find_if(target_runtime.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                    return !candidate.tail_call && candidate.indirect_call && candidate.call_site_rva == runtime_rva;
                });
            const bool dynamic_memory_plan = target_runtime.abi_plan->requires_dynamic_memory_plan;
            if (!dynamic_memory_plan && tail_call == target_runtime.abi_plan->mock_calls.end() &&
                indirect_call == target_runtime.abi_plan->mock_calls.end())
                continue;
            const auto& position = thread_view->GetPosition();
            const core::SnapshotPosition snapshot_position{static_cast<std::uint64_t>(position.Sequence),
                                                           static_cast<std::uint64_t>(position.Steps)};
            // Ignore duplicate watchpoint delivery at one exact TTD position while retaining later loop visits to
            // the same address as distinct concrete executions.
            if (!invocation->dynamic_instruction_observations.empty()) {
                const auto& previous = invocation->dynamic_instruction_observations.back();
                if (previous.instruction_address == instruction.key.address.offset &&
                    previous.position == snapshot_position)
                    return false;
            }
            constexpr std::size_t maximum_observed_instructions = 1'000'000U;
            if (invocation->executed_instruction_addresses.size() >= maximum_observed_instructions) {
                mark_invocation_unsupported(
                    *invocation,
                    diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                               "The observed invocation exceeded the one-million-instruction dynamic proof bound.",
                               "Use a shorter bounded trace invocation or lower its actual loop iteration count."));
                return false;
            }
            const auto preferred_image_base = run.preferred_image_bases_by_target[target_runtime.request_index];
            const auto normalize_guest_address = [&](std::uint64_t address_value) -> std::optional<std::uint64_t> {
                if (address_value < preferred_image_base ||
                    address_value - preferred_image_base >= target_runtime.module_size)
                    return address_value;
                const auto relative_address = address_value - preferred_image_base;
                if (relative_address > std::numeric_limits<std::uint64_t>::max() - target_runtime.module_base)
                    return std::nullopt;
                return target_runtime.module_base + relative_address;
            };
            const auto callback_memory_reader = [&](std::uint64_t address_value,
                                                    std::uint32_t size) -> std::optional<std::vector<std::uint8_t>> {
                const auto guest_address = normalize_guest_address(address_value);
                if (!guest_address || size == 0U)
                    return std::nullopt;
                std::vector<std::uint8_t> bytes(size);
                const auto query = thread_view->QueryMemoryBuffer(TTD::GuestAddress{*guest_address},
                                                                  TTD::BufferView{bytes.data(), bytes.size()});
                if (query.Memory.Size != bytes.size())
                    return std::nullopt;
                return bytes;
            };
            const auto register_context =
                static_cast<CROSS_PLATFORM_CONTEXT>(thread_view->GetCrossPlatformContext()).Amd64Context;
            const auto callback_storage_reader =
                [&](const core::StorageLocation& storage) -> std::optional<std::vector<std::uint8_t>> {
                if (storage.space.name() == "register")
                    return read_snapshot_amd64_register(register_context, storage);
                if (storage.space.name() == "ram")
                    return callback_memory_reader(storage.offset, storage.size);
                return std::nullopt;
            };
            if (tail_call != target_runtime.abi_plan->mock_calls.end() && !tail_call->indirect_call) {
                if (tail_call->callee.relative_entry >= target_runtime.module_size ||
                    tail_call->callee.relative_entry >
                        std::numeric_limits<std::uint64_t>::max() - target_runtime.module_base) {
                    mark_invocation_unsupported(
                        *invocation, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                                "A direct tail-JMP destination lies outside the loaded target module.",
                                                "Refresh the analyzed same-image tail-callee identity."));
                    return false;
                }
                if (run.memory_cursor == nullptr)
                    throw std::runtime_error("The process-wide TTD snapshot memory cursor is unavailable.");
                SnapshotCallbackMemoryView memory_view{*run.memory_cursor, *thread_view};
                begin_mock_call(run, thread_identity, target_runtime.module_base + tail_call->callee.relative_entry,
                                invocation->return_address, *thread_view, memory_view, std::addressof(*tail_call));
                // A tail-only watchpoint exists solely to capture final ABI values immediately before the JMP.
                if (!dynamic_memory_plan)
                    return false;
            }
            auto interpreted =
                interpret_snapshot_instruction(instruction, callback_storage_reader, callback_memory_reader);
            ++run.dynamic_instruction_observation_count;
            SnapshotDynamicInstructionObservation observation{.instruction_address = instruction.key.address.offset,
                                                              .position = snapshot_position};
            if (!interpreted) {
                if (!invocation->dynamic_pcode_failure)
                    invocation->dynamic_pcode_failure = std::move(interpreted.error());
                ++run.dynamic_pcode_failure_count;
            } else {
                observation.memory_accesses = std::move(*interpreted);
                run.dynamic_memory_access_observation_count += observation.memory_accesses.size();
                for (auto& memory_access : observation.memory_accesses) {
                    const auto guest_address = normalize_guest_address(memory_access.address);
                    if (!guest_address) {
                        if (!invocation->dynamic_pcode_failure)
                            invocation->dynamic_pcode_failure = SnapshotPcodeInterpreterFailure{
                                .instruction_address = instruction.key.address.offset,
                                .operation_index = memory_access.operation_index,
                                .opcode = memory_access.kind == SnapshotPcodeAccessKind::read
                                              ? core::PcodeOpcode::load
                                              : core::PcodeOpcode::store,
                                .reason = "The effective address overflows the loaded module mapping.",
                            };
                        ++run.dynamic_pcode_failure_count;
                        observation.memory_accesses.clear();
                        break;
                    }
                    memory_access.address = *guest_address;
                }
            }
            invocation->executed_instruction_addresses.push_back(instruction.key.address.offset);
            invocation->dynamic_instruction_observations.push_back(std::move(observation));
            // An execute watchpoint requests a replay stop; reject each hit after copying its instruction identity.
            return false;
        }
        return false;
    } catch (...) {
        reinterpret_cast<ReplayRun*>(context)->callback_failed.store(true, std::memory_order_release);
        return false;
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
            // Summarize recovered mock-callee ABI facts without adding callee identities or values to telemetry.
            recode::runtime::telemetry::log(
                recode::runtime::telemetry::Severity::debug, "trace_test_snapshot",
                "Inferred Windows x64 ABI locations for recovered mock callees",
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
    run.normalized_instructions_by_target.resize(request.targets.size());
    run.instruction_indexes_by_target_rva.resize(request.targets.size());
    run.instruction_indexes_by_target_address.resize(request.targets.size());
    run.preferred_image_bases_by_target.resize(request.targets.size());
    for (std::size_t target_index = 0U; target_index < request.targets.size(); ++target_index) {
        const auto& requested_target = request.targets[target_index];
        if (requested_target.function.key.entry.offset < requested_target.identity.relative_entry) {
            const auto runtime_target = std::ranges::find(run.targets, target_index, &TargetRuntime::request_index);
            if (runtime_target != run.targets.end() && target_needs_dynamic_instruction_observation(*runtime_target))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A dynamic-path target entry cannot be normalized to its preferred module image base.",
                    "Refresh the analyzed function address and module-relative identity."));
            continue;
        }
        const auto preferred_image_base =
            requested_target.function.key.entry.offset - requested_target.identity.relative_entry;
        run.preferred_image_bases_by_target[target_index] = preferred_image_base;
        run.normalized_instructions_by_target[target_index] =
            normalize_snapshot_proof_instructions(requested_target.instructions, requested_target.pointer_width);
        auto& by_rva = run.instruction_indexes_by_target_rva[target_index];
        auto& by_address = run.instruction_indexes_by_target_address[target_index];
        for (std::size_t instruction_index = 0U;
             instruction_index < run.normalized_instructions_by_target[target_index].size(); ++instruction_index) {
            const auto& instruction = run.normalized_instructions_by_target[target_index][instruction_index];
            const auto absolute_address = instruction.key.address.offset;
            if (absolute_address < preferred_image_base)
                continue;
            const auto relative_address = absolute_address - preferred_image_base;
            by_rva.try_emplace(relative_address, instruction_index);
            by_address.try_emplace(absolute_address, instruction_index);
        }
    }
    run.audit_next_invocation_indices.resize(run.targets.size());
    run.cursor = cursor.get();
    run.memory_cursor = memory_cursor.get();
    cursor->SetReplayFlags(TTD::Replay::ReplayFlags::ReplayAllSegmentsWithoutFiltering |
                           TTD::Replay::ReplayFlags::ReplaySegmentsSequentially);
    cursor->SetReplayProgressCallback(progress_callback, reinterpret_cast<std::uintptr_t>(&run));
    cursor->SetCallReturnCallback(call_return_callback, reinterpret_cast<std::uintptr_t>(&run));
    cursor->SetIndirectJumpCallback(indirect_jump_callback, reinterpret_cast<std::uintptr_t>(&run));
    const bool needs_dynamic_instruction_observation =
        std::ranges::any_of(run.targets, target_needs_dynamic_instruction_observation);
    const bool needs_target_entry_observation =
        std::ranges::any_of(run.targets, [](const TargetRuntime& target) { return target.abi_plan.has_value(); });
    std::optional<telemetry::Span> dynamic_path_span;
    if (needs_dynamic_instruction_observation || needs_target_entry_observation) {
        dynamic_path_span.emplace("debugger.trace_test_snapshot.execution_observation",
                                  telemetry::current_operation_id(), telemetry::SpanKind::internal, "debugger");
        dynamic_path_span->attribute("snapshot.dynamic_target_count",
                                     static_cast<std::int64_t>(std::ranges::count_if(
                                         run.targets, target_needs_dynamic_instruction_observation)));
        dynamic_path_span->attribute("snapshot.entry_target_count", static_cast<std::int64_t>(std::ranges::count_if(
                                                                        run.targets, [](const TargetRuntime& target) {
                                                                            return target.abi_plan.has_value();
                                                                        })));
        dynamic_path_span->result("watchpoints_registering");
        std::set<std::pair<std::uint64_t, std::uint64_t>> registered_code_ranges;
        std::uint64_t entry_watchpoints_registered{};
        for (const auto& target_runtime : run.targets) {
            if (!target_runtime.abi_plan)
                continue;
            const auto& target = request.targets[target_runtime.request_index];
            if (target.function.key.entry.offset < target.identity.relative_entry)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "A dynamic-path target entry cannot be normalized to its module image base.",
                                      "Refresh the analyzed function address and module-relative identity."));
            const auto preferred_image_base = target.function.key.entry.offset - target.identity.relative_entry;
            const auto install_execute_watchpoint = [&](std::uint64_t rva, std::uint64_t size) {
                if (size == 0U || rva >= target_runtime.module_size || size > target_runtime.module_size - rva ||
                    rva > std::numeric_limits<std::uint64_t>::max() - target_runtime.module_base)
                    return false;
                const auto absolute_start = target_runtime.module_base + rva;
                if (!registered_code_ranges.emplace(absolute_start, size).second)
                    return true;
                return cursor->AddMemoryWatchpoint(TTD::Replay::MemoryWatchpointData{
                    .Address = TTD::GuestAddress{absolute_start},
                    .Size = size,
                    .AccessMask = TTD::Replay::DataAccessMask::Execute,
                });
            };
            const auto entry_is_covered_by = [&](std::uint64_t first_rva, std::uint64_t past_last_rva) {
                return target.identity.relative_entry >= first_rva && target.identity.relative_entry < past_last_rva;
            };
            if (target_runtime.abi_plan->requires_dynamic_memory_plan) {
                auto first_rva = std::numeric_limits<std::uint64_t>::max();
                std::uint64_t past_last_rva{};
                for (const auto& instruction : target.instructions) {
                    if (instruction.length == 0U || instruction.key.address.offset < preferred_image_base)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::invalid_argument,
                            "A dynamic-path instruction has no bounded image-relative address or length.",
                            "Refresh the decoded instruction listing and retry snapshot extraction."));
                    const auto rva = instruction.key.address.offset - preferred_image_base;
                    if (rva >= target_runtime.module_size || instruction.length > target_runtime.module_size - rva)
                        return std::unexpected(
                            core::Error::make(core::DiagnosticCode::invalid_argument,
                                              "A dynamic-path instruction extends beyond its loaded module image.",
                                              "Refresh the analyzed module size and instruction addresses."));
                    first_rva = std::min(first_rva, rva);
                    past_last_rva = std::max(past_last_rva, rva + instruction.length);
                }
                if (first_rva == std::numeric_limits<std::uint64_t>::max() || past_last_rva <= first_rva ||
                    !install_execute_watchpoint(first_rva, past_last_rva - first_rva))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "TTD could not install an execute watchpoint for the decoded dynamic-path target range.",
                        "Refresh the analyzed function body and use a TTD Replay runtime that supports execute "
                        "watchpoints."));
                if (!entry_is_covered_by(first_rva, past_last_rva)) {
                    if (!install_execute_watchpoint(target.identity.relative_entry, 1U))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "TTD could not install an execute watchpoint at the selected target entry.",
                            "Refresh the function entry and use a TTD Replay runtime that supports execute "
                            "watchpoints."));
                    ++entry_watchpoints_registered;
                }
                continue;
            }
            if (!install_execute_watchpoint(target.identity.relative_entry, 1U))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "TTD could not install an execute watchpoint at the selected target entry.",
                    "Refresh the function entry and use a TTD Replay runtime that supports execute watchpoints."));
            ++entry_watchpoints_registered;
            for (const auto& transfer : target_runtime.abi_plan->mock_calls) {
                if (!transfer.tail_call && !transfer.indirect_call)
                    continue;
                const auto instruction_index =
                    run.instruction_indexes_by_target_rva[target_runtime.request_index].find(transfer.call_site_rva);
                if (instruction_index == run.instruction_indexes_by_target_rva[target_runtime.request_index].end() ||
                    instruction_index->second >=
                        run.normalized_instructions_by_target[target_runtime.request_index].size())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "An indirect or tail-transfer plan has no decoded instruction at its normalized callsite RVA.",
                        "Refresh the instruction listing and regenerate the snapshot."));
                const auto& instruction =
                    run.normalized_instructions_by_target[target_runtime.request_index][instruction_index->second];
                if (instruction.length == 0U || !install_execute_watchpoint(transfer.call_site_rva, instruction.length))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "TTD could not install an execute watchpoint at an indirect-call or tail-transfer site.",
                        "Refresh the analyzed transfer site or use a TTD Replay runtime with execute-watchpoint "
                        "support."));
            }
        }
        dynamic_path_span->attribute("snapshot.entry_watchpoints_registered",
                                     static_cast<std::int64_t>(entry_watchpoints_registered));
        cursor->SetMemoryWatchpointCallback(dynamic_instruction_callback, reinterpret_cast<std::uintptr_t>(&run));
        cursor->SetEventMask(TTD::Replay::EventMask::MemoryWatchpoint);
    }
    cursor->SetPosition(TTD::Replay::Position::Min);
    const auto started = std::chrono::steady_clock::now();
    const auto replay_result = cursor->ReplayForward();
    if (dynamic_path_span) {
        const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started);
        const auto bounded_count = [](std::uint64_t count) {
            return static_cast<std::int64_t>(
                std::min<std::uint64_t>(count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
        };
        dynamic_path_span->attribute("snapshot.dynamic_path.duration_ms", elapsed.count());
        dynamic_path_span->attribute("snapshot.dynamic_path.instruction_observations",
                                     bounded_count(run.dynamic_instruction_observation_count));
        dynamic_path_span->attribute("snapshot.dynamic_path.memory_access_observations",
                                     bounded_count(run.dynamic_memory_access_observation_count));
        dynamic_path_span->attribute("snapshot.dynamic_path.pcode_failures",
                                     bounded_count(run.dynamic_pcode_failure_count));
        dynamic_path_span->attribute("snapshot.execute_observed_target_entries",
                                     bounded_count(run.execute_observed_target_entry_count));
        if (replay_result.StopReason == TTD::Replay::EventType::Error ||
            replay_result.StopReason == TTD::Replay::EventType::Interrupted || !error_reporting.message().empty()) {
            dynamic_path_span->result("replay_failed");
            dynamic_path_span->fail("TTD dynamic-path replay did not complete successfully.");
        } else if (task_cancellation.stop_requested() || operation_cancellation.stop_requested() ||
                   run.cancellation_observed.load(std::memory_order_acquire)) {
            dynamic_path_span->result("cancelled");
        } else if (run.callback_failed.load(std::memory_order_acquire)) {
            dynamic_path_span->result("callback_failed");
            dynamic_path_span->fail("A snapshot execution-observation callback rejected its bounded observation.");
        } else {
            dynamic_path_span->result("replay_completed");
        }
        // End this stage span before the independent concurrent-mutation audit starts a second replay pass.
        dynamic_path_span.reset();
    }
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
                // Preserve the underlying invocation evidence beside the structural error so a hermetic-state
                // contradiction points back to the earlier TTD decision that produced it.
                auto validation_message = valid.error().message;
                for (const auto& snapshot_diagnostic : snapshot.diagnostics)
                    validation_message += std::format("; snapshot diagnostic: {}", snapshot_diagnostic.message);
                target.result.diagnostics.push_back(
                    diagnostic(core::SnapshotDiagnosticCode::unsupported_abi, std::move(validation_message),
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
            // Count only slot relocations that made it into an atomically published runnable snapshot.
            result.function_pointer_slots_captured += snapshot.function_pointers.size();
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
