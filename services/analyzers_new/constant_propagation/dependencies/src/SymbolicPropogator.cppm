// Module purpose: execute the constant-propagation analyzer's direct source path.
// The engine applies ordered raw p-code to flow-local VarnodeContext snapshots,
// asks ContextEvaluator policy before recording computed references, and follows
// processor-declared fallthrough and branch destinations without using legacy scans.
export module analyzers_new.SymbolicPropogator;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.PcodeOp;
import analyzers_new.VarnodeValue;
import analyzers_new.VarnodeContext;
import analyzers_new.ContextEvaluator;
import analyzers_new.reference_types;

export namespace ghidra::program::util {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::lang;
using namespace ghidra::program::model::mem;
using namespace ghidra::program::model::pcode;
using namespace ghidra::program::model::symbol;
using namespace ghidra::util::task;

/// Execute source raw p-code and produce the set of instructions reached by its flows.
class SymbolicPropogator final {
    /// Borrowed Program supplies all source memory and listing state for this operation.
    Program& program_;
    /// Constructor compatibility flag; the direct analyzer callback path does not persist state snapshots.
    bool recordStartEndState_;
    /// Source option controlling reference discovery at call parameters.
    bool checkParamRefs_ = true;
    /// Source option requiring pointer type evidence for parameter references.
    bool checkParamPointerRefs_ = true;
    /// Source option controlling returned-pointer reference discovery.
    bool checkReturnRefs_ = true;
    /// Source option controlling references for values written to memory.
    bool checkStoredRefs_ = true;

    /// One saved source flow owns the register/memory facts at its destination.
    struct PendingFlow {
        /// Source instruction that produced this edge.
        AddressPtr from;
        /// Destination instruction start.
        AddressPtr to;
        /// First p-code ordinal when this is a saved intra-instruction conditional path.
        std::size_t pcodeStart;
        /// Independent path-local facts restored before following this edge.
        VarnodeContext context;
        /// Capture a branch snapshot without sharing mutable fact maps.
        /// @param source Source edge instruction.
        /// @param destination Branch destination.
        /// @param state Current flow state before edge execution.
        /// @param firstOperation First p-code ordinal to execute at destination.
        PendingFlow(AddressPtr source, AddressPtr destination, const VarnodeContext& state,
            std::size_t firstOperation = 0)
            : from(std::move(source)), to(std::move(destination)), pcodeStart(firstOperation), context(state.snapshot()) {}
    };

    /// Convert a node to a concrete flow address without reinterpreting storage pointers.
    /// @param node Direct p-code target or value-carrying input.
    /// @param instruction Instruction whose code address space resolves constants.
    /// @param context Current register/unique value state.
    /// @return Existing address node or resolved constant target; null for unknown values.
    AddressPtr resolveTarget(const VarnodePtr& node, const InstructionPtr& instruction,
        VarnodeContext& context) const {
        if (!node || !instruction) return nullptr;
        if (node->isAddress()) return node->getAddress();
        auto value = context.getValue(node);
        if (!value.isKnown()) return nullptr;
        return instruction->getMinAddress()->getNewTruncatedAddress(
            std::bit_cast<std::int64_t>(value.getUnsignedBits()), true);
    }

    /// Resolve the explicit memory-space/offset operands of LOAD and STORE.
    /// @param spaceNode P-code constant identifying the source address space.
    /// @param offsetNode P-code input evaluated as a word offset.
    /// @param context Current flow state used for register-relative offsets.
    /// @param accessSize Data width in bytes for the resulting raw Varnode.
    /// @return Address-backed varnode or null for unknown/invalid spaces and offsets.
    VarnodePtr memoryLocation(const VarnodePtr& spaceNode, const VarnodePtr& offsetNode,
        VarnodeContext& context, std::int32_t accessSize) const {
        if (!spaceNode || !offsetNode || !VarnodeValue::validSize(accessSize)) return nullptr;
        auto offset = context.getValue(offsetNode);
        if (!offset.isKnown()) return nullptr;
        auto spaceId = static_cast<std::int32_t>(spaceNode->getOffset());
        auto* space = program_.getAddressFactory().getAddressSpace(spaceId);
        if (space == nullptr || !space->isMemorySpace()) return nullptr;
        auto address = space->getTruncatedAddress(
            std::bit_cast<std::int64_t>(offset.getUnsignedBits()), true);
        return std::make_shared<Varnode>(std::move(address), accessSize);
    }

