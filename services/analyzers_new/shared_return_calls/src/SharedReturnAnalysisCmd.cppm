/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 * http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: Translate the shared-return command without flattening its two
// passes. The first pass repairs incoming jumps to known function symbols; the
// optional second pass searches across neighboring functions while preserving
// Ghidra's cold-entry, conditional-flow, address-space, and fallthrough guards.
export module analyzers_new.SharedReturnAnalysisCmd;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.command;
import analyzers_new.analysis;
import analyzers_new.SetFlowOverrideCmd;
import analyzers_new.reference_types;
import analyzers_new.AssertException;

export namespace ghidra::app::cmd::analysis {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::symbol;
using ghidra::util::task::TaskMonitor;
using ghidra::util::exception::CancelledException;
using ghidra::util::exception::AssertException;
using ghidra::framework::cmd::BackgroundCommand;
using ghidra::app::plugin::core::analysis::AutoAnalysisManager;
using ghidra::app::cmd::disassemble::SetFlowOverrideCmd;

/// Repairs tail branches and discovers destination functions using the original
/// command's address-space-local neighboring-function cache. The input view is
/// borrowed until applyTo returns, matching the Java command's reference field.
class SharedReturnAnalysisCmd final : public BackgroundCommand<Program> {
    /// The destination-function notification set; it is not widened to memory.
    const AddressSetView& set;
    /// Enables the second cross-function jump scan, independently of pass one.
    bool assumeContiguousFunctions = false;
    /// Permits conditional references in the incoming-function pass and cache.
    bool considerConditionalBranches = false;

    /// Find a strictly earlier entry point within the same address space.
    /// @param program Program whose listing owns the functions.
    /// @param addr Exclusive upper bound for the search.
    /// @return The closest earlier function, or null when none exists.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    FunctionPtr getFunctionBefore(Program& program, const AddressPtr& addr) {
        auto& listing = program.getListing();
        auto prevFunctionIter = listing.getFunctions(getRangeBefore(program, addr), false);
        if (prevFunctionIter.hasNext()) {
            return prevFunctionIter.next();
        }
        return nullptr;
    }

