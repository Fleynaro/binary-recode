/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *      http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: translate operand-reference analysis as the original sequence
// of target deduplication, computed-flow repair, table detection, subroutine
// validation, string/pointer creation and deferred code discovery. Its mutable
// options and newCodeFound yield state belong to the analyzer instance; listing,
// reference, datatype and command services own actual entity mutations.
export module analyzers_new.OperandReferenceAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.analyzer;
import analyzers_new.task;
import analyzers_new.MessageLog;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;
import analyzers_new.SourceType;
import analyzers_new.reference_types;
import analyzers_new.HelpLocation;
import analyzers_new.analysis;
import analyzers_new.FunctionAnalyzer;
import analyzers_new.AddressTable;
import analyzers_new.CreateFunctionCmd;
import analyzers_new.CreateThunkFunctionCmd;
import analyzers_new.DisassembleCommand;
import analyzers_new.Disassembler;
import analyzers_new.PseudoDisassembler;
import analyzers_new.CreateDataCmd;
import analyzers_new.CreateStringCmd;
import analyzers_new.CompoundBackgroundCommand;
import analyzers_new.StringDataTypes;
import analyzers_new.PcodeOp;

export namespace ghidra::app::plugin::core::analysis {
using namespace ghidra::app::services;
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::mem;
using namespace ghidra::program::model::lang;
using namespace ghidra::program::model::pcode;
using namespace ghidra::program::model::symbol;
using ghidra::app::plugin::core::function::FunctionAnalyzer;
using ghidra::app::plugin::core::disassembler::AddressTable;
using ghidra::app::cmd::function::CreateFunctionCmd;
using ghidra::app::cmd::function::CreateThunkFunctionCmd;
using ghidra::app::cmd::disassemble::DisassembleCommand;
using ghidra::app::cmd::data::CreateDataCmd;
using ghidra::app::cmd::data::CreateStringCmd;
using ghidra::app::util::PseudoDisassembler;
using ghidra::program::disassemble::Disassembler;
using ghidra::app::util::importer::MessageLog;
using ghidra::framework::options::Options;
using ghidra::framework::cmd::CompoundBackgroundCommand;
using ghidra::util::task::TaskMonitor;

/// Instruction-reference analyzer; DataOperandReferenceAnalyzer changes only registration and a hook.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
class OperandReferenceAnalyzer : public AbstractAnalyzer {
    /// Normal instruction-triggered analyzer registration name.
    static constexpr std::string_view NAME = "Reference";
    /// Original analyzer explanation.
    static constexpr std::string_view DESCRIPTION = "Analyzes data referenced by instructions.";
    /// Enable referenced ASCII-string discovery.
    static constexpr std::string_view OPTION_NAME_ASCII = "Ascii String References";
    /// Enable referenced English-range Unicode strings.
    static constexpr std::string_view OPTION_NAME_UNICODE = "Unicode String References";
    /// Pad string length to processor alignment, without validating padding bytes upstream.
    static constexpr std::string_view OPTION_NAME_ALIGN_STRINGS = "Align End of Strings";
    /// Minimum accepted non-null ASCII character count.
    static constexpr std::string_view OPTION_NAME_MIN_STRING_LENGTH = "Minimum String Length";
    /// Enable referenced pointer creation.
    static constexpr std::string_view OPTION_NAME_POINTER = "References to Pointers";
    /// Restrict pointer creation using relocation information.
    static constexpr std::string_view OPTION_NAME_RELOCATION_GUIDE = "Relocation Table Guide";
    /// Enable code-discovery checks, despite this historical option's function-oriented name.
    static constexpr std::string_view OPTION_NAME_SUBROUTINE = "Subroutine References";
    /// Enable address-table creation.
    static constexpr std::string_view OPTION_NAME_ADDRESS_TABLE = "Create Address Tables";
    /// Enable computed switch-table discovery.
    static constexpr std::string_view OPTION_NAME_SWITCH = "Switch Table References";
    /// Pointer/table alignment option.
    static constexpr std::string_view OPTION_NAME_SWITCH_ALIGNMENT = "Address Table Alignment";
    /// Probability-derived minimum pointer run.
    static constexpr std::string_view OPTION_NAME_MINIMUM_TABLE_SIZE = "Address Table Minimum Size";
    /// Pseudo-disassembler execution-permission setting.
    static constexpr std::string_view OPTION_NAME_RESPECT_EXECUTE_FLAG = "Respect Execute Flag";
    /// Preliminary extraction threshold, separate from the effective creation threshold.
    static constexpr std::int32_t MINIMUM_POTENTIAL_TABLE_SIZE = 3;
    /// Original progress notification interval.
    static constexpr std::int32_t NOTIFICATION_INTERVAL = 256;
    /// Maximum backward pointer-table probes.
    static constexpr std::int32_t MAX_NEG_ENTRIES = 32;
    /// Effective ASCII discovery option.
    bool asciiEnabled = true;
    /// Effective Unicode discovery option.
    bool unicodeEnabled = true;
    /// Effective optional string-padding policy.
    bool alignStringsEnabled = false;
    /// Effective ASCII minimum character length.
    std::int32_t minStringLength = 5;
    /// Effective referenced-pointer option, possibly disabled by processor capability checks.
    bool pointerEnabled = true;
    /// Effective relocation-guidance option.
    bool relocationGuideEnabled = true;
    /// Effective referenced-code discovery option.
    bool subroutinesEnabled = true;
    /// Effective address-table option, initialized from executable format by getDefaultEnablement.
    bool addressTablesEnabled = true;
    /// Lazily computed consecutive-pointer threshold.
    std::int32_t minimumAddressTableSize = -1;
    /// Switch-table recognition is off by default in the original.
    bool switchTableEnabled = false;
    /// Effective pointer/table alignment.
    std::int32_t switchTableAlignment = 1;
    /// Invocation-local yield flag retained as original instance state.
    bool newCodeFound = false;
    /// Cached instruction alignment for string-padding behavior.
    std::int32_t processorAlignment = 1;
    /// Effective execute-permission policy for pseudo-disassembly.
    bool respectExecuteFlags = true;

public:
    /// Register the normal instruction-reference analyzer.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    OperandReferenceAnalyzer() : OperandReferenceAnalyzer(std::string(NAME), std::string(DESCRIPTION), AnalyzerType::INSTRUCTION_ANALYZER) {}

