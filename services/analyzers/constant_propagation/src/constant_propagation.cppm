// Provides bounded p-code constant propagation for function bodies and materializes only the flow and data
// references supported by the native PE analysis model. The analyzer owns path-local register, stack, and memory
// facts while AnalysisContext remains the authoritative store for references, facts, mutations, and telemetry.
export module analyzer_constant_propagation;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the p-code constant propagation analyzer declaration and implementation.
export namespace recode::analyzer {

namespace telemetry = recode::observability::telemetry;

class ConstantPropagationAnalyzer final : public Analyzer {
public:
    /// Returns the ConstantPropagationAnalyzer-compatible contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Runs bounded fixed-point symbolic propagation over affected functions.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace {

/// Orders storage locations by their structured identity without formatting temporary string keys.
struct StorageLocationOrder {
    /// Compares address space, byte offset, then width to preserve exact varnode identity.
    /// @param left First storage location in the ordered comparison.
    /// @param right Second storage location in the ordered comparison.
    /// @return True when `left` belongs before `right` in the ordered map.
    [[nodiscard]] bool operator()(const sleigh_runtime::Varnode& left,
                                  const sleigh_runtime::Varnode& right) const {
        if (left.space != right.space) {
            return left.space < right.space;
        }
        if (left.offset != right.offset) {
            return left.offset < right.offset;
        }
        return left.size < right.size;
    }
};

/// Holds one function's known varnode constants without allocating formatted key strings during p-code evaluation.
using ValueFacts = std::map<sleigh_runtime::Varnode, std::uint64_t, StorageLocationOrder>;

/// Holds offsets from the function-entry stack base for register and unique p-code values.
using StackOffsetFacts = std::map<sleigh_runtime::Varnode, std::int64_t, StorageLocationOrder>;

/// Holds memory constants using the existing serialized address identity to preserve its invalidation behavior.
using MemoryFacts = std::map<std::string, std::uint64_t>;

/// Tracks the latest instruction that established a value in a varnode, as Ghidra needs this to place return refs.
using LastSetFacts = std::map<sleigh_runtime::Varnode, Address, StorageLocationOrder>;

/// Retains one mapped pointer alternative and its source instruction for Ghidra's path-local reference callbacks.
/// The primary marker identifies the path that continues after Ghidra stops replaying alternate paths at a call.
struct StoredReferenceCandidate {
    /// Mapped image address carried by this path-specific value.
    std::uint64_t value{};
    /// Instruction that last established this candidate, used as the PARAM or STORE reference source.
    Address source{};
    /// Operand selected by Ghidra for the last-setting instruction, when its decoded form identifies one.
    std::optional<std::size_t> operand_index;
    /// Marks the first CFG path retained as the continuing path after a joined call.
    bool primary{};

    /// Compares candidate facts so CFG states can detect when a join changed.
    /// @param other Candidate fact to compare with this value and source.
    /// @return True when the candidate identity and continuation role are equal.
    [[nodiscard]] bool operator==(const StoredReferenceCandidate& other) const = default;
};

/// Preserves wide Ghidra-style branch fan-in while bounding per-varnode reference-only state at 32 candidates.
constexpr std::size_t kMaxStoredReferenceCandidatesPerVarnode = 32U;

/// Holds mapped pointer alternatives and their source instructions for each p-code storage location.
using StoredReferenceCandidates =
    std::map<sleigh_runtime::Varnode, std::vector<StoredReferenceCandidate>, StorageLocationOrder>;

/// Inserts one distinct candidate while preserving a single primary path and the fixed per-varnode memory bound.
/// @param candidates Candidate facts already retained for the same varnode.
/// @param candidate New candidate to add, including its Ghidra source address and path role.
/// @param inserted Output set to true when a new candidate occupies a slot.
/// @return True when the candidate is represented after the call; false when the bounded set dropped it.
[[nodiscard]] bool add_stored_reference_candidate(std::vector<StoredReferenceCandidate>& candidates,
                                                  StoredReferenceCandidate candidate, bool& inserted) {
    inserted = false;
    auto existing = candidates.end();
    auto replaceable = candidates.end();
    bool already_has_primary = false;
    for (auto current = candidates.begin(); current != candidates.end(); ++current) {
        already_has_primary = already_has_primary || current->primary;
        if (existing == candidates.end() && current->value == candidate.value && current->source == candidate.source) {
            existing = current;
        }
        if (replaceable == candidates.end() && !current->primary) {
            replaceable = current;
        }
    }
    if (existing != candidates.end()) {
        existing->primary = existing->primary || (candidate.primary && !already_has_primary);
        return true;
    }

    if (candidate.primary && already_has_primary) {
        candidate.primary = false;
    }
    if (candidates.size() >= kMaxStoredReferenceCandidatesPerVarnode) {
        if (!candidate.primary) {
            return false;
        }
        if (replaceable == candidates.end()) {
            return false;
        }
        *replaceable = candidate;
        inserted = true;
        return true;
    }
    candidates.push_back(candidate);
    inserted = true;
    return true;
}

/// Truncates a raw value to one p-code storage width before sign interpretation.
/// @param value Raw integer bits returned by the p-code evaluator.
/// @param size Destination width in bytes; zero and widths of at least eight preserve all bits.
/// @return The width-limited bit pattern used by constant and displacement evaluation.
[[nodiscard]] std::uint64_t truncate_value(std::uint64_t value, std::uint32_t size);

/// Converts an immediate or concrete fact to a signed byte displacement at its p-code width.
/// @param varnode Immediate or storage value whose bits may encode a signed stack displacement.
/// @param values Concrete facts associated with register or unique varnodes in the current flow state.
/// @return Sign-extended displacement when the value is known; otherwise no value.
[[nodiscard]] std::optional<std::int64_t> signed_displacement(const sleigh_runtime::Varnode& varnode,
                                                               const ValueFacts& values) {
    std::optional<std::uint64_t> raw;
    if (varnode.space.name() == "const") {
        raw = truncate_value(varnode.offset, varnode.size);
    } else if (const auto fact = values.find(varnode); fact != values.end()) {
        raw = fact->second;
    }
    if (!raw || varnode.size == 0U || varnode.size > sizeof(std::uint64_t)) {
        return std::nullopt;
    }
    const auto bits = varnode.size * 8U;
    if (bits == 64U) {
        return std::bit_cast<std::int64_t>(*raw);
    }
    const auto mask = (std::uint64_t{1} << bits) - 1U;
    const auto sign_bit = std::uint64_t{1} << (bits - 1U);
    const auto extended = (*raw & sign_bit) == 0U ? (*raw & mask) : (*raw | ~mask);
    return static_cast<std::int64_t>(extended);
}

/// Resolves a value that remains relative to the entry stack pointer after simple p-code arithmetic.
/// @param operation P-code write whose output may preserve the symbolic stack base.
/// @param values Concrete facts used when the other arithmetic input is a register or unique temporary.
/// @param stack_offsets Existing symbolic stack offsets for the current basic-block state.
/// @return The output's new stack offset when it is a copy or stack-plus-constant expression.
[[nodiscard]] std::optional<std::int64_t> evaluate_stack_offset(const sleigh_runtime::PcodeOp& operation,
                                                                const ValueFacts& values,
                                                                const StackOffsetFacts& stack_offsets) {
    if (!operation.output || operation.inputs.empty()) {
        return std::nullopt;
    }
    const auto stack_offset_of = [&](const sleigh_runtime::Varnode& varnode) -> std::optional<std::int64_t> {
        const auto found = stack_offsets.find(varnode);
        return found == stack_offsets.end() ? std::nullopt : std::optional{found->second};
    };
    if (operation.opcode == sleigh_runtime::PcodeOpcode::copy ||
        operation.opcode == sleigh_runtime::PcodeOpcode::cast ||
        operation.opcode == sleigh_runtime::PcodeOpcode::int_zext) {
        return stack_offset_of(operation.inputs.back());
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::multiequal) {
        const auto first = stack_offset_of(operation.inputs.front());
        if (!first) {
            return std::nullopt;
        }
        for (const auto& input : operation.inputs) {
            if (stack_offset_of(input) != first) {
                return std::nullopt;
            }
        }
        return first;
    }
    if ((operation.opcode != sleigh_runtime::PcodeOpcode::int_add &&
         operation.opcode != sleigh_runtime::PcodeOpcode::int_sub) ||
        operation.inputs.size() < 2U) {
        return std::nullopt;
    }

    const auto left_offset = stack_offset_of(operation.inputs[operation.inputs.size() - 2U]);
    const auto right_offset = stack_offset_of(operation.inputs.back());
    const auto checked_offset = [](std::int64_t base, std::int64_t delta) -> std::optional<std::int64_t> {
        if ((delta > 0 && base > std::numeric_limits<std::int64_t>::max() - delta) ||
            (delta < 0 && base < std::numeric_limits<std::int64_t>::min() - delta)) {
            return std::nullopt;
        }
        return base + delta;
    };
    if (left_offset) {
        const auto displacement = signed_displacement(operation.inputs.back(), values);
        if (!displacement) {
            return std::nullopt;
        }
        if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sub &&
            *displacement == std::numeric_limits<std::int64_t>::min()) {
            return std::nullopt;
        }
        return checked_offset(*left_offset, operation.opcode == sleigh_runtime::PcodeOpcode::int_add
                                               ? *displacement
                                               : -*displacement);
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::int_add && right_offset) {
        const auto displacement = signed_displacement(operation.inputs[operation.inputs.size() - 2U], values);
        return displacement ? checked_offset(*right_offset, *displacement) : std::nullopt;
    }
    return std::nullopt;
}

/// Creates a stable key for absolute memory or a stack-relative slot in the current function.
/// @param operation LOAD or STORE operation supplying the memory space.
/// @param address P-code address varnode selected from the operation inputs.
/// @param values Concrete values known in the current flow state.
/// @param stack_offsets Symbolic stack-relative values known in the current flow state.
/// @return Memory identity when the address is concrete or stack-relative; otherwise no value.
[[nodiscard]] std::optional<std::string> memory_location_key(const sleigh_runtime::PcodeOp& operation,
                                                              const sleigh_runtime::Varnode& address,
                                                              const ValueFacts& values,
                                                              const StackOffsetFacts& stack_offsets) {
    const auto space = (operation.memory_space ? operation.memory_space->name() : std::string{"ram"}) + ":";
    if (address.space.name() == "const") {
        return space + std::to_string(address.offset);
    }
    if (const auto offset = stack_offsets.find(address); offset != stack_offsets.end()) {
        return space + "stack:" + std::to_string(offset->second);
    }
    if (const auto value = values.find(address); value != values.end()) {
        return space + std::to_string(value->second);
    }
    return std::nullopt;
}

/// Formats a varnode identity only for the historical memory-write invalidation path.
/// @param location Varnode whose prior memory fact is conditionally invalidated.
/// @return The stable legacy `space:offset:size` key used by that path.
[[nodiscard]] std::string memory_invalidation_key(const sleigh_runtime::Varnode& location) {
    return location.space.name() + ":" + std::to_string(location.offset) + ":" + std::to_string(location.size);
}

/// Truncates a value to the width of its p-code destination.
[[nodiscard]] std::uint64_t truncate_value(std::uint64_t value, std::uint32_t size) {
    if (size == 0 || size >= 8) {
        return value;
    }
    return value & ((std::uint64_t{1} << (size * 8U)) - 1U);
}

/// Maps an image pointer encoded as a VA or PE RVA to a byte-backed address in the loaded image.
/// @param value Concrete pointer bits recovered by symbolic propagation.
/// @param context Analysis image used to validate direct VAs and translate representable PE RVAs.
/// @return Mapped VA when the value points into loaded image memory; otherwise no address.
[[nodiscard]] std::optional<Address> mapped_image_address(std::uint64_t value, const AnalysisContext& context) {
    if (context.image().find_memory_region(value)) {
        return value;
    }
    if (value <= std::numeric_limits<pe::Rva>::max()) {
        const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(value));
        if (translated && context.image().find_memory_region(*translated)) {
            return *translated;
        }
    }
    return std::nullopt;
}