    /// Build the inclusive same-space range strictly before an address.
    /// @param program Original API parameter; no program state is consulted.
    /// @param addr Exclusive upper bound, which must be a valid address.
    /// @return An empty set at the space minimum, otherwise [minimum,addr-1].
    /// @throws std::logic_error If the address-space invariant is violated.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    AddressSet getRangeBefore(Program& program, const AddressPtr& addr) {
        auto& space = addr->getAddressSpace();
        auto min = space.getMinAddress();
        if (addr->equals(min)) {
            return AddressSet();
        }
        try {
            return AddressSet(min, addr->subtractNoWrap(1));
        }
        catch (const AddressOverflowException& error) {
            // The preceding minimum check makes overflow an internal assertion.
            throw AssertException(std::current_exception());
        }
    }

    /// Find a strictly later entry point within the same address space.
    /// @param program Program whose listing owns the functions.
    /// @param addr Exclusive lower bound for the search.
    /// @return The closest later function, or null when none exists.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    FunctionPtr getFunctionAfter(Program& program, const AddressPtr& addr) {
        auto& listing = program.getListing();
        auto nextFunctionIter = listing.getFunctions(getRangeAfter(program, addr), true);
        if (nextFunctionIter.hasNext()) {
            return nextFunctionIter.next();
        }
        return nullptr;
    }

    /// Build the inclusive same-space range strictly after an address.
    /// @param program Original API parameter; no program state is consulted.
    /// @param addr Exclusive lower bound, which must be a valid address.
    /// @return An empty set at the space maximum, otherwise [addr+1,maximum].
    /// @throws std::logic_error If the address-space invariant is violated.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    AddressSet getRangeAfter(Program& program, const AddressPtr& addr) {
        auto& space = addr->getAddressSpace();
        auto max = space.getMaxAddress();
        if (addr->equals(max)) {
            return AddressSet();
        }
        try {
            return AddressSet(addr->addNoWrap(1), max);
        }
        catch (const AddressOverflowException& error) {
            throw AssertException(std::current_exception());
        }
    }

    /// Schedule a new destination function, or repair jumps to an existing one.
    /// @param program Program mutated through its analysis manager.
    /// @param entry Candidate destination entry point.
    /// @param monitor Cancellation monitor propagated into reference processing.
    /// @throws CancelledException When the monitored incoming-reference pass stops.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    void createFunction(Program& program, const AddressPtr& entry, TaskMonitor& monitor) {
        if (program.getFunctionManager().getFunctionAt(entry) != nullptr) {
            processFunctionJumpReferences(program, entry, monitor);
        }
        else {
            // A plausible present or future fallthrough suppresses speculative creation.
            if (checkIfCouldHaveFallThruTo(program, entry)) {
                return;
            }
            auto& analysisMgr = AutoAnalysisManager::getAnalysisManager(program);
            analysisMgr.createFunction(entry, false);
        }
    }

    /// Preserve the conservative future-fallthrough test used before creation.
    /// @param program Program containing the instruction and predecessor.
    /// @param location Candidate function entry.
    /// @return True for missing instructions, real fallthrough, or a terminator.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    bool checkIfCouldHaveFallThruTo(Program& program, const AddressPtr& location) {
        auto instr = program.getListing().getInstructionAt(location);
        if (instr == nullptr) {
            return true;
        }
        auto fallFrom = instr->getFallFrom();
        if (fallFrom != nullptr) {
            auto fallInstr = program.getListing().getInstructionContaining(fallFrom);
            if (fallInstr != nullptr && location->equals(fallInstr->getFallThrough())) {
                return true;
            }
        }
        if (&instr->getFlowType() == &RefType::TERMINATOR) {
            // Preserve singleton identity, rather than comparing numeric type IDs.
            return true;
        }
        return false;
    }

    /// Include the preceding function's entry through the notified function.
    /// @param functionSymbol Function symbol that supplies program and entry.
    /// @param jumpScanSet Mutable union of source locations to inspect.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    void checkAboveFunction(const SymbolPtr& functionSymbol, AddressSet& jumpScanSet) {
        auto& program = functionSymbol->getProgram();
        auto fnAddr = functionSymbol->getAddress();
        auto prevFunction = getFunctionBefore(program, fnAddr);
        if (prevFunction != nullptr) {
            jumpScanSet.addRange(prevFunction->getEntryPoint(), fnAddr);
            return;
        }
        jumpScanSet.addRange(fnAddr->getAddressSpace().getMinAddress(), fnAddr);
    }

    /// Include the area below a function while excluding a contiguous body.
    /// @param functionSymbol Function symbol whose object is the destination function.
    /// @param jumpScanSet Mutable source scan union; discontiguous bodies remain included.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    void checkBelowFunction(const SymbolPtr& functionSymbol, AddressSet& jumpScanSet) {
        auto function = functionSymbol->getObject();
        const auto& body = function->getBody();
        if (body.getNumAddressRanges() > 1) {
            jumpScanSet.add(body);
        }
        auto& program = functionSymbol->getProgram();
        auto fnAddr = functionSymbol->getAddress();
        auto nextFunction = getFunctionAfter(program, fnAddr);
        if (nextFunction != nullptr) {
            jumpScanSet.addRange(fnAddr, nextFunction->getEntryPoint()->subtract(1));
            if (body.getNumAddressRanges() <= 1) {
                jumpScanSet.deleteSet(body);
            }
            return;
        }
        jumpScanSet.addRange(fnAddr, fnAddr->getAddressSpace().getMaxAddress());
        if (body.getNumAddressRanges() <= 1) {
            jumpScanSet.deleteSet(body);
        }
    }

    /// Convert eligible incoming jumps after snapshotting references against mutation.
    /// @param program Program whose instruction overrides update the reference graph.
    /// @param entry Destination function entry.
    /// @param monitor Cancellation checked before examining every incoming jump.
    /// @throws CancelledException When cancellation is observed.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    void processFunctionJumpReferences(Program& program, const AddressPtr& entry, TaskMonitor& monitor) {
        // setFlowOverride may replace references, so never walk the live incoming iterator here.
        auto fnRefList = getJumpRefsToFunction(program, entry, monitor);
        if (!fnRefList) {
            return;
        }
        auto& funcMgr = program.getFunctionManager();
        for (const auto& ref : *fnRefList) {
            monitor.checkCancelled();
            auto instr = program.getListing().getInstructionAt(ref->getFromAddress());
            if (instr == nullptr) {
                continue;
            }
            auto checkRef = getSingleFlowReferenceFrom(instr);
            if (checkRef == nullptr) {
                continue;
            }
            auto refInstrAddr = instr->getMinAddress();
            if (funcMgr.getFunctionAt(refInstrAddr) != nullptr) {
                continue; // Entry-point jumps are thunk candidates handled elsewhere.
            }
            auto functionContaining = funcMgr.getFunctionContaining(refInstrAddr);
            if (functionContaining != nullptr && functionContaining->getEntryPoint()->equals(entry)) {
                continue; // A jump back to this function's own entry is internal flow.
            }
            if (checkRef->getToAddress()->equals(ref->getToAddress())) {
                if (instr->getFlowOverride() != FlowOverride::NONE) {
                    continue;
                }
                SetFlowOverrideCmd cmd(refInstrAddr, FlowOverride::CALL_RETURN);
                cmd.applyTo(program);
            }
        }
    }

    /// Snapshot incoming jump references in manager order, retaining Java null-empty distinction.
    /// @param program Program owning incoming references.
    /// @param entry Destination function address.
    /// @param monitor Cancellation checked once per incoming reference.
    /// @return Null optional until at least one accepted jump is found.
    /// @throws CancelledException When cancellation is observed.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    std::optional<std::vector<ReferencePtr>> getJumpRefsToFunction(Program& program,
        const AddressPtr& entry, TaskMonitor& monitor) {
        std::optional<std::vector<ReferencePtr>> fnRefList;
        auto referencesTo = program.getReferenceManager().getReferencesTo(entry);
        while (referencesTo.hasNext()) {
            monitor.checkCancelled();
            auto ref = referencesTo.next();
            if (!ref->getReferenceType().isJump()) {
                continue;
            }
            if (ref->getReferenceType().isConditional() && !considerConditionalBranches) {
                continue;
            }
            if (!fnRefList) {
                fnRefList.emplace();
            }
            fnRefList->push_back(ref);
        }
        return fnRefList;
    }

    /// Require exactly one memory-flow reference before modifying an instruction.
    /// @param instr Instruction whose references are read in stored order.
    /// @return Its sole memory-flow reference, or null for zero/multiple flows.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    ReferencePtr getSingleFlowReferenceFrom(const InstructionPtr& instr) {
        ReferencePtr ref;
        std::int32_t flowCnt = 0;
        for (const auto& refFrom : instr->getReferencesFrom()) {
            if (!refFrom->isMemoryReference() || !refFrom->getReferenceType().isFlow()) {
                continue;
            }
            if (++flowCnt > 1) {
                return nullptr;
            }
            ref = refFrom;
        }
        return ref;
    }