    /// Register a companion analyzer while preserving inherited reference-analysis behavior.
    /// @param name Original displayed/persisted analyzer name.
    /// @param description Original registration description.
    /// @param analyzerType Original notification category.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    OperandReferenceAnalyzer(std::string name, std::string description, AnalyzerType const& analyzerType)
        : AbstractAnalyzer(std::move(name), std::move(description), analyzerType) {
        setPriority(AnalysisPriority::REFERENCE_ANALYSIS);
    }

    /// Preserve processor-specific option suppression and the original address-width gate.
    /// @param program Supplies default address-space kind and processor identity.
    /// @return True for default spaces wider than sixteen bits.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool canAnalyze(Program& program) override {
        auto& defaultAddressSpace = program.getAddressFactory().getDefaultAddressSpace();
        if (dynamic_cast<SegmentedAddressSpace*>(&defaultAddressSpace)) {
            pointerEnabled = false;
            addressTablesEnabled = false;
        }
        auto isArm = program.getLanguage().getProcessor().equals(Processor::findOrPossiblyCreateProcessor("ARM"));
        if (isArm) {
            pointerEnabled = false;
            addressTablesEnabled = false;
        }
        auto bitSize = defaultAddressSpace.getSize();
        return bitSize > 16;
    }

    /// Compute the lazy threshold and retain the duplicated source guard around PE defaults.
    /// @param program Supplies executable format and pointer probability inputs.
    /// @return True, while updating default address-table enablement for PE programs.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool getDefaultEnablement(Program& program) override {
        if (minimumAddressTableSize == -1) {
            calculateMinimumAddressTableSize(program);
        }
        addressTablesEnabled = program.getExecutableFormat() == "Portable Executable (PE)";
        if (minimumAddressTableSize == -1) {
            calculateMinimumAddressTableSize(program);
        }
        return true;
    }

private:
    /// Derive and clamp the original independent-random-pointer threshold.
    /// @param program Supplies non-overlay mapped bytes and compiler pointer size.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    void calculateMinimumAddressTableSize(Program& program) {
        minimumAddressTableSize = AddressTable::getThresholdRunOfValidPointers(program, AddressTable::BILLION_CASES);
        if (minimumAddressTableSize < 2) {
            minimumAddressTableSize = 2;
        }
    }

