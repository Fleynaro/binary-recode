export module analyzer_stack;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the stack variable analyzer declaration and implementation.
export namespace recode::analyzer {
class StackAnalyzer final : public Analyzer {
public:
    /// Returns the StackVariableAnalyzer-compatible contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Performs stack-frame discovery for newly created functions.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Parses a signed stack/frame-pointer displacement from Sleigh operand text.
[[nodiscard]] std::optional<std::pair<std::string, std::int64_t>> parse_stack_operand(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    const std::array<std::string_view, 4> registers{"rsp", "esp", "rbp", "ebp"};
    std::size_t register_position = std::string::npos;
    std::string register_name;
    for (const auto register_value : registers) {
        const auto position = text.find(register_value);
        if (position != std::string::npos && position < register_position) {
            register_position = position;
            register_name = std::string(register_value);
        }
    }
    if (register_position == std::string::npos)
        return std::nullopt;
    const auto plus = text.find('+', register_position);
    const auto minus = text.find('-', register_position);
    if (plus == std::string::npos && minus == std::string::npos) {
        // A bare register operand (PUSH RBP, SUB RSP, ...) is not a stack
        // storage reference; only [rsp]/[rbp] without displacement denotes 0.
        if (text.find('[', register_position) == std::string::npos &&
            text.find(']', register_position) == std::string::npos)
            return std::nullopt;
        return std::pair{register_name, 0LL};
    }
    const bool negative = minus != std::string::npos && (plus == std::string::npos || minus < plus);
    auto start = (negative ? minus : plus) + 1;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])) != 0)
        ++start;
    auto end = start;
    while (end < text.size() && (std::isxdigit(static_cast<unsigned char>(text[end])) != 0 || text[end] == 'x'))
        ++end;
    std::string value = text.substr(start, end - start);
    if (value.ends_with('h')) {
        value.pop_back();
        value = "0x" + value;
    }
    const bool hexadecimal = value.starts_with("0x");
    if (hexadecimal)
        value.erase(0, 2);
    std::uint64_t parsed = 0;
    const auto result = std::from_chars(value.data(), value.data() + value.size(), parsed, hexadecimal ? 16 : 10);
    if (result.ec != std::errc{} || result.ptr != value.data() + value.size())
        return std::nullopt;
    return std::pair{register_name, negative ? -static_cast<std::int64_t>(parsed) : static_cast<std::int64_t>(parsed)};
}

/// Infers storage width from an x86 operand-size qualifier.
[[nodiscard]] std::uint32_t operand_size(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    if (text.find("byte ptr") != std::string::npos)
        return 1;
    if (text.find("zmmword ptr") != std::string::npos)
        return 64;
    if (text.find("ymmword ptr") != std::string::npos)
        return 32;
    if (text.find("xmmword ptr") != std::string::npos || text.find("oword ptr") != std::string::npos)
        return 16;
    if (text.find("qword ptr") != std::string::npos)
        return 8;
    // Check dword before the substring-compatible `word ptr` case. Without
    // this ordering a 32-bit stack access is incorrectly reduced to 2 bytes.
    if (text.find("dword ptr") != std::string::npos)
        return 4;
    if (text.find("word ptr") != std::string::npos)
        return 2;
    return 4;
}