    /// Ask policy to accept a destination and store it through source CodeUnit semantics.
    /// @param evaluator Analyzer-specific reference policy.
    /// @param context Current flow state.
    /// @param instruction Source instruction owning the reference.
    /// @param opcode P-code opcode that exposed the destination.
    /// @param address Candidate target address.
    /// @param size Memory access width, zero for control flow.
    /// @param refType Proposed source reference kind.
    /// @param isComputedValue True when address was derived from a numeric constant rather than direct address varnode.
    /// @return True when a reference was accepted and recorded.
    bool addReference(ContextEvaluator& evaluator, VarnodeContext& context,
        const InstructionPtr& instruction, std::int32_t opcode, AddressPtr address,
        std::int32_t size, const RefType& refType, bool isComputedValue = true) const {
        if (!address) return false;
        auto accepted = isComputedValue
            ? evaluator.evaluateConstant(context, instruction, opcode, address, size, nullptr, refType)
            : address;
        if (!accepted || !evaluator.evaluateReference(context, instruction, opcode,
                accepted, size, nullptr, refType)) return false;
        instruction->addMnemonicReference(accepted, refType, SourceType::ANALYSIS);
        return true;
    }

    /// Evaluate source integer/boolean operations using explicit destination-width wrapping.
    /// @param operation Raw Ghidra opcode integer.
    /// @param inputs Evaluated ordered operation inputs.
    /// @param outputSize P-code output width.
    /// @return Width-normalized result, or unknown if an input or operation is unsupported.
    static VarnodeValue calculate(std::int32_t operation,
        const std::vector<VarnodeValue>& inputs, std::int32_t outputSize) {
        if (!VarnodeValue::validSize(outputSize)) return VarnodeValue::unknown(outputSize);
        if (std::ranges::any_of(inputs, [](const VarnodeValue& input) { return !input.isKnown(); }))
            return VarnodeValue::unknown(outputSize);
        auto a = inputs.empty() ? std::uint64_t{} : inputs[0].getUnsignedBits();
        auto b = inputs.size() < 2U ? std::uint64_t{} : inputs[1].getUnsignedBits();
        auto inputSize = inputs.empty() ? outputSize : inputs[0].getSize();
        auto mask = VarnodeValue::maskForSize(outputSize);
        auto signedA = inputs.empty() ? std::int64_t{} : inputs[0].getSignedBits();
        auto signedB = inputs.size() < 2U ? std::int64_t{} : inputs[1].getSignedBits();
        std::uint64_t result = 0;
        switch (operation) {
            case PcodeOp::INT_EQUAL: result = a == b; break;
            case PcodeOp::INT_NOTEQUAL: result = a != b; break;
            case PcodeOp::INT_SLESS: result = signedA < signedB; break;
            case PcodeOp::INT_SLESSEQUAL: result = signedA <= signedB; break;
            case PcodeOp::INT_LESS: result = a < b; break;
            case PcodeOp::INT_LESSEQUAL: result = a <= b; break;
            case PcodeOp::INT_ZEXT: result = a; break;
            case PcodeOp::INT_SEXT: result = static_cast<std::uint64_t>(signedA); break;
            case PcodeOp::INT_ADD: result = a + b; break;
            case PcodeOp::INT_SUB: result = a - b; break;
            case PcodeOp::INT_CARRY:
                if (inputSize >= 8) result = a + b < a;
                else result = ((a & VarnodeValue::maskForSize(inputSize)) +
                    (b & VarnodeValue::maskForSize(inputSize))) > VarnodeValue::maskForSize(inputSize);
                break;
            case PcodeOp::INT_SCARRY: result = ((~(a ^ b) & (a ^ (a + b))) >> (inputSize * 8 - 1)) & 1U; break;
            case PcodeOp::INT_SBORROW: result = (((a ^ b) & (a ^ (a - b))) >> (inputSize * 8 - 1)) & 1U; break;
            case PcodeOp::INT_2COMP: result = std::uint64_t{0} - a; break;
            case PcodeOp::INT_NEGATE: result = ~a; break;
            case PcodeOp::INT_XOR: result = a ^ b; break;
            case PcodeOp::INT_AND: result = a & b; break;
            case PcodeOp::INT_OR: result = a | b; break;
            case PcodeOp::BOOL_NEGATE: result = a == 0; break;
            case PcodeOp::BOOL_XOR: result = (a != 0) != (b != 0); break;
            case PcodeOp::BOOL_AND: result = (a != 0) && (b != 0); break;
            case PcodeOp::BOOL_OR: result = (a != 0) || (b != 0); break;
            case PcodeOp::INT_LEFT:
                result = b >= static_cast<std::uint64_t>(outputSize * 8) ? 0 : a << static_cast<std::uint32_t>(b);
                break;
            case PcodeOp::INT_RIGHT:
                result = b >= static_cast<std::uint64_t>(outputSize * 8) ? 0 : a >> static_cast<std::uint32_t>(b);
                break;
            case PcodeOp::INT_SRIGHT:
                result = b >= static_cast<std::uint64_t>(outputSize * 8)
                    ? (signedA < 0 ? mask : 0)
                    : static_cast<std::uint64_t>(signedA >> static_cast<std::uint32_t>(b));
                break;
            case PcodeOp::INT_MULT: result = a * b; break;
            case PcodeOp::INT_DIV:
                if (b == 0) return VarnodeValue::unknown(outputSize);
                result = a / b;
                break;
            case PcodeOp::INT_SDIV:
                if (signedB == 0) return VarnodeValue::unknown(outputSize);
                if (signedA == std::numeric_limits<std::int64_t>::min() && signedB == -1) result = a;
                else result = static_cast<std::uint64_t>(signedA / signedB);
                break;
            case PcodeOp::INT_REM:
                if (b == 0) return VarnodeValue::unknown(outputSize);
                result = a % b;
                break;
            case PcodeOp::INT_SREM:
                if (signedB == 0) return VarnodeValue::unknown(outputSize);
                result = signedA == std::numeric_limits<std::int64_t>::min() && signedB == -1
                    ? 0 : static_cast<std::uint64_t>(signedA % signedB);
                break;
            case PcodeOp::PIECE:
                if (inputs.size() < 2U || inputs[1].getSize() >= 8) return VarnodeValue::unknown(outputSize);
                result = (a << (inputs[1].getSize() * 8)) | b;
                break;
            case PcodeOp::SUBPIECE:
                if (inputs.size() < 2U || b >= 8U) return VarnodeValue::unknown(outputSize);
                result = a >> static_cast<std::uint32_t>(b * 8U);
                break;
            case PcodeOp::PTRADD:
                if (inputs.size() < 3U) return VarnodeValue::unknown(outputSize);
                result = a + b * inputs[2].getUnsignedBits();
                break;
            case PcodeOp::PTRSUB: result = a + b; break;
            case PcodeOp::SEGMENTOP:
                if (inputs.size() < 3U) return VarnodeValue::unknown(outputSize);
                result = inputs[2].getUnsignedBits();
                break;
            case PcodeOp::CAST:
                result = a;
                break;
            default:
                return VarnodeValue::unknown(outputSize);
        }
        return VarnodeValue::constant(result & mask, outputSize);
    }

