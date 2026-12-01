// Module purpose: This module defines analyzed function snapshots, signatures, instruction membership, and control-flow
// structure. Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling
// values to project lifecycle or native implementations.
export module recode.core.function;

import std;
import recode.core.address;
import recode.core.address_range;
import recode.core.basic_block;
import recode.core.function_signature;
import recode.core.fact_state;
import recode.core.identifiers;
import recode.core.instruction;
import recode.core.variable;

export namespace recode::core {

/// Identifies a function by project entity and entry address.
struct FunctionKey {
    /// Project entity associated with this value.
    EntityId entity;
    /// Entry address of the function or image.
    Address entry;
    friend bool operator==(const FunctionKey&, const FunctionKey&) = default;
};

/// Retains exact decoder bytes associated with one instruction start during transient function-candidate analysis.
struct FunctionInstructionEvidence final {
    /// Instruction start offset within the candidate's address space.
    std::uint64_t start{};
    /// Exact bytes observed by the decoder; instruction length is derived from this sequence.
    std::vector<std::uint8_t> bytes;

    /// Supports exact comparison of retained candidate decode evidence.
    friend bool operator==(const FunctionInstructionEvidence&, const FunctionInstructionEvidence&) = default;
};

/// Stores the revision-stamped immutable state of one function entity.
struct FunctionSnapshot {
    /// Project entity and entry address that identify this function.
    FunctionKey key;
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Original provider or user spelling retained for event provenance and exceptional fallback.
    std::string source_name;
    /// Namespace containing the symbol or data type.
    std::string namespace_name;
    /// Address ranges occupied by the function's instructions.
    AddressRangeSet body;
    /// Optional transient instruction membership cache; durable ownership comes from `body` ranges.
    std::vector<std::uint64_t> instruction_starts;
    /// Basic blocks that partition the function body.
    std::vector<BasicBlock> blocks;
    /// Function entry reached by this thunk.
    std::optional<FunctionKey> thunk_target;
    /// Knowledge state for thunk resolution; empty means the function was assessed as not being a thunk.
    FactState thunk_target_state{FactState::unknown};
    /// Whether the function is external to the loaded program image.
    bool external{};
    /// Knowledge state for external linkage; a present false value is distinct from an unassessed value.
    FactState external_state{FactState::unknown};
    /// Whether the function is known not to return to its caller.
    bool no_return{};
    /// Stack-frame layout used to locate local variables.
    std::optional<VariableStorage> stack_frame;
    /// Knowledge state for the stack-frame layout, including explicitly empty frames.
    FactState stack_frame_state{FactState::unknown};
    /// Function signature applied to the function.
    std::optional<FunctionSignature> signature;
    /// Knowledge state for the optional function signature.
    FactState signature_state{FactState::unknown};
    /// Local variables associated with the function snapshot.
    std::vector<VariableDescription> variables;
    /// Knowledge state for committed variables; unknown/unavailable snapshots preserve prior committed edits.
    FactState variables_state{FactState::unknown};
    /// Origin label for the function snapshot, such as analysis or user input.
    std::string source;
    /// Lifecycle status of the analysis run.
    std::string analysis_status;
    /// Marks graph and instruction membership caches invalidated by a user listing overlay.
    bool listing_state_stale{};
    /// Stable namespace identity; empty denotes a legacy path-only snapshot or global scope.
    NamespaceId namespace_id;
    /// Whether this function was inferred by the undefined-function coverage pass rather than a stronger source.
    bool undefined{};
};

/// Finds the indexes of instructions owned by one function without building a project-wide reverse membership map.
/// @param function Function body whose normalized ranges bound the lookup.
/// @param instructions Address-ordered canonical instruction snapshots.
/// @return Instruction indexes in ascending address order; cost is O(R log N + K), where R is the number of body
/// ranges and K is the number of returned instructions.
[[nodiscard]] inline std::vector<std::size_t>
instruction_indices_in_function(const FunctionSnapshot& function, std::span<const Instruction> instructions) {
    std::vector<std::size_t> indices;
    for (const auto& range : function.body.ranges()) {
        auto instruction = std::ranges::lower_bound(
            instructions, range.start, std::ranges::less{},
            [](const Instruction& value) -> const Address& { return value.key.address; });
        while (instruction != instructions.end() && instruction->key.address.space == range.start.space &&
               instruction->key.address.offset <= range.end.offset) {
            indices.push_back(static_cast<std::size_t>(instruction - instructions.begin()));
            ++instruction;
        }
    }
    return indices;
}

namespace detail {

/// Builds blocks after a caller has bounded the candidate instructions to one function.
/// @param function Function identity and authoritative instruction starts or body ranges.
/// @param owned Candidate instruction pointers for this function; the helper sorts and deduplicates them.
/// @return Address-ordered blocks with branch targets, fallthrough edges, and predecessor IDs.
[[nodiscard]] inline std::vector<BasicBlock> build_basic_blocks_from_owned_instructions(
    const FunctionSnapshot& function, std::vector<const Instruction*> owned) {
    std::ranges::sort(owned, {}, [](const Instruction* instruction) { return instruction->key.address; });
    owned.erase(
        std::unique(owned.begin(), owned.end(),
                    [](const auto* left, const auto* right) { return left->key.address == right->key.address; }),
        owned.end());
    if (owned.empty())
        return {};

    std::map<Address, std::size_t> instruction_indices;
    for (std::size_t index = 0; index < owned.size(); ++index)
        instruction_indices.emplace(owned[index]->key.address, index);

    std::set<std::size_t> block_starts{0};
    for (std::size_t index = 0; index < owned.size(); ++index) {
        const auto& instruction = *owned[index];
        const auto kind = instruction.flow.kind;
        const bool control_transfer = kind == FlowKind::branch || kind == FlowKind::conditional_branch ||
                                      kind == FlowKind::indirect_branch || kind == FlowKind::return_op ||
                                      instruction.flow.terminal;
        if (instruction.flow.target &&
            (kind == FlowKind::branch || kind == FlowKind::conditional_branch || kind == FlowKind::indirect_branch)) {
            if (const auto target = instruction_indices.find(*instruction.flow.target);
                target != instruction_indices.end())
                block_starts.insert(target->second);
        }
        if (index + 1U == owned.size())
            continue;
        const auto next_address =
            instruction.key.address.add(std::max<std::uint64_t>(static_cast<std::uint64_t>(instruction.length), 1U));
        if (control_transfer || !next_address || *next_address != owned[index + 1U]->key.address)
            block_starts.insert(index + 1U);
    }

    std::vector<std::size_t> block_leaders(block_starts.begin(), block_starts.end());
    std::vector<BasicBlock> blocks;
    blocks.reserve(block_leaders.size());
    std::vector<std::size_t> block_for_instruction(owned.size());
    for (std::size_t block_index = 0; block_index < block_leaders.size(); ++block_index) {
        const auto first = block_leaders[block_index];
        const auto last = block_index + 1U < block_leaders.size() ? block_leaders[block_index + 1U] : owned.size();
        BasicBlock block;
        block.id = EntityId{function.key.entity.value() + ".block." + std::to_string(block_index)};
        const auto& first_instruction = *owned[first];
        const auto& last_instruction = *owned[last - 1U];
        const auto last_length = std::max<std::uint64_t>(static_cast<std::uint64_t>(last_instruction.length), 1U);
        const auto last_offset = last_instruction.key.address.offset;
        const auto end_offset = last_length - 1U > std::numeric_limits<std::uint64_t>::max() - last_offset
                                    ? std::numeric_limits<std::uint64_t>::max()
                                    : last_offset + last_length - 1U;
        block.ranges.add(
            AddressRange{first_instruction.key.address, Address{last_instruction.key.address.space, end_offset}});
        block.instruction_starts.reserve(last - first);
        for (std::size_t instruction_index = first; instruction_index < last; ++instruction_index) {
            block.instruction_starts.push_back(owned[instruction_index]->key.address.offset);
            block_for_instruction[instruction_index] = block_index;
        }
        blocks.push_back(std::move(block));
    }

    // The final instruction determines direct branch edges; fallthrough only connects adjacent decoded rows.
    for (std::size_t block_index = 0; block_index < block_leaders.size(); ++block_index) {
        const auto last = block_index + 1U < block_leaders.size() ? block_leaders[block_index + 1U] : owned.size();
        const auto last_instruction_index = last - 1U;
        const auto& last_instruction = *owned[last_instruction_index];
        auto& block = blocks[block_index];
        const auto append_successor = [&](std::size_t instruction_index) {
            const auto successor_block = block_for_instruction[instruction_index];
            if (successor_block == block_index)
                return;
            const auto& successor_id = blocks[successor_block].id;
            if (std::ranges::find(block.successors, successor_id) == block.successors.end())
                block.successors.push_back(successor_id);
        };
        const auto kind = last_instruction.flow.kind;
        if (last_instruction.flow.target &&
            (kind == FlowKind::branch || kind == FlowKind::conditional_branch || kind == FlowKind::indirect_branch)) {
            if (const auto target = instruction_indices.find(*last_instruction.flow.target);
                target != instruction_indices.end())
                append_successor(target->second);
        }
        if (last_instruction.flow.has_fallthrough && last_instruction.length > 0 &&
            last_instruction.length <=
                std::numeric_limits<std::uint64_t>::max() - last_instruction.key.address.offset &&
            last_instruction_index + 1U < owned.size()) {
            const Address expected_next{last_instruction.key.address.space,
                                        last_instruction.key.address.offset + last_instruction.length};
            if (owned[last_instruction_index + 1U]->key.address == expected_next)
                append_successor(last_instruction_index + 1U);
        }
    }

    for (const auto& block : blocks)
        for (const auto& successor : block.successors) {
            const auto target = std::ranges::find(blocks, successor, &BasicBlock::id);
            if (target != blocks.end() &&
                std::ranges::find(target->predecessors, block.id) == target->predecessors.end())
                target->predecessors.push_back(block.id);
        }
    if (!blocks.empty()) {
        const auto entry = std::ranges::find_if(blocks, [&](const BasicBlock& block) {
            return std::ranges::find(block.instruction_starts, function.key.entry.offset) !=
                       block.instruction_starts.end() ||
                   block.ranges.contains(function.key.entry);
        });
        (entry == blocks.end() ? blocks.front() : *entry).kind = BasicBlockKind::entry;
    }
    for (auto& block : blocks)
        if (block.successors.empty() && block.kind != BasicBlockKind::entry)
            block.kind = BasicBlockKind::exit;
    return blocks;
}

} // namespace detail

/// Builds deterministic basic blocks and intra-function successors from an arbitrary decoded instruction span.
/// @param function Function identity and authoritative instruction starts or body ranges.
/// @param instructions Decoded instructions to partition; unrelated addresses are ignored.
/// @return Address-ordered blocks with branch targets, fallthrough edges, and predecessor IDs.
[[nodiscard]] inline std::vector<BasicBlock> build_basic_blocks(const FunctionSnapshot& function,
                                                                std::span<const Instruction> instructions) {
    std::set<std::uint64_t> requested_starts(function.instruction_starts.begin(), function.instruction_starts.end());
    std::vector<const Instruction*> owned;
    if (!requested_starts.empty())
        owned.reserve(std::min(instructions.size(), requested_starts.size()));
    for (const auto& instruction : instructions) {
        if (instruction.key.address.space != function.key.entry.space)
            continue;
        const bool belongs = requested_starts.empty() ? function.body.contains(instruction.key.address)
                                                      : requested_starts.contains(instruction.key.address.offset);
        if (belongs)
            owned.push_back(&instruction);
    }
    return detail::build_basic_blocks_from_owned_instructions(function, std::move(owned));
}

/// Builds a CFG from an already bounded per-function instruction index list.
/// @param function Function identity and authoritative instruction starts or body ranges.
/// @param instructions The canonical instruction vector referenced by `instruction_indices`.
/// @param instruction_indices Valid indices into `instructions` that are candidates for this function.
/// @return Address-ordered blocks with branch targets, fallthrough edges, and predecessor IDs.
/// @throws std::out_of_range when an index is outside the canonical instruction vector.
[[nodiscard]] inline std::vector<BasicBlock> build_basic_blocks_from_instruction_indices(
    const FunctionSnapshot& function, std::span<const Instruction> instructions,
    std::span<const std::size_t> instruction_indices) {
    std::set<std::uint64_t> requested_starts(function.instruction_starts.begin(), function.instruction_starts.end());
    std::vector<const Instruction*> owned;
    owned.reserve(instruction_indices.size());
    for (const auto index : instruction_indices) {
        if (index >= instructions.size())
            throw std::out_of_range{"Function instruction index is outside the canonical instruction vector"};
        const auto& instruction = instructions[index];
        if (instruction.key.address.space != function.key.entry.space)
            continue;
        const bool belongs = requested_starts.empty() ? function.body.contains(instruction.key.address)
                                                      : requested_starts.contains(instruction.key.address.offset);
        if (belongs)
            owned.push_back(&instruction);
    }
    return detail::build_basic_blocks_from_owned_instructions(function, std::move(owned));
}

} // namespace recode::core
