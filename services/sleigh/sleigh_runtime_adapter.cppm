// Module purpose: This module adapts the legacy Sleigh implementation into the public decoder API while keeping
// mutable parser state serialized and binding each shared runtime cache entry to the exact compiled SLA bytes loaded.
module sleigh_runtime;

import std;
import recode.core;
import :internal;

namespace sleigh_runtime {
namespace {

/// Reads and hashes one bounded compiled SLA file using its exact binary bytes.
/// @param path Compiled specification path selected for runtime loading.
/// @return Versioned SHA-256 identity independent of path, size, and file timestamp.
std::string specification_content_fingerprint(const std::filesystem::path& path);

/// Converts a legacy Ghidra varnode into the owning public representation.
[[nodiscard]] Varnode materialize_varnode(const sleigh_runtime::ghidra::VarnodeData& varnode) {
    // Ghidra reference: Ghidra/Features/Decompiler/src/decompile/cpp/sleigh.cc
    // SleighBuilder::generateLocation() and PcodeCacher::emit().
    if (varnode.space == nullptr) {
        throw std::runtime_error("Sleigh emitted a p-code varnode without an address space");
    }
    return Varnode{varnode.space->getName(), varnode.offset, varnode.size};
}

/// Captures the assembly callback emitted by the legacy Sleigh runtime.
// Ghidra reference: Ghidra/Features/Decompiler/src/decompile/cpp/sleigh.cc
// Sleigh::printAssembly().
class AssemblyCapture final : public sleigh_runtime::ghidra::AssemblyEmit {
public:
    /// Stores the mnemonic and operand body for one decoded instruction.
    void dump(const sleigh_runtime::ghidra::Address&, const sleigh_runtime::ghidra::string& mnemonic,
              const sleigh_runtime::ghidra::string& body) override {
        mnemonic_ = mnemonic;
        body_ = body;
    }

    /// Returns the captured instruction mnemonic.
    [[nodiscard]] const std::string& mnemonic() const {
        return mnemonic_;
    }

    /// Returns the captured printable operand body.
    [[nodiscard]] const std::string& body() const {
        return body_;
    }

private:
    std::string mnemonic_;
    std::string body_;
};

/// Captures and owns every raw p-code operation emitted for one instruction.
// Ghidra reference: Ghidra/Features/Decompiler/src/decompile/cpp/sleigh.cc
// Sleigh::oneInstruction() and PcodeEmit::dump().
class PcodeCapture final : public sleigh_runtime::ghidra::PcodeEmit {
public:
    /// Copies the raw operation before the legacy cache can reuse its storage.
    void dump(const sleigh_runtime::ghidra::Address&, sleigh_runtime::ghidra::OpCode opcode,
              sleigh_runtime::ghidra::VarnodeData* output, sleigh_runtime::ghidra::VarnodeData* inputs,
              sleigh_runtime::ghidra::int4 input_count) override {
        PcodeOp op{static_cast<PcodeOpcode>(opcode), std::nullopt, {}};
        if (output != nullptr) {
            op.output = materialize_varnode(*output);
        }
        op.inputs.reserve(static_cast<std::size_t>(input_count));
        for (sleigh_runtime::ghidra::int4 index = 0; index < input_count; ++index) {
            op.inputs.push_back(materialize_varnode(inputs[index]));
        }
        if ((opcode == sleigh_runtime::ghidra::CPUI_LOAD || opcode == sleigh_runtime::ghidra::CPUI_STORE) &&
            input_count > 0 && inputs[0].space != nullptr &&
            inputs[0].space->getType() == sleigh_runtime::ghidra::IPTR_CONSTANT) {
            auto* memory_space = reinterpret_cast<sleigh_runtime::ghidra::AddrSpace*>(inputs[0].offset);
            if (memory_space != nullptr) {
                op.memory_space = memory_space->getName();
            }
        }
        operations_.push_back(std::move(op));
    }

    /// Moves the captured p-code sequence into the public result.
    std::vector<PcodeOp> take_operations() && {
        return std::move(operations_);
    }

private:
    std::vector<PcodeOp> operations_;
};

/// Retains only control-flow p-code entries and their original positions for temporary subroutine proofs.
class FlowPcodeCapture final : public sleigh_runtime::ghidra::PcodeEmit {
public:
    /// Copies the first input only for flow operations; ordinary operations advance the original p-code index.
    void dump(const sleigh_runtime::ghidra::Address&, sleigh_runtime::ghidra::OpCode opcode,
              sleigh_runtime::ghidra::VarnodeData*, sleigh_runtime::ghidra::VarnodeData* inputs,
              sleigh_runtime::ghidra::int4 input_count) override {
        const auto pcode_index = operation_count_++;
        const auto public_opcode = static_cast<PcodeOpcode>(opcode);
        switch (public_opcode) {
        case PcodeOpcode::branch:
        case PcodeOpcode::cbranch:
        case PcodeOpcode::branch_ind:
        case PcodeOpcode::call:
        case PcodeOpcode::call_ind:
        case PcodeOpcode::return_op: {
            PcodeOp operation{public_opcode, std::nullopt, {}};
            if (input_count > 0) {
                operation.inputs.push_back(materialize_varnode(inputs[0]));
            }
            operations_.push_back(std::move(operation));
            operation_indices_.push_back(pcode_index);
            break;
        }
        default:
            break;
        }
    }

    /// Returns the compact flow operations in their original emission order.
    [[nodiscard]] std::span<const PcodeOp> operations() const noexcept {
        return operations_;
    }

    /// Returns each retained operation's position in the complete p-code sequence.
    [[nodiscard]] std::span<const std::size_t> operation_indices() const noexcept {
        return operation_indices_;
    }

private:
    std::size_t operation_count_{};
    std::vector<PcodeOp> operations_;
    std::vector<std::size_t> operation_indices_;
};

/// Stores a bounded instruction byte window for the standalone SleighLoadImage interface.
// Ghidra reference: Ghidra/Features/Decompiler/src/decompile/cpp/loadimage.hh
// LoadImage::loadFill().
class ByteLoadImage final : public sleigh_runtime::ghidra::SleighLoadImage {
public:
    /// Creates an image whose bytes are supplied by the public decoder call.
    ByteLoadImage() = default;

    /// Replaces the current 16-byte instruction window.
    void set_bytes(std::uint64_t address, std::span<const std::uint8_t> bytes) {
        address_ = address;
        std::fill(window_.begin(), window_.end(), 0);
        std::copy(bytes.begin(), bytes.end(), window_.begin());
    }

    /// Supplies bytes requested by Sleigh's parser and rejects unrelated addresses.
    void loadFill(sleigh_runtime::ghidra::uint1* destination, sleigh_runtime::ghidra::int4 size,
                  const sleigh_runtime::ghidra::Address& address) override {
        if (destination == nullptr || size < 0) {
            throw sleigh_runtime::ghidra::DataUnavailError("Invalid load image request");
        }
        if (address.getOffset() != address_ || static_cast<std::size_t>(size) > window_.size()) {
            throw sleigh_runtime::ghidra::DataUnavailError("Requested bytes are outside the instruction window");
        }
        std::copy_n(window_.begin(), size, destination);
    }

    /// Identifies this in-memory image to the legacy runtime.
    [[nodiscard]] sleigh_runtime::ghidra::string getArchType() const override {
        return "sleigh-runtime";
    }