/// Reproduces Ghidra's operand selection for a propagated pointer source when the decoded operands expose the target.
///
/// Ghidra first matches address/scalar operands to the propagated target, then falls back to the final operand. For a
/// full argument-register ADD/SUB result, its register operand carries the computed target in the active context, so
/// the native model selects operand zero. Partial-register writes keep the instruction's final source operand.
/// @param context Listing and image metadata used to inspect the source instruction.
/// @param source Address of the instruction that last established the pointer value.
/// @param target Mapped address carried by the propagated value.
/// @param output P-code destination written by the source instruction.
/// @param argument_registers ABI argument-register storage identities used by the call reference scan.
/// @param explicit_operand P-code provider operand mapping when it is available.
/// @return Best matching operand index, or no value if the instruction record is unavailable or has no operands.
[[nodiscard]] std::optional<std::size_t> reference_operand_index(
    const AnalysisContext& context, Address source, std::uint64_t target, const sleigh_runtime::Varnode& output,
    const std::array<std::optional<sleigh_runtime::Varnode>, 4>& argument_registers,
    std::optional<std::size_t> explicit_operand) {
    if (explicit_operand) {
        return explicit_operand;
    }
    const auto found = context.instructions().find(source);
    if (found == context.instructions().end()) {
        return std::nullopt;
    }
    const auto& instruction = found->second.instruction;
    for (std::size_t index = 0; index < instruction.operands.size(); ++index) {
        const auto& operand = instruction.operands[index];
        if (!operand.value) {
            continue;
        }
        if (*operand.value == target) {
            return index;
        }
        const auto mapped_operand = mapped_image_address(*operand.value, context);
        if (mapped_operand && *mapped_operand == target) {
            return index;
        }
    }
    const bool writes_full_argument_register =
        output.space.name() == "register" &&
        std::ranges::any_of(argument_registers, [&](const auto& argument) { return argument && *argument == output; });
    if (writes_full_argument_register &&
        (instruction.mnemonic == "ADD" || instruction.mnemonic == "add" || instruction.mnemonic == "SUB" ||
         instruction.mnemonic == "sub")) {
        return 0U;
    }
    if (instruction.mnemonic == "LEA" || instruction.mnemonic == "lea") {
        return instruction.operands.size() > 1U ? std::optional<std::size_t>{1U}
                                                : std::optional<std::size_t>{0U};
    }
    return instruction.operands.empty() ? std::nullopt
                                        : std::optional<std::size_t>{instruction.operands.size() - 1U};
}

/// Checks whether two register varnodes describe overlapping bytes in the same register space.
/// @param first First register storage to compare.
/// @param second Second register storage to compare.
/// @return True when at least one byte is shared; false for different spaces or disjoint storage.
[[nodiscard]] bool register_storages_overlap(const sleigh_runtime::Varnode& first,
                                             const sleigh_runtime::Varnode& second) {
    if (first.space.name() != "register" || second.space.name() != "register" ||
        first.space != second.space) {
        return false;
    }
    return first.offset <= second.offset ? second.offset - first.offset < first.size
                                         : first.offset - second.offset < second.size;
}

/// Clears path-local facts whose register bytes are killed by a compiler specification call effect.
/// @param killed_register ABI register storage that the active compiler specification marks as call-killed.
/// @param values Definite constants that must be invalidated when they overlap the killed register.
/// @param stack_offsets Symbolic stack values that must be invalidated when their register is killed.
/// @param last_set_locations Source instructions that attributed propagated values to register writes.
/// @param reference_candidates Possible image pointers retained for reference callbacks.
/// @return Nothing; all matching facts are erased in place.
/// @post No retained fact names any byte in `killed_register`.
void invalidate_register_facts(
    const sleigh_runtime::Varnode& killed_register, ValueFacts& values, StackOffsetFacts& stack_offsets,
    LastSetFacts& last_set_locations, StoredReferenceCandidates& reference_candidates) {
    const auto overlaps_killed_storage = [&](const auto& fact) {
        return register_storages_overlap(fact.first, killed_register);
    };
    std::erase_if(values, overlaps_killed_storage);
    std::erase_if(stack_offsets, overlaps_killed_storage);
    std::erase_if(last_set_locations, overlaps_killed_storage);
    std::erase_if(reference_candidates, overlaps_killed_storage);
}

/// Propagates a partial x64 argument-register write into its tracked 64-bit parent register.
/// @param output Register varnode written by the current p-code operation.
/// @param value Known value written to `output`; an empty value invalidates any overlapping parent fact.
/// @param argument_registers ABI argument-register storages whose full-width values are inspected at calls.
/// @param values Path-local constants updated for parent argument registers.
/// @param stack_offsets Symbolic stack values invalidated when a partial write changes an argument register.
/// @param last_set_locations Path-local source instructions used to attribute Ghidra PARAM references.
/// @param reference_candidates Mapped pointer alternatives kept alongside the ordinary constant lattice.
/// @param source Instruction address that performed the partial register write.
/// @param context Image mapping used to decide whether the merged parent remains a possible image pointer.
/// @param candidate_truncations Aggregate count updated when the bounded candidate set drops an alternative.
/// @return Nothing; updates the full-width argument parent and its reference-only alternatives in place.
void propagate_partial_argument_register_write(
    const sleigh_runtime::Varnode& output, std::optional<std::uint64_t> value,
    const std::array<std::optional<sleigh_runtime::Varnode>, 4>& argument_registers, ValueFacts& values,
    StackOffsetFacts& stack_offsets, LastSetFacts& last_set_locations,
    StoredReferenceCandidates& reference_candidates, Address source, const AnalysisContext& context,
    std::size_t& candidate_truncations) {
    if (output.space.name() != "register") {
        return;
    }

    for (const auto& parent : argument_registers) {
        if (!parent || parent->space.name() != "register" || *parent == output ||
            output.offset < parent->offset || output.size >= parent->size) {
            continue;
        }
        const std::uint64_t byte_offset = output.offset - parent->offset;
        if (byte_offset > parent->size || output.size > parent->size - byte_offset) {
            continue;
        }

        const std::uint32_t bit_offset = static_cast<std::uint32_t>(byte_offset * 8U);
        const std::uint32_t write_width = output.size * 8U;
        const std::uint32_t parent_width = parent->size * 8U;
        const auto merge_partial_value = [&](std::uint64_t previous_value) -> std::optional<std::uint64_t> {
            if (parent->size == 8U && output.size == 4U && byte_offset == 0U) {
                // x64 writes to an E-register zero-extend into its 64-bit parent instead of preserving the upper half.
                return truncate_value(*value, parent->size);
            }
            if (write_width < 64U && bit_offset + write_width <= parent_width) {
            const std::uint64_t write_mask = (std::uint64_t{1} << write_width) - 1U;
            const std::uint64_t shifted_mask = write_mask << bit_offset;
                return truncate_value((previous_value & ~shifted_mask) | ((*value & write_mask) << bit_offset),
                                      parent->size);
            }
            return std::nullopt;
        };

        const auto previous = values.find(*parent);
        stack_offsets.erase(*parent);
        if (!value) {
            // An unknown write invalidates both definite values and every pointer alternative using those bytes.
            values.erase(*parent);
            last_set_locations.erase(*parent);
            reference_candidates.erase(*parent);
            continue;
        }
        if (previous == values.end()) {
            // A CFG join may discard the definite parent value while retaining bounded path alternatives for refs.
            const auto candidates = reference_candidates.find(*parent);
            if (candidates == reference_candidates.end()) {
                values.erase(*parent);
                last_set_locations.erase(*parent);
                continue;
            }
            std::vector<StoredReferenceCandidate> merged_candidates;
            merged_candidates.reserve(candidates->second.size());
            for (const StoredReferenceCandidate& candidate : candidates->second) {
                const auto merged = merge_partial_value(candidate.value);
                if (!merged || !mapped_image_address(*merged, context)) {
                    continue;
                }
                bool inserted = false;
                if (!add_stored_reference_candidate(
                        merged_candidates,
                        StoredReferenceCandidate{*merged, source,
                                                 reference_operand_index(context, source, *merged, output,
                                                                         argument_registers, std::nullopt),
                                                 candidate.primary},
                        inserted)) {
                    ++candidate_truncations;
                }
            }
            if (merged_candidates.empty()) {
                reference_candidates.erase(*parent);
            } else {
                reference_candidates[*parent] = std::move(merged_candidates);
            }
            values.erase(*parent);
            last_set_locations.erase(*parent);
            continue;
        }

        const auto merged = merge_partial_value(previous->second);
        if (!merged) {
            // Unsupported alias widths must not preserve a stale parent value as if the write had not happened.
            values.erase(*parent);
            last_set_locations.erase(*parent);
            reference_candidates.erase(*parent);
            continue;
        }

        values[*parent] = *merged;
        last_set_locations[*parent] = source;
        reference_candidates.erase(*parent);
    }
}

/// Adds a Ghidra-style analysis DATA reference when propagated pointer bits name a directly mapped address.
/// @param context Analysis state that owns and deduplicates reference identities.
/// @param source Instruction that stored the pointer or last established a returned pointer value.
/// @param value Concrete address bits recovered by symbolic propagation, interpreted in the active address space.
/// @return True when a directly mapped reference was newly inserted or existing reference evidence changed. A value
///         outside loaded memory is not rebased as a PE RVA because Ghidra's `makeReference()` uses the raw address
///         space offset and rejects speculative data targets absent from memory.
[[nodiscard]] bool add_mapped_data_reference(AnalysisContext& context, Address source, std::uint64_t value) {
    if (!context.image().find_memory_region(value)) {
        return false;
    }
    const Address target = value;
    // Ghidra resolves these value-derived DATA references to operand zero when the instruction has a visible
    // operand, so retaining that index preserves duplicate identity with its Listing reference model.
    return context.add_reference(Reference{source, target, ReferenceKind::data, std::size_t{0}, std::nullopt,
                                           FlowOverride::none, true});
}