    /// Resolve a load/store destination using the exact source p-code space slot.
    /// @param context Current flow facts.
    /// @param evaluator Policy used to decide whether writable backing bytes are trusted.
    /// @param instruction Instruction performing the memory operation.
    /// @param operation LOAD or STORE.
    /// @param spaceNode Address-space ID input.
    /// @param offsetNode Address offset input.
    /// @param size Access size in bytes.
    /// @param refType READ or WRITE source reference kind.
    /// @return Address-backed location when space and offset are known.
    VarnodePtr resolveMemoryOperation(VarnodeContext& context, ContextEvaluator& evaluator,
        const InstructionPtr& instruction, std::int32_t operation, const VarnodePtr& spaceNode,
        const VarnodePtr& offsetNode, std::int32_t size, const RefType& refType) const {
        auto location = memoryLocation(spaceNode, offsetNode, context, size);
        if (!location) return nullptr;
        addReference(evaluator, context, instruction, operation, location->getAddress(), size, refType);
        return location;
    }

public:
    /// Construct a source-compatible symbolic propagator for one Program.
    /// @param program Program whose p-code, listing and memory will be analyzed.
    /// @param recordStartEndState Whether callers may query per-instruction snapshots after flow.
    explicit SymbolicPropogator(Program& program, bool recordStartEndState)
        : program_(program), recordStartEndState_(recordStartEndState) {}

