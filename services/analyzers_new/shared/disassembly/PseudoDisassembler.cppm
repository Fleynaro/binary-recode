// Module purpose: provide non-mutating instruction validation over the same
// Sleigh-backed concrete decoder used by Disassembler. It evaluates candidate
// flow, return p-code, existing-code/data conflicts, and address-set invariants
// without installing pseudo instructions, references, or symbols in Program.
export module analyzers_new.PseudoDisassembler;
import std;
import analyzers_new.model;
import analyzers_new.runtime;
import analyzers_new.PcodeOp;
import analyzers_new.PseudoDisassemblerContext;

export namespace ghidra::app::util {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::lang;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::mem;
using namespace ghidra::program::model::pcode;
using namespace ghidra::program::model::symbol;
using java::math::BigInteger;

/// Validate disassembly candidates without persisting instructions or references.
class PseudoDisassembler {
    /// Original code-mode register used by architectures with an address low-bit mode.
    static constexpr std::string_view LOW_BIT_CODE_MODE_REGISTER_NAME = "LowBitCodeMode";
    /// Original default instruction budget for pseudo subroutine walks.
    static constexpr int DEFAULT_MAX_INSTRUCTIONS = 4000;
    /// Program and its managers are borrowed for the validator lifetime.
    Program& program_;
    /// Repeated invalid/data runs are bounded to avoid treating arbitrary bytes as code.
    int maxInstructions_ = DEFAULT_MAX_INSTRUCTIONS;
    /// Respect-execute is an explicit source option, disabled unless a caller requests it.
    bool respectExecuteFlag_ = false;
    /// Count from the most recent check, optionally restricted to its first contiguous run.
    int lastCheckValidInstructionCount_ = 0;

    /// Decode one instruction without adding it to Listing.
    /// @param address Candidate instruction address.
    /// @return Sleigh-decoded instruction, or null on unmapped/invalid input.
    /// @throws std::logic_error If Program is not the concrete Sleigh-backed runtime adapter.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java (pseudoDisassemble)
    InstructionPtr decode(AddressPtr const& address,
        PseudoDisassemblerContext const* context = nullptr) const {
        auto nativeProgram = dynamic_cast<ghidra::program::model::listing::InMemoryProgram*>(&program_);
        if (!nativeProgram) {
            throw std::logic_error("Pseudo-disassembly requires the analyzers_new Sleigh-backed InMemoryProgram");
        }
        try {
            return context ? nativeProgram->decodeInstruction(address, *context) :
                nativeProgram->decodeInstruction(address);
        } catch (const ghidra::program::model::lang::UnknownInstructionException&) {
            // A failed hypothetical parse rejects this candidate and must not materialize a bookmark/data unit.
            return nullptr;
        }
    }

    /// Test whether an operation stream contains the architectural return opcode.
    /// @param instruction Candidate instruction.
    /// @return True when raw p-code contains RETURN, not merely a terminal flow label.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java (isReallyReturn)
    static bool isReallyReturn(Instruction const& instruction) {
        auto pcode = instruction.getPcode();
        return std::ranges::any_of(pcode, [](PcodeOpPtr const& op) {
            return op && op->getOpcode() == PcodeOp::RETURN;
        });
    }

    /// Validate final body conflicts after pseudo flow has been collected.
    /// @param entry Normalized code entry.
    /// @param body Inclusive bytes occupied by pseudo instructions.
    /// @param starts Exact pseudo instruction starts.
    /// @param allowExistingInstructions Whether preexisting instructions may overlap.
    /// @param calledValidFunction Whether an existing destination function was reached.
    /// @return True only when data/offcut/reference and existing-code invariants hold.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java (checkPseudoBody)
    bool checkPseudoBody(AddressPtr const& entry, AddressSet const& body, AddressSet const& starts,
        bool allowExistingInstructions, bool calledValidFunction) const {
        auto& listing = program_.getListing();
        if (listing.getDefinedData(body, true).hasNext()) {
            return false;
        }
        auto executeSet = program_.getMemory().getExecuteSet();
        if (respectExecuteFlag_ && !executeSet.isEmpty() && !executeSet.contains(body)) {
            return false;
        }
        auto interior = body.subtract(starts);
        if (hasLowBitCodeModeInAddrValues(program_)) {
            try {
                interior.deleteRange(entry, entry->addNoWrap(1));
            }
            catch (AddressOverflowException const&) {
                return false;
            }
        }
        auto interiorAddresses = interior.getAddresses(true);
        while (interiorAddresses.hasNext()) {
            if (program_.getReferenceManager().hasReferencesTo(interiorAddresses.next())) {
                return false;
            }
        }
        if (allowExistingInstructions) {
            return true;
        }
        if (listing.getInstructions(body, true).hasNext()) {
            return false;
        }
        if (!calledValidFunction && starts.getNumAddressRanges() == 1 &&
            starts.getNumAddresses() == 1) {
            return false;
        }
        auto bodyAddresses = body.getAddresses(true);
        while (bodyAddresses.hasNext()) {
            auto target = bodyAddresses.next();
            if (!target->equals(entry) && starts.contains(target) &&
                program_.getReferenceManager().hasReferencesTo(target)) {
                return false;
            }
        }
        return true;
    }

