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
import recode.observability.telemetry;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_abi;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_json;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_interpreter;
import :model;
import :proof;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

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

/// Determines whether a target needs concrete execute events before its snapshot can be called hermetic.
/// @param target Resolved target and ABI plan whose body coverage is checked against concrete TTD execution.
/// @return True for every admitted target so H05 can reject an executed instruction omitted from its decoded body.
[[nodiscard]] bool target_needs_dynamic_instruction_observation(const TargetRuntime& target) {
    return target.abi_plan.has_value();
}

/// Tells replay whether this target requires an ordered per-invocation proof.
/// @param target Resolved target whose ABI plan identifies call and tail-transfer sites.
/// @return True when memory effects or indirect transfers require a concrete ordered path; scalar-only bodies retain
/// the static ABI proof after complete execute coverage has been checked.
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

/// Summarizes candidate pointer reads near an indirect call without exposing trace addresses or pointer values.
/// @param invocation Active invocation whose ordered instruction-local memory observations are being diagnosed.
/// @param preferred_image_base Preferred image base used to normalize the callsite RVA.
/// @param call_site_rva Module-relative CALLIND address used as the bounded search center.
/// @return Counts of observed instructions and nearby pointer-sized reads suitable for a sanitized diagnostic.
[[nodiscard]] std::string pointer_slot_search_summary(const ActiveInvocation& invocation,
                                                      std::uint64_t preferred_image_base,
                                                      std::uint64_t call_site_rva) {
    if (call_site_rva > std::numeric_limits<std::uint64_t>::max() - preferred_image_base)
        return " The callsite address could not be normalized.";
    const auto call_site_address = preferred_image_base + call_site_rva;
    std::size_t nearby_pointer_reads{};
    std::size_t nearby_instruction_count{};
    for (const auto& observation : invocation.dynamic_instruction_observations) {
        if (observation.instruction_address <= call_site_address &&
            call_site_address - observation.instruction_address <= 64U) {
            ++nearby_instruction_count;
            nearby_pointer_reads += static_cast<std::size_t>(std::ranges::count_if(
                observation.memory_accesses, [](const SnapshotPcodeMemoryAccess& access) {
                    return access.kind == SnapshotPcodeAccessKind::read && access.bytes.size() == sizeof(std::uint64_t);
                }));
        }
    }
    return std::format(" Observed {} target instructions overall and {} instructions with {} pointer-sized reads "
                       "within 64 bytes of the callsite.",
                       invocation.dynamic_instruction_observations.size(), nearby_instruction_count,
                       nearby_pointer_reads);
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

/// Preserves every captured non-pointer input byte in the final oracle and rejects unexplained trace mutations.
/// @param invocation Active portable snapshot containing entry input bytes, outputs, mock effects, and trace roots.
/// @param target Loaded target metadata used when an input path begins at a module-relative global.
/// @param entry_memory_view Process-wide memory view at the target's entry boundary, used to anchor paths before the
/// target can mutate pointers that those paths traverse.
/// @param final_memory_view Process-wide memory view at the target's normal return boundary, used to re-read the fixed
/// entry addresses after execution.
/// @post Final bytes for captured inputs are compared by the SDK; pointer slots stay in the normalized edge contract.
/// @return No value; unreadable or unexplained input mutations mark the invocation non-hermetic.
void validate_input_memory_stability_at_target_exit(ActiveInvocation& invocation, const TargetRuntime& target,
                                                    SnapshotCallbackMemoryView& entry_memory_view,
                                                    const SnapshotCallbackMemoryView& final_memory_view) {
    const auto resolve_at_entry = [&](const core::SnapshotMemoryPath& path) {
        // Entry and return views share one ordered cursor; reset before every switch so a mutable pointer is read from
        // the exact state that established the captured input object's address.
        entry_memory_view.positioned = false;
        return resolve_snapshot_trace_path(invocation, target, path, entry_memory_view);
    };
    const auto read_at_target_exit = [&](std::uint64_t address, TTD::BufferView buffer) {
        // A prior entry-path resolution moved the shared cursor back in time, so return reads must reposition too.
        final_memory_view.positioned = false;
        return final_memory_view.query_buffer(address, buffer);
    };
    const auto invalidate_return_view = [&]() noexcept {
        // The cursor may finish at entry, so the caller must not reuse a cached return position after this check.
        final_memory_view.positioned = false;
    };
    const auto modeled_write_covers = [&](const std::vector<core::SnapshotMemoryValue>& values, std::uint64_t address) {
        return std::ranges::any_of(values, [&](const core::SnapshotMemoryValue& value) {
            const auto value_address = resolve_at_entry(value.path);
            return value_address && address >= *value_address && address - *value_address < value.bytes.size();
        });
    };
    const auto modeled_pointer_edge_covers = [&](std::uint64_t address) {
        return std::ranges::any_of(invocation.snapshot.expected_pointer_edges,
                                   [&](const core::SnapshotPointerEdge& edge) {
            const auto source = invocation.trace_object_addresses.find(edge.source_object_id);
            if (source == invocation.trace_object_addresses.end() ||
                edge.source_offset > std::numeric_limits<std::uint64_t>::max() - source->second)
                return false;
            const auto slot_address = source->second + edge.source_offset;
            return address >= slot_address && address - slot_address < sizeof(std::uint64_t);
        });
    };
    std::vector<core::SnapshotMemoryValue> final_input_values;
    for (const auto& input : invocation.snapshot.inputs) {
        // Resolve the object identity before the target can retarget a pointer path, then compare those same bytes at exit.
        const auto address = resolve_at_entry(input.path);
        if (!address || input.bytes.size() > std::numeric_limits<std::uint64_t>::max() - *address) {
            mark_invocation_unsupported(
                invocation,
                diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                           "An entry-memory input path cannot be verified at the target's return "
                           "boundary.",
                           "Regenerate from a trace with complete readable input objects and stable paths."));
            invalidate_return_view();
            return;
        }
        std::vector<std::uint8_t> final_bytes(input.bytes.size());
        const auto read = read_at_target_exit(*address, TTD::BufferView{final_bytes.data(), final_bytes.size()});
        if (read.Memory.Size != final_bytes.size()) {
            mark_invocation_unsupported(
                invocation, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "TTD could not re-read every byte in an entry-memory input at function "
                                       "return.",
                                       "Select a trace with complete memory for the captured input object."));
            invalidate_return_view();
            return;
        }
        for (std::size_t byte_index = 0U; byte_index < input.bytes.size(); ++byte_index) {
            const auto byte_address = *address + byte_index;
            if (modeled_write_covers(invocation.snapshot.expected_outputs, byte_address))
                continue;
            // Pointer bytes have ASLR-independent entry/final identities, so the edge contract supersedes a raw-byte
            // input-preservation check for precisely the bytes in that pointer slot.
            if (modeled_pointer_edge_covers(byte_address))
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
                invalidate_return_view();
                return;
            }
        }

        // Captured inputs are observable state even when the target leaves them unchanged. Split around pointer
        // slots so ASLR-dependent bytes remain represented only by the normalized edge contract above.
        std::size_t byte_index{};
        while (byte_index < final_bytes.size()) {
            while (byte_index < final_bytes.size() && modeled_pointer_edge_covers(*address + byte_index))
                ++byte_index;
            if (byte_index == final_bytes.size())
                break;
            const auto begin = byte_index;
            while (byte_index < final_bytes.size() && !modeled_pointer_edge_covers(*address + byte_index))
                ++byte_index;
            if (begin > std::numeric_limits<std::uint64_t>::max() - input.path.byte_offset) {
                mark_invocation_unsupported(
                    invocation, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                           "A preserved input byte range overflows its portable object offset.",
                                           "Regenerate with bounded input ranges and pointer paths."));
                invalidate_return_view();
                return;
            }
            auto path = input.path;
            path.byte_offset += begin;
            final_input_values.push_back(core::SnapshotMemoryValue{
                .path = std::move(path),
                .bytes = std::vector<std::uint8_t>(
                    final_bytes.begin() + static_cast<std::ptrdiff_t>(begin),
                    final_bytes.begin() + static_cast<std::ptrdiff_t>(byte_index)),
            });
        }
    }
    invocation.snapshot.expected_outputs.insert(invocation.snapshot.expected_outputs.end(),
                                                  std::make_move_iterator(final_input_values.begin()),
                                                  std::make_move_iterator(final_input_values.end()));
    invalidate_return_view();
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

/// Captures an image-relative pointer target when final object state publishes a module-global destination.
/// @param invocation Active snapshot whose portable object table and trace-local address map receive the alias.
/// @param target Loaded module bounds and stable module name used to form the image-relative identity.
/// @param address Nonzero pointer observed in a final pointer slot; the process address is never serialized.
/// @param minimum_size Required target extent, or zero when only stable pointer identity is needed.
/// @return Existing or newly aliased module-global object reference, or no value for pointers outside the image.
/// @post New objects use a module-relative alias and retain the trace address only in the private replay map.
[[nodiscard]] std::optional<core::SnapshotObjectReference>
capture_module_global_pointer_target(ActiveInvocation& invocation, const TargetRuntime& target,
                                     std::uint64_t address, std::uint32_t minimum_size) {
    constexpr std::uint64_t maximum_object_extent = 64U * 1024U;
    if (address == 0U || address < target.module_base)
        return std::nullopt;
    const auto relative_address = address - target.module_base;
    const auto bounded_size = std::max<std::uint64_t>(minimum_size, 1U);
    if (relative_address >= target.module_size || bounded_size > maximum_object_extent ||
        bounded_size > target.module_size - relative_address)
        return std::nullopt;

    if (const auto normalized = normalize_observed_pointer(invocation, address, minimum_size))
        return normalized;

    // Reuse an exact module-global alias if another pointer slot already introduced this image address.
    const auto existing = std::ranges::find_if(invocation.snapshot.objects, [&](const core::SnapshotObject& object) {
        return std::ranges::any_of(object.aliases, [&](const core::SnapshotMemoryPath& alias) {
            return alias.root.kind == core::SnapshotRootKind::module_global &&
                   alias.root.module == target.result.target.module && alias.root.relative_address == relative_address &&
                   alias.byte_offset == 0U && alias.steps.empty();
        });
    });
    if (existing != invocation.snapshot.objects.end()) {
        invocation.trace_object_addresses.insert_or_assign(existing->object_id, address);
        return core::SnapshotObjectReference{.object_id = existing->object_id, .offset = 0U};
    }

    const auto last_object =
        std::ranges::max_element(invocation.snapshot.objects, {}, &core::SnapshotObject::object_id);
    if (last_object != invocation.snapshot.objects.end() &&
        last_object->object_id == std::numeric_limits<std::uint64_t>::max())
        return std::nullopt;
    const auto object_id =
        last_object == invocation.snapshot.objects.end() ? std::uint64_t{1U} : last_object->object_id + 1U;
    // A final vtable may be installed only at function exit; a one-byte alias is sufficient to relocate its identity.
    invocation.snapshot.objects.push_back(core::SnapshotObject{
        .object_id = object_id,
        .byte_size = bounded_size,
        .alignment = 1U,
        .aliases = {core::SnapshotMemoryPath{
            .root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::module_global,
                                             .module = target.result.target.module,
                                             .relative_address = relative_address}}}});
    invocation.trace_object_addresses.emplace(object_id, address);
    return core::SnapshotObjectReference{.object_id = object_id, .offset = 0U};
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

/// Coalesces duplicate or overlapping observations into stable, disjoint memory-value ranges.
/// @param invocation Active snapshot whose hermetic status records conflicting boundary evidence.
/// @param values Snapshot memory records that may contain caller and callee observations of the same bytes.
/// @post Equal overlaps are represented once; conflicting values mark the containing invocation unsupported.
void normalize_snapshot_memory_values(ActiveInvocation& invocation,
                                      std::vector<core::SnapshotMemoryValue>& values) {
    /// Collects bytes sharing one normalized memory root and pointer route before rebuilding contiguous ranges.
    struct EffectPathBytes {
        /// Root identity used by the snapshot runtime to select an argument, return object, or global.
        core::SnapshotMemoryRoot root;
        /// Pointer-field offsets traversed from the stable root to the recorded effect bytes.
        std::vector<core::SnapshotPathStep> steps;
        /// Final byte values indexed by root-relative offset.
        std::map<std::uint64_t, std::uint8_t> bytes;
    };
    std::vector<EffectPathBytes> grouped_effects;
    for (const auto& effect : values) {
        auto group = std::ranges::find_if(grouped_effects, [&](const EffectPathBytes& candidate) {
            return candidate.root == effect.path.root && candidate.steps == effect.path.steps;
        });
        if (group == grouped_effects.end()) {
            grouped_effects.push_back(EffectPathBytes{.root = effect.path.root, .steps = effect.path.steps});
            group = std::prev(grouped_effects.end());
        }
        for (std::size_t index = 0U; index < effect.bytes.size(); ++index) {
            if (index > std::numeric_limits<std::uint64_t>::max() - effect.path.byte_offset) {
                mark_invocation_unsupported(
                    invocation, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                           "A mock effect byte range overflows its normalized memory offset.",
                                           "Regenerate the snapshot after refreshing the callee's bounded memory "
                                           "effects."));
                break;
            }
            const auto offset = effect.path.byte_offset + index;
            const auto [existing, inserted] = group->bytes.emplace(offset, effect.bytes[index]);
            if (!inserted && existing->second != effect.bytes[index])
                mark_invocation_unsupported(
                    invocation, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                           "Two call-boundary observations disagree about the same normalized "
                                           "memory byte.",
                                           "Regenerate from a trace with consistent callee-return memory "
                                           "observations."));
        }
    }

    values.clear();
    for (const auto& group : grouped_effects) {
        auto byte = group.bytes.begin();
        while (byte != group.bytes.end()) {
            const auto start = byte->first;
            auto previous = byte->first;
            std::vector<std::uint8_t> bytes{byte->second};
            ++byte;
            while (byte != group.bytes.end() && previous != std::numeric_limits<std::uint64_t>::max() &&
                   byte->first == previous + 1U) {
                previous = byte->first;
                bytes.push_back(byte->second);
                ++byte;
            }
            values.push_back(core::SnapshotMemoryValue{
                .path = core::SnapshotMemoryPath{.root = group.root, .steps = group.steps, .byte_offset = start},
                .bytes = std::move(bytes),
            });
        }
    }
}