/// Evaluates one concrete p-code operation when its required inputs are known.
/// @param operation P-code operation whose output is evaluated, including any explicit memory space.
/// @param values Concrete register and temporary facts reaching this operation along the current path.
/// @param memory Concrete and stack-relative memory facts retained for the current path.
/// @param stack_offsets Symbolic stack-base offsets used to resolve local stack slots without absolute addresses.
/// @param context PE image and mapping used to read immutable memory when LOAD has a concrete address.
/// @return Concrete output bits when the operation can be resolved; otherwise no value.
[[nodiscard]] std::optional<std::uint64_t> evaluate_operation(const sleigh_runtime::PcodeOp& operation,
                                                              const ValueFacts& values,
                                                              const MemoryFacts& memory,
                                                              const StackOffsetFacts& stack_offsets,
                                                              const AnalysisContext& context) {
    const auto value_of = [&](const sleigh_runtime::Varnode& varnode) -> std::optional<std::uint64_t> {
        if (varnode.space.name() == "const") {
            return truncate_value(varnode.offset, varnode.size);
        }
        const auto value = values.find(varnode);
        if (value != values.end()) {
            return value->second;
        }
        if (varnode.space.name() == "ram") {
            // SymbolicPropogator resolves address varnodes through the active memory state and then the Listing's
            // memory. This path is required for p-code COPY from statically addressed pointer cells.
            const auto memory_key = std::string{"ram:"} + std::to_string(varnode.offset);
            if (const auto stored = memory.find(memory_key); stored != memory.end()) {
                return truncate_value(stored->second, varnode.size);
            }
            if (varnode.size != 1U && varnode.size != 2U && varnode.size != 4U && varnode.size != 8U) {
                return std::nullopt;
            }
            const auto address = mapped_image_address(varnode.offset, context);
            if (!address) {
                return std::nullopt;
            }
            const auto bytes = context.image().read_memory(*address, varnode.size);
            if (!bytes) {
                return std::nullopt;
            }
            std::uint64_t loaded = 0;
            for (std::size_t index = 0; index < bytes->size(); ++index) {
                loaded |= static_cast<std::uint64_t>((*bytes)[index]) << (index * 8U);
            }
            // Ghidra deliberately refuses zero values read from memory so null and flag cells do not become pointers.
            return loaded == 0U ? std::nullopt : std::optional<std::uint64_t>{loaded};
        }
        return std::nullopt;
    };
    if (operation.opcode == sleigh_runtime::PcodeOpcode::copy ||
        operation.opcode == sleigh_runtime::PcodeOpcode::cast ||
        operation.opcode == sleigh_runtime::PcodeOpcode::int_zext) {
        if (operation.inputs.empty()) {
            return std::nullopt;
        }
        return value_of(operation.inputs.back());
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sext) {
        if (operation.inputs.empty()) {
            return std::nullopt;
        }
        const auto value = value_of(operation.inputs.back());
        if (!value || !operation.output || operation.inputs.back().size >= operation.output->size ||
            operation.inputs.back().size == 0 || operation.inputs.back().size >= 8) {
            return value;
        }
        const auto source_bits = operation.inputs.back().size * 8U;
        const auto source_mask = (std::uint64_t{1} << source_bits) - 1U;
        const auto sign_bit = std::uint64_t{1} << (source_bits - 1U);
        return (*value & sign_bit) == 0 ? *value : (*value | ~source_mask);
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::int_two_comp ||
        operation.opcode == sleigh_runtime::PcodeOpcode::int_negate ||
        operation.opcode == sleigh_runtime::PcodeOpcode::bool_negate) {
        if (operation.inputs.empty())
            return std::nullopt;
        const auto value = value_of(operation.inputs.back());
        if (!value)
            return std::nullopt;
        if (operation.opcode == sleigh_runtime::PcodeOpcode::bool_negate)
            return *value == 0;
        if (operation.opcode == sleigh_runtime::PcodeOpcode::int_negate)
            return ~*value;
        return std::uint64_t{0} - *value;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::load) {
        if (operation.inputs.empty()) {
            return std::nullopt;
        }
        if (const auto key = memory_location_key(operation, operation.inputs.back(), values, stack_offsets)) {
            if (const auto stored = memory.find(*key); stored != memory.end()) {
                return stored->second;
            }
        }
        const auto address = value_of(operation.inputs.back());
        if (!address) {
            return std::nullopt;
        }
        const auto key = (operation.memory_space ? operation.memory_space->name() : std::string{"ram"}) + ":" +
                         std::to_string(*address);
        if (const auto stored = memory.find(key); stored != memory.end()) {
            return stored->second;
        }
        const auto mapped = mapped_image_address(*address, context);
        if (!mapped || !operation.output) {
            return std::nullopt;
        }
        const auto bytes = context.image().read_memory(*mapped, operation.output->size);
        if (!bytes) {
            return std::nullopt;
        }
        std::uint64_t loaded = 0;
        for (std::size_t index = 0; index < bytes->size() && index < sizeof(loaded); ++index) {
            loaded |= static_cast<std::uint64_t>((*bytes)[index]) << (index * 8U);
        }
        return loaded;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::multiequal) {
        if (operation.inputs.empty()) {
            return std::nullopt;
        }
        const auto first = value_of(operation.inputs.front());
        if (!first) {
            return std::nullopt;
        }
        for (const auto& input : operation.inputs) {
            if (value_of(input) != first) {
                return std::nullopt;
            }
        }
        return first;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::piece) {
        if (operation.inputs.size() < 2) {
            return std::nullopt;
        }
        const auto high = value_of(operation.inputs[operation.inputs.size() - 2]);
        const auto low = value_of(operation.inputs.back());
        if (!high || !low) {
            return std::nullopt;
        }
        const auto low_bits = operation.inputs.back().size * 8U;
        return low_bits >= 64 ? *low : (*high << low_bits) | *low;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::subpiece) {
        if (operation.inputs.size() < 2) {
            return std::nullopt;
        }
        const auto value = value_of(operation.inputs.front());
        const auto offset = value_of(operation.inputs.back());
        if (!value || !offset || *offset >= 8) {
            return std::nullopt;
        }
        return *value >> (*offset * 8U);
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::ptradd ||
        operation.opcode == sleigh_runtime::PcodeOpcode::ptrsub) {
        if (operation.inputs.size() < 3) {
            return std::nullopt;
        }
        const auto base = value_of(operation.inputs[0]);
        const auto index = value_of(operation.inputs[1]);
        const auto element_size = value_of(operation.inputs[2]);
        if (!base || !index || !element_size) {
            return std::nullopt;
        }
        const auto displacement = *index * *element_size;
        return operation.opcode == sleigh_runtime::PcodeOpcode::ptradd ? *base + displacement : *base - displacement;
    }
    if (operation.inputs.size() < 2) {
        return std::nullopt;
    }
    const auto left = value_of(operation.inputs[operation.inputs.size() - 2]);
    const auto right = value_of(operation.inputs.back());
    if (!left || !right) {
        return std::nullopt;
    }
    switch (operation.opcode) {
        case sleigh_runtime::PcodeOpcode::int_add:
            return *left + *right;
        case sleigh_runtime::PcodeOpcode::int_sub:
            return *left - *right;
        case sleigh_runtime::PcodeOpcode::int_mult:
            return *left * *right;
        case sleigh_runtime::PcodeOpcode::int_and:
            return *left & *right;
        case sleigh_runtime::PcodeOpcode::int_or:
            return *left | *right;
        case sleigh_runtime::PcodeOpcode::int_xor:
            return *left ^ *right;
        case sleigh_runtime::PcodeOpcode::int_left:
        case sleigh_runtime::PcodeOpcode::int_right: {
            const auto width = operation.inputs[operation.inputs.size() - 2].size * 8U;
            if (width == 0 || *right >= width)
                return std::uint64_t{0};
            return operation.opcode == sleigh_runtime::PcodeOpcode::int_left ? *left << *right : *left >> *right;
        }
        case sleigh_runtime::PcodeOpcode::int_div:
            return *right == 0 ? std::nullopt : std::optional<std::uint64_t>{*left / *right};
        case sleigh_runtime::PcodeOpcode::int_rem:
            return *right == 0 ? std::nullopt : std::optional<std::uint64_t>{*left % *right};
        case sleigh_runtime::PcodeOpcode::int_equal:
            return *left == *right;
        case sleigh_runtime::PcodeOpcode::int_not_equal:
            return *left != *right;
        case sleigh_runtime::PcodeOpcode::int_less:
            return *left < *right;
        case sleigh_runtime::PcodeOpcode::int_less_equal:
            return *left <= *right;
        case sleigh_runtime::PcodeOpcode::int_sless:
        case sleigh_runtime::PcodeOpcode::int_sless_equal:
        case sleigh_runtime::PcodeOpcode::int_sdiv:
        case sleigh_runtime::PcodeOpcode::int_srem:
        case sleigh_runtime::PcodeOpcode::int_sright: {
            const auto as_signed = [](std::uint64_t value, std::uint32_t size) -> std::int64_t {
                if (size == 0 || size >= 8)
                    return static_cast<std::int64_t>(value);
                const auto bits = size * 8U;
                const auto mask = (std::uint64_t{1} << bits) - 1U;
                value &= mask;
                if ((value & (std::uint64_t{1} << (bits - 1U))) != 0)
                    value |= ~mask;
                return static_cast<std::int64_t>(value);
            };
            const auto left_signed = as_signed(*left, operation.inputs[operation.inputs.size() - 2].size);
            const auto right_signed = as_signed(*right, operation.inputs.back().size);
            if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sless)
                return left_signed < right_signed;
            if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sless_equal)
                return left_signed <= right_signed;
            if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sdiv) {
                if (right_signed == 0 ||
                    (left_signed == std::numeric_limits<std::int64_t>::min() && right_signed == -1))
                    return std::nullopt;
                return static_cast<std::uint64_t>(left_signed / right_signed);
            }
            if (operation.opcode == sleigh_runtime::PcodeOpcode::int_srem) {
                if (right_signed == 0 ||
                    (left_signed == std::numeric_limits<std::int64_t>::min() && right_signed == -1))
                    return std::nullopt;
                return static_cast<std::uint64_t>(left_signed % right_signed);
            }
            const auto width = operation.inputs[operation.inputs.size() - 2].size * 8U;
            if (width == 0 || *right >= width)
                return left_signed < 0 ? std::numeric_limits<std::uint64_t>::max() : std::uint64_t{0};
            return static_cast<std::uint64_t>(left_signed >> *right);
        }
        case sleigh_runtime::PcodeOpcode::int_carry: {
            const auto bits = operation.inputs.back().size * 8U;
            if (bits == 0 || bits > 64)
                return std::nullopt;
            if (bits == 64)
                return *left > std::numeric_limits<std::uint64_t>::max() - *right;
            return (*left & ((std::uint64_t{1} << bits) - 1U)) + (*right & ((std::uint64_t{1} << bits) - 1U)) >=
                   (std::uint64_t{1} << bits);
        }
        case sleigh_runtime::PcodeOpcode::bool_xor:
            return ((*left != 0) != (*right != 0));
        case sleigh_runtime::PcodeOpcode::bool_and:
            return ((*left != 0) && (*right != 0));
        case sleigh_runtime::PcodeOpcode::bool_or:
            return ((*left != 0) || (*right != 0));
        case sleigh_runtime::PcodeOpcode::int_scarry:
        case sleigh_runtime::PcodeOpcode::int_sborrow: {
            const auto as_signed = [](std::uint64_t value, std::uint32_t size) -> std::int64_t {
                if (size == 0 || size >= 8)
                    return static_cast<std::int64_t>(value);
                const auto bits = size * 8U;
                const auto mask = (std::uint64_t{1} << bits) - 1U;
                value &= mask;
                if ((value & (std::uint64_t{1} << (bits - 1U))) != 0)
                    value |= ~mask;
                return static_cast<std::int64_t>(value);
            };
            const auto left_signed = as_signed(*left, operation.inputs[operation.inputs.size() - 2].size);
            const auto right_signed = as_signed(*right, operation.inputs.back().size);
            if (operation.opcode == sleigh_runtime::PcodeOpcode::int_scarry) {
                return (right_signed > 0 && left_signed > std::numeric_limits<std::int64_t>::max() - right_signed) ||
                       (right_signed < 0 && left_signed < std::numeric_limits<std::int64_t>::min() - right_signed);
            }
            return (right_signed < 0 && left_signed > std::numeric_limits<std::int64_t>::max() + right_signed) ||
                   (right_signed > 0 && left_signed < std::numeric_limits<std::int64_t>::min() + right_signed);
        }
        default:
            return std::nullopt;
    }
}