public:
    /// Run target classification and defer remaining work when switch discovery yields new code.
    /// @param program Program receiving listing/reference/context/bookmark mutations.
    /// @param set Newly defined instruction/data addresses, depending on registration.
    /// @param monitor Original progress/cancellation monitor; checked exceptions propagate.
    /// @param log Receives the original all-key-options-disabled diagnostic.
    /// @return False only for the original disabled-configuration rejection, otherwise true.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool added(Program& program, AddressSetView const& set, TaskMonitor& monitor, MessageLog& log) override {
        auto& mgr = AutoAnalysisManager::getAnalysisManager(program);
        if (!asciiEnabled && !unicodeEnabled && !subroutinesEnabled) {
            std::string message = "ASCII, Unicode, and Subroutines are all disabled.";
            log.appendMsg(getName(), message);
            log.setStatus(message);
            return false;
        }
        processorAlignment = program.getLanguage().getInstructionAlignment();
        newCodeFound = false;
        std::int32_t count = NOTIFICATION_INTERVAL;
        auto initial_count = set.getNumAddresses();
        monitor.initialize(initial_count);
        AddressSet leftSet(set);
        auto& listing = program.getListing();
        auto& memory = program.getMemory();
        auto executeSet = getExecuteSet(memory);
        if (!respectExecuteFlags) {
            executeSet.reset();
        }
        AddressSet ignoreNewPointers;
        auto iter = program.getReferenceManager().getReferenceSourceIterator(set, true);
        PseudoDisassembler pdis(program);
        pdis.setRespectExecuteFlag(respectExecuteFlags);
        monitor.setMessage("Analyze Operand References " + (set.getMinAddress() ? set.getMinAddress()->toString() : "null"));
        AddressSet disTargets;
        AddressSet foundCodeBookmarkLocations;
        AddressSet doneSubTest;
        AddressSet checkedTargets;
        while (iter.hasNext() && !newCodeFound) {
            monitor.checkCancelled();
            auto addr = iter.next();
            ++count;
            if (count > NOTIFICATION_INTERVAL) {
                leftSet.deleteRange(leftSet.getMinAddress(), addr);
                monitor.setProgress(initial_count - leftSet.getNumAddresses());
                monitor.setMessage("Analyze OpRefs : " + addr->toString());
                count = 0;
            }
            if (ignoreNewPointers.contains(addr)) {
                continue;
            }
            auto cu = listing.getCodeUnitContaining(addr);
            if (!cu) {
                continue;
            }
            auto memRefs = cu->getReferencesFrom();
            ignoreNewPointers.addRange(cu->getMinAddress(), cu->getMaxAddress());
            for (std::size_t m = 0; m < memRefs.size() && !monitor.isCancelled(); ++m) {
                auto reference = memRefs[m];
                auto target = reference->getToAddress();
                auto const& memRefType = reference->getReferenceType();
                if (memRefType.isFlow() && !memRefType.isIndirect() && !std::dynamic_pointer_cast<Data>(cu)) {
                    if (memRefType.isCall() && memRefType.isComputed()) {
                        auto func = listing.getFunctionAt(target);
                        if (!func) {
                            auto anal = std::make_shared<FunctionAnalyzer>();
                            AddressSet funcSet(reference->getFromAddress());
                            mgr.scheduleOneTimeAnalysis(anal, funcSet);
                        }
                    }
                    if (memRefType.isJump()) {
                        checkForExternalJump(program, reference, monitor);
                    }
                    auto instr = std::dynamic_pointer_cast<Instruction>(cu);
                    if (memRefType.isComputed() && memRefs.size() <= 2) {
                        // Java compares these singleton reference-type objects by identity.
                        if (memRefType.isCall() && std::addressof(instr->getFlowType()) !=
                            static_cast<RefType const*>(std::addressof(RefType::COMPUTED_CALL_TERMINATOR))) {
                            continue;
                        }
                        auto& funcMgr = program.getFunctionManager();
                        auto func = funcMgr.getFunctionContaining(reference->getFromAddress());
                        if (func) {
                            if (!func->isThunk() && CreateThunkFunctionCmd::isThunk(program, func)) {
                                CreateFunctionCmd createFunctionCmd(nullptr, func->getEntryPoint(), nullptr, SourceType::ANALYSIS, false, true);
                                if (createFunctionCmd.applyTo(program, TaskMonitor::DUMMY)) {
                                    auto& amgr = AutoAnalysisManager::getAnalysisManager(program);
                                    amgr.functionDefined(AddressSet(func->getEntryPoint(), func->getEntryPoint()));
                                    checkedTargets.deleteRange(target, target);
                                }
                            }
                        }
                    }
                    continue;
                }
                if (checkedTargets.contains(target)) {
                    continue;
                }
                checkedTargets.add(target);
                if (!reference->isMemoryReference()) {
                    continue;
                }
                if (!memory.contains(target)) {
                    continue;
                }
                if (ignoreNewPointers.contains(target)) {
                    continue;
                }
                bool stuffDefined = false;
                bool isUndefinedStuff = false;
                auto data = listing.getDefinedDataContaining(target);
                if (data) {
                    auto dt = data->getDataType();
                    stuffDefined = true;
                    if (!(std::dynamic_pointer_cast<StringDataType>(dt) || data->isPointer())) {
                        if (Undefined::isUndefined(dt)) {
                            isUndefinedStuff = true;
                        }
                        else {
                            continue;
                        }
                    }
                }
                else {
                    auto targetInstr = listing.getInstructionContaining(target);
                    if (targetInstr) {
                        doneSubTest.addRange(targetInstr->getMinAddress(), targetInstr->getMaxAddress());
                        if (auto sourceInstr = std::dynamic_pointer_cast<Instruction>(cu)) {
                            if (!sourceInstr->getFlowType().isComputed()) {
                                if (shouldBeValidFunction(program, targetInstr)) {
                                    disTargets.addRange(target, target);
                                }
                                continue;
                            }
                        }
                        else {
                            if (shouldBeValidFunction(program, targetInstr)) {
                                disTargets.addRange(target, target);
                            }
                            continue;
                        }
                    }
                }
                auto instr = std::dynamic_pointer_cast<Instruction>(cu);
                if (instr) {
                    auto table = getAddressTable(program, instr, reference->getOperandIndex(), target, monitor);
                    if (table) {
                        if (table->getNumberAddressEntries() >= minimumAddressTableSize) {
                            createFlowTable(program, instr, reference->getOperandIndex(), table, monitor);
                            if (newCodeFound) {
                                leftSet = AddressSet(set);
                                leftSet.deleteRange(leftSet.getMinAddress(), addr);
                                leftSet.addRange(addr, addr);
                                break;
                            }
                            continue;
                        }
                    }
                }
                if (subroutinesEnabled && !isUndefinedStuff && !doneSubTest.contains(target)) {
                    auto const& refType = reference->getReferenceType();
                    if (!(refType.isRead() || refType.isWrite() || hasDataAccessReferences(program, target))) {
                        if (instr && (instr->getFlowType().isJump() || instr->getFlowType().isCall())) {
                            continue;
                        }
                        if (!instr || !isUsedForCalculation(instr, target)) {
                            auto fromAddress = reference->getFromAddress();
                            if (!executeSet || executeSet->contains(target) || isFunctionPointer(listing, fromAddress)) {
                                doneSubTest.addRange(target, target);
                                auto sym = program.getSymbolTable().getSymbol(reference);
                                if (pdis.isValidSubroutine(target, !instr)) {
                                    if (instr) {
                                        foundCodeBookmarkLocations.addRange(target, target);
                                    }
                                    if (!sym || !sym->getName().starts_with("AddrTable")) {
                                        disTargets.addRange(target, target);
                                    }
                                }
                            }
                        }
                    }
                }
                if (stuffDefined && !isUndefinedStuff) {
                    continue;
                }
                if (asciiEnabled && checkForAscii(program, pdis, target)) {
                    continue;
                }
                if (unicodeEnabled && checkForUnicode(program, pdis, target)) {
                    continue;
                }
                if (pointerEnabled && !disTargets.contains(target) && checkForPointer(program, pdis, target, true)) {
                    data = program.getListing().getDefinedDataAt(target);
                    if (data && data->isPointer()) {
                        auto ptrAddr = data->getAddress(0);
                        ignoreNewPointers.addRange(ptrAddr, ptrAddr);
                    }
                    continue;
                }
            }
        }
        auto aiter = disTargets.getAddresses(true);
        AddressSet throwOutSet;
        AddressSet doneDisSet;
        while (aiter.hasNext()) {
            auto addr = aiter.next();
            auto data = program.getListing().getDataContaining(addr);
            if (data) {
                if (data->isDefined()) {
                    throwOutSet.add(addr);
                }
                continue;
            }
            auto instr = program.getListing().getInstructionContaining(addr);
            if (instr) {
                doneDisSet.add(addr);
            }
        }
        disTargets = disTargets.subtract(throwOutSet);
        if (!disTargets.isEmpty()) {
            auto doDisTargets = disTargets.subtract(doneDisSet);
            if (!doDisTargets.isEmpty()) {
                auto cmd = createDisassemblyCommandsForAddress(program, doDisTargets);
                mgr.schedule(cmd, AnalysisPriority::REFERENCE_ANALYSIS.after().after().priority());
            }
            createFunctions(program, disTargets);
            foundCodeBookmarkLocations = foundCodeBookmarkLocations.subtract(throwOutSet);
            auto foundIter = foundCodeBookmarkLocations.getAddresses(true);
            while (foundIter.hasNext()) {
                auto target = foundIter.next();
                program.getBookmarkManager().setBookmark(target, BookmarkType::ANALYSIS,
                    "Found Code", "Found code from operand reference");
            }
        }
        if (newCodeFound && !leftSet.isEmpty()) {
            mgr.scheduleOneTimeAnalysis(shared_from_this(), leftSet);
        }
        return true;
    }