/// Normalizes a concrete call argument only when it already points into an object captured by the target invocation.
/// @param invocation Active target record containing the already-normalized object graph.
/// @param target Loaded target image used to bound global roots during pointer normalization.
/// @param address Concrete trace address to validate against that graph.
/// @param pointee_size Minimum byte extent required from the candidate object interior.
/// @return A stable object ID and interior offset only when the trace address belongs to a captured object.
[[nodiscard]] std::optional<core::SnapshotObjectReference> normalize_mock_pointer(
    const ActiveInvocation& invocation, const TargetRuntime& target, std::uint64_t address,
    std::uint32_t pointee_size);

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
                   (candidate.callee.module.empty() || candidate.callee == pending.callee);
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
            auto pointer_address = argument < pending.pointer_argument_addresses.size()
                                      ? pending.pointer_argument_addresses[argument]
                                      : std::uint64_t{};
            if (pointer_address == 0U && argument < call.arguments.size()) {
                auto& captured_argument = call.arguments[argument];
                if (captured_argument.kind == core::SnapshotValueKind::object_pointer && captured_argument.object) {
                    // The portable object identity survives when an older unknown ABI path omitted its transient raw
                    // pointer slot; recover the trace address only from the invocation's already captured object map.
                    const auto object_address =
                        invocation.trace_object_addresses.find(captured_argument.object->object_id);
                    if (object_address != invocation.trace_object_addresses.end() &&
                        captured_argument.object->offset <=
                            std::numeric_limits<std::uint64_t>::max() - object_address->second)
                        pointer_address = object_address->second + captured_argument.object->offset;
                } else if (captured_argument.kind == core::SnapshotValueKind::scalar &&
                           captured_argument.bytes.size() == sizeof(std::uint64_t)) {
                    // P-code can prove that an unknown eight-byte ABI value roots an observed effect after call entry;
                    // only publish it as a pointer when its concrete address normalizes to an existing graph object.
                    std::uint64_t observed_address{};
                    for (std::size_t byte = 0U; byte < captured_argument.bytes.size(); ++byte)
                        observed_address |= static_cast<std::uint64_t>(captured_argument.bytes[byte]) << (byte * 8U);
                    if (const auto normalized = normalize_mock_pointer(invocation, target, observed_address, 1U)) {
                        pointer_address = observed_address;
                        captured_argument.kind = core::SnapshotValueKind::object_pointer;
                        captured_argument.object = *normalized;
                        captured_argument.bytes.clear();
                    }
                }
            }
            if (pointer_address == 0U) {
                mark_invocation_unsupported(
                    invocation,
                    diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                               std::format("A dynamically observed mock effect for pointer argument {} has no "
                                           "non-null pointer value at its return ({} pointer slots, {} normalized "
                                           "arguments, callsite RVA 0x{:X}).",
                                           argument, pending.pointer_argument_addresses.size(), call.arguments.size(),
                                           *pending.call_site_rva),
                               "Verify the unprototyped callee's positional pointer evidence and keep its caller-visible "
                               "effect rooted in a modeled object."));
                return;
            }
            for (const auto& range : ranges) {
                const auto offset = resolve_snapshot_range_offset(range, invocation.snapshot.arguments);
                const auto root_address = pointer_address;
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
        // Dynamic memory proof can cover bytes already captured from the callee's full pointer-object diff.
        normalize_snapshot_memory_values(invocation, call.effects);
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
                                                     std::uint64_t instruction_address,
                                                     const SnapshotPcodeMemoryAccess& access) {
    if (access.bytes.empty())
        return false;
    // Exact PUSH/POP save pairs were replaced by synthetic proof-local copies; their concrete machine accesses are
    // verified by that pairing, while their process addresses belong to the original frame and must not be captured.
    if (plan.normalized_stack_memory_operations.contains({instruction_address, access.operation_index}))
        return true;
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
        // A proven pointer-edge slot has its own normalized entry/final topology contract, so its STORE is modeled
        // even when the changed pointer bytes are deliberately excluded from ordinary scalar output ranges.
        if ((read_access && covered(plan.input_memory_ranges[argument])) ||
            covered(plan.output_memory_ranges[argument]) ||
            covered(plan.pointer_edges_by_argument[argument]))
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
        // Global pointer slots are compared through normalized edge identity instead of leaking their raw address
        // bytes into scalar outputs.
        if ((read_access && covered(global.input_ranges)) || covered(global.output_ranges) ||
            covered(global.pointer_edges))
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
/// Ensures pending global output paths have an isolated object alias before snapshot finalization.
/// @param invocation Active snapshot whose object aliases may already contain the global root.
/// @param output Pending final output rooted in one module-relative global range.
/// @return True when the bounded path can be resolved by the SDK after serialization.
[[nodiscard]] bool ensure_pending_output_global_object(ActiveInvocation& invocation,
                                                       const PendingMockOutputObservation& output);

/// Completes one target invocation and records the values visible at its matching return boundary.
/// @param run Ordered replay state containing resolved targets, trace cursors, and invocation frames.
/// @param thread_identity TTD thread whose active invocation stack is being completed.
/// @param active_index Index of the matching invocation in that thread's stack.
/// @param thread_view Callback-local register and return state at the target completion boundary.
/// @param memory_view Historical process-wide TTD memory at the target completion boundary.
/// @post A hermetic snapshot is retained only after call, output, pointer, and interference checks succeed.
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
            // The static ABI proof can synthesize positional RCX metadata for an implicit C++ receiver. Replay must
            // analyze the same canonical signature shape or its per-argument vectors no longer share one ordinal map.
            if (dynamic_target.function.signature)
                normalize_windows_x64_implicit_this(*dynamic_target.function.signature,
                                                    dynamic_target.parameter_types);
            const auto& callback_instructions = run.normalized_instructions_by_target[target.request_index];
            const auto& instruction_indexes = run.instruction_indexes_by_target_address[target.request_index];
            dynamic_target.instructions.clear();
            dynamic_target.instructions.reserve(active.executed_instruction_addresses.size());
            bool missing_instruction{};
            for (const auto address : active.executed_instruction_addresses) {
                const auto index = instruction_indexes.find(address);
                if (index == instruction_indexes.end() || index->second >= callback_instructions.size() ||
                    index->second >= requested_target.instructions.size()) {
                    missing_instruction = true;
                    break;
                }
                // Retain original P-code here: the callback's whole-body normalization cannot know which mutually
                // exclusive epilogue this invocation selected when it paired register saves and restores.
                dynamic_target.instructions.push_back(requested_target.instructions[index->second]);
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
                    const auto callback_instruction_index = instruction_indexes.find(observation.instruction_address);
                    if (callback_instruction_index == instruction_indexes.end() ||
                        callback_instruction_index->second >= callback_instructions.size()) {
                        observations_consistent = false;
                        break;
                    }
                    const auto& instruction = callback_instructions[callback_instruction_index->second];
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
                // Re-pair private register saves against only this concrete path, so an alternate epilogue can restore
                // the same saved register without inheriting a cold sibling branch's stack-operation match.
                dynamic_target.instructions = normalize_snapshot_proof_instructions(
                    dynamic_target.instructions, dynamic_target.pointer_width, true);
                dynamic_abi_plan = *invocation_abi_plan;
                dynamic_abi_plan->normalized_stack_memory_operations =
                    normalized_stack_memory_operation_identities(dynamic_target.instructions);
                // The request remains immutable, so restore the canonical prototype—including any p-code-evidenced
                // entry parameters and validated register locations—onto this invocation-local observed-path copy.
                if (dynamic_abi_plan->normalized_target_signature)
                    dynamic_target.function.signature = *dynamic_abi_plan->normalized_target_signature;
                dynamic_target.parameter_types = dynamic_abi_plan->normalized_parameter_types;
                if (dynamic_target.function.signature)
                    restore_windows_x64_parameter_storage(*dynamic_target.function.signature,
                                                          dynamic_abi_plan->parameter_sizes,
                                                          dynamic_abi_plan->parameter_floating_point);
                // A path-specific rebuild must not inherit effects learned for a different candidate or cold branch;
                // the dynamic proof below repopulates only the mock identities and writes observed in this interval.
                for (auto& call : dynamic_abi_plan->mock_calls) {
                    call.effects_by_argument.clear();
                    call.effects_by_global.clear();
                    call.pcode_proven_pointer_arguments.clear();
                }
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
                    dynamic_target, *dynamic_abi_plan, target.module_size, true, active.snapshot.mock_calls,
                    active.dynamic_instruction_observations, target.module_base, active.pointer_root_addresses);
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
                    // Rebuilding the entry graph must retain any uncertainty already found while observing this
                    // invocation; otherwise an earlier unsupported boundary could be serialized as hermetic.
                    rebuilt_snapshot.hermetic = active.snapshot.hermetic;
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
                                                                      entry_memory_view, observation.instruction_address,
                                                                      access))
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
                                std::size_t captured_mock_effect_count{};
                                std::size_t captured_mock_effect_bytes{};
                                std::string captured_mock_effect_paths;
                                for (const auto& mock_call : active.snapshot.mock_calls)
                                    for (const auto& effect : mock_call.effects) {
                                        ++captured_mock_effect_count;
                                        captured_mock_effect_bytes += effect.bytes.size();
                                        captured_mock_effect_paths += std::format(
                                            "[call={},arg={},offset={},bytes={}]", mock_call.call_ordinal,
                                            effect.path.root.call_argument_index, effect.path.byte_offset,
                                            effect.bytes.size());
                                    }
                                std::size_t proven_mock_effect_range_count{};
                                std::size_t proven_mock_effect_bytes{};
                                for (const auto& mock_call : dynamic_abi_plan->mock_calls) {
                                    for (const auto& [argument, ranges] : mock_call.effects_by_argument) {
                                        static_cast<void>(argument);
                                        proven_mock_effect_range_count += ranges.size();
                                        for (const auto& range : ranges)
                                            proven_mock_effect_bytes += range.size;
                                    }
                                    for (const auto& [global, ranges] : mock_call.effects_by_global) {
                                        static_cast<void>(global);
                                        proven_mock_effect_range_count += ranges.size();
                                        for (const auto& range : ranges)
                                            proven_mock_effect_bytes += range.size;
                                    }
                                }
                                std::string stack_range_paths;
                                for (const auto& range : dynamic_abi_plan->stack_memory_ranges)
                                    stack_range_paths += std::format("[entry-rsp{}:{}B]",
                                                                     range.entry_stack_displacement, range.size);
                                const auto entry_stack = active.entry_boundary.stack_pointer;
                                std::string access_stack_delta = "outside-signed-range";
                                if (access.address >= entry_stack) {
                                    const auto displacement = access.address - entry_stack;
                                    if (displacement <= static_cast<std::uint64_t>(
                                                            std::numeric_limits<std::int64_t>::max()))
                                        access_stack_delta = std::format("+{}", displacement);
                                } else {
                                    const auto displacement = entry_stack - access.address;
                                    if (displacement <= static_cast<std::uint64_t>(
                                                            std::numeric_limits<std::int64_t>::max()))
                                        access_stack_delta = std::format("-{}", displacement);
                                    else if (displacement == static_cast<std::uint64_t>(
                                                                 std::numeric_limits<std::int64_t>::max()) + 1U)
                                        access_stack_delta = std::to_string(std::numeric_limits<std::int64_t>::min());
                                }
                                mark_invocation_unsupported(
                                    active,
                                    diagnostic(
                                        core::SnapshotDiagnosticCode::unsupported_abi,
                                        std::format("Concrete Low-P-code {} at target instruction RVA "
                                                    "0x{:X}, operation {}, is not covered by any proven "
                                                    "argument, global, or caller-observed mock-effect range "
                                                    "(access bytes {}, observed mock calls {}, captured effects {} "
                                                    "covering {} bytes {}, proven mock effect ranges {} covering {} "
                                                    "bytes, entry-RSP-relative access {}, stack ranges {}).",
                                                    access.kind == SnapshotPcodeAccessKind::read ? "read" : "write",
                                                    instruction_rva, access.operation_index,
                                                    access.bytes.size(), active.snapshot.mock_calls.size(),
                                                    captured_mock_effect_count, captured_mock_effect_bytes,
                                                    captured_mock_effect_paths, proven_mock_effect_range_count,
                                                    proven_mock_effect_bytes, access_stack_delta,
                                                    stack_range_paths.empty() ? "none" : stack_range_paths),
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
    for (const auto& pending_output : active.pending_mock_outputs) {
        if (pending_output.size == 0U || pending_output.trace_address >
                                             std::numeric_limits<std::uint64_t>::max() - pending_output.size) {
            mark_invocation_unsupported(
                active, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                   "A mock-produced final output has an invalid trace extent.",
                                   "Regenerate with a bounded call output rooted in target-visible memory."));
            continue;
        }
        if (!ensure_pending_output_global_object(active, pending_output)) {
            mark_invocation_unsupported(
                active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "A mock-produced module-global output has no bounded isolated object alias.",
                                   "Use a direct same-image global range with a stable module-relative identity."));
            continue;
        }
        std::vector<std::uint8_t> bytes(pending_output.size);
        const auto read = memory_view.query_buffer(pending_output.trace_address,
                                                   TTD::BufferView{bytes.data(), bytes.size()});
        if (read.Memory.Size != bytes.size()) {
            mark_invocation_unsupported(
                active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "TTD could not read a complete mock-produced output at target return.",
                                   "Select a trace with readable final object bytes and retry snapshot creation."));
            continue;
        }
        const auto existing = std::ranges::find(active.snapshot.expected_outputs, pending_output.path,
                                                &core::SnapshotMemoryValue::path);
        if (existing == active.snapshot.expected_outputs.end())
            active.snapshot.expected_outputs.push_back(core::SnapshotMemoryValue{
                .path = pending_output.path,
                .bytes = std::move(bytes),
            });
        else
            existing->bytes = std::move(bytes);
    }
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
    std::vector<core::SnapshotPointerEdge> mock_return_pointer_outputs;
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
            if (range.pointer_edge) {
                if (range.size != sizeof(std::uint64_t)) {
                    mark_invocation_unsupported(
                        active, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                           "A mock-return pointer edge does not occupy one complete Windows x64 slot.",
                                           "Use an aligned eight-byte pointer field in the bounded returned object."));
                    continue;
                }
                const auto source = normalize_observed_pointer(active, *address,
                                                               static_cast<std::uint32_t>(sizeof(std::uint64_t)));
                const auto observed_pointer = read_trace_pointer(memory_view, *address);
                if (!source || !observed_pointer) {
                    mark_invocation_unsupported(
                        active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                           "A caller-written pointer field in a mock-return object could not be read "
                                           "or assigned a bounded source object.",
                                           "Keep the pointer slot inside a captured mock-return allocation."));
                    continue;
                }
                std::optional<core::SnapshotObjectReference> final_target;
                if (*observed_pointer != 0U) {
                    final_target = normalize_observed_pointer(active, *observed_pointer, 0U);
                    if (!final_target)
                        final_target = capture_module_global_pointer_target(active, target, *observed_pointer, 0U);
                    if (!final_target) {
                        mark_invocation_unsupported(
                            active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                               "A mock-return pointer field targets an object outside the bounded "
                                               "invocation graph.",
                                               "Capture the destination through a bounded mock return or module "
                                               "global before publishing the edge."));
                        continue;
                    }
                }
                mock_return_pointer_outputs.push_back(core::SnapshotPointerEdge{
                    .source_object_id = source->object_id,
                    .source_offset = source->offset,
                    .target = final_target,
                });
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
    // Static path ranges and mock-produced final values can describe the same output bytes at one return boundary.
    normalize_snapshot_memory_values(active, active.snapshot.expected_outputs);
    // Entry edges initialize the isolated object graph; a second normalized edge set records where those same slots
    // point after the target returns, so pointer replacement and nulling become observable outputs.
    active.snapshot.expected_pointer_edges.clear();
    active.snapshot.expected_pointer_edges.reserve(active.snapshot.pointer_edges.size());
    for (const auto& entry_edge : active.snapshot.pointer_edges) {
        const auto source = active.trace_object_addresses.find(entry_edge.source_object_id);
        if (source == active.trace_object_addresses.end() ||
            entry_edge.source_offset > std::numeric_limits<std::uint64_t>::max() - source->second) {
            mark_invocation_unsupported(
                active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "A pointer slot lost its callback-local source object before final graph capture.",
                                   "Regenerate after preserving a bounded source object for every pointer edge."));
            continue;
        }
        const auto observed_pointer = read_trace_pointer(memory_view, source->second + entry_edge.source_offset);
        if (!observed_pointer) {
            mark_invocation_unsupported(
                active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   "TTD could not read a complete pointer slot at the target return boundary.",
                                   "Select a trace with readable final pointer storage and retry snapshot creation."));
            continue;
        }
        std::optional<core::SnapshotObjectReference> final_target;
        if (*observed_pointer != 0U) {
            final_target = normalize_observed_pointer(active, *observed_pointer, 0U);
            if (!final_target)
                final_target = capture_module_global_pointer_target(active, target, *observed_pointer, 0U);
            if (!final_target) {
                mark_invocation_unsupported(
                    active, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                       "A final pointer edge targets memory outside the entry object graph.",
                                       "Capture the newly published object with a bounded lifetime and stable root."));
                continue;
            }
        }
        active.snapshot.expected_pointer_edges.push_back(core::SnapshotPointerEdge{
            .source_object_id = entry_edge.source_object_id,
            .source_offset = entry_edge.source_offset,
            .target = final_target,
        });
    }
    // A target can link freshly returned objects after their allocation boundary; preserve that final topology too.
    for (auto& edge : mock_return_pointer_outputs) {
        const auto existing = std::ranges::find_if(active.snapshot.expected_pointer_edges, [&](const auto& candidate) {
            return candidate.source_object_id == edge.source_object_id && candidate.source_offset == edge.source_offset;
        });
        if (existing == active.snapshot.expected_pointer_edges.end())
            active.snapshot.expected_pointer_edges.push_back(std::move(edge));
        else
            existing->target = std::move(edge.target);
    }
    // A second actor may change a global after a mocked call; do not emit the stale boundary value as a valid snapshot.
    validate_mock_effects_at_target_exit(active, target, memory_view);
    SnapshotCallbackMemoryView entry_memory_view{*run.memory_cursor, active.entry_boundary.thread_identity,
                                                 active.entry_boundary.position};
    validate_input_memory_stability_at_target_exit(active, target, entry_memory_view, memory_view);
    // Input-derived final ranges can alias explicit target or mock outputs; coalesce them before validating/serializing.
    normalize_snapshot_memory_values(active, active.snapshot.expected_outputs);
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