/// Returns the memory-reference width using Ghidra's reverse p-code LOAD/STORE search.
[[nodiscard]] std::uint32_t stack_reference_size(const InstructionRecord& instruction,
                                                 std::string_view operand_text) {
    const auto& pcode = instruction.instruction.pcode;
    if (!pcode.empty()) {
        for (auto operation = pcode.rbegin(); operation != pcode.rend(); ++operation) {
            if (operation->opcode == sleigh_runtime::PcodeOpcode::load && operation->output) {
                return operation->output->size;
            }
            if (operation->opcode == sleigh_runtime::PcodeOpcode::store && operation->inputs.size() > 2U) {
                return operation->inputs[2].size;
            }
        }
        // NewFunctionStackAnalysisCmd uses a one-byte undefined storage when a
        // symbolic stack reference has no corresponding LOAD/STORE (for example LEA).
        return 1U;
    }

    std::string mnemonic = instruction.instruction.mnemonic;
    std::transform(mnemonic.begin(), mnemonic.end(), mnemonic.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    if (mnemonic == "lea") {
        return 1U;
    }
    return operand_size(std::string{operand_text});
}

/// Returns the byte width used when a push or pop adjusts the machine stack.
/// @param operand_text Decoded operand spelling, which may name a register or qualify a memory operand.
/// @param machine PE processor family used for the instruction's default operand width.
/// @return The stack slot width in bytes, including explicit x86 operand-size overrides.
[[nodiscard]] std::uint32_t stack_transfer_size(std::string operand_text, pe::Machine machine) {
    std::transform(operand_text.begin(), operand_text.end(), operand_text.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    if (operand_text.find("qword ptr") != std::string::npos || operand_text == "rax" || operand_text == "rbx" ||
        operand_text == "rcx" || operand_text == "rdx" || operand_text == "rsi" || operand_text == "rdi" ||
        operand_text == "rbp" || operand_text == "rsp")
        return 8;
    if (operand_text.find("dword ptr") != std::string::npos || operand_text == "eax" || operand_text == "ebx" ||
        operand_text == "ecx" || operand_text == "edx" || operand_text == "esi" || operand_text == "edi" ||
        operand_text == "ebp" || operand_text == "esp")
        return 4;
    if (operand_text.find("word ptr") != std::string::npos || operand_text == "ax" || operand_text == "bx" ||
        operand_text == "cx" || operand_text == "dx" || operand_text == "si" || operand_text == "di" ||
        operand_text == "bp" || operand_text == "sp")
        return 2;
    for (unsigned int register_index = 8; register_index <= 15; ++register_index) {
        const auto register_prefix = "r" + std::to_string(register_index);
        if (operand_text == register_prefix || operand_text == register_prefix + "d")
            return operand_text == register_prefix ? 8U : 4U;
        if (operand_text == register_prefix + "w")
            return 2;
    }
    return machine == pe::Machine::amd64 ? 8U : 4U;
}

/// Orders Sleigh varnodes by address space, offset, and byte width.
struct VarnodeOrder {
    [[nodiscard]] bool operator()(const sleigh_runtime::Varnode& left,
                                  const sleigh_runtime::Varnode& right) const {
        if (left.space != right.space)
            return left.space < right.space;
        if (left.offset != right.offset)
            return left.offset < right.offset;
        return left.size < right.size;
    }
};

using StackOffsetFacts = std::map<sleigh_runtime::Varnode, std::int64_t, VarnodeOrder>;
using IntegerConstantFacts = std::map<sleigh_runtime::Varnode, std::uint64_t, VarnodeOrder>;

/// Sign-extends an immediate varnode to its encoded width.
[[nodiscard]] std::optional<std::int64_t> signed_constant(const sleigh_runtime::Varnode& varnode) {
    if (varnode.space.name() != "const" || varnode.size == 0U || varnode.size > sizeof(std::uint64_t))
        return std::nullopt;
    if (varnode.size == sizeof(std::uint64_t))
        return std::bit_cast<std::int64_t>(varnode.offset);
    const auto bits = varnode.size * 8U;
    const auto mask = (std::uint64_t{1} << bits) - 1U;
    const auto sign_bit = std::uint64_t{1} << (bits - 1U);
    const auto value = varnode.offset & mask;
    return static_cast<std::int64_t>((value & sign_bit) == 0U ? value : value | ~mask);
}

/// Adds two signed offsets without overflowing the stack-address domain.
[[nodiscard]] std::optional<std::int64_t> checked_stack_add(std::int64_t base, std::int64_t displacement) {
    if ((displacement > 0 && base > std::numeric_limits<std::int64_t>::max() - displacement) ||
        (displacement < 0 && base < std::numeric_limits<std::int64_t>::min() - displacement))
        return std::nullopt;
    return base + displacement;
}

/// Returns a constant p-code value, preserving the varnode's encoded width.
[[nodiscard]] std::optional<std::uint64_t> integer_constant_value(const sleigh_runtime::Varnode& varnode,
                                                                  const IntegerConstantFacts& constants) {
    if (varnode.size == 0U || varnode.size > sizeof(std::uint64_t))
        return std::nullopt;
    const std::uint64_t mask = varnode.size == sizeof(std::uint64_t)
                                   ? std::numeric_limits<std::uint64_t>::max()
                                   : (std::uint64_t{1} << (varnode.size * 8U)) - 1U;
    if (varnode.space.name() == "const")
        return varnode.offset & mask;
    const auto found = constants.find(varnode);
    return found == constants.end() ? std::nullopt : std::optional{found->second & mask};
}

/// Sign-extends a tracked constant according to the value varnode's width.
[[nodiscard]] std::optional<std::int64_t> signed_integer_constant(const sleigh_runtime::Varnode& varnode,
                                                                  const IntegerConstantFacts& constants) {
    if (varnode.space.name() == "const")
        return signed_constant(varnode);
    const auto value = integer_constant_value(varnode, constants);
    if (!value)
        return std::nullopt;
    if (varnode.size == sizeof(std::uint64_t))
        return std::bit_cast<std::int64_t>(*value);
    const auto bits = varnode.size * 8U;
    const auto mask = (std::uint64_t{1} << bits) - 1U;
    const auto sign_bit = std::uint64_t{1} << (bits - 1U);
    return static_cast<std::int64_t>((*value & sign_bit) == 0U ? *value : *value | ~mask);
}

/// Multiplies two signed displacements without overflowing.
[[nodiscard]] std::optional<std::int64_t> checked_stack_multiply(std::int64_t left, std::int64_t right) {
    if (left == 0 || right == 0)
        return 0;
    if ((left == -1 && right == std::numeric_limits<std::int64_t>::min()) ||
        (right == -1 && left == std::numeric_limits<std::int64_t>::min()))
        return std::nullopt;
    if (left > 0) {
        if ((right > 0 && left > std::numeric_limits<std::int64_t>::max() / right) ||
            (right < 0 && right < std::numeric_limits<std::int64_t>::min() / left))
            return std::nullopt;
    } else if ((right > 0 && left < std::numeric_limits<std::int64_t>::min() / right) ||
               (right < 0 && left < std::numeric_limits<std::int64_t>::max() / right)) {
        return std::nullopt;
    }
    return left * right;
}

/// Evaluates one p-code output when it remains relative to the function-entry stack pointer.
[[nodiscard]] std::optional<std::int64_t> evaluate_stack_offset(const sleigh_runtime::PcodeOp& operation,
                                                                 const StackOffsetFacts& offsets,
                                                                 const IntegerConstantFacts& constants) {
    if (!operation.output || operation.inputs.empty())
        return std::nullopt;
    const auto offset_of = [&](const sleigh_runtime::Varnode& varnode) -> std::optional<std::int64_t> {
        const auto found = offsets.find(varnode);
        return found == offsets.end() ? std::nullopt : std::optional{found->second};
    };
    const auto constant_of = [&](const sleigh_runtime::Varnode& varnode) {
        return signed_integer_constant(varnode, constants);
    };
    if (operation.opcode == sleigh_runtime::PcodeOpcode::copy ||
        operation.opcode == sleigh_runtime::PcodeOpcode::cast ||
        operation.opcode == sleigh_runtime::PcodeOpcode::int_zext ||
        operation.opcode == sleigh_runtime::PcodeOpcode::int_sext ||
        operation.opcode == sleigh_runtime::PcodeOpcode::subpiece)
        return offset_of(operation.inputs.back());
    if (operation.opcode == sleigh_runtime::PcodeOpcode::multiequal) {
        const auto first = offset_of(operation.inputs.front());
        if (!first)
            return std::nullopt;
        for (const auto& input : operation.inputs) {
            if (offset_of(input) != first)
                return std::nullopt;
        }
        return first;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::int_add ||
        operation.opcode == sleigh_runtime::PcodeOpcode::int_sub) {
        if (operation.inputs.size() < 2U)
            return std::nullopt;
        const auto& left = operation.inputs[operation.inputs.size() - 2U];
        const auto& right = operation.inputs.back();
        const auto left_offset = offset_of(left);
        const auto right_offset = offset_of(right);
        if (left_offset) {
            const auto constant = constant_of(right);
            if (!constant || (operation.opcode == sleigh_runtime::PcodeOpcode::int_sub &&
                              *constant == std::numeric_limits<std::int64_t>::min()))
                return std::nullopt;
            return checked_stack_add(*left_offset, operation.opcode == sleigh_runtime::PcodeOpcode::int_add
                                                       ? *constant
                                                       : -*constant);
        }
        if (operation.opcode == sleigh_runtime::PcodeOpcode::int_add && right_offset) {
            const auto constant = constant_of(left);
            return constant ? checked_stack_add(*right_offset, *constant) : std::nullopt;
        }
        return std::nullopt;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::ptradd && operation.inputs.size() >= 3U) {
        const auto base = offset_of(operation.inputs[0]);
        const auto index = constant_of(operation.inputs[1]);
        const auto scale = constant_of(operation.inputs[2]);
        if (!base || !index || !scale)
            return std::nullopt;
        const auto displacement = checked_stack_multiply(*index, *scale);
        return displacement ? checked_stack_add(*base, *displacement) : std::nullopt;
    }
    return std::nullopt;
}

/// Evaluates constant-valued p-code results used by dynamic stack adjustments.
[[nodiscard]] std::optional<std::uint64_t> evaluate_integer_constant(const sleigh_runtime::PcodeOp& operation,
                                                                     const IntegerConstantFacts& constants) {
    if (!operation.output || operation.output->size == 0U || operation.output->size > sizeof(std::uint64_t) ||
        operation.inputs.empty())
        return std::nullopt;
    const auto mask_for_size = [](std::uint32_t size) {
        return size >= sizeof(std::uint64_t) ? std::numeric_limits<std::uint64_t>::max()
                                             : (std::uint64_t{1} << (size * 8U)) - 1U;
    };
    const auto value_of = [&](const sleigh_runtime::Varnode& varnode) {
        return integer_constant_value(varnode, constants);
    };
    const auto output_mask = mask_for_size(operation.output->size);
    if (operation.opcode == sleigh_runtime::PcodeOpcode::copy ||
        operation.opcode == sleigh_runtime::PcodeOpcode::cast ||
        operation.opcode == sleigh_runtime::PcodeOpcode::int_zext) {
        const auto value = value_of(operation.inputs.back());
        return value ? std::optional{*value & output_mask} : std::nullopt;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sext) {
        const auto& input = operation.inputs.back();
        const auto value = value_of(input);
        if (!value || input.size == 0U || input.size > sizeof(std::uint64_t))
            return std::nullopt;
        const auto input_mask = mask_for_size(input.size);
        const auto sign_bit = std::uint64_t{1} << (input.size * 8U - 1U);
        const auto extended = (*value & sign_bit) == 0U ? *value : *value | ~input_mask;
        return extended & output_mask;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::multiequal) {
        const auto first = value_of(operation.inputs.front());
        if (!first)
            return std::nullopt;
        for (const auto& input : operation.inputs) {
            if (value_of(input) != first)
                return std::nullopt;
        }
        return *first & output_mask;
    }
    if (operation.opcode == sleigh_runtime::PcodeOpcode::subpiece) {
        if (operation.inputs.size() < 2U)
            return std::nullopt;
        const auto value = value_of(operation.inputs[0]);
        const auto byte_offset = value_of(operation.inputs[1]);
        if (!value || !byte_offset)
            return std::nullopt;
        if (*byte_offset >= sizeof(std::uint64_t))
            return std::uint64_t{0};
        return (*value >> (*byte_offset * 8U)) & output_mask;
    }
    if (operation.inputs.size() < 2U)
        return std::nullopt;
    const auto left = value_of(operation.inputs[operation.inputs.size() - 2U]);
    const auto right = value_of(operation.inputs.back());
    if (!left || !right)
        return std::nullopt;
    std::uint64_t result{};
    if (operation.opcode == sleigh_runtime::PcodeOpcode::int_add)
        result = *left + *right;
    else if (operation.opcode == sleigh_runtime::PcodeOpcode::int_sub)
        result = *left - *right;
    else if (operation.opcode == sleigh_runtime::PcodeOpcode::int_mult)
        result = *left * *right;
    else if (operation.opcode == sleigh_runtime::PcodeOpcode::int_and)
        result = *left & *right;
    else
        return std::nullopt;
    return result & output_mask;
}

/// Reports whether two register-storage varnodes overlap, including parent/subregister writes.
[[nodiscard]] bool register_storage_overlaps(const sleigh_runtime::Varnode& left,
                                             const sleigh_runtime::Varnode& right) {
    if (left.space != right.space || left.space.name() != "register")
        return false;
    const auto left_end = left.offset + left.size;
    const auto right_end = right.offset + right.size;
    return left.offset < right_end && right.offset < left_end;
}

/// Symbolic facts entering one basic block during stack-reference flow.
struct StackFlowState {
    StackOffsetFacts stack_offsets;
    IntegerConstantFacts integer_constants;
};

/// One contiguous x86 basic block within a function's known instruction body.
struct StackBasicBlock {
    std::size_t first_instruction_index{};
    std::size_t last_instruction_index{};
    std::vector<std::size_t> successors;
};

/// Strongly connected component identifiers for one function's bounded CFG working set.
struct StackCfgComponents {
    bool loop_replay_enabled{};
    bool loop_replay_budget_exceeded{};
    std::vector<std::size_t> component_by_block;
    std::vector<bool> cyclic;
};

/// Finds loop components within a fixed per-function budget, without recursion or persistent graph storage.
[[nodiscard]] StackCfgComponents stack_cfg_components(const std::vector<StackBasicBlock>& blocks) {
    const auto block_count = blocks.size();
    constexpr std::size_t maximum_scc_blocks = 65536U;
    if (block_count == 0U) {
        return {};
    }
    bool has_backward_edge = false;
    for (std::size_t source = 0; source < block_count && !has_backward_edge; ++source) {
        has_backward_edge = std::any_of(blocks[source].successors.begin(), blocks[source].successors.end(),
                                        [source](std::size_t successor) { return successor <= source; });
    }
    if (!has_backward_edge) {
        return {};
    }
    if (block_count > maximum_scc_blocks) {
        return {.loop_replay_enabled = false, .loop_replay_budget_exceeded = true};
    }
    const auto no_component = std::numeric_limits<std::size_t>::max();
    std::vector<std::vector<std::size_t>> predecessors(block_count);
    for (std::size_t source = 0; source < block_count; ++source) {
        for (const auto successor : blocks[source].successors) {
            predecessors[successor].push_back(source);
        }
    }

    std::vector<bool> visited(block_count);
    std::vector<std::size_t> finish_order;
    finish_order.reserve(block_count);
    std::vector<std::pair<std::size_t, std::size_t>> traversal;
    traversal.reserve(block_count);
    for (std::size_t start = 0; start < block_count; ++start) {
        if (visited[start]) {
            continue;
        }
        visited[start] = true;
        traversal.emplace_back(start, 0U);
        while (!traversal.empty()) {
            auto& [block, next_successor] = traversal.back();
            if (next_successor < blocks[block].successors.size()) {
                const auto successor = blocks[block].successors[next_successor++];
                if (!visited[successor]) {
                    visited[successor] = true;
                    traversal.emplace_back(successor, 0U);
                }
                continue;
            }
            finish_order.push_back(block);
            traversal.pop_back();
        }
    }

    std::vector<std::size_t> component_by_block(block_count, no_component);
    std::vector<std::size_t> component_sizes;
    std::vector<std::size_t> pending;
    pending.reserve(block_count);
    for (auto order = finish_order.rbegin(); order != finish_order.rend(); ++order) {
        if (component_by_block[*order] != no_component) {
            continue;
        }
        const auto component = component_sizes.size();
        std::size_t component_size{};
        component_by_block[*order] = component;
        pending.push_back(*order);
        while (!pending.empty()) {
            const auto block = pending.back();
            pending.pop_back();
            ++component_size;
            for (const auto predecessor : predecessors[block]) {
                if (component_by_block[predecessor] == no_component) {
                    component_by_block[predecessor] = component;
                    pending.push_back(predecessor);
                }
            }
        }
        component_sizes.push_back(component_size);
    }

    std::vector<bool> cyclic(component_sizes.size());
    for (std::size_t component = 0; component < component_sizes.size(); ++component) {
        cyclic[component] = component_sizes[component] > 1U;
    }
    for (std::size_t source = 0; source < block_count; ++source) {
        for (const auto successor : blocks[source].successors) {
            if (source == successor) {
                cyclic[component_by_block[source]] = true;
            }
        }
    }
    return {true, false, std::move(component_by_block), std::move(cyclic)};
}

/// Drops instruction-local unique varnodes before carrying facts to the next instruction.
void retain_register_facts(StackFlowState& state) {
    std::erase_if(state.stack_offsets, [](const auto& fact) { return fact.first.space.name() != "register"; });
    std::erase_if(state.integer_constants, [](const auto& fact) { return fact.first.space.name() != "register"; });
}

/// Removes stack and constant aliases that overlap a register write.
void invalidate_register_facts(StackFlowState& state, const sleigh_runtime::Varnode& written_register) {
    std::erase_if(state.stack_offsets,
                  [&](const auto& fact) { return register_storage_overlaps(fact.first, written_register); });
    std::erase_if(state.integer_constants,
                  [&](const auto& fact) { return register_storage_overlaps(fact.first, written_register); });
}

/// Updates the symbolic stack/constant facts for one p-code output.
[[nodiscard]] bool apply_symbolic_output(StackFlowState& state, const sleigh_runtime::PcodeOp& operation) {
    if (!operation.output) {
        return false;
    }
    const auto stack_offset = evaluate_stack_offset(operation, state.stack_offsets, state.integer_constants);
    const auto integer_constant = evaluate_integer_constant(operation, state.integer_constants);
    if (operation.output->space.name() == "register") {
        invalidate_register_facts(state, *operation.output);
    } else {
        state.stack_offsets.erase(*operation.output);
        state.integer_constants.erase(*operation.output);
    }
    if (stack_offset) {
        state.stack_offsets[*operation.output] = *stack_offset;
    }
    if (integer_constant) {
        state.integer_constants[*operation.output] = *integer_constant;
    }
    return operation.opcode == sleigh_runtime::PcodeOpcode::subpiece && integer_constant.has_value();
}

/// Keeps one concrete symbolic value per register when paths or loop iterations disagree.
/// Before a join block is first visited, a later fallthrough path may replace the
/// provisional value from a saved conditional target, matching Ghidra's path order.
/// A path with no fact does not erase an observed value. Once the block has been
/// visited, retain its first value to avoid loop oscillation.
template <typename Facts>
bool merge_register_observations(Facts& observed,
                                 const Facts& incoming,
                                 bool allow_unvisited_join_replacement,
                                 std::size_t& path_replacements) {
    bool changed = false;
    for (const auto& [storage, value] : incoming) {
        if (storage.space.name() != "register") {
            continue;
        }
        const auto [found, inserted] = observed.try_emplace(storage, value);
        if (inserted) {
            changed = true;
        } else if (allow_unvisited_join_replacement && found->second != value) {
            found->second = value;
            ++path_replacements;
            changed = true;
        }
    }
    return changed;
}

/// Parses an immediate after a stack-pointer allocation instruction.
[[nodiscard]] std::optional<std::uint32_t> frame_immediate(std::string text) {
    const auto comma = text.find(',');
    if (comma == std::string::npos)
        return std::nullopt;
    text = text.substr(comma + 1);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0)
        text.erase(text.begin());
    if (text.ends_with('h')) {
        text.pop_back();
        text = "0x" + text;
    }
    const bool hexadecimal = text.starts_with("0x");
    if (hexadecimal)
        text.erase(0, 2);
    std::uint32_t value = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value, hexadecimal ? 16 : 10);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size() ? std::optional{value} : std::nullopt;
}