/// Returns a known value and stable location key represented by a STORE operation.
/// @param operation STORE operation whose final two inputs select the address and stored value.
/// @param values Concrete varnode values reaching this write.
/// @param stack_offsets Symbolic stack-base offsets for addresses that are not absolute VAs.
/// @return Memory identity and concrete stored bits when both are known; otherwise no value.
[[nodiscard]] std::optional<std::pair<std::string, std::uint64_t>>
store_value(const sleigh_runtime::PcodeOp& operation, const ValueFacts& values,
            const StackOffsetFacts& stack_offsets) {
    if (operation.inputs.size() < 2) {
        return std::nullopt;
    }
    const auto address = operation.inputs[operation.inputs.size() - 2];
    const auto value = operation.inputs.back();
    const auto key = memory_location_key(operation, address, values, stack_offsets);
    const auto value_it = value.space.name() == "const" ? std::optional<std::uint64_t>{value.offset}
                                                        : [&]() -> std::optional<std::uint64_t> {
        const auto found = values.find(value);
        return found == values.end() ? std::nullopt : std::optional{found->second};
    }();
    if (!key || !value_it) {
        return std::nullopt;
    }
    return std::pair{*key, *value_it};
}

} // namespace

/// Returns the Constant Propagation priority and code-event contract.
AnalyzerDescriptor ConstantPropagationAnalyzer::descriptor() const {
    // Function bodies are available synchronously from CreateFunctionCmd's
    // native context implementation; original Ghidra has no body analyzer
    // prerequisite to schedule here.
    return {"Constant Propagation", 596, {EventKind::code_added, EventKind::function_added}, {}};
}