/// Saves only call-entry bytes for already modeled pointer arguments so mock-return diffs include output-only writes.
/// @param owner Active tested-function invocation whose object identities remain stable through the call boundary.
/// @param frame Mock call being initialized with normalized argument values and pointer addresses.
/// @param memory_view TTD memory view at the callee entry boundary.
/// @post Readable pointer-object bytes and known pointer-slot identities are retained only for this replay.
void capture_mock_pointer_entry_state(ActiveInvocation& owner, ActiveMockCall& frame,
                                     const SnapshotCallbackMemoryView& memory_view) {
    frame.pointer_argument_entry_bytes.resize(frame.call.arguments.size());
    for (std::size_t ordinal = 0U; ordinal < frame.call.arguments.size(); ++ordinal) {
        const auto& argument = frame.call.arguments[ordinal];
        if (argument.kind != core::SnapshotValueKind::object_pointer || !argument.object ||
            ordinal >= frame.pointer_argument_addresses.size() || frame.pointer_argument_addresses[ordinal] == 0U)
            continue;
        const auto object = std::ranges::find(owner.snapshot.objects, argument.object->object_id,
                                              &core::SnapshotObject::object_id);
        const auto object_address = owner.trace_object_addresses.find(argument.object->object_id);
        if (object == owner.snapshot.objects.end() || object_address == owner.trace_object_addresses.end() ||
            argument.object->offset > object->byte_size ||
            argument.object->offset > std::numeric_limits<std::uint64_t>::max() - object_address->second) {
            mark_invocation_unsupported(
                owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                  "A mock pointer argument has no bounded entry object for output capture.",
                                  "Pass a pointer rooted in a complete modeled object and regenerate the snapshot."));
            frame.supported = false;
            continue;
        }
        // A call pointer may name one element inside a much larger modeled root. Read only its ABI pointee and
        // caller-observed ranges; reading the root's whole extent at every callback made qsort traces needlessly slow
        // and crossed unmapped pages when the root used the conservative dynamic-address ceiling.
        std::uint64_t extent = ordinal < frame.abi.pointer_pointee_sizes.size()
                                   ? frame.abi.pointer_pointee_sizes[ordinal]
                                   : 0U;
        extent = std::max<std::uint64_t>(extent, 1U);
        if (const auto planned_ranges = frame.effect_ranges_by_argument.find(static_cast<std::uint32_t>(ordinal));
            planned_ranges != frame.effect_ranges_by_argument.end()) {
            for (const auto& range : planned_ranges->second) {
                if (!range.pointer_path.empty()) {
                    extent = object->byte_size - argument.object->offset;
                    break;
                }
                const auto offset = resolve_snapshot_range_offset(range, owner.snapshot.arguments);
                if (!offset || *offset > 64U * 1024U || range.size > 64U * 1024U - *offset) {
                    mark_invocation_unsupported(
                        owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                          "A mock pointer effect has no bounded call-entry extent.",
                                          "Use a nonnegative, bounded pointer effect range and regenerate the snapshot."));
                    frame.supported = false;
                    extent = 0U;
                    break;
                }
                extent = std::max(extent, *offset + range.size);
            }
        }
        if (extent != 0U) {
            const auto known_extent_end = argument.object->offset + extent;
            for (const auto& edge : owner.snapshot.pointer_edges) {
                if (edge.source_object_id != argument.object->object_id ||
                    edge.source_offset < argument.object->offset ||
                    edge.source_offset >= known_extent_end ||
                    edge.source_offset - argument.object->offset > 64U * 1024U - sizeof(std::uint64_t))
                    continue;
                extent = std::max(extent, edge.source_offset - argument.object->offset + sizeof(std::uint64_t));
            }
        }
        if (extent == 0U || extent > object->byte_size - argument.object->offset ||
            extent > 64U * 1024U || extent > std::numeric_limits<std::uint64_t>::max() -
                                                  frame.pointer_argument_addresses[ordinal]) {
            if (frame.supported)
                mark_invocation_unsupported(
                    owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                      "A mock pointer argument has no readable bounded call-entry extent.",
                                      "Capture the complete modeled pointee and its observed output range."));
            frame.supported = false;
            continue;
        }
        if (extent == 0U)
            continue;
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(extent));
        const auto read = memory_view.query_buffer(frame.pointer_argument_addresses[ordinal],
                                                   TTD::BufferView{bytes.data(), bytes.size()});
        if (read.Memory.Size != bytes.size()) {
            mark_invocation_unsupported(
                owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                  "TTD could not read a complete modeled pointer object at the mock entry boundary.",
                                  "Select a trace with readable call-boundary object bytes and retry snapshot creation."));
            frame.supported = false;
            continue;
        }
        frame.pointer_argument_entry_bytes[ordinal] = std::move(bytes);

        // Only pre-modeled pointer slots can be normalized without guessing object layout or allocation identity.
        const auto object_end = argument.object->offset + extent;
        for (const auto& edge : owner.snapshot.pointer_edges) {
            if (edge.source_object_id != argument.object->object_id || edge.source_offset < argument.object->offset ||
                edge.source_offset > object_end || sizeof(std::uint64_t) > object_end - edge.source_offset ||
                std::ranges::any_of(frame.pointer_slot_entry_values, [&](const SnapshotMockPointerSlotEntry& item) {
                    return item.source_object_id == edge.source_object_id && item.source_offset == edge.source_offset;
                }))
                continue;
            if (edge.source_offset > std::numeric_limits<std::uint64_t>::max() - object_address->second)
                continue;
            const auto pointer = read_trace_pointer(memory_view, object_address->second + edge.source_offset);
            if (!pointer) {
                mark_invocation_unsupported(
                    owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                      "TTD could not read a modeled pointer slot at the mock entry boundary.",
                                      "Select a trace with readable pointer fields at every mock boundary."));
                frame.supported = false;
                continue;
            }
            std::optional<core::SnapshotObjectReference> normalized;
            if (*pointer != 0U) {
                normalized = normalize_observed_pointer(owner, *pointer, 0U);
                if (!normalized) {
                    mark_invocation_unsupported(
                        owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                          "A call-entry pointer field targets an object outside the modeled graph.",
                                          "Capture the pointed object with a stable root before recording this call."));
                    frame.supported = false;
                    continue;
                }
            }
            frame.pointer_slot_entry_values.push_back(SnapshotMockPointerSlotEntry{
                .source_object_id = edge.source_object_id,
                .source_offset = edge.source_offset,
                .target = normalized,
            });
        }
    }
}

/// Turns call-boundary byte changes into mock effects and pointer changes into normalized edge effects.
/// @param owner Active tested-function invocation that owns the captured object graph.
/// @param frame Completed mock call whose entry bytes were saved before entering the callee.
/// @param memory_view TTD memory view at the callee return boundary.
/// @post Only changed bytes and known pointer slots are attached to the mock; unrooted pointer changes fail closed.
void capture_mock_pointer_output_diffs(ActiveInvocation& owner, ActiveMockCall& frame,
                                      const SnapshotCallbackMemoryView& memory_view) {
    for (std::size_t ordinal = 0U; ordinal < frame.pointer_argument_entry_bytes.size(); ++ordinal) {
        const auto& entry_bytes = frame.pointer_argument_entry_bytes[ordinal];
        if (entry_bytes.empty() || ordinal >= frame.call.arguments.size() ||
            ordinal >= frame.pointer_argument_addresses.size() || frame.pointer_argument_addresses[ordinal] == 0U)
            continue;
        const auto& argument = frame.call.arguments[ordinal];
        if (argument.kind != core::SnapshotValueKind::object_pointer || !argument.object)
            continue;
        std::vector<std::uint8_t> return_bytes(entry_bytes.size());
        const auto read = memory_view.query_buffer(frame.pointer_argument_addresses[ordinal],
                                                   TTD::BufferView{return_bytes.data(), return_bytes.size()});
        if (read.Memory.Size != return_bytes.size()) {
            mark_invocation_unsupported(
                owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                  "TTD could not read a complete modeled pointer object at the mock return boundary.",
                                  "Select a trace with readable call-boundary object bytes and retry snapshot creation."));
            continue;
        }
        const auto object = std::ranges::find(owner.snapshot.objects, argument.object->object_id,
                                              &core::SnapshotObject::object_id);
        if (object == owner.snapshot.objects.end()) {
            mark_invocation_unsupported(
                owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                  "A mock pointer effect lost its normalized source object.",
                                  "Regenerate the snapshot after refreshing the caller's pointer roots."));
            continue;
        }
        const auto pointer_slot_offset = [&](const SnapshotMockPointerSlotEntry& slot)
            -> std::optional<std::size_t> {
            if (slot.source_object_id != argument.object->object_id ||
                slot.source_offset < argument.object->offset)
                return std::nullopt;
            const auto displacement = slot.source_offset - argument.object->offset;
            if (displacement > entry_bytes.size() || sizeof(std::uint64_t) > entry_bytes.size() - displacement)
                return std::nullopt;
            return static_cast<std::size_t>(displacement);
        };
        for (const auto& slot : frame.pointer_slot_entry_values) {
            const auto displacement = pointer_slot_offset(slot);
            if (!displacement || std::ranges::equal(
                                     std::span<const std::uint8_t>{entry_bytes}.subspan(*displacement,
                                                                                      sizeof(std::uint64_t)),
                                     std::span<const std::uint8_t>{return_bytes}.subspan(*displacement,
                                                                                       sizeof(std::uint64_t))))
                continue;
            std::uint64_t pointer{};
            std::memcpy(std::addressof(pointer), return_bytes.data() + *displacement, sizeof(pointer));
            std::optional<core::SnapshotObjectReference> normalized;
            if (pointer != 0U) {
                normalized = normalize_observed_pointer(owner, pointer, 0U);
                if (!normalized) {
                    mark_invocation_unsupported(
                        owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                          "A mock changed a modeled pointer slot to an object outside the captured "
                                          "graph.",
                                          "Capture the newly published object with a stable bounded root."));
                    continue;
                }
            }
            frame.call.pointer_effects.push_back(core::SnapshotPointerEdge{
                .source_object_id = slot.source_object_id,
                .source_offset = slot.source_offset,
                .target = normalized,
            });
        }

        // Pointer bytes require normalized fixups; only disjoint scalar diffs can be copied as ordinary effects.
        std::size_t cursor{};
        while (cursor < entry_bytes.size()) {
            const auto containing_slot = std::ranges::find_if(
                frame.pointer_slot_entry_values, [&](const SnapshotMockPointerSlotEntry& slot) {
                    const auto displacement = pointer_slot_offset(slot);
                    return displacement && cursor >= *displacement &&
                           cursor - *displacement < sizeof(std::uint64_t);
                });
            if (containing_slot != frame.pointer_slot_entry_values.end()) {
                const auto displacement = *pointer_slot_offset(*containing_slot);
                cursor = displacement + sizeof(std::uint64_t);
                continue;
            }
            if (entry_bytes[cursor] == return_bytes[cursor]) {
                ++cursor;
                continue;
            }
            const auto begin = cursor++;
            while (cursor < entry_bytes.size() && entry_bytes[cursor] != return_bytes[cursor] &&
                   std::ranges::none_of(frame.pointer_slot_entry_values,
                                        [&](const SnapshotMockPointerSlotEntry& slot) {
                                            const auto displacement = pointer_slot_offset(slot);
                                            return displacement && cursor >= *displacement &&
                                                   cursor - *displacement < sizeof(std::uint64_t);
                                        }))
                ++cursor;
            auto effect_bytes = std::vector<std::uint8_t>(
                return_bytes.begin() + static_cast<std::ptrdiff_t>(begin),
                return_bytes.begin() + static_cast<std::ptrdiff_t>(cursor));
            frame.call.effects.push_back(core::SnapshotMemoryValue{
                .path = core::SnapshotMemoryPath{
                    .root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::mock_argument,
                                                     .call_ordinal = frame.call.call_ordinal,
                                                     .call_argument_index = static_cast<std::uint32_t>(ordinal)},
                    .byte_offset = begin,
                },
                .bytes = effect_bytes,
            });
            const auto stable_alias = std::ranges::find_if(object->aliases, [](const core::SnapshotMemoryPath& alias) {
                return alias.root.kind == core::SnapshotRootKind::function_argument ||
                       alias.root.kind == core::SnapshotRootKind::this_pointer ||
                       alias.root.kind == core::SnapshotRootKind::module_global;
            });
            if (stable_alias != object->aliases.end() &&
                stable_alias->byte_offset <= std::numeric_limits<std::uint64_t>::max() - argument.object->offset &&
                stable_alias->byte_offset + argument.object->offset <=
                    std::numeric_limits<std::uint64_t>::max() - begin &&
                begin <= std::numeric_limits<std::uint64_t>::max() - frame.pointer_argument_addresses[ordinal]) {
                auto output_path = *stable_alias;
                output_path.byte_offset += argument.object->offset + begin;
                owner.pending_mock_outputs.push_back(PendingMockOutputObservation{
                    .path = std::move(output_path),
                    .trace_address = frame.pointer_argument_addresses[ordinal] + begin,
                    .size = static_cast<std::uint32_t>(effect_bytes.size()),
                });
            }
        }
    }
}