/// Returns the first stack offset reserved for caller-passed parameters by the PE ABI.
[[nodiscard]] std::int64_t stack_parameter_offset(pe::Machine machine) {
    switch (machine) {
    case pe::Machine::amd64:
        // Windows x64 reserves the return address and 32-byte home area before
        // the first stack-passed argument at entry RSP+0x28.
        return 0x28;
    case pe::Machine::i386:
        // On 32-bit x86, the return address occupies the first four bytes.
        return 0x4;
    default:
        return 0;
    }
}

} // namespace

/// Returns the Stack analyzer priority and function-event contract.
AnalyzerDescriptor StackAnalyzer::descriptor() const {
    // Function bodies and CFGs are already materialized by function creation;
    // there is no separate upstream FunctionBodyAnalyzer prerequisite.
    return {"Stack", 903, {EventKind::function_added, EventKind::function_changed}, {}};
}

/// Creates stack-frame metadata, typed locals/parameters, and stack references.
void StackAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>, CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/StackVariableAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/NewFunctionStackAnalysisCmd.java
    // Relevant methods: added(), analyzeLocation(), stack-frame construction, and local-variable creation.
    telemetry::Span span{"analyzer.stack", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                         "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().stack);
    span.attribute("recode.analyzer.machine", pe::machine_name(context.image().coff_header().machine));
    span.attribute("recode.analyzer.create_stack_parameters", context.options().create_stack_parameters);
    span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    std::size_t eligible_functions{};
    std::size_t instructions_considered{};
    std::size_t missing_instruction_records{};
    std::size_t stack_allocations{};
    std::size_t stack_deallocations{};
    std::size_t frame_pointer_setups{};
    std::size_t frame_operand_fallbacks{};
    std::size_t stack_operands_parsed{};
    std::size_t offsets_out_of_range{};
    std::size_t stack_offsets_narrowed{};
    std::size_t stack_integer_subpieces_propagated{};
    std::size_t stack_variables_added{};
    std::size_t stack_variable_noops{};
    std::size_t stack_parameter_variables_suppressed{};
    std::size_t alloca_probe_calls_preserved{};
    std::size_t security_check_cookie_calls_preserved{};
    std::size_t cfg_blocks{};
    std::size_t cfg_blocks_visited{};
    std::size_t cfg_state_merges{};
    std::size_t cfg_state_updates{};
    std::size_t cfg_register_path_replacements{};
    std::size_t cfg_loop_carried_replays{};
    std::size_t cfg_loop_replay_budget_skips{};
    std::size_t stack_references_added{};
    std::size_t stack_frames_updated{};
    std::size_t stack_slots{};
    std::size_t parameter_slots{};
    std::size_t local_slots{};
    std::int64_t accumulated_stack_delta{};
    std::int64_t accumulated_frame_delta{};
    std::uint32_t maximum_frame_size{};
    bool cancelled = false;
    const auto stack_register = context.register_storage(
        context.image().coff_header().machine == pe::Machine::amd64 ? "RSP" : "ESP");
    if (!context.options().stack) {
        span.result("disabled");
        return;
    }
    for (const auto& [entry, function] : context.functions()) {
        ++eligible_functions;
        std::uint32_t frame_size = 0;
        std::int64_t stack_pointer_delta = 0;
        std::int64_t frame_pointer_delta = 0;
        std::optional<std::string> frame_pointer;
        std::vector<Address> ordered_starts(function.instruction_starts.begin(), function.instruction_starts.end());
        std::sort(ordered_starts.begin(), ordered_starts.end());
        ordered_starts.erase(std::unique(ordered_starts.begin(), ordered_starts.end()), ordered_starts.end());
        if (ordered_starts.empty()) {
            stack_frames_updated += context.set_function_stack_frame(entry, frame_size, stack_pointer_delta,
                                                                    frame_pointer)
                                       ? 1U
                                       : 0U;
            continue;
        }

        const auto instruction_index_at = [&](Address address) -> std::optional<std::size_t> {
            const auto found = std::lower_bound(ordered_starts.begin(), ordered_starts.end(), address);
            if (found == ordered_starts.end() || *found != address) {
                return std::nullopt;
            }
            return static_cast<std::size_t>(found - ordered_starts.begin());
        };
        const auto next_instruction_index = [&](std::size_t index) -> std::optional<std::size_t> {
            if (index + 1U >= ordered_starts.size()) {
                return std::nullopt;
            }
            const auto found = context.instructions().find(ordered_starts[index]);
            if (found == context.instructions().end()) {
                return std::nullopt;
            }
            const auto length = found->second.instruction.length;
            if (length > std::numeric_limits<Address>::max() - ordered_starts[index] ||
                ordered_starts[index] + length != ordered_starts[index + 1U]) {
                return std::nullopt;
            }
            return index + 1U;
        };
        const auto is_branch = [](sleigh_runtime::FlowKind kind) {
            return kind == sleigh_runtime::FlowKind::branch ||
                   kind == sleigh_runtime::FlowKind::conditional_branch ||
                   kind == sleigh_runtime::FlowKind::indirect_branch;
        };
        const auto is_call = [](sleigh_runtime::FlowKind kind) {
            return kind == sleigh_runtime::FlowKind::call || kind == sleigh_runtime::FlowKind::indirect_call ||
                   kind == sleigh_runtime::FlowKind::conditional_call;
        };
        const auto call_fixup_name = [&](const sleigh_runtime::Instruction& decoded_instruction)
            -> std::optional<std::string> {
            if (!is_call(decoded_instruction.flow.kind) || !decoded_instruction.flow.target ||
                decoded_instruction.flow.target->space != "ram") {
                return std::nullopt;
            }
            const auto* target = context.function_at(decoded_instruction.flow.target->offset);
            if (target == nullptr) {
                return std::nullopt;
            }
            return context.effective_call_fixup_name(*target);
        };
        const auto transfer_instruction_state = [&](const InstructionRecord& instruction_record,
                                                    StackFlowState state) {
            const auto& decoded_instruction = instruction_record.instruction;
            retain_register_facts(state);
            const auto fixup = call_fixup_name(decoded_instruction);
            const bool alloca_probe_call =
                context.image().coff_header().machine == pe::Machine::amd64 &&
                fixup && *fixup == "alloca_probe";
            const bool security_check_cookie_call = fixup && *fixup == "security_check_cookie";
            const auto entry_stack_offset = stack_register ? state.stack_offsets.find(*stack_register)
                                                           : state.stack_offsets.end();
            const std::optional<std::int64_t> saved_stack_offset =
                entry_stack_offset == state.stack_offsets.end()
                    ? std::nullopt
                    : std::optional<std::int64_t>{entry_stack_offset->second};
            for (const auto& operation : decoded_instruction.pcode) {
                stack_integer_subpieces_propagated += apply_symbolic_output(state, operation) ? 1U : 0U;
            }
            if (is_call(decoded_instruction.flow.kind)) {
                if (stack_register && !security_check_cookie_call) {
                    if (saved_stack_offset) {
                        state.stack_offsets[*stack_register] = *saved_stack_offset;
                    } else {
                        state.stack_offsets.erase(*stack_register);
                    }
                }
                const auto invalidate_named_register = [&](std::string_view name) {
                    if (const auto storage = context.register_storage(name)) {
                        invalidate_register_facts(state, *storage);
                    }
                };
                if (context.image().coff_header().machine == pe::Machine::amd64) {
                    // These x64 call-fixups replace CALL with their injected p-code. Preserve the p-code's
                    // resulting stack and register facts instead of applying the usual ABI call kills.
                    if (!alloca_probe_call && !security_check_cookie_call) {
                        // The Windows x64 compiler spec lists RSI and RDI as unaffected across calls.
                        for (const auto name : {"RAX", "RCX", "RDX", "R8", "R9", "R10", "R11"}) {
                            invalidate_named_register(name);
                        }
                    }
                } else if (!security_check_cookie_call) {
                    for (const auto name : {"EAX", "ECX", "EDX"}) {
                        invalidate_named_register(name);
                    }
                }
            }
            retain_register_facts(state);
            return state;
        };

        std::vector<std::size_t> leaders{0U};
        const auto add_leader = [&](std::size_t index) {
            if (index < ordered_starts.size()) {
                leaders.push_back(index);
            }
        };
        const auto entry_index = instruction_index_at(entry);
        if (entry_index) {
            add_leader(*entry_index);
        }
        for (std::size_t index = 0; index < ordered_starts.size(); ++index) {
            const auto instruction = context.instructions().find(ordered_starts[index]);
            if (index > 0U && !next_instruction_index(index - 1U)) {
                add_leader(index);
            }
            if (instruction == context.instructions().end()) {
                continue;
            }
            const auto& flow = instruction->second.instruction.flow;
            if (is_branch(flow.kind) && flow.target && flow.target->space == "ram") {
                if (const auto target_index = instruction_index_at(flow.target->offset)) {
                    add_leader(*target_index);
                }
            }
            if (flow.kind != sleigh_runtime::FlowKind::none) {
                if (const auto next_index = next_instruction_index(index)) {
                    add_leader(*next_index);
                }
            }
        }
        std::sort(leaders.begin(), leaders.end());
        leaders.erase(std::unique(leaders.begin(), leaders.end()), leaders.end());

        std::vector<StackBasicBlock> blocks;
        blocks.reserve(leaders.size());
        std::vector<std::size_t> block_for_instruction(ordered_starts.size());
        for (std::size_t leader_index = 0; leader_index < leaders.size(); ++leader_index) {
            const auto first = leaders[leader_index];
            const auto last = leader_index + 1U < leaders.size() ? leaders[leader_index + 1U] - 1U
                                                                  : ordered_starts.size() - 1U;
            const auto block_index = blocks.size();
            blocks.push_back(StackBasicBlock{first, last, {}});
            for (std::size_t index = first; index <= last; ++index) {
                block_for_instruction[index] = block_index;
            }
        }
        cfg_blocks += blocks.size();
        for (std::size_t block_index = 0; block_index < blocks.size(); ++block_index) {
            const auto last_index = blocks[block_index].last_instruction_index;
            const auto instruction = context.instructions().find(ordered_starts[last_index]);
            if (instruction == context.instructions().end()) {
                continue;
            }
            const auto& flow = instruction->second.instruction.flow;
            const auto add_successor = [&](std::size_t target_block) {
                auto& successors = blocks[block_index].successors;
                if (std::find(successors.begin(), successors.end(), target_block) == successors.end()) {
                    successors.push_back(target_block);
                }
            };
            // SymbolicPropogator follows a conditional instruction's fallthrough
            // in the current trace, then visits the saved taken branch. Preserve
            // that order because stack aliases are may-observations and a join
            // retains the first concrete value seen for a register.
            if (flow.has_fallthrough) {
                if (const auto next_index = next_instruction_index(last_index)) {
                    add_successor(block_for_instruction[*next_index]);
                }
            }
            if (is_branch(flow.kind) && flow.target && flow.target->space == "ram") {
                if (const auto target_index = instruction_index_at(flow.target->offset)) {
                    add_successor(block_for_instruction[*target_index]);
                }
            }
        }

        const auto cfg_components = stack_cfg_components(blocks);
        cfg_loop_replay_budget_skips += cfg_components.loop_replay_budget_exceeded ? 1U : 0U;
        std::vector<std::optional<StackFlowState>> block_inputs(blocks.size());
        std::vector<bool> block_visited(blocks.size());
        std::vector<bool> block_loop_header_replay_consumed(blocks.size());
        std::vector<bool> block_loop_exit_replay_consumed(blocks.size());
        std::vector<std::optional<std::size_t>> block_loop_replay_origin_component(blocks.size());
        std::deque<std::size_t> pending_blocks;
        if (entry_index) {
            StackFlowState initial_state;
            if (stack_register) {
                initial_state.stack_offsets.emplace(*stack_register, 0);
            }
            const auto entry_block = block_for_instruction[*entry_index];
            block_inputs[entry_block] = std::move(initial_state);
            pending_blocks.push_back(entry_block);
            ++cfg_state_updates;
        }
        const auto propagate_loop_exit_state = [&](std::size_t loop_header, const StackFlowState& loop_exit_state,
                                                   std::size_t loop_component) {
            for (auto successor = blocks[loop_header].successors.rbegin();
                 successor != blocks[loop_header].successors.rend(); ++successor) {
                const auto exit_block = *successor;
                if (cfg_components.component_by_block[exit_block] == loop_component) {
                    continue;
                }
                if (!block_inputs[exit_block]) {
                    block_inputs[exit_block] = loop_exit_state;
                    block_loop_replay_origin_component[exit_block] = loop_component;
                    pending_blocks.push_back(exit_block);
                    ++cfg_state_updates;
                    continue;
                }
                ++cfg_state_merges;
                auto& joined_state = *block_inputs[exit_block];
                const bool allow_replacement =
                    !block_visited[exit_block] || !block_loop_exit_replay_consumed[exit_block];
                const bool changed = merge_register_observations(joined_state.stack_offsets,
                                                                  loop_exit_state.stack_offsets,
                                                                  allow_replacement,
                                                                  cfg_register_path_replacements) |
                                     merge_register_observations(joined_state.integer_constants,
                                                                  loop_exit_state.integer_constants,
                                                                  allow_replacement,
                                                                  cfg_register_path_replacements);
                if (changed) {
                    if (block_visited[exit_block] && allow_replacement) {
                        block_loop_exit_replay_consumed[exit_block] = true;
                    }
                    block_loop_replay_origin_component[exit_block] = loop_component;
                    pending_blocks.push_back(exit_block);
                    ++cfg_state_updates;
                }
            }
        };
        while (!pending_blocks.empty()) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            // A LIFO worklist follows the fallthrough path to completion before
            // visiting saved conditional edges, as SymbolicPropogator does.
            const auto block_index = pending_blocks.back();
            pending_blocks.pop_back();
            if (!block_visited[block_index]) {
                block_visited[block_index] = true;
                ++cfg_blocks_visited;
            }
            auto outgoing_state = *block_inputs[block_index];
            const auto replay_origin_component = block_loop_replay_origin_component[block_index];
            for (std::size_t index = blocks[block_index].first_instruction_index;
                 index <= blocks[block_index].last_instruction_index; ++index) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                const auto instruction = context.instructions().find(ordered_starts[index]);
                if (instruction != context.instructions().end()) {
                    outgoing_state = transfer_instruction_state(instruction->second, std::move(outgoing_state));
                }
            }
            if (cancelled) {
                break;
            }
            for (auto successor_iterator = blocks[block_index].successors.rbegin();
                 successor_iterator != blocks[block_index].successors.rend(); ++successor_iterator) {
                const auto successor = *successor_iterator;
                const auto source_component = cfg_components.loop_replay_enabled
                                                  ? cfg_components.component_by_block[block_index]
                                                  : std::numeric_limits<std::size_t>::max();
                const auto successor_component = cfg_components.loop_replay_enabled
                                                     ? cfg_components.component_by_block[successor]
                                                     : std::numeric_limits<std::size_t>::max();
                if (cfg_components.loop_replay_enabled && replay_origin_component &&
                    successor_component == *replay_origin_component) {
                    // Do not feed the saved post-loop path back into its originating loop component.
                    continue;
                }
                if (cfg_components.loop_replay_enabled && block_visited[successor] &&
                    source_component == successor_component && cfg_components.cyclic[source_component] &&
                    !block_loop_header_replay_consumed[successor]) {
                    // Compare one loop-backedge state with the header's first-path state, then evaluate the header
                    // from the loop-carried facts without replacing the header input. Only states leaving the loop
                    // component are replayed, so first-iteration references inside the loop stay intact.
                    auto loop_header_state = *block_inputs[successor];
                    ++cfg_state_merges;
                    const bool changed = merge_register_observations(loop_header_state.stack_offsets,
                                                                      outgoing_state.stack_offsets,
                                                                      true,
                                                                      cfg_register_path_replacements) |
                                         merge_register_observations(loop_header_state.integer_constants,
                                                                      outgoing_state.integer_constants,
                                                                      true,
                                                                      cfg_register_path_replacements);
                    if (changed) {
                        block_loop_header_replay_consumed[successor] = true;
                        ++cfg_loop_carried_replays;
                        for (std::size_t replay_index = blocks[successor].first_instruction_index;
                             replay_index <= blocks[successor].last_instruction_index; ++replay_index) {
                            if (cancellation.is_cancelled()) {
                                cancelled = true;
                                break;
                            }
                            const auto replay_instruction = context.instructions().find(ordered_starts[replay_index]);
                            if (replay_instruction != context.instructions().end()) {
                                loop_header_state = transfer_instruction_state(replay_instruction->second,
                                                                               std::move(loop_header_state));
                            }
                        }
                        if (cancelled) {
                            break;
                        }
                        propagate_loop_exit_state(successor, loop_header_state, successor_component);
                        continue;
                    }
                }
                if (!block_inputs[successor]) {
                    block_inputs[successor] = outgoing_state;
                    block_loop_replay_origin_component[successor] = replay_origin_component;
                    pending_blocks.push_back(successor);
                    ++cfg_state_updates;
                    continue;
                }
                ++cfg_state_merges;
                auto& joined_state = *block_inputs[successor];
                const bool replay_exit_path = cfg_components.loop_replay_enabled && replay_origin_component &&
                                              successor_component != *replay_origin_component;
                const bool allow_loop_replay = replay_exit_path && !block_loop_exit_replay_consumed[successor];
                const bool changed = merge_register_observations(joined_state.stack_offsets,
                                                                  outgoing_state.stack_offsets,
                                                                  !block_visited[successor] || allow_loop_replay,
                                                                  cfg_register_path_replacements) |
                                     merge_register_observations(joined_state.integer_constants,
                                                                  outgoing_state.integer_constants,
                                                                  !block_visited[successor] || allow_loop_replay,
                                                                  cfg_register_path_replacements);
                if (changed) {
                    if (block_visited[successor] && allow_loop_replay) {
                        block_loop_exit_replay_consumed[successor] = true;
                    }
                    if (replay_exit_path) {
                        block_loop_replay_origin_component[successor] = replay_origin_component;
                    }
                    pending_blocks.push_back(successor);
                    ++cfg_state_updates;
                }
            }
        }
        if (cancelled) {
            break;
        }

        if (stack_register) {
            // The entry stack value is seeded in the CFG state above.
        }
        for (std::size_t block_index = 0; block_index < blocks.size(); ++block_index) {
            if (!block_inputs[block_index]) {
                continue;
            }
            StackFlowState block_state = *block_inputs[block_index];
            auto& symbolic_stack_offsets = block_state.stack_offsets;
            auto& symbolic_integer_constants = block_state.integer_constants;
            for (std::size_t instruction_index = blocks[block_index].first_instruction_index;
                 instruction_index <= blocks[block_index].last_instruction_index; ++instruction_index) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            const Address address = ordered_starts[instruction_index];
            ++instructions_considered;
            const auto instruction = context.instructions().find(address);
            if (instruction == context.instructions().end()) {
                ++missing_instruction_records;
                continue;
            }
            // Sleigh stores the mnemonic and operand body separately. The
            // original NewFunctionStackAnalysisCmd consumes instruction
            // semantics, so combine both fields before recognizing prologue
            // and epilogue instructions.
            std::string assembly =
                instruction->second.instruction.mnemonic + " " + instruction->second.instruction.assembly;
            std::transform(assembly.begin(), assembly.end(), assembly.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            if (assembly.find("sub rsp") != std::string::npos || assembly.find("sub esp") != std::string::npos) {
                if (const auto immediate = frame_immediate(assembly)) {
                    frame_size += *immediate;
                    stack_pointer_delta -= *immediate;
                    ++stack_allocations;
                }
            }
            if (assembly.find("add rsp") != std::string::npos || assembly.find("add esp") != std::string::npos) {
                if (const auto immediate = frame_immediate(assembly)) {
                    stack_pointer_delta += *immediate;
                    ++stack_deallocations;
                }
            }
            auto mnemonic = instruction->second.instruction.mnemonic;
            std::transform(mnemonic.begin(), mnemonic.end(), mnemonic.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            const auto& operands = instruction->second.instruction.operands;
            const auto stack_transfer_width = stack_transfer_size(
                operands.empty() ? std::string{} : operands.front().text, context.image().coff_header().machine);
            if (mnemonic == "push" || mnemonic == "pushf" || mnemonic == "pushfd" || mnemonic == "pushfq") {
                stack_pointer_delta -= stack_transfer_width;
                ++stack_allocations;
            }
            if (mnemonic == "pop" || mnemonic == "popf" || mnemonic == "popfd" || mnemonic == "popfq") {
                stack_pointer_delta += stack_transfer_width;
                ++stack_deallocations;
            }
            if (assembly.find("mov rbp, rsp") != std::string::npos) {
                frame_pointer = "rbp";
                frame_pointer_delta = stack_pointer_delta;
                ++frame_pointer_setups;
            }
            bool found_stack_storage = false;
            const auto record_storage = [&](std::string_view storage_text, std::int64_t offset,
                                            std::uint32_t size,
                                            std::optional<std::size_t> operand_index) {
                // NewFunctionStackAnalysisCmd passes the sign-extended symbolic
                // offset through a Java `(int)` cast before recording storage.
                // Preserve that wraparound for large dynamic RSP adjustments.
                const auto ghidra_offset = static_cast<std::int32_t>(static_cast<std::uint32_t>(offset));
                stack_offsets_narrowed += ghidra_offset != offset ? 1U : 0U;
                offset = ghidra_offset;
                if (offset >= 2048 || offset < -65536) {
                    ++offsets_out_of_range;
                    return;
                }
                ++stack_operands_parsed;
                const bool parameter = offset >= stack_parameter_offset(context.image().coff_header().machine);
                if (parameter && !context.options().create_stack_parameters) {
                    ++stack_parameter_variables_suppressed;
                } else {
                    std::ostringstream name;
                    if (parameter)
                        name << "param_" << std::hex << offset;
                    else {
                        // Ghidra's default stack name distinguishes locals below
                        // the entry stack pointer (`local_18`) from positive
                        // stack slots (`local_res8`). Keep the visible names
                        // compatible while retaining the same signed storage.
                        name << (offset < 0 ? "local_" : "local_res") << std::hex << std::nouppercase
                             << std::llabs(offset);
                    }
                    if (context.add_stack_variable(entry, StackVariable{offset, size, name.str(), parameter}))
                        ++stack_variables_added;
                    else
                        ++stack_variable_noops;
                }
                stack_references_added += context.add_reference(
                                              Reference{address, 0, ReferenceKind::stack, operand_index, std::nullopt,
                                                        FlowOverride::none, true, offset})
                                              ? 1U
                                              : 0U;
                ++stack_slots;
                parameter_slots += parameter ? 1U : 0U;
                local_slots += parameter ? 0U : 1U;
                found_stack_storage = true;
            };

            const auto& decoded_instruction = instruction->second.instruction;
            const auto memory_operand_index = [&]() -> std::optional<std::size_t> {
                for (std::size_t index = 0; index < operands.size(); ++index) {
                    if (operands[index].text.find('[') != std::string::npos &&
                        operands[index].text.find(']') != std::string::npos) {
                        return index;
                    }
                }
                return std::nullopt;
            };
            const auto pcode_operand_index = [&](const sleigh_runtime::PcodeOp& operation,
                                                  bool address_expression) -> std::optional<std::size_t> {
                if (operation.source_operand && *operation.source_operand < operands.size()) {
                    return operation.source_operand;
                }
                return address_expression ? std::optional<std::size_t>{0U} : memory_operand_index();
            };
            const auto storage_text_at = [&](std::optional<std::size_t> operand_index) -> std::string_view {
                return operand_index && *operand_index < operands.size() ? std::string_view{operands[*operand_index].text}
                                                                         : std::string_view{decoded_instruction.assembly};
            };

            const auto invalidate_register_aliases = [&](const sleigh_runtime::Varnode& written_register) {
                std::erase_if(symbolic_stack_offsets, [&](const auto& item) {
                    return register_storage_overlaps(item.first, written_register);
                });
                std::erase_if(symbolic_integer_constants, [&](const auto& item) {
                    return register_storage_overlaps(item.first, written_register);
                });
            };
            const auto apply_stack_offset_output = [&](const sleigh_runtime::PcodeOp& operation) {
                if (!operation.output) {
                    return;
                }
                const auto stack_offset = evaluate_stack_offset(operation, symbolic_stack_offsets,
                                                                symbolic_integer_constants);
                const auto integer_constant = evaluate_integer_constant(operation, symbolic_integer_constants);
                if (operation.output->space.name() == "register") {
                    invalidate_register_aliases(*operation.output);
                } else {
                    symbolic_stack_offsets.erase(*operation.output);
                    symbolic_integer_constants.erase(*operation.output);
                }
                if (stack_offset) {
                    symbolic_stack_offsets[*operation.output] = *stack_offset;
                }
                if (integer_constant) {
                    symbolic_integer_constants[*operation.output] = *integer_constant;
                    stack_integer_subpieces_propagated +=
                        operation.opcode == sleigh_runtime::PcodeOpcode::subpiece ? 1U : 0U;
                }
            };

            bool pcode_handled_instruction = false;
            if (!decoded_instruction.pcode.empty()) {
                // Unique varnodes are local to one decoded instruction. Keep only
                // register aliases between instructions, then rebuild the temporary
                // stack-address expressions from this instruction's own p-code.
                std::erase_if(symbolic_stack_offsets, [](const auto& item) {
                    return item.first.space.name() != "register";
                });
                std::erase_if(symbolic_integer_constants, [](const auto& item) {
                    return item.first.space.name() != "register";
                });
                const auto entry_stack_offset = stack_register ? symbolic_stack_offsets.find(*stack_register)
                                                               : symbolic_stack_offsets.end();
                const std::optional<std::int64_t> saved_stack_offset =
                    entry_stack_offset == symbolic_stack_offsets.end()
                        ? std::nullopt
                        : std::optional<std::int64_t>{entry_stack_offset->second};
                std::optional<std::int64_t> lea_stack_offset;
                const bool call_instruction = decoded_instruction.flow.kind == sleigh_runtime::FlowKind::call ||
                                              decoded_instruction.flow.kind == sleigh_runtime::FlowKind::indirect_call ||
                                              decoded_instruction.flow.kind == sleigh_runtime::FlowKind::conditional_call;
                const auto fixup = call_instruction ? call_fixup_name(decoded_instruction) : std::nullopt;
                const bool alloca_probe_call = context.image().coff_header().machine == pe::Machine::amd64 &&
                                               fixup && *fixup == "alloca_probe";
                const bool security_check_cookie_call = fixup && *fixup == "security_check_cookie";
                const bool return_instruction = decoded_instruction.flow.kind == sleigh_runtime::FlowKind::return_op;
                const bool push_instruction = mnemonic == "push" || mnemonic == "pushf" || mnemonic == "pushfd" ||
                                              mnemonic == "pushfq";
                const bool pop_instruction = mnemonic == "pop" || mnemonic == "popf" || mnemonic == "popfd" ||
                                             mnemonic == "popfq";
                const bool address_transfer_instruction = mnemonic == "lea";

                for (const auto& operation : decoded_instruction.pcode) {
                    const bool load = operation.opcode == sleigh_runtime::PcodeOpcode::load;
                    const bool store = operation.opcode == sleigh_runtime::PcodeOpcode::store;
                    if ((load || store) && !call_instruction && !return_instruction &&
                        !(push_instruction && store) && !(pop_instruction && load)) {
                        const std::size_t address_input = load ? (operation.inputs.empty() ? 0U
                                                                                           : operation.inputs.size() - 1U)
                                                               : 1U;
                        if (address_input < operation.inputs.size()) {
                            if (const auto stack_offset = symbolic_stack_offsets.find(operation.inputs[address_input]);
                                stack_offset != symbolic_stack_offsets.end()) {
                                const auto operand_index = pcode_operand_index(operation, false);
                                const auto storage_text = storage_text_at(operand_index);
                                const auto size = load && operation.output
                                                      ? operation.output->size
                                                      : store && operation.inputs.size() > 2U
                                                            ? operation.inputs[2].size
                                                            : stack_reference_size(instruction->second, storage_text);
                                record_storage(storage_text, stack_offset->second, std::max(size, 1U), operand_index);
                                pcode_handled_instruction = true;
                            }
                        }
                    }
                    apply_stack_offset_output(operation);
                    if (address_transfer_instruction && operation.output &&
                        operation.output->space.name() == "register") {
                        if (const auto value = symbolic_stack_offsets.find(*operation.output);
                            value != symbolic_stack_offsets.end()) {
                            lea_stack_offset = value->second;
                        }
                    }
                }

                if (address_transfer_instruction && lea_stack_offset) {
                    record_storage(storage_text_at(std::size_t{0}), *lea_stack_offset, 1U, std::size_t{0});
                    pcode_handled_instruction = true;
                }
                if (call_instruction) {
                    // A call's p-code contains the transient return-address push.
                    // The callee returns with the caller's stack pointer restored,
                    // except when a call-fixup replaces CALL itself and its injected p-code leaves
                    // the original call's stack effect in the symbolic state.
                    if (stack_register && saved_stack_offset && !security_check_cookie_call) {
                        symbolic_stack_offsets[*stack_register] = *saved_stack_offset;
                    }
                    const auto invalidate_named_register = [&](std::string_view name) {
                        if (const auto storage = context.register_storage(name)) {
                            invalidate_register_aliases(*storage);
                        }
                    };
                    if (context.image().coff_header().machine == pe::Machine::amd64) {
                        if (alloca_probe_call) {
                            // Match the compiler-spec replacement precisely: the callfixup adjusts only RSP.
                            ++alloca_probe_calls_preserved;
                        } else if (!security_check_cookie_call) {
                            // The Windows x64 compiler spec lists RSI and RDI as unaffected across calls.
                            for (const auto name : {"RAX", "RCX", "RDX", "R8", "R9", "R10", "R11"}) {
                                invalidate_named_register(name);
                            }
                        }
                    } else {
                        if (security_check_cookie_call) {
                            ++security_check_cookie_calls_preserved;
                        } else {
                            for (const auto name : {"EAX", "ECX", "EDX"}) {
                                invalidate_named_register(name);
                            }
                        }
                    }
                    if (context.image().coff_header().machine == pe::Machine::amd64 &&
                        security_check_cookie_call) {
                        ++security_check_cookie_calls_preserved;
                    }
                    pcode_handled_instruction = true;
                }
                if (return_instruction || push_instruction || pop_instruction) {
                    pcode_handled_instruction = true;
                }
            }

            if (!pcode_handled_instruction) {
                for (std::size_t operand_index = 0; operand_index < operands.size(); ++operand_index) {
                    const auto& operand = operands[operand_index];
                    const auto parsed = parse_stack_operand(operand.text);
                    if (!parsed)
                        continue;
                    auto adjusted = *parsed;
                    adjusted.second += adjusted.first.starts_with("rbp") || adjusted.first.starts_with("ebp")
                                           ? frame_pointer_delta
                                           : stack_pointer_delta;
                    record_storage(operand.text, adjusted.second,
                                   stack_reference_size(instruction->second, operand.text), operand_index);
                }
            }
            if (!found_stack_storage && !pcode_handled_instruction) {
                ++frame_operand_fallbacks;
                if (const auto parsed = parse_stack_operand(assembly)) {
                    auto adjusted = *parsed;
                    adjusted.second += adjusted.first.starts_with("rbp") || adjusted.first.starts_with("ebp")
                                           ? frame_pointer_delta
                                           : stack_pointer_delta;
                    record_storage(assembly, adjusted.second,
                                   stack_reference_size(instruction->second, assembly), std::nullopt);
                }
            }
            }
            if (cancelled) {
                break;
            }
        }
        if (cancelled) {
            break;
        }
        stack_frames_updated +=
            context.set_function_stack_frame(entry, frame_size, stack_pointer_delta, frame_pointer) ? 1U : 0U;
        accumulated_stack_delta += stack_pointer_delta;
        accumulated_frame_delta += frame_pointer_delta;
        maximum_frame_size = std::max(maximum_frame_size, frame_size);
    }
    span.attribute("recode.analyzer.eligible_functions", static_cast<std::int64_t>(eligible_functions));
    span.attribute("recode.analyzer.instructions_considered", static_cast<std::int64_t>(instructions_considered));
    span.attribute("recode.analyzer.missing_instruction_records",
                   static_cast<std::int64_t>(missing_instruction_records));
    span.attribute("recode.analyzer.stack_allocations", static_cast<std::int64_t>(stack_allocations));
    span.attribute("recode.analyzer.stack_deallocations", static_cast<std::int64_t>(stack_deallocations));
    span.attribute("recode.analyzer.frame_pointer_setups", static_cast<std::int64_t>(frame_pointer_setups));
    span.attribute("recode.analyzer.frame_operand_fallbacks", static_cast<std::int64_t>(frame_operand_fallbacks));
    span.attribute("recode.analyzer.stack_operands_parsed", static_cast<std::int64_t>(stack_operands_parsed));
    span.attribute("recode.analyzer.offsets_out_of_range", static_cast<std::int64_t>(offsets_out_of_range));
    span.attribute("recode.analyzer.stack_offsets_narrowed", static_cast<std::int64_t>(stack_offsets_narrowed));
    span.attribute("recode.analyzer.stack_integer_subpieces_propagated",
                   static_cast<std::int64_t>(stack_integer_subpieces_propagated));
    span.attribute("recode.analyzer.stack_variables_added", static_cast<std::int64_t>(stack_variables_added));
    span.attribute("recode.analyzer.stack_variable_noops", static_cast<std::int64_t>(stack_variable_noops));
    span.attribute("recode.analyzer.stack_parameter_variables_suppressed",
                   static_cast<std::int64_t>(stack_parameter_variables_suppressed));
    span.attribute("recode.analyzer.alloca_probe_calls_preserved",
                   static_cast<std::int64_t>(alloca_probe_calls_preserved));
    span.attribute("recode.analyzer.security_check_cookie_calls_preserved",
                   static_cast<std::int64_t>(security_check_cookie_calls_preserved));
    span.attribute("recode.analyzer.cfg_blocks", static_cast<std::int64_t>(cfg_blocks));
    span.attribute("recode.analyzer.cfg_traversal_order", "fallthrough_depth_first");
    span.attribute("recode.analyzer.cfg_blocks_visited", static_cast<std::int64_t>(cfg_blocks_visited));
    span.attribute("recode.analyzer.cfg_state_merges", static_cast<std::int64_t>(cfg_state_merges));
    span.attribute("recode.analyzer.cfg_state_updates", static_cast<std::int64_t>(cfg_state_updates));
    span.attribute("recode.analyzer.cfg_register_path_replacements",
                   static_cast<std::int64_t>(cfg_register_path_replacements));
    span.attribute("recode.analyzer.cfg_loop_carried_replays", static_cast<std::int64_t>(cfg_loop_carried_replays));
    span.attribute("recode.analyzer.cfg_loop_replay_budget_skips",
                   static_cast<std::int64_t>(cfg_loop_replay_budget_skips));
    span.attribute("recode.analyzer.stack_references_added", static_cast<std::int64_t>(stack_references_added));
    span.attribute("recode.analyzer.stack_frames_updated", static_cast<std::int64_t>(stack_frames_updated));
    span.attribute("recode.analyzer.stack_slots", static_cast<std::int64_t>(stack_slots));
    span.attribute("recode.analyzer.parameter_slots", static_cast<std::int64_t>(parameter_slots));
    span.attribute("recode.analyzer.local_slots", static_cast<std::int64_t>(local_slots));
    span.attribute("recode.analyzer.accumulated_stack_pointer_delta", accumulated_stack_delta);
    span.attribute("recode.analyzer.accumulated_frame_pointer_delta", accumulated_frame_delta);
    span.attribute("recode.analyzer.maximum_frame_size", static_cast<std::int64_t>(maximum_frame_size));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : stack_slots != 0U ? "stack_storage_found" : "no_stack_storage";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : stack_slots != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", "Stack frame analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.stack_slots", static_cast<std::int64_t>(stack_slots)},
                              telemetry::Field{"recode.analyzer.stack_offsets_narrowed",
                                               static_cast<std::int64_t>(stack_offsets_narrowed)},
                              telemetry::Field{"recode.analyzer.stack_integer_subpieces_propagated",
                                               static_cast<std::int64_t>(stack_integer_subpieces_propagated)},
                              telemetry::Field{"recode.analyzer.stack_frames_updated",
                                               static_cast<std::int64_t>(stack_frames_updated)},
                              telemetry::Field{"recode.analyzer.alloca_probe_calls_preserved",
                                               static_cast<std::int64_t>(alloca_probe_calls_preserved)},
                              telemetry::Field{"recode.analyzer.security_check_cookie_calls_preserved",
                                               static_cast<std::int64_t>(security_check_cookie_calls_preserved)},
                              telemetry::Field{"recode.analyzer.cfg_blocks_visited",
                                               static_cast<std::int64_t>(cfg_blocks_visited)},
                              telemetry::Field{"recode.analyzer.cfg_traversal_order",
                                               std::string{"fallthrough_depth_first"}},
                              telemetry::Field{"recode.analyzer.cfg_state_updates",
                                               static_cast<std::int64_t>(cfg_state_updates)},
                              telemetry::Field{"recode.analyzer.cfg_register_path_replacements",
                                               static_cast<std::int64_t>(cfg_register_path_replacements)},
                              telemetry::Field{"recode.analyzer.cfg_loop_carried_replays",
                                               static_cast<std::int64_t>(cfg_loop_carried_replays)},
                              telemetry::Field{"recode.analyzer.cfg_loop_replay_budget_skips",
                                               static_cast<std::int64_t>(cfg_loop_replay_budget_skips)},
                              telemetry::Field{"recode.analyzer.maximum_frame_size",
                                               static_cast<std::int64_t>(maximum_frame_size)}});
}

} // namespace recode::analyzer