    /// Walk candidate flow, checking p-code returns and listing/reference conflicts.
    /// @param entryPoint Candidate start before address-mode normalization.
    /// @param context Temporary context supplied by the caller.
    /// @param allowExistingInstructions Whether decoded body may intersect existing instructions.
    /// @param mustTerminate Whether a RETURN or valid function call must be reached.
    /// @param requireContiguous Whether the result count includes only the first contiguous run.
    /// @return True when every discovered path is structurally valid under source checks.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java (checkValidSubroutine)
    bool checkValidSubroutineImpl(AddressPtr const& entryPoint, PseudoDisassemblerContext& context,
        bool allowExistingInstructions, bool mustTerminate, bool requireContiguous) {
        lastCheckValidInstructionCount_ = 0;
        if (!entryPoint || !entryPoint->getAddressSpace().isMemorySpace()) {
            return false;
        }
        auto entry = setTargetContextForDisassembly(context, entryPoint, program_);
        context.flowStart(entry);
        auto block = program_.getMemory().getBlock(entry);
        if (!block || !block->isInitialized()) {
            return false;
        }
        if (respectExecuteFlag_ && !program_.getMemory().getExecuteSet().contains(entry)) {
            return false;
        }
        try {
            if (program_.getMemory().getLong(entry) == 0) {
                return false;
            }
        }
        catch (std::exception const&) {
            return false;
        }

        AddressSet body;
        AddressSet starts;
        AddressSet visited;
        std::deque<AddressPtr> pending{entry};
        bool didTerminate = false;
        bool didCallValidFunction = false;
        AddressPtr contiguousEnd;
        auto const instructionLimit = maxInstructions_ > 0 ? maxInstructions_ : DEFAULT_MAX_INSTRUCTIONS;
        int instructionCount = 0;

        while (!pending.empty() && instructionCount < instructionLimit) {
            auto target = pending.front();
            pending.pop_front();
            if (!target || visited.contains(target)) {
                continue;
            }
            if (body.contains(target) && !starts.contains(target)) {
                return false;
            }
            visited.add(target);
            auto targetBlock = program_.getMemory().getBlock(target);
            if (!targetBlock || !targetBlock->isInitialized()) {
                if (targetBlock && targetBlock->isExternalBlock()) {
                    didCallValidFunction = true;
                    continue;
                }
                return false;
            }
            if (respectExecuteFlag_ && !program_.getMemory().getExecuteSet().contains(target) &&
                !targetBlock->isExternalBlock()) {
                return false;
            }
            if (program_.getListing().getDefinedDataContaining(target) ||
                (!allowExistingInstructions && program_.getListing().getInstructionContaining(target))) {
                return false;
            }
            context.flowStart(target);
            auto instruction = decode(target, std::addressof(context));
            if (!instruction || instruction->getLength() <= 0) {
                return false;
            }
            auto start = instruction->getMinAddress();
            auto end = instruction->getMaxAddress();
            if (body.intersects(start, end)) {
                return false;
            }
            if (requireContiguous && (lastCheckValidInstructionCount_ == 0 ||
                (contiguousEnd && contiguousEnd->addNoWrap(1)->equals(start)))) {
                ++lastCheckValidInstructionCount_;
            }
            else if (!requireContiguous) {
                ++lastCheckValidInstructionCount_;
            }
            body.addRange(start, end);
            starts.add(start);
            ++instructionCount;

            auto const& flow = instruction->getFlowType();
            if (flow.isTerminal() && isReallyReturn(*instruction)) {
                didTerminate = true;
            }
            auto fallthrough = instruction->getFallThrough();
            for (auto const& destination : instruction->getFlows()) {
                if (!destination) {
                    continue;
                }
                auto knownFunction = program_.getFunctionManager().getFunctionAt(destination);
                if (knownFunction) {
                    didCallValidFunction = true;
                }
                else if (flow.isJump() && !flow.isCall()) {
                    pending.push_back(destination);
                }
                if (respectExecuteFlag_ && !program_.getMemory().getExecuteSet().isEmpty() &&
                    !program_.getMemory().getExecuteSet().contains(destination)) {
                    auto destinationBlock = program_.getMemory().getBlock(destination);
                    if (destinationBlock && destinationBlock->isRead() &&
                        !destinationBlock->isExternalBlock()) {
                        return false;
                    }
                }
            }
            if (instruction->hasFallthrough() && fallthrough && !visited.contains(fallthrough)) {
                pending.push_back(fallthrough);
                contiguousEnd = end;
            }
            else if (flow.isJump() && flow.isComputed() && instruction->getFlows().empty()) {
                didTerminate = true;
            }
            else {
                contiguousEnd.reset();
            }
        }
        if (!pending.empty()) {
            return false;
        }
        if (mustTerminate && !didTerminate && !didCallValidFunction) {
            return false;
        }
        if (!allowExistingInstructions && !didCallValidFunction && starts.getNumAddressRanges() == 1 &&
            starts.getNumAddresses() == 1) {
            return false;
        }
        return checkPseudoBody(entry, body, starts, allowExistingInstructions, didCallValidFunction);
    }

public:
    /// Bind non-mutating validation to one Program's memory and code model.
    /// @param program Program supplying memory, context, symbols and references.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    explicit PseudoDisassembler(Program& program) : program_(program) {}