/// Captures output-only direct globals written by an opaque same-image callee.
/// @param owner Tested invocation that will receive the mock effect and final output expectation.
/// @param owner_target Loaded target image used to validate the callee's module-relative global roots.
/// @param frame Completed call boundary whose analyzed callee ABI identifies written global ranges.
/// @param memory_view Historical TTD memory view immediately after the callee returns.
/// @post Supported direct-global writes are attached to the mock and sampled again at target completion; nested
/// global pointer paths remain unsupported until their full object graph can be normalized.
void capture_mock_global_output_diffs(ActiveInvocation& owner, const TargetRuntime& owner_target,
                                     ActiveMockCall& frame, const SnapshotCallbackMemoryView& memory_view) {
    if (frame.abi.global_memory.empty())
        return;
    if (module_identity(frame.call.callee.module) != module_identity(owner_target.result.target.module)) {
        mark_invocation_unsupported(
            owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                              "A direct callee's output-only global belongs to a different image than the selected "
                              "target.",
                              "Use a same-image callee or add a cross-module global relocation contract."));
        return;
    }
    for (const auto& global : frame.abi.global_memory) {
        for (const auto& range : global.output_ranges) {
            if (range.dynamic_offset || !range.pointer_path.empty() || range.size == 0U ||
                range.offset > std::numeric_limits<std::uint64_t>::max() - global.relative_address ||
                global.relative_address + range.offset >= owner_target.module_size ||
                range.size > owner_target.module_size - global.relative_address - range.offset ||
                global.relative_address + range.offset >
                    std::numeric_limits<std::uint64_t>::max() - owner_target.module_base) {
                mark_invocation_unsupported(
                    owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                      "An output-only callee global is not a bounded direct range in the selected "
                                      "image.",
                                      "Use a statically bounded same-image global write without an indexed or "
                                      "pointer-derived path."));
                continue;
            }
            const auto trace_address = owner_target.module_base + global.relative_address + range.offset;
            std::vector<std::uint8_t> bytes(range.size);
            const auto read = memory_view.query_buffer(trace_address, TTD::BufferView{bytes.data(), bytes.size()});
            if (read.Memory.Size != bytes.size()) {
                mark_invocation_unsupported(
                    owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                      "TTD could not read a complete direct-global output at the callee return "
                                      "boundary.",
                                      "Select a trace with readable callee global storage and retry extraction."));
                continue;
            }
            const core::SnapshotMemoryPath path{
                .root = core::SnapshotMemoryRoot{.kind = core::SnapshotRootKind::module_global,
                                                 .module = frame.call.callee.module,
                                                 .relative_address = global.relative_address},
                .byte_offset = range.offset,
            };
            frame.call.effects.push_back(core::SnapshotMemoryValue{.path = path, .bytes = bytes});
            owner.pending_mock_outputs.push_back(PendingMockOutputObservation{
                .path = path,
                .trace_address = trace_address,
                .size = range.size,
            });
        }
    }
}

/// Adds a bounded arena alias for an output-only module global before the SDK resolves its mock effect.
/// @param invocation Snapshot being finalized after its original TTD invocation completed.
/// @param output Final mock output path and trace address used to recover the global root's runtime address.
/// @return True when the output root is already represented or receives a valid new object alias.
/// @post The object's trace address remains callback-local while the snapshot persists only module/RVA identity.
[[nodiscard]] bool ensure_pending_output_global_object(ActiveInvocation& invocation,
                                                       const PendingMockOutputObservation& output) {
    if (output.path.root.kind != core::SnapshotRootKind::module_global)
        return true;
    if (!output.path.steps.empty())
        return std::ranges::any_of(invocation.snapshot.objects, [&](const core::SnapshotObject& object) {
            return std::ranges::any_of(object.aliases, [&](const core::SnapshotMemoryPath& alias) {
                return alias.root.kind == core::SnapshotRootKind::module_global &&
                       module_identity(alias.root.module) == module_identity(output.path.root.module) &&
                       alias.root.relative_address == output.path.root.relative_address &&
                       alias.steps == output.path.steps;
            });
        });
    if (output.path.root.module.empty() || output.path.byte_offset > 64U * 1024U || output.size == 0U ||
        output.size > 64U * 1024U - output.path.byte_offset || output.trace_address < output.path.byte_offset)
        return false;
    const auto root_address = output.trace_address - output.path.byte_offset;
    const auto existing = std::ranges::find_if(invocation.snapshot.objects, [&](const core::SnapshotObject& object) {
        return std::ranges::any_of(object.aliases, [&](const core::SnapshotMemoryPath& alias) {
            return alias.root.kind == core::SnapshotRootKind::module_global &&
                   module_identity(alias.root.module) == module_identity(output.path.root.module) &&
                   alias.root.relative_address == output.path.root.relative_address && alias.steps.empty() &&
                   alias.byte_offset == 0U;
        });
    });
    if (existing != invocation.snapshot.objects.end()) {
        if (output.path.byte_offset > std::numeric_limits<std::uint64_t>::max() - output.size)
            return false;
        existing->byte_size = std::max(existing->byte_size, output.path.byte_offset + output.size);
        const auto traced = invocation.trace_object_addresses.find(existing->object_id);
        if (traced != invocation.trace_object_addresses.end())
            return traced->second == root_address;
        invocation.trace_object_addresses.emplace(existing->object_id, root_address);
        return true;
    }
    if (invocation.snapshot.objects.size() == std::numeric_limits<std::uint64_t>::max())
        return false;
    const auto maximum_object = std::ranges::max_element(invocation.snapshot.objects, {},
                                                          &core::SnapshotObject::object_id);
    if (maximum_object != invocation.snapshot.objects.end() &&
        maximum_object->object_id == std::numeric_limits<std::uint64_t>::max())
        return false;
    const auto next_object_id = maximum_object == invocation.snapshot.objects.end() ? 1U
                                                                                     : maximum_object->object_id + 1U;
    invocation.snapshot.objects.push_back(core::SnapshotObject{
        .object_id = next_object_id,
        .byte_size = output.path.byte_offset + output.size,
        .alignment = 1U,
        .aliases = {core::SnapshotMemoryPath{
            .root = output.path.root,
        }},
    });
    invocation.trace_object_addresses.emplace(next_object_id, root_address);
    return true;
}

/// Reads a bounded byte range from one loaded trace image without exporting its absolute address.
/// @param module Loaded image whose RVA and extent constrain the query.
/// @param rva Module-relative byte offset inside the image.
/// @param size Requested byte count, bounded by the image and TTD buffer representation.
/// @param memory_view Historical process-wide memory view at the current call boundary.
/// @return Complete bytes when the range is mapped and readable, otherwise no value.
[[nodiscard]] std::optional<std::vector<std::uint8_t>> read_loaded_module_bytes(
    const LoadedSnapshotModule& module, std::uint64_t rva, std::uint32_t size,
    const SnapshotCallbackMemoryView& memory_view) {
    if (size == 0U || rva >= module.size || size > module.size - rva ||
        rva > std::numeric_limits<std::uint64_t>::max() - module.base)
        return std::nullopt;
    std::vector<std::uint8_t> bytes(size);
    const auto read = memory_view.query_buffer(module.base + rva, TTD::BufferView{bytes.data(), size});
    if (read.Memory.Size != size)
        return std::nullopt;
    return bytes;
}

/// Resolves the exact named PE export for a concrete TTD destination using bounded loaded-image tables.
/// @param module Loaded destination image identified by TTD.
/// @param function_rva Module-relative address reported by the call event.
/// @param memory_view Historical process-wide memory view at the callee entry boundary.
/// @return Export name when a well-formed bounded PE table maps this exact RVA, otherwise no value.
[[nodiscard]] std::optional<std::string> resolve_loaded_export_name(
    const LoadedSnapshotModule& module, std::uint64_t function_rva,
    const SnapshotCallbackMemoryView& memory_view) {
    const auto dos_header = read_loaded_module_bytes(module, 0U, 64U, memory_view);
    if (!dos_header || (*dos_header)[0] != 'M' || (*dos_header)[1] != 'Z')
        return std::nullopt;
    const auto read_u16 = [](std::span<const std::uint8_t> bytes, std::size_t offset)
        -> std::optional<std::uint16_t> {
        if (offset > bytes.size() || sizeof(std::uint16_t) > bytes.size() - offset)
            return std::nullopt;
        return static_cast<std::uint16_t>(bytes[offset]) |
               static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
    };
    const auto read_u32 = [](std::span<const std::uint8_t> bytes, std::size_t offset)
        -> std::optional<std::uint32_t> {
        if (offset > bytes.size() || sizeof(std::uint32_t) > bytes.size() - offset)
            return std::nullopt;
        return static_cast<std::uint32_t>(bytes[offset]) |
               (static_cast<std::uint32_t>(bytes[offset + 1U]) << 8U) |
               (static_cast<std::uint32_t>(bytes[offset + 2U]) << 16U) |
               (static_cast<std::uint32_t>(bytes[offset + 3U]) << 24U);
    };
    const auto nt_header_rva = read_u32(*dos_header, 0x3cU);
    if (!nt_header_rva || *nt_header_rva > module.size || 24U > module.size - *nt_header_rva)
        return std::nullopt;
    const auto nt_header = read_loaded_module_bytes(module, *nt_header_rva, 24U, memory_view);
    if (!nt_header || (*nt_header)[0] != 'P' || (*nt_header)[1] != 'E' || (*nt_header)[2] != 0U ||
        (*nt_header)[3] != 0U)
        return std::nullopt;
    const auto optional_header_size = read_u16(*nt_header, 20U);
    if (!optional_header_size || *optional_header_size < 120U ||
        *optional_header_size > module.size - *nt_header_rva - 24U)
        return std::nullopt;
    const auto optional_header_rva = static_cast<std::uint64_t>(*nt_header_rva) + 24U;
    const auto optional_header =
        read_loaded_module_bytes(module, optional_header_rva, *optional_header_size, memory_view);
    if (!optional_header)
        return std::nullopt;
    const auto optional_magic = read_u16(*optional_header, 0U);
    const std::size_t data_directory_offset = optional_magic == 0x20bU ? 112U : 96U;
    if ((optional_magic != 0x20bU && optional_magic != 0x10bU) ||
        data_directory_offset + 8U > optional_header->size())
        return std::nullopt;
    const auto export_rva = read_u32(*optional_header, data_directory_offset);
    const auto export_size = read_u32(*optional_header, data_directory_offset + 4U);
    if (!export_rva || !export_size || *export_rva == 0U || *export_size < 40U ||
        *export_rva >= module.size || *export_size > module.size - *export_rva)
        return std::nullopt;
    const auto directory = read_loaded_module_bytes(module, *export_rva, 40U, memory_view);
    if (!directory)
        return std::nullopt;
    const auto function_count = read_u32(*directory, 20U);
    const auto name_count = read_u32(*directory, 24U);
    const auto functions_rva = read_u32(*directory, 28U);
    const auto names_rva = read_u32(*directory, 32U);
    const auto ordinals_rva = read_u32(*directory, 36U);
    constexpr std::uint32_t maximum_export_entries = 65'536U;
    if (!function_count || !name_count || !functions_rva || !names_rva || !ordinals_rva ||
        *function_count > maximum_export_entries || *name_count > maximum_export_entries ||
        *function_count == 0U || *name_count == 0U)
        return std::nullopt;
    const auto function_table_size = static_cast<std::uint64_t>(*function_count) * sizeof(std::uint32_t);
    const auto name_table_size = static_cast<std::uint64_t>(*name_count) * sizeof(std::uint32_t);
    const auto ordinal_table_size = static_cast<std::uint64_t>(*name_count) * sizeof(std::uint16_t);
    if (*functions_rva >= module.size || function_table_size > module.size - *functions_rva ||
        *names_rva >= module.size || name_table_size > module.size - *names_rva ||
        *ordinals_rva >= module.size || ordinal_table_size > module.size - *ordinals_rva)
        return std::nullopt;
    const auto function_table = read_loaded_module_bytes(
        module, *functions_rva, static_cast<std::uint32_t>(function_table_size), memory_view);
    const auto name_table =
        read_loaded_module_bytes(module, *names_rva, static_cast<std::uint32_t>(name_table_size), memory_view);
    const auto ordinal_table =
        read_loaded_module_bytes(module, *ordinals_rva, static_cast<std::uint32_t>(ordinal_table_size), memory_view);
    if (!function_table || !name_table || !ordinal_table)
        return std::nullopt;

    // Bulk bounded table reads keep export resolution cheap even for images with thousands of named APIs.
    for (std::uint32_t index = 0U; index < *name_count; ++index) {
        const auto table_index = static_cast<std::size_t>(index);
        const auto name_rva = read_u32(*name_table, table_index * sizeof(std::uint32_t));
        const auto ordinal = read_u16(*ordinal_table, table_index * sizeof(std::uint16_t));
        if (!name_rva || !ordinal || *ordinal >= *function_count)
            continue;
        const auto exported_function_rva =
            read_u32(*function_table, static_cast<std::size_t>(*ordinal) * sizeof(std::uint32_t));
        if (!exported_function_rva || *exported_function_rva != function_rva || *name_rva >= module.size)
            continue;
        const auto name_capacity = static_cast<std::uint32_t>(
            std::min<std::uint64_t>(256U, module.size - *name_rva));
        const auto name_bytes = read_loaded_module_bytes(module, *name_rva, name_capacity, memory_view);
        if (!name_bytes)
            return std::nullopt;
        const auto terminator = std::ranges::find(*name_bytes, std::uint8_t{});
        if (terminator == name_bytes->end() || terminator == name_bytes->begin())
            return std::nullopt;
        std::string name;
        name.reserve(static_cast<std::size_t>(terminator - name_bytes->begin()));
        for (auto character = name_bytes->begin(); character != terminator; ++character) {
            if (*character < 0x21U || *character > 0x7eU)
                return std::nullopt;
            name.push_back(static_cast<char>(*character));
        }
        return name;
    }
    return std::nullopt;
}

