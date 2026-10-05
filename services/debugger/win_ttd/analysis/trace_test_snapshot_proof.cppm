// Module purpose: This partition proves supported Windows x64 p-code argument, memory-origin, and direct-call paths.
// It turns decoded instructions into bounded canonical routes and rejects data flows whose replay inputs cannot be
// distinguished safely from target-owned computations.
export module recode.service.debugger.win_ttd.analysis.trace_test_snapshot_extractor:proof;

import std;
import recode.core;
import :model;

export namespace recode::services::debugger::win_ttd::analysis {

namespace snapshot_detail {
/// Identifies a p-code varnode by its address space, offset, and exact width for conservative pointer-origin flow.
using PcodeStorageKey = std::tuple<std::string, std::uint64_t, std::uint32_t>;

/// Carries one function-argument pointer origin through supported address arithmetic.
struct PointerOrigin {
    /// Zero-based ABI argument whose pointer is the only proven base.
    std::size_t argument_index{};
    /// True when the pointer is rooted in a direct module-global address rather than a function argument.
    bool module_global{};
    /// Module-relative address of the global root when module_global is true.
    std::uint64_t global_relative_address{};
    /// Nonnegative byte displacement from that argument pointer.
    std::uint64_t offset{};
    /// Pointer slots followed from the stable root to reach the current object.
    std::vector<std::uint64_t> pointer_path;
    /// Optional scalar-parameter expression that selects an array-like offset from this root.
    std::optional<SnapshotDynamicOffsetPlan> dynamic_offset;
};

/// Distinguishes fixed nested objects from one invocation-specific array element route.
struct SnapshotPointerRoute {
    /// Constant pointer-field offsets followed from the root object.
    std::vector<std::uint64_t> pointer_path;
    /// Optional nonnegative indexed displacement relative to the current object.
    std::optional<SnapshotDynamicOffsetPlan> dynamic_offset;
    /// Provides deterministic map ordering for the conservative p-code provenance pass.
    auto operator<=>(const SnapshotPointerRoute&) const = default;
};

/// Finds the origin associated with one exact p-code storage location.
/// @param origins Current pointer-origin environment for the target's straight-line p-code.
/// @param storage Varnode location whose value is being interpreted as an address.
/// @return Proven root and displacement, or no value when the varnode has another/unknown origin.
[[nodiscard]] inline std::optional<PointerOrigin>
pointer_origin_for(const std::map<PcodeStorageKey, PointerOrigin>& origins, const core::StorageLocation& storage) {
    const auto found = origins.find({storage.space.name(), storage.offset, storage.size});
    return found == origins.end() ? std::nullopt : std::optional<PointerOrigin>{found->second};
}

/// Merges sorted byte offsets into deterministic contiguous snapshot ranges.
/// @param bytes Ordered per-byte flags selected by the caller for one memory boundary.
/// @param select Returns whether a byte belongs in this boundary's range set.
/// @return Nonempty contiguous ranges with exact offsets and widths.
template <typename ByteState, typename Predicate>
[[nodiscard]] inline std::vector<SnapshotMemoryRangePlan>
merge_memory_ranges(const std::map<std::uint64_t, ByteState>& bytes, Predicate select) {
    std::vector<SnapshotMemoryRangePlan> ranges;
    for (const auto& [offset, state] : bytes) {
        if (!select(state))
            continue;
        if (!ranges.empty() && ranges.back().offset + ranges.back().size == offset &&
            ranges.back().size < std::numeric_limits<std::uint32_t>::max()) {
            ++ranges.back().size;
        } else {
            ranges.push_back(SnapshotMemoryRangePlan{.offset = offset, .size = 1U});
        }
    }
    return ranges;
}

/// Derives a bounded scalar-pointer memory closure only when every access has a provable argument-relative address.
/// @param target Analyzed prototype and ordered Sleigh/p-code body for one requested function.
/// @param plan ABI layout whose pointer parameters receive the resulting input/output range sets.
/// @return Success after rejecting branches, calls, globals, stack memory, dynamic indexes, and unknown origins.
[[nodiscard]] inline std::expected<void, core::SnapshotDiagnostic>
analyze_pointer_memory_accesses(const core::contracts::TraceTestSnapshotTarget& target, ScalarAbiPlan& plan,
                                std::uint64_t module_size) {
    struct ByteState {
        /// Whether the trace-entry byte is required because a target read occurred before any target store.
        bool input{};
        /// Whether a target store makes the final byte part of the comparison boundary.
        bool output{};
        /// Whether a target-owned definition has occurred earlier in the linear p-code stream.
        bool written{};
        /// Latest analyzed mock boundary before the final target-owned write, if that write follows a call.
        std::optional<std::size_t> last_target_write_after_call;
        /// Whether this eight-byte LOAD materializes a pointer used as a later memory address.
        bool pointer_edge{};
        /// Marks the first byte of one pointer slot so adjacent pointer fields remain distinct.
        bool pointer_edge_start{};
    };
    constexpr std::uint64_t maximum_object_extent = 64U * 1024U;
    // These x86 Sleigh register-space slots map the Windows x64 nonvolatile GPRs retained across a direct CALL.
    /// Identifies x86 register-space slots whose full-width values Windows x64 callees preserve.
    /// @param offset Byte offset of one register-space varnode.
    /// @return True for RBX, RBP, RSI, RDI, and R12-R15.
    const auto is_windows_x64_nonvolatile_integer_register = [](std::uint64_t offset) {
        switch (offset) {
            case 0x18U: // RBX
            case 0x28U: // RBP
            case 0x30U: // RSI
            case 0x38U: // RDI
            case 0xa0U: // R12
            case 0xa8U: // R13
            case 0xb0U: // R14
            case 0xb8U: // R15
                return true;
            default:
                return false;
        }
    };
    const auto unsupported = [](std::string message) {
        return std::unexpected(diagnostic(
            core::SnapshotDiagnosticCode::unsupported_abi, std::move(message),
            "Use a straight-line Windows x64 function that accesses only bounded scalar fields through analyzed "
            "pointer arguments, then regenerate its signature and p-code."));
    };
    std::map<PcodeStorageKey, PointerOrigin> origins;
    for (std::size_t argument = 0U; argument < plan.pointer_pointee_sizes.size(); ++argument) {
        if (plan.pointer_pointee_sizes[argument] == 0U)
            continue;
        const auto& storage = target.function.signature->parameters[argument].storage.front();
        origins.emplace(PcodeStorageKey{storage.space.name(), storage.offset, storage.size},
                        PointerOrigin{.argument_index = argument});
    }
    using PathByteState = std::map<std::uint64_t, ByteState>;
    using RoutedByteState = std::map<SnapshotPointerRoute, PathByteState>;
    std::vector<RoutedByteState> accessed(plan.pointer_pointee_sizes.size());
    std::map<std::uint64_t, RoutedByteState> accessed_globals;
    std::vector<std::map<std::uint32_t, RoutedByteState>> mock_effect_bytes(plan.mock_calls.size());
    std::vector<std::map<std::uint64_t, RoutedByteState>> mock_global_effect_bytes(plan.mock_calls.size());
    std::map<PcodeStorageKey, SnapshotDynamicOffsetPlan> scalar_index_origins;
    const auto scalar_index_for =
        [&](const core::StorageLocation& storage) -> std::optional<SnapshotDynamicOffsetPlan> {
        const auto found = scalar_index_origins.find({storage.space.name(), storage.offset, storage.size});
        return found == scalar_index_origins.end() ? std::nullopt
                                                   : std::optional<SnapshotDynamicOffsetPlan>{found->second};
    };
    struct MockPointerOrigin {
        /// Index of the ordered direct call that receives this argument pointer.
        std::size_t call_plan_index{};
        /// Callee parameter ordinal whose pointer value aliases a tested root.
        std::uint32_t argument_index{};
        /// Proven argument/global root and the pointer argument's starting displacement.
        PointerOrigin origin;
    };
    std::vector<MockPointerOrigin> prior_mock_pointer_origins;
    std::optional<std::size_t> latest_call_plan_index;
    if (target.function.key.entry.offset < target.identity.relative_entry)
        return unsupported("The target entry cannot be normalized to the analyzed image base.");
    const auto preferred_image_base = target.function.key.entry.offset - target.identity.relative_entry;
    const auto origin_for = [&](const core::StorageLocation& storage) -> std::optional<PointerOrigin> {
        if (const auto known = pointer_origin_for(origins, storage))
            return known;
        if (storage.space.name() != "const" || storage.offset < preferred_image_base)
            return std::nullopt;
        const auto relative_address = storage.offset - preferred_image_base;
        if (relative_address >= module_size)
            return std::nullopt;
        return PointerOrigin{.module_global = true, .global_relative_address = relative_address};
    };
    std::vector<const core::Instruction*> ordered_instructions;
    ordered_instructions.reserve(target.instructions.size());
    for (const auto& instruction : target.instructions)
        ordered_instructions.push_back(std::addressof(instruction));
    std::ranges::sort(ordered_instructions, {},
                      [](const core::Instruction* instruction) { return instruction->key.address.offset; });

    // A 64-bit memory read is a pointer edge only when its result reaches another effective address; this keeps
    // ordinary integer fields from being mistaken for process pointers and makes nested object closure explicit.
    std::set<PcodeStorageKey> address_values;
    std::set<PcodeStorageKey> fixed_offset_address_values;
    for (const auto* instruction : ordered_instructions)
        for (const auto& operation : instruction->pcode.operations)
            if ((operation.opcode == core::PcodeOpcode::load || operation.opcode == core::PcodeOpcode::store) &&
                !operation.inputs.empty()) {
                address_values.emplace(operation.inputs.front().space.name(), operation.inputs.front().offset,
                                       operation.inputs.front().size);
                fixed_offset_address_values.emplace(operation.inputs.front().space.name(),
                                                    operation.inputs.front().offset, operation.inputs.front().size);
            }
    bool address_flow_changed = true;
    while (address_flow_changed) {
        address_flow_changed = false;
        for (const auto* instruction : ordered_instructions) {
            for (const auto& operation : instruction->pcode.operations) {
                if (!operation.output || operation.inputs.empty())
                    continue;
                const PcodeStorageKey output_key{operation.output->space.name(), operation.output->offset,
                                                 operation.output->size};
                const bool output_is_address = address_values.contains(output_key);
                const bool output_is_fixed_offset_address = fixed_offset_address_values.contains(output_key);
                if (!output_is_address && !output_is_fixed_offset_address)
                    continue;
                const bool unary_address_copy =
                    operation.opcode == core::PcodeOpcode::copy || operation.opcode == core::PcodeOpcode::cast ||
                    operation.opcode == core::PcodeOpcode::int_zext || operation.opcode == core::PcodeOpcode::int_sext;
                if (unary_address_copy) {
                    const auto& input = operation.inputs.front();
                    const PcodeStorageKey input_key{input.space.name(), input.offset, input.size};
                    if (output_is_address)
                        address_flow_changed |= address_values.emplace(input_key).second;
                    if (output_is_fixed_offset_address)
                        address_flow_changed |= fixed_offset_address_values.emplace(input_key).second;
                    continue;
                }
                if ((operation.opcode != core::PcodeOpcode::int_add &&
                     operation.opcode != core::PcodeOpcode::int_sub) ||
                    operation.inputs.size() != 2U)
                    continue;
                if (output_is_address) {
                    for (const auto& input : operation.inputs)
                        if (input.space.name() != "const")
                            address_flow_changed |=
                                address_values.emplace(input.space.name(), input.offset, input.size).second;
                }
                if (output_is_fixed_offset_address) {
                    const auto& left = operation.inputs[0];
                    const auto& right = operation.inputs[1];
                    // Dynamic sums retain typed pointer provenance; only a constant displacement can introduce an
                    // otherwise scalar integer parameter as a new stable object root.
                    if (right.space.name() == "const" && left.space.name() != "const")
                        address_flow_changed |=
                            fixed_offset_address_values.emplace(left.space.name(), left.offset, left.size).second;
                    else if (operation.opcode == core::PcodeOpcode::int_add && left.space.name() == "const" &&
                             right.space.name() != "const")
                        address_flow_changed |=
                            fixed_offset_address_values.emplace(right.space.name(), right.offset, right.size).second;
                }
            }
        }
    }

    for (std::size_t argument = 0U; argument < target.parameter_types.size(); ++argument) {
        const auto& type = target.parameter_types[argument];
        if (type.size != sizeof(std::uint64_t) ||
            (type.kind != core::DataTypeKind::signed_integer && type.kind != core::DataTypeKind::unsigned_integer &&
             type.kind != core::DataTypeKind::unknown) ||
            argument >= target.function.signature->parameters.size())
            continue;
        const auto& parameter = target.function.signature->parameters[argument];
        if (parameter.storage.size() != 1U || parameter.storage.front().space.name() != "register" ||
            parameter.storage.front().size != sizeof(std::uint64_t))
            continue;
        const auto& storage = parameter.storage.front();
        const PcodeStorageKey key{storage.space.name(), storage.offset, storage.size};
        if (!fixed_offset_address_values.contains(key))
            continue;
        // Width and unknown type metadata cannot establish pointer identity; only fixed-offset p-code address flow
        // promotes these bits into a captured object root.
        plan.opaque_pointer_root_arguments[argument] = true;
        ++plan.inferred_pcode_pointer_root_count;
        origins.emplace(key, PointerOrigin{.argument_index = argument});
    }

    for (std::size_t argument = 0U; argument < plan.parameter_sizes.size(); ++argument) {
        if (plan.pointer_pointee_sizes[argument] != 0U || plan.opaque_pointer_root_arguments[argument] ||
            plan.parameter_floating_point[argument])
            continue;
        const auto& type = target.parameter_types[argument];
        if (type.kind != core::DataTypeKind::signed_integer && type.kind != core::DataTypeKind::unsigned_integer &&
            type.kind != core::DataTypeKind::enumeration)
            continue;
        const auto& storage = target.function.signature->parameters[argument].storage.front();
        if (storage.space.name() != "register")
            continue;
        const SnapshotDynamicOffsetPlan expression{.parameter_index = argument,
                                                   .scale = 1U,
                                                   .displacement = 0,
                                                   .parameter_size = plan.parameter_sizes[argument],
                                                   .signed_parameter = type.kind == core::DataTypeKind::signed_integer};
        scalar_index_origins.emplace(PcodeStorageKey{storage.space.name(), storage.offset, storage.size}, expression);
        // Sleigh may widen a 32-bit ABI value before scaling it into an address; retain both exact input views.
        if (storage.size < sizeof(std::uint64_t))
            scalar_index_origins.emplace(PcodeStorageKey{storage.space.name(), storage.offset,
                                                         static_cast<std::uint32_t>(sizeof(std::uint64_t))},
                                         expression);
    }

    const auto pointer_edge_ranges = [](const PathByteState& bytes, const SnapshotPointerRoute& route) {
        std::vector<SnapshotMemoryRangePlan> ranges;
        for (auto iterator = bytes.begin(); iterator != bytes.end(); ++iterator) {
            if (!iterator->second.pointer_edge_start)
                continue;
            const auto offset = iterator->first;
            bool complete_pointer = true;
            for (std::uint64_t byte = 0U; byte < sizeof(std::uint64_t); ++byte) {
                const auto part = bytes.find(offset + byte);
                complete_pointer &= part != bytes.end() && part->second.pointer_edge;
            }
            if (complete_pointer)
                ranges.push_back(SnapshotMemoryRangePlan{.offset = offset,
                                                         .size = static_cast<std::uint32_t>(sizeof(std::uint64_t)),
                                                         .pointer_path = route.pointer_path,
                                                         .pointer_edge = true,
                                                         .dynamic_offset = route.dynamic_offset});
        }
        return ranges;
    };

    for (const auto* instruction : ordered_instructions) {
        for (const auto& operation : instruction->pcode.operations) {
            const bool is_load = operation.opcode == core::PcodeOpcode::load;
            const bool is_store = operation.opcode == core::PcodeOpcode::store;
            if (operation.opcode == core::PcodeOpcode::branch || operation.opcode == core::PcodeOpcode::cbranch ||
                operation.opcode == core::PcodeOpcode::branch_ind || operation.opcode == core::PcodeOpcode::call_ind ||
                operation.opcode == core::PcodeOpcode::call_other)
                return unsupported("Memory-access targets with control-flow branches or indirect calls cannot be "
                                   "reduced to a sound straight-line memory boundary.");

            if (operation.opcode == core::PcodeOpcode::call) {
                if (!instruction->flow.target || instruction->key.address.offset < preferred_image_base)
                    return unsupported("A memory target has an unresolved direct-call boundary.");
                const auto call_site_rva = instruction->key.address.offset - preferred_image_base;
                if (instruction->flow.target->offset >= preferred_image_base &&
                    instruction->flow.target->offset - preferred_image_base == target.identity.relative_entry)
                    return unsupported("Recursive targets with memory effects cannot yet separate recursive local "
                                       "definitions from external mock effects.");
                const auto call_plan =
                    std::ranges::find(plan.mock_calls, call_site_rva, &SnapshotMockCallPlan::call_site_rva);
                if (call_plan == plan.mock_calls.end())
                    return unsupported("A direct call in a memory target has no verified callsite plan.");
                const auto call_plan_index = static_cast<std::size_t>(call_plan - plan.mock_calls.begin());
                latest_call_plan_index = call_plan_index;
                const auto callee = std::ranges::find_if(target.call_targets, [&](const auto& candidate) {
                    return candidate.identity == call_plan->callee;
                });
                if (callee == target.call_targets.end())
                    return unsupported("A direct memory-target callee has no matching analyzed prototype.");
                for (std::size_t argument = 0U; argument < callee->parameter_types.size(); ++argument) {
                    if (callee->parameter_types[argument].kind != core::DataTypeKind::pointer)
                        continue;
                    if (argument >= callee->signature.parameters.size() ||
                        callee->signature.parameters[argument].storage.size() != 1U)
                        return unsupported("A pointer mock argument has no single analyzed ABI storage location.");
                    const auto origin = origin_for(callee->signature.parameters[argument].storage.front());
                    if (origin)
                        prior_mock_pointer_origins.push_back(MockPointerOrigin{
                            .call_plan_index = call_plan_index,
                            .argument_index = static_cast<std::uint32_t>(argument),
                            .origin = *origin,
                        });
                }
                // The direct call is ABI-validated above, so only full-width Windows x64 nonvolatile GPR facts
                // survive; volatile and partial-register origins may have been replaced by the callee.
                std::erase_if(origins, [&](const auto& item) {
                    const auto& [space, offset, size] = item.first;
                    if (space != "register")
                        return false;
                    const bool preserved_register =
                        size == sizeof(std::uint64_t) && is_windows_x64_nonvolatile_integer_register(offset);
                    return !preserved_register;
                });
            }

            if (is_load || is_store) {
                const auto expected_input_count = is_load ? 1U : 2U;
                if (operation.inputs.size() != expected_input_count || !operation.memory_space ||
                    operation.memory_space->name() != "ram")
                    return unsupported("A memory operation has an unresolved address, width, or non-process memory "
                                       "space.");
                const auto origin = origin_for(operation.inputs.front());
                const auto width =
                    is_load ? (operation.output ? operation.output->size : 0U) : operation.inputs.back().size;
                // Typed pointers, proven integer roots, and bounded globals share the memory-width validation below.
                const bool supported_memory_root =
                    origin &&
                    (origin->module_global || (origin->argument_index < plan.pointer_pointee_sizes.size() &&
                                               (plan.pointer_pointee_sizes[origin->argument_index] != 0U ||
                                                (origin->argument_index < plan.opaque_pointer_root_arguments.size() &&
                                                 plan.opaque_pointer_root_arguments[origin->argument_index]))));
                if (!supported_memory_root || width == 0U || width > 8U)
                    return unsupported(std::format(
                        "A load or store is not rooted in a resolved pointer, a p-code-proven positional address "
                        "value, or a direct module-global address (instruction 0x{:X}, address space '{}', "
                        "offset 0x{:X}, width {}).",
                        instruction->key.address.offset, operation.inputs.front().space.name(),
                        operation.inputs.front().offset, width));
                if (origin->offset > maximum_object_extent || width > maximum_object_extent - origin->offset)
                    return unsupported("A pointer access exceeds the bounded 64 KiB per-object snapshot extent.");
                if (origin->module_global && (origin->global_relative_address >= module_size ||
                                              origin->offset > module_size - origin->global_relative_address ||
                                              width > module_size - origin->global_relative_address - origin->offset))
                    return unsupported("A direct global access extends beyond the loaded module image.");
                const bool pointer_edge = is_load && width == target.pointer_width / 8U && operation.output &&
                                          address_values.contains({operation.output->space.name(),
                                                                   operation.output->offset, operation.output->size});
                if (origin->dynamic_offset && !origin->pointer_path.empty())
                    return unsupported("Dynamic indexes below a nested pointer field cannot yet be represented as a "
                                       "stable pointer-edge path.");
                if (pointer_edge && origin->dynamic_offset)
                    return unsupported("An indexed pointer table cannot be normalized without a trace-derived "
                                       "element identity.");
                const SnapshotPointerRoute route{.pointer_path = origin->pointer_path,
                                                 .dynamic_offset = origin->dynamic_offset};
                auto& bytes = origin->module_global ? accessed_globals[origin->global_relative_address][route]
                                                    : accessed[origin->argument_index][route];
                for (std::uint64_t offset = origin->offset; offset < origin->offset + width; ++offset) {
                    auto& state = bytes[offset];
                    if (pointer_edge && state.written)
                        return unsupported("The target loads a pointer field after defining it locally; output pointer "
                                           "graph changes are not yet safely normalizable.");
                    if (pointer_edge && latest_call_plan_index)
                        return unsupported("A mock changes a pointer edge that the caller later dereferences; pointer "
                                           "graph effects need an explicit call-boundary alias proof.");
                    if (is_store && state.pointer_edge)
                        return unsupported("The target writes through a pointer slot after using it as an object edge; "
                                           "pointer-field output comparison is not yet supported.");
                    if (pointer_edge)
                        state.pointer_edge = true;
                    if (pointer_edge && offset == origin->offset)
                        state.pointer_edge_start = true;
                    if (is_load && !pointer_edge) {
                        const bool target_redefined_after_latest_call =
                            state.written && state.last_target_write_after_call == latest_call_plan_index;
                        std::optional<MockPointerOrigin> mock_origin;
                        if (latest_call_plan_index && !target_redefined_after_latest_call) {
                            for (auto candidate = prior_mock_pointer_origins.rbegin();
                                 candidate != prior_mock_pointer_origins.rend(); ++candidate) {
                                const auto& base = candidate->origin;
                                const bool same_root =
                                    base.module_global == origin->module_global &&
                                    (base.module_global
                                         ? base.global_relative_address == origin->global_relative_address
                                         : base.argument_index == origin->argument_index);
                                if (same_root && !base.dynamic_offset && base.pointer_path == origin->pointer_path &&
                                    latest_call_plan_index == candidate->call_plan_index &&
                                    base.offset <= origin->offset) {
                                    mock_origin = *candidate;
                                    break;
                                }
                            }
                        }
                        // Previously written caller bytes remain output oracles; final output and return checks
                        // detect a callee mutation that a zero-argument source mock cannot replay.
                        if (mock_origin) {
                            const auto effect_offset = origin->offset - mock_origin->origin.offset;
                            const SnapshotPointerRoute effect_route{.dynamic_offset = origin->dynamic_offset};
                            mock_effect_bytes[mock_origin->call_plan_index][mock_origin->argument_index][effect_route]
                                             [effect_offset + (offset - origin->offset)] =
                                                 ByteState{.input = false, .output = true};
                        } else if (latest_call_plan_index && !target_redefined_after_latest_call &&
                                   origin->module_global) {
                            const SnapshotPointerRoute effect_route{.pointer_path = origin->pointer_path,
                                                                    .dynamic_offset = origin->dynamic_offset};
                            mock_global_effect_bytes[*latest_call_plan_index][origin->global_relative_address]
                                                    [effect_route][offset] = ByteState{.input = false, .output = true};
                        } else if (latest_call_plan_index && !target_redefined_after_latest_call && !state.written) {
                            return unsupported("A caller read follows an external call that cannot be tied to a "
                                               "modeled pointer argument; its memory effect is ambiguous.");
                        } else if (!state.written) {
                            state.input = true;
                        }
                    }
                    if (is_store) {
                        state.output = true;
                        state.written = true;
                        state.last_target_write_after_call = latest_call_plan_index;
                    }
                }
            }

            if (!operation.output)
                continue;
            std::optional<SnapshotDynamicOffsetPlan> scalar_index_propagated;
            if ((operation.opcode == core::PcodeOpcode::copy || operation.opcode == core::PcodeOpcode::cast ||
                 operation.opcode == core::PcodeOpcode::int_zext || operation.opcode == core::PcodeOpcode::int_sext) &&
                operation.inputs.size() == 1U) {
                scalar_index_propagated = scalar_index_for(operation.inputs.front());
            } else if ((operation.opcode == core::PcodeOpcode::int_add ||
                        operation.opcode == core::PcodeOpcode::int_sub ||
                        operation.opcode == core::PcodeOpcode::int_mult ||
                        operation.opcode == core::PcodeOpcode::int_left) &&
                       operation.inputs.size() == 2U) {
                for (std::size_t expression_operand = 0U; expression_operand < 2U; ++expression_operand) {
                    const auto expression = scalar_index_for(operation.inputs[expression_operand]);
                    const auto& constant = operation.inputs[1U - expression_operand];
                    if (!expression || constant.space.name() != "const" ||
                        constant.offset > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                        continue;
                    auto adjusted = *expression;
                    const auto adjustment = static_cast<std::int64_t>(constant.offset);
                    if (operation.opcode == core::PcodeOpcode::int_add) {
                        if (adjusted.displacement <= std::numeric_limits<std::int64_t>::max() - adjustment) {
                            adjusted.displacement += adjustment;
                            scalar_index_propagated = adjusted;
                        }
                    } else if (operation.opcode == core::PcodeOpcode::int_sub && expression_operand == 0U) {
                        if (adjusted.displacement >= std::numeric_limits<std::int64_t>::min() + adjustment) {
                            adjusted.displacement -= adjustment;
                            scalar_index_propagated = adjusted;
                        }
                    } else if (operation.opcode == core::PcodeOpcode::int_mult) {
                        if (adjustment != 0 &&
                            adjusted.scale <=
                                std::numeric_limits<std::uint64_t>::max() / static_cast<std::uint64_t>(adjustment) &&
                            (adjusted.displacement >= 0
                                 ? adjusted.displacement <= std::numeric_limits<std::int64_t>::max() / adjustment
                                 : adjusted.displacement >= std::numeric_limits<std::int64_t>::min() / adjustment)) {
                            adjusted.scale *= static_cast<std::uint64_t>(adjustment);
                            adjusted.displacement *= adjustment;
                            scalar_index_propagated = adjusted;
                        }
                    } else if (operation.opcode == core::PcodeOpcode::int_left && expression_operand == 0U &&
                               adjustment < 63) {
                        const auto shift = static_cast<std::uint32_t>(adjustment);
                        if (adjusted.displacement >= 0 &&
                            adjusted.scale <= (std::numeric_limits<std::uint64_t>::max() >> shift) &&
                            adjusted.displacement <= (std::numeric_limits<std::int64_t>::max() >> shift)) {
                            adjusted.scale <<= shift;
                            adjusted.displacement <<= shift;
                            scalar_index_propagated = adjusted;
                        }
                    }
                    break;
                }
            }

            std::optional<PointerOrigin> propagated;
            if ((operation.opcode == core::PcodeOpcode::copy || operation.opcode == core::PcodeOpcode::cast ||
                 operation.opcode == core::PcodeOpcode::int_zext || operation.opcode == core::PcodeOpcode::int_sext) &&
                operation.inputs.size() == 1U) {
                propagated = pointer_origin_for(origins, operation.inputs.front());
            } else if (operation.opcode == core::PcodeOpcode::load && operation.inputs.size() == 1U &&
                       operation.output && operation.output->size == target.pointer_width / 8U &&
                       address_values.contains(
                           {operation.output->space.name(), operation.output->offset, operation.output->size})) {
                const auto base = origin_for(operation.inputs.front());
                if (base && base->offset <= maximum_object_extent && base->pointer_path.size() < 16U) {
                    propagated = *base;
                    propagated->pointer_path.push_back(base->offset);
                    propagated->offset = 0U;
                }
            } else if ((operation.opcode == core::PcodeOpcode::int_add ||
                        operation.opcode == core::PcodeOpcode::int_sub) &&
                       operation.inputs.size() == 2U) {
                for (std::size_t root_operand = 0U; root_operand < 2U; ++root_operand) {
                    const auto root = origin_for(operation.inputs[root_operand]);
                    const auto& constant = operation.inputs[1U - root_operand];
                    if (!root)
                        continue;
                    if (constant.space.name() == "const" &&
                        !(root_operand == 1U && operation.opcode == core::PcodeOpcode::int_sub)) {
                        auto adjusted = *root;
                        if (root->dynamic_offset) {
                            if (constant.offset > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                                continue;
                            const auto amount = static_cast<std::int64_t>(constant.offset);
                            if (operation.opcode == core::PcodeOpcode::int_add &&
                                adjusted.dynamic_offset->displacement <=
                                    std::numeric_limits<std::int64_t>::max() - amount) {
                                adjusted.dynamic_offset->displacement += amount;
                                propagated = std::move(adjusted);
                            } else if (operation.opcode == core::PcodeOpcode::int_sub &&
                                       adjusted.dynamic_offset->displacement >=
                                           std::numeric_limits<std::int64_t>::min() + amount) {
                                adjusted.dynamic_offset->displacement -= amount;
                                propagated = std::move(adjusted);
                            }
                        } else if (operation.opcode == core::PcodeOpcode::int_add &&
                                   constant.offset <= maximum_object_extent - root->offset) {
                            adjusted.offset = root->offset + constant.offset;
                            propagated = std::move(adjusted);
                        } else if (operation.opcode == core::PcodeOpcode::int_sub && constant.offset <= root->offset) {
                            adjusted.offset = root->offset - constant.offset;
                            propagated = std::move(adjusted);
                        }
                    } else if (operation.opcode == core::PcodeOpcode::int_add && !root->dynamic_offset) {
                        const auto dynamic = scalar_index_for(operation.inputs[1U - root_operand]);
                        if (dynamic) {
                            auto adjusted = *root;
                            adjusted.dynamic_offset = dynamic;
                            propagated = std::move(adjusted);
                        }
                    }
                    break;
                }
            }

            // Overlapping register slices invalidate prior pointer facts; only a proved copy/address expression is
            // reintroduced, so a later load cannot inherit a stale RCX-like value after an unrelated definition.
            const auto& output = *operation.output;
            const auto output_begin = output.offset;
            const auto output_end = output_begin + output.size;
            std::erase_if(origins, [&](const auto& item) {
                const auto& [space, offset, size] = item.first;
                if (space != output.space.name())
                    return false;
                const auto end = offset + size;
                return output_begin < end && offset < output_end;
            });
            std::erase_if(scalar_index_origins, [&](const auto& item) {
                const auto& [space, offset, size] = item.first;
                if (space != output.space.name())
                    return false;
                const auto end = offset + size;
                return output_begin < end && offset < output_end;
            });
            if (propagated)
                origins.insert_or_assign(PcodeStorageKey{output.space.name(), output.offset, output.size}, *propagated);
            if (scalar_index_propagated)
                scalar_index_origins.insert_or_assign(PcodeStorageKey{output.space.name(), output.offset, output.size},
                                                      *scalar_index_propagated);
        }
    }

    for (std::size_t argument = 0U; argument < accessed.size(); ++argument) {
        for (const auto& [route, bytes] : accessed[argument]) {
            const auto& pointer_path = route.pointer_path;
            const auto object_size = bytes.rbegin()->first + 1U;
            const auto append_ranges = [&](auto predicate, bool pointer_edge) {
                auto ranges = merge_memory_ranges(bytes, predicate);
                for (auto& range : ranges) {
                    range.pointer_path = pointer_path;
                    range.pointer_edge = pointer_edge;
                    range.dynamic_offset = route.dynamic_offset;
                }
                return ranges;
            };
            auto inputs = append_ranges([](const ByteState& state) { return state.input; }, false);
            auto outputs = append_ranges([](const ByteState& state) { return state.output; }, false);
            auto edges = pointer_edge_ranges(bytes, route);
            if (pointer_path.empty()) {
                if (!route.dynamic_offset)
                    plan.pointer_object_sizes[argument] = std::max(plan.pointer_object_sizes[argument], object_size);
                plan.input_memory_ranges[argument].insert(plan.input_memory_ranges[argument].end(), inputs.begin(),
                                                          inputs.end());
                plan.output_memory_ranges[argument].insert(plan.output_memory_ranges[argument].end(), outputs.begin(),
                                                           outputs.end());
            } else {
                plan.nested_pointer_objects[argument].push_back(SnapshotNestedObjectPlan{
                    .pointer_path = pointer_path,
                    .object_size = object_size,
                    .alignment = 16U,
                });
                plan.input_memory_ranges[argument].insert(plan.input_memory_ranges[argument].end(), inputs.begin(),
                                                          inputs.end());
                plan.output_memory_ranges[argument].insert(plan.output_memory_ranges[argument].end(), outputs.begin(),
                                                           outputs.end());
            }
            plan.pointer_edges_by_argument[argument].insert(plan.pointer_edges_by_argument[argument].end(),
                                                            edges.begin(), edges.end());
        }
    }
    for (const auto& [relative_address, routed_bytes] : accessed_globals) {
        SnapshotGlobalMemoryPlan global;
        global.relative_address = relative_address;
        for (const auto& [route, bytes] : routed_bytes) {
            const auto& pointer_path = route.pointer_path;
            const auto object_size = bytes.rbegin()->first + 1U;
            auto inputs = merge_memory_ranges(bytes, [](const ByteState& state) { return state.input; });
            auto outputs = merge_memory_ranges(bytes, [](const ByteState& state) { return state.output; });
            auto edges = pointer_edge_ranges(bytes, route);
            for (auto& range : inputs) {
                range.pointer_path = pointer_path;
                range.dynamic_offset = route.dynamic_offset;
            }
            for (auto& range : outputs) {
                range.pointer_path = pointer_path;
                range.dynamic_offset = route.dynamic_offset;
            }
            if (pointer_path.empty()) {
                if (!route.dynamic_offset)
                    global.object_size = std::max(global.object_size, object_size);
                global.input_ranges.insert(global.input_ranges.end(), inputs.begin(), inputs.end());
                global.output_ranges.insert(global.output_ranges.end(), outputs.begin(), outputs.end());
            } else {
                global.nested_objects.push_back(SnapshotNestedObjectPlan{
                    .pointer_path = pointer_path,
                    .object_size = object_size,
                    .alignment = 16U,
                });
                global.input_ranges.insert(global.input_ranges.end(), inputs.begin(), inputs.end());
                global.output_ranges.insert(global.output_ranges.end(), outputs.begin(), outputs.end());
            }
            global.pointer_edges.insert(global.pointer_edges.end(), edges.begin(), edges.end());
        }
        plan.global_memory.push_back(std::move(global));
    }
    // An unresolved return is portable only when the final RAX value still carries a proven captured-object origin.
    // This handles pointer-shaped decompiler output whose data-type table retained only the eight-byte base type.
    if (!plan.returns_void && !plan.returns_pointer && target.return_type.kind == core::DataTypeKind::unknown &&
        target.return_type.size == sizeof(std::uint64_t) && target.function.signature->return_storage.size() == 1U) {
        const auto& return_storage = target.function.signature->return_storage.front();
        if (return_storage.space.name() == "register" && return_storage.offset == 0U &&
            return_storage.size == sizeof(std::uint64_t) && pointer_origin_for(origins, return_storage)) {
            plan.returns_pointer = true;
            plan.return_pointee_size = 0U;
            plan.inferred_opaque_pointer_return = true;
        }
    }

    for (std::size_t call = 0U; call < mock_effect_bytes.size(); ++call)
        for (const auto& [argument, routes] : mock_effect_bytes[call]) {
            std::vector<SnapshotMemoryRangePlan> ranges;
            for (const auto& [route, bytes] : routes) {
                auto selected = merge_memory_ranges(bytes, [](const ByteState& state) { return state.output; });
                for (auto& range : selected) {
                    range.dynamic_offset = route.dynamic_offset;
                    ranges.push_back(std::move(range));
                }
            }
            plan.mock_calls[call].effects_by_argument.emplace(argument, std::move(ranges));
        }
    for (std::size_t call = 0U; call < mock_global_effect_bytes.size(); ++call)
        for (const auto& [relative_address, routes] : mock_global_effect_bytes[call]) {
            std::vector<SnapshotMemoryRangePlan> ranges;
            for (const auto& [route, bytes] : routes) {
                auto selected = merge_memory_ranges(bytes, [](const ByteState& state) { return state.output; });
                for (auto& range : selected) {
                    range.pointer_path = route.pointer_path;
                    range.dynamic_offset = route.dynamic_offset;
                    ranges.push_back(std::move(range));
                }
            }
            plan.mock_calls[call].effects_by_global.emplace(relative_address, std::move(ranges));
        }
    return {};
}

/// Reports whether a p-code opcode is pure, non-trapping scalar computation accepted by the ABI adapter.
[[nodiscard]] inline bool is_supported_scalar_opcode(core::PcodeOpcode opcode) {
    using enum core::PcodeOpcode;
    switch (opcode) {
        case copy:
        case branch:
        case cbranch:
        case call:
        case return_op:
        case int_equal:
        case int_not_equal:
        case int_sless:
        case int_sless_equal:
        case int_less:
        case int_less_equal:
        case int_zext:
        case int_sext:
        case int_add:
        case int_sub:
        case int_carry:
        case int_scarry:
        case int_sborrow:
        case int_two_comp:
        case int_negate:
            // x86 parity-flag lowering uses POPCOUNT as a pure side calculation with no memory or control-flow effects.
        case popcount:
        case int_xor:
        case int_and:
        case int_or:
        case int_left:
        case int_right:
        case int_sright:
        case int_mult:
        case bool_negate:
        case bool_xor:
        case bool_and:
        case bool_or:
        case multiequal:
        case piece:
        case subpiece:
        case cast:
        case float_equal:
        case float_not_equal:
        case float_less:
        case float_less_equal:
        case float_nan:
        case float_add:
        case float_mult:
        case float_sub:
        case float_neg:
        case float_abs:
        case float_int_to_float:
        case float_float_to_float:
        case float_trunc:
        case float_ceil:
        case float_floor:
        case float_round:
            return true;
        default:
            return false;
    }
}

/// Converts native Sleigh memory forms into the explicit operations consumed by snapshot memory proof.
/// @param source_instructions Ordered function instructions copied from the analyzed project.
/// @param pointer_width Target pointer width used to materialize absolute image addresses as p-code constants.
/// @return Owned instructions with direct RAM copies expressed as LOAD/STORE, matched x64 register saves represented
/// as proof-local copies, and x64 CALL/RET control-stack accesses elided.
[[nodiscard]] inline std::vector<core::Instruction>
normalize_snapshot_proof_instructions(std::span<const core::Instruction> source_instructions,
                                      std::uint8_t pointer_width) {
    struct PendingRegisterSave {
        /// Full-width register storage read by the PUSH save and required by the POP restore.
        core::StorageLocation register_storage;
        /// Address of the PUSH instruction whose implicit stack store is being normalized.
        std::uint64_t push_address{};
        /// P-code operation index of the PUSH's implicit RSP-based stack store.
        std::size_t store_operation_index{};
        /// Proof-local storage that preserves the exact pre-PUSH register value across the body.
        core::StorageLocation saved_value;
    };
    std::map<std::pair<std::uint64_t, std::size_t>, core::StorageLocation> normalized_push_stores;
    std::map<std::pair<std::uint64_t, std::size_t>, core::StorageLocation> normalized_pop_loads;
    std::vector<const core::Instruction*> ordered_instructions;
    ordered_instructions.reserve(source_instructions.size());
    for (const auto& instruction : source_instructions)
        ordered_instructions.push_back(std::addressof(instruction));
    std::ranges::sort(ordered_instructions, {},
                      [](const core::Instruction* instruction) { return instruction->key.address.offset; });

    // Pair full-width register saves in control-flow order so only matched ABI frame plumbing bypasses memory proof.
    // The function-body p-code may omit assembly mnemonics, so storage identity and operation shape define the pair.
    std::vector<std::optional<PendingRegisterSave>> pending_register_saves;
    std::uint64_t next_saved_value_offset{};
    /// Compares complete storage identity so save pairing cannot cross register slices or spaces.
    /// @param left First analyzer storage location.
    /// @param right Second analyzer storage location.
    /// @return True only when space, offset, and width match exactly.
    const auto storage_matches = [](const core::StorageLocation& left, const core::StorageLocation& right) {
        return left.space.name() == right.space.name() && left.offset == right.offset && left.size == right.size;
    };
    // Native SLEIGH loads and stores may carry one leading constant address-space selector that is removed later.
    /// Counts the raw-Sleigh address-space selector before normalized memory operands are compared.
    /// @param operation Raw p-code memory operation from the analyzed instruction.
    /// @param expected_input_count Number of memory operands after selector removal.
    /// @return One when a leading const selector is present, otherwise zero.
    const auto memory_space_selector_count = [](const core::PcodeOp& operation, std::size_t expected_input_count) {
        return operation.inputs.size() > expected_input_count && !operation.inputs.empty() &&
                       operation.inputs.front().space.name() == "const"
                   ? 1U
                   : 0U;
    };
    /// Confirms the instruction adjusts RSP by one pointer-width ABI slot at the selected p-code operation.
    /// @param instruction Instruction owning the stack adjustment.
    /// @param index P-code operation index to inspect.
    /// @param expected Opcode that distinguishes PUSH subtraction from POP addition.
    /// @return True only for an exact full-width RSP +/- 8 operation.
    const auto stack_adjustment_matches = [](const core::Instruction& instruction, std::size_t index,
                                             core::PcodeOpcode expected) {
        if (index >= instruction.pcode.operations.size())
            return false;
        const auto& operation = instruction.pcode.operations[index];
        return operation.opcode == expected && operation.output && operation.output->space.name() == "register" &&
               operation.output->offset == 0x20U && operation.output->size == sizeof(std::uint64_t) &&
               operation.inputs.size() == 2U && operation.inputs[0].space.name() == "register" &&
               operation.inputs[0].offset == 0x20U && operation.inputs[0].size == sizeof(std::uint64_t) &&
               operation.inputs[1].space.name() == "const" && operation.inputs[1].offset == sizeof(std::uint64_t) &&
               operation.inputs[1].size == sizeof(std::uint64_t);
    };
    /// Recognizes a PUSH-shaped full-width register save whose stack adjustment immediately precedes its STORE.
    /// @param instruction Candidate instruction containing one implicit stack save.
    /// @return Operation index, copied value storage, and original non-RSP register storage for an exact save shape.
    const auto stack_store_value = [&](const core::Instruction& instruction)
        -> std::optional<std::tuple<std::size_t, core::StorageLocation, core::StorageLocation>> {
        for (std::size_t index = 0U; index < instruction.pcode.operations.size(); ++index) {
            const auto& operation = instruction.pcode.operations[index];
            const auto selector_count = memory_space_selector_count(operation, 2U);
            if (operation.opcode != core::PcodeOpcode::store || !operation.memory_space ||
                operation.memory_space->name() != "ram" || operation.inputs.size() != 2U + selector_count ||
                operation.inputs[selector_count].space.name() != "register" ||
                operation.inputs[selector_count].offset != 0x20U ||
                operation.inputs[selector_count].size != sizeof(std::uint64_t) ||
                operation.inputs[selector_count + 1U].size != sizeof(std::uint64_t) || index < 2U ||
                !stack_adjustment_matches(instruction, index - 1U, core::PcodeOpcode::int_sub))
                continue;
            const auto& candidate = instruction.pcode.operations[index - 2U];
            if (candidate.opcode == core::PcodeOpcode::copy && candidate.output && candidate.inputs.size() == 1U &&
                storage_matches(*candidate.output, operation.inputs[selector_count + 1U]) &&
                candidate.inputs.front().space.name() == "register" && candidate.inputs.front().offset != 0x20U &&
                candidate.inputs.front().size == sizeof(std::uint64_t))
                return std::tuple{index, *candidate.output, candidate.inputs.front()};
        }
        return std::nullopt;
    };
    /// Recognizes a POP-shaped restore whose LOAD, RSP addition, and register COPY occur in ABI order.
    /// @param instruction Candidate instruction containing one implicit stack restore.
    /// @return Operation index, loaded value storage, and restored non-RSP register storage for an exact restore shape.
    const auto stack_load = [&](const core::Instruction& instruction)
        -> std::optional<std::tuple<std::size_t, core::StorageLocation, core::StorageLocation>> {
        for (std::size_t index = 0U; index < instruction.pcode.operations.size(); ++index) {
            const auto& operation = instruction.pcode.operations[index];
            const auto selector_count = memory_space_selector_count(operation, 1U);
            if (operation.opcode != core::PcodeOpcode::load || !operation.output || !operation.memory_space ||
                operation.memory_space->name() != "ram" || operation.inputs.size() != 1U + selector_count ||
                operation.inputs[selector_count].space.name() != "register" ||
                operation.inputs[selector_count].offset != 0x20U ||
                operation.inputs[selector_count].size != sizeof(std::uint64_t) ||
                operation.output->size != sizeof(std::uint64_t) || index + 2U >= instruction.pcode.operations.size() ||
                !stack_adjustment_matches(instruction, index + 1U, core::PcodeOpcode::int_add))
                continue;
            const auto& restore = instruction.pcode.operations[index + 2U];
            if (restore.opcode == core::PcodeOpcode::copy && restore.output &&
                restore.output->space.name() == "register" && restore.output->offset != 0x20U &&
                restore.output->size == sizeof(std::uint64_t) && restore.inputs.size() == 1U &&
                storage_matches(restore.inputs.front(), *operation.output))
                return std::tuple{index, *operation.output, *restore.output};
        }
        return std::nullopt;
    };
    /// Detects exact direct RSP-based RAM traffic that must be paired or recognized as a CALL return slot.
    /// @param instruction Instruction whose p-code is being scanned.
    /// @param opcode LOAD or STORE operation to locate.
    /// @return True when the instruction accesses RAM through full-width RSP.
    const auto has_direct_stack_access = [&](const core::Instruction& instruction, core::PcodeOpcode opcode) {
        return std::ranges::any_of(instruction.pcode.operations, [&](const core::PcodeOp& operation) {
            const auto expected_input_count = opcode == core::PcodeOpcode::load ? 1U : 2U;
            const auto selector_count = memory_space_selector_count(operation, expected_input_count);
            return operation.opcode == opcode && operation.memory_space && operation.memory_space->name() == "ram" &&
                   operation.inputs.size() == expected_input_count + selector_count &&
                   operation.inputs[selector_count].space.name() == "register" &&
                   operation.inputs[selector_count].offset == 0x20U &&
                   operation.inputs[selector_count].size == sizeof(std::uint64_t);
        });
    };
    /// Recognizes a CALL-generated RSP store containing that instruction's exact fallthrough address.
    /// @param instruction Candidate instruction carrying a direct CALL.
    /// @return True only for the ABI return-address push, not local data.
    const auto is_exact_call_return_store = [&](const core::Instruction& instruction) {
        if (instruction.key.address.offset > std::numeric_limits<std::uint64_t>::max() - instruction.length ||
            !std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                return operation.opcode == core::PcodeOpcode::call;
            }))
            return false;
        const auto fallthrough = instruction.key.address.offset + instruction.length;
        return std::ranges::any_of(instruction.pcode.operations, [&](const core::PcodeOp& operation) {
            const auto selector_count = memory_space_selector_count(operation, 2U);
            return operation.opcode == core::PcodeOpcode::store && operation.memory_space &&
                   operation.memory_space->name() == "ram" && operation.inputs.size() == 2U + selector_count &&
                   operation.inputs[selector_count].space.name() == "register" &&
                   operation.inputs[selector_count].offset == 0x20U &&
                   operation.inputs[selector_count].size == sizeof(std::uint64_t) &&
                   operation.inputs[selector_count + 1U].space.name() == "const" &&
                   operation.inputs[selector_count + 1U].offset == fallthrough;
        });
    };

    if (pointer_width == 64U) {
        for (const auto* instruction : ordered_instructions) {
            const auto store_candidate = stack_store_value(*instruction);
            const auto load_candidate = stack_load(*instruction);
            if (store_candidate) {
                pending_register_saves.emplace_back(PendingRegisterSave{
                    .register_storage = std::get<2>(*store_candidate),
                    .push_address = instruction->key.address.offset,
                    .store_operation_index = std::get<0>(*store_candidate),
                    .saved_value = core::StorageLocation{"snapshot_stack", next_saved_value_offset,
                                                         static_cast<std::uint32_t>(sizeof(std::uint64_t))},
                });
                next_saved_value_offset += sizeof(std::uint64_t);
                continue;
            }
            if (has_direct_stack_access(*instruction, core::PcodeOpcode::store)) {
                if (!is_exact_call_return_store(*instruction))
                    pending_register_saves.emplace_back(std::nullopt);
                continue;
            }
            const auto& load = load_candidate;
            if (!load) {
                if (has_direct_stack_access(*instruction, core::PcodeOpcode::load) &&
                    instruction->flow.kind != core::FlowKind::return_op)
                    pending_register_saves.clear();
                continue;
            }
            if (pending_register_saves.empty())
                continue;
            auto pending_save = std::move(pending_register_saves.back());
            pending_register_saves.pop_back();
            if (!pending_save || !storage_matches(pending_save->register_storage, std::get<2>(*load))) {
                // A mismatched stack operation makes nesting ambiguous; do not pair any outer save through it.
                pending_register_saves.clear();
                continue;
            }
            normalized_push_stores.emplace(std::pair{pending_save->push_address, pending_save->store_operation_index},
                                           pending_save->saved_value);
            normalized_pop_loads.emplace(std::pair{instruction->key.address.offset, std::get<0>(*load)},
                                         pending_save->saved_value);
        }
    }

    std::vector<core::Instruction> normalized;
    normalized.reserve(source_instructions.size());
    const auto address_size = static_cast<std::uint32_t>(pointer_width / 8U);
    for (const auto& source_instruction : source_instructions) {
        auto instruction = source_instruction;
        std::vector<core::PcodeOp> operations;
        operations.reserve(source_instruction.pcode.operations.size());
        for (std::size_t operation_index = 0U; operation_index < source_instruction.pcode.operations.size();
             ++operation_index) {
            auto operation = source_instruction.pcode.operations[operation_index];
            const auto operation_identity = std::pair{source_instruction.key.address.offset, operation_index};
            if (const auto saved_value = normalized_push_stores.find(operation_identity);
                saved_value != normalized_push_stores.end()) {
                // A matched PUSH save is local frame plumbing, so retain its value in an isolated proof space instead
                // of classifying the stack write as a caller-visible object effect.
                operation.opcode = core::PcodeOpcode::copy;
                operation.output = saved_value->second;
                operation.inputs = {operation.inputs.back()};
                operation.memory_space.reset();
            } else if (const auto saved_value = normalized_pop_loads.find(operation_identity);
                       saved_value != normalized_pop_loads.end()) {
                // The matching POP restores precisely the value saved at PUSH, preserving origin flow while avoiding
                // an unrooted RSP read from entering the snapshot's process-memory boundary.
                operation.opcode = core::PcodeOpcode::copy;
                operation.inputs = {saved_value->second};
                operation.memory_space.reset();
            }
            const bool memory_operation =
                operation.opcode == core::PcodeOpcode::load || operation.opcode == core::PcodeOpcode::store;
            const auto normalized_input_count = operation.opcode == core::PcodeOpcode::load ? 1U : 2U;
            if (memory_operation && operation.inputs.size() > normalized_input_count && operation.memory_space &&
                operation.inputs.front().space.name() == "const") {
                // Raw SLEIGH p-code has one extra constant selector; already-normalized proof fixtures do not.
                operation.inputs.erase(operation.inputs.begin());
            }

            if (instruction.flow.kind == core::FlowKind::return_op && pointer_width == 64U &&
                operation.opcode == core::PcodeOpcode::load && operation.memory_space &&
                operation.memory_space->name() == "ram" && operation.inputs.size() == 1U &&
                operation.inputs.front().space.name() == "register" && operation.inputs.front().offset == 0x20U &&
                operation.inputs.front().size == address_size) {
                // Windows x64 RET reads only the caller's return address from RSP; it is ABI control state, not a
                // target-owned memory effect that an isolated function snapshot should capture or compare.
                continue;
            }

            if (instruction.flow.kind == core::FlowKind::call && pointer_width == 64U &&
                operation.opcode == core::PcodeOpcode::store && operation.memory_space &&
                operation.memory_space->name() == "ram" && operation.inputs.size() == 2U &&
                operation.inputs.front().space.name() == "register" && operation.inputs.front().offset == 0x20U &&
                operation.inputs.front().size == address_size && operation.inputs.back().space.name() == "const" &&
                instruction.key.address.offset <= std::numeric_limits<std::uint64_t>::max() - instruction.length &&
                operation.inputs.back().offset == instruction.key.address.offset + instruction.length) {
                // Windows x64 CALL writes its fallthrough address to the new RSP before transferring control.
                // This stack word pairs with the RET load above and belongs to the TTD call boundary, not the
                // function's observable memory contract; matching both RSP and fallthrough avoids suppressing an
                // unrelated stack write that happens to share a CALL instruction's p-code stream.
                continue;
            }

            if (operation.opcode == core::PcodeOpcode::copy && operation.inputs.size() == 1U && operation.output) {
                const auto& input = operation.inputs.front();
                const bool reads_direct_ram = input.space.name() == "ram" && operation.output->space.name() != "ram";
                const bool writes_direct_ram = operation.output->space.name() == "ram" && input.space.name() != "ram";
                if (reads_direct_ram) {
                    // Sleigh represents an absolute global read as a COPY from a RAM varnode instead of LOAD.
                    operation.opcode = core::PcodeOpcode::load;
                    operation.inputs = {core::StorageLocation{"const", input.offset, address_size}};
                    operation.memory_space = core::AddressSpaceId{"ram"};
                } else if (writes_direct_ram) {
                    // The matching absolute global write is a RAM output varnode and must enter the memory proof.
                    operation.opcode = core::PcodeOpcode::store;
                    operation.inputs = {core::StorageLocation{"const", operation.output->offset, address_size}, input};
                    operation.output.reset();
                    operation.memory_space = core::AddressSpaceId{"ram"};
                }
            }
            operations.push_back(std::move(operation));
        }
        instruction.pcode.operations = std::move(operations);
        normalized.push_back(std::move(instruction));
    }
    return normalized;
}

/// Fills only absent direct-callee locations when the containing target proves the Windows x64 default ABI.
/// @param target Parent target that establishes the same-image Windows x64 execution contract.
/// @param callee Direct-call metadata whose missing convention or positional register locations may be recovered.
/// @post Missing fields are filled only for recognized scalar register positions; explicit analyzer locations remain
/// authoritative and are never rewritten.
inline void infer_default_windows_x64_callee_storage(const core::contracts::TraceTestSnapshotTarget& target,
                                                     core::contracts::TraceTestSnapshotCallTarget& callee) {
    if (target.pointer_width != 64U || target.byte_order != core::SnapshotByteOrder::little_endian ||
        target.architecture.find("x86:LE:64") == std::string::npos)
        return;

    auto& signature = callee.signature;
    const auto& convention = signature.calling_convention.name;
    const bool convention_missing = convention.empty() || convention == "unknown";
    const bool windows_x64_convention =
        convention_missing || convention == "__fastcall" || convention == "windows-x64" || convention == "win64";
    if (!windows_x64_convention)
        return;
    if (convention_missing)
        signature.calling_convention = core::CallingConvention{"windows-x64", {}};

    static constexpr std::array<std::uint64_t, 4> integer_register_offsets{8U, 16U, 128U, 136U};
    static constexpr std::array<std::uint64_t, 4> floating_register_offsets{0x1200U, 0x1210U, 0x1220U, 0x1230U};
    for (std::size_t ordinal = 0U; ordinal < signature.parameters.size() && ordinal < callee.parameter_types.size() &&
                                   ordinal < integer_register_offsets.size();
         ++ordinal) {
        auto& parameter = signature.parameters[ordinal];
        const auto& type = callee.parameter_types[ordinal];
        const bool scalar =
            type.kind == core::DataTypeKind::boolean || type.kind == core::DataTypeKind::signed_integer ||
            type.kind == core::DataTypeKind::unsigned_integer || type.kind == core::DataTypeKind::enumeration ||
            (type.kind == core::DataTypeKind::unknown && type.size > 0U && type.size <= sizeof(std::uint64_t));
        const bool floating_scalar = type.kind == core::DataTypeKind::floating_point &&
                                     (type.size == sizeof(float) || type.size == sizeof(double));
        const bool scalar_pointer =
            type.kind == core::DataTypeKind::pointer && type.size == sizeof(std::uint64_t) &&
            type.pointee_kind != core::DataTypeKind::void_type && type.pointee_kind != core::DataTypeKind::unknown &&
            type.pointee_kind != core::DataTypeKind::function_definition && type.pointee_size > 0U &&
            type.pointee_size <= 64U * 1024U && !type.pointee_fingerprint.empty();
        const auto register_size = scalar_pointer ? static_cast<std::uint32_t>(sizeof(std::uint64_t)) : type.size;
        if (!parameter.storage.empty() || parameter.indirect || parameter.type.empty() ||
            (!scalar && !floating_scalar && !scalar_pointer) || register_size == 0U || register_size > 8U)
            continue;

        // Windows x64 assigns the argument-register class by parameter ordinal, including mixed float/integer lists.
        const auto register_offset =
            floating_scalar ? floating_register_offsets[ordinal] : integer_register_offsets[ordinal];
        parameter.storage.emplace_back("register", register_offset, register_size);
    }

    if (!signature.return_storage.empty() || signature.return_type.empty())
        return;
    const auto& return_type = callee.return_type;
    const bool integer_return =
        return_type.kind == core::DataTypeKind::boolean || return_type.kind == core::DataTypeKind::signed_integer ||
        return_type.kind == core::DataTypeKind::unsigned_integer || return_type.kind == core::DataTypeKind::enumeration;
    const bool floating_return = return_type.kind == core::DataTypeKind::floating_point &&
                                 (return_type.size == sizeof(float) || return_type.size == sizeof(double));
    const bool pointer_return =
        return_type.kind == core::DataTypeKind::pointer && return_type.size == sizeof(std::uint64_t) &&
        return_type.pointee_kind != core::DataTypeKind::void_type &&
        return_type.pointee_kind != core::DataTypeKind::unknown &&
        return_type.pointee_kind != core::DataTypeKind::function_definition && return_type.pointee_size > 0U &&
        return_type.pointee_size <= 64U * 1024U && !return_type.pointee_fingerprint.empty();
    const auto return_size = pointer_return ? static_cast<std::uint32_t>(sizeof(std::uint64_t)) : return_type.size;
    if ((!integer_return && !floating_return && !pointer_return) || return_size == 0U || return_size > 8U)
        return;
    // The verified default convention returns floating values in XMM0 and integer/pointer values in RAX.
    signature.return_storage.emplace_back("register", floating_return ? 0x1200U : 0U, return_size);
}

/// Builds the supported scalar call-site ABI from analyzed callee metadata rather than guessed register widths.
/// @param target Parent target establishing the Windows x64 module and byte-order contract.
/// @param callee Direct callee whose recovered prototype and type metadata define mock register values.
/// @return Validated mock-call ABI plan, or an unsupported_abi diagnostic for missing or unrepresentable metadata.
[[nodiscard]] inline std::expected<ScalarAbiPlan, core::SnapshotDiagnostic>
validate_scalar_callee_abi(const core::contracts::TraceTestSnapshotTarget& target,
                           const core::contracts::TraceTestSnapshotCallTarget& callee) {
    const auto unsupported = [](std::string message) {
        return std::unexpected(diagnostic(core::SnapshotDiagnosticCode::unsupported_abi, std::move(message),
                                          "Use a same-image direct callee with at most four Windows x64 integer, "
                                          "floating-point, or resolved pointer register values and a supported "
                                          "scalar or normalized pointer return."));
    };
    auto normalized_callee = callee;
    infer_default_windows_x64_callee_storage(target, normalized_callee);
    const auto& signature = normalized_callee.signature;
    if (target.pointer_width != 64U || target.byte_order != core::SnapshotByteOrder::little_endian ||
        target.architecture.find("x86:LE:64") == std::string::npos)
        return unsupported("Direct call mocks currently require the little-endian Windows x64 ABI.");
    if (signature.variadic || signature.this_call || signature.no_return ||
        callee.parameter_types.size() != signature.parameters.size() || signature.parameters.size() > 4U)
        return unsupported(
            "The direct callee requires unresolved, variadic, implicit-this, or stack-passed arguments.");
    if (signature.calling_convention.name != "__fastcall" && signature.calling_convention.name != "windows-x64" &&
        signature.calling_convention.name != "win64")
        return unsupported("The direct callee calling convention is not the verified Windows x64 register convention.");

    static constexpr std::array<std::uint64_t, 4> register_offsets{8U, 16U, 128U, 136U};
    static constexpr std::array<std::uint64_t, 4> floating_register_offsets{0x1200U, 0x1210U, 0x1220U, 0x1230U};
    ScalarAbiPlan plan;
    plan.inferred_parameter_storage_count = static_cast<std::uint32_t>(std::ranges::count_if(
        callee.signature.parameters, [](const auto& parameter) { return parameter.storage.empty(); }));
    plan.inferred_parameter_storage_count = std::min<std::uint32_t>(
        plan.inferred_parameter_storage_count, static_cast<std::uint32_t>(signature.parameters.size()));
    plan.inferred_return_storage = callee.signature.return_storage.empty() && !signature.return_storage.empty();
    for (std::size_t ordinal = 0U; ordinal < signature.parameters.size(); ++ordinal) {
        const auto& parameter = signature.parameters[ordinal];
        const auto& type = callee.parameter_types[ordinal];
        // Unknown types with a bounded width preserve register bits but never establish pointer or object identity.
        const bool scalar =
            type.kind == core::DataTypeKind::boolean || type.kind == core::DataTypeKind::signed_integer ||
            type.kind == core::DataTypeKind::unsigned_integer || type.kind == core::DataTypeKind::enumeration ||
            (type.kind == core::DataTypeKind::unknown && type.size > 0U && type.size <= sizeof(std::uint64_t));
        const bool floating_scalar = type.kind == core::DataTypeKind::floating_point &&
                                     (type.size == sizeof(float) || type.size == sizeof(double));
        const bool scalar_pointer =
            type.kind == core::DataTypeKind::pointer && type.size == sizeof(std::uint64_t) &&
            type.pointee_kind != core::DataTypeKind::void_type && type.pointee_kind != core::DataTypeKind::unknown &&
            type.pointee_kind != core::DataTypeKind::function_definition && type.pointee_size > 0U &&
            type.pointee_size <= 64U * 1024U && !type.pointee_fingerprint.empty();
        const auto register_size = scalar_pointer ? static_cast<std::uint32_t>(sizeof(std::uint64_t)) : type.size;
        const auto expected_register_offset =
            floating_scalar ? floating_register_offsets[ordinal] : register_offsets[ordinal];
        if (parameter.type.empty() || parameter.indirect || (!scalar && !floating_scalar && !scalar_pointer) ||
            register_size == 0U || register_size > 8U || parameter.storage.size() != 1U ||
            parameter.storage.front().space.name() != "register" ||
            parameter.storage.front().offset != expected_register_offset ||
            parameter.storage.front().size != register_size)
            return unsupported("A direct callee argument is not a positional integer/XMM scalar or a resolved "
                               "pointer register value.");
        plan.parameter_fingerprints.push_back(parameter.type.value());
        plan.parameter_sizes.push_back(register_size);
        plan.parameter_floating_point.push_back(floating_scalar);
        plan.pointer_pointee_sizes.push_back(scalar_pointer ? type.pointee_size : 0U);
        plan.pointer_pointee_fingerprints.push_back(scalar_pointer ? type.pointee_fingerprint : std::string{});
        plan.pointer_pointee_alignments.push_back(scalar_pointer && type.pointee_alignment != 0U &&
                                                          std::has_single_bit(type.pointee_alignment)
                                                      ? type.pointee_alignment
                                                      : 1U);
    }
    if (callee.return_type.kind == core::DataTypeKind::void_type) {
        if (callee.return_type.size != 0U || !signature.return_storage.empty())
            return unsupported("The direct callee void descriptor conflicts with analyzed return storage.");
        plan.returns_void = true;
        return plan;
    }
    const bool integer_return = callee.return_type.kind == core::DataTypeKind::boolean ||
                                callee.return_type.kind == core::DataTypeKind::signed_integer ||
                                callee.return_type.kind == core::DataTypeKind::unsigned_integer ||
                                callee.return_type.kind == core::DataTypeKind::enumeration;
    const bool floating_return =
        callee.return_type.kind == core::DataTypeKind::floating_point &&
        (callee.return_type.size == sizeof(float) || callee.return_type.size == sizeof(double));
    const bool pointer_return = callee.return_type.kind == core::DataTypeKind::pointer &&
                                callee.return_type.size == sizeof(std::uint64_t) &&
                                callee.return_type.pointee_kind != core::DataTypeKind::void_type &&
                                callee.return_type.pointee_kind != core::DataTypeKind::unknown &&
                                callee.return_type.pointee_kind != core::DataTypeKind::function_definition &&
                                callee.return_type.pointee_size > 0U && callee.return_type.pointee_size <= 64U * 1024U;
    const auto return_size =
        pointer_return ? static_cast<std::uint32_t>(sizeof(std::uint64_t)) : callee.return_type.size;
    const auto return_register_offset = floating_return ? 0x1200U : 0U;
    if (signature.return_type.empty() || (!integer_return && !floating_return && !pointer_return) ||
        return_size == 0U || return_size > 8U || signature.return_storage.size() != 1U ||
        signature.return_storage.front().space.name() != "register" ||
        signature.return_storage.front().offset != return_register_offset ||
        signature.return_storage.front().size != return_size)
        return unsupported("The direct callee return is neither a supported integer/XMM scalar nor a normalized "
                           "object pointer in the Windows x64 return register.");
    plan.return_fingerprint = signature.return_type.value();
    plan.return_size = return_size;
    plan.returns_pointer = pointer_return;
    plan.returns_float = floating_return;
    plan.return_pointee_size = pointer_return ? callee.return_type.pointee_size : 0U;
    return plan;
}

/// Builds the supported ABI plan after canonicalizing native p-code memory encodings.
/// @param source_target Analyzed function, ABI descriptors, and its ordered native instruction/p-code body.
/// @param module_size Loaded image size used to bound every module-global access.
/// @return Supported scalar ABI and memory proof plan, or a diagnostic that identifies unsupported behavior.
/// @post Does not mutate the caller's target; only the returned plan contains normalized p-code and inferred ABI
/// locations.
[[nodiscard]] inline std::expected<ScalarAbiPlan, core::SnapshotDiagnostic>
validate_scalar_abi(const core::contracts::TraceTestSnapshotTarget& source_target, std::uint64_t module_size) {
    auto target = source_target;
    // Pointer-provenance analysis reads callee argument storage too, so use the same bounded default inference there.
    for (auto& callee : target.call_targets)
        infer_default_windows_x64_callee_storage(target, callee);
    target.instructions =
        normalize_snapshot_proof_instructions(source_target.instructions, source_target.pointer_width);
    const auto unsupported = [](std::string message) {
        return std::unexpected(diagnostic(core::SnapshotDiagnosticCode::unsupported_abi, std::move(message),
                                          "Use a returning Windows x64 function with at most four integer, "
                                          "floating-point or resolved pointer register values; pointer bodies must be "
                                          "straight-line and argument-rooted."));
    };
    if (!target.function.signature)
        return unsupported("The target function has no analyzed prototype.");
    auto& signature = *target.function.signature;
    if (target.pointer_width != 64U || target.byte_order != core::SnapshotByteOrder::little_endian ||
        target.architecture.find("x86:LE:64") == std::string::npos)
        return unsupported("Only little-endian Windows x64 targets are supported by this extractor.");
    if (signature.variadic || signature.this_call || signature.no_return || target.function.no_return)
        return unsupported("Variadic, implicit-this, and non-returning prototypes are outside the supported ABI.");
    const bool unresolved_default_windows_x64_convention =
        signature.calling_convention.name.empty() || signature.calling_convention.name == "unknown";
    if (!unresolved_default_windows_x64_convention && signature.calling_convention.name != "__fastcall" &&
        signature.calling_convention.name != "windows-x64" && signature.calling_convention.name != "win64")
        return unsupported("The function calling convention is not the verified Windows x64 register convention.");
    if (signature.parameters.size() > 4U || target.parameter_types.size() != signature.parameters.size())
        return unsupported("The prototype requires stack arguments or has unresolved parameter types.");

    static constexpr std::array<std::uint64_t, 4> argument_register_offsets{8U, 16U, 128U, 136U};
    static constexpr std::array<std::uint64_t, 4> floating_register_offsets{0x1200U, 0x1210U, 0x1220U, 0x1230U};
    const bool default_windows_x64_convention =
        unresolved_default_windows_x64_convention || signature.calling_convention.name == "__fastcall" ||
        signature.calling_convention.name == "windows-x64" || signature.calling_convention.name == "win64";
    ScalarAbiPlan plan;
    for (std::size_t ordinal = 0; ordinal < signature.parameters.size(); ++ordinal) {
        auto& parameter = signature.parameters[ordinal];
        const auto& type = target.parameter_types[ordinal];
        // Undefined types are accepted only as bounded positional bits; the later pointer proof remains fail closed.
        const bool scalar =
            type.kind == core::DataTypeKind::boolean || type.kind == core::DataTypeKind::signed_integer ||
            type.kind == core::DataTypeKind::unsigned_integer || type.kind == core::DataTypeKind::enumeration ||
            (type.kind == core::DataTypeKind::unknown && type.size > 0U && type.size <= sizeof(std::uint64_t));
        const bool floating_scalar = type.kind == core::DataTypeKind::floating_point &&
                                     (type.size == sizeof(float) || type.size == sizeof(double));
        const bool scalar_pointer =
            type.kind == core::DataTypeKind::pointer && type.size == sizeof(std::uint64_t) &&
            type.pointee_kind != core::DataTypeKind::void_type && type.pointee_kind != core::DataTypeKind::unknown &&
            type.pointee_kind != core::DataTypeKind::function_definition && type.pointee_size > 0U &&
            type.pointee_size <= 64U * 1024U && !type.pointee_fingerprint.empty();
        const bool opaque_address_candidate =
            type.kind == core::DataTypeKind::unknown && type.size == sizeof(std::uint64_t);
        const auto register_size = scalar_pointer ? static_cast<std::uint32_t>(sizeof(std::uint64_t)) : type.size;
        const auto expected_register_offset =
            floating_scalar ? floating_register_offsets[ordinal] : argument_register_offsets[ordinal];
        // Decompiler-recovered C declarations carry type and width but no explicit storage. A recognized x64
        // convention supplies the missing positional register fact; any present analyzer storage remains binding.
        if (parameter.storage.empty() && default_windows_x64_convention &&
            (!parameter.indirect || opaque_address_candidate) && (scalar || floating_scalar || scalar_pointer) &&
            register_size > 0U && register_size <= 8U) {
            parameter.storage.emplace_back("register", expected_register_offset, register_size);
            ++plan.inferred_parameter_storage_count;
        }
        if (parameter.type.empty() || (!scalar && !floating_scalar && !scalar_pointer) || register_size == 0U ||
            register_size > 8U || (parameter.indirect && !opaque_address_candidate) || parameter.storage.size() != 1U ||
            parameter.storage.front().space.name() != "register" ||
            parameter.storage.front().offset != expected_register_offset ||
            parameter.storage.front().size != register_size) {
            auto rejected_parameter = diagnostic(
                core::SnapshotDiagnosticCode::unsupported_abi,
                "A parameter is not a positional Windows x64 scalar or pointer to a resolved object type.",
                "Use positional scalar values or resolved pointers; an unresolved eight-byte indirect parameter must "
                "be proven as a fixed-offset memory root by its p-code body.");
            rejected_parameter.parameter_ordinal = static_cast<std::uint32_t>(ordinal);
            rejected_parameter.parameter_type_kind = type.kind;
            rejected_parameter.parameter_width = type.size;
            return std::unexpected(std::move(rejected_parameter));
        }
        // Unknown one-to-eight-byte values preserve ABI bits until p-code proves that an eight-byte value is a memory
        // base; merely having pointer-sized storage never creates an object root.
        plan.parameter_fingerprints.push_back(parameter.type.value());
        plan.parameter_sizes.push_back(register_size);
        plan.parameter_floating_point.push_back(floating_scalar);
        plan.pointer_pointee_sizes.push_back(scalar_pointer ? type.pointee_size : 0U);
        plan.pointer_pointee_fingerprints.push_back(scalar_pointer ? type.pointee_fingerprint : std::string{});
        plan.pointer_pointee_alignments.push_back(scalar_pointer && type.pointee_alignment != 0U &&
                                                          std::has_single_bit(type.pointee_alignment)
                                                      ? type.pointee_alignment
                                                      : 1U);
    }
    plan.input_memory_ranges.resize(signature.parameters.size());
    plan.output_memory_ranges.resize(signature.parameters.size());
    plan.pointer_object_sizes.resize(signature.parameters.size());
    plan.opaque_pointer_root_arguments.assign(signature.parameters.size(), false);
    plan.nested_pointer_objects.resize(signature.parameters.size());
    plan.pointer_edges_by_argument.resize(signature.parameters.size());
    for (std::size_t ordinal = 0U; ordinal < plan.pointer_pointee_sizes.size(); ++ordinal)
        plan.pointer_object_sizes[ordinal] = plan.pointer_pointee_sizes[ordinal];

    if (target.return_type.kind == core::DataTypeKind::void_type) {
        if (target.return_type.size != 0U || !signature.return_storage.empty())
            return unsupported("The void return descriptor conflicts with analyzed return storage.");
        plan.returns_void = true;
    } else {
        const bool unresolved_scalar_return = target.return_type.kind == core::DataTypeKind::unknown &&
                                              target.return_type.size > 0U &&
                                              target.return_type.size <= sizeof(std::uint64_t);
        const bool integer_return = unresolved_scalar_return ||
                                    target.return_type.kind == core::DataTypeKind::boolean ||
                                    target.return_type.kind == core::DataTypeKind::signed_integer ||
                                    target.return_type.kind == core::DataTypeKind::unsigned_integer ||
                                    target.return_type.kind == core::DataTypeKind::enumeration;
        const bool floating_return =
            target.return_type.kind == core::DataTypeKind::floating_point &&
            (target.return_type.size == sizeof(float) || target.return_type.size == sizeof(double));
        const bool pointer_return = target.return_type.kind == core::DataTypeKind::pointer &&
                                    target.return_type.size == sizeof(std::uint64_t) &&
                                    target.return_type.pointee_kind != core::DataTypeKind::void_type &&
                                    target.return_type.pointee_kind != core::DataTypeKind::unknown &&
                                    target.return_type.pointee_kind != core::DataTypeKind::function_definition &&
                                    target.return_type.pointee_size > 0U &&
                                    target.return_type.pointee_size <= 64U * 1024U;
        const auto return_size =
            pointer_return ? static_cast<std::uint32_t>(sizeof(std::uint64_t)) : target.return_type.size;
        const auto return_register_offset = floating_return ? 0x1200U : 0U;
        // A recovered scalar prototype has no return-storage annotation either; on Windows x64, the verified
        // return register is RAX for integer/pointer values and XMM0 for binary32/binary64 values.
        if (signature.return_storage.empty() && default_windows_x64_convention &&
            (integer_return || floating_return || pointer_return) && return_size > 0U && return_size <= 8U) {
            signature.return_storage.emplace_back("register", return_register_offset, return_size);
            plan.inferred_return_storage = true;
        }
        if (signature.return_type.empty() || (!integer_return && !floating_return && !pointer_return) ||
            return_size == 0U || return_size > 8U || signature.return_storage.size() != 1U ||
            signature.return_storage.front().space.name() != "register" ||
            signature.return_storage.front().offset != return_register_offset ||
            signature.return_storage.front().size != return_size)
            return unsupported("The return value is not a supported Windows x64 integer/XMM scalar or normalized "
                               "object pointer in the verified return register.");
        plan.return_fingerprint = signature.return_type.value();
        plan.return_size = return_size;
        plan.returns_pointer = pointer_return;
        plan.returns_float = floating_return;
        plan.return_pointee_size = pointer_return ? target.return_type.pointee_size : 0U;
    }

    bool has_return = false;
    bool has_memory_access = false;
    if (target.instructions.empty())
        return unsupported("The target has no decoded instruction and p-code evidence.");
    if (target.function.key.entry.offset < target.identity.relative_entry)
        return unsupported("The target entry cannot be normalized to the analyzed image base.");
    const auto preferred_image_base = target.function.key.entry.offset - target.identity.relative_entry;
    for (const auto& instruction : target.instructions) {
        const bool unnormalized_direct_ram_copy =
            std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                return operation.opcode == core::PcodeOpcode::copy &&
                       ((operation.output && operation.output->space.name() == "ram") ||
                        std::ranges::any_of(operation.inputs, [](const core::StorageLocation& input) {
                            return input.space.name() == "ram";
                        }));
            });
        if (unnormalized_direct_ram_copy)
            return unsupported("A direct RAM p-code copy could not be normalized into a bounded memory access.");
        if (instruction.pcode.operations.empty() ||
            std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                return operation.opcode != core::PcodeOpcode::load && operation.opcode != core::PcodeOpcode::store &&
                       !is_supported_scalar_opcode(operation.opcode);
            }))
            return unsupported("The decoded body contains missing p-code, an indirect call, or an unsupported "
                               "operation.");
        has_memory_access |= std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
            return operation.opcode == core::PcodeOpcode::load || operation.opcode == core::PcodeOpcode::store;
        });
        const auto call_operation_count =
            std::ranges::count_if(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                return operation.opcode == core::PcodeOpcode::call;
            });
        if (instruction.flow.kind == core::FlowKind::call) {
            if (!instruction.flow.target || call_operation_count != 1U ||
                std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                    return operation.opcode == core::PcodeOpcode::call_ind ||
                           operation.opcode == core::PcodeOpcode::call_other;
                }))
                return unsupported("Only one decoded direct CALL with an analyzed same-image callee is supported.");
            if (instruction.flow.target->offset < preferred_image_base)
                return unsupported("A direct callee target cannot be normalized to the analyzed image base.");
            const auto callee_rva = instruction.flow.target->offset - preferred_image_base;
            const auto callee = std::ranges::find_if(target.call_targets, [&](const auto& candidate) {
                return candidate.identity.relative_entry == callee_rva &&
                       module_identity(candidate.identity.module) == module_identity(target.identity.module);
            });
            if (callee == target.call_targets.end())
                return unsupported("A direct callee has no analyzed same-image prototype for typed mock replay.");
            if (auto callee_abi = validate_scalar_callee_abi(target, *callee); !callee_abi)
                return unsupported("A direct callee is outside the supported scalar mock ABI: " +
                                   callee_abi.error().message);
            if (instruction.length == 0U || instruction.key.address.offset < preferred_image_base)
                return unsupported("A direct callsite has no bounded instruction length or image-relative address.");
            const auto call_site_rva = instruction.key.address.offset - preferred_image_base;
            if (call_site_rva > module_size || instruction.length > module_size - call_site_rva)
                return unsupported("A direct callsite extends beyond the analyzed image boundary.");
            // Direct self-recursion executes in the replacement itself; only other function references become mocks.
            if (callee->identity != target.identity)
                plan.mock_calls.push_back(SnapshotMockCallPlan{
                    .call_site_rva = call_site_rva,
                    .return_rva = call_site_rva + instruction.length,
                    .callee = callee->identity,
                });
        } else if (instruction.flow.kind == core::FlowKind::conditional_call ||
                   instruction.flow.kind == core::FlowKind::indirect_call ||
                   instruction.flow.kind == core::FlowKind::indirect_branch || call_operation_count != 0U) {
            return unsupported("Conditional, indirect, or inconsistently decoded calls cannot be mocked safely.");
        }
        has_return |= std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
            return operation.opcode == core::PcodeOpcode::return_op;
        });
    }
    if (!has_return)
        return unsupported("The decoded body has no normal p-code return boundary.");
    if (has_memory_access) {
        if (const auto memory_plan = analyze_pointer_memory_accesses(target, plan, module_size); !memory_plan)
            return std::unexpected(memory_plan.error());
    }
    // Indirect markers cannot seed roots on their own; defer acceptance until the memory proof has classified each
    // unknown eight-byte positional value from the target body's actual fixed-offset address flow.
    for (std::size_t ordinal = 0U; ordinal < signature.parameters.size(); ++ordinal) {
        if (!signature.parameters[ordinal].indirect || plan.opaque_pointer_root_arguments[ordinal])
            continue;
        auto rejected_parameter = diagnostic(
            core::SnapshotDiagnosticCode::unsupported_abi,
            "An unresolved indirectly passed parameter is not proven as an object root by fixed-offset memory p-code.",
            "Use a trace invocation whose body accesses the parameter through bounded constant field offsets, or "
            "assign a resolved pointer type.");
        rejected_parameter.parameter_ordinal = static_cast<std::uint32_t>(ordinal);
        rejected_parameter.parameter_type_kind = target.parameter_types[ordinal].kind;
        rejected_parameter.parameter_width = target.parameter_types[ordinal].size;
        return std::unexpected(std::move(rejected_parameter));
    }
    return plan;
}

/// Converts a root plus followed pointer-field offsets into the portable path used by the SDK arena.
/// @param root Stable argument or module-global identity that begins the path.
/// @param pointer_path Ordered pointer-field byte offsets followed to reach the terminal object.
/// @param terminal_offset Byte displacement within that terminal object.
/// @return Canonical field-offset and pointer-dereference steps without trace addresses.
} // namespace snapshot_detail
} // namespace recode::services::debugger::win_ttd::analysis