/// Runs bounded p-code symbolic propagation through the functions named by the incoming code/function events.
/// @param context Current instruction listing, function bodies, options, and constant-fact store.
/// @param events Coalesced code/function mutations whose addresses determine the function scope; empty means a
/// deliberate direct full pass used by standalone callers.
/// @param cancellation Cooperative stop token checked between functions and within each basic-block worklist.
/// @remarks Restricting each event-driven pass to changed function bodies matches Ghidra's AddressSet scheduling and
/// prevents late byte discovery from replaying the whole binary's constant propagation for every new instruction.
void ConstantPropagationAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                          CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java
    // Relevant methods: added(), flowConstants(), applyPcode(), and evaluator reference hooks.
    telemetry::Span span{"analyzer.constant_propagation", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().constant_propagation);
    span.attribute("recode.analyzer.machine", pe::machine_name(context.image().coff_header().machine));
    span.attribute("recode.analyzer.iteration_limit", std::int64_t{4096});
    std::size_t eligible_functions = 0;
    std::size_t empty_functions = 0;
    std::size_t processed_functions = 0;
    std::size_t processed_unowned_code_regions = 0;
    std::size_t unowned_regions_at_iteration_limit = 0;
    std::size_t total_blocks = 0;
    std::size_t dequeued_blocks = 0;
    std::size_t evaluated_operations = 0;
    std::size_t call_operations = 0;
    std::size_t call_stack_restorations = 0;
    std::size_t successor_joins = 0;
    std::size_t changed_joins = 0;
    std::size_t facts_attempted = 0;
    std::size_t facts_added = 0;
    std::size_t stable_facts = 0;
    std::size_t unstable_facts = 0;
    std::size_t unresolved_writes = 0;
    std::size_t call_other_operations = 0;
    std::size_t symbolic_stack_values = 0;
    std::size_t stack_memory_loads = 0;
    std::size_t stack_memory_stores = 0;
    std::size_t computed_flow_targets = 0;
    std::size_t computed_flow_targets_disassembled = 0;
    std::size_t parameter_pointer_values_considered = 0;
    std::size_t parameter_references_added = 0;
    std::size_t stored_pointer_references_added = 0;
    std::size_t stored_pointer_candidate_values_considered = 0;
    std::size_t stored_reference_candidates_joined = 0;
    std::size_t stored_reference_candidates_truncated = 0;
    std::size_t return_pointer_references_added = 0;
    std::size_t functions_at_iteration_limit = 0;
    std::size_t instructions_examined = 0;
    std::size_t progress_checkpoints = 0;
    std::size_t event_address_count = 0;
    std::size_t unowned_code_event_addresses = 0;
    std::vector<Address> unowned_code_addresses;
    const bool broad_rescan = events.empty();
    std::unordered_set<Address> affected_entries;
    bool cancelled = false;
    if (!context.options().constant_propagation) {
        span.result("disabled");
        telemetry::log(telemetry::Severity::debug, "analyzer", "Constant propagation is disabled",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"disabled"}}});
        return;
    }
    // Event addresses are instruction-level in the native manager. Resolve them to exact body owners once so a
    // code-added event outside any function cannot cause a full pass over unrelated function graphs.
    if (!broad_rescan) {
        affected_entries.reserve(context.functions().size());
        std::size_t indexed_event_addresses{};
        for (const auto& event : events) {
            event_address_count += event.addresses.size();
            for (const Address address : event.addresses) {
                ++indexed_event_addresses;
                if ((indexed_event_addresses % 16384U) == 0U && cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                const Function* function = event.kind == EventKind::function_added
                                               ? context.function_at(address)
                                               : context.function_containing(address);
                if (function != nullptr) {
                    affected_entries.insert(function->entry);
                } else if (event.kind == EventKind::code_added) {
                    ++unowned_code_event_addresses;
                    unowned_code_addresses.push_back(address);
                }
            }
            if (cancelled) {
                break;
            }
        }
    }
    if (cancelled) {
        // Cancellation during a potentially large event batch must not fall through into propagation work.
        span.attribute("recode.analyzer.event_scope", "changed_functions");
        span.attribute("recode.analyzer.event_address_count", static_cast<std::int64_t>(event_address_count));
        span.attribute("recode.analyzer.affected_function_count",
                       static_cast<std::int64_t>(affected_entries.size()));
        span.attribute("recode.analyzer.cancelled", true);
        span.result("cancelled_while_indexing_events");
        return;
    }

    /// Keeps one event-scoped Listing flow component separate from function ownership. Ghidra analyzes these
    /// instructions after removing function bodies from its AddressSet; retaining only the component's blocks lets
    /// native propagation add reference side effects without inserting a synthetic Function into AnalysisContext.
    struct UnownedFlowRegion final {
        Address entry{};
        std::vector<BasicBlock> blocks;
    };
    std::vector<UnownedFlowRegion> unowned_flow_regions;
    std::size_t unowned_code_instruction_count{};
    std::size_t unowned_basic_block_count{};
    if (!broad_rescan && !unowned_code_addresses.empty()) {
        /// Computes the exclusive next instruction address without wrapping at the PE address-space boundary.
        const auto next_instruction_address = [](Address start, std::uint32_t length) -> std::optional<Address> {
            if (length == 0U || length > std::numeric_limits<Address>::max() - start) {
                return std::nullopt;
            }
            return start + length;
        };
        /// Computes an instruction's inclusive end while keeping malformed or overflowing ranges out of the CFG.
        const auto inclusive_instruction_end = [](Address start, std::uint32_t length) -> std::optional<Address> {
            if (length == 0U || static_cast<Address>(length - 1U) > std::numeric_limits<Address>::max() - start) {
                return std::nullopt;
            }
            return start + static_cast<Address>(length - 1U);
        };
        std::ranges::sort(unowned_code_addresses);
        unowned_code_addresses.erase(std::unique(unowned_code_addresses.begin(), unowned_code_addresses.end()),
                                     unowned_code_addresses.end());
        std::vector<bool> visited(unowned_code_addresses.size(), false);
        const auto enqueue_if_unowned_and_unvisited = [&](Address target, std::vector<Address>& pending) {
            const auto candidate = std::lower_bound(unowned_code_addresses.begin(), unowned_code_addresses.end(), target);
            if (candidate == unowned_code_addresses.end() || *candidate != target) {
                return;
            }
            const auto index = static_cast<std::size_t>(std::distance(unowned_code_addresses.begin(), candidate));
            if (!visited[index]) {
                visited[index] = true;
                pending.push_back(target);
            }
        };
        const auto is_unowned_jump = [](ReferenceKind kind) {
            return kind == ReferenceKind::unconditional_jump || kind == ReferenceKind::conditional_jump ||
                   kind == ReferenceKind::computed_jump;
        };
        std::size_t unowned_addresses_examined{};
        for (std::size_t seed_index = 0; seed_index < unowned_code_addresses.size(); ++seed_index) {
            if (visited[seed_index]) {
                continue;
            }
            if ((unowned_addresses_examined % 16384U) == 0U && cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }

            // Ghidra's analyzeSet repeatedly begins at the lowest remaining instruction, flows within the set, then
            // removes the reached addresses. This bounded BFS mirrors that lifecycle and avoids merging unrelated
            // unowned code that merely arrived in the same coalesced manager callback.
            std::vector<Address> component_addresses{unowned_code_addresses[seed_index]};
            visited[seed_index] = true;
            for (std::size_t pending_index = 0; pending_index < component_addresses.size(); ++pending_index) {
                if ((unowned_addresses_examined++ % 16384U) == 0U && cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                const Address address = component_addresses[pending_index];
                const auto instruction = context.instructions().find(address);
                if (instruction == context.instructions().end()) {
                    continue;
                }
                for (const auto reference_index : instruction->second.reference_indices) {
                    const auto& reference = context.references()[reference_index];
                    if (is_unowned_jump(reference.kind)) {
                        enqueue_if_unowned_and_unvisited(reference.target, component_addresses);
                    }
                }
                const auto& decoded = instruction->second.instruction;
                if (decoded.flow.has_fallthrough || decoded.flow.kind == sleigh_runtime::FlowKind::none) {
                    if (const auto next = next_instruction_address(address, decoded.length)) {
                        enqueue_if_unowned_and_unvisited(*next, component_addresses);
                    }
                }
            }
            if (cancelled) {
                break;
            }
            std::ranges::sort(component_addresses);
            unowned_code_instruction_count += component_addresses.size();

            // Leaders reproduce the same branch, post-terminator, and gap boundaries used by the function CFG.
            std::vector<Address> block_starts{component_addresses.front()};
            for (const Address address : component_addresses) {
                const auto instruction = context.instructions().find(address);
                if (instruction == context.instructions().end()) {
                    continue;
                }
                const auto& record = instruction->second;
                const auto& decoded = record.instruction;
                for (const auto reference_index : record.reference_indices) {
                    const auto& reference = context.references()[reference_index];
                    if (is_unowned_jump(reference.kind) &&
                        std::binary_search(component_addresses.begin(), component_addresses.end(), reference.target)) {
                        block_starts.push_back(reference.target);
                    }
                }
                const bool terminates_block =
                    decoded.flow.kind == sleigh_runtime::FlowKind::branch ||
                    decoded.flow.kind == sleigh_runtime::FlowKind::conditional_branch ||
                    decoded.flow.kind == sleigh_runtime::FlowKind::indirect_branch ||
                    decoded.flow.kind == sleigh_runtime::FlowKind::return_op || decoded.flow.terminal ||
                    std::ranges::any_of(record.reference_indices, [&](std::size_t reference_index) {
                        return is_unowned_jump(context.references()[reference_index].kind);
                    });
                if (terminates_block) {
                    if (const auto next = next_instruction_address(address, decoded.length);
                        next && std::binary_search(component_addresses.begin(), component_addresses.end(), *next)) {
                        block_starts.push_back(*next);
                    }
                }
            }
            std::ranges::sort(block_starts);
            block_starts.erase(std::unique(block_starts.begin(), block_starts.end()), block_starts.end());

            UnownedFlowRegion region;
            region.entry = component_addresses.front();
            BasicBlock current;
            std::optional<Address> previous_end;
            for (const Address address : component_addresses) {
                const auto instruction = context.instructions().find(address);
                if (instruction == context.instructions().end()) {
                    continue;
                }
                const auto end = inclusive_instruction_end(address, instruction->second.instruction.length)
                                     .value_or(address);
                const bool new_block = current.instructions.empty() || !previous_end || address != *previous_end ||
                                       std::binary_search(block_starts.begin(), block_starts.end(), address);
                if (new_block && !current.instructions.empty()) {
                    region.blocks.push_back(std::move(current));
                    current = BasicBlock{};
                }
                if (current.instructions.empty()) {
                    current.start = address;
                }
                current.instructions.push_back(address);
                current.end = end;
                previous_end = end == std::numeric_limits<Address>::max() ? std::nullopt
                                                                           : std::optional<Address>{end + 1U};
            }
            if (!current.instructions.empty()) {
                region.blocks.push_back(std::move(current));
            }

            // Flow references are retained only when their target is in this unowned component; calls still resume
            // at fallthrough, while a shared-return override suppresses that ordinary continuation.
            std::vector<Address> actual_block_starts;
            actual_block_starts.reserve(region.blocks.size());
            for (const auto& block : region.blocks) {
                actual_block_starts.push_back(block.start);
            }
            const auto is_unowned_call = [](ReferenceKind kind) {
                return kind == ReferenceKind::unconditional_call || kind == ReferenceKind::conditional_call ||
                       kind == ReferenceKind::computed_call || kind == ReferenceKind::external;
            };
            for (auto& block : region.blocks) {
                if (block.instructions.empty()) {
                    continue;
                }
                const Address last = block.instructions.back();
                const auto instruction = context.instructions().find(last);
                if (instruction == context.instructions().end()) {
                    continue;
                }
                const auto& record = instruction->second;
                for (const auto reference_index : record.reference_indices) {
                    const auto& reference = context.references()[reference_index];
                    if (is_unowned_jump(reference.kind) &&
                        std::binary_search(actual_block_starts.begin(), actual_block_starts.end(), reference.target)) {
                        block.successors.push_back(reference.target);
                    }
                }
                const bool call_return = std::ranges::any_of(record.reference_indices, [&](std::size_t index) {
                    const auto& reference = context.references()[index];
                    return is_unowned_call(reference.kind) && reference.flow_override == FlowOverride::call_return;
                });
                if (!call_return && (record.instruction.flow.has_fallthrough ||
                                     record.instruction.flow.kind == sleigh_runtime::FlowKind::none)) {
                    if (const auto next = next_instruction_address(last, record.instruction.length);
                        next && std::binary_search(actual_block_starts.begin(), actual_block_starts.end(), *next)) {
                        block.successors.push_back(*next);
                    }
                }
                std::ranges::sort(block.successors);
                block.successors.erase(std::unique(block.successors.begin(), block.successors.end()),
                                       block.successors.end());
            }
            unowned_basic_block_count += region.blocks.size();
            unowned_flow_regions.push_back(std::move(region));
        }
    }
    if (cancelled) {
        unowned_flow_regions.clear();
        unowned_code_instruction_count = 0U;
        unowned_basic_block_count = 0U;
    }

    /// Describes one function-owned or event-scoped unowned flow unit without changing Listing ownership.
    struct FlowUnit final {
        Address entry{};
        const std::vector<BasicBlock>* blocks{};
        bool function_owned{};
    };
    std::vector<FlowUnit> flow_units;
    flow_units.reserve(context.functions().size() + unowned_flow_regions.size());
    for (const auto& [entry, function] : context.functions()) {
        static_cast<void>(entry);
        if (function.blocks.empty()) {
            ++empty_functions;
            continue;
        }
        if (broad_rescan || affected_entries.contains(function.entry)) {
            ++eligible_functions;
            total_blocks += function.blocks.size();
            flow_units.push_back(FlowUnit{function.entry, &function.blocks, true});
        }
    }
    for (const auto& region : unowned_flow_regions) {
        if (!region.blocks.empty()) {
            total_blocks += region.blocks.size();
            flow_units.push_back(FlowUnit{region.entry, &region.blocks, false});
        }
    }
    const std::size_t eligible_flow_units = flow_units.size();
    span.attribute("recode.analyzer.event_scope", broad_rescan ? "all_functions" : "changed_functions");
    span.attribute("recode.analyzer.event_address_count", static_cast<std::int64_t>(event_address_count));
    span.attribute("recode.analyzer.affected_function_count", static_cast<std::int64_t>(eligible_functions));
    span.attribute("recode.analyzer.unowned_code_event_address_count",
                   static_cast<std::int64_t>(unowned_code_event_addresses));
    span.attribute("recode.analyzer.unowned_code_unique_address_count",
                   static_cast<std::int64_t>(unowned_code_addresses.size()));
    span.attribute("recode.analyzer.unowned_code_instruction_count",
                   static_cast<std::int64_t>(unowned_code_instruction_count));
    span.attribute("recode.analyzer.unowned_code_region_count",
                   static_cast<std::int64_t>(unowned_flow_regions.size()));
    span.attribute("recode.analyzer.unowned_basic_block_count",
                   static_cast<std::int64_t>(unowned_basic_block_count));
    std::optional<sleigh_runtime::Varnode> stack_pointer_register;
    std::optional<sleigh_runtime::Varnode> return_value_register;
    if (context.image().coff_header().machine == pe::Machine::amd64) {
        stack_pointer_register = context.register_storage("RSP");
        return_value_register = context.register_storage("RAX");
    } else if (context.image().coff_header().machine == pe::Machine::i386) {
        stack_pointer_register = context.register_storage("ESP");
        return_value_register = context.register_storage("EAX");
    }
    // Ghidra obtains unknown-signature Windows x64 argument locations from the compiler specification. Those first
    // four locations are the ABI's RCX, RDX, R8, and R9 registers; caching their Sleigh storage avoids repeated name
    // resolution in the p-code call loop.
    std::array<std::optional<sleigh_runtime::Varnode>, 4> call_argument_registers{};
    std::array<std::optional<sleigh_runtime::Varnode>, 2> call_killed_registers{};
    if (context.image().coff_header().machine == pe::Machine::amd64) {
        constexpr std::array<std::string_view, 4> argument_register_names{"RCX", "RDX", "R8", "R9"};
        for (std::size_t index = 0; index < argument_register_names.size(); ++index) {
            call_argument_registers[index] = context.register_storage(argument_register_names[index]);
        }
        // Ghidra's x86-64 Windows default prototype lists only RAX and XMM0 as killed by a call. Matching that
        // compiler-spec set preserves argument-register facts such as RDX across unknown callees.
        constexpr std::array<std::string_view, 2> call_killed_register_names{"RAX", "XMM0"};
        for (std::size_t index = 0; index < call_killed_register_names.size(); ++index) {
            call_killed_registers[index] = context.register_storage(call_killed_register_names[index]);
        }
    }
    span.attribute("recode.analyzer.stack_pointer_available", stack_pointer_register.has_value());
    span.attribute("recode.analyzer.return_value_register_available", return_value_register.has_value());
    const auto publish_work_progress = [&](std::string phase, bool is_final = false) {
        ++progress_checkpoints;
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Constant Propagation",
            .phase = std::move(phase),
            .completed = processed_functions + processed_unowned_code_regions,
            .total = eligible_flow_units,
            .instructions_examined = instructions_examined,
            .functions_examined = processed_functions,
            .is_final = is_final,
        });
    };
    publish_work_progress(broad_rescan ? "preparing full constant-propagation pass"
                                       : "indexing changed functions and unowned Listing code");
    for (const auto& flow_unit : flow_units) {
        const Address entry = flow_unit.entry;
        const auto& blocks = *flow_unit.blocks;
        if (flow_unit.function_owned) {
            ++processed_functions;
        } else {
            ++processed_unowned_code_regions;
        }
        const std::size_t processed_flow_units = processed_functions + processed_unowned_code_regions;
        if (processed_flow_units == 1U || (processed_flow_units % 128U) == 0U) {
            publish_work_progress(std::format("propagating constants in {} 0x{:X}",
                                              flow_unit.function_owned ? "function" : "unowned code", entry));
        }
        struct FlowState {
            /// Constant values associated with register, unique, and other p-code storage locations.
            ValueFacts values;
            /// Stack-base-relative values preserve stack memory identity without inventing an absolute address.
            StackOffsetFacts stack_offsets;
            /// Constant values stored at concrete memory-space addresses along this path.
            MemoryFacts memory;
            /// Last instruction that assigned each known storage value, used to match Ghidra's return reference source.
            LastSetFacts last_set_locations;
            /// Mapped pointer values from predecessor paths, used only for stored-reference callbacks.
            StoredReferenceCandidates stored_reference_candidates;
            /// Selects the preferred sequential path when a later branch join needs reference-only alternatives.
            bool reference_path_primary{true};
            /// Whether all predecessors agree on the facts represented by this state.
            bool path_stable{true};
        };
        // The worklist repeatedly revisits blocks, so resolve their starts once instead of linearly searching the
        // current flow unit's complete block vector on every dequeue.
        std::unordered_map<Address, const BasicBlock*> blocks_by_start;
        blocks_by_start.reserve(blocks.size());
        for (const auto& block : blocks) {
            blocks_by_start.try_emplace(block.start, &block);
        }
        std::map<Address, FlowState> incoming;
        std::deque<Address> worklist;
        FlowState entry_state;
        if (stack_pointer_register) {
            // Ghidra's VarnodeContext treats an unknown stack register as a symbolic address space. Zero here means
            // function-entry RSP/ESP, so equal stack slots can match across later adjustments and memory operations.
            entry_state.stack_offsets.emplace(*stack_pointer_register, 0);
        }
        incoming.emplace(blocks.front().start, std::move(entry_state));
        worklist.push_back(blocks.front().start);
        std::size_t iterations = 0;
        const std::size_t iteration_limit = flow_unit.function_owned
                                                ? 4096U
                                                : std::max<std::size_t>(4096U, blocks.size() * 4U);
        while (!worklist.empty() && iterations++ < iteration_limit) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            ++dequeued_blocks;
            if ((dequeued_blocks % 4096U) == 0U) {
                publish_work_progress(std::format("propagating constants in {} 0x{:X}",
                                                  flow_unit.function_owned ? "function" : "unowned code", entry));
            }
            const Address block_start = worklist.front();
            worklist.pop_front();
            const auto block_it = blocks_by_start.find(block_start);
            if (block_it == blocks_by_start.end()) {
                continue;
            }
            FlowState state = incoming.at(block_start);
            for (const Address address : block_it->second->instructions) {
                ++instructions_examined;
                if ((instructions_examined % 65536U) == 0U) {
                    publish_work_progress(std::format("propagating constants in {} 0x{:X}",
                                                      flow_unit.function_owned ? "function" : "unowned code", entry));
                }
                const auto instruction = context.instructions().find(address);
                if (instruction == context.instructions().end())
                    continue;
                const auto flow_kind = instruction->second.instruction.flow.kind;
                const bool restore_windows_x64_stack_after_call =
                    stack_pointer_register && context.image().coff_header().machine == pe::Machine::amd64 &&
                    (flow_kind == sleigh_runtime::FlowKind::call ||
                     flow_kind == sleigh_runtime::FlowKind::conditional_call ||
                     flow_kind == sleigh_runtime::FlowKind::indirect_call);
                std::optional<std::int64_t> caller_stack_offset;
                std::optional<std::uint64_t> caller_stack_value;
                std::optional<Address> caller_stack_last_set;
                if (restore_windows_x64_stack_after_call) {
                    const auto stack_offset = state.stack_offsets.find(*stack_pointer_register);
                    if (stack_offset != state.stack_offsets.end()) {
                        caller_stack_offset = stack_offset->second;
                    }
                    const auto stack_value = state.values.find(*stack_pointer_register);
                    if (stack_value != state.values.end()) {
                        caller_stack_value = stack_value->second;
                    }
                    const auto last_set = state.last_set_locations.find(*stack_pointer_register);
                    if (last_set != state.last_set_locations.end()) {
                        caller_stack_last_set = last_set->second;
                    }
                }
                for (const auto& operation : instruction->second.instruction.pcode) {
                    ++evaluated_operations;
                    if (operation.opcode == sleigh_runtime::PcodeOpcode::branch_ind ||
                        operation.opcode == sleigh_runtime::PcodeOpcode::call_ind) {
                        // SymbolicPropogator resolves a constant BRANCHIND/CALLIND target before resuming or
                        // clobbering call state. Restrict native flow materialization to mapped executable code;
                        // indirect IAT slots remain the responsibility of Reference's external-call path.
                        if (!operation.inputs.empty()) {
                            const auto& target_input = operation.inputs.back();
                            std::optional<std::uint64_t> raw_target;
                            if (target_input.space.name() == "const") {
                                raw_target = truncate_value(target_input.offset, target_input.size);
                            } else if (const auto fact = state.values.find(target_input); fact != state.values.end()) {
                                raw_target = fact->second;
                            }
                            // Ghidra keeps this value as an offset in the instruction's address space; treating a
                            // small offset as a PE RVA would invent a flow destination absent from CALLIND semantics.
                            std::optional<Address> target;
                            if (raw_target && context.executable_region(*raw_target)) {
                                target = *raw_target;
                            }
                            if (target && !context.is_external_iat_address(*target)) {
                                const bool is_call = operation.opcode == sleigh_runtime::PcodeOpcode::call_ind;
                                const auto fallthrough =
                                    is_call && instruction->second.instruction.length <=
                                                   std::numeric_limits<Address>::max() - address
                                        ? std::optional<Address>{address + instruction->second.instruction.length}
                                        : std::nullopt;
                                const ReferenceKind kind = is_call ? ReferenceKind::computed_call
                                                                    : ReferenceKind::computed_jump;
                                static_cast<void>(context.add_reference(
                                    Reference{address, *target, kind, std::nullopt, fallthrough,
                                              FlowOverride::none, true}));
                                ++computed_flow_targets;
                                computed_flow_targets_disassembled += context.disassemble_flow(*target);
                            }
                        }
                        if (operation.opcode == sleigh_runtime::PcodeOpcode::branch_ind) {
                            continue;
                        }
                    }
                    if (operation.opcode == sleigh_runtime::PcodeOpcode::call ||
                        operation.opcode == sleigh_runtime::PcodeOpcode::call_ind) {
                        // SymbolicPropogator.addParamReferences() records mapped pointer values in default register
                        // argument locations before call-clobber invalidation, using the last instruction that wrote
                        // each argument register as the PARAM reference source.
                        std::optional<std::uint64_t> call_target_value;
                        if (!operation.inputs.empty()) {
                            const auto& call_target_input = operation.inputs.front();
                            if (call_target_input.space.name() == "const") {
                                call_target_value = truncate_value(call_target_input.offset, call_target_input.size);
                            } else if (const auto known_target = state.values.find(call_target_input);
                                       known_target != state.values.end()) {
                                call_target_value = known_target->second;
                            }
                        }
                        const auto call_length = instruction->second.instruction.length;
                        const auto call_fallthrough =
                            call_length <= std::numeric_limits<Address>::max() - address
                                ? std::optional<Address>{address + call_length}
                                : std::nullopt;
                        const bool targets_fallthrough = call_target_value && call_fallthrough &&
                                                         *call_target_value == *call_fallthrough;
                        if (!targets_fallthrough) {
                            for (std::size_t argument_index = 0; argument_index < call_argument_registers.size();
                                 ++argument_index) {
                                const auto& argument_register = call_argument_registers[argument_index];
                                if (!argument_register) {
                                    continue;
                                }
                                const auto argument_value = state.values.find(*argument_register);
                                const auto candidate_set = state.stored_reference_candidates.find(*argument_register);
                                if (candidate_set != state.stored_reference_candidates.end()) {
                                    const std::optional<std::uint64_t> definite_target =
                                        argument_value == state.values.end()
                                            ? std::nullopt
                                            : std::optional<std::uint64_t>{truncate_value(
                                                  argument_value->second, argument_register->size)};
                                    for (const StoredReferenceCandidate& candidate : candidate_set->second) {
                                        ++parameter_pointer_values_considered;
                                        const auto target = truncate_value(candidate.value, argument_register->size);
                                        if ((definite_target && target != *definite_target) ||
                                            (call_target_value && target == *call_target_value) ||
                                            !context.image().find_memory_region(target)) {
                                            continue;
                                        }
                                        const Address source = candidate.source == 0U ? address : candidate.source;
                                        const std::size_t operand_index =
                                            candidate.operand_index.value_or(argument_index);
                                        if (context.add_reference(Reference{source, target,
                                                                            ReferenceKind::parameter, operand_index,
                                                                            std::nullopt, FlowOverride::none, true})) {
                                            ++parameter_references_added;
                                        }
                                    }
                                    continue;
                                }
                                if (argument_value == state.values.end()) {
                                    continue;
                                }
                                ++parameter_pointer_values_considered;
                                const auto target = truncate_value(argument_value->second, argument_register->size);
                                if ((call_target_value && target == *call_target_value) ||
                                    !context.image().find_memory_region(target)) {
                                    continue;
                                }
                                const auto last_set = state.last_set_locations.find(*argument_register);
                                const Address source = last_set == state.last_set_locations.end()
                                                           ? address
                                                           : last_set->second;
                                const std::size_t operand_index =
                                    last_set == state.last_set_locations.end()
                                        ? argument_index
                                        : reference_operand_index(context, source, target, *argument_register,
                                                                  call_argument_registers, std::nullopt)
                                              .value_or(argument_index);
                                if (context.add_reference(Reference{source, target, ReferenceKind::parameter,
                                                                    operand_index, std::nullopt,
                                                                    FlowOverride::none, true})) {
                                    ++parameter_references_added;
                                }
                            }
                        }
                        if (context.image().coff_header().machine == pe::Machine::amd64) {
                            // SymbolicPropogator clears only compiler-spec killed-by-call storage; deleting every
                            // register fact would lose Ghidra's default Windows x64 RDX value across this call.
                            for (const auto& killed_register : call_killed_registers) {
                                if (killed_register) {
                                    invalidate_register_facts(*killed_register, state.values, state.stack_offsets,
                                                              state.last_set_locations,
                                                              state.stored_reference_candidates);
                                }
                            }
                            if (!targets_fallthrough) {
                                // Ghidra replays alternate paths only through their next call; after that, the first
                                // path remains active and supplies the value used by later partial-register writes.
                                for (const auto& argument_register : call_argument_registers) {
                                    if (!argument_register) {
                                        continue;
                                    }
                                    const auto candidates =
                                        state.stored_reference_candidates.find(*argument_register);
                                    if (candidates == state.stored_reference_candidates.end()) {
                                        continue;
                                    }
                                    const auto primary = std::ranges::find_if(
                                        candidates->second,
                                        [](const StoredReferenceCandidate& candidate) { return candidate.primary; });
                                    if (primary == candidates->second.end()) {
                                        continue;
                                    }
                                    const StoredReferenceCandidate continuing_path = *primary;
                                    state.values[*argument_register] = continuing_path.value;
                                    state.last_set_locations[*argument_register] = continuing_path.source;
                                    candidates->second.assign(1U, continuing_path);
                                }
                            }
                        } else {
                            // Keep the existing conservative fallback outside the Windows x64 port scope, where
                            // this analyzer has not yet imported architecture-specific compiler-spec call effects.
                            std::erase_if(state.values, [&](const auto& item) {
                                return item.first.space == "register" &&
                                       (!stack_pointer_register || item.first != *stack_pointer_register);
                            });
                            std::erase_if(state.stack_offsets, [&](const auto& item) {
                                return item.first.space == "register" &&
                                       (!stack_pointer_register || item.first != *stack_pointer_register);
                            });
                            std::erase_if(state.last_set_locations, [&](const auto& item) {
                                return item.first.space == "register" &&
                                       (!stack_pointer_register || item.first != *stack_pointer_register);
                            });
                            std::erase_if(state.stored_reference_candidates, [&](const auto& item) {
                                return item.first.space == "register" &&
                                       (!stack_pointer_register || item.first != *stack_pointer_register);
                            });
                        }
                        if (restore_windows_x64_stack_after_call) {
                            // Ghidra's SymbolicPropogator applies call stack purge before following the caller's
                            // fall-through. On Windows x64 the caller owns cleanup, so the CALL p-code's temporary
                            // RSP decrement is balanced when the callee returns; retaining it shifts later [RSP+n]
                            // loads onto stale return-address stores and can invent computed call targets.
                            if (caller_stack_offset) {
                                state.stack_offsets[*stack_pointer_register] = *caller_stack_offset;
                            } else {
                                state.stack_offsets.erase(*stack_pointer_register);
                            }
                            if (caller_stack_value) {
                                state.values[*stack_pointer_register] = *caller_stack_value;
                            } else {
                                state.values.erase(*stack_pointer_register);
                            }
                            if (caller_stack_last_set) {
                                state.last_set_locations[*stack_pointer_register] = *caller_stack_last_set;
                            } else {
                                state.last_set_locations.erase(*stack_pointer_register);
                            }
                            state.stored_reference_candidates.erase(*stack_pointer_register);
                            ++call_stack_restorations;
                        }
                        ++call_operations;
                        continue;
                    }
                    if (operation.opcode == sleigh_runtime::PcodeOpcode::call_other) {
                        // Ghidra's CALLOTHER path applies a language fixup when present or invalidates only its output;
                        // a lock/unlock user-op with no output does not have CALL/CALLIND register-clobber semantics.
                        ++call_other_operations;
                        if (operation.output) {
                            if (operation.output->space == "ram") {
                                state.memory.erase(memory_invalidation_key(*operation.output));
                            } else {
                                state.values.erase(*operation.output);
                                state.stack_offsets.erase(*operation.output);
                            }
                            state.stored_reference_candidates.erase(*operation.output);
                            state.last_set_locations.erase(*operation.output);
                            ++unresolved_writes;
                        }
                        continue;
                    }
                    if (operation.opcode == sleigh_runtime::PcodeOpcode::store) {
                        if (operation.inputs.size() >= 2U &&
                            state.stack_offsets.contains(operation.inputs[operation.inputs.size() - 2U])) {
                            ++stack_memory_stores;
                        }
                        const auto key = operation.inputs.size() >= 2U
                                             ? memory_location_key(operation, operation.inputs[operation.inputs.size() - 2U],
                                                                   state.values, state.stack_offsets)
                                             : std::nullopt;
                        if (operation.inputs.size() >= 2U &&
                            (!operation.memory_space || operation.memory_space->name() != "register")) {
                            const auto& stored_value = operation.inputs.back();
                            // Ghidra's addStoredReferences() needs a known value but does not require its destination
                            // varnode to resolve; each mapped value from a feasible predecessor path can add an edge.
                            const auto candidates = state.stored_reference_candidates.find(stored_value);
                            if (candidates != state.stored_reference_candidates.end()) {
                                for (const StoredReferenceCandidate& candidate : candidates->second) {
                                    ++stored_pointer_candidate_values_considered;
                                    if (add_mapped_data_reference(
                                            context, address, truncate_value(candidate.value, stored_value.size))) {
                                        ++stored_pointer_references_added;
                                    }
                                }
                            } else {
                                std::optional<std::uint64_t> known_value;
                                if (stored_value.space.name() == "const") {
                                    known_value = truncate_value(stored_value.offset, stored_value.size);
                                } else if (const auto value = state.values.find(stored_value);
                                           value != state.values.end()) {
                                    known_value = value->second;
                                }
                                if (known_value) {
                                    ++stored_pointer_candidate_values_considered;
                                    if (add_mapped_data_reference(
                                            context, address, truncate_value(*known_value, stored_value.size))) {
                                        ++stored_pointer_references_added;
                                    }
                                }
                            }
                        }
                        if (const auto stored = store_value(operation, state.values, state.stack_offsets)) {
                            state.memory[stored->first] = stored->second;
                        } else if (key) {
                            // An unknown write still invalidates a prior value at an address we can identify.
                            state.memory.erase(*key);
                        }
                        continue;
                    }
                    if (operation.opcode == sleigh_runtime::PcodeOpcode::load && !operation.inputs.empty() &&
                        state.stack_offsets.contains(operation.inputs.back())) {
                        ++stack_memory_loads;
                    }
                    if (operation.opcode == sleigh_runtime::PcodeOpcode::return_op) {
                        // Ghidra's return hook reads the ABI return storage and places the DATA reference at its
                        // last write. If a CFG join discarded that source location, Ghidra falls back to RET itself.
                        if (return_value_register) {
                            const auto return_value = state.values.find(*return_value_register);
                            if (return_value != state.values.end()) {
                                const auto last_set = state.last_set_locations.find(*return_value_register);
                                const Address source = last_set == state.last_set_locations.end()
                                                           ? address
                                                           : last_set->second;
                                if (add_mapped_data_reference(context, source, return_value->second)) {
                                    ++return_pointer_references_added;
                                }
                            }
                        }
                        continue;
                    }
                    if (!operation.output)
                        continue;
                    if (const auto stack_offset = evaluate_stack_offset(operation, state.values, state.stack_offsets)) {
                        state.values.erase(*operation.output);
                        state.stored_reference_candidates.erase(*operation.output);
                        state.last_set_locations.erase(*operation.output);
                        state.stack_offsets[*operation.output] = *stack_offset;
                        ++symbolic_stack_values;
                        continue;
                    }
                    const auto value =
                        evaluate_operation(operation, state.values, state.memory, state.stack_offsets, context);
                    state.stack_offsets.erase(*operation.output);
                    if (!value) {
                        // COPY-like p-code can still carry path alternatives when the ordinary must-value lattice
                        // discarded a disagreement at a predecessor join. Preserve those may-values only for the
                        // reference side channel; they must not become a definite ConstantFact.
                        std::vector<StoredReferenceCandidate> reference_candidates;
                        const auto append_reference_candidate = [&](std::uint64_t candidate_value, bool primary) {
                            const auto normalized = truncate_value(candidate_value, operation.output->size);
                            if (!mapped_image_address(normalized, context)) {
                                return;
                            }
                            bool inserted = false;
                            if (!add_stored_reference_candidate(
                                    reference_candidates,
                                    StoredReferenceCandidate{
                                        normalized, address,
                                        reference_operand_index(context, address, normalized, *operation.output,
                                                                call_argument_registers, operation.source_operand),
                                        primary},
                                    inserted)) {
                                ++stored_reference_candidates_truncated;
                            }
                        };
                        const bool merges_inputs = operation.opcode == sleigh_runtime::PcodeOpcode::multiequal;
                        const bool copies_one_input = operation.opcode == sleigh_runtime::PcodeOpcode::copy ||
                                                      operation.opcode == sleigh_runtime::PcodeOpcode::cast ||
                                                      operation.opcode == sleigh_runtime::PcodeOpcode::int_zext;
                        if ((merges_inputs || copies_one_input) && !operation.inputs.empty()) {
                            const std::size_t first_input = merges_inputs ? 0U : operation.inputs.size() - 1U;
                            for (std::size_t input_index = first_input; input_index < operation.inputs.size();
                                 ++input_index) {
                                const auto& input = operation.inputs[input_index];
                                if (input.space.name() == "const") {
                                    append_reference_candidate(input.offset, true);
                                    continue;
                                }
                                const auto candidate_set = state.stored_reference_candidates.find(input);
                                if (candidate_set != state.stored_reference_candidates.end()) {
                                    for (const StoredReferenceCandidate& candidate : candidate_set->second) {
                                        append_reference_candidate(candidate.value, candidate.primary);
                                    }
                                    continue;
                                }
                                const auto known_input = state.values.find(input);
                                if (known_input != state.values.end()) {
                                    append_reference_candidate(known_input->second, true);
                                }
                            }
                        }
                        // An unknown/unsupported write invalidates the prior
                        // fact. Retaining it would let a stale constant flow
                        // through a divide-by-zero, unresolved load, or other
                        // non-evaluable operation, unlike SymbolicPropogator.
                        if (operation.output->space == "ram")
                            state.memory.erase(memory_invalidation_key(*operation.output));
                        else {
                            state.values.erase(*operation.output);
                            propagate_partial_argument_register_write(
                                *operation.output, std::nullopt, call_argument_registers, state.values,
                                state.stack_offsets, state.last_set_locations, state.stored_reference_candidates, address,
                                context, stored_reference_candidates_truncated);
                        }
                        if (reference_candidates.empty()) {
                            state.stored_reference_candidates.erase(*operation.output);
                        } else {
                            state.stored_reference_candidates[*operation.output] = std::move(reference_candidates);
                        }
                        state.last_set_locations.erase(*operation.output);
                        ++unresolved_writes;
                        continue;
                    }
                    const auto normalized = truncate_value(*value, operation.output->size);
                    propagate_partial_argument_register_write(
                        *operation.output, normalized, call_argument_registers, state.values, state.stack_offsets,
                        state.last_set_locations, state.stored_reference_candidates, address, context,
                        stored_reference_candidates_truncated);
                    state.values[*operation.output] = normalized;
                    state.stored_reference_candidates.erase(*operation.output);
                    state.last_set_locations[*operation.output] = address;
                    ++facts_attempted;
                    stable_facts += state.path_stable ? 1U : 0U;
                    unstable_facts += state.path_stable ? 0U : 1U;
                    if (flow_unit.function_owned) {
                        facts_added += context.add_constant_fact(ConstantFact{address, *operation.output,
                                                                              normalized, state.path_stable, entry})
                                           ? 1U
                                           : 0U;
                    }
                }
            }
            for (const Address successor : block_it->second->successors) {
                ++successor_joins;
                bool fallthrough_edge = false;
                bool alternate_conditional_edge = false;
                FlowState successor_state = state;
                if (!block_it->second->instructions.empty()) {
                    const Address predecessor = block_it->second->instructions.back();
                    const auto predecessor_instruction = context.instructions().find(predecessor);
                    if (predecessor_instruction != context.instructions().end()) {
                        const auto length = predecessor_instruction->second.instruction.length;
                        fallthrough_edge = length > 0U &&
                                           length <= std::numeric_limits<Address>::max() - predecessor &&
                                           predecessor + length == successor;
                        alternate_conditional_edge =
                            predecessor_instruction->second.instruction.flow.kind ==
                                sleigh_runtime::FlowKind::conditional_branch &&
                            predecessor_instruction->second.instruction.flow.has_fallthrough &&
                            block_it->second->successors.size() > 1U && !fallthrough_edge;
                    }
                }
                if (alternate_conditional_edge) {
                    // Ghidra follows the sequential edge immediately and queues the taken branch for later replay.
                    // Marking its pointer facts secondary preserves that traversal order across downstream blocks.
                    for (auto& [varnode, candidates] : successor_state.stored_reference_candidates) {
                        static_cast<void>(varnode);
                        for (StoredReferenceCandidate& candidate : candidates) {
                            candidate.primary = false;
                        }
                    }
                    successor_state.reference_path_primary = false;
                }
                auto target = incoming.find(successor);
                if (target == incoming.end()) {
                    incoming.emplace(successor, std::move(successor_state));
                    worklist.push_back(successor);
                    continue;
                }
                FlowState joined = target->second;
                const bool paths_match = target->second.values == successor_state.values &&
                                         target->second.stack_offsets == successor_state.stack_offsets &&
                                         target->second.memory == successor_state.memory &&
                                         target->second.last_set_locations == successor_state.last_set_locations &&
                                         target->second.stored_reference_candidates ==
                                             successor_state.stored_reference_candidates;
                std::erase_if(joined.values, [&](const auto& item) {
                    const auto other = successor_state.values.find(item.first);
                    return other == successor_state.values.end() || other->second != item.second;
                });
                std::erase_if(joined.stack_offsets, [&](const auto& item) {
                    const auto other = successor_state.stack_offsets.find(item.first);
                    return other == successor_state.stack_offsets.end() || other->second != item.second;
                });
                std::erase_if(joined.memory, [&](const auto& item) {
                    const auto other = successor_state.memory.find(item.first);
                    return other == successor_state.memory.end() || other->second != item.second;
                });
                std::erase_if(joined.last_set_locations, [&](const auto& item) {
                    const auto other = successor_state.last_set_locations.find(item.first);
                    return other == successor_state.last_set_locations.end() || other->second != item.second;
                });
                // Save mapped values only when predecessor values, sources, or prior alternatives actually diverge.
                // Ghidra replays the sequential path first and queues alternate conditional paths for later.
                const auto append_reference_facts = [&](const FlowState& source_state,
                                                        const sleigh_runtime::Varnode& varnode) {
                    const auto path_candidates = source_state.stored_reference_candidates.find(varnode);
                    if (path_candidates != source_state.stored_reference_candidates.end()) {
                        auto& joined_candidates = joined.stored_reference_candidates[varnode];
                        for (const StoredReferenceCandidate& path_candidate : path_candidates->second) {
                            StoredReferenceCandidate candidate = path_candidate;
                            candidate.primary = candidate.primary && source_state.reference_path_primary;
                            bool inserted = false;
                            if (!add_stored_reference_candidate(joined_candidates, candidate, inserted)) {
                                ++stored_reference_candidates_truncated;
                            }
                            stored_reference_candidates_joined += inserted ? 1U : 0U;
                        }
                        return;
                    }
                    const auto value = source_state.values.find(varnode);
                    if (value == source_state.values.end()) {
                        return;
                    }
                    const std::uint64_t normalized = truncate_value(value->second, varnode.size);
                    if (!mapped_image_address(normalized, context)) {
                        return;
                    }
                    const auto last_set = source_state.last_set_locations.find(varnode);
                    const Address source = last_set == source_state.last_set_locations.end() ? Address{} : last_set->second;
                    const auto operand_index = source == 0U
                                                   ? std::nullopt
                                                   : reference_operand_index(context, source, normalized, varnode,
                                                                             call_argument_registers, std::nullopt);
                    bool inserted = false;
                    if (!add_stored_reference_candidate(
                            joined.stored_reference_candidates[varnode],
                            StoredReferenceCandidate{normalized, source, operand_index,
                                                     source_state.reference_path_primary},
                            inserted)) {
                        ++stored_reference_candidates_truncated;
                    }
                    stored_reference_candidates_joined += inserted ? 1U : 0U;
                };
                const auto reference_candidate_sets_differ = [&](const sleigh_runtime::Varnode& varnode) {
                    const auto target_candidates = target->second.stored_reference_candidates.find(varnode);
                    const auto incoming_candidates = successor_state.stored_reference_candidates.find(varnode);
                    const bool target_has_candidates = target_candidates != target->second.stored_reference_candidates.end();
                    const bool incoming_has_candidates =
                        incoming_candidates != successor_state.stored_reference_candidates.end();
                    if (!target_has_candidates && !incoming_has_candidates) {
                        return false;
                    }
                    return !target_has_candidates || !incoming_has_candidates ||
                           target_candidates->second != incoming_candidates->second;
                };
                const auto path_reference_facts_differ = [&](const sleigh_runtime::Varnode& varnode) {
                    const auto target_value = target->second.values.find(varnode);
                    const auto incoming_value = successor_state.values.find(varnode);
                    const bool values_match =
                        (target_value == target->second.values.end() && incoming_value == successor_state.values.end()) ||
                        (target_value != target->second.values.end() && incoming_value != successor_state.values.end() &&
                         target_value->second == incoming_value->second);
                    const auto target_source = target->second.last_set_locations.find(varnode);
                    const auto incoming_source = successor_state.last_set_locations.find(varnode);
                    const bool sources_match =
                        (target_source == target->second.last_set_locations.end() &&
                         incoming_source == successor_state.last_set_locations.end()) ||
                        (target_source != target->second.last_set_locations.end() &&
                         incoming_source != successor_state.last_set_locations.end() &&
                         target_source->second == incoming_source->second);
                    return !values_match || !sources_match || reference_candidate_sets_differ(varnode);
                };
                const auto merge_reference_facts_when_divergent = [&](const sleigh_runtime::Varnode& varnode) {
                    if (!path_reference_facts_differ(varnode)) {
                        return;
                    }
                    append_reference_facts(target->second, varnode);
                    append_reference_facts(successor_state, varnode);
                };
                for (const auto& [varnode, value] : target->second.values) {
                    static_cast<void>(value);
                    merge_reference_facts_when_divergent(varnode);
                }
                for (const auto& [varnode, value] : successor_state.values) {
                    static_cast<void>(value);
                    if (!target->second.values.contains(varnode)) {
                        merge_reference_facts_when_divergent(varnode);
                    }
                }
                for (const auto& [varnode, candidates] : target->second.stored_reference_candidates) {
                    static_cast<void>(candidates);
                    if (!target->second.values.contains(varnode) && !successor_state.values.contains(varnode)) {
                        merge_reference_facts_when_divergent(varnode);
                    }
                }
                for (const auto& [varnode, candidates] : successor_state.stored_reference_candidates) {
                    static_cast<void>(candidates);
                    if (!target->second.values.contains(varnode) && !successor_state.values.contains(varnode)) {
                        merge_reference_facts_when_divergent(varnode);
                    }
                }
                joined.reference_path_primary = target->second.reference_path_primary ||
                                                successor_state.reference_path_primary;
                joined.path_stable = target->second.path_stable && successor_state.path_stable && paths_match;
                if (joined.values != target->second.values || joined.stack_offsets != target->second.stack_offsets ||
                    joined.memory != target->second.memory ||
                    joined.last_set_locations != target->second.last_set_locations ||
                    joined.stored_reference_candidates != target->second.stored_reference_candidates ||
                    joined.reference_path_primary != target->second.reference_path_primary ||
                    joined.path_stable != target->second.path_stable) {
                    ++changed_joins;
                    target->second = std::move(joined);
                    worklist.push_back(successor);
                }
            }
        }
        if (!worklist.empty() && iterations >= iteration_limit) {
            if (flow_unit.function_owned) {
                ++functions_at_iteration_limit;
            } else {
                ++unowned_regions_at_iteration_limit;
            }
        }
        if (cancelled) {
            break;
        }
    }
    // Periodic snapshots can be throttled away when propagation finishes quickly; the final checkpoint preserves
    // exact work and recovered-flow totals in CLI progress history for successful and cancelled passes.
    publish_work_progress(std::format("{}: flow_targets={} flow_targets_disassembled={} call_stack_restores={} "
                                       "parameter_refs={} "
                                       "parameter_values={} stored_pointer_refs={} stored_ref_candidates={} "
                                       "return_pointer_refs={} unowned_regions={} unowned_instructions={} facts_added={}",
                                       cancelled ? "cancelled" : "completed", computed_flow_targets,
                                       computed_flow_targets_disassembled, call_stack_restorations,
                                       parameter_references_added,
                                       parameter_pointer_values_considered, stored_pointer_references_added,
                                       stored_pointer_candidate_values_considered, return_pointer_references_added,
                                       unowned_flow_regions.size(), unowned_code_instruction_count, facts_added), true);
    span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    span.attribute("recode.analyzer.eligible_function_count", static_cast<std::int64_t>(eligible_functions));
    span.attribute("recode.analyzer.processed_unowned_code_region_count",
                   static_cast<std::int64_t>(processed_unowned_code_regions));
    span.attribute("recode.analyzer.unowned_regions_at_iteration_limit",
                   static_cast<std::int64_t>(unowned_regions_at_iteration_limit));
    span.attribute("recode.analyzer.empty_function_count", static_cast<std::int64_t>(empty_functions));
    span.attribute("recode.analyzer.processed_function_count", static_cast<std::int64_t>(processed_functions));
    span.attribute("recode.analyzer.basic_block_count", static_cast<std::int64_t>(total_blocks));
    span.attribute("recode.analyzer.instructions_examined", static_cast<std::int64_t>(instructions_examined));
    span.attribute("recode.analyzer.progress_checkpoint_count", static_cast<std::int64_t>(progress_checkpoints));
    span.attribute("recode.analyzer.blocks_dequeued", static_cast<std::int64_t>(dequeued_blocks));
    span.attribute("recode.analyzer.pcode_operations_evaluated", static_cast<std::int64_t>(evaluated_operations));
    span.attribute("recode.analyzer.calls_skipped", static_cast<std::int64_t>(call_operations));
    span.attribute("recode.analyzer.call_stack_restorations",
                   static_cast<std::int64_t>(call_stack_restorations));
    span.attribute("recode.analyzer.call_other_operations", static_cast<std::int64_t>(call_other_operations));
    span.attribute("recode.analyzer.symbolic_stack_values", static_cast<std::int64_t>(symbolic_stack_values));
    span.attribute("recode.analyzer.stack_memory_loads", static_cast<std::int64_t>(stack_memory_loads));
    span.attribute("recode.analyzer.stack_memory_stores", static_cast<std::int64_t>(stack_memory_stores));
    span.attribute("recode.analyzer.computed_flow_targets", static_cast<std::int64_t>(computed_flow_targets));
    span.attribute("recode.analyzer.computed_flow_target_instructions_disassembled",
                   static_cast<std::int64_t>(computed_flow_targets_disassembled));
    span.attribute("recode.analyzer.parameter_pointer_values_considered",
                   static_cast<std::int64_t>(parameter_pointer_values_considered));
    span.attribute("recode.analyzer.parameter_references_added",
                   static_cast<std::int64_t>(parameter_references_added));
    span.attribute("recode.analyzer.stored_pointer_references_added",
                   static_cast<std::int64_t>(stored_pointer_references_added));
    span.attribute("recode.analyzer.stored_pointer_candidate_values_considered",
                   static_cast<std::int64_t>(stored_pointer_candidate_values_considered));
    span.attribute("recode.analyzer.stored_reference_candidates_joined",
                   static_cast<std::int64_t>(stored_reference_candidates_joined));
    span.attribute("recode.analyzer.stored_reference_candidates_truncated",
                   static_cast<std::int64_t>(stored_reference_candidates_truncated));
    span.attribute("recode.analyzer.return_pointer_references_added",
                   static_cast<std::int64_t>(return_pointer_references_added));
    span.attribute("recode.analyzer.successor_joins", static_cast<std::int64_t>(successor_joins));
    span.attribute("recode.analyzer.changed_joins", static_cast<std::int64_t>(changed_joins));
    span.attribute("recode.analyzer.facts_attempted", static_cast<std::int64_t>(facts_attempted));
    span.attribute("recode.analyzer.facts_added", static_cast<std::int64_t>(facts_added));
    span.attribute("recode.analyzer.path_stable_facts", static_cast<std::int64_t>(stable_facts));
    span.attribute("recode.analyzer.path_unstable_facts", static_cast<std::int64_t>(unstable_facts));
    span.attribute("recode.analyzer.unresolved_writes", static_cast<std::int64_t>(unresolved_writes));
    span.attribute("recode.analyzer.functions_at_iteration_limit",
                   static_cast<std::int64_t>(functions_at_iteration_limit));
    span.attribute("recode.analyzer.cancelled", cancelled);
    if (cancelled) {
        span.result("cancelled");
        telemetry::log(telemetry::Severity::warning, "analyzer", "Constant propagation was cancelled",
                       std::array{telemetry::Field{"recode.analyzer.processed_function_count",
                                                   static_cast<std::int64_t>(processed_functions)},
                                  telemetry::Field{"recode.analyzer.facts_added", static_cast<std::int64_t>(facts_added)}});
    } else if (functions_at_iteration_limit != 0U || unowned_regions_at_iteration_limit != 0U) {
        span.result("iteration_limit");
        telemetry::log(telemetry::Severity::warning, "analyzer", "Constant propagation reached its worklist limit",
                       std::array{telemetry::Field{"recode.analyzer.functions_at_iteration_limit",
                                                   static_cast<std::int64_t>(functions_at_iteration_limit)},
                                  telemetry::Field{"recode.analyzer.unowned_regions_at_iteration_limit",
                                                   static_cast<std::int64_t>(unowned_regions_at_iteration_limit)},
                                  telemetry::Field{"recode.analyzer.iteration_limit", std::int64_t{4096}}});
    } else {
        const bool references_added = computed_flow_targets != 0U || parameter_references_added != 0U ||
                                      stored_pointer_references_added != 0U || return_pointer_references_added != 0U;
        const auto outcome = facts_added != 0U ? "facts_added"
                               : references_added ? "references_added"
                               : eligible_flow_units == 0U
                                   ? (broad_rescan ? "no_eligible_flow_units" : "no_affected_flow_units")
                                   : "no_match";
        span.result(outcome);
        telemetry::log(facts_added != 0U || references_added ? telemetry::Severity::info : telemetry::Severity::debug,
                       "analyzer",
                       "Constant propagation completed",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                                  telemetry::Field{"recode.analyzer.facts_added", static_cast<std::int64_t>(facts_added)},
                                  telemetry::Field{"recode.analyzer.unowned_code_region_count",
                                                   static_cast<std::int64_t>(unowned_flow_regions.size())},
                                  telemetry::Field{"recode.analyzer.stored_reference_candidates_truncated",
                                                   static_cast<std::int64_t>(stored_reference_candidates_truncated)},
                                  telemetry::Field{"recode.analyzer.return_pointer_references_added",
                                                   static_cast<std::int64_t>(return_pointer_references_added)},
                                   telemetry::Field{"recode.analyzer.call_other_operations",
                                                    static_cast<std::int64_t>(call_other_operations)},
                                   telemetry::Field{"recode.analyzer.call_stack_restorations",
                                                    static_cast<std::int64_t>(call_stack_restorations)},
                                   telemetry::Field{"recode.analyzer.symbolic_stack_values",
                                                    static_cast<std::int64_t>(symbolic_stack_values)},
                                   telemetry::Field{"recode.analyzer.computed_flow_targets",
                                                    static_cast<std::int64_t>(computed_flow_targets)},
                                  telemetry::Field{"recode.analyzer.stored_pointer_references_added",
                                                   static_cast<std::int64_t>(stored_pointer_references_added)},
                                  telemetry::Field{"recode.analyzer.parameter_pointer_values_considered",
                                                   static_cast<std::int64_t>(parameter_pointer_values_considered)},
                                  telemetry::Field{"recode.analyzer.parameter_references_added",
                                                   static_cast<std::int64_t>(parameter_references_added)},
                                  telemetry::Field{"recode.analyzer.stored_pointer_candidate_values_considered",
                                                   static_cast<std::int64_t>(stored_pointer_candidate_values_considered)},
                                  telemetry::Field{"recode.analyzer.stored_reference_candidates_joined",
                                                   static_cast<std::int64_t>(stored_reference_candidates_joined)},
                                  telemetry::Field{"recode.analyzer.return_pointer_references_added",
                                                   static_cast<std::int64_t>(return_pointer_references_added)},
                                  telemetry::Field{"recode.analyzer.unresolved_writes",
                                                   static_cast<std::int64_t>(unresolved_writes)}});
    }
}

} // namespace recode::analyzer