    /// Configure source parameter-reference analysis state.
    /// @param enabled Whether parameter values may produce references.
    void setParamRefCheck(bool enabled) { checkParamRefs_ = enabled; }
    /// Configure source pointer-typed-parameter reference analysis state.
    /// @param enabled Whether known pointer data-type evidence is required.
    void setParamPointerRefCheck(bool enabled) { checkParamPointerRefs_ = enabled; }
    /// Configure source returned-pointer reference analysis state.
    /// @param enabled Whether return values may produce references.
    void setReturnRefCheck(bool enabled) { checkReturnRefs_ = enabled; }
    /// Configure source references from stored pointer values.
    /// @param enabled Whether values written to memory may produce references.
    void setStoredRefCheck(bool enabled) { checkStoredRefs_ = enabled; }

    /// Traverse source instruction p-code, collecting visited instruction ranges.
    /// @param startAddr Instruction start where the source context is initialized.
    /// @param restrictSet Optional function/body view limiting all followed instructions.
    /// @param evaluator Analyzer callback controlling references and path policy.
    /// @param saveContext Source flag selecting persistence of program context changes.
    /// @param monitor Cancellation/progress monitor checked at flow and instruction boundaries.
    /// @return Address set containing only instruction ranges reached by this traversal.
    /// @throws CancelledException When the monitor is cancelled.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java
    AddressSet flowConstants(const AddressPtr& startAddr, const AddressSetView* restrictSet,
        ContextEvaluator& evaluator, bool saveContext, TaskMonitor& monitor) {
        (void)saveContext;
        (void)recordStartEndState_;
        (void)checkParamRefs_;
        (void)checkParamPointerRefs_;
        (void)checkReturnRefs_;
        (void)checkStoredRefs_;
        AddressSet visitedBody;
        if (!startAddr) return visitedBody;
        VarnodeContext initial(program_);
        // Preserve initial processor context by walking declared language registers because the model intentionally
        // exposes masked values per register/address rather than a Java Register[] allocation API.
        for (const auto& reg : program_.getLanguage().getRegisters()) {
            auto registerValue = program_.getProgramContext().getRegisterValue(reg, startAddr);
            if (!registerValue || !registerValue->hasValue()) continue;
            auto constant = registerValue->getUnsignedValue();
            auto size = reg->getMinimumByteSize();
            if (!constant || !VarnodeValue::validSize(size)) continue;
            initial.putValue(std::make_shared<Varnode>(reg->getAddress(), size),
                VarnodeValue::constant(static_cast<std::uint64_t>(constant->longValue()), size));
        }

        std::vector<PendingFlow> work;
        work.emplace_back(Address::NO_ADDRESS, startAddr, initial);
        std::map<AddressPtr, std::vector<std::pair<AddressPtr, std::size_t>>, AddressLess> visitedFrom;
        monitor.setMessage(std::string("Propagating constants"));
        while (!work.empty()) {
            monitor.checkCancelled();
            auto pending = std::move(work.back());
            work.pop_back();
            auto& predecessors = visitedFrom[pending.to];
            auto alreadyVisited = std::ranges::any_of(predecessors, [&pending](const auto& previous) {
                return previous.second == pending.pcodeStart && previous.first->equals(pending.from);
            });
            if (alreadyVisited) continue;
            predecessors.emplace_back(pending.from, pending.pcodeStart);
            auto context = pending.context.snapshot();
            auto address = pending.to;
            auto firstOperation = pending.pcodeStart;
            while (address) {
                monitor.checkCancelled();
                if (restrictSet != nullptr && !restrictSet->contains(address)) break;
                auto instruction = program_.getListing().getInstructionAt(address);
                if (!instruction) break;
                auto instructionAddress = instruction->getMinAddress();
                context.setCurrentAddress(instructionAddress);
                context.setCurrentInstruction(instruction);
                if (evaluator.evaluateContextBefore(context, instruction)) break;

                std::vector<AddressPtr> flowTargets;
                bool unconditionalTransfer = false;
                bool returned = false;
                const auto& operations = instruction->getPcode();
                for (std::size_t operationIndex = firstOperation; operationIndex < operations.size(); ++operationIndex) {
                    monitor.checkCancelled();
                    const auto& operation = operations[operationIndex];
                    if (!operation) continue;
                    auto opcode = operation->getOpcode();
                    auto output = operation->getOutput();
                    auto input0 = operation->getInput(0);
                    auto input1 = operation->getInput(1);
                    auto input2 = operation->getInput(2);

                    if (opcode == PcodeOp::LOAD) {
                        auto location = resolveMemoryOperation(context, evaluator, instruction, opcode,
                            input0, input1, output ? output->getSize() : 0, RefType::READ);
                        if (location && output) {
                            auto block = program_.getMemory().getBlock(location->getAddress());
                            auto trustWritable = block == nullptr || !block->isWrite() ||
                                evaluator.allowAccess(context, location->getAddress());
                            context.putValue(output, context.getValue(location, false, trustWritable));
                        }
                        else if (output) context.putValue(output, VarnodeValue::unknown(output->getSize()));
                        continue;
                    }
                    if (opcode == PcodeOp::STORE) {
                        auto location = resolveMemoryOperation(context, evaluator, instruction, opcode,
                            input0, input1, input2 ? input2->getSize() : 0, RefType::WRITE);
                        if (location && input2) {
                            auto storedValue = context.getValue(input2);
                            context.putValue(location, storedValue);
                            // Stored-value references are a separate source option from the write-location reference.
                            if (checkStoredRefs_ && storedValue.isKnown()) {
                                auto storedTarget = resolveTarget(input2, instruction, context);
                                if (storedTarget)
                                    addReference(evaluator, context, instruction, opcode, storedTarget, 0, RefType::DATA);
                            }
                        }
                        continue;
                    }
                    if (opcode == PcodeOp::BRANCH || opcode == PcodeOp::CBRANCH ||
                        opcode == PcodeOp::BRANCHIND || opcode == PcodeOp::CALL ||
                        opcode == PcodeOp::CALLIND) {
                        auto targetNode = input0;
                        auto target = resolveTarget(targetNode, instruction, context);
                        const auto& flowType = instruction->getFlowType();
                        if (opcode == PcodeOp::CALL || opcode == PcodeOp::CALLIND) {
                            context.clearRegisterValues();
                            if (target) addReference(evaluator, context, instruction, opcode,
                                target, 0, flowType.isCall() ? flowType : RefType::COMPUTED_CALL,
                                !targetNode->isAddress());
                            continue;
                        }
                        if (opcode == PcodeOp::BRANCHIND) {
                            if (target && addReference(evaluator, context, instruction, opcode,
                                    target, 0, flowType.isFlow() ? flowType : RefType::COMPUTED_JUMP,
                                    !targetNode->isAddress()))
                                flowTargets.push_back(target);
                            unconditionalTransfer = true;
                            continue;
                        }
                        if (opcode == PcodeOp::BRANCH && targetNode && !targetNode->isAddress()) {
                            auto internalOffset = targetNode->getOffset();
                            if (internalOffset > 0) operationIndex += static_cast<std::size_t>(internalOffset - 1);
                            else if (internalOffset < 0) operationIndex = operations.size();
                            continue;
                        }
                        if (opcode == PcodeOp::CBRANCH) {
                            auto condition = context.getValue(input1);
                            auto taken = condition.isKnown() && condition.getUnsignedBits() != 0;
                            auto followBoth = evaluator.followFalseConditionalBranches();
                            if (targetNode && targetNode->isConstant()) {
                                auto internalOffset = targetNode->getOffset();
                                if (taken && internalOffset > 0) {
                                    if (followBoth)
                                        work.emplace_back(instructionAddress, instructionAddress, context, operationIndex + 1U);
                                    operationIndex += static_cast<std::size_t>(internalOffset - 1);
                                }
                                else if (followBoth && internalOffset > 0) {
                                    auto targetIndex = operationIndex + static_cast<std::size_t>(internalOffset);
                                    work.emplace_back(instructionAddress, instructionAddress, context, targetIndex);
                                }
                                continue;
                            }
                            if (target && (taken || followBoth)) {
                                addReference(evaluator, context, instruction, opcode, target, 0,
                                    flowType.isFlow() ? flowType : RefType::CONDITIONAL_JUMP,
                                    !targetNode->isAddress());
                                flowTargets.push_back(target);
                            }
                            if (taken && !followBoth) unconditionalTransfer = true;
                            continue;
                        }
                        if (target) {
                            addReference(evaluator, context, instruction, opcode, target, 0,
                                flowType.isFlow() ? flowType : RefType::UNCONDITIONAL_JUMP,
                                !targetNode->isAddress());
                            flowTargets.push_back(target);
                        }
                        unconditionalTransfer = true;
                        continue;
                    }
                    if (opcode == PcodeOp::RETURN) {
                        if (input0 && evaluator.evaluateReturn(input0, context, instruction)) {
                            returned = true;
                            break;
                        }
                        returned = true;
                        break;
                    }
                    if (opcode == PcodeOp::CALLOTHER) {
                        // Without source callother injection metadata the result and caller-saved registers cannot be trusted.
                        context.clearRegisterValues();
                        if (output) context.putValue(output, VarnodeValue::unknown(output->getSize()));
                        continue;
                    }

                    if (!output) continue;
                    std::vector<VarnodeValue> values;
                    values.reserve(static_cast<std::size_t>(std::max(0, operation->getNumInputs())));
                    for (const auto& input : operation->getInputs()) {
                        auto value = context.getValue(input);
                        if (!value.isKnown() && input && !input->isAddress()) {
                            auto assumed = evaluator.unknownValue(context, instruction, input);
                            if (assumed) value = VarnodeValue::constant(static_cast<std::uint64_t>(*assumed), input->getSize());
                        }
                        values.push_back(std::move(value));
                    }
                    if (opcode == PcodeOp::COPY && input0 && input0->isAddress() &&
                        program_.getRegister(input0) == nullptr)
                        addReference(evaluator, context, instruction, opcode,
                            input0->getAddress(), 0, RefType::READ, false);
                    if (opcode == PcodeOp::INT_ZEXT || opcode == PcodeOp::INT_SEXT) {
                        auto inputValue = context.getValue(input0);
                        if (!inputValue.isKnown()) {
                            context.putValue(output, VarnodeValue::unknown(output->getSize()));
                        }
                        else {
                            auto extended = opcode == PcodeOp::INT_SEXT
                                ? static_cast<std::uint64_t>(inputValue.getSignedBits())
                                : inputValue.getUnsignedBits();
                            context.putValue(output, VarnodeValue::constant(extended, output->getSize()));
                        }
                    }
                    else if (opcode == PcodeOp::MULTIEQUAL) {
                        // Choosing a predecessor operand requires the source's flow-to/from merge state.
                        context.putValue(output, VarnodeValue::unknown(output->getSize()));
                    }
                    else {
                        context.putValue(output, calculate(opcode, values, output->getSize()));
                    }
                }

                if (evaluator.evaluateContext(context, instruction)) break;
                visitedBody.addRange(instruction->getMinAddress(), instruction->getMaxAddress());
                monitor.incrementProgress(1);
                if (returned) break;

                const auto& flowType = instruction->getFlowType();
                if (unconditionalTransfer && flowTargets.empty() && flowType.isJump()) {
                    // Previously recorded computed jump references remain eligible source flow edges.
                    for (const auto& reference : instruction->getReferencesFrom()) {
                        if (reference && reference->getReferenceType().isComputed() && reference->getReferenceType().isJump())
                            flowTargets.push_back(reference->getToAddress());
                    }
                    if (flowTargets.empty()) evaluator.evaluateDestination(context, instruction);
                }
                for (const auto& target : flowTargets) {
                    if (target) work.emplace_back(instructionAddress, target, context);
                }
                if (unconditionalTransfer && !flowType.hasFallthrough()) break;
                if (flowType.isTerminal() && !flowType.hasFallthrough()) break;
                auto fallThrough = instruction->getFallThrough();
                if (!fallThrough) break;
                firstOperation = 0;
                address = fallThrough;
            }
        }
        return visitedBody;
    }
};
}