private:
    /// Build one context-specific disassembly command per normalized aligned undefined target.
    /// @param program Supplies instruction alignment, target normalization and listing.
    /// @param locations Code-discovery target set.
    /// @return Compound command retaining the original target ordering and title.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    std::shared_ptr<CompoundBackgroundCommand<Program>> createDisassemblyCommandsForAddress(Program& program, AddressSet const& locations) {
        auto backCmd = std::make_shared<CompoundBackgroundCommand<Program>>("Subroutine References", false, true);
        auto& listing = program.getListing();
        auto align = program.getLanguage().getInstructionAlignment();
        auto iter = locations.getAddresses(true);
        while (iter.hasNext()) {
            auto addr = iter.next();
            auto targetAddr = PseudoDisassembler::getNormalizedDisassemblyAddress(program, addr);
            if (targetAddr->getOffset() % align != 0) {
                continue;
            }
            if (!listing.getUndefinedDataAt(targetAddr)) {
                continue;
            }
            auto disassembleCmd = std::make_shared<DisassembleCommand>(addr, nullptr, true);
            auto rval = PseudoDisassembler::getTargetContextRegisterValueForDisassembly(program, addr);
            disassembleCmd->setInitialContext(rval);
            backCmd->add(disassembleCmd);
        }
        return backCmd;
    }

    /// Detect any incoming read/write reference before treating a target as code.
    /// @param program Supplies incoming-reference iteration.
    /// @param target Candidate code address.
    /// @return True if any incoming reference reads or writes its destination.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool hasDataAccessReferences(Program& program, AddressPtr const& target) {
        auto referencesTo = program.getReferenceManager().getReferencesTo(target);
        while (referencesTo.hasNext()) {
            auto reference = referencesTo.next();
            auto const& referenceType = reference->getReferenceType();
            if (referenceType.isRead() || referenceType.isWrite()) {
                return true;
            }
        }
        return false;
    }

    /// Convert manufactured external-block jumps into nonreturning calls and ensure a function exists.
    /// @param program Receives flow override, error-bookmark removal and optional function creation.
    /// @param reference Jump reference under consideration.
    /// @param monitor Cancellation monitor for bookmark removal.
    /// @return True when the target lies in a manufactured EXTERNAL block.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool checkForExternalJump(Program& program, ReferencePtr const& reference, TaskMonitor& monitor) {
        auto toAddr = reference->getToAddress();
        if (!program.getMemory().isExternalBlockAddress(toAddr)) {
            return false;
        }
        auto fromAddr = reference->getFromAddress();
        auto instr = program.getListing().getInstructionAt(fromAddr);
        if (instr && instr->getFlowType().isJump()) {
            instr->setFlowOverride(FlowOverride::CALL_RETURN);
            AddressSet set(toAddr);
            program.getBookmarkManager().removeBookmarks(set, BookmarkType::ERROR, Disassembler::ERROR_BOOKMARK_CATEGORY, monitor);
        }
        auto func = program.getFunctionManager().getFunctionAt(toAddr);
        if (!func) {
            CreateFunctionCmd createFuncCmd(nullptr, toAddr, AddressSet(toAddr, toAddr), SourceType::ANALYSIS);
            createFuncCmd.applyTo(program, TaskMonitor::DUMMY);
        }
        return true;
    }

protected:
    /// Preserve the original intentionally empty pointed-code function-creation hook.
    /// @param program Program containing the discovered code, unused by the active Java body.
    /// @param functionStarts Candidate starts; the original only contains commented-out scheduling.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    virtual void createFunctions(Program& program, AddressSet const& functionStarts) {
        // Original policy: do not create functions solely from pointers to plausible code.
    }