    /// Raw windows are already addressed by the caller, so no VMA adjustment is needed.
    void adjustVma(long) override {}

private:
    std::array<std::uint8_t, 16> window_{};
    std::uint64_t address_ = 0;
};

/// Removes surrounding whitespace from a printable operand.
[[nodiscard]] std::string trim(std::string value) {
    const auto is_space = [](unsigned char character) { return std::isspace(character) != 0; };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), [&](char character) {
                    return !is_space(static_cast<unsigned char>(character));
                }));
    value.erase(std::find_if(value.rbegin(), value.rend(),
                             [&](char character) { return !is_space(static_cast<unsigned char>(character)); })
                    .base(),
                value.end());
    return value;
}

/// Splits an x86 operand body without splitting commas nested in memory expressions.
[[nodiscard]] std::vector<std::string> split_operands(std::string_view body) {
    std::vector<std::string> operands;
    std::string current;
    int nesting = 0;
    for (const char character : body) {
        if (character == '[' || character == '(') {
            ++nesting;
        } else if (character == ']' || character == ')') {
            nesting = std::max(0, nesting - 1);
        }
        if (character == ',' && nesting == 0) {
            operands.push_back(trim(std::move(current)));
            current.clear();
        } else {
            current += character;
        }
    }
    current = trim(std::move(current));
    if (!current.empty()) {
        operands.push_back(std::move(current));
    }
    return operands;
}

/// Parses a decimal or hexadecimal literal when the printed operand is one literal.
[[nodiscard]] std::optional<std::uint64_t> parse_literal(std::string_view text) {
    if (text.empty()) {
        return std::nullopt;
    }
    std::uint64_t value = 0;
    const char* first = text.data();
    const char* last = text.data() + text.size();
    const int base = text.starts_with("0x") || text.starts_with("0X") ? 16 : 10;
    if (base == 16) {
        first += 2;
    }
    const auto result = std::from_chars(first, last, value, base);
    if (result.ec != std::errc{} || result.ptr != last) {
        return std::nullopt;
    }
    return value;
}