/// Describes one explicitly modeled external argument used by a bounded Kernel32 environment adapter.
struct SnapshotExternalArgumentAbi {
    /// Stable source type fingerprint stored on the normalized mock argument value.
    std::string type_fingerprint;
    /// Positional Windows x64 argument width in bytes.
    std::uint32_t size{};
    /// Whether the positional value is an object pointer rather than a scalar bit pattern.
    bool pointer{};
    /// Minimum readable/writable pointee extent required to normalize a non-null pointer argument.
    std::uint32_t pointee_size{};
};

/// Describes a narrowly allowlisted external API whose actual target ABI is known independently of caller p-code.
struct SnapshotExternalApiAbi {
    /// Exact positional input contract recorded before the operating-system routine executes.
    std::vector<SnapshotExternalArgumentAbi> arguments;
    /// Stable return fingerprint retained when the API returns a scalar or pointer.
    std::string return_fingerprint;
    /// Exact return width in bytes, or zero when the API returns void.
    std::uint32_t return_size{};
    /// Immediate pointee extent when the API returns a supported object pointer.
    std::uint32_t return_pointee_size{};
    /// Zero-based scalar argument that provides a dynamic return-object extent for bounded allocation APIs.
    std::optional<std::uint32_t> return_pointee_size_argument;
    /// Whether the API has no machine return value.
    bool returns_void{};
    /// Whether the API returns a scalar through XMM0.
    bool returns_float{};
    /// Whether the API returns a normalized object pointer through RAX.
    bool returns_pointer{};
};

/// Resolves only the Windows APIs with a fully specified scalar or one-level pointer ABI in this adapter.
/// @param module_name Loaded DLL basename associated with the concrete TTD destination.
/// @param export_name Exact PE export spelling resolved from the loaded destination image.
/// @return Explicit positional arguments and return shape, or no value for an unmodeled module/export.
[[nodiscard]] std::optional<SnapshotExternalApiAbi> supported_kernel_api_abi(std::string_view module_name,
                                                                             std::string_view export_name) {
    const auto normalized_module = module_identity(std::string{module_name});
    if (normalized_module != "kernel32.dll" && normalized_module != "kernelbase.dll")
        return std::nullopt;
    std::string normalized_export{export_name};
    for (char& character : normalized_export)
        if (character >= 'A' && character <= 'Z')
            character = static_cast<char>(character - 'A' + 'a');
    if (normalized_export == "gettickcount" || normalized_export == "getcurrentprocessid" ||
        normalized_export == "getcurrentthreadid")
        return SnapshotExternalApiAbi{.return_fingerprint = "type.uint4", .return_size = 4U};
    if (normalized_export == "gettickcount64")
        return SnapshotExternalApiAbi{.return_fingerprint = "type.uint8", .return_size = 8U};
    if (normalized_export == "muldiv")
        return SnapshotExternalApiAbi{
            .arguments = std::vector<SnapshotExternalArgumentAbi>(3U,
                                                                  SnapshotExternalArgumentAbi{"type.int4", 4U}),
            .return_fingerprint = "type.int4",
            .return_size = 4U,
        };
    if (normalized_export == "getsystemtimeasfiletime")
        return SnapshotExternalApiAbi{
            .arguments = {SnapshotExternalArgumentAbi{"undefined8", 8U, true, 8U}},
            .return_fingerprint = "void",
            .returns_void = true,
        };
    if (normalized_export == "localalloc")
        return SnapshotExternalApiAbi{
            .arguments = {SnapshotExternalArgumentAbi{"undefined4", 4U},
                          SnapshotExternalArgumentAbi{"undefined8", 8U}},
            .return_fingerprint = "undefined8",
            .return_size = static_cast<std::uint32_t>(sizeof(std::uint64_t)),
            .return_pointee_size_argument = 1U,
            .returns_pointer = true,
        };
    return std::nullopt;
}

