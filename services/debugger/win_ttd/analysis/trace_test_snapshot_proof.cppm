// Module purpose: This partition proves supported Windows x64 p-code argument, memory-origin, and direct-call paths.
// It turns decoded instructions into bounded canonical routes and rejects data flows whose replay inputs cannot be
// distinguished safely from target-owned computations.
export module recode.service.debugger.win_ttd.analysis.trace_test_snapshot_extractor:proof;

import std;
import recode.core;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_abi;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_interpreter;
import :model;

export namespace recode::services::debugger::win_ttd::analysis {

namespace snapshot_detail {
// The ordered-path proof uses this decoder helper before its full definition below the ABI validator.
[[nodiscard]] inline std::optional<std::uint64_t>
imported_indirect_call_slot_rva(const core::Instruction& instruction, std::uint64_t preferred_image_base,
                                std::uint64_t module_size);

/// Identifies a p-code varnode by its address space, offset, and exact width for conservative pointer-origin flow.
using PcodeStorageKey = std::tuple<std::string, std::uint64_t, std::uint32_t>;

/// Checks whether one concrete P-code varnode overlaps a return-register alias carried by the local use scan.
/// @param storage P-code location read or written by the current operation.
/// @param alias Previously observed location carrying the indirect return value.
/// @return True when both locations name at least one shared byte in the same address space.
[[nodiscard]] inline bool pcode_storage_overlaps(const core::StorageLocation& storage, const PcodeStorageKey& alias) {
    const auto& [space, offset, size] = alias;
    if (storage.space.name() != space || storage.size == 0U || size == 0U ||
        storage.offset > std::numeric_limits<std::uint64_t>::max() - storage.size ||
        offset > std::numeric_limits<std::uint64_t>::max() - size)
        return false;
    return storage.offset < offset + size && offset < storage.offset + storage.size;
}

/// Infers only how the caller consumes an indirect return, leaving missing callee parameters explicitly unknown.
/// @param target Decoded body containing the indirect call and following Low-P-code uses.
/// @param call_site_address Absolute analyzed instruction address whose CALLIND has no known destination prototype.
/// @return Caller-observed scalar, pointer, floating, or ignored return shape; no value if the callsite is absent.
/// @post Pointer results are recognized only when the caller uses RAX as a memory address or stores its full value.
[[nodiscard]] inline std::optional<SnapshotIndirectCallResultPlan>
infer_indirect_call_result_use(const std::vector<core::Instruction>& target, std::uint64_t call_site_address) {
    std::vector<const core::Instruction*> ordered;
    ordered.reserve(target.size());
    for (const auto& instruction : target)
        ordered.push_back(std::addressof(instruction));
    std::ranges::sort(ordered, {},
                      [](const core::Instruction* instruction) { return instruction->key.address.offset; });
    const auto call = std::ranges::find_if(ordered, [&](const core::Instruction* instruction) {
        return instruction->key.address.offset == call_site_address;
    });
    if (call == ordered.end())
        return std::nullopt;

    std::set<PcodeStorageKey> integer_aliases{{"register", 0U, static_cast<std::uint32_t>(sizeof(std::uint64_t))}};
    std::set<PcodeStorageKey> floating_aliases{
        {"register", 0x1200U, static_cast<std::uint32_t>(sizeof(std::uint64_t))}};
    for (auto instruction = std::next(call); instruction != ordered.end(); ++instruction) {
        for (const auto& operation : (*instruction)->pcode.operations) {
            // Another call or a return ends the local value's lifetime; a later RAX value belongs to that boundary.
            if (operation.opcode == core::PcodeOpcode::call || operation.opcode == core::PcodeOpcode::call_ind ||
                operation.opcode == core::PcodeOpcode::call_other || operation.opcode == core::PcodeOpcode::return_op)
                return SnapshotIndirectCallResultPlan{};

            bool propagated_alias{};
            for (std::size_t input_index = 0U; input_index < operation.inputs.size(); ++input_index) {
                const auto& input = operation.inputs[input_index];
                const auto integer_alias = std::ranges::find_if(integer_aliases, [&](const PcodeStorageKey& alias) {
                    return pcode_storage_overlaps(input, alias);
                });
                const auto floating_alias = std::ranges::find_if(floating_aliases, [&](const PcodeStorageKey& alias) {
                    return pcode_storage_overlaps(input, alias);
                });
                if (integer_alias == integer_aliases.end() && floating_alias == floating_aliases.end())
                    continue;

                // Normalized P-code stores the effective address as LOAD/STORE input zero; using it as memory
                // location proves an object-pointer result rather than an integer merely sharing RAX's width.
                const bool is_memory_address = (operation.opcode == core::PcodeOpcode::load && input_index == 0U) ||
                                               (operation.opcode == core::PcodeOpcode::store && input_index == 0U);
                const bool is_stored_pointer = operation.opcode == core::PcodeOpcode::store && input_index == 1U &&
                                               input.size == sizeof(std::uint64_t);
                if (integer_alias != integer_aliases.end() && (is_memory_address || is_stored_pointer)) {
                    const auto pointee_size =
                        operation.opcode == core::PcodeOpcode::load && operation.output ? operation.output->size : 1U;
                    return SnapshotIndirectCallResultPlan{
                        .kind = SnapshotIndirectResultKind::object_pointer,
                        .type_fingerprint = "type.undefined8",
                        .size = static_cast<std::uint32_t>(sizeof(std::uint64_t)),
                        .pointee_size = std::max<std::uint32_t>(pointee_size, 1U),
                    };
                }

                // Preserve an eight-byte value through simple address arithmetic and full-width copies so a later
                // dereference remains recognizable; narrowing or arithmetic use is an observable scalar instead.
                const bool full_width_alias = input.size == sizeof(std::uint64_t);
                const bool propagates_integer_address =
                    integer_alias != integer_aliases.end() && full_width_alias && operation.output &&
                    operation.output->size == sizeof(std::uint64_t) &&
                    (operation.opcode == core::PcodeOpcode::copy || operation.opcode == core::PcodeOpcode::int_zext ||
                     operation.opcode == core::PcodeOpcode::int_sext || operation.opcode == core::PcodeOpcode::int_add);
                if (propagates_integer_address) {
                    integer_aliases.emplace(operation.output->space.name(), operation.output->offset,
                                            operation.output->size);
                    propagated_alias = true;
                    break;
                }
                if (floating_alias != floating_aliases.end()) {
                    if (input.size != sizeof(float) && input.size != sizeof(double))
                        return std::nullopt;
                    return SnapshotIndirectCallResultPlan{
                        .kind = SnapshotIndirectResultKind::floating_scalar,
                        .type_fingerprint = std::format("type.float{}", input.size),
                        .size = input.size,
                    };
                }
                if (input.size == 0U || input.size > sizeof(std::uint64_t))
                    return std::nullopt;
                return SnapshotIndirectCallResultPlan{
                    .kind = SnapshotIndirectResultKind::integer_scalar,
                    .type_fingerprint = std::format("type.undefined{}", input.size),
                    .size = input.size,
                };
            }

            if (!operation.output)
                continue;
            const auto output_is_alias = [&](const std::set<PcodeStorageKey>& aliases) {
                return std::ranges::any_of(aliases, [&](const PcodeStorageKey& alias) {
                    return pcode_storage_overlaps(*operation.output, alias);
                });
            };
            if (propagated_alias)
                continue;
            // An unrelated write to a return register kills the earlier value before it is consumed.
            if (output_is_alias(integer_aliases) || output_is_alias(floating_aliases))
                return SnapshotIndirectCallResultPlan{};
        }
    }
    // A discarded return needs no portable value, even if the native callee happened to leave bits in RAX/XMM0.
    return SnapshotIndirectCallResultPlan{};
}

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
    /// Dynamic mock-call ordinal when this pointer came from a pointer-valued call result.
    std::optional<std::uint32_t> mock_return_call_ordinal;
    /// Ordered p-code operation that most recently established this fact on the observed execution path.
    SnapshotPcodeExecutionIndex execution_index{};
};

/// Returns a stable name for one analyzed data-type category used in actionable proof diagnostics.
/// @param kind Canonical type category carried by a target or direct-callee prototype.
/// @return English category name independent of the enum's numeric representation.
[[nodiscard]] inline std::string snapshot_type_kind_name(core::DataTypeKind kind);

/// Validates one candidate's Windows x64 mock ABI before dynamic callsite provenance is assigned below.
/// @param target Parent target whose architecture establishes the mock ABI contract.
/// @param callee Same-image destination candidate resolved by analysis or TTD.
/// @return Positional mock ABI details or a diagnostic when the destination cannot be replayed safely.
[[nodiscard]] inline std::expected<ScalarAbiPlan, core::SnapshotDiagnostic>
validate_scalar_callee_abi(const core::contracts::TraceTestSnapshotTarget& target,
                           const core::contracts::TraceTestSnapshotCallTarget& callee);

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

/// Records p-code values that feed a memory address and the subset rooted in fixed-offset address flow.
struct SnapshotPcodeAddressFacts {
    /// Non-unique varnodes that reach a LOAD or STORE effective address, including propagated source values.
    std::set<PcodeStorageKey> address_values;
    /// Varnodes that reach an effective address using only constant pointer displacement.
    std::set<PcodeStorageKey> fixed_offset_address_values;
    /// Varnodes used as the base operand of variable-offset effective-address arithmetic.
    std::set<PcodeStorageKey> variable_offset_base_values;
    /// Unique-space address dependencies retained under their owning machine instruction to prevent slot collisions.
    std::map<std::uint64_t, std::set<PcodeStorageKey>> instruction_local_address_values;
    /// Unique-space fixed-offset candidates, likewise isolated by instruction address.
    std::map<std::uint64_t, std::set<PcodeStorageKey>> instruction_local_fixed_offset_address_values;
    /// Unique-space variable-base candidates, likewise isolated by instruction address.
    std::map<std::uint64_t, std::set<PcodeStorageKey>> instruction_local_variable_offset_base_values;
};

/// Checks address-flow membership while preserving Sleigh unique-temporary scope.
/// @param facts Address dependencies calculated for the target function body.
/// @param instruction_address Address of the machine instruction owning a unique varnode.
/// @param storage P-code value being classified as a memory address or pointer base.
/// @return True when the exact register/global value or instruction-local unique reaches a proven address.
[[nodiscard]] inline bool snapshot_pcode_address_contains(const SnapshotPcodeAddressFacts& facts,
                                                          std::uint64_t instruction_address,
                                                          const core::StorageLocation& storage) {
    const PcodeStorageKey key{storage.space.name(), storage.offset, storage.size};
    if (storage.space.name() != "unique")
        return facts.address_values.contains(key);
    const auto local = facts.instruction_local_address_values.find(instruction_address);
    return local != facts.instruction_local_address_values.end() && local->second.contains(key);
}

/// Finds memory-address dependencies without merging instruction-local Sleigh unique temporaries across the body.
/// @param instructions Complete normalized instruction body, including unexecuted conditional alternatives.
/// @return Address dependencies used to classify pointer edges and opaque pointer-sized roots.
[[nodiscard]] inline SnapshotPcodeAddressFacts
snapshot_pcode_address_facts(const std::vector<core::Instruction>& instructions) {
    SnapshotPcodeAddressFacts facts;
    bool global_address_flow_changed = true;
    while (global_address_flow_changed) {
        global_address_flow_changed = false;
        for (const auto& instruction : instructions) {
            std::set<PcodeStorageKey> local_address_values;
            std::set<PcodeStorageKey> local_fixed_offset_address_values;
            std::set<PcodeStorageKey> local_variable_offset_base_values;
            const auto add_fact = [&](std::set<PcodeStorageKey>& global, std::set<PcodeStorageKey>& local,
                                      const PcodeStorageKey& key) {
                // Sleigh unique varnodes are instruction-local temporaries; equal offsets in another instruction
                // describe unrelated values and must never share address provenance.
                if (std::get<0>(key) == "unique") {
                    const bool inserted = local.insert(key).second;
                    if (inserted) {
                        auto* instruction_facts = &facts.instruction_local_address_values;
                        if (std::addressof(global) == std::addressof(facts.fixed_offset_address_values))
                            instruction_facts = &facts.instruction_local_fixed_offset_address_values;
                        else if (std::addressof(global) == std::addressof(facts.variable_offset_base_values))
                            instruction_facts = &facts.instruction_local_variable_offset_base_values;
                        (*instruction_facts)[instruction.key.address.offset].insert(key);
                    }
                    return inserted;
                }
                const bool inserted = global.insert(key).second;
                global_address_flow_changed |= inserted;
                return inserted;
            };
            const auto has_fact = [](const std::set<PcodeStorageKey>& global,
                                     const std::set<PcodeStorageKey>& local, const PcodeStorageKey& key) {
                return global.contains(key) || local.contains(key);
            };
            for (const auto& operation : instruction.pcode.operations) {
                if ((operation.opcode == core::PcodeOpcode::load || operation.opcode == core::PcodeOpcode::store) &&
                    !operation.inputs.empty()) {
                    const auto& address = operation.inputs.front();
                    const PcodeStorageKey key{address.space.name(), address.offset, address.size};
                    static_cast<void>(add_fact(facts.address_values, local_address_values, key));
                    static_cast<void>(add_fact(facts.fixed_offset_address_values,
                                               local_fixed_offset_address_values, key));
                }
            }

            bool local_address_flow_changed = true;
            while (local_address_flow_changed) {
                local_address_flow_changed = false;
                for (const auto& operation : instruction.pcode.operations) {
                    if (!operation.output || operation.inputs.empty())
                        continue;
                    const PcodeStorageKey output_key{operation.output->space.name(), operation.output->offset,
                                                     operation.output->size};
                    const bool output_is_address =
                        has_fact(facts.address_values, local_address_values, output_key);
                    const bool output_is_fixed_offset_address =
                        has_fact(facts.fixed_offset_address_values, local_fixed_offset_address_values, output_key);
                    const bool output_is_variable_base =
                        has_fact(facts.variable_offset_base_values, local_variable_offset_base_values, output_key);
                    if (!output_is_address && !output_is_fixed_offset_address && !output_is_variable_base)
                        continue;

                    const auto propagate = [&](std::set<PcodeStorageKey>& global, std::set<PcodeStorageKey>& local,
                                                const core::StorageLocation& input) {
                        return add_fact(global, local, PcodeStorageKey{input.space.name(), input.offset, input.size});
                    };
                    const bool unary_address_copy =
                        operation.opcode == core::PcodeOpcode::copy || operation.opcode == core::PcodeOpcode::cast ||
                        operation.opcode == core::PcodeOpcode::int_zext ||
                        operation.opcode == core::PcodeOpcode::int_sext;
                    if (unary_address_copy) {
                        const auto& input = operation.inputs.front();
                        if (output_is_address)
                            local_address_flow_changed |=
                                propagate(facts.address_values, local_address_values, input);
                        if (output_is_fixed_offset_address)
                            local_address_flow_changed |= propagate(facts.fixed_offset_address_values,
                                                                    local_fixed_offset_address_values, input);
                        if (output_is_variable_base)
                            local_address_flow_changed |= propagate(facts.variable_offset_base_values,
                                                                    local_variable_offset_base_values, input);
                        continue;
                    }

                    const bool pointer_constant_displacement =
                        (operation.opcode == core::PcodeOpcode::ptrsub && operation.inputs.size() == 2U &&
                         operation.inputs[1U].space.name() == "const") ||
                        (operation.opcode == core::PcodeOpcode::ptradd && operation.inputs.size() == 3U &&
                         operation.inputs[1U].space.name() == "const" &&
                         operation.inputs[2U].space.name() == "const");
                    const bool scaled_pointer_add = operation.opcode == core::PcodeOpcode::ptradd &&
                                                    operation.inputs.size() == 3U;
                    if ((operation.opcode != core::PcodeOpcode::int_add &&
                         operation.opcode != core::PcodeOpcode::int_sub && !pointer_constant_displacement &&
                         !scaled_pointer_add) ||
                        operation.inputs.size() < 2U)
                        continue;
                    if (output_is_address) {
                        for (const auto& input : operation.inputs)
                            if (input.space.name() != "const")
                                local_address_flow_changed |=
                                    propagate(facts.address_values, local_address_values, input);
                    }
                    const bool supports_variable_address_base = operation.opcode == core::PcodeOpcode::int_add ||
                                                                operation.opcode == core::PcodeOpcode::int_sub ||
                                                                operation.opcode == core::PcodeOpcode::ptrsub ||
                                                                scaled_pointer_add;
                    if (output_is_address && supports_variable_address_base) {
                        // x86 effective addresses use base + index; only the base operand may promote an opaque
                        // pointer-sized input, while the independently bounded index remains an integer value.
                        const auto base_index = operation.opcode == core::PcodeOpcode::int_add &&
                                                        operation.inputs[0U].space.name() == "const"
                                                    ? 1U
                                                    : 0U;
                        const auto& base = operation.inputs[base_index];
                        if (base.space.name() != "const")
                            local_address_flow_changed |= propagate(facts.variable_offset_base_values,
                                                                    local_variable_offset_base_values, base);
                    }
                    if (output_is_variable_base && supports_variable_address_base) {
                        const auto base_index = operation.opcode == core::PcodeOpcode::int_add &&
                                                        operation.inputs[0U].space.name() == "const"
                                                    ? 1U
                                                    : 0U;
                        const auto& base = operation.inputs[base_index];
                        if (base.space.name() != "const")
                            local_address_flow_changed |= propagate(facts.variable_offset_base_values,
                                                                    local_variable_offset_base_values, base);
                    }
                    if (!output_is_fixed_offset_address)
                        continue;

                    const auto& left = operation.inputs[0U];
                    const auto& right = operation.inputs[1U];
                    // Variable arithmetic remains an address dependency, but it cannot promote an opaque scalar to root.
                    if ((right.space.name() == "const" || operation.opcode == core::PcodeOpcode::ptrsub) &&
                        left.space.name() != "const" &&
                        (operation.opcode != core::PcodeOpcode::ptradd || pointer_constant_displacement)) {
                        local_address_flow_changed |= propagate(facts.fixed_offset_address_values,
                                                                local_fixed_offset_address_values, left);
                    } else if (operation.opcode == core::PcodeOpcode::int_add && left.space.name() == "const" &&
                               right.space.name() != "const") {
                        local_address_flow_changed |= propagate(facts.fixed_offset_address_values,
                                                                local_fixed_offset_address_values, right);
                    }
                }
            }
        }
    }
    return facts;
}

/// Identifies opaque pointer values or isolated integer roots used as bounded object bases in p-code.
/// @param target Function prototype and complete normalized p-code body being validated.
/// @param plan ABI widths and storage locations already checked for this target.
/// @param facts Address-flow facts derived from the full instruction body.
/// @return Argument ordinals that may be promoted to bounded roots; scalar promotion is disabled when the ABI already
/// declares a pointer so register reuse cannot reinterpret a count/index value as another object.
[[nodiscard]] inline std::vector<std::size_t>
pcode_proven_opaque_pointer_arguments(const core::contracts::TraceTestSnapshotTarget& target, const ScalarAbiPlan& plan,
                                      const SnapshotPcodeAddressFacts& facts) {
    std::vector<std::size_t> arguments;
    if (!target.function.signature)
        return arguments;
    const bool has_declared_pointer_parameter =
        std::ranges::any_of(target.parameter_types, [](const auto& type) {
            return type.kind == core::DataTypeKind::pointer;
        });
    for (std::size_t argument = 0U; argument < target.parameter_types.size(); ++argument) {
        const auto& type = target.parameter_types[argument];
        const bool opaque_data_pointer =
            type.kind == core::DataTypeKind::pointer && type.size == sizeof(std::uint64_t) &&
            (type.pointee_kind == core::DataTypeKind::void_type || type.pointee_kind == core::DataTypeKind::unknown);
        const bool scalar_address_candidate = type.kind == core::DataTypeKind::signed_integer ||
                                             type.kind == core::DataTypeKind::unsigned_integer ||
                                             type.kind == core::DataTypeKind::unknown;
        // A declared pointer already supplies the object's root. Register reuse can otherwise make an unrelated
        // scalar count/index look pointer-shaped in a whole-function address slice (for example qsort's RDX count).
        if (has_declared_pointer_parameter && scalar_address_candidate)
            continue;
        if (type.size != sizeof(std::uint64_t) ||
            (!scalar_address_candidate && !opaque_data_pointer) ||
            argument >= target.function.signature->parameters.size() || argument >= plan.parameter_sizes.size())
            continue;
        const auto& parameter = target.function.signature->parameters[argument];
        if (parameter.storage.size() != 1U || parameter.storage.front().space.name() != "register" ||
            parameter.storage.front().size != sizeof(std::uint64_t))
            continue;
        const auto& storage = parameter.storage.front();
        if (facts.fixed_offset_address_values.contains({storage.space.name(), storage.offset, storage.size}) ||
            facts.variable_offset_base_values.contains({storage.space.name(), storage.offset, storage.size}))
            arguments.push_back(argument);
    }
    return arguments;
}

/// Derives a bounded scalar-pointer memory closure only when every access has a provable argument-relative address.
/// @param target Analyzed prototype and ordered Sleigh/p-code body for one requested function.
/// @param plan ABI layout whose pointer parameters receive the resulting input/output range sets.
/// @param dynamic_execution_ordered True when instructions are an observed invocation path in execution order.
/// @param observed_mock_calls Concrete call results observed for this invocation, in dispatch order.
/// @param dynamic_instruction_observations Concrete memory accesses paired with each executed instruction when a
/// path-specific proof is requested.
/// @param loaded_module_base ASLR-loaded image base used only to normalize observed accesses to global-root offsets.
/// @return Success after rejecting unresolved calls, unrooted memory, unsupported globals, or unknown origins.
[[nodiscard]] inline std::expected<void, core::SnapshotDiagnostic>
analyze_pointer_memory_accesses(const core::contracts::TraceTestSnapshotTarget& target, ScalarAbiPlan& plan,
                                std::uint64_t module_size, bool dynamic_execution_ordered = false,
                                std::span<const core::SnapshotMockCall> observed_mock_calls = {},
                                std::span<const SnapshotDynamicInstructionObservation> dynamic_instruction_observations = {},
                                std::uint64_t loaded_module_base = 0U,
                                std::span<const std::uint64_t> pointer_root_addresses = {}) {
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
    const auto unsupported = [dynamic_execution_ordered](std::string message) {
        return std::unexpected(diagnostic(
            core::SnapshotDiagnosticCode::unsupported_abi, std::move(message),
            dynamic_execution_ordered
                ? "Keep every executed memory operation rooted in a bounded analyzed argument/global pointer path."
                : "Use a Windows x64 function with a statically provable memory path or collect its executed TTD "
                  "path."));
    };
    if (!target.function.signature)
        return unsupported("The target function has no analyzed prototype for pointer-memory proof.");
    const auto parameter_count = target.function.signature->parameters.size();
    // This analyzer indexes several independently owned ABI vectors by parameter ordinal, so reject stale or
    // partially normalized metadata before any vector access instead of turning an analyzer mismatch into a crash.
    if (target.parameter_types.size() != parameter_count || plan.parameter_sizes.size() != parameter_count ||
        plan.parameter_floating_point.size() != parameter_count || plan.pointer_pointee_sizes.size() != parameter_count ||
        plan.pointer_pointee_fingerprints.size() != parameter_count ||
        plan.pointer_pointee_alignments.size() != parameter_count ||
        plan.pointer_object_sizes.size() != parameter_count || plan.opaque_pointer_root_arguments.size() != parameter_count ||
        plan.input_memory_ranges.size() != parameter_count || plan.output_memory_ranges.size() != parameter_count ||
        plan.nested_pointer_objects.size() != parameter_count || plan.pointer_edges_by_argument.size() != parameter_count)
        return unsupported("The target prototype and positional ABI proof have different parameter counts.");
    std::map<PcodeStorageKey, PointerOrigin> origins;
    SnapshotPcodeExecutionIndex execution_index{};
    // RSP-relative facts distinguish incoming stack ABI slots from local stack storage without exporting either.
    std::map<PcodeStorageKey, std::int64_t> stack_frame_displacements{
        {{"register", 0x20U, static_cast<std::uint32_t>(sizeof(std::uint64_t))}, 0}};
    /// Carries pointer provenance through local spills without exporting local stack bytes as test inputs.
    std::map<std::int64_t, PointerOrigin> stack_slot_pointer_origins;
    for (std::size_t argument = 0U; argument < plan.pointer_pointee_sizes.size(); ++argument) {
        if (plan.pointer_pointee_sizes[argument] == 0U)
            continue;
        const auto& parameter_storage = target.function.signature->parameters[argument].storage;
        if (argument >= 4U && (parameter_storage.empty() ||
                               (parameter_storage.size() == 1U && parameter_storage.front().space.name() == "stack")))
            continue;
        std::optional<core::StorageLocation> inferred_parameter_storage;
        const core::StorageLocation* pointer_storage =
            parameter_storage.size() == 1U ? std::addressof(parameter_storage.front()) : nullptr;
        if (pointer_storage == nullptr && parameter_storage.empty() && argument < plan.parameter_sizes.size() &&
            argument < plan.parameter_floating_point.size()) {
            // ABI validation infers default register slots in its private target copy; reuse only that proven slot here.
            const auto location = locate_windows_x64_argument(argument, plan.parameter_floating_point[argument],
                                                               plan.parameter_sizes[argument],
                                                               WindowsX64ArgumentBoundary::pre_call);
            if (location && location->kind == WindowsX64ArgumentLocationKind::integer_register) {
                inferred_parameter_storage.emplace("register", location->register_space_offset,
                                                   location->value_size);
                pointer_storage = std::addressof(*inferred_parameter_storage);
            }
        }
        if (pointer_storage == nullptr || pointer_storage->space.name() != "register")
            return unsupported("A pointer parameter has no single positional register or Windows x64 stack ABI slot.");
        origins.emplace(PcodeStorageKey{pointer_storage->space.name(), pointer_storage->offset, pointer_storage->size},
                        PointerOrigin{.argument_index = argument});
    }
    using PathByteState = std::map<std::uint64_t, ByteState>;
    using RoutedByteState = std::map<SnapshotPointerRoute, PathByteState>;
    std::vector<RoutedByteState> accessed(plan.pointer_pointee_sizes.size());
    std::map<std::uint64_t, RoutedByteState> accessed_globals;
    std::map<std::uint32_t, RoutedByteState> accessed_mock_returns;
    // Locally written pointer slots can extend a fresh result object's graph before later executed loads follow them.
    using DynamicPointerSlotKey = std::tuple<std::uint8_t, std::uint64_t, std::uint64_t, SnapshotPointerRoute>;
    std::map<DynamicPointerSlotKey, PointerOrigin> dynamic_pointer_slot_origins;
    std::vector<std::map<std::uint32_t, RoutedByteState>> mock_effect_bytes(plan.mock_calls.size());
    std::vector<std::map<std::uint64_t, RoutedByteState>> mock_global_effect_bytes(plan.mock_calls.size());
    std::map<PcodeStorageKey, SnapshotDynamicOffsetPlan> scalar_index_origins;
    // Exact zero facts preserve unsigned DIV indexes when Sleigh combines EDX:EAX through PIECE or widened shift/OR.
    std::set<PcodeStorageKey> known_zero_values;
    // A bounded transfer trace diagnoses missing scalar facts without dumping a whole function body.
    std::vector<std::string> scalar_transfer_trace;
    /// Resolves an index fact across exact p-code storage and safe low-register aliases used by x64 address scaling.
    /// @param storage P-code value whose scalar index provenance is requested.
    /// @return One unambiguous argument-derived index expression, or no value when width changes are unsafe.
    const auto scalar_index_for =
        [&](const core::StorageLocation& storage) -> std::optional<SnapshotDynamicOffsetPlan> {
        const PcodeStorageKey key{storage.space.name(), storage.offset, storage.size};
        if (const auto found = scalar_index_origins.find(key); found != scalar_index_origins.end())
            return found->second;
        if (storage.space.name() != "register" || storage.size == 0U || storage.size > sizeof(std::uint64_t))
            return std::nullopt;
        std::optional<SnapshotDynamicOffsetPlan> matching_origin;
        for (const auto& [candidate, expression] : scalar_index_origins) {
            if (std::get<0>(candidate) != "register" || std::get<1>(candidate) != storage.offset ||
                std::get<2>(candidate) == 0U || std::get<2>(candidate) > sizeof(std::uint64_t))
                continue;
            const auto candidate_size = std::get<2>(candidate);
            const bool safe_low_slice = storage.size < candidate_size && expression.parameter_size <= storage.size;
            // Windows x64 zero-extends writes to a 32-bit GPR, so RAX can reuse the same fact as its EAX producer.
            const bool safe_zero_extended_gpr =
                target.pointer_width == sizeof(std::uint64_t) && candidate_size == sizeof(std::uint32_t) &&
                storage.size == sizeof(std::uint64_t) && expression.parameter_size <= sizeof(std::uint32_t);
            if (!safe_low_slice && !safe_zero_extended_gpr)
                continue;
            if (matching_origin && *matching_origin != expression)
                return std::nullopt;
            matching_origin = expression;
        }
        return matching_origin;
    };
    /// Adds two dynamic pointer displacements only when they are the same bounded scalar expression.
    /// @param left First proven offset expression carried by the current pointer root.
    /// @param right Second proven scalar expression added at the current p-code operation.
    /// @return A checked combined expression, or no value when the terms cannot share one safe representation.
    const auto combine_dynamic_offsets = [](const SnapshotDynamicOffsetPlan& left,
                                             const SnapshotDynamicOffsetPlan& right)
        -> std::optional<SnapshotDynamicOffsetPlan> {
        if (left.parameter_index != right.parameter_index || left.parameter_size != right.parameter_size ||
            left.signed_parameter != right.signed_parameter || left.bitwise_and_mask != right.bitwise_and_mask ||
            left.modulo_parameter_index != right.modulo_parameter_index ||
            left.modulo_parameter_size != right.modulo_parameter_size ||
            left.scale_parameter_index != right.scale_parameter_index ||
            left.scale_parameter_size != right.scale_parameter_size ||
            left.scale > std::numeric_limits<std::uint64_t>::max() - right.scale)
            return std::nullopt;
        if ((right.displacement > 0 && left.displacement >
                                             std::numeric_limits<std::int64_t>::max() - right.displacement) ||
            (right.displacement < 0 && left.displacement <
                                             std::numeric_limits<std::int64_t>::min() - right.displacement))
            return std::nullopt;
        auto combined = left;
        combined.scale += right.scale;
        combined.displacement += right.displacement;
        return combined;
    };
    /// Recognizes constants and zero facts that safely cover the requested p-code storage view.
    /// @param storage P-code input whose zero value may participate in a widened x64 arithmetic expression.
    /// @return True for constant zero, a contained subview of a zero fact, or a zero-extended 32-bit x64 GPR.
    const auto is_known_zero = [&](const core::StorageLocation& storage) {
        if (storage.space.name() == "const")
            return storage.offset == 0U;
        if (storage.size == 0U ||
            storage.offset > std::numeric_limits<std::uint64_t>::max() - storage.size)
            return false;
        const PcodeStorageKey exact_key{storage.space.name(), storage.offset, storage.size};
        if (known_zero_values.contains(exact_key))
            return true;
        const auto storage_end = storage.offset + storage.size;
        for (const auto& [space, offset, size] : known_zero_values) {
            if (space != storage.space.name() || size == 0U ||
                offset > std::numeric_limits<std::uint64_t>::max() - size)
                continue;
            const auto fact_end = offset + size;
            if (offset <= storage.offset && storage_end <= fact_end)
                return true;
            // Windows x64 defines the upper 32 bits of a GPR as zero after any 32-bit register write.
            if (target.pointer_width == 64U && storage.space.name() == "register" && storage.offset == offset &&
                storage.offset < 0x100U && size == sizeof(std::uint32_t) && storage.size == sizeof(std::uint64_t))
                return true;
        }
        return false;
    };
    /// Builds a stable key for one pointer slot within an argument, global, or dynamic mock-return root.
    /// @param origin Proven pointer storage address, including its object-relative field and any fixed nested route.
    /// @return Root identity and field route used to pair a target STORE with a later executed LOAD.
    const auto dynamic_pointer_slot_key = [](const PointerOrigin& origin) {
        const SnapshotPointerRoute route{.pointer_path = origin.pointer_path, .dynamic_offset = origin.dynamic_offset};
        if (origin.mock_return_call_ordinal)
            return DynamicPointerSlotKey{2U, *origin.mock_return_call_ordinal, origin.offset, route};
        if (origin.module_global)
            return DynamicPointerSlotKey{1U, origin.global_relative_address, origin.offset, route};
        return DynamicPointerSlotKey{0U, static_cast<std::uint64_t>(origin.argument_index), origin.offset, route};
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
    std::uint32_t dynamic_mock_call_ordinal{};
    std::map<std::uint64_t, std::size_t> observed_callsite_occurrences;
    plan.mock_return_memory.clear();
    if (dynamic_execution_ordered)
        plan.mock_return_memory.resize(observed_mock_calls.size());
    if (target.function.key.entry.offset < target.identity.relative_entry)
        return unsupported("The target entry cannot be normalized to the analyzed image base.");
    const auto preferred_image_base = target.function.key.entry.offset - target.identity.relative_entry;
    const auto origin_for = [&](const core::StorageLocation& storage) -> std::optional<PointerOrigin> {
        if (const auto known = pointer_origin_for(origins, storage)) {
            // A provenance fact is valid only after the operation that established it in this executed path.
            if (known->execution_index <= execution_index)
                return known;
            return std::nullopt;
        }
        if (storage.space.name() != "const" || storage.offset < preferred_image_base)
            return std::nullopt;
        const auto relative_address = storage.offset - preferred_image_base;
        if (relative_address >= module_size)
            return std::nullopt;
        return PointerOrigin{.module_global = true, .global_relative_address = relative_address};
    };
    /// Finds an entry-RSP-relative address while keeping ordinary stack locals outside the portable roots.
    /// @param storage P-code varnode whose value may represent an RSP-relative address.
    /// @return Signed displacement from entry RSP, or no value when the address has another origin.
    const auto stack_displacement_for = [&](const core::StorageLocation& storage) -> std::optional<std::int64_t> {
        const auto found = stack_frame_displacements.find({storage.space.name(), storage.offset, storage.size});
        return found == stack_frame_displacements.end() ? std::nullopt : std::optional<std::int64_t>{found->second};
    };
    /// Resolves a p-code address displacement to an exact incoming stack parameter, leaving locals unmodeled.
    /// @param storage Effective-address varnode used by a p-code LOAD.
    /// @return Matching stack argument ordinal, or no value for shadow space and target-local storage.
    const auto stack_parameter_for = [&](const core::StorageLocation& storage) -> std::optional<std::size_t> {
        const auto displacement = stack_displacement_for(storage);
        if (!displacement)
            return std::nullopt;
        for (std::size_t argument = 4U; argument < plan.parameter_sizes.size(); ++argument) {
            const auto location =
                locate_windows_x64_argument(argument, plan.parameter_floating_point[argument],
                                            plan.parameter_sizes[argument], WindowsX64ArgumentBoundary::callee_entry);
            if (!location || location->kind != WindowsX64ArgumentLocationKind::stack_slot ||
                *displacement != static_cast<std::int64_t>(location->stack_pointer_displacement))
                continue;
            const auto& declared_storage = target.function.signature->parameters[argument].storage;
            if (!declared_storage.empty() &&
                (declared_storage.size() != 1U || declared_storage.front().space.name() != "stack" ||
                 declared_storage.front().size != plan.parameter_sizes[argument]))
                continue;
            return argument;
        }
        return std::nullopt;
    };
    std::vector<const core::Instruction*> ordered_instructions;
    ordered_instructions.reserve(target.instructions.size());
    for (const auto& instruction : target.instructions)
        ordered_instructions.push_back(std::addressof(instruction));
    if (!dynamic_execution_ordered)
        std::ranges::sort(ordered_instructions, {},
                          [](const core::Instruction* instruction) { return instruction->key.address.offset; });

    // Only the terminal executable value is trace-only. Address inputs of its LOADs remain in the ordinary provenance
    // proof so object and vtable pointers are captured and can be relocated independently of the code pointer slot.
    std::set<PcodeStorageKey> indirect_dispatch_targets;
    std::map<PcodeStorageKey, std::set<std::uint64_t>> indirect_call_sites_by_target;
    for (const auto* instruction : ordered_instructions) {
        const auto call_site_rva = instruction->key.address.offset >= preferred_image_base
                                       ? instruction->key.address.offset - preferred_image_base
                                       : std::numeric_limits<std::uint64_t>::max();
        for (const auto& operation : instruction->pcode.operations)
            if ((operation.opcode == core::PcodeOpcode::call_ind ||
                 operation.opcode == core::PcodeOpcode::branch_ind) &&
                !operation.inputs.empty()) {
                indirect_dispatch_targets.emplace(operation.inputs.front().space.name(),
                                                  operation.inputs.front().offset, operation.inputs.front().size);
                indirect_call_sites_by_target[{operation.inputs.front().space.name(),
                                               operation.inputs.front().offset, operation.inputs.front().size}]
                    .insert(call_site_rva);
            }
    }
    bool dispatch_dependency_changed = true;
    while (dispatch_dependency_changed) {
        dispatch_dependency_changed = false;
        for (const auto* instruction : ordered_instructions)
            for (const auto& operation : instruction->pcode.operations) {
                if (!operation.output)
                    continue;
                const PcodeStorageKey output_key{operation.output->space.name(), operation.output->offset,
                                                 operation.output->size};
                const auto target_sites = indirect_call_sites_by_target.find(output_key);
                if (target_sites == indirect_call_sites_by_target.end())
                    continue;
                if (operation.opcode == core::PcodeOpcode::load && operation.inputs.size() == 1U) {
                    // The loaded destination is not serialized as scalar bytes. Its effective address is still
                    // analyzed below, which preserves pointer provenance for the containing table object.
                    continue;
                }
                const bool scalar_address_operation =
                    operation.opcode == core::PcodeOpcode::copy || operation.opcode == core::PcodeOpcode::cast ||
                    operation.opcode == core::PcodeOpcode::int_zext ||
                    operation.opcode == core::PcodeOpcode::int_sext || operation.opcode == core::PcodeOpcode::int_add ||
                    operation.opcode == core::PcodeOpcode::int_sub || operation.opcode == core::PcodeOpcode::ptrsub ||
                    operation.opcode == core::PcodeOpcode::ptradd;
                if (!scalar_address_operation)
                    continue;
                for (const auto& input : operation.inputs) {
                    if (input.space.name() == "const")
                        continue;
                    const PcodeStorageKey input_key{input.space.name(), input.offset, input.size};
                    dispatch_dependency_changed |= indirect_dispatch_targets.emplace(input_key).second;
                    auto& input_sites = indirect_call_sites_by_target[input_key];
                    const auto original_size = input_sites.size();
                    input_sites.insert(target_sites->second.begin(), target_sites->second.end());
                    dispatch_dependency_changed |= input_sites.size() != original_size;
                }
            }
    }
    std::set<std::uint64_t> portable_indirect_call_sites;

    // Address facts are also used before branch validation so dynamic targets can retain p-code-proven opaque roots.
    const auto address_facts = snapshot_pcode_address_facts(target.instructions);
    for (std::size_t argument = 0U; argument < plan.opaque_pointer_root_arguments.size(); ++argument) {
        if (!plan.opaque_pointer_root_arguments[argument])
            continue;
        const auto& parameter = target.function.signature->parameters[argument];
        std::optional<core::StorageLocation> inferred_storage;
        const core::StorageLocation* storage{};
        if (parameter.storage.size() == 1U && parameter.storage.front().space.name() == "register" &&
            parameter.storage.front().size == sizeof(std::uint64_t)) {
            storage = std::addressof(parameter.storage.front());
        } else if (argument < plan.parameter_sizes.size() && argument < plan.parameter_floating_point.size() &&
                   plan.parameter_sizes[argument] == sizeof(std::uint64_t)) {
            // The observed invocation retains unannotated source metadata; reuse the x64 ABI slot already checked
            // when the complete target prototype produced this plan.
            const auto location =
                locate_windows_x64_argument(argument, plan.parameter_floating_point[argument],
                                            plan.parameter_sizes[argument], WindowsX64ArgumentBoundary::pre_call);
            if (location && location->kind == WindowsX64ArgumentLocationKind::integer_register) {
                inferred_storage.emplace("register", location->register_space_offset,
                                         static_cast<std::uint32_t>(sizeof(std::uint64_t)));
                storage = std::addressof(*inferred_storage);
            }
        }
        if (storage == nullptr)
            return unsupported("A p-code-proven opaque pointer root has no positional register storage.");
        origins.emplace(PcodeStorageKey{storage->space.name(), storage->offset, storage->size},
                        PointerOrigin{.argument_index = argument});
    }

    for (std::size_t argument = 0U; argument < plan.parameter_sizes.size(); ++argument) {
        if (plan.pointer_pointee_sizes[argument] != 0U || plan.opaque_pointer_root_arguments[argument] ||
            plan.parameter_floating_point[argument])
            continue;
        const auto& type = target.parameter_types[argument];
        const bool scalar_integer = type.kind == core::DataTypeKind::signed_integer ||
                                    type.kind == core::DataTypeKind::unsigned_integer ||
                                    type.kind == core::DataTypeKind::enumeration ||
                                    (type.kind == core::DataTypeKind::unknown && type.size > 0U &&
                                     type.size == plan.parameter_sizes[argument] &&
                                     type.size <= sizeof(std::uint64_t));
        if (!scalar_integer)
            continue;
        const auto& parameter_storage = target.function.signature->parameters[argument].storage;
        if (parameter_storage.size() != 1U)
            continue;
        const auto& storage = parameter_storage.front();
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

    std::size_t dynamic_instruction_index{};
    for (const auto* instruction : ordered_instructions) {
        const PcodeStorageKey stack_pointer_key{"register", 0x20U,
                                                static_cast<std::uint32_t>(sizeof(std::uint64_t))};
        const auto stack_pointer_at_instruction_entry = stack_frame_displacements.find(stack_pointer_key);
        const std::optional<std::int64_t> entry_stack_displacement =
            stack_pointer_at_instruction_entry == stack_frame_displacements.end()
                ? std::nullopt
                : std::optional<std::int64_t>{stack_pointer_at_instruction_entry->second};
        const SnapshotDynamicInstructionObservation* dynamic_observation{};
        if (dynamic_execution_ordered) {
            if (dynamic_instruction_index >= dynamic_instruction_observations.size() ||
                dynamic_instruction_observations[dynamic_instruction_index].instruction_address !=
                    instruction->key.address.offset)
                return unsupported("The concrete memory observations do not align with the ordered executed path.");
            dynamic_observation = std::addressof(dynamic_instruction_observations[dynamic_instruction_index]);
        }
        ++dynamic_instruction_index;
        const auto instruction_rva = instruction->key.address.offset >= preferred_image_base
                                         ? instruction->key.address.offset - preferred_image_base
                                         : std::numeric_limits<std::uint64_t>::max();
        const auto tail_call_plan = std::ranges::find_if(plan.mock_calls, [&](const SnapshotMockCallPlan& candidate) {
            return candidate.tail_call && candidate.call_site_rva == instruction_rva;
        });
        const bool is_terminal_tail_boundary =
            tail_call_plan != plan.mock_calls.end() &&
            ((instruction->flow.kind == core::FlowKind::branch && instruction->flow.terminal &&
              !instruction->flow.has_fallthrough) ||
             (instruction->flow.kind == core::FlowKind::indirect_branch && tail_call_plan->indirect_call &&
              std::ranges::any_of(instruction->pcode.operations, [](const core::PcodeOp& operation) {
                  return operation.opcode == core::PcodeOpcode::branch_ind;
              })));
        const auto observed_access_for_address_output = [&](const core::PcodeOp& address_operation)
            -> const SnapshotPcodeMemoryAccess* {
            if (dynamic_observation == nullptr || !address_operation.output)
                return nullptr;
            const auto same_storage = [](const core::StorageLocation& left, const core::StorageLocation& right) {
                return left.space == right.space && left.offset == right.offset && left.size == right.size;
            };
            const core::PcodeOp* sole_memory_consumer{};
            bool multiple_memory_consumers{};
            for (const auto& consumer : instruction->pcode.operations) {
                const bool is_load = consumer.opcode == core::PcodeOpcode::load;
                const bool is_store = consumer.opcode == core::PcodeOpcode::store;
                if (!is_load && !is_store)
                    continue;
                if (sole_memory_consumer == nullptr)
                    sole_memory_consumer = std::addressof(consumer);
                else
                    multiple_memory_consumers = true;
                if (consumer.inputs.empty() || !same_storage(consumer.inputs.front(), *address_operation.output))
                    continue;
                const auto access = std::ranges::find_if(
                    dynamic_observation->memory_accesses, [&](const SnapshotPcodeMemoryAccess& candidate) {
                        return candidate.operation_index == consumer.sequence_index &&
                               candidate.kind == (is_load ? SnapshotPcodeAccessKind::read
                                                          : SnapshotPcodeAccessKind::write);
                    });
                if (access != dynamic_observation->memory_accesses.end())
                    return std::addressof(*access);
            }
            // Path normalization may retain a p-code sequence number that differs from the trace adapter's
            // operation index. A sole memory operation still gives an unambiguous access-to-address binding.
            if (sole_memory_consumer != nullptr && !multiple_memory_consumers &&
                dynamic_observation->memory_accesses.size() == 1U) {
                const auto expected_kind = sole_memory_consumer->opcode == core::PcodeOpcode::load
                                               ? SnapshotPcodeAccessKind::read
                                               : SnapshotPcodeAccessKind::write;
                if (dynamic_observation->memory_accesses.front().kind == expected_kind)
                    return std::addressof(dynamic_observation->memory_accesses.front());
            }
            return nullptr;
        };
        const auto observed_global_origin = [&](const core::PcodeOp& address_operation,
                                                const PointerOrigin& root) -> std::optional<PointerOrigin> {
            if (!root.module_global || !root.pointer_path.empty())
                return std::nullopt;
            const auto* access = observed_access_for_address_output(address_operation);
            if (access == nullptr || access->bytes.empty() || access->bytes.size() > maximum_object_extent ||
                root.global_relative_address >= module_size ||
                root.offset > module_size - root.global_relative_address)
                return std::nullopt;
            const auto root_relative = root.global_relative_address + root.offset;
            if (root_relative > module_size ||
                access->bytes.size() > module_size - root_relative ||
                root_relative > std::numeric_limits<std::uint64_t>::max() - loaded_module_base)
                return std::nullopt;
            const auto root_address = loaded_module_base + root_relative;
            if (access->address < root_address)
                return std::nullopt;
            const auto displacement = access->address - root_address;
            if (displacement > maximum_object_extent - access->bytes.size() ||
                displacement > std::numeric_limits<std::uint64_t>::max() - root.offset)
                return std::nullopt;
            const auto observed_offset = root.offset + displacement;
            if (observed_offset > module_size - root.global_relative_address ||
                access->bytes.size() > module_size - root.global_relative_address - observed_offset)
                return std::nullopt;
            auto observed_root = root;
            observed_root.offset = observed_offset;
            observed_root.dynamic_offset.reset();
            return observed_root;
        };
        // A recorded memory access can resolve a parameter-rooted dynamic index exactly for this invocation.
        // Restrict it to a direct argument root so nested pointer loads and mock returns still need symbolic proof.
        const auto observed_argument_origin = [&](const core::PcodeOp& address_operation,
                                                  const PointerOrigin& root) -> std::optional<PointerOrigin> {
            if (!dynamic_execution_ordered || root.module_global || !root.pointer_path.empty() ||
                root.mock_return_call_ordinal || root.argument_index >= pointer_root_addresses.size())
                return std::nullopt;
            const auto* access = observed_access_for_address_output(address_operation);
            const auto root_address = pointer_root_addresses[root.argument_index];
            if (access == nullptr || access->bytes.empty() || access->bytes.size() > maximum_object_extent ||
                root_address == 0U || access->address < root_address)
                return std::nullopt;
            const auto displacement = access->address - root_address;
            if (displacement > maximum_object_extent - access->bytes.size())
                return std::nullopt;
            auto observed_root = root;
            observed_root.offset = displacement;
            observed_root.dynamic_offset.reset();
            return observed_root;
        };
        for (const auto& operation : instruction->pcode.operations) {
            if (execution_index == (std::numeric_limits<SnapshotPcodeExecutionIndex>::max)())
                return unsupported("The observed p-code path exceeded its representable provenance sequence.");
            ++execution_index;
            std::optional<std::size_t> incoming_stack_parameter;
            if (operation.opcode == core::PcodeOpcode::load && operation.inputs.size() == 1U)
                incoming_stack_parameter = stack_parameter_for(operation.inputs.front());
            std::optional<std::int64_t> stack_memory_displacement;
            if ((operation.opcode == core::PcodeOpcode::load || operation.opcode == core::PcodeOpcode::store) &&
                !operation.inputs.empty())
                stack_memory_displacement = stack_displacement_for(operation.inputs.front());
            std::optional<std::int64_t> propagated_stack_displacement;
            if (operation.output && operation.inputs.size() == 1U &&
                (operation.opcode == core::PcodeOpcode::copy || operation.opcode == core::PcodeOpcode::cast ||
                 operation.opcode == core::PcodeOpcode::int_zext || operation.opcode == core::PcodeOpcode::int_sext)) {
                const auto source =
                    stack_frame_displacements.find({operation.inputs.front().space.name(),
                                                    operation.inputs.front().offset, operation.inputs.front().size});
                if (source != stack_frame_displacements.end())
                    propagated_stack_displacement = source->second;
            } else if (operation.output && operation.inputs.size() == 2U &&
                       (operation.opcode == core::PcodeOpcode::int_add ||
                        operation.opcode == core::PcodeOpcode::int_sub)) {
                for (std::size_t root_operand = 0U; root_operand < 2U; ++root_operand) {
                    const auto& root = operation.inputs[root_operand];
                    const auto& constant = operation.inputs[1U - root_operand];
                    const auto source = stack_frame_displacements.find({root.space.name(), root.offset, root.size});
                    if (source == stack_frame_displacements.end() || constant.space.name() != "const" ||
                        constant.offset > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
                        (operation.opcode == core::PcodeOpcode::int_sub && root_operand != 0U))
                        continue;
                    const auto amount = static_cast<std::int64_t>(constant.offset);
                    if (operation.opcode == core::PcodeOpcode::int_add &&
                        source->second <= std::numeric_limits<std::int64_t>::max() - amount)
                        propagated_stack_displacement = source->second + amount;
                    else if (operation.opcode == core::PcodeOpcode::int_sub &&
                             source->second >= std::numeric_limits<std::int64_t>::min() + amount)
                        propagated_stack_displacement = source->second - amount;
                    break;
                }
            }
            const bool is_load = operation.opcode == core::PcodeOpcode::load;
            const bool is_store = operation.opcode == core::PcodeOpcode::store;
            std::optional<PointerOrigin> dynamic_pointer_load_origin;
            const bool is_proven_tail_transfer =
                is_terminal_tail_boundary &&
                ((operation.opcode == core::PcodeOpcode::branch && instruction->flow.kind == core::FlowKind::branch) ||
                 (operation.opcode == core::PcodeOpcode::branch_ind &&
                  instruction->flow.kind == core::FlowKind::indirect_branch && tail_call_plan->indirect_call));
            const bool is_cold_unplanned_tail_candidate = !dynamic_execution_ordered &&
                ((instruction->flow.kind == core::FlowKind::branch && instruction->flow.target &&
                  instruction->flow.terminal && !instruction->flow.has_fallthrough &&
                  !target.function.body.contains(*instruction->flow.target)) ||
                 (instruction->flow.kind == core::FlowKind::indirect_branch && instruction->flow.terminal &&
                  !instruction->flow.has_fallthrough &&
                  std::ranges::count_if(instruction->pcode.operations, [](const core::PcodeOp& candidate) {
                      return candidate.opcode == core::PcodeOpcode::branch_ind;
                  }) == 1U));
            const bool observed_control_flow =
                dynamic_execution_ordered &&
                (operation.opcode == core::PcodeOpcode::branch || operation.opcode == core::PcodeOpcode::cbranch);
            const bool planned_indirect_call =
                operation.opcode == core::PcodeOpcode::call_ind &&
                instruction->flow.kind == core::FlowKind::indirect_call &&
                std::ranges::any_of(plan.mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                    return candidate.indirect_call && candidate.call_site_rva == instruction_rva;
                });
            if ((operation.opcode == core::PcodeOpcode::branch || operation.opcode == core::PcodeOpcode::cbranch ||
                 operation.opcode == core::PcodeOpcode::branch_ind || operation.opcode == core::PcodeOpcode::call_ind ||
                 operation.opcode == core::PcodeOpcode::call_other) &&
                !observed_control_flow && !planned_indirect_call && !is_proven_tail_transfer &&
                !is_cold_unplanned_tail_candidate)
                return unsupported("Memory access contains an unobserved branch or unsupported indirect call; "
                                   "only branches present in a recorded dynamic instruction path can be interpreted.");

            if (operation.opcode == core::PcodeOpcode::call_ind) {
                if (!planned_indirect_call)
                    return unsupported("An executed indirect CALL has no analyzed callsite plan.");
                const core::SnapshotMockCall* observed_call{};
                if (dynamic_execution_ordered) {
                    // Call counts can differ when recursion or nested tracked targets do not create a mock record.
                    // Match this executed site to its TTD boundary so unused ABI candidates cannot impose roots.
                    if (instruction_rva > std::numeric_limits<std::uint64_t>::max() - loaded_module_base)
                        return unsupported("An observed indirect CALL site overflows its loaded module address.");
                    const auto loaded_callsite = loaded_module_base + instruction_rva;
                    const auto occurrence = observed_callsite_occurrences[instruction_rva]++;
                    std::size_t matching_occurrence{};
                    for (const auto& candidate : observed_mock_calls) {
                        if (!candidate.diagnostic_callsite_address ||
                            *candidate.diagnostic_callsite_address != loaded_callsite)
                            continue;
                        if (matching_occurrence++ == occurrence) {
                            observed_call = std::addressof(candidate);
                            break;
                        }
                    }
                    if (observed_call == nullptr)
                        return unsupported(std::format(
                            "TTD has no ordered mock record for executed indirect CALL RVA 0x{:X}.",
                            instruction_rva));
                    dynamic_mock_call_ordinal = observed_call->call_ordinal;
                }
                // The concrete ordered path can retain a CALLIND/IAT p-code shape that was unavailable to the
                // canonical whole-body scan; bind that exact import before considering unrelated same-image targets.
                auto imported_target = target.call_targets.end();
                if (observed_call != nullptr) {
                    const auto imported_slot =
                        imported_indirect_call_slot_rva(*instruction, preferred_image_base, module_size);
                    if (imported_slot)
                        imported_target = std::ranges::find_if(target.call_targets, [&](const auto& candidate) {
                            return candidate.identity.module.empty() &&
                                   candidate.identity.relative_entry == *imported_slot &&
                                   !candidate.external_module.empty() && !candidate.external_symbol.empty();
                        });
                    if (imported_target != target.call_targets.end() &&
                        validate_scalar_callee_abi(target, *imported_target) && instruction->length != 0U &&
                        instruction_rva <= std::numeric_limits<std::uint64_t>::max() - instruction->length &&
                        std::ranges::none_of(plan.mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                            return candidate.indirect_call && candidate.call_site_rva == instruction_rva &&
                                   candidate.callee == imported_target->identity;
                        })) {
                        plan.mock_calls.push_back(SnapshotMockCallPlan{
                            .call_site_rva = instruction_rva,
                            .return_rva = instruction_rva + instruction->length,
                            .indirect_call = true,
                            .callee = imported_target->identity,
                        });
                    }
                }
                auto first_candidate = plan.mock_calls.end();
                for (auto candidate = plan.mock_calls.begin(); candidate != plan.mock_calls.end(); ++candidate) {
                    if (!candidate->indirect_call || candidate->call_site_rva != instruction_rva)
                        continue;
                    // Imported calls have two stable views: the caller's IAT-slot ABI and the loaded export's
                    // module/RVA identity recorded by TTD. The adapter validates that mapping before this proof,
                    // so retain the exact IAT candidate while excluding every unrelated destination candidate.
                    const bool matches_observed_import = imported_target != target.call_targets.end() &&
                                                         candidate->callee == imported_target->identity;
                    if (observed_call != nullptr && candidate->callee != observed_call->callee &&
                        !matches_observed_import)
                        continue;
                    if (first_candidate == plan.mock_calls.end())
                        first_candidate = candidate;
                    const auto callee = std::ranges::find_if(
                        target.call_targets, [&](const auto& item) { return item.identity == candidate->callee; });
                    if (callee == target.call_targets.end())
                        continue;
                    const auto abi = validate_scalar_callee_abi(target, *callee);
                    if (!abi)
                        continue;
                    for (std::size_t ordinal = 0U; ordinal < abi->parameter_sizes.size(); ++ordinal) {
                        const auto location = locate_windows_x64_argument(
                            ordinal, abi->parameter_floating_point[ordinal], abi->parameter_sizes[ordinal],
                            WindowsX64ArgumentBoundary::pre_call);
                        if (!location)
                            return unsupported(std::format(
                                "Indirect CALL 0x{:X} has no positional ABI location for mock argument #{}.",
                                instruction->key.address.offset, ordinal));
                        std::optional<PointerOrigin> origin;
                        if (location->kind == WindowsX64ArgumentLocationKind::stack_slot) {
                            const auto current_stack = stack_displacement_for(core::StorageLocation{
                                "register", 0x20U, static_cast<std::uint32_t>(sizeof(std::uint64_t))});
                            if (current_stack &&
                                location->stack_pointer_displacement <=
                                    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
                                const auto displacement =
                                    static_cast<std::int64_t>(location->stack_pointer_displacement);
                                if (*current_stack <= std::numeric_limits<std::int64_t>::max() - displacement) {
                                    const auto slot = stack_slot_pointer_origins.find(*current_stack + displacement);
                                    if (slot != stack_slot_pointer_origins.end())
                                        origin = slot->second;
                                }
                            }
                        } else {
                            origin = origin_for(core::StorageLocation{"register", location->register_space_offset,
                                                                      location->value_size});
                        }
                        const bool typed_pointer = abi->pointer_pointee_sizes[ordinal] != 0U;
                        if (typed_pointer && !origin)
                            return unsupported(std::format(
                                "Indirect CALL 0x{:X} mock pointer argument #{} has no caller-root provenance.",
                                instruction->key.address.offset, ordinal));
                        if (!origin)
                            continue;
                        const auto argument_ordinal = static_cast<std::uint32_t>(ordinal);
                        if (std::ranges::find(candidate->pcode_proven_pointer_arguments, argument_ordinal) ==
                            candidate->pcode_proven_pointer_arguments.end())
                            candidate->pcode_proven_pointer_arguments.push_back(argument_ordinal);
                        if (candidate == first_candidate &&
                            std::ranges::none_of(prior_mock_pointer_origins, [&](const MockPointerOrigin& item) {
                                return item.call_plan_index ==
                                           static_cast<std::size_t>(first_candidate - plan.mock_calls.begin()) &&
                                       item.argument_index == argument_ordinal;
                            }))
                            prior_mock_pointer_origins.push_back(MockPointerOrigin{
                                .call_plan_index = static_cast<std::size_t>(first_candidate - plan.mock_calls.begin()),
                                .argument_index = argument_ordinal,
                                .origin = *origin,
                            });
                    }
                }
                if (first_candidate == plan.mock_calls.end() && observed_call != nullptr &&
                    observed_call->call_ordinal == dynamic_mock_call_ordinal) {
                    // The actual destination may be external or absent from analysis; retain its concrete identity
                    // while relying on the caller's observed return proof instead of an unrelated candidate ABI.
                    plan.mock_calls.push_back(SnapshotMockCallPlan{
                        .call_site_rva = instruction_rva,
                        .return_rva = instruction_rva + instruction->length,
                        .indirect_call = true,
                        .callee = observed_call->callee,
                    });
                    first_candidate = std::prev(plan.mock_calls.end());
                }
                if (first_candidate == plan.mock_calls.end())
                    return unsupported("An indirect CALL has no validated callsite-specific mock plan.");
                latest_call_plan_index = static_cast<std::size_t>(first_candidate - plan.mock_calls.begin());
                // CALLIND does not describe its return varnode or require an analyzed callee. The caller's observed
                // object pointer and exact callsite can establish mock-return provenance even when static P-code
                // omitted the volatile RAX output from its return-use summary.
                std::optional<PointerOrigin> mock_return_origin;
                if (dynamic_execution_ordered && observed_call != nullptr &&
                    observed_call->call_ordinal < plan.mock_return_memory.size()) {
                    // The imported API adapter validates external pointer-returning ABIs too, so an observed
                    // LocalAlloc-style result is a portable mock root even though its callee is outside this image.
                    if (observed_call->result &&
                        observed_call->result->kind == core::SnapshotValueKind::object_pointer) {
                        plan.mock_return_memory[observed_call->call_ordinal] = SnapshotMockReturnMemoryPlan{
                            .call_site_rva = instruction_rva,
                            .callee = observed_call->callee,
                        };
                        mock_return_origin = PointerOrigin{.mock_return_call_ordinal = observed_call->call_ordinal,
                                                           .execution_index = execution_index};
                    }
                }
                if (dynamic_mock_call_ordinal != std::numeric_limits<std::uint32_t>::max())
                    ++dynamic_mock_call_ordinal;
                // Calls preserve only Windows x64 nonvolatile GPR origins; caller-visible writes are attributed to
                // this exact mock boundary when later executed instructions read the affected bytes.
                std::erase_if(origins, [&](const auto& item) {
                    const auto& [space, offset, size] = item.first;
                    return space == "register" &&
                           (size != sizeof(std::uint64_t) || !is_windows_x64_nonvolatile_integer_register(offset));
                });
                // The call overwrites volatile registers, including RAX; install its proven return origin only
                // after invalidating caller-saved state so the new pointer fact survives the boundary.
                if (mock_return_origin)
                    origins.insert_or_assign(
                        PcodeStorageKey{"register", 0U, static_cast<std::uint32_t>(sizeof(std::uint64_t))},
                        *mock_return_origin);
                continue;
            }

            const bool is_proven_direct_tail_call = operation.opcode == core::PcodeOpcode::branch &&
                                                    instruction->flow.kind == core::FlowKind::branch &&
                                                    is_terminal_tail_boundary;
            if (operation.opcode == core::PcodeOpcode::call || is_proven_direct_tail_call) {
                if (!instruction->flow.target || instruction->key.address.offset < preferred_image_base)
                    return unsupported("A memory target has an unresolved direct-call or terminal tail-JMP boundary.");
                const auto call_site_rva = instruction->key.address.offset - preferred_image_base;
                if (instruction->flow.target->offset >= preferred_image_base &&
                    instruction->flow.target->offset - preferred_image_base == target.identity.relative_entry)
                    return unsupported("Recursive targets with memory effects cannot yet separate recursive local "
                                       "definitions from external mock effects.");
                const auto call_plan =
                    is_proven_direct_tail_call
                        ? tail_call_plan
                        : std::ranges::find(plan.mock_calls, call_site_rva, &SnapshotMockCallPlan::call_site_rva);
                if (call_plan == plan.mock_calls.end() || call_plan->tail_call != is_proven_direct_tail_call)
                    return unsupported("A direct call or terminal tail JMP in a memory target has no verified "
                                       "callsite plan.");
                const auto call_plan_index = static_cast<std::size_t>(call_plan - plan.mock_calls.begin());
                latest_call_plan_index = call_plan_index;
                const auto callee = std::ranges::find_if(target.call_targets, [&](const auto& candidate) {
                    return candidate.identity == call_plan->callee;
                });
                if (callee == target.call_targets.end())
                    return unsupported("A direct memory-target callee has no matching analyzed prototype.");
                auto normalized_callee = *callee;
                normalize_windows_x64_implicit_this(normalized_callee.signature, normalized_callee.parameter_types);
                const auto callee_abi = validate_scalar_callee_abi(target, normalized_callee);
                if (!callee_abi)
                    return unsupported("A direct memory-target callee has an invalid normalized positional ABI: " +
                                       callee_abi.error().message);
                if (callee_abi->parameter_sizes.empty() && normalized_callee.signature.parameters.empty()) {
                    // A missing static callee prototype does not prove a zero-argument call. Retain only positional
                    // pointers that already alias the caller's modeled object/global graph; the call remains checked
                    // against every value exposed by a recovered prototype, and unsupported gaps fail closed.
                    for (std::size_t ordinal = 0U; ordinal < 4U; ++ordinal) {
                        const auto location = locate_windows_x64_argument(
                            ordinal, false, static_cast<std::uint32_t>(sizeof(std::uint64_t)),
                            WindowsX64ArgumentBoundary::pre_call);
                        if (!location || location->kind != WindowsX64ArgumentLocationKind::integer_register)
                            continue;
                        const auto origin = origin_for(core::StorageLocation{
                            "register", location->register_space_offset, location->value_size});
                        if (!origin)
                            continue;
                        if (origin->module_global &&
                            std::ranges::none_of(plan.global_memory, [&](const SnapshotGlobalMemoryPlan& global) {
                                return origin->global_relative_address >= global.relative_address &&
                                       origin->global_relative_address - global.relative_address < global.object_size;
                            }))
                            continue;
                        const auto argument_ordinal = static_cast<std::uint32_t>(ordinal);
                        if (std::ranges::find(call_plan->pcode_proven_pointer_arguments, argument_ordinal) ==
                            call_plan->pcode_proven_pointer_arguments.end())
                            call_plan->pcode_proven_pointer_arguments.push_back(argument_ordinal);
                        if (std::ranges::none_of(prior_mock_pointer_origins, [&](const MockPointerOrigin& item) {
                                return item.call_plan_index == call_plan_index &&
                                       item.argument_index == argument_ordinal;
                            }))
                            prior_mock_pointer_origins.push_back(MockPointerOrigin{
                                .call_plan_index = call_plan_index,
                                .argument_index = argument_ordinal,
                                .origin = *origin,
                            });
                    }
                }
                for (std::size_t argument = 0U; argument < normalized_callee.parameter_types.size(); ++argument) {
                    const auto& type = normalized_callee.parameter_types[argument];
                    const bool typed_pointer = type.kind == core::DataTypeKind::pointer &&
                                               type.pointee_kind != core::DataTypeKind::function_definition;
                    const bool address_candidate =
                        type.size == sizeof(std::uint64_t) &&
                        (type.kind == core::DataTypeKind::unknown || type.kind == core::DataTypeKind::signed_integer ||
                         type.kind == core::DataTypeKind::unsigned_integer);
                    if (!typed_pointer && !address_candidate)
                        continue;
                    if (argument >= normalized_callee.signature.parameters.size())
                        return unsupported("A direct mock argument has no matching positional prototype entry.");
                    const auto& parameter_storage = normalized_callee.signature.parameters[argument].storage;
                    std::optional<PointerOrigin> origin;
                    if (parameter_storage.size() == 1U && parameter_storage.front().space.name() == "register") {
                        origin = origin_for(parameter_storage.front());
                    }
                    // PDB records often carry the exact pointer type while omitting its register storage. The
                    // validated positional callee ABI still identifies that Windows x64 slot, so prove provenance
                    // from the call-boundary location before rejecting the pointer.
                    if (!origin) {
                        const auto location = locate_windows_x64_argument(
                            argument, normalized_callee.parameter_types[argument].kind ==
                                          core::DataTypeKind::floating_point,
                            normalized_callee.parameter_types[argument].size,
                            WindowsX64ArgumentBoundary::pre_call);
                        if (location && location->kind == WindowsX64ArgumentLocationKind::integer_register) {
                            origin = origin_for(core::StorageLocation{
                                "register", location->register_space_offset, location->value_size});
                        } else if (location && location->kind == WindowsX64ArgumentLocationKind::stack_slot) {
                            const auto current_stack = stack_displacement_for(core::StorageLocation{
                                "register", 0x20U, static_cast<std::uint32_t>(sizeof(std::uint64_t))});
                            if (current_stack && location->stack_pointer_displacement <=
                                                     static_cast<std::uint64_t>(
                                                         std::numeric_limits<std::int64_t>::max())) {
                                const auto displacement =
                                    static_cast<std::int64_t>(location->stack_pointer_displacement);
                                if (*current_stack <= std::numeric_limits<std::int64_t>::max() - displacement) {
                                    const auto slot = stack_slot_pointer_origins.find(*current_stack + displacement);
                                    if (slot != stack_slot_pointer_origins.end())
                                        origin = slot->second;
                                }
                            }
                        }
                    }
                    if (!origin && typed_pointer)
                        return unsupported(std::format(
                            "Direct mock call at RVA 0x{:X} to '{}'+RVA 0x{:X} has pointer argument #{} "
                            "(type={}, width={}B, storage={}) without a p-code-proven caller-root origin; "
                            "tracked register roots={}, outgoing stack pointer origins={}.",
                            instruction_rva, normalized_callee.identity.module,
                            normalized_callee.identity.relative_entry, argument,
                            snapshot_type_kind_name(type.kind), type.size,
                            parameter_storage.size() == 1U
                                ? std::format("{}:{}+{}B", parameter_storage.front().space.name(),
                                              parameter_storage.front().offset, parameter_storage.front().size)
                                : std::string{"unresolved"},
                            origins.size(), stack_slot_pointer_origins.size()));
                    if (!origin)
                        continue;
                    if (address_candidate) {
                        // Width alone is ambiguous; only this exact call's value-flow into a proven caller root
                        // promotes an integer-shaped callee parameter to a pointer-backed mock argument.
                        const auto ordinal = static_cast<std::uint32_t>(argument);
                        if (std::ranges::find(call_plan->pcode_proven_pointer_arguments, ordinal) ==
                            call_plan->pcode_proven_pointer_arguments.end()) {
                            call_plan->pcode_proven_pointer_arguments.push_back(ordinal);
                            ++plan.inferred_pcode_mock_pointer_argument_count;
                        }
                    }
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
                // A normal direct call is still one ordered mock record, even when its return is not a pointer.
                // Tail transfers have no subsequent caller instructions and do not consume a returning ordinal.
                if (dynamic_execution_ordered && !is_proven_direct_tail_call &&
                    dynamic_mock_call_ordinal != std::numeric_limits<std::uint32_t>::max())
                    ++dynamic_mock_call_ordinal;
            }

            if (is_load || is_store) {
                const auto expected_input_count = is_load ? 1U : 2U;
                if (operation.inputs.size() != expected_input_count || !operation.memory_space ||
                    operation.memory_space->name() != "ram")
                    return unsupported("A memory operation has an unresolved address, width, or non-process memory "
                                       "space.");
                auto origin = origin_for(operation.inputs.front());
                const auto width =
                    is_load ? (operation.output ? operation.output->size : 0U) : operation.inputs.back().size;
                if (dynamic_observation != nullptr && origin && !origin->module_global &&
                    origin->pointer_path.empty() && !origin->mock_return_call_ordinal &&
                    origin->argument_index < pointer_root_addresses.size()) {
                    const auto observed_access = std::ranges::find_if(
                        dynamic_observation->memory_accesses, [&](const SnapshotPcodeMemoryAccess& candidate) {
                            return candidate.operation_index == operation.sequence_index &&
                                   candidate.kind == (is_load ? SnapshotPcodeAccessKind::read
                                                              : SnapshotPcodeAccessKind::write);
                        });
                    const auto root_address = pointer_root_addresses[origin->argument_index];
                    if (observed_access != dynamic_observation->memory_accesses.end() && width != 0U &&
                        observed_access->bytes.size() == width && root_address != 0U &&
                        observed_access->address >= root_address) {
                        const auto observed_offset = observed_access->address - root_address;
                        if (observed_offset <= maximum_object_extent - width) {
                            // Each executed access is independently bounded, so an unparameterized loop register
                            // still selects only the portable bytes touched in this recorded invocation.
                            origin->offset = observed_offset;
                            origin->dynamic_offset.reset();
                        }
                    }
                }
                if (incoming_stack_parameter) {
                    const auto ordinal = *incoming_stack_parameter;
                    if (!is_load || operation.output == std::nullopt || width != plan.parameter_sizes[ordinal])
                        return unsupported("An incoming stack argument is not read as one complete positional ABI "
                                           "value (ordinal " +
                                           std::to_string(ordinal) + ").");
                    // The argument bytes are captured at function entry. This stack read only loads the pointer or
                    // scalar into a register; it must not become a target-owned local or object-graph range.
                    const PcodeStorageKey output_key{operation.output->space.name(), operation.output->offset,
                                                     operation.output->size};
                    const auto& type = target.parameter_types[ordinal];
                    if (plan.pointer_pointee_sizes[ordinal] != 0U) {
                        origins.insert_or_assign(output_key, PointerOrigin{.argument_index = ordinal});
                    } else if ((type.kind == core::DataTypeKind::signed_integer ||
                                type.kind == core::DataTypeKind::unsigned_integer ||
                                type.kind == core::DataTypeKind::enumeration ||
                                (type.kind == core::DataTypeKind::unknown && type.size > 0U &&
                                 type.size == plan.parameter_sizes[ordinal])) &&
                               !plan.parameter_floating_point[ordinal]) {
                        scalar_index_origins.insert_or_assign(
                            output_key, SnapshotDynamicOffsetPlan{.parameter_index = ordinal,
                                                                  .scale = 1U,
                                                                  .displacement = 0,
                                                                  .parameter_size = plan.parameter_sizes[ordinal],
                                                                  .signed_parameter =
                                                                      type.kind == core::DataTypeKind::signed_integer});
                    }
                    continue;
                }
                if (stack_memory_displacement) {
                    // The original machine frame is not part of the isolated C++ test input. Record only this exact
                    // Low-P-code-proven stack interval so replay can distinguish private frame traffic from an
                    // unmodeled heap or global access without accepting arbitrary stack-looking addresses.
                    if (width != 0U && width <= std::numeric_limits<std::uint32_t>::max() &&
                        std::ranges::none_of(plan.stack_memory_ranges, [&](const auto& range) {
                            return range.entry_stack_displacement == *stack_memory_displacement && range.size == width;
                        }))
                        plan.stack_memory_ranges.push_back({.entry_stack_displacement = *stack_memory_displacement,
                                                            .size = static_cast<std::uint32_t>(width)});
                    if (is_store) {
                        const auto stored_origin = origin_for(operation.inputs.back());
                        if (stored_origin)
                            stack_slot_pointer_origins.insert_or_assign(*stack_memory_displacement, *stored_origin);
                        else
                            stack_slot_pointer_origins.erase(*stack_memory_displacement);
                    } else if (operation.output) {
                        const auto spilled_origin = stack_slot_pointer_origins.find(*stack_memory_displacement);
                        if (spilled_origin != stack_slot_pointer_origins.end())
                            origins.insert_or_assign(PcodeStorageKey{operation.output->space.name(),
                                                                     operation.output->offset, operation.output->size},
                                                     spilled_origin->second);
                    }
                    // Stack locals stay private; retaining only a pointer's provenance lets later calls remain rooted.
                    continue;
                }
                // Typed pointers, proven integer roots, and bounded globals share the memory-width validation below.
                const bool supported_memory_root =
                    origin &&
                    (origin->module_global || (origin->argument_index < plan.pointer_pointee_sizes.size() &&
                                               (plan.pointer_pointee_sizes[origin->argument_index] != 0U ||
                                                (origin->argument_index < plan.opaque_pointer_root_arguments.size() &&
                                                 plan.opaque_pointer_root_arguments[origin->argument_index]))));
                const bool mock_return_root = origin && origin->mock_return_call_ordinal.has_value();
                if ((!supported_memory_root && !mock_return_root) || width == 0U || width > 8U) {
                    // When a compound effective address loses provenance, show whether its base or index lacks a
                    // proof so root metadata can be fixed without weakening the memory safety gate.
                    std::string address_proof_context;
                    const auto effective_address = operation.inputs.front();
                    // The failing memory operand is normally produced by an earlier address arithmetic operation.
                    const auto address_producer = std::ranges::find_if(
                        instruction->pcode.operations, [&](const core::PcodeOp& candidate) {
                            return candidate.output &&
                                   candidate.output->space.name() == effective_address.space.name() &&
                                   candidate.output->offset == effective_address.offset &&
                                   candidate.output->size == effective_address.size;
                        });
                    if (address_producer != instruction->pcode.operations.end() &&
                        address_producer->opcode == core::PcodeOpcode::int_add &&
                        address_producer->inputs.size() == 2U) {
                        /// Formats one varnode with enough identity to compare it against the proof's provenance maps.
                        /// @param storage Effective-address operand being summarized.
                        /// @return Address space, byte offset, and width for the diagnostic.
                        const auto describe_location = [](const core::StorageLocation& storage) {
                            return std::format("{}[0x{:x}]/{}B", storage.space.name(), storage.offset,
                                               storage.size);
                        };
                        /// Describes a proven pointer root without exposing a trace-process absolute address.
                        /// @param storage Operand whose pointer origin is being reported.
                        /// @return Stable argument/global identity and object-relative displacement, or `unproven`.
                        const auto describe_root = [&](const core::StorageLocation& storage) {
                            const auto root = origin_for(storage);
                            if (!root)
                                return std::string{"unproven"};
                            return root->module_global
                                       ? std::format("module-global RVA 0x{:x} +0x{:x}",
                                                     root->global_relative_address, root->offset)
                                       : std::format("argument #{} +0x{:x}", root->argument_index, root->offset);
                        };
                        /// Summarizes only an index expression already accepted by the bounded scalar proof.
                        /// @param storage Operand whose dynamic-index provenance is being reported.
                        /// @return Parameter, scale, adjustment, and modulo bound, or `unproven`.
                    const auto describe_index = [&](const core::StorageLocation& storage) {
                        const auto index = scalar_index_for(storage);
                        if (!index)
                            return std::string{"unproven"};
                        return std::format("parameter #{} * {} + {} (modulo parameter #{})",
                                               index->parameter_index, index->scale, index->displacement,
                                               index->modulo_parameter_index
                                                   ? std::to_string(*index->modulo_parameter_index)
                                                   : std::string{"none"});
                    };
                    // ABI and live-root details distinguish a missing entry prototype from provenance lost later.
                    std::string parameter_proof_context;
                    if (target.function.signature) {
                        const auto parameter_count = std::min(target.parameter_types.size(),
                                                              target.function.signature->parameters.size());
                        for (std::size_t ordinal = 0U; ordinal < parameter_count && ordinal < 8U; ++ordinal) {
                            const auto& parameter = target.function.signature->parameters[ordinal];
                            if (parameter.storage.size() != 1U)
                                continue;
                            const auto& storage = parameter.storage.front();
                            const PcodeStorageKey parameter_key{storage.space.name(), storage.offset, storage.size};
                            if (!parameter_proof_context.empty())
                                parameter_proof_context += "; ";
                            parameter_proof_context += std::format(
                                "arg#{} kind={} width={} at {} root-now={} pcode-address={} fixed-address={} "
                                "variable-base={} pointee-width={} opaque-root={}",
                                ordinal, static_cast<unsigned int>(target.parameter_types[ordinal].kind),
                                target.parameter_types[ordinal].size, describe_location(storage),
                                describe_root(storage), address_facts.address_values.contains(parameter_key),
                                address_facts.fixed_offset_address_values.contains(parameter_key),
                                address_facts.variable_offset_base_values.contains(parameter_key),
                                ordinal < plan.pointer_pointee_sizes.size() ? plan.pointer_pointee_sizes[ordinal] : 0U,
                                ordinal < plan.opaque_pointer_root_arguments.size() &&
                                    plan.opaque_pointer_root_arguments[ordinal]);
                        }
                    }
                    std::string live_register_origins;
                    for (const auto& [key, root] : origins) {
                        const auto& [space, offset, size] = key;
                        if (space != "register" || size != sizeof(std::uint64_t))
                            continue;
                        if (!live_register_origins.empty())
                            live_register_origins += ", ";
                        live_register_origins += std::format("register[0x{:x}]/{}B=argument#{}{}", offset, size,
                                                             root.argument_index,
                                                             root.module_global ? " (global)" : "");
                    }
                    const auto& base = address_producer->inputs[0];
                    const auto& displacement = address_producer->inputs[1];
                    address_proof_context = std::format(
                        " Effective-address INT_ADD inputs: {} root={}, {} index={}. ABI parameter proof: {}. "
                        "Live register roots: {}.",
                        describe_location(base), describe_root(base), describe_location(displacement),
                        describe_index(displacement), parameter_proof_context.empty() ? "none" : parameter_proof_context,
                        live_register_origins.empty() ? "none" : live_register_origins);
                }
                    // Direct-register accesses bypass the INT_ADD-only context above, so expose the same bounded
                    // ABI evidence when a root was lost before a plain LOAD/STORE operand.
                    if (address_proof_context.empty()) {
                        const auto root = origin_for(effective_address);
                        std::string parameter_context;
                        std::string register_roots;
                        if (target.function.signature) {
                            const auto parameter_count = std::min(target.parameter_types.size(),
                                                                  target.function.signature->parameters.size());
                            for (std::size_t ordinal = 0U; ordinal < parameter_count && ordinal < 8U; ++ordinal) {
                                const auto& parameter = target.function.signature->parameters[ordinal];
                                if (parameter.storage.size() != 1U)
                                    continue;
                                const auto& storage = parameter.storage.front();
                                if (!parameter_context.empty())
                                    parameter_context += "; ";
                                parameter_context += std::format(
                                    "arg#{} kind={} width={} storage={}[0x{:x}]/{}B pointee-width={} opaque-root={}",
                                    ordinal, static_cast<unsigned int>(target.parameter_types[ordinal].kind),
                                    target.parameter_types[ordinal].size, storage.space.name(), storage.offset,
                                    storage.size,
                                    ordinal < plan.pointer_pointee_sizes.size() ? plan.pointer_pointee_sizes[ordinal]
                                                                                : 0U,
                                    ordinal < plan.opaque_pointer_root_arguments.size() &&
                                        plan.opaque_pointer_root_arguments[ordinal]);
                            }
                        }
                        for (const auto& [key, register_root] : origins) {
                            const auto& [space, offset, size] = key;
                            if (space != "register" || size != sizeof(std::uint64_t))
                                continue;
                            if (!register_roots.empty())
                                register_roots += ", ";
                            register_roots += std::format("[0x{:x}]=argument#{}+0x{:x}", offset,
                                                          register_root.argument_index, register_root.offset);
                        }
                        std::string pcode_summary;
                        for (const auto& candidate : instruction->pcode.operations) {
                            if (!pcode_summary.empty())
                                pcode_summary += "; ";
                            pcode_summary += core::pcode_opcode_name(candidate.opcode);
                            pcode_summary += "(";
                            for (std::size_t index = 0U; index < candidate.inputs.size(); ++index) {
                                if (index != 0U)
                                    pcode_summary += ",";
                                const auto& input = candidate.inputs[index];
                                pcode_summary += std::format("{}[0x{:x}]/{}B", input.space.name(), input.offset,
                                                             input.size);
                            }
                            if (candidate.output)
                                pcode_summary += std::format("->{}[0x{:x}]/{}B", candidate.output->space.name(),
                                                             candidate.output->offset, candidate.output->size);
                            pcode_summary += ")";
                        }
                        address_proof_context = std::format(
                            " Direct effective-address root-now={} pcode-address={} ABI parameter proof: {}; "
                            "live register roots: {}; instruction p-code: {}.",
                            root ? std::format("argument #{} +0x{:x}", root->argument_index, root->offset)
                                 : std::string{"unproven"},
                            snapshot_pcode_address_contains(address_facts, instruction->key.address.offset,
                                                            effective_address),
                            parameter_context.empty() ? "none" : parameter_context,
                            register_roots.empty() ? "none" : register_roots,
                            pcode_summary.empty() ? "none" : pcode_summary);
                    }
                    std::string return_context;
                    if (dynamic_execution_ordered && dynamic_mock_call_ordinal != 0U &&
                        dynamic_mock_call_ordinal <= observed_mock_calls.size()) {
                        const auto call_ordinal = dynamic_mock_call_ordinal - 1U;
                        const auto& call = observed_mock_calls[call_ordinal];
                        const auto has_root = call_ordinal < plan.mock_return_memory.size() &&
                                              plan.mock_return_memory[call_ordinal].call_site_rva != 0U;
                        const auto result_kind =
                            !call.result                                                   ? "missing"
                            : call.result->kind == core::SnapshotValueKind::scalar         ? "scalar"
                            : call.result->kind == core::SnapshotValueKind::null_pointer   ? "null_pointer"
                            : call.result->kind == core::SnapshotValueKind::object_pointer ? "object_pointer"
                                                                                           : "opaque_bytes";
                        return_context = std::format(
                            " Last observed mock call #{} returned {} '{}' ({} inline bytes); its caller-side "
                            "mock-return pointer root is {}.",
                            call_ordinal, result_kind, call.result ? call.result->type_fingerprint : "unknown",
                            call.result ? call.result->bytes.size() : 0U, has_root ? "registered" : "not registered");
                    }
                    return unsupported(std::format(
                        "A load or store is not rooted in a resolved pointer, a p-code-proven positional address "
                        "value, or a direct module-global address (instruction 0x{:X}, address space '{}', "
                        "offset 0x{:X}, width {}.{}{}",
                        instruction->key.address.offset, operation.inputs.front().space.name(),
                        operation.inputs.front().offset, width, address_proof_context, return_context));
                }
                if (origin->offset > maximum_object_extent || width > maximum_object_extent - origin->offset)
                    return unsupported("A pointer access exceeds the bounded 64 KiB per-object snapshot extent.");
                if (origin->module_global && (origin->global_relative_address >= module_size ||
                                              origin->offset > module_size - origin->global_relative_address ||
                                              width > module_size - origin->global_relative_address - origin->offset))
                    return unsupported("A direct global access extends beyond the loaded module image.");
                const PcodeStorageKey loaded_value_key =
                    operation.output ? PcodeStorageKey{operation.output->space.name(), operation.output->offset,
                                                       operation.output->size}
                                     : PcodeStorageKey{};
                const auto stored_pointer_origin = is_store ? origin_for(operation.inputs.back()) : std::nullopt;
                // Loads identify existing pointer fields; a pointer-proven store also identifies an output-only slot
                // whose entry value was never read, so replay can normalize its new edge instead of serializing an
                // address from the original process.
                const bool pointer_edge =
                    width == target.pointer_width / 8U &&
                    ((is_load && operation.output &&
                      (snapshot_pcode_address_contains(address_facts, instruction->key.address.offset,
                                                       *operation.output) ||
                       indirect_dispatch_targets.contains(loaded_value_key))) ||
                     (is_store && stored_pointer_origin.has_value()));
                if (is_store && pointer_edge && stored_pointer_origin) {
                    // Only a pointer value with proven object provenance may extend this graph; raw address-shaped
                    // integers remain ordinary bytes and cannot create arena edges.
                    dynamic_pointer_slot_origins.insert_or_assign(dynamic_pointer_slot_key(*origin),
                                                                   *stored_pointer_origin);
                }
                // A function pointer read from an argument/global object is portable state and must be relocated.
                // A callback spilled to the target's private stack is recreated by the replacement's own locals.
                if (pointer_edge && (supported_memory_root || mock_return_root))
                    if (const auto sites = indirect_call_sites_by_target.find(loaded_value_key);
                        sites != indirect_call_sites_by_target.end())
                        portable_indirect_call_sites.insert(sites->second.begin(), sites->second.end());
                // Loads that feed CALLIND remain rooted in their containing object. Mark their values as pointer
                // edges so vtable pointers become captured objects and executable slots are relocated separately.
                if (origin->dynamic_offset && !origin->pointer_path.empty())
                    return unsupported("Dynamic indexes below a nested pointer field cannot yet be represented as a "
                                       "stable pointer-edge path.");
                // Captured entry arguments resolve the selected slot during materialization, allowing the runtime
                // to relocate that exact executable pointer without guessing table identity.
                const SnapshotPointerRoute route{.pointer_path = origin->pointer_path,
                                                 .dynamic_offset = origin->dynamic_offset};
                const auto written_pointer_origin = is_load && pointer_edge && origin
                    ? dynamic_pointer_slot_origins.find(dynamic_pointer_slot_key(*origin))
                    : dynamic_pointer_slot_origins.end();
                if (mock_return_root && (!dynamic_execution_ordered ||
                                         *origin->mock_return_call_ordinal >= plan.mock_return_memory.size() ||
                                         !origin->pointer_path.empty()))
                    return unsupported("A mock-return pointer is used outside its observed invocation or through an "
                                       "unmodeled nested pointer edge.");
                auto& bytes = mock_return_root
                                  ? accessed_mock_returns[*origin->mock_return_call_ordinal][route]
                                  : (origin->module_global ? accessed_globals[origin->global_relative_address][route]
                                                           : accessed[origin->argument_index][route]);
                for (std::uint64_t offset = origin->offset; offset < origin->offset + width; ++offset) {
                    auto& state = bytes[offset];
                    if (is_load && pointer_edge && state.written) {
                        if (written_pointer_origin == dynamic_pointer_slot_origins.end())
                            return unsupported("The target loads a locally written pointer field whose value has no "
                                               "p-code-proven object origin.");
                        dynamic_pointer_load_origin = written_pointer_origin->second;
                    }
                    // Pointer-slot writes are compared as normalized final edges; serializing their raw bytes would
                    // preserve trace-process addresses and would make otherwise portable retargeting unsound.
                    if (pointer_edge)
                        state.pointer_edge = true;
                    if (pointer_edge && offset == origin->offset)
                        state.pointer_edge_start = true;
                    if (is_load && !pointer_edge) {
                        if (mock_return_root) {
                            // The bytes are produced by the mock before the caller resumes, so they belong to the
                            // call's return effect and must not be sampled as target-entry memory.
                            if (!state.written)
                                state.input = true;
                            continue;
                        }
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
                            // A mock may be the first observer of caller-owned bytes because it rewrites them before
                            // the target reads again; retain their target-entry state for a portable in-place test.
                            if (!state.written)
                                state.input = true;
                            const auto effect_offset = origin->offset - mock_origin->origin.offset;
                            const SnapshotPointerRoute effect_route{.dynamic_offset = origin->dynamic_offset};
                            mock_effect_bytes[mock_origin->call_plan_index][mock_origin->argument_index][effect_route]
                                             [effect_offset + (offset - origin->offset)] =
                                                 ByteState{.input = false, .output = true};
                        } else if (latest_call_plan_index && !target_redefined_after_latest_call &&
                                   origin->module_global) {
                            // Global buffers obey the same in-place boundary contract as pointer arguments: preserve
                            // their entry bytes even when the first target read follows the external call.
                            if (!state.written)
                                state.input = true;
                            const SnapshotPointerRoute effect_route{.pointer_path = origin->pointer_path,
                                                                    .dynamic_offset = origin->dynamic_offset};
                            mock_global_effect_bytes[*latest_call_plan_index][origin->global_relative_address]
                                                    [effect_route][offset] = ByteState{.input = false, .output = true};
                        } else if (latest_call_plan_index && !target_redefined_after_latest_call && !state.written) {
                            // Preserve fail-closed behavior, but expose the precise missing alias proof instead of
                            // making an uninitialized post-call read look like a generic unsupported memory access.
                            const auto& call = plan.mock_calls[*latest_call_plan_index];
                            const auto callee = std::ranges::find_if(target.call_targets, [&](const auto& candidate) {
                                return candidate.identity == call.callee;
                            });
                            const auto call_address = preferred_image_base + call.call_site_rva;
                            std::string parameter_details = "unavailable";
                            if (callee != target.call_targets.end()) {
                                parameter_details = "[";
                                const auto parameter_count = std::min<std::size_t>(callee->parameter_types.size(), 4U);
                                for (std::size_t ordinal = 0U; ordinal < parameter_count; ++ordinal) {
                                    if (ordinal != 0U)
                                        parameter_details += ",";
                                    const auto& parameter = callee->signature.parameters[ordinal];
                                    const auto type_name = parameter.type.empty() ? "missing" : parameter.type.value();
                                    parameter_details +=
                                        std::format("#{}{{kind={},width={}B,type='{}',storage=", ordinal,
                                                    snapshot_type_kind_name(callee->parameter_types[ordinal].kind),
                                                    callee->parameter_types[ordinal].size, type_name);
                                    if (parameter.storage.empty()) {
                                        parameter_details += "none";
                                    } else {
                                        for (std::size_t storage_index = 0U; storage_index < parameter.storage.size();
                                             ++storage_index) {
                                            if (storage_index != 0U)
                                                parameter_details += ",";
                                            const auto& storage = parameter.storage[storage_index];
                                            parameter_details += std::format("{}[0x{:x}]/{}B", storage.space.name(),
                                                                             storage.offset, storage.size);
                                        }
                                    }
                                    parameter_details += "}";
                                }
                                if (parameter_count < callee->parameter_types.size())
                                    parameter_details += ",...";
                                parameter_details += "]";
                            }
                            const auto root_details =
                                origin->module_global
                                    ? std::format("module-global RVA 0x{:x}", origin->global_relative_address)
                                    : std::format("function argument #{}", origin->argument_index);
                            return unsupported(std::format(
                                "Caller LOAD at 0x{:x} reads {}B from p-code address {}[0x{:x}]/{}B rooted at {} "
                                "+0x{:x} after CALL 0x{:x}/RVA 0x{:x} to '{}' (RVA 0x{:x}); no callee argument "
                                "was proven to alias that root. Callee parameter ABI: {}. The read is ambiguous "
                                "because the snapshot cannot assign the observed bytes to this call's mock effect.",
                                instruction->key.address.offset, width, operation.inputs.front().space.name(),
                                operation.inputs.front().offset, operation.inputs.front().size, root_details,
                                origin->offset, call_address, call.call_site_rva,
                                callee == target.call_targets.end() ? "unknown" : callee->identity.module,
                                call.callee.relative_entry, parameter_details));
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
            const bool trace_scalar_transfer =
                operation.opcode == core::PcodeOpcode::int_xor || operation.opcode == core::PcodeOpcode::int_zext ||
                operation.opcode == core::PcodeOpcode::int_left || operation.opcode == core::PcodeOpcode::int_or ||
                operation.opcode == core::PcodeOpcode::int_rem || operation.opcode == core::PcodeOpcode::subpiece ||
                operation.opcode == core::PcodeOpcode::int_mult;
            std::string scalar_transfer_event;
            if (trace_scalar_transfer) {
                scalar_transfer_event = core::pcode_opcode_name(operation.opcode);
                for (const auto& input : operation.inputs) {
                    scalar_transfer_event += std::format(" [{}[0x{:X}]/{}B", input.space.name(), input.offset,
                                                         input.size);
                    if (is_known_zero(input))
                        scalar_transfer_event += ",zero";
                    if (const auto index = scalar_index_for(input)) {
                        scalar_transfer_event += std::format(",arg#{}*{}+{}", index->parameter_index, index->scale,
                                                             index->displacement);
                        if (index->modulo_parameter_index)
                            scalar_transfer_event += std::format("%arg#{}", *index->modulo_parameter_index);
                    }
                    scalar_transfer_event += "]";
                }
            }
            std::optional<SnapshotDynamicOffsetPlan> scalar_index_propagated;
            if ((operation.opcode == core::PcodeOpcode::copy || operation.opcode == core::PcodeOpcode::cast ||
                 operation.opcode == core::PcodeOpcode::int_zext || operation.opcode == core::PcodeOpcode::int_sext) &&
                operation.inputs.size() == 1U) {
                scalar_index_propagated = scalar_index_for(operation.inputs.front());
            } else if (operation.opcode == core::PcodeOpcode::piece && operation.inputs.size() == 2U &&
                       is_known_zero(operation.inputs.front()) && operation.output->size <= sizeof(std::uint64_t) &&
                       static_cast<std::uint64_t>(operation.inputs[0].size) + operation.inputs[1].size ==
                           operation.output->size) {
                // DIV's EDX:EAX dividend is the original unsigned argument only when its high half is proven zero.
                const auto low_half = scalar_index_for(operation.inputs[1]);
                if (low_half && !low_half->signed_parameter && low_half->parameter_size <= operation.inputs[1].size)
                    scalar_index_propagated = *low_half;
            } else if (operation.opcode == core::PcodeOpcode::int_or && operation.inputs.size() == 2U) {
                // Sleigh can combine a zero-extended high dividend with EAX using OR instead of a PIECE operation.
                if (is_known_zero(operation.inputs[0]))
                    scalar_index_propagated = scalar_index_for(operation.inputs[1]);
                else if (is_known_zero(operation.inputs[1]))
                    scalar_index_propagated = scalar_index_for(operation.inputs[0]);
            } else if (operation.opcode == core::PcodeOpcode::int_rem && operation.inputs.size() == 2U) {
                const auto numerator = scalar_index_for(operation.inputs[0]);
                const auto divisor = scalar_index_for(operation.inputs[1]);
                if (numerator && divisor && !numerator->signed_parameter && !divisor->signed_parameter &&
                    numerator->scale == 1U && numerator->displacement == 0 && !numerator->bitwise_and_mask &&
                    !numerator->modulo_parameter_index && divisor->scale == 1U && divisor->displacement == 0 &&
                    !divisor->bitwise_and_mask && !divisor->modulo_parameter_index) {
                    // Preserve only exact unsigned parameter remainder; composite or signed division needs a richer
                    // expression model and must not be mistaken for an affine array index.
                    auto bounded = *numerator;
                    bounded.modulo_parameter_index = divisor->parameter_index;
                    bounded.modulo_parameter_size = divisor->parameter_size;
                    scalar_index_propagated = std::move(bounded);
                }
            } else if (operation.opcode == core::PcodeOpcode::subpiece && operation.inputs.size() == 2U &&
                       operation.inputs[1].space.name() == "const" && operation.inputs[1].offset == 0U) {
                const auto remainder = scalar_index_for(operation.inputs.front());
                if (remainder && remainder->modulo_parameter_index &&
                    remainder->modulo_parameter_size <= operation.output->size)
                    scalar_index_propagated = *remainder;
            } else if (operation.opcode == core::PcodeOpcode::int_mult && operation.inputs.size() == 2U &&
                       scalar_index_for(operation.inputs[0]) && scalar_index_for(operation.inputs[1])) {
                const auto left = scalar_index_for(operation.inputs[0]);
                const auto right = scalar_index_for(operation.inputs[1]);
                const auto is_plain_unsigned_scale = [](const SnapshotDynamicOffsetPlan& expression) {
                    return !expression.signed_parameter && expression.scale == 1U &&
                           expression.displacement == 0 && !expression.bitwise_and_mask &&
                           !expression.modulo_parameter_index && !expression.scale_parameter_index;
                };
                // Preserve count-times-element-size products only when one side is an untransformed unsigned scalar;
                // arbitrary products would need a richer expression language and could not bound an object safely.
                if (left && right && left->parameter_index != right->parameter_index &&
                    !left->scale_parameter_index && is_plain_unsigned_scale(*right)) {
                    auto product = *left;
                    product.scale_parameter_index = right->parameter_index;
                    product.scale_parameter_size = right->parameter_size;
                    scalar_index_propagated = std::move(product);
                } else if (left && right && left->parameter_index != right->parameter_index &&
                           !right->scale_parameter_index && is_plain_unsigned_scale(*left)) {
                    auto product = *right;
                    product.scale_parameter_index = left->parameter_index;
                    product.scale_parameter_size = left->parameter_size;
                    scalar_index_propagated = std::move(product);
                }
            } else if ((operation.opcode == core::PcodeOpcode::int_add ||
                        operation.opcode == core::PcodeOpcode::int_sub ||
                        operation.opcode == core::PcodeOpcode::int_mult ||
                        operation.opcode == core::PcodeOpcode::int_left ||
                        operation.opcode == core::PcodeOpcode::int_and) &&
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
                    } else if (operation.opcode == core::PcodeOpcode::int_and && adjusted.scale == 1U &&
                               adjusted.displacement == 0 && !adjusted.bitwise_and_mask &&
                               !adjusted.modulo_parameter_index) {
                        // A constant mask is an exact bounded index transform; arbitrary bitwise arithmetic is not.
                        adjusted.bitwise_and_mask = constant.offset;
                        scalar_index_propagated = adjusted;
                    }
                    break;
                }
            }

            std::optional<PointerOrigin> propagated;
            bool same_root_pointer_difference{};
            if ((operation.opcode == core::PcodeOpcode::copy || operation.opcode == core::PcodeOpcode::cast ||
                 operation.opcode == core::PcodeOpcode::int_zext || operation.opcode == core::PcodeOpcode::int_sext) &&
                operation.inputs.size() == 1U) {
                propagated = origin_for(operation.inputs.front());
            } else if (operation.opcode == core::PcodeOpcode::int_mult && operation.inputs.size() == 2U &&
                       operation.output && operation.output->size == target.pointer_width / 8U) {
                // Some LEA decoders emit `pointer * 1` before adding an element width; preserve only that identity.
                for (std::size_t pointer_operand = 0U; pointer_operand < 2U; ++pointer_operand) {
                    const auto& pointer = operation.inputs[pointer_operand];
                    const auto& multiplier = operation.inputs[1U - pointer_operand];
                    if (multiplier.space.name() != "const" || multiplier.offset != 1U)
                        continue;
                    propagated = origin_for(pointer);
                    if (propagated)
                        break;
                }
            } else if (operation.opcode == core::PcodeOpcode::load && operation.inputs.size() == 1U &&
                       operation.output && operation.output->size == target.pointer_width / 8U &&
                       snapshot_pcode_address_contains(address_facts, instruction->key.address.offset,
                                                       *operation.output)) {
                const auto base = origin_for(operation.inputs.front());
                if (base && base->offset <= maximum_object_extent && base->pointer_path.size() < 16U) {
                    propagated = *base;
                    propagated->pointer_path.push_back(base->offset);
                    propagated->offset = 0U;
                }
            } else if ((operation.opcode == core::PcodeOpcode::int_add ||
                        operation.opcode == core::PcodeOpcode::int_sub ||
                        operation.opcode == core::PcodeOpcode::ptrsub ||
                        operation.opcode == core::PcodeOpcode::ptradd) &&
                       (operation.inputs.size() == 2U ||
                        (operation.opcode == core::PcodeOpcode::ptradd && operation.inputs.size() == 3U))) {
                std::array<std::optional<PointerOrigin>, 3U> input_origins{};
                for (std::size_t index = 0U; index < operation.inputs.size(); ++index)
                    if (operation.inputs[index].space.name() != "const")
                        input_origins[index] = origin_for(operation.inputs[index]);
                const auto rooted_operand_count = static_cast<std::size_t>(
                    std::ranges::count_if(input_origins, [](const auto& candidate) { return candidate.has_value(); }));
                const auto& left_root = input_origins[0U];
                const auto& right_root = input_origins[1U];
                same_root_pointer_difference =
                    operation.opcode == core::PcodeOpcode::int_sub && rooted_operand_count == 2U && left_root &&
                    right_root && left_root->argument_index == right_root->argument_index &&
                    left_root->module_global == right_root->module_global &&
                    left_root->global_relative_address == right_root->global_relative_address &&
                    left_root->pointer_path == right_root->pointer_path &&
                    left_root->mock_return_call_ordinal == right_root->mock_return_call_ordinal;
                // Subtracting two interior pointers from the same root produces a scalar distance, as in qsort's
                // end-minus-begin count calculation; it must not inherit either pointer origin.
                if (rooted_operand_count > 1U && operation.output->size == target.pointer_width / 8U &&
                    snapshot_pcode_address_contains(address_facts, instruction->key.address.offset,
                                                    *operation.output) &&
                    !same_root_pointer_difference)
                    return unsupported(std::format(
                        "P-code {} combines multiple proven pointer roots at instruction 0x{:X}; the dynamic join is "
                        "ambiguous.",
                        core::pcode_opcode_name(operation.opcode), instruction->key.address.offset));

                if (operation.opcode == core::PcodeOpcode::ptradd || operation.opcode == core::PcodeOpcode::ptrsub) {
                    const bool rooted_pointer = input_origins[0].has_value();
                    const auto require_constant = [&](std::size_t index) {
                        return index < operation.inputs.size() && operation.inputs[index].space.name() == "const";
                    };
                    if (rooted_pointer &&
                        (operation.opcode == core::PcodeOpcode::ptrsub
                             ? require_constant(1U)
                             : operation.inputs.size() == 3U && require_constant(1U) && require_constant(2U))) {
                        const auto amount = operation.inputs[1U].offset;
                        const auto scale = operation.opcode == core::PcodeOpcode::ptradd ? operation.inputs[2U].offset
                                                                                         : std::uint64_t{1U};
                        const auto adjusted_offset = checked_snapshot_pointer_offset(
                            input_origins[0]->offset, amount, scale, false, maximum_object_extent);
                        if (!adjusted_offset)
                            return unsupported(std::format(
                                "P-code {} at instruction 0x{:X} has an invalid proven-root displacement: {}",
                                core::pcode_opcode_name(operation.opcode), instruction->key.address.offset,
                                adjusted_offset.error()));
                        propagated = *input_origins[0];
                        propagated->offset = *adjusted_offset;
                    }
                } else {
                    for (std::size_t root_operand = 0U; root_operand < 2U; ++root_operand) {
                        const auto root = input_origins[root_operand];
                        const auto& constant = operation.inputs[1U - root_operand];
                        if (!root)
                            continue;
                        if ((constant.space.name() == "const" || operation.opcode == core::PcodeOpcode::ptrsub) &&
                            !(root_operand == 1U && operation.opcode == core::PcodeOpcode::int_sub)) {
                            auto adjusted = *root;
                            if (root->dynamic_offset) {
                                if (constant.offset >
                                    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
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
                            } else if (operation.opcode == core::PcodeOpcode::ptrsub ||
                                       operation.opcode == core::PcodeOpcode::int_add ||
                                       operation.opcode == core::PcodeOpcode::int_sub) {
                                const bool subtract = operation.opcode == core::PcodeOpcode::int_sub;
                                const auto adjusted_offset = checked_snapshot_pointer_offset(
                                    root->offset, constant.offset, 1U, subtract, maximum_object_extent);
                                if (!adjusted_offset)
                                    return unsupported(std::format(
                                        "P-code {} at instruction 0x{:X} has an invalid proven-root displacement: {}",
                                        core::pcode_opcode_name(operation.opcode), instruction->key.address.offset,
                                        adjusted_offset.error()));
                                adjusted.offset = *adjusted_offset;
                                propagated = std::move(adjusted);
                            }
                        } else if (operation.opcode == core::PcodeOpcode::int_sub && root_operand == 0U &&
                                   dynamic_execution_ordered && scalar_index_for(constant)) {
                            // Preserve the argument root through a path-specific negative index; the later concrete
                            // LOAD or STORE observation resolves its exact nonnegative object-relative offset.
                            propagated = *root;
                        } else if (operation.opcode == core::PcodeOpcode::int_add) {
                            const auto dynamic = scalar_index_for(operation.inputs[1U - root_operand]);
                            if (dynamic) {
                                auto adjusted = *root;
                                if (!root->dynamic_offset) {
                                    adjusted.dynamic_offset = dynamic;
                                    propagated = std::move(adjusted);
                                } else if (const auto combined =
                                               combine_dynamic_offsets(*root->dynamic_offset, *dynamic)) {
                                    adjusted.dynamic_offset = *combined;
                                    propagated = std::move(adjusted);
                                }
                            }
                            if (!propagated) {
                                if (const auto observed = observed_global_origin(operation, *root)) {
                                    // A local loop index need not originate at a function parameter; the executed
                                    // LOAD or STORE still gives an exact, relocatable byte offset within this global.
                                    propagated = *observed;
                                } else if (const auto observed = observed_argument_origin(operation, *root)) {
                                    // For a direct argument root, this instruction's own TTD access supplies the
                                    // exact index value even when the loop counter has no parameter provenance.
                                    propagated = *observed;
                                }
                            }
                        }
                        break;
                    }
                }
            }

            if (dynamic_pointer_load_origin)
                propagated = std::move(dynamic_pointer_load_origin);

            // Low-P-code unique temporaries are instruction-local values whose numeric slots can be reused by a later
            // instruction. A four-byte scalar LOAD can therefore collide with a pointer temporary elsewhere in the
            // body; only a full-width x64 value can carry an address or indirect dispatch target in this adapter.
            const bool pointer_width_output = operation.output && operation.output->size == target.pointer_width / 8U;
            const auto output_is_address =
                pointer_width_output && snapshot_pcode_address_contains(
                                            address_facts, instruction->key.address.offset, *operation.output);
            const auto output_is_dispatch_target =
                pointer_width_output && indirect_dispatch_targets.contains({operation.output->space.name(),
                                                                            operation.output->offset,
                                                                            operation.output->size});
            // The earlier access pass owns these bounded bytes; the loaded scalar must not inherit its pointer root.
            const bool reads_mock_return_bytes = operation.opcode == core::PcodeOpcode::load &&
                                                 operation.inputs.size() == 1U && operation.output &&
                                                 operation.output->size < sizeof(std::uint64_t) &&
                                                 std::ranges::any_of(
                                                     operation.inputs,
                                                     [&](const core::StorageLocation& input) {
                                                         const auto origin = origin_for(input);
                                                         return origin && origin->mock_return_call_ordinal.has_value();
                                                     });
            const bool combines_cookie_and_stack = operation.opcode == core::PcodeOpcode::int_xor &&
                                                   operation.inputs.size() == 2U &&
                                                   operation.output &&
                                                   operation.output->size == sizeof(std::uint64_t) &&
                                                   std::ranges::any_of(operation.inputs, [&](const auto& input) {
                                                       const auto origin = origin_for(input);
                                                       return origin && origin->module_global;
                                                   }) &&
                                                   std::ranges::any_of(operation.inputs, [&](const auto& input) {
                                                       return stack_displacement_for(input).has_value();
                                                   });
            // TTD resolves this backward-sliced table value to a stable callee identity; it is not object memory.
            // MSVC's security-cookie prologue XORs a global cookie with RSP, then stores the scalar checksum locally.
            // Register reuse can make the whole-function address slice classify RAX as pointer-shaped elsewhere.
            if (!propagated && output_is_address && !output_is_dispatch_target &&
                !same_root_pointer_difference && !reads_mock_return_bytes &&
                !combines_cookie_and_stack &&
                std::ranges::any_of(operation.inputs, [&](const core::StorageLocation& input) {
                    return input.space.name() != "const" && origin_for(input).has_value();
                })) {
                // Include bounded storage provenance in the diagnostic because register-width mismatches can hide
                // otherwise valid scalar index facts at scaled indirect-dispatch addresses.
                std::string input_provenance;
                for (const auto& input : operation.inputs) {
                    if (!input_provenance.empty())
                        input_provenance += ", ";
                    input_provenance += std::format("{}[0x{:X}]/{}B", input.space.name(), input.offset, input.size);
                    if (const auto pointer = origin_for(input))
                        input_provenance +=
                            pointer->module_global
                                ? std::format("{{global+0x{:X}+0x{:X}}}", pointer->global_relative_address,
                                              pointer->offset)
                                : std::format("{{argument#{}+0x{:X}}}", pointer->argument_index, pointer->offset);
                    if (const auto scalar = scalar_index_for(input))
                        input_provenance +=
                            std::format("{{index=arg#{},scale={},displacement={},mask={}}}", scalar->parameter_index,
                                        scalar->scale, scalar->displacement,
                                        scalar->bitwise_and_mask ? std::format("0x{:X}", *scalar->bitwise_and_mask)
                                                                 : std::string{"none"});
                }
                std::string pcode_sequence;
                for (const auto& candidate : instruction->pcode.operations) {
                    if (!pcode_sequence.empty())
                        pcode_sequence += "; ";
                    pcode_sequence += core::pcode_opcode_name(candidate.opcode);
                    pcode_sequence += "(";
                    for (std::size_t index = 0U; index < candidate.inputs.size(); ++index) {
                        if (index != 0U)
                            pcode_sequence += ",";
                        const auto& input = candidate.inputs[index];
                        pcode_sequence += std::format("{}[0x{:X}]/{}B", input.space.name(), input.offset, input.size);
                    }
                    if (candidate.output)
                        pcode_sequence += std::format(" -> {}[0x{:X}]/{}B", candidate.output->space.name(),
                                                      candidate.output->offset, candidate.output->size);
                    pcode_sequence += ")";
                }
                // Preserve the small, concrete index facts needed to diagnose why a proved base could not accept
                // its observed dynamic offset. This avoids a second whole-trace run just to distinguish ABI seeding
                // from a later p-code transfer that dropped the scalar relation.
                std::string scalar_facts;
                std::size_t scalar_fact_count{};
                for (const auto& [key, expression] : scalar_index_origins) {
                    if (scalar_fact_count == 12U)
                        break;
                    if (!scalar_facts.empty())
                        scalar_facts += "; ";
                    const auto& [space, offset, size] = key;
                    scalar_facts += std::format("{}[0x{:X}]/{}B=arg#{}*{}+{}", space, offset, size,
                                                expression.parameter_index, expression.scale,
                                                expression.displacement);
                    if (expression.modulo_parameter_index)
                        scalar_facts += std::format("%arg#{}", *expression.modulo_parameter_index);
                    ++scalar_fact_count;
                }
                if (scalar_index_origins.size() > scalar_fact_count)
                    scalar_facts += std::format("; ... {} more", scalar_index_origins.size() - scalar_fact_count);
                std::string zero_facts;
                std::size_t zero_fact_count{};
                for (const auto& key : known_zero_values) {
                    if (zero_fact_count == 12U)
                        break;
                    if (!zero_facts.empty())
                        zero_facts += "; ";
                    const auto& [space, offset, size] = key;
                    zero_facts += std::format("{}[0x{:X}]/{}B", space, offset, size);
                    ++zero_fact_count;
                }
                if (known_zero_values.size() > zero_fact_count)
                    zero_facts += std::format("; ... {} more", known_zero_values.size() - zero_fact_count);
                std::string scalar_trace;
                for (const auto& event : scalar_transfer_trace) {
                    if (!scalar_trace.empty())
                        scalar_trace += "; ";
                    scalar_trace += event;
                }
                return unsupported(
                    std::format("P-code {} at instruction 0x{:X} consumes a proven pointer root but has no supported "
                                "execution-carried provenance rule (inputs: {}; instruction p-code: {}; scalar facts: {}; "
                                "known-zero facts: {}; transfer trace: {}).",
                                core::pcode_opcode_name(operation.opcode), instruction->key.address.offset,
                                input_provenance, pcode_sequence, scalar_facts.empty() ? "none" : scalar_facts,
                                zero_facts.empty() ? "none" : zero_facts,
                                scalar_trace.empty() ? "none" : scalar_trace));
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
            // Keep only exact zero facts so the high half in x64 DIV's EDX:EAX dividend is removed safely.
            const bool output_is_known_zero =
                (operation.opcode == core::PcodeOpcode::int_xor && operation.inputs.size() == 2U &&
                 PcodeStorageKey{operation.inputs[0].space.name(), operation.inputs[0].offset,
                                 operation.inputs[0].size} ==
                     PcodeStorageKey{operation.inputs[1].space.name(), operation.inputs[1].offset,
                                     operation.inputs[1].size}) ||
                ((operation.opcode == core::PcodeOpcode::copy || operation.opcode == core::PcodeOpcode::cast ||
                  operation.opcode == core::PcodeOpcode::int_zext || operation.opcode == core::PcodeOpcode::int_sext) &&
                 operation.inputs.size() == 1U && is_known_zero(operation.inputs.front())) ||
                (operation.opcode == core::PcodeOpcode::int_left && operation.inputs.size() == 2U &&
                 is_known_zero(operation.inputs.front())) ||
                (operation.opcode == core::PcodeOpcode::int_and && operation.inputs.size() == 2U &&
                 ((operation.inputs[0].space.name() == "const" && operation.inputs[0].offset == 0U) ||
                  (operation.inputs[1].space.name() == "const" && operation.inputs[1].offset == 0U)));
            std::erase_if(known_zero_values, [&](const PcodeStorageKey& item) {
                const auto& [space, offset, size] = item;
                if (space != output.space.name())
                    return false;
                const auto end = offset + size;
                return output_begin < end && offset < output_end;
            });
            if (output_is_known_zero)
                known_zero_values.emplace(output.space.name(), output.offset, output.size);
            std::erase_if(stack_frame_displacements, [&](const auto& item) {
                const auto& [space, offset, size] = item.first;
                if (space != output.space.name())
                    return false;
                const auto end = offset + size;
                return output_begin < end && offset < output_end;
            });
            // Low-P-code reuses temporary slots between instructions. A dispatch-related LOAD may therefore also
            // define an intermediate vtable pointer that is later used as another LOAD's effective address; keep
            // that rooted edge while leaving terminal-only CALLIND values unrooted as object pointers.
            if (propagated && (!output_is_dispatch_target || output_is_address)) {
                propagated->execution_index = execution_index;
                origins.insert_or_assign(PcodeStorageKey{output.space.name(), output.offset, output.size}, *propagated);
            }
            if (scalar_index_propagated)
                scalar_index_origins.insert_or_assign(PcodeStorageKey{output.space.name(), output.offset, output.size},
                                                      *scalar_index_propagated);
            if (trace_scalar_transfer) {
                scalar_transfer_event += std::format(" -> [{}[0x{:X}]/{}B", output.space.name(), output.offset,
                                                     output.size);
                if (is_known_zero(output))
                    scalar_transfer_event += ",zero";
                if (const auto index = scalar_index_for(output)) {
                    scalar_transfer_event += std::format(",arg#{}*{}+{}", index->parameter_index, index->scale,
                                                         index->displacement);
                    if (index->modulo_parameter_index)
                        scalar_transfer_event += std::format("%arg#{}", *index->modulo_parameter_index);
                }
                scalar_transfer_event += "]";
                if (scalar_transfer_trace.size() == 24U)
                    scalar_transfer_trace.erase(scalar_transfer_trace.begin());
                scalar_transfer_trace.push_back(std::move(scalar_transfer_event));
            }
            if (propagated_stack_displacement && !output_is_dispatch_target)
                stack_frame_displacements.insert_or_assign(
                    PcodeStorageKey{output.space.name(), output.offset, output.size}, *propagated_stack_displacement);
        }
        if (entry_stack_displacement && std::ranges::any_of(
                                            instruction->pcode.operations, [](const core::PcodeOp& operation) {
                                                return operation.opcode == core::PcodeOpcode::call ||
                                                       operation.opcode == core::PcodeOpcode::call_ind;
                                            })) {
            // Sleigh models CALL's temporary return-address push as RSP subtraction and STORE. At the next
            // instruction the callee has returned, so restore only the stack-pointer fact to its boundary value.
            stack_frame_displacements.insert_or_assign(stack_pointer_key, *entry_stack_displacement);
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
            auto outputs = append_ranges([](const ByteState& state) { return state.output && !state.pointer_edge; }, false);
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
            auto outputs = merge_memory_ranges(
                bytes, [](const ByteState& state) { return state.output && !state.pointer_edge; });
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
    // A pointer result is a separate mock boundary root: its pointee bytes are unavailable at target entry and must
    // be captured at the corresponding call return, then replayed before the unchanged call expression resumes.
    for (const auto& [call_ordinal, routed_bytes] : accessed_mock_returns) {
        if (call_ordinal >= plan.mock_return_memory.size())
            return unsupported("Observed mock-return memory has no matching ordered mock call.");
        auto& mock_return = plan.mock_return_memory[call_ordinal];
        for (const auto& [route, bytes] : routed_bytes) {
            if (!route.pointer_path.empty())
                return unsupported("A mock-return pointer is followed through an unmodeled nested pointer edge.");
            const auto append_ranges = [&](auto predicate) {
                auto ranges = merge_memory_ranges(bytes, predicate);
                for (auto& range : ranges)
                    range.dynamic_offset = route.dynamic_offset;
                return ranges;
            };
            auto inputs = append_ranges([](const ByteState& state) { return state.input; });
            auto outputs = append_ranges([](const ByteState& state) { return state.output && !state.pointer_edge; });
            auto pointer_outputs = pointer_edge_ranges(bytes, route);
            for (auto& range : pointer_outputs)
                range.dynamic_offset = route.dynamic_offset;
            mock_return.input_ranges.insert(mock_return.input_ranges.end(), inputs.begin(), inputs.end());
            mock_return.output_ranges.insert(mock_return.output_ranges.end(), outputs.begin(), outputs.end());
            // A complete pointer STORE is a final graph edge, never an ASLR-dependent byte output.
            mock_return.output_ranges.insert(mock_return.output_ranges.end(), pointer_outputs.begin(),
                                             pointer_outputs.end());
        }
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
    // Every analyzed candidate at a callsite shares the same p-code memory provenance decision. Keep the relocation
    // requirement on the call plan so replay distinguishes portable slots from target-local stack callbacks.
    for (auto& call : plan.mock_calls)
        call.requires_pointer_slot_relocation =
            call.indirect_call && portable_indirect_call_sites.contains(call.call_site_rva);
    if (!dynamic_execution_ordered) {
        // A static proof has no concrete callee identity, so its shared callsite effects apply to every ABI candidate.
        // A dynamic proof already records the observed candidate directly and must not overwrite it with another one.
        for (std::size_t call_index = 0U; call_index < plan.mock_calls.size(); ++call_index) {
            auto& call = plan.mock_calls[call_index];
            if (!call.indirect_call)
                continue;
            const auto first_site_candidate =
                std::ranges::find_if(plan.mock_calls, [&](const SnapshotMockCallPlan& candidate) {
                    return candidate.indirect_call && candidate.call_site_rva == call.call_site_rva;
                });
            if (first_site_candidate == plan.mock_calls.end())
                continue;
            const auto first_site_index = static_cast<std::size_t>(first_site_candidate - plan.mock_calls.begin());
            if (call_index == first_site_index)
                continue;
            call.effects_by_argument = first_site_candidate->effects_by_argument;
            call.effects_by_global = first_site_candidate->effects_by_global;
            call.pcode_proven_pointer_arguments = first_site_candidate->pcode_proven_pointer_arguments;
        }
    }
    for (std::size_t call_index = 0U; call_index < plan.mock_calls.size(); ++call_index) {
        auto& call = plan.mock_calls[call_index];
        if (!call.tail_call)
            continue;
        // A direct JMP has no return callback of its own. The callee owns the final externally visible bytes, so
        // replay stores the target's proven output ranges as effects on the tail mock boundary.
        for (const auto& origin : prior_mock_pointer_origins) {
            if (origin.call_plan_index != call_index || origin.origin.module_global)
                continue;
            if (origin.origin.dynamic_offset)
                return unsupported("A terminal tail-JMP pointer argument uses a dynamic displacement that cannot be "
                                   "reconstructed from target-entry registers.");
            if (origin.argument_index >= plan.output_memory_ranges.size())
                continue;
            for (const auto& output : plan.output_memory_ranges[origin.argument_index]) {
                if (output.pointer_path.size() < origin.origin.pointer_path.size() ||
                    !std::ranges::equal(
                        origin.origin.pointer_path,
                        std::ranges::subrange(output.pointer_path.begin(),
                                              output.pointer_path.begin() +
                                                  static_cast<std::ptrdiff_t>(origin.origin.pointer_path.size()))) ||
                    output.offset < origin.origin.offset)
                    continue;
                auto effect = output;
                effect.pointer_path.erase(effect.pointer_path.begin(),
                                          effect.pointer_path.begin() +
                                              static_cast<std::ptrdiff_t>(origin.origin.pointer_path.size()));
                effect.offset -= origin.origin.offset;
                call.effects_by_argument[origin.argument_index].push_back(std::move(effect));
            }
        }
        for (const auto& global : plan.global_memory)
            if (!global.output_ranges.empty())
                call.effects_by_global.emplace(global.relative_address, global.output_ranges);
    }
    return {};
}

/// Reports whether a p-code opcode is supported scalar computation or control flow validated by the call planner.
[[nodiscard]] inline bool is_supported_scalar_opcode(core::PcodeOpcode opcode) {
    using enum core::PcodeOpcode;
    switch (opcode) {
        case copy:
        case branch:
        case branch_ind:
        case cbranch:
        case call:
        case call_ind:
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
        case ptrsub:
        case ptradd:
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
/// @param preserve_execution_order True when the input is one observed path whose control-flow order must be kept.
/// @return Owned instructions with direct RAM copies expressed as LOAD/STORE, matched x64 register saves represented
/// as proof-local copies, and x64 CALL/RET control-stack accesses elided.
[[nodiscard]] inline std::vector<core::Instruction>
normalize_snapshot_proof_instructions(std::span<const core::Instruction> source_instructions,
                                      std::uint8_t pointer_width, bool preserve_execution_order = false) {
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
    if (!preserve_execution_order)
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

            if (is_windows_x64_call_return_address_store(instruction, operation, pointer_width)) {
                // Direct and indirect Windows x64 calls both push their fallthrough address before transferring
                // control. This ABI stack word pairs with the RET load above; the exact predicate prevents an
                // unrelated stack write in the same p-code stream from being hidden as call plumbing.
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

/// Collects only the concrete LOAD/STORE identities replaced by synthetic register-save copies.
/// @param instructions Normalized proof body whose p-code has already passed exact PUSH/POP shape checks.
/// @return Instruction-address and operation-index pairs that the concrete replay audit must treat as private frame
/// plumbing.
[[nodiscard]] inline std::set<std::pair<std::uint64_t, std::size_t>>
normalized_stack_memory_operation_identities(std::span<const core::Instruction> instructions) {
    std::set<std::pair<std::uint64_t, std::size_t>> identities;
    for (const auto& instruction : instructions)
        for (const auto& operation : instruction.pcode.operations) {
            const bool proof_local_stack_copy = operation.opcode == core::PcodeOpcode::copy &&
                                                ((operation.output && operation.output->space.name() == "snapshot_stack") ||
                                                 std::ranges::any_of(operation.inputs, [](const auto& input) {
                                                     return input.space.name() == "snapshot_stack";
                                                 }));
            if (proof_local_stack_copy)
                identities.emplace(instruction.key.address.offset, operation.sequence_index);
        }
    return identities;
}

/// Reports whether a p-code operation consumes its operands as integer values rather than floating-point values.
/// @param opcode P-code operation immediately following the direct call.
/// @return True for an operation whose register input establishes integer-result use.
[[nodiscard]] inline bool is_integer_scalar_result_use(core::PcodeOpcode opcode) {
    using enum core::PcodeOpcode;
    switch (opcode) {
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
        case int_xor:
        case int_and:
        case int_or:
        case int_left:
        case int_right:
        case int_sright:
        case int_mult:
        case int_div:
        case int_sdiv:
        case int_rem:
        case int_srem:
        case bool_negate:
        case bool_xor:
        case bool_and:
        case bool_or:
            return true;
        default:
            return false;
    }
}

/// Proves that a direct call's unknown-width return is consumed as an integer in its immediate fallthrough.
/// @param target Caller prototype and ordered p-code body containing the direct callsite.
/// @param callee Same-image callee whose return is being classified.
/// @param return_size Bounded callee return width that must fit in the caller's integer RAX/EAX read.
/// @return True only when the contiguous next instruction consumes those low result bits in integer p-code.
/// @pre The caller and callee identities use the same image-relative address base.
[[nodiscard]] inline bool
proves_immediate_integer_return_use(const core::contracts::TraceTestSnapshotTarget& target,
                                    const core::contracts::TraceTestSnapshotCallTarget& callee,
                                    std::uint32_t return_size) {
    if (return_size == 0U || return_size > sizeof(std::uint32_t) ||
        target.function.key.entry.offset < target.identity.relative_entry)
        return false;
    const auto image_base = target.function.key.entry.offset - target.identity.relative_entry;
    for (const auto& callsite : target.instructions) {
        if (callsite.flow.kind != core::FlowKind::call || !callsite.flow.target || callsite.length == 0U ||
            callsite.flow.target->offset < image_base ||
            callsite.flow.target->offset - image_base != callee.identity.relative_entry ||
            callsite.key.address.offset > std::numeric_limits<std::uint64_t>::max() - callsite.length)
            continue;

        // The use must be at the machine-level fallthrough, before any later control-flow path can obscure its origin.
        const auto fallthrough = callsite.key.address.offset + callsite.length;
        const auto next_instruction =
            std::ranges::find(target.instructions, fallthrough,
                              [](const core::Instruction& instruction) { return instruction.key.address.offset; });
        if (next_instruction == target.instructions.end())
            continue;
        for (const auto& operation : next_instruction->pcode.operations) {
            const bool reads_return_register =
                std::ranges::any_of(operation.inputs, [return_size](const core::StorageLocation& input) {
                    return input.space.name() == "register" && input.offset == 0U && input.size >= return_size &&
                           input.size <= sizeof(std::uint32_t);
                });
            if (reads_return_register && is_integer_scalar_result_use(operation.opcode))
                return true;

            // A write before an integer read destroys the call result and cannot establish its return class.
            if (operation.output && operation.output->space.name() == "register" && operation.output->offset == 0U &&
                operation.output->size == return_size)
                break;
        }
    }
    return false;
}

/// Verifies every direct call to an untyped callee discards its return before assigning a void mock result.
/// @param target Caller whose ordered p-code contains all analyzed direct callsites to the callee.
/// @param callee Same-image function identity whose return descriptor is absent or unknown.
/// @return True only when at least one matching callsite exists and each observed return use is explicitly ignored.
/// @pre Caller and callee identities use the same loaded image-relative address base.
[[nodiscard]] inline bool direct_callee_return_is_discarded(
    const core::contracts::TraceTestSnapshotTarget& target,
    const core::contracts::TraceTestSnapshotCallTarget& callee) {
    if (target.function.key.entry.offset < target.identity.relative_entry)
        return false;
    const auto image_base = target.function.key.entry.offset - target.identity.relative_entry;
    bool found_callsite{};
    for (const auto& instruction : target.instructions) {
        if ((instruction.flow.kind != core::FlowKind::call &&
             instruction.flow.kind != core::FlowKind::conditional_call) ||
            !instruction.flow.target || instruction.flow.target->offset < image_base ||
            instruction.flow.target->offset - image_base != callee.identity.relative_entry)
            continue;
        found_callsite = true;
        const auto result_use = infer_indirect_call_result_use(target.instructions, instruction.key.address.offset);
        if (!result_use || result_use->kind != SnapshotIndirectResultKind::ignored)
            return false;
    }
    return found_callsite;
}

/// Fills only absent direct-callee locations when the containing target proves the Windows x64 default ABI.
/// @param target Parent target that establishes the same-image Windows x64 execution contract.
/// @param callee Direct-call metadata whose missing convention or positional register locations may be recovered.
/// @post Missing fields are filled only for recognized scalar register positions; stack slots stay boundary-relative,
/// and explicit analyzer locations remain authoritative and are never rewritten.
inline void infer_default_windows_x64_callee_storage(const core::contracts::TraceTestSnapshotTarget& target,
                                                     core::contracts::TraceTestSnapshotCallTarget& callee) {
    if (target.pointer_width != 64U || target.byte_order != core::SnapshotByteOrder::little_endian ||
        target.architecture.find("x86:LE:64") == std::string::npos)
        return;

    auto& signature = callee.signature;
    const auto& convention = signature.calling_convention.name;
    const bool convention_missing = convention.empty() || convention == "unknown";
    const bool windows_x64_convention = is_windows_x64_register_calling_convention(convention);
    if (!windows_x64_convention)
        return;
    if (convention_missing)
        signature.calling_convention = core::CallingConvention{"windows-x64", {}};

    normalize_windows_x64_implicit_this(signature, callee.parameter_types);
    for (std::size_t ordinal = 0U; ordinal < signature.parameters.size() && ordinal < callee.parameter_types.size();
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
        const bool opaque_data_pointer =
            type.kind == core::DataTypeKind::pointer && type.size == sizeof(std::uint64_t) &&
            (type.pointee_kind == core::DataTypeKind::void_type || type.pointee_kind == core::DataTypeKind::unknown);
        const bool function_pointer =
            type.kind == core::DataTypeKind::pointer && type.size == sizeof(std::uint64_t) &&
            type.pointee_kind == core::DataTypeKind::function_definition;
        const bool address_sized_pointer = scalar_pointer || opaque_data_pointer || function_pointer;
        const auto register_size =
            address_sized_pointer ? static_cast<std::uint32_t>(sizeof(std::uint64_t)) : type.size;
        const auto location =
            locate_windows_x64_argument(ordinal, floating_scalar, register_size, WindowsX64ArgumentBoundary::pre_call);
        if (!parameter.storage.empty() || parameter.indirect || parameter.type.empty() ||
            (!scalar && !floating_scalar && !address_sized_pointer) || register_size == 0U || register_size > 8U ||
            !location || location->kind == WindowsX64ArgumentLocationKind::stack_slot)
            continue;

        // Windows x64 assigns the argument-register class by parameter ordinal, including mixed float/integer lists.
        parameter.storage.emplace_back("register", location->register_space_offset, register_size);
    }

    if (!signature.return_storage.empty() || signature.return_type.empty())
        return;
    const auto& return_type = callee.return_type;
    // For untyped indirect candidates, the caller's concrete CALLIND use determines the return class at replay.
    const bool caller_observes_indirect_return =
        return_type.kind == core::DataTypeKind::unknown && return_type.size > 0U && return_type.size <= 8U &&
        indirect_candidate_uses_caller_return_contract(target, callee);
    const bool integer_return = return_type.kind == core::DataTypeKind::boolean ||
                                return_type.kind == core::DataTypeKind::signed_integer ||
                                return_type.kind == core::DataTypeKind::unsigned_integer ||
                                return_type.kind == core::DataTypeKind::enumeration ||
                                (return_type.kind == core::DataTypeKind::unknown &&
                                 (proves_immediate_integer_return_use(target, callee, return_type.size) ||
                                  caller_observes_indirect_return));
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

/// Builds the supported scalar mock-call ABI from analyzed callee metadata rather than guessed register widths.
/// @param target Parent target establishing the Windows x64 module and byte-order contract.
/// @param callee Same-image callee candidate whose recovered prototype and type metadata define mock argument values.
/// @return Validated mock-call ABI plan, or an unsupported_abi diagnostic for missing or unrepresentable metadata.
[[nodiscard]] inline std::expected<ScalarAbiPlan, core::SnapshotDiagnostic>
validate_scalar_callee_abi(const core::contracts::TraceTestSnapshotTarget& target,
                           const core::contracts::TraceTestSnapshotCallTarget& callee) {
    const auto unsupported = [](std::string message) {
        return std::unexpected(diagnostic(core::SnapshotDiagnosticCode::unsupported_abi, std::move(message),
                                          "Use a same-image callee with Windows x64 positional scalar or "
                                          "resolved pointer values and a supported "
                                          "scalar or normalized pointer return."));
    };
    auto normalized_callee = callee;
    infer_default_windows_x64_callee_storage(target, normalized_callee);
    auto& signature = normalized_callee.signature;
    auto& parameter_types = normalized_callee.parameter_types;
    normalize_windows_x64_implicit_this(signature, parameter_types);
    if (target.pointer_width != 64U || target.byte_order != core::SnapshotByteOrder::little_endian ||
        target.architecture.find("x86:LE:64") == std::string::npos)
        return unsupported("Same-image mock calls currently require the little-endian Windows x64 ABI.");
    if (signature.variadic || signature.no_return || parameter_types.size() != signature.parameters.size())
        return unsupported("The callee requires unresolved, variadic, or inconsistent positional arguments.");
    if (!is_windows_x64_register_calling_convention(signature.calling_convention.name))
        return unsupported("The callee calling convention is not the verified Windows x64 register convention.");

    ScalarAbiPlan plan;
    for (std::size_t ordinal = 0U; ordinal < std::min<std::size_t>(4U, callee.signature.parameters.size()); ++ordinal) {
        // Only register positions are counted as inferred here; stack slots are resolved at the TTD boundary.
        if (callee.signature.parameters[ordinal].storage.empty())
            ++plan.inferred_parameter_storage_count;
    }
    plan.inferred_return_storage = callee.signature.return_storage.empty() && !signature.return_storage.empty();
    for (std::size_t ordinal = 0U; ordinal < signature.parameters.size(); ++ordinal) {
        const auto& parameter = signature.parameters[ordinal];
        const auto& type = parameter_types[ordinal];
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
        const bool opaque_pointer =
            type.kind == core::DataTypeKind::pointer && type.size == sizeof(std::uint64_t) &&
            (type.pointee_kind == core::DataTypeKind::void_type || type.pointee_kind == core::DataTypeKind::unknown);
        const bool function_pointer =
            type.kind == core::DataTypeKind::pointer && type.size == sizeof(std::uint64_t) &&
            type.pointee_kind == core::DataTypeKind::function_definition && !type.pointee_fingerprint.empty();
        const auto register_size =
            (scalar_pointer || opaque_pointer || function_pointer) ? static_cast<std::uint32_t>(sizeof(std::uint64_t))
                                                                   : type.size;
        const auto location =
            locate_windows_x64_argument(ordinal, floating_scalar, register_size, WindowsX64ArgumentBoundary::pre_call);
        const bool storage_matches_location =
            location &&
            (location->kind == WindowsX64ArgumentLocationKind::stack_slot
                 ? (parameter.storage.empty() ||
                    (parameter.storage.size() == 1U && parameter.storage.front().space.name() == "stack" &&
                     parameter.storage.front().size == register_size))
                 : (parameter.storage.size() == 1U && parameter.storage.front().space.name() == "register" &&
                    parameter.storage.front().offset == location->register_space_offset &&
                    parameter.storage.front().size == register_size));
        if (parameter.type.empty() || parameter.indirect ||
            (!scalar && !floating_scalar && !scalar_pointer && !opaque_pointer && !function_pointer) ||
            register_size == 0U || register_size > 8U || !storage_matches_location)
            return unsupported("A callee argument is not a positional integer/XMM scalar or a resolved "
                               "pointer value in its Windows x64 ABI location.");
        plan.parameter_fingerprints.push_back(parameter.type.value());
        plan.parameter_sizes.push_back(register_size);
        plan.parameter_floating_point.push_back(floating_scalar);
        plan.function_pointer_arguments.push_back(function_pointer);
        // Void-pointer mock arguments are normalized only when caller p-code proves they alias a captured object.
        plan.pointer_pointee_sizes.push_back(scalar_pointer ? type.pointee_size : (opaque_pointer ? 1U : 0U));
        plan.pointer_pointee_fingerprints.push_back(scalar_pointer ? type.pointee_fingerprint : std::string{});
        plan.pointer_pointee_alignments.push_back(scalar_pointer && type.pointee_alignment != 0U &&
                                                          std::has_single_bit(type.pointee_alignment)
                                                      ? type.pointee_alignment
                                                      : 1U);
    }
    if (callee.return_type.kind == core::DataTypeKind::void_type) {
        if (callee.return_type.size != 0U || !signature.return_storage.empty())
            return unsupported("The callee void descriptor conflicts with analyzed return storage.");
        plan.returns_void = true;
        return plan;
    }
    if (callee.return_type.kind == core::DataTypeKind::unknown &&
        direct_callee_return_is_discarded(target, callee)) {
        // Unknown return bits are safe to omit only when every caller site proves they are never consumed.
        plan.returns_void = true;
        return plan;
    }
    const bool unknown_indirect_return = callee.return_type.kind == core::DataTypeKind::unknown &&
                                         callee.return_type.size > 0U && callee.return_type.size <= 8U &&
                                         indirect_candidate_uses_caller_return_contract(target, callee);
    const bool unknown_integer_return = callee.return_type.kind == core::DataTypeKind::unknown &&
                                        (proves_immediate_integer_return_use(target, callee, callee.return_type.size) ||
                                         unknown_indirect_return);
    const bool integer_return = callee.return_type.kind == core::DataTypeKind::boolean ||
                                callee.return_type.kind == core::DataTypeKind::signed_integer ||
                                callee.return_type.kind == core::DataTypeKind::unsigned_integer ||
                                callee.return_type.kind == core::DataTypeKind::enumeration || unknown_integer_return;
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
        return unsupported(unknown_integer_return
                               ? "The callee return's inferred integer register does not match its bounded "
                                 "return width and analyzed return storage."
                               : "The callee return is neither a supported integer/XMM scalar nor a "
                                 "normalized object pointer in the Windows x64 return register. If its analyzed "
                                 "kind is unknown, the caller must immediately consume the returned low bits from "
                                 "RAX/EAX in an integer p-code operation to prove the return class.");
    plan.return_fingerprint = signature.return_type.value();
    plan.return_size = return_size;
    plan.returns_pointer = pointer_return;
    plan.returns_float = floating_return;
    plan.return_pointee_size = pointer_return ? callee.return_type.pointee_size : 0U;
    return plan;
}

/// Names a canonical type category in user-facing ABI diagnostics.
/// @param kind Type category reported by the analyzed ABI descriptor.
/// @return Stable lowercase category name that does not depend on enum numeric values.
[[nodiscard]] inline std::string snapshot_type_kind_name(core::DataTypeKind kind) {
    switch (kind) {
        case core::DataTypeKind::void_type:
            return "void";
        case core::DataTypeKind::boolean:
            return "boolean";
        case core::DataTypeKind::signed_integer:
            return "signed_integer";
        case core::DataTypeKind::unsigned_integer:
            return "unsigned_integer";
        case core::DataTypeKind::floating_point:
            return "floating_point";
        case core::DataTypeKind::pointer:
            return "pointer";
        case core::DataTypeKind::array:
            return "array";
        case core::DataTypeKind::structure:
            return "structure";
        case core::DataTypeKind::union_type:
            return "union";
        case core::DataTypeKind::typedef_type:
            return "typedef";
        case core::DataTypeKind::enumeration:
            return "enumeration";
        case core::DataTypeKind::function_definition:
            return "function_definition";
        case core::DataTypeKind::unknown:
            return "unknown";
    }
    return "invalid";
}

/// Resolves a direct IAT-slot operand from a decoded x64 `CALLIND` when flow metadata omits its target.
/// @param instruction Indirect-call instruction whose Low-P-code temporary contains the loaded target pointer.
/// @param preferred_image_base Preferred image base used to normalize RAM addresses to PE RVAs.
/// @param module_size Loaded image extent used to reject pointers outside the caller's IAT.
/// @return The IAT-slot RVA only when the CALLIND input is copied from a RAM varnode or loaded through a bounded
/// absolute address in RAM.
/// @pre P-code operations are ordered as emitted for the instruction; unresolved register/function pointers return no
/// value.
[[nodiscard]] inline std::optional<std::uint64_t>
imported_indirect_call_slot_rva(const core::Instruction& instruction, std::uint64_t preferred_image_base,
                               std::uint64_t module_size) {
    const auto& operations = instruction.pcode.operations;
    const auto call = std::ranges::find_if(operations, [](const core::PcodeOp& operation) {
        return operation.opcode == core::PcodeOpcode::call_ind && operation.inputs.size() == 1U;
    });
    if (call == operations.end())
        return std::nullopt;

    const auto& target_value = call->inputs.front();
    const auto call_index = static_cast<std::size_t>(call - operations.begin());
    for (std::size_t index = call_index; index > 0U; --index) {
        const auto& definition = operations[index - 1U];
        if ((definition.opcode != core::PcodeOpcode::copy && definition.opcode != core::PcodeOpcode::load) ||
            !definition.output || definition.output->space != target_value.space ||
            definition.output->offset != target_value.offset || definition.output->size != target_value.size)
            continue;

        // Direct p-code copies retain a RAM varnode, while Sleigh LOADs retain an explicit RAM selector and
        // constant effective address. Both forms identify the same fixed IAT slot when the address is image-local.
        const core::StorageLocation* source{};
        if (definition.opcode == core::PcodeOpcode::copy && definition.inputs.size() == 1U &&
            definition.inputs.front().space.name() == "ram") {
            source = std::addressof(definition.inputs.front());
        } else if (definition.opcode == core::PcodeOpcode::load && definition.memory_space &&
                   definition.memory_space->name() == "ram") {
            if (definition.inputs.size() == 1U) {
                source = std::addressof(definition.inputs.front());
            } else if (definition.inputs.size() == 2U && definition.inputs.front().space.name() == "const") {
                source = std::addressof(definition.inputs.back());
            }
        }
        if (source == nullptr || (source->space.name() != "ram" && source->space.name() != "const") ||
            source->size != sizeof(std::uint64_t) || source->offset < preferred_image_base)
            return std::nullopt;
        const auto rva = source->offset - preferred_image_base;
        return rva < module_size && sizeof(std::uint64_t) <= module_size - rva ? std::optional{rva} : std::nullopt;
    }
    return std::nullopt;
}

/// Adds the precise callsite and analyzed return facts to a direct-callee ABI rejection.
/// @param target Caller whose direct call failed mock ABI validation.
/// @param instruction Decoded CALL instruction associated with the rejection.
/// @param callee Same-image callee metadata that supplied the rejected ABI.
/// @param reason Nested ABI failure explaining the failed constraint.
/// @return Bounded diagnostic text with addresses, type/storage facts, and the specific rejection reason.
[[nodiscard]] inline std::string describe_direct_callee_abi_failure(
    const core::contracts::TraceTestSnapshotTarget& target, const core::Instruction& instruction,
    const core::contracts::TraceTestSnapshotCallTarget& callee, std::string_view reason) {
    const auto address = std::format("0x{:x}", instruction.key.address.offset);
    std::string relative_address = "unavailable";
    if (target.function.key.entry.offset >= target.identity.relative_entry) {
        const auto image_base = target.function.key.entry.offset - target.identity.relative_entry;
        if (instruction.key.address.offset >= image_base)
            relative_address = std::format("0x{:x}", instruction.key.address.offset - image_base);
    }
    const auto target_address =
        instruction.flow.target ? std::format("0x{:x}", instruction.flow.target->offset) : std::string{"unavailable"};
    const auto callee_module = std::filesystem::path{callee.identity.module}.filename().string();
    // One shared spelling keeps declared ABI storage and fallthrough p-code facts directly comparable.
    const auto describe_storage = [](const core::StorageLocation& location) {
        return std::format("{}[0x{:x}]/{}B", location.space.name(), location.offset, location.size);
    };
    const auto bounded_metadata = [](std::string_view value) {
        constexpr std::size_t maximum_metadata_length = 96U;
        if (value.size() <= maximum_metadata_length)
            return std::string{value};
        return std::string{value.substr(0U, maximum_metadata_length)} + "...";
    };
    const auto describe_pcode = [&describe_storage](const core::Instruction& candidate) {
        if (candidate.pcode.operations.empty())
            return std::string{"missing"};
        std::string detail;
        // Keep the error useful for a faulty provider without allowing a malformed operation to bloat diagnostics.
        const auto operation_count = std::min<std::size_t>(candidate.pcode.operations.size(), 3U);
        for (std::size_t index = 0U; index < operation_count; ++index) {
            if (index != 0U)
                detail += ";";
            const auto& operation = candidate.pcode.operations[index];
            detail += core::pcode_opcode_name(operation.opcode);
            if (operation.output)
                detail += std::format(" out={}", describe_storage(*operation.output));
            if (!operation.inputs.empty()) {
                detail += " in=[";
                const auto input_count = std::min<std::size_t>(operation.inputs.size(), 4U);
                for (std::size_t input = 0U; input < input_count; ++input) {
                    if (input != 0U)
                        detail += ",";
                    detail += describe_storage(operation.inputs[input]);
                }
                if (input_count < operation.inputs.size())
                    detail += ",...";
                detail += "]";
            }
        }
        if (operation_count < candidate.pcode.operations.size())
            detail += ";...";
        return detail;
    };
    std::string return_storage = "none";
    if (!callee.signature.return_storage.empty()) {
        return_storage.clear();
        for (std::size_t index = 0U; index < callee.signature.return_storage.size(); ++index) {
            if (index != 0U)
                return_storage += ",";
            return_storage += describe_storage(callee.signature.return_storage[index]);
        }
    }
    std::string fallthrough_detail = "unavailable";
    const auto call_pcode = describe_pcode(instruction);
    if (instruction.length != 0U &&
        instruction.key.address.offset <= std::numeric_limits<std::uint64_t>::max() - instruction.length) {
        const auto fallthrough_address = instruction.key.address.offset + instruction.length;
        const auto fallthrough_instruction =
            std::ranges::find(target.instructions, fallthrough_address,
                              [](const core::Instruction& candidate) { return candidate.key.address.offset; });
        if (fallthrough_instruction != target.instructions.end())
            fallthrough_detail =
                std::format("0x{:x}:p-code={}", fallthrough_address, describe_pcode(*fallthrough_instruction));
    }
    std::string parameter_details = "[";
    const auto parameter_count = std::min<std::size_t>(
        {callee.parameter_types.size(), callee.signature.parameters.size(), static_cast<std::size_t>(4U)});
    for (std::size_t ordinal = 0U; ordinal < parameter_count; ++ordinal) {
        if (ordinal != 0U)
            parameter_details += ",";
        const auto& parameter = callee.signature.parameters[ordinal];
        parameter_details += std::format("#{}{{kind={},width={}B,type='{}',indirect={},storage=", ordinal,
                                         snapshot_type_kind_name(callee.parameter_types[ordinal].kind),
                                         callee.parameter_types[ordinal].size,
                                         parameter.type.empty() ? "missing" : bounded_metadata(parameter.type.value()),
                                         parameter.indirect ? "true" : "false");
        if (parameter.storage.empty()) {
            parameter_details += "none";
        } else {
            for (std::size_t index = 0U; index < parameter.storage.size(); ++index) {
                if (index != 0U)
                    parameter_details += ",";
                parameter_details += describe_storage(parameter.storage[index]);
            }
        }
        parameter_details += "}";
    }
    if (parameter_count < callee.parameter_types.size() || parameter_count < callee.signature.parameters.size())
        parameter_details += parameter_count == 0U ? "..." : ",...";
    parameter_details += "]";
    const auto return_fingerprint = callee.signature.return_type.empty()
                                        ? std::string{"missing"}
                                        : bounded_metadata(callee.signature.return_type.value());
    return std::format(
        "Direct callee ABI rejected at CALL instruction {}/RVA {} (length {}, p-code={}, fallthrough={}): "
        "caller='{}', targetAddress={}, callee='{}'+RVA 0x{:x}, architecture='{}', pointerWidth={}, "
        "callingConvention='{}', argumentCount={}, parameterABI={}, "
        "return={{kind={}, width={}B, type='{}', declaredStorage={}}}; reason: {}",
        address, relative_address, instruction.length, call_pcode, fallthrough_detail,
        bounded_metadata(target.function.name), target_address, bounded_metadata(callee_module),
        callee.identity.relative_entry, bounded_metadata(target.architecture), target.pointer_width,
        callee.signature.calling_convention.name.empty() ? "unknown" : callee.signature.calling_convention.name,
        callee.parameter_types.size(), parameter_details, snapshot_type_kind_name(callee.return_type.kind),
        callee.return_type.size, return_fingerprint, return_storage, reason);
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
                                          "Use a returning Windows x64 function with positional integer, "
                                          "floating-point or resolved pointer values; pointer bodies must be "
                                          "supported and argument-rooted."));
    };
    if (!target.function.signature)
        return unsupported("The target function has no analyzed prototype.");
    auto& signature = *target.function.signature;
    if (target.pointer_width != 64U || target.byte_order != core::SnapshotByteOrder::little_endian ||
        target.architecture.find("x86:LE:64") == std::string::npos)
        return unsupported("Only little-endian Windows x64 targets are supported by this extractor.");
    if (signature.variadic || signature.no_return || target.function.no_return)
        return unsupported("Variadic and non-returning prototypes are outside the supported ABI.");
    if (target.parameter_types.size() != signature.parameters.size())
        return unsupported("The prototype has unresolved parameter types.");
    normalize_windows_x64_implicit_this(signature, target.parameter_types);
    if (!is_windows_x64_register_calling_convention(signature.calling_convention.name))
        return unsupported("The function calling convention is not the verified Windows x64 register convention.");
    if (target.parameter_types.size() != signature.parameters.size())
        return unsupported("Implicit receiver normalization produced inconsistent ABI parameter metadata.");
    const bool default_windows_x64_convention =
        is_windows_x64_register_calling_convention(signature.calling_convention.name);
    ScalarAbiPlan plan;
    // The proof rewrites only matched PUSH/POP register-save traffic into an isolated synthetic storage space.
    // Replay still observes the original machine LOAD/STORE, so retain those exact operation identities for the
    // concrete access audit instead of treating every stack-looking address as harmless.
    plan.normalized_stack_memory_operations = normalized_stack_memory_operation_identities(target.instructions);
    // A user-assigned source prototype is an explicit arity contract; dead or reused volatile registers must not
    // silently append positional parameters that the caller never declared.
    if (default_windows_x64_convention && signature.source != "user" && signature.parameters.size() < 4U) {
        const auto entry_parameters = infer_windows_x64_entry_register_parameters(target.instructions);
        // Some disassembler prototypes omit parameters even though entry p-code consumes their positional registers.
        // Recover only contiguous slots proven by read-before-write flow; pointer identity still requires the later
        // memory-address proof, and unsupported gaps remain conservative rather than guessed.
        for (std::size_t ordinal = signature.parameters.size(); ordinal < entry_parameters.size(); ++ordinal) {
            if (!entry_parameters[ordinal])
                break;
            const auto inferred = *entry_parameters[ordinal];
            const auto location = locate_windows_x64_argument(ordinal, inferred.floating_point, inferred.value_size,
                                                               WindowsX64ArgumentBoundary::pre_call);
            if (!location || location->kind == WindowsX64ArgumentLocationKind::stack_slot)
                break;
            const auto type_id = core::DataTypeId{std::format("undefined{}", inferred.value_size)};
            signature.parameters.push_back(core::FunctionParameter{
                .name = std::format("arg{}", ordinal),
                .type = type_id,
                .storage = {core::StorageLocation{"register", location->register_space_offset,
                                                  inferred.value_size}},
                .ordinal = static_cast<std::uint32_t>(ordinal),
            });
            target.parameter_types.push_back(core::contracts::TraceTestSnapshotAbiType{
                .kind = inferred.floating_point ? core::DataTypeKind::floating_point : core::DataTypeKind::unknown,
                .size = inferred.value_size,
            });
            ++plan.inferred_entry_register_parameter_count;
        }
    }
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
        const bool opaque_data_pointer =
            type.kind == core::DataTypeKind::pointer && type.size == sizeof(std::uint64_t) &&
            (type.pointee_kind == core::DataTypeKind::void_type || type.pointee_kind == core::DataTypeKind::unknown);
        const bool function_pointer =
            type.kind == core::DataTypeKind::pointer && type.size == sizeof(std::uint64_t) &&
            type.pointee_kind == core::DataTypeKind::function_definition && !type.pointee_fingerprint.empty();
        const bool opaque_address_candidate =
            (type.kind == core::DataTypeKind::unknown || opaque_data_pointer) &&
            type.size == sizeof(std::uint64_t);
        const bool address_sized_pointer = scalar_pointer || opaque_data_pointer || function_pointer;
        const auto register_size =
            address_sized_pointer ? static_cast<std::uint32_t>(sizeof(std::uint64_t)) : type.size;
        const auto location =
            locate_windows_x64_argument(ordinal, floating_scalar, register_size, WindowsX64ArgumentBoundary::pre_call);
        // Decompiler-recovered C declarations carry type and width but no explicit storage. A recognized x64
        // convention supplies the missing register fact. Stack arguments are located from the TTD callback boundary,
        // because a formal stack-space offset may be relative to a decompiler frame rather than callback RSP.
        if (parameter.storage.empty() && default_windows_x64_convention && location &&
            location->kind != WindowsX64ArgumentLocationKind::stack_slot &&
            (!parameter.indirect || opaque_address_candidate) &&
            (scalar || floating_scalar || address_sized_pointer) &&
            register_size > 0U && register_size <= 8U) {
            parameter.storage.emplace_back("register", location->register_space_offset, register_size);
            ++plan.inferred_parameter_storage_count;
        }
        const bool storage_matches_location =
            location &&
            (location->kind == WindowsX64ArgumentLocationKind::stack_slot
                 ? (parameter.storage.empty() ||
                    (parameter.storage.size() == 1U && parameter.storage.front().space.name() == "stack" &&
                     parameter.storage.front().size == register_size))
                 : (parameter.storage.size() == 1U && parameter.storage.front().space.name() == "register" &&
                    parameter.storage.front().offset == location->register_space_offset &&
                    parameter.storage.front().size == register_size));
        if (parameter.type.empty() || (!scalar && !floating_scalar && !address_sized_pointer) || register_size == 0U ||
            register_size > 8U || (parameter.indirect && !opaque_address_candidate) || !storage_matches_location) {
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
        plan.function_pointer_arguments.push_back(function_pointer);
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
    // Discover root identity before choosing static versus observed-path memory analysis; branches must not erase
    // the fixed-offset evidence that proves an unknown eight-byte parameter is an object pointer.
    const auto address_facts = snapshot_pcode_address_facts(target.instructions);
    for (const auto ordinal : pcode_proven_opaque_pointer_arguments(target, plan, address_facts)) {
        if (plan.opaque_pointer_root_arguments[ordinal])
            continue;
        plan.opaque_pointer_root_arguments[ordinal] = true;
        ++plan.inferred_pcode_pointer_root_count;
    }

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

    bool has_memory_access = false;
    if (target.instructions.empty())
        return unsupported("The target has no decoded instruction and p-code evidence.");
    if (target.function.key.entry.offset < target.identity.relative_entry)
        return unsupported("The target entry cannot be normalized to the analyzed image base.");
    const auto preferred_image_base = target.function.key.entry.offset - target.identity.relative_entry;
    /// Identifies a decoded unconditional indirect transfer that can delegate this invocation's original return PC.
    /// @param instruction Candidate transfer in the selected target's analyzed instruction body.
    /// @return True only for a terminal one-target branch with no competing control operation in its p-code.
    const auto is_indirect_tail_transfer = [](const core::Instruction& instruction) {
        return instruction.flow.kind == core::FlowKind::indirect_branch && instruction.flow.terminal &&
               !instruction.flow.has_fallthrough &&
               std::ranges::count_if(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                   return operation.opcode == core::PcodeOpcode::branch_ind;
               }) == 1U &&
               std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                   return operation.opcode == core::PcodeOpcode::branch_ind && operation.inputs.size() == 1U;
               }) &&
               std::ranges::none_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                   return operation.opcode == core::PcodeOpcode::branch ||
                          operation.opcode == core::PcodeOpcode::cbranch ||
                          operation.opcode == core::PcodeOpcode::call ||
                          operation.opcode == core::PcodeOpcode::call_ind ||
                          operation.opcode == core::PcodeOpcode::call_other ||
                          operation.opcode == core::PcodeOpcode::return_op;
               });
    };
    /// Identifies a decoded direct jump outside the function body; the actual destination ABI is resolved per event.
    /// @param instruction Candidate unconditional transfer whose target may be an analyzed same-image callee.
    /// @return True when the destination is outside all selected-function body ranges.
    const auto is_direct_tail_transfer = [&](const core::Instruction& instruction) {
        return instruction.flow.kind == core::FlowKind::branch && instruction.flow.target &&
               instruction.flow.terminal && !instruction.flow.has_fallthrough &&
               !target.function.body.contains(*instruction.flow.target);
    };
    for (const auto& instruction : target.instructions) {
        // Whole-body admission records only metadata that can locate boundaries. Decoded semantics are checked later
        // for each concrete executed instruction, so cold SIMD, divide, userop, and filler blocks do not veto a path.
        has_memory_access |= std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
            return operation.opcode == core::PcodeOpcode::load || operation.opcode == core::PcodeOpcode::store;
        });
        const auto call_operation_count =
            std::ranges::count_if(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                return operation.opcode == core::PcodeOpcode::call;
            });
        const auto indirect_call_operation_count =
            std::ranges::count_if(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                return operation.opcode == core::PcodeOpcode::call_ind;
            });
        const bool is_direct_tail_call = is_direct_tail_transfer(instruction);
        const bool is_indirect_tail_call = is_indirect_tail_transfer(instruction);
        const bool is_tail_call = is_direct_tail_call || is_indirect_tail_call;
        // P-code is the operation replay executes; some decoders label a register-indirect CALL as direct flow and
        // attach an unresolved placeholder target, so CALLIND must take precedence over that flow classification.
        const bool has_indirect_call_pcode = indirect_call_operation_count != 0U;
        if ((instruction.flow.kind == core::FlowKind::call || is_direct_tail_call) && !has_indirect_call_pcode) {
            const auto branch_operation =
                std::ranges::find_if(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                    return operation.opcode == core::PcodeOpcode::branch;
                });
            const auto branch_operation_count =
                std::ranges::count_if(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                    return operation.opcode == core::PcodeOpcode::branch;
                });
            const bool has_single_branch_target =
                branch_operation != instruction.pcode.operations.end() && branch_operation->inputs.size() == 1U;
            const bool branch_operand_uses_static_code_space =
                has_single_branch_target && (branch_operation->inputs.front().space.name() == "const" ||
                                             branch_operation->inputs.front().space == instruction.key.address.space);
            const bool malformed_tail_branch =
                call_operation_count != 0U || branch_operation_count != 1U || !has_single_branch_target ||
                !branch_operand_uses_static_code_space || !instruction.flow.target ||
                branch_operation->inputs.front().offset != instruction.flow.target->offset ||
                std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                    return operation.opcode == core::PcodeOpcode::cbranch ||
                           operation.opcode == core::PcodeOpcode::branch_ind ||
                           operation.opcode == core::PcodeOpcode::call_ind ||
                           operation.opcode == core::PcodeOpcode::call_other ||
                           operation.opcode == core::PcodeOpcode::return_op;
                });
            const bool malformed_direct_call =
                call_operation_count != 1U || branch_operation_count != 0U ||
                std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                    return operation.opcode == core::PcodeOpcode::call_ind ||
                           operation.opcode == core::PcodeOpcode::call_other;
                });
            if (!instruction.flow.target || (is_direct_tail_call ? malformed_tail_branch : malformed_direct_call)) {
                // A malformed cold candidate is not a property of the selected execution. Its concrete transfer is
                // rejected later if TTD actually observes it and no validated boundary plan exists.
                continue;
            }
            if (is_direct_tail_call && (instruction.flow.target->space != instruction.key.address.space ||
                                        instruction.flow.target->space != target.function.key.entry.space))
                continue;
            if (instruction.flow.target->offset < preferred_image_base) {
                continue;
            }
            const auto callee_rva = instruction.flow.target->offset - preferred_image_base;
            const auto callee = std::ranges::find_if(target.call_targets, [&](const auto& candidate) {
                const bool same_image_candidate =
                    module_identity(candidate.identity.module) == module_identity(target.identity.module);
                const bool imported_candidate = candidate.identity.module.empty() &&
                                                !candidate.external_module.empty() &&
                                                !candidate.external_symbol.empty();
                return candidate.identity.relative_entry == callee_rva &&
                       (same_image_candidate || imported_candidate);
            });
            if (callee == target.call_targets.end())
                continue;
            auto normalized_callee = *callee;
            infer_default_windows_x64_callee_storage(target, normalized_callee);
            normalize_windows_x64_implicit_this(normalized_callee.signature, normalized_callee.parameter_types);
            const auto callee_abi = validate_scalar_callee_abi(target, normalized_callee);
            if (!callee_abi)
                continue;
            if (instruction.length == 0U || instruction.key.address.offset < preferred_image_base) {
                // A cold direct call cannot block this concrete invocation; its actual call boundary is still
                // resolved from TTD. Terminal tail sites need a static transfer identity to preserve the caller.
                continue;
            }
            const auto call_site_rva = instruction.key.address.offset - preferred_image_base;
            if (call_site_rva > module_size || instruction.length > module_size - call_site_rva)
                continue;
            if (is_direct_tail_call) {
                if (callee->identity == target.identity)
                    continue;
                // TTD captures the callee's positional register and stack values at this exact jump boundary, so
                // transformed or stack-passed tail arguments do not need to alias the tested function's entry ABI.
                if (plan.returns_void != callee_abi->returns_void ||
                    (!plan.returns_void &&
                     (plan.return_size != callee_abi->return_size || plan.returns_float != callee_abi->returns_float ||
                      plan.returns_pointer != callee_abi->returns_pointer)))
                    continue;
            }
            // Direct self-recursion executes in the replacement itself; only other function references become mocks.
            if (callee->identity != target.identity) {
                plan.mock_calls.push_back(SnapshotMockCallPlan{
                    .call_site_rva = call_site_rva,
                    .return_rva = is_tail_call ? 0U : call_site_rva + instruction.length,
                    .tail_call = is_tail_call,
                    .callee = callee->identity,
                });
            }
        } else if (instruction.flow.kind == core::FlowKind::indirect_call || has_indirect_call_pcode) {
            // Analyzed flow metadata is enough to create a callsite candidate. Sleigh may lower this cold site with
            // a provider-specific CALLIND shape; the observed TTD destination and boundary ABI decide whether an
            // actually executed transfer can be modeled, so a cold encoding cannot veto the selected invocation.
            if (instruction.length == 0U || instruction.key.address.offset < preferred_image_base)
                continue;
            const auto call_site_rva = instruction.key.address.offset - preferred_image_base;
            if (call_site_rva > module_size || instruction.length > module_size - call_site_rva)
                continue;

            const auto observed_result =
                infer_indirect_call_result_use(target.instructions, instruction.key.address.offset);
            // A full-body scan may cross cold branches and lose the concrete return use. The invocation's ordered
            // path proof replaces this conservative placeholder before the snapshot is published.
            plan.indirect_call_results.insert_or_assign(
                call_site_rva, observed_result.value_or(SnapshotIndirectCallResultPlan{}));

            std::size_t supported_candidate_count{};
            const auto pcode_imported_slot_rva =
                imported_indirect_call_slot_rva(instruction, preferred_image_base, module_size);
            const auto flow_imported_slot_rva = instruction.flow.target &&
                                                        instruction.flow.target->offset >= preferred_image_base
                                                    ? std::optional<std::uint64_t>{
                                                          instruction.flow.target->offset - preferred_image_base}
                                                    : std::nullopt;
            // Low-P-code proves the exact IAT load; decoder flow metadata can retain an unresolved placeholder.
            const auto imported_slot_rva = pcode_imported_slot_rva ? pcode_imported_slot_rva : flow_imported_slot_rva;
            for (const auto& callee : target.call_targets) {
                const bool same_image_candidate =
                    module_identity(callee.identity.module) == module_identity(target.identity.module);
                const bool exact_imported_slot =
                    callee.identity.module.empty() && !callee.external_module.empty() &&
                    !callee.external_symbol.empty() && imported_slot_rva &&
                    callee.identity.relative_entry == *imported_slot_rva;
                if (callee.identity == target.identity || (!same_image_candidate && !exact_imported_slot) ||
                    callee.identity.relative_entry >= module_size)
                    continue;
                const auto callee_abi = validate_scalar_callee_abi(target, callee);
                if (!callee_abi)
                    continue;
                plan.mock_calls.push_back(SnapshotMockCallPlan{
                        .call_site_rva = call_site_rva,
                        .return_rva = call_site_rva + instruction.length,
                        .indirect_call = true,
                        .callee = callee.identity,
                });
                ++supported_candidate_count;
            }
            if (supported_candidate_count == 0U) {
                // Keep the callsite eligible for replay's bounded external API resolver, but never disable argument
                // checks for an unknown same-image target; replay must resolve a concrete ABI or reject the call.
                plan.mock_calls.push_back(SnapshotMockCallPlan{
                    .call_site_rva = call_site_rva,
                    .return_rva = call_site_rva + instruction.length,
                    .indirect_call = true,
                });
            }
        } else if (is_indirect_tail_call) {
            const auto branch_indirect_count =
                std::ranges::count_if(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                    return operation.opcode == core::PcodeOpcode::branch_ind;
                });
            const bool has_one_indirect_target =
                branch_indirect_count == 1U &&
                std::ranges::any_of(instruction.pcode.operations,
                                    [](const core::PcodeOp& operation) {
                                        return operation.opcode == core::PcodeOpcode::branch_ind &&
                                               operation.inputs.size() == 1U;
                                    }) &&
                std::ranges::none_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                    return operation.opcode == core::PcodeOpcode::branch ||
                           operation.opcode == core::PcodeOpcode::cbranch ||
                           operation.opcode == core::PcodeOpcode::call ||
                           operation.opcode == core::PcodeOpcode::call_ind ||
                           operation.opcode == core::PcodeOpcode::call_other ||
                           operation.opcode == core::PcodeOpcode::return_op;
            });
            if (!has_one_indirect_target)
                continue;
            if (instruction.length == 0U || instruction.key.address.offset < preferred_image_base)
                continue;
            const auto call_site_rva = instruction.key.address.offset - preferred_image_base;
            if (call_site_rva >= module_size || instruction.length > module_size - call_site_rva)
                continue;

            // The transfer destination and transformed ABI arguments exist only at the TTD jump event. Keep one
            // generic callsite record and validate the actual same-image candidate or allowlisted external API there.
            plan.mock_calls.push_back(SnapshotMockCallPlan{
                .call_site_rva = call_site_rva,
                .return_rva = 0U,
                .tail_call = true,
                .indirect_call = true,
            });
        } else if (instruction.flow.kind == core::FlowKind::conditional_call ||
                   instruction.flow.kind == core::FlowKind::indirect_branch || call_operation_count != 0U ||
                   indirect_call_operation_count != 0U) {
            // Actual calls and indirect branches are classified from TTD's executed transfer callbacks. An unmodeled
            // transfer on the selected path will fail there; a cold transfer must not reject this invocation early.
        }
    }
    const bool has_non_tail_control_flow_branch =
        std::ranges::any_of(target.instructions, [&](const core::Instruction& instruction) {
            // Cold tail exits still need dynamic rejection if selected, but must not make sibling paths enter a
            // memory proof that treats one delegated callee as part of the tested body's straight-line execution.
            if (is_direct_tail_transfer(instruction) || is_indirect_tail_transfer(instruction))
                return false;
            return instruction.flow.kind == core::FlowKind::branch ||
                   instruction.flow.kind == core::FlowKind::conditional_branch ||
                   std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                       return operation.opcode == core::PcodeOpcode::branch ||
                              operation.opcode == core::PcodeOpcode::cbranch;
                   });
        });
    const bool has_indirect_call = std::ranges::any_of(target.instructions, [](const core::Instruction& instruction) {
        return std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
            return operation.opcode == core::PcodeOpcode::call_ind;
        });
    });
    // A call can return a pointer whose pointee is read only after the call boundary. That provenance is concrete
    // only in TTD, so defer this memory proof even when the target body has no branch or loop.
    plan.requires_dynamic_memory_plan = has_memory_access && (has_non_tail_control_flow_branch || has_indirect_call);
    if (has_memory_access && !plan.requires_dynamic_memory_plan) {
        if (const auto memory_plan = analyze_pointer_memory_accesses(target, plan, module_size); !memory_plan)
            return std::unexpected(memory_plan.error());
    }
    // Indirect markers cannot seed roots on their own; defer acceptance until the memory proof has classified each
    // unknown eight-byte positional value from the target body's actual fixed-offset address flow.
    for (std::size_t ordinal = 0U; ordinal < signature.parameters.size(); ++ordinal) {
        const auto& type = target.parameter_types[ordinal];
        const bool requires_proven_opaque_root =
            type.kind == core::DataTypeKind::pointer && type.size == sizeof(std::uint64_t) &&
            (type.pointee_kind == core::DataTypeKind::void_type || type.pointee_kind == core::DataTypeKind::unknown);
        if ((!signature.parameters[ordinal].indirect && !requires_proven_opaque_root) ||
            plan.opaque_pointer_root_arguments[ordinal] || plan.requires_dynamic_memory_plan)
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
    plan.normalized_target_signature = signature;
    plan.normalized_parameter_types = target.parameter_types;
    return plan;
}

/// Converts a root plus followed pointer-field offsets into the portable path used by the SDK arena.
/// @param root Stable argument or module-global identity that begins the path.
/// @param pointer_path Ordered pointer-field byte offsets followed to reach the terminal object.
/// @param terminal_offset Byte displacement within that terminal object.
/// @return Canonical field-offset and pointer-dereference steps without trace addresses.
} // namespace snapshot_detail
} // namespace recode::services::debugger::win_ttd::analysis