/// Classifies a printed operand while retaining its exact assembly spelling.
[[nodiscard]] Operand classify_operand(std::string text) {
    const std::string lower = [&text] {
        std::string value = text;
        std::transform(value.begin(), value.end(), value.begin(),
                       [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        return value;
    }();
    Operand operand{std::move(text), OperandKind::unknown, std::nullopt};
    if (lower.find('[') != std::string::npos || lower.find(']') != std::string::npos) {
        operand.kind = OperandKind::memory;
    } else if (const auto literal = parse_literal(lower); literal.has_value()) {
        operand.kind = OperandKind::immediate;
        operand.value = literal;
    } else if (lower.starts_with("lab_") || lower.starts_with("fun_") || lower.starts_with("dat_")) {
        operand.kind = OperandKind::address;
    } else if (!lower.empty() && std::isalpha(static_cast<unsigned char>(lower.front())) != 0) {
        operand.kind = OperandKind::register_value;
    }
    return operand;
}

/// Records whether each template CBRANCH is an external branch or an internal jump to the current instruction's
/// beginning/end. Ghidra derives instruction flow from these template destination kinds, not from the resolved
/// p-code target address.
[[nodiscard]] bool collect_template_conditional_branches(
    sleigh_runtime::ghidra::ConstructState* state, std::vector<std::uint8_t>& branch_roles, std::size_t depth = 0U) {
    using namespace sleigh_runtime::ghidra;
    if (state == nullptr || state->ct == nullptr || depth > 32U) {
        return false;
    }
    ConstructTpl* const construct = state->ct->getTempl();
    if (construct == nullptr) {
        return true;
    }
    for (OpTpl* const operation : construct->getOpvec()) {
        if (operation->getOpcode() == BUILD) {
            if (operation->numInput() == 0) {
                return false;
            }
            const ConstTpl& operand_index = operation->getIn(0)->getOffset();
            if (operand_index.getType() != ConstTpl::real ||
                operand_index.getReal() >= static_cast<uintb>(state->ct->getNumOperands())) {
                return false;
            }
            ConstructState* const child = state->resolve[operand_index.getReal()];
            if (child != nullptr && child->ct != nullptr &&
                !collect_template_conditional_branches(child, branch_roles, depth + 1U)) {
                return false;
            }
            continue;
        }
        if (operation->getOpcode() == CROSSBUILD || operation->getOpcode() == DELAY_SLOT) {
            // These directives emit control p-code from another parse tree. Leave their flow to the p-code fallback
            // until that secondary tree can be included in the same template walk.
            return false;
        }
        if (operation->getOpcode() != CPUI_CBRANCH) {
            continue;
        }
        if (operation->numInput() == 0) {
            return false;
        }
        const ConstTpl::const_type destination_type = operation->getIn(0)->getOffset().getType();
        if (destination_type == ConstTpl::j_next) {
            branch_roles.push_back(1U); // ConstructorInfo.BRANCH_TO_END: internal condition, not an external flow.
        } else if (destination_type == ConstTpl::j_start) {
            branch_roles.push_back(2U); // Internal branch to the start of the current instruction.
        } else {
            branch_roles.push_back(0U);
        }
    }
    return true;
}

/// Maps emitted p-code operations to instruction flow, honoring Ghidra's constructor-template classification for
/// internal conditional branches such as the skip used to implement x86 CMOV and CMPXCHG semantics.
[[nodiscard]] FlowInfo find_flow(std::span<const PcodeOp> operations, std::uint64_t instruction_address,
                                 std::span<const std::uint8_t> conditional_branch_roles = {},
                                 std::span<const std::size_t> original_pcode_indices = {}) {
    std::optional<Varnode> conditional_target;
    bool has_conditional_branch = false;
    bool has_branch_to_end = false;
    std::size_t conditional_branch_index = 0U;
    for (std::size_t index = 0; index < operations.size(); ++index) {
        const PcodeOp& operation = operations[index];
        FlowKind kind = FlowKind::none;
        switch (operation.opcode) {
            case PcodeOpcode::branch:
                if (has_branch_to_end && !operation.inputs.empty() && operation.inputs.front().space == "ram" &&
                    operation.inputs.front().offset == instruction_address) {
                    // x86 REP string semantics emit a CBRANCH to J_NEXT followed by a p-code-injected BRANCH to
                    // J_START. Ghidra's SleighInstructionPrototype treats that pair as internal template control
                    // flow whose net FlowType is FALL_THROUGH; the injected back edge must not become a Listing ref.
                    break;
                }
                kind = has_conditional_branch ? FlowKind::conditional_branch : FlowKind::branch;
                break;
            case PcodeOpcode::cbranch:
                if (conditional_branch_index < conditional_branch_roles.size()) {
                    const std::uint8_t role = conditional_branch_roles[conditional_branch_index++];
                    if (role == 1U) {
                        has_branch_to_end = true;
                        break;
                    }
                    if (role == 2U) {
                        break;
                    }
                } else {
                    ++conditional_branch_index;
                }
                has_conditional_branch = true;
                if (!operation.inputs.empty()) {
                    conditional_target = operation.inputs.front();
                }
                break;
            case PcodeOpcode::branch_ind:
                kind = FlowKind::indirect_branch;
                break;
            case PcodeOpcode::call:
                kind = has_conditional_branch ? FlowKind::conditional_call : FlowKind::call;
                break;
            case PcodeOpcode::call_ind:
                kind = has_conditional_branch ? FlowKind::conditional_call : FlowKind::indirect_call;
                break;
            case PcodeOpcode::return_op:
                kind = FlowKind::return_op;
                break;
            default:
                break;
        }
        if (kind != FlowKind::none) {
            if (kind == FlowKind::branch && (has_conditional_branch || has_branch_to_end)) {
                kind = FlowKind::conditional_branch;
            }
            if ((kind == FlowKind::call || kind == FlowKind::indirect_call) &&
                (has_conditional_branch || has_branch_to_end)) {
                kind = FlowKind::conditional_call;
            }
            FlowInfo flow{kind, std::nullopt, true, false};
            if (!operation.inputs.empty()) {
                flow.target = operation.inputs.front();
            }
            if ((kind == FlowKind::conditional_call || kind == FlowKind::call) && conditional_target) {
                // A conditional call's first p-code input is the call
                // destination; the cbranch condition is not a reference
                // destination. This mirrors Sleigh's FlowType mapping rather
                // than manufacturing a second control-flow edge.
                flow.target = operation.inputs.empty() ? conditional_target : operation.inputs.front();
            } else if (kind == FlowKind::conditional_branch && conditional_target) {
                flow.target = conditional_target;
            }
            flow.has_fallthrough = kind == FlowKind::conditional_branch || kind == FlowKind::conditional_call ||
                                   kind == FlowKind::call || kind == FlowKind::indirect_call;
            flow.terminal = kind == FlowKind::branch || kind == FlowKind::indirect_branch ||
                            (kind == FlowKind::return_op && !has_branch_to_end);
            if (kind == FlowKind::return_op && has_branch_to_end) {
                flow.has_fallthrough = true;
            }
            const bool followed_immediately_by_return =
                index + 1U < operations.size() && operations[index + 1U].opcode == PcodeOpcode::return_op &&
                (original_pcode_indices.empty() ||
                 (original_pcode_indices.size() == operations.size() &&
                  original_pcode_indices[index + 1U] == original_pcode_indices[index] + 1U));
            if (kind == FlowKind::indirect_call && followed_immediately_by_return) {
                // x86 INT3 emits CALLIND followed by RETURN: Ghidra classifies that combination as a computed-call
                // terminator, so preserve its call kind while preventing the disassembler from following dead bytes.
                flow.has_fallthrough = false;
                flow.terminal = true;
            }
            return flow;
        }
    }
    if (!conditional_branch_roles.empty() && conditional_branch_index != conditional_branch_roles.size()) {
        return find_flow(operations, instruction_address, {}, original_pcode_indices);
    }
    if (has_conditional_branch) {
        // A cbranch without a following call or branch is itself the first
        // control-flow effect. Delaying this return lets conditional-call
        // sequences retain their call destination while preserving branches.
        return {FlowKind::conditional_branch, conditional_target, true, false};
    }
    return {};
}

/// Applies the original SleighDebugLogger operand-mask recursion to one pattern expression.
// Ghidra reference:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighDebugLogger.java
void combine_pattern_mask(sleigh_runtime::ghidra::ParserWalker& walker, sleigh_runtime::ghidra::ConstructState* state,
                          sleigh_runtime::ghidra::PatternExpression* expression, int offset,
                          std::vector<std::uint8_t>& mask);

/// Combines the visible print-piece masks belonging to one resolved constructor state.
// Ghidra reference:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighDebugLogger.java
void combine_symbol_mask(sleigh_runtime::ghidra::ParserWalker& walker, sleigh_runtime::ghidra::ConstructState* state,
                         std::vector<std::uint8_t>& mask);

/// Recursively combines one operand's constructor and token-field value bits.
// Ghidra reference:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighDebugLogger.java
void combine_operand_mask(sleigh_runtime::ghidra::ParserWalker& walker, sleigh_runtime::ghidra::ConstructState* state,
                          sleigh_runtime::ghidra::OperandSymbol* symbol, std::vector<std::uint8_t>& mask) {
    sleigh_runtime::ghidra::PatternExpression* expression = nullptr;
    if (state == nullptr || state->ct == nullptr || symbol == nullptr)
        return;
    const int handle = symbol->getIndex();
    if (handle < 0 || handle >= state->ct->getNumOperands())
        return;
    if (auto* triple = symbol->getDefiningSymbol()) {
        if (triple->getType() == sleigh_runtime::ghidra::SleighSymbol::subtable_symbol) {
            auto* substate = state->resolve[handle];
            if (substate == nullptr)
                return;
            combine_symbol_mask(walker, substate, mask);
        } else {
            expression = triple->getPatternExpression();
        }
    } else {
        expression = symbol->getDefiningExpression();
    }
    if (symbol->getOffsetBase() < 0) {
        combine_pattern_mask(walker, state, expression,
                             static_cast<int>(state->offset) + static_cast<int>(symbol->getRelativeOffset()), mask);
    } else {
        auto* substate = state->resolve[handle];
        if (substate == nullptr)
            return;
        combine_pattern_mask(walker, substate, expression, static_cast<int>(substate->offset), mask);
    }
}

/// Recursively combines unary, binary, operand, and token-field pattern expressions.
// Ghidra reference:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighDebugLogger.java
void combine_pattern_mask(sleigh_runtime::ghidra::ParserWalker& walker, sleigh_runtime::ghidra::ConstructState* state,
                          sleigh_runtime::ghidra::PatternExpression* expression, int offset,
                          std::vector<std::uint8_t>& mask) {
    if (expression == nullptr)
        return;
    if (const auto* unary = dynamic_cast<const sleigh_runtime::ghidra::UnaryExpression*>(expression)) {
        combine_pattern_mask(walker, state, unary->getUnary(), offset, mask);
        return;
    }
    if (const auto* binary = dynamic_cast<const sleigh_runtime::ghidra::BinaryExpression*>(expression)) {
        combine_pattern_mask(walker, state, binary->getLeft(), offset, mask);
        combine_pattern_mask(walker, state, binary->getRight(), offset, mask);
        return;
    }
    if (const auto* operand = dynamic_cast<const sleigh_runtime::ghidra::OperandValue*>(expression)) {
        auto* constructor = operand->getConstructor();
        if (constructor == nullptr || operand->getIndex() < 0 || operand->getIndex() >= constructor->getNumOperands())
            return;
        combine_operand_mask(walker, state, constructor->getOperand(operand->getIndex()), mask);
        return;
    }
    const auto* field = dynamic_cast<const sleigh_runtime::ghidra::TokenField*>(expression);
    if (field == nullptr)
        return;
    const int start = field->getByteStart();
    const int end = field->getByteEnd();
    const int start_bit = field->getBitStart() % 8;
    const int end_bit = field->getBitEnd() % 8;
    for (int index = start; index <= end; ++index) {
        int first_bit = 0;
        int last_bit = 7;
        if (index == end) {
            if (field->isBigEndian())
                first_bit = start_bit;
            else
                last_bit = end_bit;
        }
        if (index == start) {
            if (field->isBigEndian())
                last_bit = end_bit;
            else
                first_bit = start_bit;
        }
        const auto width = 7 - last_bit + first_bit;
        const auto byte_mask = static_cast<std::uint8_t>((0xffU >> width) << first_bit);
        if (index + offset >= 0 && static_cast<std::size_t>(index + offset) < mask.size()) {
            mask[static_cast<std::size_t>(index + offset)] |= byte_mask;
        }
    }
}

/// Combines only the operand print pieces, matching getOpRepresentationList().
// Ghidra reference:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighInstructionPrototype.java
void combine_symbol_mask(sleigh_runtime::ghidra::ParserWalker& walker, sleigh_runtime::ghidra::ConstructState* state,
                         std::vector<std::uint8_t>& mask) {
    if (state == nullptr || state->ct == nullptr)
        return;
    for (const auto& piece : state->ct->getPrintPieces()) {
        if (piece.size() > 1 && piece[0] == '\n') {
            const auto index = static_cast<int>(piece[1] - 'A');
            if (index >= 0 && index < state->ct->getNumOperands())
                combine_operand_mask(walker, state, state->ct->getOperand(index), mask);
        }
    }
}

/// Collects the exact fixed handles printed by one operand representation.
// Ghidra reference:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighInstructionPrototype.java
void collect_operand_handles(sleigh_runtime::ghidra::ParserWalker& walker,
                             sleigh_runtime::ghidra::OperandSymbol* symbol,
                             std::vector<sleigh_runtime::ghidra::FixedHandle>& handles);

/// Collects all visible operand handles from one matched subconstructor.
// Ghidra reference:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighInstructionPrototype.java
void collect_constructor_handles(sleigh_runtime::ghidra::ParserWalker& walker,
                                 std::vector<sleigh_runtime::ghidra::FixedHandle>& handles) {
    if (walker.getConstructor() == nullptr)
        return;
    for (const auto& piece : walker.getConstructor()->getPrintPieces()) {
        if (piece.size() > 1 && piece[0] == '\n') {
            const auto index = static_cast<int>(piece[1] - 'A');
            if (index >= 0 && index < walker.getConstructor()->getNumOperands())
                collect_operand_handles(walker, walker.getConstructor()->getOperand(index), handles);
        }
    }
}

/// Collects one operand's nested print representation and resolved fixed handles.
// Ghidra reference:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighInstructionPrototype.java
void collect_operand_handles(sleigh_runtime::ghidra::ParserWalker& walker,
                             sleigh_runtime::ghidra::OperandSymbol* symbol,
                             std::vector<sleigh_runtime::ghidra::FixedHandle>& handles) {
    if (symbol == nullptr || walker.getConstructor() == nullptr || symbol->getIndex() < 0 ||
        symbol->getIndex() >= walker.getConstructor()->getNumOperands())
        return;
    walker.pushOperand(symbol->getIndex());
    if (!walker.isState())
        return;
    if (auto* triple = symbol->getDefiningSymbol();
        triple && triple->getType() == sleigh_runtime::ghidra::SleighSymbol::subtable_symbol) {
        collect_constructor_handles(walker, handles);
    } else {
        handles.push_back(walker.getParentHandle());
    }
    walker.popOperand();
}

/// Collects printed operand handles directly from resolved ConstructState children.
// Ghidra reference:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/symbol/OperandSymbol.java
void collect_state_handles(sleigh_runtime::ghidra::ConstructState* state, sleigh_runtime::ghidra::OperandSymbol* symbol,
                           std::vector<sleigh_runtime::ghidra::FixedHandle>& handles) {
    if (state == nullptr || state->ct == nullptr || symbol == nullptr)
        return;
    const auto index = symbol->getIndex();
    if (index < 0 || index >= state->ct->getNumOperands())
        return;
    auto* child = state->resolve[index];
    if (child == nullptr || child->ct == nullptr)
        return;
    if (auto* triple = symbol->getDefiningSymbol();
        triple && triple->getType() == sleigh_runtime::ghidra::SleighSymbol::subtable_symbol) {
        for (const auto& piece : child->ct->getPrintPieces()) {
            if (piece.size() > 1 && piece[0] == '\n') {
                const auto nested_index = static_cast<int>(piece[1] - 'A');
                if (nested_index >= 0 && nested_index < child->ct->getNumOperands())
                    collect_state_handles(child, child->ct->getOperand(nested_index), handles);
            }
        }
    } else {
        auto handle = child->hand;
        if (handle.offset_size == 0)
            handle.offset_size = child->length;
        handles.push_back(handle);
    }
}

/// Carries one flattened OperandSymbol representation and its exact value mask.
struct FlattenedOperand {
    std::vector<std::uint8_t> mask;
    std::vector<sleigh_runtime::ghidra::FixedHandle> handles;
};

/// Flattens nested Sleigh print operands exactly as OperandSymbol.printList().
// Ghidra reference:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/symbol/OperandSymbol.java
void collect_flattened_operands(sleigh_runtime::ghidra::ParserWalker& walker,
                                sleigh_runtime::ghidra::ConstructState* state,
                                sleigh_runtime::ghidra::OperandSymbol* symbol, std::size_t length,
                                std::vector<FlattenedOperand>& result) {
    walker.pushOperand(symbol->getIndex());
    if (auto* triple = symbol->getDefiningSymbol();
        triple && triple->getType() == sleigh_runtime::ghidra::SleighSymbol::subtable_symbol) {
        auto* substate = state->resolve[symbol->getIndex()];
        for (const auto& piece : substate->ct->getPrintPieces()) {
            if (piece.size() > 1 && piece[0] == '\n') {
                collect_flattened_operands(walker, substate, substate->ct->getOperand(piece[1] - 'A'), length, result);
            }
        }
    } else {
        FlattenedOperand flattened;
        flattened.mask.assign(length, 0);
        combine_operand_mask(walker, state, symbol, flattened.mask);
        flattened.handles.push_back(walker.getParentHandle());
        result.push_back(std::move(flattened));
    }
    walker.popOperand();
}

/// Converts one fixed handle into the Scalar, Register, or Address object consumed by FunctionID.
// Ghidra reference:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighInstructionPrototype.java
void append_hash_handle(const sleigh_runtime::ghidra::Sleigh& translator,
                        const sleigh_runtime::ghidra::Address& current,
                        const sleigh_runtime::ghidra::FixedHandle& handle, bool whole_scalar, bool address_scalar,
                        std::vector<Operand::HashObject>& objects) {
    if (handle.space == nullptr)
        return;
    const auto type = handle.space->getType();
    if (type == sleigh_runtime::ghidra::IPTR_CONSTANT) {
        auto value = static_cast<std::int64_t>(handle.offset_offset);
        const auto effective_size =
            handle.size != 0
                ? handle.size
                : (handle.offset_size != 0 ? handle.offset_size : translator.getDefaultCodeSpace()->getAddrSize());
        const auto width = static_cast<unsigned>(effective_size) * 8U;
        if (width != 0 && width < 64U &&
            (handle.offset_offset & (static_cast<sleigh_runtime::ghidra::uintb>(1) << (width - 1U))) != 0) {
            value |= static_cast<std::int64_t>(~((static_cast<sleigh_runtime::ghidra::uintb>(1) << width) - 1U));
        }
        objects.push_back({Operand::HashObject::Kind::scalar, value, whole_scalar, address_scalar, false});
        return;
    }
    if (!translator.getRegisterName(handle.space, handle.offset_offset, handle.size).empty()) {
        objects.push_back({Operand::HashObject::Kind::register_value, static_cast<std::int64_t>(handle.offset_offset),
                           true, false, false});
        return;
    }
    if (handle.offset_space == nullptr) {
        objects.push_back(
            {Operand::HashObject::Kind::address, static_cast<std::int64_t>(handle.offset_offset), false, true, false});
    } else if (!translator.getRegisterName(handle.offset_space, handle.offset_offset, handle.offset_size).empty()) {
        objects.push_back({Operand::HashObject::Kind::register_value, static_cast<std::int64_t>(handle.offset_offset),
                           true, false, false});
    }
    (void)current;
}

/// Appends a hash object while excluding non-address Sleigh spaces for generic architectures.
void append_generic_hash_handle(const sleigh_runtime::ghidra::Sleigh& translator,
                                const sleigh_runtime::ghidra::FixedHandle& handle, bool whole_scalar,
                                bool address_scalar, std::vector<Operand::HashObject>& objects) {
    if (handle.space == nullptr)
        return;
    const auto type = handle.space->getType();
    if (type == sleigh_runtime::ghidra::IPTR_CONSTANT) {
        auto value = static_cast<std::int64_t>(handle.offset_offset);
        const auto effective_size =
            handle.size != 0
                ? handle.size
                : (handle.offset_size != 0 ? handle.offset_size : translator.getDefaultCodeSpace()->getAddrSize());
        const auto width = static_cast<unsigned>(effective_size) * 8U;
        if (width != 0 && width < 64U &&
            (handle.offset_offset & (static_cast<sleigh_runtime::ghidra::uintb>(1) << (width - 1U))) != 0)
            value |= static_cast<std::int64_t>(~((static_cast<sleigh_runtime::ghidra::uintb>(1) << width) - 1U));
        objects.push_back({Operand::HashObject::Kind::scalar, value, whole_scalar, address_scalar, false});
        return;
    }
    if (type != sleigh_runtime::ghidra::IPTR_PROCESSOR)
        return;
    if (!translator.getRegisterName(handle.space, handle.offset_offset, handle.size).empty()) {
        objects.push_back({Operand::HashObject::Kind::register_value, static_cast<std::int64_t>(handle.offset_offset),
                           true, false, false});
    } else if (handle.offset_space == nullptr) {
        objects.push_back(
            {Operand::HashObject::Kind::address, static_cast<std::int64_t>(handle.offset_offset), false, true, false});
    } else if (handle.offset_space->getType() == sleigh_runtime::ghidra::IPTR_PROCESSOR &&
               !translator.getRegisterName(handle.offset_space, handle.offset_offset, handle.offset_size).empty()) {
        objects.push_back({Operand::HashObject::Kind::register_value, static_cast<std::int64_t>(handle.offset_offset),
                           true, false, false});
    }
}

/// Returns whether a Sleigh translator exposes the canonical x86 register names.
bool is_x86_translator(const sleigh_runtime::ghidra::Sleigh& translator) {
    try {
        (void)translator.getRegister("RAX");
        return true;
    } catch (...) {
        try {
            (void)translator.getRegister("EAX");
            return true;
        } catch (...) {
            return false;
        }
    }
}

/// Builds the exact FunctionID instruction and operand masks from the matched Sleigh constructor tree.
// Ghidra references:
// Ghidra/Features/FunctionID/src/main/java/ghidra/feature/fid/hash/MessageDigestFidHasher.java and
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/SleighInstructionPrototype.java
void materialize_hash_metadata(const sleigh_runtime::ghidra::Sleigh& translator,
                               sleigh_runtime::ghidra::ParserContext* parser, std::vector<Operand>& operands,
                               std::vector<std::uint8_t>& instruction_mask,
                               bool materialize_operand_details = true) {
    if (parser == nullptr)
        return;
    auto* root = parser->getBaseState();
    if (root == nullptr || root->ct == nullptr)
        return;
    const auto length = static_cast<std::size_t>(parser->getLength());
    // The Sleigh pattern path supplies context-variable bits; all remaining
    // instruction bytes are fixed constructor bits before operand masks clear
    // relocatable/register/immediate fields, matching PatternGroup.getMask().
    instruction_mask.assign(length, 0xffU);
    std::vector<sleigh_runtime::ghidra::uint1> fixed_mask;
    std::vector<sleigh_runtime::ghidra::uint1> fixed_value;
    if (translator.getInstructionMask(parser->getAddr(), fixed_mask, fixed_value)) {
        const auto count = std::min(length, fixed_mask.size());
        for (std::size_t index = 0; index < count; ++index) {
            if (fixed_mask[index] != 0)
                instruction_mask[index] = fixed_mask[index];
        }
    }
    sleigh_runtime::ghidra::ParserWalker walker(parser);
    walker.baseState();
    auto* mnemonic_state = root;
    while (mnemonic_state->ct->getFlowthruIndex() >= 0) {
        const auto flow_index = mnemonic_state->ct->getFlowthruIndex();
        if (flow_index >= mnemonic_state->ct->getNumOperands())
            return;
        walker.pushOperand(flow_index);
        mnemonic_state = mnemonic_state->resolve[flow_index];
        if (mnemonic_state == nullptr || mnemonic_state->ct == nullptr)
            return;
    }
    const auto textual_operands = operands;
    const bool x86 = is_x86_translator(translator);
    operands.clear();
    std::vector<int> visible_indices;
    for (const auto& piece : mnemonic_state->ct->getPrintPieces()) {
        if (piece.size() > 1 && piece[0] == '\n') {
            const auto index = static_cast<int>(piece[1] - 'A');
            if (index >= 0 && index < mnemonic_state->ct->getNumOperands())
                visible_indices.push_back(index);
        }
    }
    for (const int constructor_index : visible_indices) {
        auto* symbol = mnemonic_state->ct->getOperand(constructor_index);
        std::vector<sleigh_runtime::ghidra::FixedHandle> handles;
        collect_state_handles(mnemonic_state, symbol, handles);
        if (handles.empty() && x86)
            collect_operand_handles(walker, symbol, handles);
        if (handles.empty()) {
            continue;
        }
        Operand operand;
        const auto visible_index = operands.size();
        if (visible_index < textual_operands.size())
            operand = textual_operands[visible_index];
        operand.value_mask.assign(length, 0);
        combine_operand_mask(walker, mnemonic_state, symbol, operand.value_mask);
        if (std::all_of(operand.value_mask.begin(), operand.value_mask.end(),
                        [](const auto value) { return value == 0; })) {
            if (auto* triple = symbol->getDefiningSymbol();
                triple && triple->getType() == sleigh_runtime::ghidra::SleighSymbol::subtable_symbol) {
                if (auto* child = mnemonic_state->resolve[symbol->getIndex()];
                    child != nullptr && child->ct != nullptr && child->ct->getParent() != nullptr) {
                    std::vector<sleigh_runtime::ghidra::uint1> fallback_mask;
                    std::vector<sleigh_runtime::ghidra::uint1> fallback_value;
                    child->ct->getParent()->getConstructorMask(child->ct, fallback_mask, fallback_value, child->offset);
                    if (fallback_mask.size() == operand.value_mask.size()) {
                        operand.value_mask = std::move(fallback_mask);
                    }
                }
            }
        }
        for (std::size_t index = 0; index < length; ++index) {
            instruction_mask[index] &= static_cast<std::uint8_t>(~operand.value_mask[index]);
        }
        if (!materialize_operand_details)
            continue;
        const auto* parent_state = mnemonic_state->resolve[symbol->getIndex()];
        if (parent_state == nullptr)
            continue;
        const auto parent_handle = parent_state->hand;
        const bool whole_scalar =
            parent_handle.space != nullptr && parent_handle.space->getType() == sleigh_runtime::ghidra::IPTR_CONSTANT;
        // A dynamic operand may contain a small Scalar object (for example LEA [R8 + 1]), but Ghidra's
        // Instruction.getOperandType reports DYNAMIC for that operand. It does not mark the scalar as an address.
        // Listing references can add ADDRESS to a whole scalar later; the Function ID analyzer applies that overlay
        // from its operand-indexed reference model. Do not infer ADDRESS|SCALAR from the resolved FixedHandle shape.
        constexpr bool address_scalar = false;
        for (const auto& handle : handles) {
            if (x86)
                append_hash_handle(translator, parser->getAddr(), handle, whole_scalar, address_scalar,
                                   operand.objects);
            else
                append_generic_hash_handle(translator, handle, whole_scalar, address_scalar, operand.objects);
        }
        operands.push_back(std::move(operand));
    }
}

/// Converts legacy Ghidra decoder errors into the public error value.
[[nodiscard]] DecodeError make_decode_error(const sleigh_runtime::ghidra::LowlevelError& error) {
    return DecodeError{error.explain};
}

/// Maps the stable numeric p-code encoding to its canonical diagnostic name.
constexpr std::array<std::string_view, 75> opcode_names{"",
                                                        "COPY",
                                                        "LOAD",
                                                        "STORE",
                                                        "BRANCH",
                                                        "CBRANCH",
                                                        "BRANCHIND",
                                                        "CALL",
                                                        "CALLIND",
                                                        "CALLOTHER",
                                                        "RETURN",
                                                        "INT_EQUAL",
                                                        "INT_NOTEQUAL",
                                                        "INT_SLESS",
                                                        "INT_SLESSEQUAL",
                                                        "INT_LESS",
                                                        "INT_LESSEQUAL",
                                                        "INT_ZEXT",
                                                        "INT_SEXT",
                                                        "INT_ADD",
                                                        "INT_SUB",
                                                        "INT_CARRY",
                                                        "INT_SCARRY",
                                                        "INT_SBORROW",
                                                        "INT_2COMP",
                                                        "INT_NEGATE",
                                                        "INT_XOR",
                                                        "INT_AND",
                                                        "INT_OR",
                                                        "INT_LEFT",
                                                        "INT_RIGHT",
                                                        "INT_SRIGHT",
                                                        "INT_MULT",
                                                        "INT_DIV",
                                                        "INT_SDIV",
                                                        "INT_REM",
                                                        "INT_SREM",
                                                        "BOOL_NEGATE",
                                                        "BOOL_XOR",
                                                        "BOOL_AND",
                                                        "BOOL_OR",
                                                        "FLOAT_EQUAL",
                                                        "FLOAT_NOTEQUAL",
                                                        "FLOAT_LESS",
                                                        "FLOAT_LESSEQUAL",
                                                        "",
                                                        "FLOAT_NAN",
                                                        "FLOAT_ADD",
                                                        "FLOAT_DIV",
                                                        "FLOAT_MULT",
                                                        "FLOAT_SUB",
                                                        "FLOAT_NEG",
                                                        "FLOAT_ABS",
                                                        "FLOAT_SQRT",
                                                        "INT2FLOAT",
                                                        "FLOAT2FLOAT",
                                                        "FLOAT_TRUNC",
                                                        "FLOAT_CEIL",
                                                        "FLOAT_FLOOR",
                                                        "FLOAT_ROUND",
                                                        "MULTIEQUAL",
                                                        "INDIRECT",
                                                        "PIECE",
                                                        "SUBPIECE",
                                                        "CAST",
                                                        "PTRADD",
                                                        "PTRSUB",
                                                        "SEGMENTOP",
                                                        "CPOOLREF",
                                                        "NEW",
                                                        "INSERT",
                                                        "EXTRACT",
                                                        "POPCOUNT",
                                                        "LZCOUNT",
                                                        "SPULL"};

/// Owns one immutable parsed SLA runtime and serializes its mutable decode state.
class SharedSleighRuntime final {
public:
    /// Loads the SLA tables and retains the content identity selected for this immutable runtime.
    /// @param path Compiled specification path whose bytes are being loaded.
    /// @param specification_fingerprint Exact versioned SHA-256 identity used to select this runtime cache entry.
    explicit SharedSleighRuntime(const std::filesystem::path& path, std::string specification_fingerprint)
        : bootstrap_image_(), bootstrap_context_(std::make_unique<sleigh_runtime::ghidra::ContextInternal>()),
          translator_(std::make_unique<sleigh_runtime::ghidra::Sleigh>(&bootstrap_image_, bootstrap_context_.get())),
          specification_fingerprint_(std::move(specification_fingerprint)) {
        translator_->initialize(path.string());
        // The file can be replaced after its cache key was calculated; refuse to label newly loaded tables with the
        // earlier digest if the path no longer contains the selected bytes.
        if (specification_content_fingerprint(path) != specification_fingerprint_)
            throw std::runtime_error("SLA specification changed while its runtime was being loaded");
    }

    /// Releases the shared parsed runtime and its bootstrap objects.
    ~SharedSleighRuntime() = default;

    /// Prevents copying the shared owner of mutable legacy translator state.
    SharedSleighRuntime(const SharedSleighRuntime&) = delete;

    /// Prevents copying the shared owner of mutable legacy translator state.
    SharedSleighRuntime& operator=(const SharedSleighRuntime&) = delete;

    std::mutex mutex;               ///< Serializes rebinding and decoding through the shared legacy translator.
    ByteLoadImage bootstrap_image_; ///< Keeps the initial translator image alive until process teardown.
    std::unique_ptr<sleigh_runtime::ghidra::ContextInternal>
        bootstrap_context_; ///< Keeps initial registered context storage alive.
    std::unique_ptr<sleigh_runtime::ghidra::Sleigh>
        translator_; ///< Owns immutable SLA tables and mutable parser state.
    std::string specification_fingerprint_; ///< Exact content identity used for cache selection and decoder reporting.
};

/// Reads and hashes one bounded compiled SLA file using its exact binary bytes.
/// @param path Compiled specification path selected for runtime loading.
/// @return Versioned SHA-256 identity independent of path, size, and file timestamp.
std::string specification_content_fingerprint(const std::filesystem::path& path) {
    constexpr std::uintmax_t maximum_specification_bytes{256U * 1024U * 1024U};
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    if (error)
        throw std::runtime_error("Unable to inspect SLA file: " + path.string());
    if (size > maximum_specification_bytes)
        throw std::runtime_error("SLA file exceeds the 256 MiB runtime identity limit");
    std::ifstream input(path, std::ios::binary);
    if (!input)
        throw std::runtime_error("Unable to open SLA file for content identity: " + path.string());
    std::string bytes{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    if (input.bad() || bytes.size() != size)
        throw std::runtime_error("SLA file changed while its content identity was being computed");
    try {
        return "sleigh-spec-sha256-v1-" + recode::core::sha256_digest_hex(bytes);
    } catch (const std::exception& exception) {
        throw std::runtime_error(std::string{"Unable to calculate SLA content identity: "} + exception.what());
    }
}

/// Forms a runtime cache key from the normalized resource path and exact content identity.
/// @param path Compiled specification path whose loaded translator may be shared.
/// @param specification_fingerprint Output receiving the exact content identity embedded in the cache key.
/// @return Stable cache key; same-size rewrites with restored timestamps do not alias an old translator.
std::string specification_cache_key(const std::filesystem::path& path, std::string& specification_fingerprint) {
    std::error_code error;
    std::filesystem::path normalized = std::filesystem::weakly_canonical(path, error);
    if (error)
        normalized = std::filesystem::absolute(path, error);
    if (error)
        throw std::runtime_error("Unable to normalize SLA path: " + path.string());

    specification_fingerprint = specification_content_fingerprint(normalized);
    return normalized.generic_string() + '|' + specification_fingerprint;
}

/// Returns the process-wide immutable SLA runtime for one unchanged specification file.
std::shared_ptr<SharedSleighRuntime> shared_sleigh_runtime(const std::filesystem::path& path) {
    static std::mutex cache_mutex;
    static std::unordered_map<std::string, std::shared_ptr<SharedSleighRuntime>> cache;
    std::string specification_fingerprint;
    const std::string key = specification_cache_key(path, specification_fingerprint);
    std::scoped_lock lock(cache_mutex);
    if (const auto found = cache.find(key); found != cache.end())
        return found->second;
    auto runtime = std::make_shared<SharedSleighRuntime>(path, std::move(specification_fingerprint));
    cache.emplace(key, runtime);
    return runtime;
}

} // namespace

/// Returns the module-owned directory containing checked-in compiled SLA specifications.
std::filesystem::path default_specification_directory() {
    return std::filesystem::path(SLEIGH_RUNTIME_SPECIFICATION_DIR);
}

/// Resolves bare SLA filenames against the module specification directory.
std::filesystem::path resolve_sla_path(std::filesystem::path sla_path) {
    if (sla_path.empty() || !sla_path.parent_path().empty()) {
        return sla_path;
    }
    return default_specification_directory() / std::move(sla_path);
}

/// Holds decoder-local input/context state and a reference to the shared legacy runtime.
class Decoder::Implementation {
public:
    /// Constructs an implementation and either reuses or isolates the compiled translator runtime.
    /// @param path Compiled specification path resolved from the public decoder argument.
    /// @param runtime_sharing Policy controlling whether another decoder may use the same mutable translator.
    explicit Implementation(std::filesystem::path path, DecoderRuntimeSharing runtime_sharing)
        : sla_path_(resolve_sla_path(std::move(path))), image_(),
          context_(std::make_unique<sleigh_runtime::ghidra::ContextInternal>()), runtime_() {
        if (!std::filesystem::is_regular_file(sla_path_)) {
            throw std::runtime_error("SLA file does not exist: " + sla_path_.string());
        }
        try {
            if (runtime_sharing == DecoderRuntimeSharing::shared) {
                runtime_ = shared_sleigh_runtime(sla_path_);
            } else {
                // Migration workers need independent mutable translators; the shared cache would serialize them.
                runtime_ = std::make_shared<SharedSleighRuntime>(
                    sla_path_, specification_content_fingerprint(sla_path_));
            }
            std::scoped_lock lock(runtime_->mutex);
            runtime_->translator_->attach(&image_, context_.get());
        } catch (const sleigh_runtime::ghidra::LowlevelError& error) {
            throw std::runtime_error(error.explain);
        } catch (const sleigh_runtime::ghidra::DecoderError& error) {
            throw std::runtime_error(error.explain);
        }
    }

    /// Decodes one bounded byte window using the compiled runtime.
    std::expected<Instruction, DecodeError> decode(std::uint64_t address, std::span<const std::uint8_t> bytes,
                                                   const ProcessorContext& processor_context) {
        if (bytes.empty()) {
            return std::unexpected(DecodeError{"Cannot decode an empty byte sequence"});
        }
        if (bytes.size() > 16) {
            return std::unexpected(DecodeError{"Sleigh instruction input cannot exceed 16 bytes"});
        }

        try {
            std::scoped_lock runtime_lock(runtime_->mutex);
            sleigh_runtime::ghidra::Sleigh& translator = *runtime_->translator_;
            image_.set_bytes(address, bytes);
            context_->reset();
            translator.reset(&image_, context_.get());
            for (const auto& [name, value] : processor_context.values) {
                context_->setVariableDefault(name, value);
            }

            const sleigh_runtime::ghidra::Address instruction_address(translator.getDefaultCodeSpace(), address);
            AssemblyCapture assembly;
            const int length = translator.printAssembly(assembly, instruction_address);
            if (length <= 0 || static_cast<std::size_t>(length) > bytes.size()) {
                return std::unexpected(DecodeError{"Instruction bytes end before the decoded instruction"});
            }

            PcodeCapture pcode;
            translator.oneInstruction(pcode, instruction_address);

            Instruction result;
            result.address = address;
            result.length = static_cast<std::size_t>(length);
            result.bytes.assign(bytes.begin(), bytes.begin() + static_cast<std::ptrdiff_t>(length));
            result.is_x86 = is_x86_translator(translator);
            result.mnemonic = assembly.mnemonic();
            result.assembly = assembly.body();
            for (std::string operand : split_operands(assembly.body())) {
                result.operands.push_back(classify_operand(std::move(operand)));
            }
            auto* parser = translator.getParserContextForInstruction(instruction_address);
            materialize_hash_metadata(translator, parser, result.operands, result.instruction_mask);
            result.pcode = std::move(pcode).take_operations();
            std::vector<std::uint8_t> conditional_branch_roles;
            if (collect_template_conditional_branches(parser->getBaseState(), conditional_branch_roles) &&
                std::ranges::count_if(result.pcode, [](const PcodeOp& operation) {
                    return operation.opcode == PcodeOpcode::cbranch;
                }) == static_cast<std::ptrdiff_t>(conditional_branch_roles.size())) {
                result.flow = find_flow(result.pcode, address, conditional_branch_roles);
            } else {
                result.flow = find_flow(result.pcode, address);
            }
            return result;
        } catch (const sleigh_runtime::ghidra::LowlevelError& error) {
            return std::unexpected(make_decode_error(error));
        } catch (const sleigh_runtime::ghidra::DecoderError& error) {
            return std::unexpected(DecodeError{error.explain});
        } catch (const std::exception& error) {
            return std::unexpected(DecodeError{error.what()});
        }
    }

    /// Decodes the matched constructor and fixed-bit mask without formatting assembly or emitting p-code.
    std::expected<InstructionShape, DecodeError> decode_shape(std::uint64_t address,
                                                               std::span<const std::uint8_t> bytes,
                                                               const ProcessorContext& processor_context) {
        if (bytes.empty())
            return std::unexpected(DecodeError{"Cannot decode an empty byte sequence"});
        if (bytes.size() > 16)
            return std::unexpected(DecodeError{"Sleigh instruction input cannot exceed 16 bytes"});

        try {
            std::scoped_lock runtime_lock(runtime_->mutex);
            auto& translator = *runtime_->translator_;
            image_.set_bytes(address, bytes);
            context_->reset();
            translator.reset(&image_, context_.get());
            for (const auto& [name, value] : processor_context.values)
                context_->setVariableDefault(name, value);

            const sleigh_runtime::ghidra::Address instruction_address(translator.getDefaultCodeSpace(), address);
            auto* parser = translator.getParserContextForInstruction(instruction_address);
            if (parser == nullptr)
                return std::unexpected(DecodeError{"Sleigh did not produce an instruction parser context"});
            const int length = parser->getLength();
            if (length <= 0 || static_cast<std::size_t>(length) > bytes.size())
                return std::unexpected(DecodeError{"Instruction bytes end before the decoded instruction"});

            std::vector<Operand> unused_operands;
            std::vector<std::uint8_t> instruction_mask;
            materialize_hash_metadata(translator, parser, unused_operands, instruction_mask, false);

            InstructionShape result;
            result.address = address;
            result.length = static_cast<std::size_t>(length);
            result.bytes.assign(bytes.begin(), bytes.begin() + static_cast<std::ptrdiff_t>(length));
            result.instruction_mask = std::move(instruction_mask);
            return result;
        } catch (const sleigh_runtime::ghidra::LowlevelError& error) {
            return std::unexpected(make_decode_error(error));
        } catch (const sleigh_runtime::ghidra::DecoderError& error) {
            return std::unexpected(DecodeError{error.explain});
        } catch (const std::exception& error) {
            return std::unexpected(DecodeError{error.what()});
        }
    }

    /// Decodes only instruction length and flow, avoiding assembly, operand, mask, and full p-code materialization.
    std::expected<InstructionFlow, DecodeError> decode_flow(std::uint64_t address,
                                                            std::span<const std::uint8_t> bytes,
                                                            const ProcessorContext& processor_context) {
        if (bytes.empty())
            return std::unexpected(DecodeError{"Cannot decode an empty byte sequence"});
        if (bytes.size() > 16)
            return std::unexpected(DecodeError{"Sleigh instruction input cannot exceed 16 bytes"});

        try {
            std::scoped_lock runtime_lock(runtime_->mutex);
            auto& translator = *runtime_->translator_;
            image_.set_bytes(address, bytes);
            context_->reset();
            translator.reset(&image_, context_.get());
            for (const auto& [name, value] : processor_context.values)
                context_->setVariableDefault(name, value);

            const sleigh_runtime::ghidra::Address instruction_address(translator.getDefaultCodeSpace(), address);
            FlowPcodeCapture flow_pcode;
            translator.oneInstruction(flow_pcode, instruction_address);

            auto* parser = translator.getParserContextForInstruction(instruction_address);
            if (parser == nullptr)
                return std::unexpected(DecodeError{"Sleigh did not produce an instruction parser context"});
            const int length = parser->getLength();
            if (length <= 0 || static_cast<std::size_t>(length) > bytes.size())
                return std::unexpected(DecodeError{"Instruction bytes end before the decoded instruction"});

            std::vector<std::uint8_t> conditional_branch_roles;
            const bool roles_available =
                collect_template_conditional_branches(parser->getBaseState(), conditional_branch_roles);
            const bool branch_counts_match =
                roles_available &&
                std::ranges::count_if(flow_pcode.operations(), [](const PcodeOp& operation) {
                    return operation.opcode == PcodeOpcode::cbranch;
                }) == static_cast<std::ptrdiff_t>(conditional_branch_roles.size());
            const FlowInfo flow = branch_counts_match
                                      ? find_flow(flow_pcode.operations(), address, conditional_branch_roles,
                                                  flow_pcode.operation_indices())
                                      : find_flow(flow_pcode.operations(), address, {},
                                                  flow_pcode.operation_indices());
            return InstructionFlow{address, static_cast<std::size_t>(length), flow};
        } catch (const sleigh_runtime::ghidra::LowlevelError& error) {
            return std::unexpected(make_decode_error(error));
        } catch (const sleigh_runtime::ghidra::DecoderError& error) {
            return std::unexpected(DecodeError{error.explain});
        } catch (const std::exception& error) {
            return std::unexpected(DecodeError{error.what()});
        }
    }

    /// Resolves a register storage range through the shared compiled Sleigh translator.
    std::string register_name(std::string_view space_name, std::uint64_t offset, std::uint32_t size) {
        if (size == 0 || size > static_cast<std::uint32_t>(std::numeric_limits<sleigh_runtime::ghidra::int4>::max()))
            return {};
        std::scoped_lock runtime_lock(runtime_->mutex);
        auto* space = runtime_->translator_->getSpaceByName(std::string(space_name));
        if (space == nullptr)
            return {};
        return runtime_->translator_->getRegisterName(space, offset, static_cast<sleigh_runtime::ghidra::int4>(size));
    }

    /// Copies the loaded SLA's indexed operation names while holding the shared parser-state lock.
    /// @return User-op names in the selector order consumed by native CALLOTHER registration.
    std::vector<std::string> user_operation_names() const {
        if (!runtime_)
            return {};
        std::scoped_lock runtime_lock(runtime_->mutex);
        std::vector<std::string> result;
        runtime_->translator_->getUserOpNames(result);
        return result;
    }

    /// Resolves a symbolic register through the same translator that materializes instruction storage.
    /// @param name Processor register name as declared by the loaded SLA.
    /// @return Exact register byte storage, or no value when this language lacks the name.
    std::optional<Varnode> register_storage(std::string_view name) {
        if (name.empty())
            return std::nullopt;
        std::scoped_lock runtime_lock(runtime_->mutex);
        try {
            const auto& storage = runtime_->translator_->getRegister(std::string{name});
            if (storage.space == nullptr || storage.size == 0U)
                return std::nullopt;
            return Varnode{storage.space->getName(), storage.offset, storage.size};
        } catch (const sleigh_runtime::ghidra::LowlevelError&) {
            // A missing name means this SLA cannot supply the complete ABI profile; the caller keeps it unknown.
            return std::nullopt;
        }
    }

    /// Returns the exact SLA-byte identity selected for this decoder's shared immutable runtime.
    /// @return Versioned content SHA-256, or an empty value only if the implementation has no runtime.
    [[nodiscard]] std::string specification_fingerprint() const {
        return runtime_ ? runtime_->specification_fingerprint_ : std::string{};
    }

private:
    std::filesystem::path sla_path_;
    ByteLoadImage image_;
    std::unique_ptr<sleigh_runtime::ghidra::ContextInternal> context_;
    std::shared_ptr<SharedSleighRuntime> runtime_;
};

/// Loads a compiled binary SLA specification using the caller-selected runtime-sharing policy.
/// @param sla_path Compiled language specification path or filename resolved by this module.
/// @param runtime_sharing Shared mode minimizes duplicate tables; isolated mode gives this decoder an independent lock.
Decoder::Decoder(std::filesystem::path sla_path, DecoderRuntimeSharing runtime_sharing)
    : implementation_(std::make_unique<Implementation>(std::move(sla_path), runtime_sharing)) {}

/// Releases the owning runtime implementation.
Decoder::~Decoder() = default;

/// Transfers ownership of a decoder implementation.
Decoder::Decoder(Decoder&&) noexcept = default;

/// Transfers ownership of a decoder implementation by assignment.
Decoder& Decoder::operator=(Decoder&&) noexcept = default;

/// Returns the exact compiled SLA identity selected for this decoder's loaded runtime.
/// @return Versioned SHA-256 identity, or an empty value when the decoder was moved from.
std::string Decoder::specification_fingerprint() const {
    return implementation_ ? implementation_->specification_fingerprint() : std::string{};
}

/// Decodes bytes into assembly, operands, flow, and concrete p-code.
std::expected<Instruction, DecodeError> Decoder::decode(std::uint64_t address, std::span<const std::uint8_t> bytes,
                                                        const ProcessorContext& context) {
    if (!implementation_) {
        return std::unexpected(DecodeError{"Cannot decode with a moved-from Decoder"});
    }
    return implementation_->decode(address, bytes, context);
}

/// Decodes instruction identity without constructing the full p-code output.
std::expected<InstructionShape, DecodeError> Decoder::decode_shape(std::uint64_t address,
                                                                   std::span<const std::uint8_t> bytes,
                                                                   const ProcessorContext& context) {
    if (!implementation_)
        return std::unexpected(DecodeError{"Cannot decode with a moved-from Decoder"});
    return implementation_->decode_shape(address, bytes, context);
}

/// Decodes only instruction length and flow without constructing the full decoded instruction value.
std::expected<InstructionFlow, DecodeError> Decoder::decode_flow(std::uint64_t address,
                                                                 std::span<const std::uint8_t> bytes,
                                                                 const ProcessorContext& context) {
    if (!implementation_)
        return std::unexpected(DecodeError{"Cannot decode with a moved-from Decoder"});
    return implementation_->decode_flow(address, bytes, context);
}

/// Returns names for the user-defined p-code operations declared by the loaded SLA.
/// @return User-op names indexed by CALLOTHER selector, or an empty vector after the decoder has been moved from.
std::vector<std::string> Decoder::user_operation_names() const {
    return implementation_ ? implementation_->user_operation_names() : std::vector<std::string>{};
}

/// Resolves an exact named storage range while protecting the shared translator state.
std::string Decoder::register_name(std::string_view space_name, std::uint64_t offset, std::uint32_t size) {
    if (!implementation_)
        return {};
    return implementation_->register_name(space_name, offset, size);
}

/// Resolves a named register through the loaded SLA and preserves its exact byte storage.
/// @param name Processor register name as declared by the loaded SLA.
/// @return Exact register byte storage, or no value when this language lacks the name or the decoder was moved from.
std::optional<Varnode> Decoder::register_storage(std::string_view name) {
    if (!implementation_)
        return std::nullopt;
    return implementation_->register_storage(name);
}

/// Converts a public opcode into the same names used by Ghidra's p-code text.
std::string_view opcode_name(PcodeOpcode opcode) {
    const auto index = std::to_underlying(opcode);
    if (index >= opcode_names.size() || opcode_names[index].empty()) {
        return "UNKNOWN";
    }
    return opcode_names[index];
}

} // namespace sleigh_runtime