private:
    /// Recognize already disassembled targets having no function, flow or data-access evidence.
    /// @param program Supplies functions and incoming references.
    /// @param targetInstr Existing target instruction.
    /// @return True only when all original exclusions are absent.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool shouldBeValidFunction(Program& program, InstructionPtr const& targetInstr) {
        auto func = program.getFunctionManager().getFunctionContaining(targetInstr->getMinAddress());
        if (func) {
            return false;
        }
        auto refs = program.getReferenceManager().getReferencesTo(targetInstr->getMinAddress());
        while (refs.hasNext()) {
            auto ref = refs.next();
            auto const& refType = ref->getReferenceType();
            if (refType.isFlow()) {
                return false;
            }
            if (refType.isRead() || refType.isWrite()) {
                return false;
            }
        }
        return true;
    }

    /// Follow COPY chains of a constant target and reject arithmetic/load/store usage.
    /// @param instr Source instruction whose original p-code is examined in order.
    /// @param targetValue Referenced target represented as an unsigned address offset.
    /// @return True for the original calculation or indirect memory-access conditions.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool isUsedForCalculation(InstructionPtr const& instr, AddressPtr const& targetValue) {
        auto pcode = instr->getPcode();
        VarnodePtr target;
        for (auto const& element : pcode) {
            auto op = element->getOpcode();
            switch (op) {
            case PcodeOp::LOAD:
            case PcodeOp::STORE:
                if (element->getInput(1)->equals(target)) {
                    return true;
                }
                break;
            }
            auto inputs = element->getInputs();
            for (auto const& input : inputs) {
                if ((target && target->equals(input)) || (input->isConstant() && input->getOffset() == targetValue->getUnsignedOffset())) {
                    if (op == PcodeOp::LOAD || op == PcodeOp::STORE) {
                        continue;
                    }
                    if (op != PcodeOp::COPY) {
                        return true;
                    }
                    auto pt = element->getOutput();
                    if (pt) {
                        target = pt;
                    }
                }
            }
        }
        return false;
    }

    /// Recognize typed pointers to function definitions in composite data.
    /// @param listing Supplies the containing data and primitive component.
    /// @param fromAddress Source byte within the containing data.
    /// @return True only for Pointer whose pointed datatype is FunctionDefinition.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool isFunctionPointer(Listing& listing, AddressPtr const& fromAddress) {
        auto fromData = listing.getDataContaining(fromAddress);
        if (fromData) {
            auto offset = static_cast<std::int32_t>(fromAddress->subtract(fromData->getAddress()));
            auto primitiveAt = fromData->getPrimitiveAt(offset);
            auto dataType3 = primitiveAt->getDataType();
            if (auto pointer = std::dynamic_pointer_cast<Pointer>(dataType3)) {
                auto pointerDataType = pointer->getDataType();
                if (std::dynamic_pointer_cast<FunctionDefinition>(pointerDataType)) {
                    return true;
                }
            }
        }
        return false;
    }

    /// Gather executable ranges or Java null when no execute restriction exists.
    /// @param memory Supplies blocks in memory order.
    /// @return Present execute set or absent when every block is non-executable.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    std::optional<AddressSet> getExecuteSet(Memory& memory) {
        AddressSet set;
        auto blocks = memory.getBlocks();
        for (auto const& block : blocks) {
            if (block->isExecute()) {
                set.addRange(block->getStart(), block->getEnd());
            }
        }
        return set.isEmpty() ? std::nullopt : std::optional<AddressSet>(std::move(set));
    }

    /// Extract direct or negative-indexed tables using the source's operand and flow restrictions.
    /// @param program Supplies target definitions, references and pointer extraction services.
    /// @param instr Source instruction.
    /// @param opIndex Reference operand index.
    /// @param target Initial target/table address.
    /// @param monitor Cancellation monitor for pointer extraction.
    /// @return Accepted table or null for original rejection conditions.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    std::shared_ptr<AddressTable> getAddressTable(Program& program, InstructionPtr const& instr,
        std::int32_t opIndex, AddressPtr const& target, TaskMonitor& monitor) {
        auto const& ftype = instr->getFlowType();
        if ((ftype.isJump() || ftype.isCall()) && ftype.isComputed()) {
            if (instr->getNumOperands() == 1 && instr->getAddress(0)) {
                return nullptr;
            }
        }
        auto table = AddressTable::getEntry(program, target, monitor, true, MINIMUM_POTENTIAL_TABLE_SIZE,
            switchTableAlignment, 0, AddressTable::MINIMUM_SAFE_ADDRESS, relocationGuideEnabled);
        if (table) {
            auto refs = instr->getOperandReferences(opIndex);
            for (auto const& ref : refs) {
                if (ref->isOffsetReference()) {
                    auto oref = std::dynamic_pointer_cast<OffsetReference>(ref);
                    if (oref->getOffset() < -4) {
                        table->setNegativeTable(true);
                    }
                }
            }
            return table;
        }
        if (!switchTableEnabled || !((ftype.isJump() || ftype.isCall()) && ftype.isComputed())) {
            return nullptr;
        }
        auto opObjects = instr->getOpObjects(opIndex);
        std::int64_t entryLen = 0;
        for (auto const& opObject : opObjects) {
            if (auto scalarObject = std::get_if<ghidra::program::model::scalar::Scalar>(&opObject)) {
                auto value = scalarObject->getUnsignedValue();
                if (value == 4 || value == 2 || value == 8) {
                    entryLen = value;
                    break;
                }
            }
        }
        if (entryLen == 0) {
            return nullptr;
        }
        std::shared_ptr<AddressTable> lastGoodTable;
        AddressPtr negAddr;
        std::int32_t i;
        for (i = 0; i < MAX_NEG_ENTRIES; ++i) {
            try {
                negAddr = target->subtractNoWrap((i + 3) * entryLen);
            }
            catch (AddressOverflowException const&) {
                break;
            }
            if (program.getListing().getInstructionContaining(negAddr)) {
                break;
            }
            auto negTable = AddressTable::getEntry(program, negAddr, monitor, false, 3,
                switchTableAlignment, 0, AddressTable::MINIMUM_SAFE_ADDRESS, relocationGuideEnabled);
            if (!negTable) {
                break;
            }
            lastGoodTable = negTable;
            negTable->setNegativeTable(true);
        }
        if (i == MAX_NEG_ENTRIES) {
            return nullptr;
        }
        if (lastGoodTable) {
            instr->removeOperandReference(opIndex, target);
            program.getReferenceManager().addOffsetMemReference(instr->getMinAddress(), lastGoodTable->getTopAddress(),
                false, -((i + 3) * entryLen), RefType::DATA, SourceType::ANALYSIS, opIndex);
        }
        return lastGoodTable;
    }

    /// Apply switch and ordinary address-table creation according to independent option gates.
    /// @param program Receives table data and any newly discovered code.
    /// @param instr Source instruction.
    /// @param opindex Source operand index.
    /// @param table Extracted table descriptor.
    /// @param monitor Monitor forwarded to switch-table processing.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    void createFlowTable(Program& program, InstructionPtr const& instr, std::int32_t opindex,
        std::shared_ptr<AddressTable> const& table, TaskMonitor& monitor) {
        auto const& ftype = instr->getFlowType();
        if (ftype.isJump() || ftype.isCall()) {
            if (!switchTableEnabled) {
                return;
            }
            newCodeFound |= table->createSwitchTable(program, instr, opindex, true, monitor);
        }
        if (!addressTablesEnabled) {
            return;
        }
        if (clearAllUndefined(program, table->getTopAddress(), table->getByteLength())) {
            table->makeTable(program, 0, table->getNumberAddressEntries(), false);
        }
    }

    /// Recognize and define referenced ASCII bytes using the original overlap special case.
    /// @param program Supplies memory, reference boundaries and listing mutation.
    /// @param pdis Original pseudo-disassembler argument retained for the source's false helper.
    /// @param target Candidate string address.
    /// @return True for accepted candidates, including some cases where no string is created upstream.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool checkForAscii(Program& program, PseudoDisassembler& pdis, AddressPtr const& target) {
        auto asciiLen = checkAnsiString(program.getMemory(), target);
        if (asciiLen > 0) {
            if (desiredDataMemoryContainsReference(program, target, asciiLen)) {
                if (asciiLen > 4) {
                    return true;
                }
                return false;
            }
            if (!isValidInstruction(pdis, target)) {
                if (clearAllUndefined(program, target, asciiLen)) {
                    CreateStringCmd cmd(target, asciiLen, false);
                    cmd.applyTo(program);
                }
            }
            return true;
        }
        return false;
    }

    /// Recognize and define referenced Unicode using original character-versus-byte arguments.
    /// @param program Supplies memory, references and listing mutation.
    /// @param pdis Original validation-helper argument.
    /// @param target Candidate Unicode start.
    /// @return True for a recognized candidate even when a definition cannot be created.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool checkForUnicode(Program& program, PseudoDisassembler& pdis, AddressPtr const& target) {
        auto uniLen = checkUnicodeString(program.getMemory(), target);
        if (uniLen > 0) {
            if (desiredDataMemoryContainsReference(program, target, uniLen)) {
                return false;
            }
            if (!isValidInstruction(pdis, target)) {
                if (clearAllUndefined(program, target, uniLen)) {
                    CreateStringCmd cmd(target, 2 * (uniLen + 1), true);
                    cmd.applyTo(program);
                }
            }
            return true;
        }
        return false;
    }

    /// Clear typed-undefined data only when every overlapping code unit is undefined data.
    /// @param program Supplies the listing and receives a clearCodeUnits mutation when needed.
    /// @param start First desired byte.
    /// @param lenBytes Requested positive byte count.
    /// @return True if the requested bytes were already undefined or were safely cleared.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool clearAllUndefined(Program& program, AddressPtr const& start, std::int32_t lenBytes) {
        if (lenBytes < 1) {
            return false;
        }
        AddressSet set(start, start->add(lenBytes - 1));
        if (program.getListing().isUndefined(set.getMinAddress(), set.getMaxAddress())) {
            return true;
        }
        auto iter = program.getListing().getCodeUnits(set, true);
        while (iter.hasNext()) {
            auto codeUnit = iter.next();
            auto data = std::dynamic_pointer_cast<Data>(codeUnit);
            if (!data) {
                return false;
            }
            auto dt = data->getDataType();
            if (!Undefined::isUndefined(dt)) {
                return false;
            }
        }
        program.getListing().clearCodeUnits(set.getMinAddress(), set.getMaxAddress(), false);
        return true;
    }

    /// Detect the next destination strictly inside proposed data, within the same address space.
    /// @param program Supplies ordered reference-destination iteration.
    /// @param rangeStartAddress First desired byte; a reference at the start is permitted.
    /// @param rangeLength Exclusive distance bound for overlap rejection.
    /// @return True when the next same-space reference lies within the desired range.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool desiredDataMemoryContainsReference(Program& program, AddressPtr const& rangeStartAddress, std::int32_t rangeLength) {
        AddressPtr nextAddress;
        try {
            nextAddress = rangeStartAddress->add(1);
        }
        catch (AddressOutOfBoundsException const&) {
            return false;
        }
        auto iterator = program.getReferenceManager().getReferenceDestinationIterator(nextAddress, true);
        auto referenceAddress = iterator.next();
        if (!referenceAddress) {
            return false;
        }
        auto& targetSpace = rangeStartAddress->getAddressSpace();
        auto& nextSpace = referenceAddress->getAddressSpace();
        if (!targetSpace.equals(nextSpace)) {
            return false;
        }
        auto distance = referenceAddress->subtract(rangeStartAddress);
        return distance < rangeLength;
    }

    /// Validate an address-sized pointer and optionally define it through the original command.
    /// @param program Supplies pointer decoding, symbols, references and target code/function state.
    /// @param pdis Original unused pseudo-disassembler argument.
    /// @param target Pointer-storage address.
    /// @param doit Whether an accepted pointer should be materialized.
    /// @return True for an accepted pointer even if its original insertion command cannot define it.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool checkForPointer(Program& program, PseudoDisassembler& pdis, AddressPtr const& target, bool doit) {
        try {
            if (relocationGuideEnabled && !isValidRelocationAddress(program, target)) {
                return false;
            }
            auto& memory = program.getMemory();
            DumbMemBufferImpl buffer(memory, target);
            auto testAddr = PointerDataType::getAddressValue(buffer, program.getDefaultPointerSize(), target->getAddressSpace());
            if (!testAddr || (testAddr->getOffset() >= 0 && testAddr->getOffset() < 4096L)) {
                return false;
            }
            if (testAddr->getOffset() % switchTableAlignment != 0) {
                return false;
            }
            if (!memory.contains(testAddr)) {
                auto symbol = program.getSymbolTable().getPrimarySymbol(testAddr);
                if (!symbol || symbol->getSource() == SourceType::DEFAULT) {
                    return false;
                }
            }
            if (desiredDataMemoryContainsReference(program, target, target->getPointerSize())) {
                return false;
            }
            auto cu = program.getListing().getCodeUnitContaining(testAddr);
            if (cu && !cu->getMinAddress()->equals(testAddr)) {
                return false;
            }
            if (auto instr = std::dynamic_pointer_cast<Instruction>(cu)) {
                if (instr->isInDelaySlot()) {
                    return false;
                }
                auto fallFrom = instr->getFallFrom();
                if (fallFrom) {
                    if (!program.getFunctionManager().getFunctionAt(instr->getMinAddress())) {
                        return false;
                    }
                }
                else {
                    auto func = program.getFunctionManager().getFunctionContaining(testAddr);
                    if (func && !func->getEntryPoint()->equals(testAddr)) {
                        return false;
                    }
                }
            }
            if (doit && clearAllUndefined(program, target, program.getDefaultPointerSize())) {
                auto adt = program.getDataTypeManager().addDataType(std::make_shared<PointerDataType>(), nullptr);
                CreateDataCmd cmd(target, adt);
                cmd.applyTo(program);
            }
            return true;
        }
        catch (AddressOutOfBoundsException const&) {
            return false;
        }
    }

    /// Apply the original relocation guidance policy to one pointer-storage address.
    /// @param program Supplies relocation table and relocatability.
    /// @param target Pointer-storage address.
    /// @return False only when a nonempty applicable table lacks the address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool isValidRelocationAddress(Program& program, AddressPtr const& target) {
        auto& relocationTable = program.getRelocationTable();
        if (relocationTable.isRelocatable()) {
            if (relocationTable.getSize() != 0 && !relocationTable.hasRelocation(target)) {
                return false;
            }
        }
        return true;
    }

    /// Preserve the original disabled instruction-validation helper, not an unimplemented stub.
    /// @param pdis Original pseudo-disassembler argument; its entire upstream algorithm is commented out.
    /// @param target Candidate string start, unused by the active Java body.
    /// @return False exactly as the original source.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool isValidInstruction(PseudoDisassembler& pdis, AddressPtr const& target) {
        return false;
    }

    /// Convert the original ASCII length helper's bad indicator to zero.
    /// @param mem Supplies candidate bytes.
    /// @param adref Candidate ASCII string start.
    /// @return Accepted byte length including terminator/padding, otherwise zero.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    std::int32_t checkAnsiString(Memory& mem, AddressPtr const& adref) {
        auto len = getStringLength(mem, adref, processorAlignment);
        if (len <= 0) {
            return 0;
        }
        return len;
    }

    /// Reject short Unicode strings and apparent offcuts of a longer preceding string.
    /// @param mem Supplies signed short reads.
    /// @param adref Candidate Unicode start.
    /// @return Accepted character count, excluding the terminator, otherwise zero.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    std::int32_t checkUnicodeString(Memory& mem, AddressPtr const& adref) {
        auto len = getWStrLen(mem, adref);
        if (len <= 0) {
            return 0;
        }
        auto len2 = getWStrLen(mem, adref->subtractWrap(8));
        if (len2 > len + 2) {
            return 0;
        }
        if (len > 3) {
            return len;
        }
        return 0;
    }