    /// Set the maximum pseudo instructions followed before source rejection.
    /// @param maxNumInstructions Positive hard bound; nonpositive restores the default budget.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    void setMaxInstructions(int maxNumInstructions) { maxInstructions_ = maxNumInstructions; }

    /// Set whether candidate body bytes must lie in executable memory.
    /// @param respect True to reject nonexecutable decoded body ranges.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    void setRespectExecuteFlag(bool respect) { respectExecuteFlag_ = respect; }

    /// Return instruction count observed by the most recent validation.
    /// @return Count of valid decoded starts, or the first contiguous prefix when requested.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    int getLastCheckValidInstructionCount() const { return lastCheckValidInstructionCount_; }

    /// Check a candidate subroutine using the source defaults.
    /// @param entryPoint Candidate entry.
    /// @return True when it terminates cleanly and does not overlap invalid code/data.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    bool isValidSubroutine(AddressPtr const& entryPoint) {
        return isValidSubroutine(entryPoint, false);
    }

    /// Check a candidate subroutine with optional existing instruction reuse.
    /// @param entryPoint Candidate entry.
    /// @param allowExistingCode Whether existing instructions can be reused.
    /// @return True when source flow/body checks accept the entry.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    bool isValidSubroutine(AddressPtr const& entryPoint, bool allowExistingCode) {
        return checkValidSubroutine(entryPoint, allowExistingCode, true);
    }

    /// Check a candidate with explicit termination policy.
    /// @param entryPoint Candidate entry.
    /// @param allowExistingCode Whether existing instructions can be reused.
    /// @param mustTerminate Whether a real RETURN or known function call is required.
    /// @return True when the pseudo flow satisfies source structural checks.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    bool isValidSubroutine(AddressPtr const& entryPoint, bool allowExistingCode, bool mustTerminate) {
        return checkValidSubroutine(entryPoint, allowExistingCode, mustTerminate, false);
    }

    /// Check code without requiring a RETURN or a unique entry.
    /// @param entryPoint Candidate code address.
    /// @return True when the candidate decodes and has a structurally valid body.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    bool isValidCode(AddressPtr const& entryPoint) {
        return checkValidSubroutine(entryPoint, true, false, false);
    }

    /// Check a candidate with existing-code, termination and contiguous-count policies.
    /// @param entryPoint Candidate code address.
    /// @param allowExistingInstructions Whether preexisting instructions may be reused.
    /// @param mustTerminate Whether a real return or known function call must be found.
    /// @param requireContiguous Whether the reported count is limited to the initial run.
    /// @return True when validation succeeds.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    bool checkValidSubroutine(AddressPtr const& entryPoint, bool allowExistingInstructions,
        bool mustTerminate, bool requireContiguous) {
        PseudoDisassemblerContext context(program_.getProgramContext());
        return checkValidSubroutine(entryPoint, context, allowExistingInstructions, mustTerminate,
            requireContiguous);
    }

    /// Preserve the source non-contiguous overload with explicit termination policy.
    /// @param entryPoint Candidate code address.
    /// @param allowExistingInstructions Whether preexisting instructions may be reused.
    /// @param mustTerminate Whether a real return or known function call must be found.
    /// @return True when validation succeeds.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    bool checkValidSubroutine(AddressPtr const& entryPoint, bool allowExistingInstructions,
        bool mustTerminate) {
        return checkValidSubroutine(entryPoint, allowExistingInstructions, mustTerminate, false);
    }

    /// Check using caller-supplied temporary register context.
    /// @param entryPoint Candidate code address.
    /// @param context Nonpersistent processor context overlay.
    /// @param allowExistingInstructions Whether preexisting instructions may be reused.
    /// @param mustTerminate Whether a real return or known function call must be found.
    /// @return True when validation succeeds.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    bool checkValidSubroutine(AddressPtr const& entryPoint, PseudoDisassemblerContext& context,
        bool allowExistingInstructions, bool mustTerminate) {
        return checkValidSubroutine(entryPoint, context, allowExistingInstructions, mustTerminate, false);
    }

    /// Check using caller-supplied temporary context and a contiguous-prefix count.
    /// @param entryPoint Candidate code address.
    /// @param context Nonpersistent processor context overlay.
    /// @param allowExistingInstructions Whether preexisting instructions may be reused.
    /// @param mustTerminate Whether a real return or known function call must be found.
    /// @param requireContiguous Whether the reported count is limited to the initial run.
    /// @return True when validation succeeds.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    bool checkValidSubroutine(AddressPtr const& entryPoint, PseudoDisassemblerContext& context,
        bool allowExistingInstructions, bool mustTerminate, bool requireContiguous) {
        return checkValidSubroutineImpl(entryPoint, context, allowExistingInstructions, mustTerminate,
            requireContiguous);
    }

    /// Decode one instruction without changing the Program listing.
    /// @param address Candidate instruction address.
    /// @return Sleigh instruction or null when decoding fails.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java
    InstructionPtr disassemble(AddressPtr const& address) const { return decode(address); }

    /// Normalize low-bit code-mode addresses only for memory spaces with that register.
    /// @param program Program whose language register graph determines mode support.
    /// @param address Raw candidate address.
    /// @return Same address when no mode register is present, otherwise cleared low bit.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java (getNormalizedDisassemblyAddress)
    static AddressPtr getNormalizedDisassemblyAddress(Program& program, AddressPtr const& address) {
        if (!address || !address->getAddressSpace().isMemorySpace() ||
            !program.getRegister(LOW_BIT_CODE_MODE_REGISTER_NAME) || (address->getOffset() & 1) == 0) {
            return address;
        }
        return address->getNewAddress(address->getOffset() & ~std::int64_t{1});
    }

    /// Return the low-bit mode context value required for this destination.
    /// @param program Program owning the language register graph.
    /// @param address Raw target address.
    /// @return RegisterValue(1) for odd mode targets, otherwise null.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java (getTargetContextRegisterValueForDisassembly)
    static RegisterValuePtr getTargetContextRegisterValueForDisassembly(Program& program,
        AddressPtr const& address) {
        auto reg = program.getRegister(LOW_BIT_CODE_MODE_REGISTER_NAME);
        if (!reg || !address || (address->getOffset() & 1) == 0) {
            return nullptr;
        }
        return std::make_shared<RegisterValue>(reg, BigInteger::ONE);
    }

    /// Test whether the architecture declares the low-bit instruction-mode register.
    /// @param program Program whose register graph is inspected.
    /// @return True when the named register exists.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java (hasLowBitCodeModeInAddrValues)
    static bool hasLowBitCodeModeInAddrValues(Program& program) {
        return static_cast<bool>(program.getRegister(LOW_BIT_CODE_MODE_REGISTER_NAME));
    }

    /// Normalize an odd code address and persist its required context, matching source helper behavior.
    /// @param program Program context manager receiving the mode value.
    /// @param address Raw target address.
    /// @return Normalized address or the original input when no adjustment applies.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java (setTargetContextForDisassembly(Program,Address))
    static AddressPtr setTargetContextForDisassembly(Program& program, AddressPtr const& address) {
        auto normalized = getNormalizedDisassemblyAddress(program, address);
        if (normalized && address && normalized != address) {
            auto value = getTargetContextRegisterValueForDisassembly(program, address);
            auto reg = value ? value->getRegister() : nullptr;
            if (reg) {
                try {
                    program.getProgramContext().setRegisterValue(normalized, normalized, value);
                }
                catch (ContextChangeException const&) {
                    return address;
                }
            }
        }
        return normalized;
    }

    /// Normalize an odd code address in a temporary context without Program mutation.
    /// @param context Temporary pseudo context receiving the mode value.
    /// @param address Raw target address.
    /// @param program Program providing the mode-register identity.
    /// @return Normalized address; non-memory or unsupported mode addresses are unchanged.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java (setTargetContextForDisassembly(DisassemblerContext,Address))
    static AddressPtr setTargetContextForDisassembly(PseudoDisassemblerContext& context,
        AddressPtr const& address, Program& program) {
        auto normalized = getNormalizedDisassemblyAddress(program, address);
        auto value = getTargetContextRegisterValueForDisassembly(program, address);
        if (normalized && normalized != address && value) {
            context.setFutureRegisterValue(normalized, value);
        }
        return normalized;
    }
};
}