public:
    /// Retain the notified set and source options without changing either.
    /// @param set Destination-function notification view, alive through applyTo.
    /// @param assumeContiguousFunctions Enable cross-function gap scanning.
    /// @param considerConditionalBranches Permit conditional shared-return candidates.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    SharedReturnAnalysisCmd(const AddressSetView& set, bool assumeContiguousFunctions,
        bool considerConditionalBranches)
        : BackgroundCommand<Program>("Shared Return Analysis", false, true, false), set(set),
          assumeContiguousFunctions(assumeContiguousFunctions),
          considerConditionalBranches(considerConditionalBranches) {}

    using BackgroundCommand<Program>::applyTo;

    /// Execute the two original passes; cancellation is deliberately swallowed by this command.
    /// @param program Program whose functions and instruction overrides are updated.
    /// @param monitor Command-local cancellation monitor, distinct from the analyzer monitor.
    /// @return True even after CancelledException, matching the original command contract.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    bool applyTo(Program& program, TaskMonitor& monitor) override {
        try {
            auto& symbolTable = program.getSymbolTable();
            auto fnSymbols = symbolTable.getSymbols(set, SymbolType::FUNCTION, true);
            while (fnSymbols.hasNext()) {
                monitor.checkCancelled();
                auto s = fnSymbols.next();
                auto entry = s->getAddress();
                processFunctionJumpReferences(program, entry, monitor);
            }
            auto coldMap = program.getAddressSetPropertyMap(Program::COLD_ENTRY_MAP_NAME);
            std::vector<AddressPtr> conditionalJumpTargets;
            std::vector<AddressPtr> onlyUnconditionalJumpTargets;
            if (assumeContiguousFunctions) {
                AddressSet jumpScanSet;
                fnSymbols = symbolTable.getSymbols(set, SymbolType::FUNCTION, true);
                while (fnSymbols.hasNext()) {
                    monitor.checkCancelled();
                    auto s = fnSymbols.next();
                    checkAboveFunction(s, jumpScanSet);
                    checkBelowFunction(s, jumpScanSet);
                }
                AddressPtr functionAfterSrc;
                AddressPtr functionBeforeSrc;
                auto& refMgr = program.getReferenceManager();
                auto refSrcIter = refMgr.getReferenceSourceIterator(jumpScanSet, true);
                while (refSrcIter.hasNext()) {
                    monitor.checkCancelled();
                    auto srcAddr = refSrcIter.next();
                    const RefType* flow = nullptr;
                    AddressPtr destAddr;
                    for (const auto& ref : refMgr.getReferencesFrom(srcAddr)) {
                        const auto& refType = ref->getReferenceType();
                        if (refType.isFlow()) {
                            if (flow != nullptr) {
                                // Original breaks without clearing the first flow/destination.
                                break;
                            }
                            flow = &refType;
                            destAddr = ref->getToAddress();
                        }
                    }
                    if (destAddr == nullptr || flow == nullptr || !flow->isJump() ||
                        !flow->isUnConditional()) {
                        continue;
                    }
                    if (&srcAddr->getAddressSpace() != &destAddr->getAddressSpace()) {
                        continue;
                    }
                    if (coldMap != nullptr) {
                        if (coldMap->contains(destAddr)) {
                            continue;
                        }
                    }
                    if (!considerConditionalBranches) {
                        if (std::ranges::any_of(conditionalJumpTargets,
                            [&](const AddressPtr& target) { return target->equals(destAddr); })) {
                            continue;
                        }
                        if (!std::ranges::any_of(onlyUnconditionalJumpTargets,
                            [&](const AddressPtr& target) { return target->equals(destAddr); })) {
                            auto refIter = program.getReferenceManager().getReferencesTo(destAddr);
                            bool conditionalRef = false;
                            while (refIter.hasNext()) {
                                auto ref = refIter.next();
                                const auto& refType = ref->getReferenceType();
                                if (!refType.isFlow()) {
                                    continue;
                                }
                                if (refType.isConditional()) {
                                    conditionalRef = true;
                                    break;
                                }
                            }
                            if (conditionalRef) {
                                conditionalJumpTargets.push_back(destAddr);
                                continue;
                            }
                            onlyUnconditionalJumpTargets.push_back(destAddr);
                        }
                    }
                    // Sentinels are real Address objects; a space transition invalidates either cache.
                    if (functionAfterSrc != nullptr &&
                        &functionAfterSrc->getAddressSpace() != &srcAddr->getAddressSpace()) {
                        functionAfterSrc = nullptr;
                    }
                    if (functionBeforeSrc != nullptr &&
                        &functionBeforeSrc->getAddressSpace() != &srcAddr->getAddressSpace()) {
                        functionBeforeSrc = nullptr;
                    }
                    if (srcAddr->compareTo(destAddr) < 0) {
                        if (functionAfterSrc == Address::NO_ADDRESS) {
                            continue;
                        }
                        if (functionAfterSrc == nullptr || functionAfterSrc->compareTo(srcAddr) <= 0) {
                            auto nextFunction = getFunctionAfter(program, srcAddr);
                            if (nextFunction != nullptr) {
                                functionAfterSrc = nextFunction->getEntryPoint();
                            }
                            else {
                                functionAfterSrc = Address::NO_ADDRESS;
                                continue;
                            }
                        }
                        if (destAddr->compareTo(functionAfterSrc) >= 0) {
                            createFunction(program, destAddr, monitor);
                        }
                    }
                    else {
                        if (functionAfterSrc == nullptr) {
                            auto nextFunction = getFunctionAfter(program, srcAddr);
                            if (nextFunction != nullptr) {
                                functionAfterSrc = nextFunction->getEntryPoint();
                            }
                            else {
                                functionAfterSrc = Address::NO_ADDRESS;
                            }
                        }
                        if (functionBeforeSrc == Address::NO_ADDRESS) {
                            if (functionAfterSrc == Address::NO_ADDRESS) {
                                continue;
                            }
                            if (srcAddr->compareTo(functionAfterSrc) < 0) {
                                continue;
                            }
                            functionBeforeSrc = nullptr;
                            auto nextFunction = getFunctionAfter(program, srcAddr);
                            if (nextFunction != nullptr) {
                                functionAfterSrc = nextFunction->getEntryPoint();
                            }
                            else {
                                functionAfterSrc = Address::NO_ADDRESS;
                            }
                        }
                        if (functionBeforeSrc != nullptr &&
                            (functionAfterSrc == Address::NO_ADDRESS || srcAddr->compareTo(functionAfterSrc) < 0)) {
                            // The cached earlier function remains valid before the next entry.
                        }
                        else {
                            auto prevFunction = getFunctionBefore(program, srcAddr);
                            if (prevFunction != nullptr) {
                                functionBeforeSrc = prevFunction->getEntryPoint();
                            }
                            else {
                                functionBeforeSrc = Address::NO_ADDRESS;
                                continue;
                            }
                        }
                        if (destAddr->compareTo(functionBeforeSrc) < 0) {
                            createFunction(program, destAddr, monitor);
                        }
                    }
                }
            }
        }
        catch (const CancelledException&) {
            // Original background command reports success after cancellation.
        }
        return true;
    }
};
}