public:
    /// Measure at most 1000 ASCII bytes with exact minimum and optional alignment rules.
    /// @param memory Supplies a possibly short bulk read into the zero-initialized byte array.
    /// @param startAddress Candidate null-terminated string start.
    /// @param stringAlignment Processor alignment applied to length when enabled.
    /// @return Byte count including terminator/padding, or -1 for invalid/short/inaccessible data.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    std::int32_t getStringLength(Memory& memory, AddressPtr const& startAddress, std::int32_t stringAlignment) {
        try {
            std::array<std::int8_t, 1000> bytes{};
            auto numBytes = memory.getBytes(startAddress, std::span<std::int8_t>(bytes));
            auto nullOffset = getNullTerminatorOffset(bytes, numBytes);
            if (nullOffset < 0 || nullOffset < minStringLength) {
                return -1;
            }
            auto length = nullOffset + 1;
            if (alignStringsEnabled) {
                auto modAlignment = length % stringAlignment;
                if (modAlignment != 0) {
                    auto numAlignBytes = stringAlignment - modAlignment;
                    // Upstream does not validate padding bytes; preserve that choice.
                    length += numAlignBytes;
                    if (length > numBytes) {
                        return -1;
                    }
                }
            }
            return length;
        }
        catch (MemoryAccessException const&) {
            return -1;
        }
    }