/// Prepares an allowlisted imported API boundary or rejects a destination whose ABI cannot be verified.
/// @param run Replay state containing the loaded module and the target's caller-side call plans.
/// @param owner Active caller invocation receiving the portable mock and executable-slot records.
/// @param owner_target Loaded caller module used to identify the return fallthrough and callsite.
/// @param callee_entry TTD-observed executable destination inside one loaded module.
/// @param return_address TTD-observed caller fallthrough, or the owning return PC for an indirect tail transfer.
/// @param thread_view Callback-local register and stack values at the concrete callee-entry boundary.
/// @param memory_view Historical process-wide memory view at the observed callee entry.
/// @param planned_transfer Exact indirect tail-transfer plan, or null for an ordinary CALLIND boundary.
/// @param frame Mock frame being initialized; it stays unsupported when no positional argument contract is known.
/// @return True when a unique indirect callsite or tail-transfer site was identified, including a fail-closed outcome.
/// @post A successful frame retains an exact argument-verification contract and allowlisted API return shape.
[[nodiscard]] bool try_begin_unanalyzed_indirect_mock_call(ReplayRun& run, ActiveInvocation& owner,
                                                           const TargetRuntime& owner_target,
                                                           std::uint64_t callee_entry, std::uint64_t return_address,
                                                           const TTD::Replay::IThreadView& thread_view,
                                                           const SnapshotCallbackMemoryView& memory_view,
                                                           ActiveMockCall& frame,
                                                           const SnapshotMockCallPlan* planned_transfer = nullptr) {
    if (!owner_target.abi_plan)
        return false;
    const auto destination_module = std::ranges::find_if(run.loaded_modules, [&](const LoadedSnapshotModule& module) {
        return callee_entry >= module.base && callee_entry - module.base < module.size;
    });
    if (destination_module == run.loaded_modules.end())
        return false;
    // Same-image candidates must use their analyzed positional ABI; PE export lookup is only an external boundary.
    if (module_identity(destination_module->name) == module_identity(owner_target.result.target.module))
        return false;
    const auto callee_rva = callee_entry - destination_module->base;
    const auto return_rva = return_address >= owner_target.module_base ? return_address - owner_target.module_base
                                                                       : std::numeric_limits<std::uint64_t>::max();
    const auto& request_target = run.request->targets[owner_target.request_index];
    const SnapshotMockCallPlan* call_site = planned_transfer;
    if (call_site != nullptr && (!call_site->tail_call || !call_site->indirect_call))
        return false;
    if (call_site == nullptr) {
        // A PE import candidate names its IAT slot, so an exact returning callsite can select it even when the
        // disassembler classified CALL [IAT] as a direct call. The loaded destination may be a forwarded export.
        const auto imported_call_site = std::ranges::find_if(
            owner_target.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& item) {
                if (item.tail_call || item.return_rva != return_rva || !item.callee.module.empty())
                    return false;
                return std::ranges::any_of(request_target.call_targets,
                                           [&](const core::contracts::TraceTestSnapshotCallTarget& candidate) {
                                               return candidate.identity == item.callee &&
                                                      !candidate.external_module.empty() &&
                                                      !candidate.external_symbol.empty();
                                           });
            });
        if (imported_call_site != owner_target.abi_plan->mock_calls.end())
            call_site = std::addressof(*imported_call_site);
    }
    if (call_site == nullptr) {
        const auto candidate = std::ranges::find_if(
            owner_target.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& item) {
                return !item.tail_call && item.indirect_call && item.return_rva == return_rva;
            });
        if (candidate != owner_target.abi_plan->mock_calls.end())
            call_site = std::addressof(*candidate);
    }
    SnapshotMockCallPlan observed_call_site;
    if (call_site == nullptr) {
        // Some decoders retain the executed call instruction but omit a static dependency when the callee is an
        // IAT thunk. TTD's exact caller fallthrough can safely recover that boundary from the bounded instruction.
        const auto preferred_image_base =
            request_target.function.key.entry.offset >= request_target.identity.relative_entry
                ? request_target.function.key.entry.offset - request_target.identity.relative_entry
                : 0U;
        const auto executed_call = std::ranges::find_if(
            request_target.instructions, [&](const core::Instruction& instruction) {
                if (instruction.length == 0U || instruction.key.address.offset < preferred_image_base)
                    return false;
                const auto instruction_rva = instruction.key.address.offset - preferred_image_base;
                if (instruction_rva > std::numeric_limits<std::uint64_t>::max() - instruction.length ||
                    instruction_rva + instruction.length != return_rva)
                    return false;
                const bool has_call_flow = instruction.flow.kind == core::FlowKind::call ||
                                           instruction.flow.kind == core::FlowKind::conditional_call ||
                                           instruction.flow.kind == core::FlowKind::indirect_call;
                const bool has_call_pcode = std::ranges::any_of(
                    instruction.pcode.operations, [](const core::PcodeOp& operation) {
                        return operation.opcode == core::PcodeOpcode::call ||
                               operation.opcode == core::PcodeOpcode::call_ind;
                    });
                return has_call_flow || has_call_pcode;
            });
        if (executed_call != request_target.instructions.end()) {
            const auto call_site_rva = executed_call->key.address.offset - preferred_image_base;
            const bool indirect_call = executed_call->flow.kind == core::FlowKind::indirect_call ||
                                       std::ranges::any_of(executed_call->pcode.operations,
                                                           [](const core::PcodeOp& operation) {
                                                               return operation.opcode == core::PcodeOpcode::call_ind;
                                                           });
            std::optional<std::uint64_t> imported_slot_rva;
            if (executed_call->flow.target && executed_call->flow.target->offset >= preferred_image_base &&
                executed_call->flow.target->offset - preferred_image_base < owner_target.module_size)
                imported_slot_rva = executed_call->flow.target->offset - preferred_image_base;
            if (!imported_slot_rva)
                imported_slot_rva = imported_indirect_call_slot_rva(
                    *executed_call, preferred_image_base, owner_target.module_size);
            const auto imported_target = imported_slot_rva
                ? std::ranges::find_if(request_target.call_targets, [&](const auto& candidate) {
                      return candidate.identity.module.empty() &&
                             candidate.identity.relative_entry == *imported_slot_rva &&
                             !candidate.external_module.empty() && !candidate.external_symbol.empty();
                  })
                : request_target.call_targets.end();
            if (indirect_call || imported_target != request_target.call_targets.end()) {
                observed_call_site.call_site_rva = call_site_rva;
                observed_call_site.return_rva = return_rva;
                observed_call_site.indirect_call = indirect_call;
                if (imported_target != request_target.call_targets.end())
                    observed_call_site.callee = imported_target->identity;
                call_site = std::addressof(observed_call_site);
            }
        }
    }
    if (call_site == nullptr)
        return false;

    const auto exported_name = resolve_loaded_export_name(*destination_module, callee_rva, memory_view);
    const auto external_abi = exported_name ? supported_kernel_api_abi(destination_module->name, *exported_name)
                                            : std::nullopt;
    if (!external_abi) {
        ++run.external_api_rejected_count;
        mark_invocation_unsupported(
            owner,
            diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                       std::format("The indirect target '{}' at RVA 0x{:X} has no allowlisted positional ABI, so its "
                                   "arguments cannot be checked.",
                                   exported_name.value_or("unresolved export"), callee_rva),
                       "Recover and refresh a concrete prototype for the indirect target, or add a bounded external "
                       "API adapter before generating this snapshot."));
        return true;
    }
    const auto imported_target = std::ranges::find_if(
        request_target.call_targets, [&](const core::contracts::TraceTestSnapshotCallTarget& candidate) {
            return candidate.identity == call_site->callee && !candidate.external_module.empty() &&
                   !candidate.external_symbol.empty();
        });
    if (imported_target != request_target.call_targets.end()) {
        const auto imported_module = module_identity(imported_target->external_module);
        const bool supported_import_module = imported_module == "kernel32.dll" || imported_module == "kernelbase.dll";
        if (!supported_import_module || !exported_name || *exported_name != imported_target->external_symbol) {
            ++run.external_api_rejected_count;
            mark_invocation_unsupported(
                owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                  "The loaded API export does not match the exact allowlisted PE import at this callsite.",
                                  "Use a trace whose imported API resolves to the same supported Windows export."));
            return true;
        }
    } else if (!call_site->indirect_call) {
        // Direct calls are admitted only when the PE import table supplied an exact symbol and IAT-slot identity.
        return false;
    }
    if (planned_transfer != nullptr) {
        const auto& expected = *owner_target.abi_plan;
        const bool return_matches = external_abi->returns_void == expected.returns_void &&
                                    (external_abi->returns_void ||
                                     (external_abi->return_size == expected.return_size &&
                                      external_abi->returns_float == expected.returns_float &&
                                      external_abi->returns_pointer == expected.returns_pointer &&
                                      (!external_abi->returns_pointer ||
                                       external_abi->return_pointee_size == expected.return_pointee_size)));
        if (!return_matches) {
            ++run.external_api_rejected_count;
            mark_invocation_unsupported(
                owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                  "The allowlisted external tail destination's return ABI does not match the tested "
                                  "function contract.",
                                  "Use an external tail target with a matching Windows x64 return class and width."));
            return true;
        }
    }

    const auto result_plan = owner_target.abi_plan->indirect_call_results.find(call_site->call_site_rva);
    if (!planned_transfer && result_plan == owner_target.abi_plan->indirect_call_results.end()) {
        mark_invocation_unsupported(owner,
                                    diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                               std::format("The unprototyped indirect target at RVA 0x{:X} has no "
                                                           "caller-side return plan for CALLIND RVA 0x{:X}.",
                                                           callee_rva, call_site->call_site_rva),
                                               "Refresh the decoded instructions after the indirect call so its "
                                               "result use is observable."));
        return true;
    }

    const core::SnapshotFunctionIdentity identity{.module = destination_module->name, .relative_entry = callee_rva};
    frame.supported = true;
    frame.call.callee = identity;
    frame.call.call_ordinal = static_cast<std::uint32_t>(owner.snapshot.mock_calls.size());
    frame.call.callee_occurrence = static_cast<std::uint32_t>(std::ranges::count_if(
        owner.snapshot.mock_calls, [&](const core::SnapshotMockCall& prior) { return prior.callee == identity; }));
    frame.call_site_rva = call_site->call_site_rva;
    frame.effect_ranges_by_argument = call_site->effects_by_argument;
    frame.effect_ranges_by_global = call_site->effects_by_global;
    frame.abi.return_fingerprint = external_abi->return_fingerprint;
    frame.abi.return_size = external_abi->return_size;
    frame.abi.return_pointee_size = external_abi->return_pointee_size;
    frame.abi.returns_void = external_abi->returns_void;
    frame.abi.returns_float = external_abi->returns_float;
    frame.abi.returns_pointer = external_abi->returns_pointer;
    const auto context = static_cast<CROSS_PLATFORM_CONTEXT>(thread_view.GetCrossPlatformContext());
    const auto stack_pointer = static_cast<std::uint64_t>(thread_view.GetStackPointer());
    frame.call.arguments.reserve(external_abi->arguments.size());
    frame.pointer_argument_addresses.resize(external_abi->arguments.size());
    std::vector<std::uint64_t> external_argument_values(external_abi->arguments.size());
    for (std::size_t ordinal = 0U; ordinal < external_abi->arguments.size(); ++ordinal) {
        const auto& argument_abi = external_abi->arguments[ordinal];
        const auto value = snapshot_argument_value(context.Amd64Context, stack_pointer, memory_view, ordinal, false,
                                                   argument_abi.size,
                                                   WindowsX64ArgumentBoundary::callee_entry);
        if (!value) {
            ++run.external_api_rejected_count;
            mark_invocation_unsupported(owner,
                                        diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                                   std::format("TTD could not read allowlisted external argument {} "
                                                               "at its concrete entry boundary.",
                                                               ordinal),
                                                   "Use a Windows x64 call with complete register and stack "
                                                   "argument bytes in the selected trace."));
            frame.supported = false;
            continue;
        }
        external_argument_values[ordinal] = *value;
        if (!argument_abi.pointer) {
            frame.call.arguments.push_back(core::SnapshotValue{
                .kind = core::SnapshotValueKind::scalar,
                .type_fingerprint = argument_abi.type_fingerprint,
                .bytes = integer_bytes(*value, argument_abi.size),
            });
            continue;
        }
        frame.pointer_argument_addresses[ordinal] = *value;
        if (*value == 0U) {
            frame.call.arguments.push_back(core::SnapshotValue{
                .kind = core::SnapshotValueKind::null_pointer,
                .type_fingerprint = argument_abi.type_fingerprint,
            });
            continue;
        }
        const auto normalized = normalize_mock_pointer(owner, owner_target, *value, argument_abi.pointee_size);
        if (!normalized) {
            ++run.external_api_rejected_count;
            // Distinguish a missing entry object from an API that received a transformed, unmodeled pointer.
            const bool matches_entry_pointer_root =
                std::ranges::find(owner.pointer_root_addresses, *value) != owner.pointer_root_addresses.end();
            const auto& requested_target = run.request->targets[owner_target.request_index];
            const auto request_parameter_count = requested_target.parameter_types.size();
            const auto normalized_parameter_count = owner_target.abi_plan
                                                        ? owner_target.abi_plan->normalized_parameter_types.size()
                                                        : std::size_t{};
            const auto pointer_parameter_count = std::ranges::count_if(
                owner_target.abi_plan->normalized_parameter_types, [](const auto& type) {
                    return type.kind == core::DataTypeKind::pointer;
                });
            const auto planned_parameter_count = owner_target.abi_plan
                                                     ? owner_target.abi_plan->parameter_sizes.size()
                                                     : std::size_t{};
            mark_invocation_unsupported(owner,
                                        diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                                   std::format("An allowlisted external API pointer argument {} is "
                                                               "outside the captured object graph (matches a target "
                                                               "entry pointer root: {}; captured objects: {}; request "
                                                               "ABI descriptors: {}; normalized ABI parameters: {}; "
                                                               "pointer ABI parameters: {}; planned parameter slots: {}).",
                                                               ordinal, matches_entry_pointer_root,
                                                               owner.trace_object_addresses.size(),
                                                               request_parameter_count, normalized_parameter_count,
                                                               pointer_parameter_count, planned_parameter_count),
                                                   "Pass a pointer rooted in a bounded captured argument object."));
            frame.supported = false;
            continue;
        }
        frame.call.arguments.push_back(core::SnapshotValue{
            .kind = core::SnapshotValueKind::object_pointer,
            .type_fingerprint = argument_abi.type_fingerprint,
            .object = *normalized,
        });
    }
    if (external_abi->return_pointee_size_argument) {
        const auto size_argument = *external_abi->return_pointee_size_argument;
        if (size_argument >= external_argument_values.size() || external_argument_values[size_argument] == 0U ||
            external_argument_values[size_argument] > 64U * 1024U) {
            mark_invocation_unsupported(
                owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                  "An allowlisted allocation API returned an object with an absent or oversized "
                                  "length argument.",
                                  "Use a nonzero allocation extent no larger than the per-object 64 KiB snapshot "
                                  "bound."));
            frame.supported = false;
        } else {
            frame.abi.return_pointee_size = static_cast<std::uint32_t>(external_argument_values[size_argument]);
        }
    }

    frame.abi.parameter_sizes.reserve(external_abi->arguments.size());
    frame.abi.parameter_fingerprints.reserve(external_abi->arguments.size());
    frame.abi.parameter_floating_point.assign(external_abi->arguments.size(), false);
    frame.abi.pointer_pointee_sizes.reserve(external_abi->arguments.size());
    for (const auto& argument_abi : external_abi->arguments) {
        frame.abi.parameter_sizes.push_back(argument_abi.size);
        frame.abi.parameter_fingerprints.push_back(argument_abi.type_fingerprint);
        frame.abi.pointer_pointee_sizes.push_back(argument_abi.pointer ? argument_abi.pointee_size : 0U);
    }
    // The adapter has a concrete Windows x64 ABI for every emitted position; an unknown slot rejects the call above.
    frame.call.argument_verification.assign(frame.call.arguments.size(), true);
    if (frame.supported)
        capture_mock_pointer_entry_state(owner, frame, memory_view);
    if (!frame.supported) {
        ++run.external_api_rejected_count;
        return true;
    }

    const auto preferred_image_base = run.preferred_image_bases_by_target[owner_target.request_index];
    const auto slot = observed_executable_pointer_slot(owner, owner_target, preferred_image_base,
                                                       call_site->call_site_rva, callee_entry);
    if (!slot && call_site->requires_pointer_slot_relocation) {
        ++run.external_api_rejected_count;
        mark_invocation_unsupported(
            owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                              "TTD resolved an unprototyped indirect target but no preceding pointer-sized load "
                              "contained that executable destination.",
                              "Record the vtable or function-pointer storage read in the selected invocation."));
        frame.supported = false;
        return true;
    }
    // Locally computed callbacks need no serialized fixup; portable object/global slots still require exact evidence.
    if (slot)
        owner.executable_reference_observations.push_back(SnapshotExecutableReferenceObservation{
            .slot_address = *slot,
            .target_address = callee_entry,
            .target = identity,
            .call_site_rva = call_site->call_site_rva,
        });
    ++run.external_api_boundary_count;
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
    const auto& request_target = run.request->targets[owner_target.request_index];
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
            // TTD omits a return event for both direct and indirect tail JMPs; the prepared plan already identifies
            // the same-image destination, so indirectness does not decide whether that boundary can be mocked.
            if (planned_tail_call->tail_call &&
                (planned_tail_call->callee.module.empty() || planned_tail_call->callee == callee->second.identity))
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
            if (matched_call_site->indirect_call) {
                const auto preferred_image_base = run.preferred_image_bases_by_target[owner_target.request_index];
                const auto slot = observed_executable_pointer_slot(owner, owner_target, preferred_image_base,
                                                                   matched_call_site->call_site_rva, callee_entry);
                if (!slot && matched_call_site->requires_pointer_slot_relocation) {
                    mark_invocation_unsupported(
                        owner,
                        diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                   std::string{"TTD resolved an indirect callee but no preceding pointer-sized load "
                                               "contained that executable destination."} +
                                       pointer_slot_search_summary(owner, preferred_image_base,
                                                                   matched_call_site->call_site_rva),
                                   "Record the function-pointer or vtable slot read in the selected invocation."));
                    frame.supported = false;
                } else if (slot) {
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
            if (ordinal < callee->second.abi.function_pointer_arguments.size() &&
                callee->second.abi.function_pointer_arguments[ordinal]) {
                if (value == 0U) {
                    frame.call.arguments.push_back(core::SnapshotValue{
                        .kind = core::SnapshotValueKind::null_pointer,
                        .type_fingerprint = callee->second.abi.parameter_fingerprints[ordinal],
                    });
                    continue;
                }
                if (value < owner_target.module_base) {
                    mark_invocation_unsupported(
                        owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                          "A mock callback argument does not resolve inside its analyzed target image.",
                                          "Use a callback with a stable analyzed same-image function identity."));
                    frame.supported = false;
                    continue;
                }
                const auto callback_rva = value - owner_target.module_base;
                const auto callback = std::ranges::find_if(request_target.call_targets, [&](const auto& candidate) {
                    return candidate.identity.module == owner.snapshot.target.module &&
                           candidate.identity.relative_entry == callback_rva;
                });
                const auto identity_only_callback = std::ranges::find_if(
                    request_target.function_pointer_targets, [&](const auto& candidate) {
                        return candidate.module == owner.snapshot.target.module &&
                               candidate.relative_entry == callback_rva;
                    });
                if (callback == request_target.call_targets.end() &&
                    identity_only_callback == request_target.function_pointer_targets.end()) {
                    const auto same_image_abi_candidate_count = std::ranges::count_if(
                        request_target.call_targets, [&](const auto& candidate) {
                            return candidate.identity.module == owner.snapshot.target.module;
                        });
                    const auto same_image_identity_count = std::ranges::count_if(
                        request_target.function_pointer_targets, [&](const auto& candidate) {
                            return candidate.module == owner.snapshot.target.module;
                        });
                    mark_invocation_unsupported(
                        owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                          std::format("Mock callback resolves to {}+RVA 0x{:X}, but no analyzed "
                                                      "same-image function identity matched among {} ABI and "
                                                      "identity candidates ({} from the target image).",
                                                      owner.snapshot.target.module, callback_rva,
                                                      request_target.call_targets.size() +
                                                          request_target.function_pointer_targets.size(),
                                                      same_image_abi_candidate_count + same_image_identity_count),
                                          "Analyze the callback target before generating this function snapshot."));
                    frame.supported = false;
                    continue;
                }
                // The callee owns this callback parameter, so preserve its code identity rather than trace-local bits.
                const auto callback_identity = callback != request_target.call_targets.end()
                                                   ? callback->identity
                                                   : *identity_only_callback;
                frame.call.arguments.push_back(core::SnapshotValue{
                    .kind = core::SnapshotValueKind::function_pointer,
                    .type_fingerprint = callee->second.abi.parameter_fingerprints[ordinal],
                    .function_target = callback_identity,
                });
                continue;
            }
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
        if (matched_call_site != nullptr) {
            for (const auto ordinal : matched_call_site->pcode_proven_pointer_arguments) {
                if (ordinal < callee->second.abi.parameter_sizes.size())
                    continue;
                if (ordinal != frame.call.arguments.size()) {
                    mark_invocation_unsupported(
                        owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                          "An unprototyped call has a modeled pointer argument after an unknown ABI "
                                          "gap.",
                                          "Resolve the callee prototype or keep modeled pointer arguments in a "
                                          "contiguous positional prefix."));
                    frame.supported = false;
                    continue;
                }
                const auto observed_value = snapshot_argument_value(
                    context.Amd64Context, stack_pointer, memory_view, ordinal, false,
                    static_cast<std::uint32_t>(sizeof(std::uint64_t)),
                    WindowsX64ArgumentBoundary::callee_entry);
                if (!observed_value) {
                    mark_invocation_unsupported(
                        owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                          std::format("TTD could not read proven pointer argument {} at an "
                                                      "unprototyped call boundary.",
                                                      ordinal),
                                          "Use a complete Windows x64 call boundary and a pointer rooted in the "
                                          "modeled object graph."));
                    frame.supported = false;
                    continue;
                }
                const auto value = *observed_value;
                frame.pointer_argument_addresses.resize(static_cast<std::size_t>(ordinal) + 1U);
                frame.pointer_argument_addresses[ordinal] = value;
                if (value == 0U) {
                    frame.call.arguments.push_back(core::SnapshotValue{
                        .kind = core::SnapshotValueKind::null_pointer,
                        .type_fingerprint = "undefined8",
                    });
                    if (frame.effect_ranges_by_argument.contains(ordinal)) {
                        mark_invocation_unsupported(
                            owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                              "An unprototyped call has observed output effects through a null "
                                              "pointer.",
                                              "Select a trace invocation with a non-null modeled object pointer."));
                        frame.supported = false;
                    }
                    continue;
                }
                const auto normalized = normalize_mock_pointer(owner, owner_target, value, 1U);
                if (!normalized) {
                    mark_invocation_unsupported(
                        owner, diagnostic(core::SnapshotDiagnosticCode::non_hermetic_state,
                                          "A p-code-proven unprototyped pointer argument is outside the modeled "
                                          "object graph.",
                                          "Capture the pointer's root object before recording this call boundary."));
                    frame.supported = false;
                    continue;
                }
                frame.call.arguments.push_back(core::SnapshotValue{
                    .kind = core::SnapshotValueKind::object_pointer,
                    .type_fingerprint = "undefined8",
                    .object = *normalized,
                });
            }
        }
        frame.abi = callee->second.abi;
        if (matched_call_site != nullptr && matched_call_site->indirect_call && owner_target.abi_plan) {
            const auto result_plan =
                owner_target.abi_plan->indirect_call_results.find(matched_call_site->call_site_rva);
            if (result_plan != owner_target.abi_plan->indirect_call_results.end()) {
                // The actual CALLIND use is stronger return-class evidence than an incomplete candidate prototype.
                frame.abi.return_fingerprint = result_plan->second.type_fingerprint;
                frame.abi.return_size = result_plan->second.size;
                frame.abi.return_pointee_size = result_plan->second.pointee_size;
                frame.abi.returns_void = result_plan->second.kind == SnapshotIndirectResultKind::ignored;
                frame.abi.returns_float = result_plan->second.kind == SnapshotIndirectResultKind::floating_scalar;
                frame.abi.returns_pointer = result_plan->second.kind == SnapshotIndirectResultKind::object_pointer;
            }
        }
        // A typed callee plan or p-code-proven argument prefix gives each captured slot a comparable ABI value.
        frame.call.argument_verification.assign(frame.call.arguments.size(), true);
        if (frame.supported)
            capture_mock_pointer_entry_state(owner, frame, memory_view);
    } else if (!try_begin_unanalyzed_indirect_mock_call(run, owner, owner_target, callee_entry, return_address,
                                                        thread_view, memory_view, frame, planned_tail_call)) {
        const auto& request_target = run.request->targets[owner_target.request_index];
        const auto callee_rva = callee_entry >= owner_target.module_base ? callee_entry - owner_target.module_base
                                                                         : std::numeric_limits<std::uint64_t>::max();
        const auto observed_return_rva = return_address >= owner_target.module_base
                                             ? return_address - owner_target.module_base
                                             : std::numeric_limits<std::uint64_t>::max();
        const auto analyzed_callee_count = std::ranges::count_if(
            request_target.call_targets, [&](const core::contracts::TraceTestSnapshotCallTarget& candidate) {
                return candidate.identity.relative_entry == callee_rva &&
                       module_identity(candidate.identity.module) == module_identity(owner_target.result.target.module);
            });
        const auto& owner_abi_plan = owner_target.abi_plan;
        const auto plan_count = owner_abi_plan ? owner_abi_plan->mock_calls.size() : 0U;
        const auto plans_at_return = owner_abi_plan
            ? std::ranges::count_if(owner_abi_plan->mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                  return !candidate.tail_call && candidate.return_rva == observed_return_rva;
              })
            : 0;
        const auto preferred_image_base =
            request_target.function.key.entry.offset >= request_target.identity.relative_entry
                ? request_target.function.key.entry.offset - request_target.identity.relative_entry
                : 0U;
        const auto decoded_calls_at_return = std::ranges::count_if(
            request_target.instructions, [&](const core::Instruction& instruction) {
                if (instruction.length == 0U || instruction.key.address.offset < preferred_image_base)
                    return false;
                const auto instruction_rva = instruction.key.address.offset - preferred_image_base;
                if (instruction_rva > std::numeric_limits<std::uint64_t>::max() - instruction.length ||
                    instruction_rva + instruction.length != observed_return_rva)
                    return false;
                return instruction.flow.kind == core::FlowKind::call ||
                       instruction.flow.kind == core::FlowKind::conditional_call ||
                       instruction.flow.kind == core::FlowKind::indirect_call ||
                       std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                           return operation.opcode == core::PcodeOpcode::call ||
                                  operation.opcode == core::PcodeOpcode::call_ind;
                       });
            });
        const auto imported_api_candidate_count =
            std::ranges::count_if(request_target.call_targets, [](const auto& candidate) {
                return candidate.identity.module.empty() && !candidate.external_module.empty() &&
                       !candidate.external_symbol.empty();
            });
        const auto last_observed_instruction_rva = [&]() -> std::optional<std::uint64_t> {
            if (owner.dynamic_instruction_observations.empty() ||
                owner.dynamic_instruction_observations.back().instruction_address < preferred_image_base)
                return std::nullopt;
            return owner.dynamic_instruction_observations.back().instruction_address - preferred_image_base;
        }();
        const auto direct_tail_plan_count =
            owner_target.abi_plan ? std::ranges::count_if(owner_target.abi_plan->mock_calls,
                                                          [](const SnapshotMockCallPlan& candidate) {
                                                              return candidate.tail_call && !candidate.indirect_call;
                                                          })
                                  : 0;
        std::string transfer_diagnostic = std::format(
            "A TTD-observed transfer to module RVA 0x{:X} inside target '{}' at RVA 0x{:X} "
            "has no analyzed same-image scalar callee identity (matching analyzed prototypes {}, validated "
            "callees {}, planned direct tail calls {}, call plans {}, plans at return RVA 0x{:X} {}, decoded "
            "call instructions at return {}, PE import candidates {}, last observed instruction RVA {}).",
            callee_rva, owner_target.result.target.module, owner_target.result.target.relative_entry,
            analyzed_callee_count, owner_target.callees.size(), direct_tail_plan_count, plan_count,
            observed_return_rva, plans_at_return, decoded_calls_at_return, imported_api_candidate_count,
            last_observed_instruction_rva ? std::format("0x{:X}", *last_observed_instruction_rva)
                                          : std::string{"none"});
        // Cold direct calls stay ignored during the static scan; once TTD proves one executed, report its rejected
        // prototype with the same callsite detail used by static tail-call ABI failures.
        const auto invalid_direct_callee = std::ranges::find_if(
            request_target.call_targets, [&](const core::contracts::TraceTestSnapshotCallTarget& candidate) {
                return candidate.identity.relative_entry == callee_rva &&
                       module_identity(candidate.identity.module) == module_identity(owner_target.result.target.module);
            });
        auto executed_direct_call = std::ranges::find_if(
            request_target.instructions, [&](const core::Instruction& instruction) {
                if (instruction.flow.kind != core::FlowKind::call || !instruction.flow.target ||
                    instruction.length == 0U || instruction.key.address.offset < preferred_image_base)
                    return false;
                const auto instruction_rva = instruction.key.address.offset - preferred_image_base;
                return instruction_rva <= std::numeric_limits<std::uint64_t>::max() - instruction.length &&
                       instruction_rva + instruction.length == observed_return_rva;
            });
        if (executed_direct_call == request_target.instructions.end()) {
            // Some providers expose call fallthrough positions with an imprecise instruction length. For this
            // diagnostic only, use the nearest preceding direct call; the TTD event supplies the callee identity.
            for (auto candidate = request_target.instructions.begin(); candidate != request_target.instructions.end();
                 ++candidate) {
                if (candidate->flow.kind != core::FlowKind::call || !candidate->flow.target ||
                    candidate->length == 0U || candidate->key.address.offset < preferred_image_base)
                    continue;
                const auto candidate_rva = candidate->key.address.offset - preferred_image_base;
                if (candidate_rva >= observed_return_rva)
                    continue;
                if (executed_direct_call == request_target.instructions.end() ||
                    candidate_rva > executed_direct_call->key.address.offset - preferred_image_base)
                    executed_direct_call = candidate;
            }
        }
        if (invalid_direct_callee != request_target.call_targets.end() &&
            executed_direct_call != request_target.instructions.end()) {
            const auto abi = validate_scalar_callee_abi(request_target, *invalid_direct_callee);
            if (!abi)
                transfer_diagnostic = describe_direct_callee_abi_failure(
                    request_target, *executed_direct_call, *invalid_direct_callee, abi.error().message);
        } else {
            transfer_diagnostic += std::format(
                " Direct ABI detail unavailable (matching prototype {}, matching decoded CALL {}).",
                invalid_direct_callee != request_target.call_targets.end(),
                executed_direct_call != request_target.instructions.end());
        }
        mark_invocation_unsupported(
            owner,
            diagnostic(core::SnapshotDiagnosticCode::unsupported_abi, std::move(transfer_diagnostic),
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
    // Comparing exact pointer-object and callee-global ranges retains writes the caller never reads afterward.
    capture_mock_pointer_output_diffs(*owner, frame, memory_view);
    capture_mock_global_output_diffs(*owner, owner_target, frame, memory_view);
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
    // Caller-visible ranges and full call-boundary diffs can overlap, so publish each normalized byte only once.
    normalize_snapshot_memory_values(*owner, frame.call.effects);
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

/// Resolves executed indirect transfers into typed tail mocks or separately selected target invocations.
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
                const auto preferred_image_base =
                    run.preferred_image_bases_by_target[owner_target.request_index];
                const bool destination_inside_target_body =
                    destination >= owner_target.module_base &&
                    destination - owner_target.module_base < owner_target.module_size &&
                    destination - owner_target.module_base <=
                        std::numeric_limits<std::uint64_t>::max() - preferred_image_base &&
                    run.request->targets[owner_target.request_index].function.body.contains(core::Address{
                        run.request->targets[owner_target.request_index].function.key.entry.space,
                        preferred_image_base + destination - owner_target.module_base});
                if (has_indirect_tail_plan && !run.entries.contains(destination) &&
                    !destination_inside_target_body) {
                    if (run.memory_cursor == nullptr)
                        throw std::runtime_error("The process-wide TTD snapshot memory cursor is unavailable.");
                    const auto callee = owner_target.callees.find(destination);
                    const auto observed_site =
                        owner.dynamic_instruction_observations.empty()
                            ? std::optional<std::uint64_t>{}
                            : std::optional<std::uint64_t>{
                                  owner.dynamic_instruction_observations.back().instruction_address};
                    const auto planned_tail_call = std::ranges::find_if(
                        owner_target.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                            return candidate.tail_call && candidate.indirect_call &&
                                   (!observed_site ||
                                    (*observed_site >= preferred_image_base &&
                                     *observed_site - preferred_image_base == candidate.call_site_rva));
                        });
                    if (planned_tail_call == owner_target.abi_plan->mock_calls.end()) {
                        mark_invocation_unsupported(
                            owner, diagnostic(core::SnapshotDiagnosticCode::ambiguous_call,
                                              "TTD observed an indirect transfer with no matching executed callsite "
                                              "and validated tail plan.",
                                              "Refresh the decoded indirect transfer site or select a trace with a "
                                              "unique, observed tail destination."));
                        return;
                    }
                    if (callee != owner_target.callees.end()) {
                        const auto& actual = callee->second.abi;
                        const auto& expected = *owner_target.abi_plan;
                        const bool return_matches =
                            actual.returns_void == expected.returns_void &&
                            (actual.returns_void ||
                             (actual.return_size == expected.return_size &&
                              actual.returns_float == expected.returns_float &&
                              actual.returns_pointer == expected.returns_pointer &&
                              (!actual.returns_pointer ||
                               actual.return_pointee_size == expected.return_pointee_size)));
                        if (!return_matches) {
                            mark_invocation_unsupported(
                                owner, diagnostic(core::SnapshotDiagnosticCode::unsupported_abi,
                                                  "The TTD-selected indirect tail callee return ABI does not match "
                                                  "the tested function's return contract.",
                                                  "Use a tail destination with a matching Windows x64 return class "
                                                  "and width."));
                            return;
                        }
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
        if (entry == run.entries.end()) {
            if (has_active_target && !inside_opaque_callee) {
                auto& owner = active_thread->second.back();
                const auto& owner_target = run.targets[owner.target_runtime_index];
                bool destination_inside_owned_body{};
                if (destination >= owner_target.module_base &&
                    destination - owner_target.module_base < owner_target.module_size) {
                    const auto preferred_image_base =
                        run.preferred_image_bases_by_target[owner_target.request_index];
                    const auto relative = destination - owner_target.module_base;
                    if (relative <= std::numeric_limits<std::uint64_t>::max() - preferred_image_base) {
                        const auto& target = run.request->targets[owner_target.request_index];
                        destination_inside_owned_body = target.function.body.contains(core::Address{
                            target.function.key.entry.space, preferred_image_base + relative});
                    }
                }
                // Computed intra-body dispatch remains part of the target path; every destination outside a modeled
                // body or selected-entry boundary needs an explicit tail mock instead of disappearing from the trace.
                if (!destination_inside_owned_body)
                    mark_invocation_unsupported(
                        owner, diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                                          "TTD observed an indirect transfer outside the selected body with no "
                                          "validated tail-call boundary.",
                                          "Refresh the decoded transfer site and resolve its concrete callee ABI."));
            }
            return;
        }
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
                instruction_index->second >= run.normalized_instructions_by_target[target_runtime.request_index].size()) {
                const auto preferred_image_base =
                    run.preferred_image_bases_by_target[target_runtime.request_index];
                if (runtime_rva <= std::numeric_limits<std::uint64_t>::max() - preferred_image_base) {
                    const core::Address preferred_address{
                        analyzed_target.function.key.entry.space, preferred_image_base + runtime_rva};
                    const bool body_owns_instruction = analyzed_target.function.body.contains(preferred_address);
                    const bool static_branch_target = std::ranges::any_of(
                        analyzed_target.instructions, [&](const core::Instruction& candidate) {
                            return (candidate.flow.kind == core::FlowKind::branch ||
                                    candidate.flow.kind == core::FlowKind::conditional_branch) &&
                                   candidate.flow.target && candidate.flow.target->space == preferred_address.space &&
                                   candidate.flow.target->offset == preferred_address.offset;
                        });
                    // Static body and branch maps can both omit concrete target paths, so any unmapped PC in the
                    // selected image is incomplete unless an active call boundary makes it opaque callee code.
                    const bool unmapped_target_path =
                        snapshot_interpreter_detail::unmapped_target_instruction_requires_rejection(
                            runtime_rva < target_runtime.module_size, false, invocation->nested_call_depth);
                    if (unmapped_target_path ||
                        ((body_owns_instruction || static_branch_target) && invocation->nested_call_depth == 0U)) {
                        mark_invocation_unsupported(
                            *invocation,
                            diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                                       std::format("TTD executed target-path instruction RVA 0x{:X} without a "
                                                   "decoded instruction record or active opaque-callee boundary.",
                                                   runtime_rva),
                                       "Refresh the function body and decode the missing executed instruction."));
                        return false;
                    }
                }
                continue;
            }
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
            const bool direct_tail_transfer =
                instruction.flow.kind == core::FlowKind::branch && instruction.flow.target &&
                instruction.flow.terminal && !instruction.flow.has_fallthrough &&
                !run.request->targets[target_runtime.request_index].function.body.contains(*instruction.flow.target);
            if (direct_tail_transfer && tail_call == target_runtime.abi_plan->mock_calls.end()) {
                mark_invocation_unsupported(
                    *invocation,
                    diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                               "TTD executed a direct transfer outside the selected body with no validated tail-call "
                               "boundary.",
                               "Refresh the decoded transfer site and resolve its concrete callee ABI."));
                return false;
            }
            const bool dynamic_memory_plan = target_runtime.abi_plan->requires_dynamic_memory_plan;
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
            if (instruction.pcode.operations.empty()) {
                // Sleigh omits semantic ops for architectural NOPs; retain their path position without inventing an
                // effect, while every other executed p-code hole remains an incomplete snapshot.
                if (snapshot_interpreter_detail::is_architectural_nop(instruction.bytes.view())) {
                    invocation->executed_instruction_addresses.push_back(instruction.key.address.offset);
                    invocation->dynamic_instruction_observations.push_back(SnapshotDynamicInstructionObservation{
                        .instruction_address = instruction.key.address.offset,
                        .position = snapshot_position,
                    });
                    ++run.dynamic_instruction_observation_count;
                    return false;
                }
                mark_invocation_unsupported(
                    *invocation,
                    diagnostic(core::SnapshotDiagnosticCode::incomplete_interval,
                               std::format("TTD executed target instruction RVA 0x{:X} without decoded Low p-code.",
                                           runtime_rva),
                               "Refresh the target function's instruction listing and regenerate the snapshot."));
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
            if (!dynamic_memory_plan &&
                !target_requires_dynamic_path_proof(target_runtime) &&
                tail_call == target_runtime.abi_plan->mock_calls.end() &&
                indirect_call == target_runtime.abi_plan->mock_calls.end())
                continue;

            // TTD already supplies concrete register state at every instruction; interpret only operations whose
            // memory effects need addresses/bytes, so unrelated arithmetic cannot make a valid memory path fail.
            const bool has_concrete_memory_operation = std::ranges::any_of(
                instruction.pcode.operations, [](const core::PcodeOp& operation) {
                    return operation.opcode == core::PcodeOpcode::load || operation.opcode == core::PcodeOpcode::store ||
                           (operation.opcode == core::PcodeOpcode::copy && operation.output &&
                            operation.output->space.name() == "ram");
                });
            std::expected<std::vector<SnapshotPcodeMemoryAccess>, SnapshotPcodeInterpreterFailure> interpreted =
                std::vector<SnapshotPcodeMemoryAccess>{};
            if (has_concrete_memory_operation)
                interpreted = interpret_snapshot_instruction(instruction, callback_storage_reader,
                                                             callback_memory_reader);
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
        const auto base = static_cast<std::uint64_t>(module.Address);
        const auto size = static_cast<std::uint64_t>(module.Size);
        run.loaded_modules.push_back(LoadedSnapshotModule{.name = name, .base = base, .size = size});
        modules[module_identity(name)].push_back(
            {base, size});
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
                recode::observability::telemetry::log(
                    recode::observability::telemetry::Severity::debug, "trace_test_snapshot",
                    "Inferred Windows x64 snapshot ABI facts for a recovered function signature",
                    std::array{
                        recode::observability::telemetry::Field{
                            "recode.trace_test_snapshot.inferred_parameter_storage_count",
                            static_cast<std::int64_t>(target.abi_plan->inferred_parameter_storage_count)},
                        recode::observability::telemetry::Field{"recode.trace_test_snapshot.inferred_return_storage",
                                                          target.abi_plan->inferred_return_storage},
                        recode::observability::telemetry::Field{
                            "recode.trace_test_snapshot.inferred_pcode_pointer_root_count",
                            static_cast<std::int64_t>(target.abi_plan->inferred_pcode_pointer_root_count)},
                        recode::observability::telemetry::Field{
                            "recode.trace_test_snapshot.inferred_pcode_mock_pointer_argument_count",
                            static_cast<std::int64_t>(target.abi_plan->inferred_pcode_mock_pointer_argument_count)},
                        recode::observability::telemetry::Field{"recode.trace_test_snapshot.inferred_opaque_pointer_return",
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
            recode::observability::telemetry::log(
                recode::observability::telemetry::Severity::debug, "trace_test_snapshot",
                "Inferred Windows x64 ABI locations for recovered mock callees",
                std::array{recode::observability::telemetry::Field{
                               "recode.trace_test_snapshot.inferred_callee_parameter_count",
                               static_cast<std::int64_t>(inferred_callee_parameter_storage_count)},
                           recode::observability::telemetry::Field{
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
    // When a bounded batch includes both a direct callee and its caller, reuse the callee's analyzed global-output
    // summary at that call boundary. This preserves writes that the caller never reloads without expanding analysis
    // to unrelated functions or pretending that every direct call is memory-pure.
    for (auto& owner : run.targets)
        for (auto& [absolute_entry, callee] : owner.callees) {
            if (module_identity(callee.identity.module) != module_identity(owner.result.target.module))
                continue;
            const auto analyzed_callee = std::ranges::find_if(run.targets, [&](const TargetRuntime& candidate) {
                return candidate.absolute_entry == absolute_entry && candidate.abi_plan.has_value();
            });
            if (analyzed_callee != run.targets.end())
                callee.abi.global_memory = analyzed_callee->abi_plan->global_memory;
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

/// Replays one trace in TTD scheduler order and writes invocations accepted by the bounded proof.
/// @param request Finalized trace and analyzed targets whose generated test directories receive the snapshots.
/// @param task_cancellation Cancellation source owned by the returned asynchronous extraction task.
/// @param operation_cancellation Cancellation source shared with the parent RPC operation.
/// @param operation_control Lifecycle state updated while TTD replay performs the extraction.
/// @return Per-target snapshot outcomes, or an operation-level diagnostic when replay cannot complete safely.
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
    // The replay engine's global thread catalog covers threads created anywhere in the trace, including threads that
    // have not started at the minimum position. A one-thread trace cannot contain an out-of-target concurrent writer.
    const auto trace_thread_count = engine->GetThreadCount();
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
            if (target_needs_dynamic_instruction_observation(target_runtime)) {
                bool entry_covered{};
                bool any_range{};
                // Watch each authoritative body extent separately so holes between basic blocks do not become part
                // of the target's coverage claim, while omitted instructions inside a block still trigger callbacks.
                for (const auto& body_range : target.function.body.ranges()) {
                    if (body_range.start.space != target.function.key.entry.space ||
                        body_range.start.offset < preferred_image_base ||
                        body_range.end.offset < body_range.start.offset ||
                        body_range.end.offset == std::numeric_limits<std::uint64_t>::max())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::invalid_argument,
                            "A dynamic-path function body contains a range that cannot be normalized to its image.",
                            "Refresh the function body ranges and retry snapshot extraction."));
                    const auto first_rva = body_range.start.offset - preferred_image_base;
                    const auto past_last_rva = body_range.end.offset - preferred_image_base + 1U;
                    if (first_rva >= target_runtime.module_size ||
                        past_last_rva > target_runtime.module_size || past_last_rva <= first_rva ||
                        !install_execute_watchpoint(first_rva, past_last_rva - first_rva))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "TTD could not install an execute watchpoint for an analyzed function body range.",
                            "Refresh the function body and use a TTD Replay runtime that supports execute watchpoints."));
                    any_range = true;
                    entry_covered |= entry_is_covered_by(first_rva, past_last_rva);
                }
                if (any_range) {
                    // A recovered body set can be partial while the analyzed instruction list already contains
                    // additional decoded blocks. Cover those known instructions explicitly, preserving detection of
                    // executed instructions that are absent from both the body set and the decoded listing.
                    for (const auto& instruction : target.instructions) {
                        if (instruction.length == 0U || instruction.key.address.space != target.function.key.entry.space ||
                            instruction.length - 1U >
                                std::numeric_limits<std::uint64_t>::max() - instruction.key.address.offset ||
                            instruction.key.address.offset < preferred_image_base)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "A decoded instruction cannot be bounded inside the analyzed target image.",
                                "Refresh the instruction addresses, lengths, and function body ranges."));
                        const auto instruction_end = instruction.key.address.offset + instruction.length - 1U;
                        const bool covered_by_body = std::ranges::any_of(
                            target.function.body.ranges(), [&](const auto& body_range) {
                                return body_range.start.space == instruction.key.address.space &&
                                       body_range.start.offset <= instruction.key.address.offset &&
                                       body_range.end.offset >= instruction_end;
                            });
                        if (covered_by_body)
                            continue;
                        const auto instruction_rva = instruction.key.address.offset - preferred_image_base;
                        if (instruction_rva >= target_runtime.module_size ||
                            instruction.length > target_runtime.module_size - instruction_rva ||
                            !install_execute_watchpoint(instruction_rva, instruction.length))
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_unavailable,
                                "TTD could not install an execute watchpoint for a decoded body instruction.",
                                "Refresh the analyzed body and use a TTD Replay runtime that supports execute "
                                "watchpoints."));
                        entry_covered |= entry_is_covered_by(instruction_rva, instruction_rva + instruction.length);
                    }
                }
                // Function bodies can omit a directly reachable block even when every listed instruction is
                // decoded. Watch static conditional/unconditional destinations outside the body so execution cannot
                // silently escape the Low-P-code coverage map; modeled terminal tail mocks own their destinations.
                for (const auto& instruction : target.instructions) {
                    if ((instruction.flow.kind != core::FlowKind::branch &&
                         instruction.flow.kind != core::FlowKind::conditional_branch) ||
                        !instruction.flow.target || instruction.flow.target->space != target.function.key.entry.space ||
                        instruction.flow.target->offset < preferred_image_base ||
                        instruction.key.address.offset < preferred_image_base)
                        continue;
                    const auto target_rva = instruction.flow.target->offset - preferred_image_base;
                    const auto call_site_rva = instruction.key.address.offset - preferred_image_base;
                    const bool body_contains_target = target.function.body.contains(*instruction.flow.target);
                    const bool is_modeled_tail_mock = std::ranges::any_of(
                        target_runtime.abi_plan->mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                            return candidate.tail_call && candidate.call_site_rva == call_site_rva;
                        });
                    if (body_contains_target || is_modeled_tail_mock || target_rva >= target_runtime.module_size)
                        continue;
                    if (!install_execute_watchpoint(target_rva, 1U))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "TTD could not watch a decoded branch destination outside the analyzed function body.",
                            "Refresh the target's branch map and use a TTD Replay runtime that supports execute "
                            "watchpoints."));
                }
                // Older analysis records may omit body ranges. In that case, watch decoded instruction extents
                // individually; this remains precise, though it cannot detect an omitted instruction in a gap.
                if (!any_range) {
                    for (const auto& instruction : target.instructions) {
                        if (instruction.length == 0U || instruction.key.address.offset < preferred_image_base)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "A dynamic-path instruction has no bounded image-relative address or length.",
                                "Refresh the decoded instruction listing and retry snapshot extraction."));
                        const auto rva = instruction.key.address.offset - preferred_image_base;
                        if (rva >= target_runtime.module_size ||
                            instruction.length > target_runtime.module_size - rva ||
                            !install_execute_watchpoint(rva, instruction.length))
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_unavailable,
                                "TTD could not install an execute watchpoint for a decoded target instruction.",
                                "Refresh the analyzed function body and retry snapshot extraction."));
                        entry_covered |= entry_is_covered_by(rva, rva + instruction.length);
                    }
                }
                if (!entry_covered) {
                    if (!install_execute_watchpoint(target.identity.relative_entry, 1U))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "TTD could not install an execute watchpoint at the selected target entry.",
                            "Refresh the function entry and use a TTD Replay runtime that supports execute watchpoints."));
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
        dynamic_path_span->attribute("snapshot.external_api.boundary_count",
                                     bounded_count(run.external_api_boundary_count));
        dynamic_path_span->attribute("snapshot.external_api.rejected_count",
                                     bounded_count(run.external_api_rejected_count));
        dynamic_path_span->attribute("snapshot.trace_thread_count", bounded_count(trace_thread_count));
        dynamic_path_span->attribute("snapshot.concurrent_mutation_audit_skipped_single_thread_trace",
                                     trace_thread_count == 1U);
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

    if (!run.observed_invocations.empty() && trace_thread_count != 1U) {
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
        // With one recorded thread, the first pass already observed every possible writer; replaying the whole trace
        // again cannot find a concurrent mutation and would only repeat the dominant TTD cost.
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
            // Callback arguments are portable identities too, but they do not occupy relocatable object slots.
            for (const auto& argument : snapshot.arguments) {
                if (argument.kind == core::SnapshotValueKind::function_pointer)
                    ++result.function_pointer_arguments_captured;
            }
            for (const auto& mock_call : snapshot.mock_calls) {
                for (const auto& argument : mock_call.arguments) {
                    if (argument.kind == core::SnapshotValueKind::function_pointer)
                        ++result.function_pointer_arguments_captured;
                }
            }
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