private:
    /// Find a null before any invalid signed ASCII byte in the actual bulk-read prefix.
    /// @param bytes Byte buffer containing candidate characters.
    /// @param numBytes Number of valid bytes returned by memory.
    /// @return Null offset or -1 when absent/preceded by an invalid byte.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    std::int32_t getNullTerminatorOffset(std::span<std::int8_t const> bytes, std::int32_t numBytes) {
        for (std::int32_t i = 0; i < numBytes; ++i) {
            if (bytes[i] == 0) {
                return i;
            }
            if (!isValidAsciiByte(bytes[i])) {
                return -1;
            }
        }
        return -1;
    }

    /// Preserve signed-byte ASCII classification with tab, newline and carriage return exceptions.
    /// @param b Signed Java byte; high-bit bytes remain negative and are rejected by the lower bound.
    /// @return True for printable seven-bit ASCII or the three accepted controls.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    bool isValidAsciiByte(std::int8_t b) {
        constexpr std::int8_t TAB = 0x09;
        constexpr std::int8_t CARRIAGE_RETURN = 0x0a;
        constexpr std::int8_t LINE_FEED = 0x0d;
        if (b >= 0x7f) {
            return false;
        }
        if (b < 0x20 && b != TAB && b != CARRIAGE_RETURN && b != LINE_FEED) {
            return false;
        }
        return true;
    }

public:
    /// Measure at most 1000 two-byte English-range characters with wrapped address arithmetic.
    /// @param memory Supplies shorts in the program's byte order.
    /// @param ad Candidate Unicode start.
    /// @return Character count before null or -1 for invalid/inaccessible/unterminated data.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    std::int32_t getWStrLen(Memory& memory, AddressPtr const& ad) {
        try {
            for (std::int32_t i = 0; i < 1000; ++i) {
                auto value = memory.getShort(ad->addWrap(2 * i));
                if (value == 0) {
                    return i;
                }
                if (value != 0x09 && value != 0x0a && value != 0x0d && (value < 0x20 || value >= 0x7f)) {
                    return -1;
                }
            }
        }
        catch (MemoryAccessException const&) {
            return -1;
        }
        return -1;
    }

    /// Register every original reference/string/table option with its original metadata.
    /// @param options Mutable analyzer option group.
    /// @param program Supplies the lazy pointer-run threshold.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    void registerOptions(Options& options, Program& program) override {
        auto helpLocation = std::make_shared<ghidra::util::HelpLocation>("AutoAnalysisPlugin", "Auto_Analysis_Option_Instructions");
        if (minimumAddressTableSize == -1) {
            calculateMinimumAddressTableSize(program);
        }
        options.registerOption(OPTION_NAME_ASCII, asciiEnabled, helpLocation, "Select this check box to create an ascii string if there is a reference to it.");
        options.registerOption(OPTION_NAME_UNICODE, unicodeEnabled, helpLocation, "Select this check box to create a unicode string if there is a reference to it.");
        options.registerOption(OPTION_NAME_ALIGN_STRINGS, alignStringsEnabled, helpLocation, "Select this check box to align string length to the processors alignment if the trailing bytes are '0's");
        options.registerOption(OPTION_NAME_MIN_STRING_LENGTH, minStringLength, helpLocation, "Minimum number of bytes for a string to be valid.");
        options.registerOption(OPTION_NAME_POINTER, pointerEnabled, helpLocation, "Select this check box to create pointers if there is a reference to it.");
        options.registerOption(OPTION_NAME_RELOCATION_GUIDE, relocationGuideEnabled, helpLocation, "Select this check box to use relocation table entries to guide pointer analysis.");
        options.registerOption(OPTION_NAME_SUBROUTINE, subroutinesEnabled, helpLocation, "Select this check box to bookmark code that is a valid subroutine code flow and disassemble there.\nNOTE: this no longer makes a function.");
        options.registerOption(OPTION_NAME_ADDRESS_TABLE, addressTablesEnabled, helpLocation, "Select this check box to create an address table if there is a reference to it.");
        options.registerOption(OPTION_NAME_SWITCH, switchTableEnabled, helpLocation, "Select this check box to create a switch table if there is a reference to it.");
        options.registerOption(OPTION_NAME_SWITCH_ALIGNMENT, switchTableAlignment, helpLocation, "Align Address Tables on this number of bytes.");
        options.registerOption(OPTION_NAME_MINIMUM_TABLE_SIZE, minimumAddressTableSize, helpLocation, "Minimum run of valid pointers to be considered an address table.");
        options.registerOption(OPTION_NAME_RESPECT_EXECUTE_FLAG, respectExecuteFlags, helpLocation, "Respect Execute flag on memory blocks when checking entry points for code.");
    }

    /// Apply original option read order and prior-value fallbacks without extra validation.
    /// @param options Analyzer option group to read.
    /// @param program Associated program; unused by the Java body.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    void optionsChanged(Options& options, Program& program) override {
        minStringLength = options.getInt(OPTION_NAME_MIN_STRING_LENGTH, minStringLength);
        switchTableAlignment = options.getInt(OPTION_NAME_SWITCH_ALIGNMENT, switchTableAlignment);
        minimumAddressTableSize = options.getInt(OPTION_NAME_MINIMUM_TABLE_SIZE, minimumAddressTableSize);
        asciiEnabled = options.getBoolean(OPTION_NAME_ASCII, asciiEnabled);
        unicodeEnabled = options.getBoolean(OPTION_NAME_UNICODE, unicodeEnabled);
        alignStringsEnabled = options.getBoolean(OPTION_NAME_ALIGN_STRINGS, alignStringsEnabled);
        pointerEnabled = options.getBoolean(OPTION_NAME_POINTER, pointerEnabled);
        relocationGuideEnabled = options.getBoolean(OPTION_NAME_RELOCATION_GUIDE, relocationGuideEnabled);
        subroutinesEnabled = options.getBoolean(OPTION_NAME_SUBROUTINE, subroutinesEnabled);
        addressTablesEnabled = options.getBoolean(OPTION_NAME_ADDRESS_TABLE, addressTablesEnabled);
        switchTableEnabled = options.getBoolean(OPTION_NAME_SWITCH, switchTableEnabled);
        respectExecuteFlags = options.getBoolean(OPTION_NAME_RESPECT_EXECUTE_FLAG, respectExecuteFlags);
    }
};
}
