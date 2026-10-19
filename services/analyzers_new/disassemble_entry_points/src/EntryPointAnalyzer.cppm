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
// Module purpose: retain EntryPointAnalyzer's importer-code-map pass, placeholder
// recovery, immediate and deferred entry classification, language entry pointers,
// and function-body repairs in their original order. Native Program managers own
// entities; commands and AutoAnalysisManager own mutation/event propagation.
// The Java address HashSet helper preserves the source's iteration semantics.
export module analyzers_new.EntryPointAnalyzer;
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
import analyzers_new.CreateFunctionCmd;
import analyzers_new.Disassembler;
import analyzers_new.PseudoDisassembler;
import analyzers_new.JavaHashSet;
import analyzers_new.CodeUnitInsertionException;

export namespace ghidra::app::plugin::core::disassembler {
using namespace ghidra::app::services;
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::symbol;
using namespace ghidra::program::model::data;
using ghidra::app::util::importer::MessageLog;
using ghidra::app::plugin::core::analysis::AutoAnalysisManager;
using ghidra::app::cmd::function::CreateFunctionCmd;
using ghidra::app::util::PseudoDisassembler;
using ghidra::program::disassemble::Disassembler;
using ghidra::framework::options::Options;
using ghidra::util::task::TaskMonitor;
using ghidra::util::datastruct::JavaHashSet;
using ghidra::program::model::util::CodeUnitInsertionException;

/// Original entry-point byte analyzer with deferred suspect-entry resubmission.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
class EntryPointAnalyzer : public AbstractAnalyzer {
public:
    /// UI name and persistent option-group name.
    static constexpr std::string_view NAME = "Disassemble Entry Points";

private:
    /// Original analyzer registration description.
    static constexpr std::string_view DESCRIPTION = "Disassembles entry points in newly added memory.";
    /// Persisted option name controlling pseudo-disassembly validation.
    static constexpr std::string_view OPTION_NAME_RESPECT_EXECUTE_FLAG = "Respect Execute Flag";
    /// Original option documentation.
    static constexpr std::string_view OPTION_DESCRIPTION_RESPECT_EXECUTE_FLAG = "Respect Execute flag on memory blocks when checking entry points for code.";
    /// Original option default; actual execute-set intersection is a separate source rule.
    static constexpr bool OPTION_DEFAULT_RESPECT_EXECUTE_ENABLED = true;
    /// Whether suspect-entry validation honors executable blocks.
    bool respectExecuteFlags = OPTION_DEFAULT_RESPECT_EXECUTE_ENABLED;
    /// Most recent execute-set snapshot; kept as instance state like the Java field.
    AddressSet executeSet;

public:
    /// Register the initial byte-analysis pass with BLOCK_ANALYSIS singleton identity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    EntryPointAnalyzer() : AbstractAnalyzer(std::string(NAME), std::string(DESCRIPTION), AnalyzerType::BYTE_ANALYZER) {
        setPriority(AnalysisPriority::BLOCK_ANALYSIS);
        setDefaultEnablement(true);
    }

    /// Register the original execution-permission validation setting.
    /// @param options Analyzer's mutable option group.
    /// @param program Associated program; unused by the Java body.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    void registerOptions(Options& options, Program& program) override {
        auto helpLocation = std::make_shared<ghidra::util::HelpLocation>("AutoAnalysisPlugin", "Auto_Analysis_Option_Instructions");
        options.registerOption(OPTION_NAME_RESPECT_EXECUTE_FLAG, respectExecuteFlags, helpLocation,
            OPTION_DESCRIPTION_RESPECT_EXECUTE_FLAG);
    }

    /// Apply the original option with prior-instance-value fallback.
    /// @param options Analyzer option group to read.
    /// @param program Associated program; unused by the original body.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    void optionsChanged(Options& options, Program& program) override {
        respectExecuteFlags = options.getBoolean(OPTION_NAME_RESPECT_EXECUTE_FLAG, respectExecuteFlags);
    }

    /// Execute code-map, placeholder, immediate, deferred and body-repair passes.
    /// @param program Program whose importer state and entry symbols are consumed.
    /// @param incomingSet Newly added memory; local intersection preserves the original parameter reassignment.
    /// @param monitor Original cancellation/progress monitor; cancellation propagates.
    /// @param log Original message log; this analyzer logs through its dependencies.
    /// @return True once all immediate work and deferred scheduling finish.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    bool added(Program& program, AddressSetView const& incomingSet, TaskMonitor& monitor, MessageLog& log) override {
        monitor.initialize(incomingSet.getNumAddresses());
        JavaHashSet<AddressPtr> doNowSet;
        JavaHashSet<AddressPtr> doLaterSet;
        executeSet = AddressSet(program.getMemory().getExecuteSet());
        AddressSet addressSet(incomingSet);
        if (!executeSet.isEmpty()) {
            addressSet = addressSet.intersect(executeSet);
        }

        disassembleCodeMapMarkers(program, monitor);
        JavaHashSet<AddressPtr> dummyFunctionSet;
        JavaHashSet<AddressPtr> redoFunctionSet;
        findDummyFunctions(program, addressSet, dummyFunctionSet, redoFunctionSet);
        doDisassembly(program, monitor, dummyFunctionSet);
        addCodeSymbolsToSet(program, addressSet, monitor, doNowSet);
        auto externalCount = addExternalSymbolsToSet(program, addressSet, monitor, doNowSet);
        if (!isSingleExternalEntryPoint(program, externalCount, doNowSet)) {
            moveSuspectSymbolsToDoLaterSet(program, monitor, doNowSet, doLaterSet);
        }
        doDisassembly(program, monitor, doNowSet);
        checkDoLaterSet(program, monitor, doLaterSet);
        processDoLaterSet(program, monitor, doLaterSet);
        fixDummyFunctionBodies(program, monitor, redoFunctionSet);
        return true;
    }

private:
    /// Resubmit suspect entries once after code analysis, or disassemble on reentry.
    /// @param program Program whose analysis manager receives deferred work.
    /// @param monitor Monitor passed to immediate reentry disassembly.
    /// @param doLaterSet Validated suspect entry addresses in Java HashSet order.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    void processDoLaterSet(Program& program, TaskMonitor& monitor, JavaHashSet<AddressPtr>& doLaterSet) {
        if (doLaterSet.isEmpty()) {
            return;
        }
        // This is Java object identity, preserved by AnalysisPriority's handle.
        if (getPriority() == AnalysisPriority::BLOCK_ANALYSIS) {
            auto& analysisManager = AutoAnalysisManager::getAnalysisManager(program);
            auto entryPointAnalyzer = std::make_shared<EntryPointAnalyzer>();
            entryPointAnalyzer->setPriority(AnalysisPriority::REFERENCE_ANALYSIS.before());
            analysisManager.scheduleOneTimeAnalysis(entryPointAnalyzer, toAddressSet(doLaterSet));
        }
        else {
            doDisassembly(program, monitor, doLaterSet);
        }
    }

    /// Preserve the fast path for one global external entry and one immediate target.
    /// @param program Supplies the primary symbol.
    /// @param externalCount Count of all external entries, including entries outside the callback set.
    /// @param doNowSet Immediate candidate set.
    /// @return True only for the exact single-external-entry case.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    bool isSingleExternalEntryPoint(Program& program, std::int32_t externalCount, JavaHashSet<AddressPtr>& doNowSet) {
        auto& symbolTable = program.getSymbolTable();
        if (externalCount == 1 && doNowSet.size() == 1) {
            if (symbolTable.getPrimarySymbol(doNowSet.iterator().next())->isExternalEntryPoint()) {
                return true;
            }
        }
        return false;
    }

    /// Convert isolated set entries to the address-range representation for scheduling.
    /// @param doLaterSet Candidate set traversed in Java collection order.
    /// @return Independent value set, coalescing adjacent addresses as AddressSet does.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    AddressSet toAddressSet(JavaHashSet<AddressPtr>& doLaterSet) {
        AddressSet set;
        auto iterator = doLaterSet.iterator();
        while (iterator.hasNext()) {
            auto address = iterator.next();
            set.add(address);
        }
        return set;
    }

    /// Rebuild placeholder bodies and relevant callers without deleting existing functions.
    /// @param program Supplies functions, incoming references, and entry instructions.
    /// @param monitor Cancellation monitor for body-repair commands.
    /// @param redoFunctionSet Importer-created one-address functions examined in Java order.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    void fixDummyFunctionBodies(Program& program, TaskMonitor& monitor, JavaHashSet<AddressPtr>& redoFunctionSet) {
        JavaHashSet<AddressPtr> recreateFunctionSet;
        auto redoIterator = redoFunctionSet.iterator();
        while (redoIterator.hasNext()) {
            auto entry = redoIterator.next();
            auto function = program.getFunctionManager().getFunctionAt(entry);
            if (!function) {
                continue;
            }
            auto instr = program.getListing().getInstructionAt(entry);
            if (!instr) {
                continue;
            }
            auto referencesTo = program.getReferenceManager().getReferencesTo(entry);
            bool foundNonJumpRef = false;
            while (referencesTo.hasNext()) {
                auto reference = referencesTo.next();
                if (!reference->getReferenceType().isJump()) {
                    foundNonJumpRef = true;
                    break;
                }
            }
            if (!foundNonJumpRef) {
                auto functionThunkAddresses = function->getFunctionThunkAddresses(false);
                foundNonJumpRef = functionThunkAddresses && !functionThunkAddresses->empty();
            }
            if (function->getSymbol()->isExternalEntryPoint() || foundNonJumpRef) {
                recreateFunctionSet.add(entry);
            }
            else {
                referencesTo = program.getReferenceManager().getReferencesTo(entry);
                while (referencesTo.hasNext()) {
                    auto reference = referencesTo.next();
                    auto func = program.getFunctionManager().getFunctionContaining(reference->getFromAddress());
                    if (func) {
                        recreateFunctionSet.add(func->getEntryPoint());
                    }
                }
                auto fallFrom = instr->getFallFrom();
                if (fallFrom) {
                    auto func = program.getFunctionManager().getFunctionContaining(fallFrom);
                    if (func) {
                        recreateFunctionSet.add(func->getEntryPoint());
                    }
                }
                recreateFunctionSet.add(entry);
                // The original intentionally never removes already created functions.
            }
        }
        auto recreateIterator = recreateFunctionSet.iterator();
        while (recreateIterator.hasNext()) {
            auto entry = recreateIterator.next();
            auto function = program.getFunctionManager().getFunctionAt(entry);
            CreateFunctionCmd::fixupFunctionBody(program, function, monitor);
        }
    }

    /// Reject deferred entries that overlap definitions, relocations or invalid flow.
    /// @param program Supplies listing, relocation table and pseudo-disassembly state.
    /// @param monitor Cancellation is checked once per entry and propagated.
    /// @param doLaterSet Mutable Java set; rejected entries are removed through its iterator.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    void checkDoLaterSet(Program& program, TaskMonitor& monitor, JavaHashSet<AddressPtr>& doLaterSet) {
        PseudoDisassembler pdis(program);
        pdis.setRespectExecuteFlag(respectExecuteFlags);
        auto& listing = program.getListing();
        auto laterIter = doLaterSet.iterator();
        while (laterIter.hasNext()) {
            auto entry = laterIter.next();
            monitor.checkCancelled();
            if (!listing.isUndefined(entry, entry)) {
                laterIter.remove();
                continue;
            }
            if (program.getRelocationTable().hasRelocation(entry)) {
                laterIter.remove();
                continue;
            }
            auto isValid = pdis.isValidSubroutine(entry, true, false);
            if (!isValid) {
                laterIter.remove();
            }
        }
    }

    /// Classify immediate symbols, resolving language-defined code pointers first.
    /// @param program Supplies language symbols, listing and subroutine validation.
    /// @param monitor Progress and cancellation monitor.
    /// @param doNowSet Immediate candidates; resolved pointers are appended after iteration.
    /// @param doLaterSet Receives non-external or invalid external candidates.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    void moveSuspectSymbolsToDoLaterSet(Program& program, TaskMonitor& monitor,
        JavaHashSet<AddressPtr>& doNowSet, JavaHashSet<AddressPtr>& doLaterSet) {
        PseudoDisassembler pdis(program);
        std::int32_t count = 0;
        monitor.initialize(doNowSet.size());
        auto& listing = program.getListing();
        auto& symbolTable = program.getSymbolTable();
        JavaHashSet<AddressPtr> indirectSet;
        auto iter = doNowSet.iterator();
        while (iter.hasNext()) {
            auto entry = iter.next();
            monitor.setProgress(count++);
            monitor.checkCancelled();
            if (!listing.isUndefined(entry, entry)) {
                iter.remove();
                continue;
            }
            auto symbol = symbolTable.getPrimarySymbol(entry);
            if (!symbol->isExternalEntryPoint()) {
                iter.remove();
                doLaterSet.add(entry);
            }
            else if (isLanguageDefinedEntry(program, entry)) {
                if (isLanguageDefinedEntryPointer(program, entry)) {
                    auto newLoc = layDownCodePointer(program, entry);
                    if (newLoc) {
                        indirectSet.add(newLoc);
                    }
                    iter.remove();
                }
            }
            else if (!isLanguageDefinedEntry(program, entry) && !pdis.isValidSubroutine(entry)) {
                doLaterSet.add(entry);
                iter.remove();
            }
        }
        doNowSet.addAll(indirectSet);
    }

    /// Define a language-designated pointer, apply mode context, and align its code target.
    /// @param program Supplies pointer width, listing and instruction alignment.
    /// @param entry Address where the pointer must be created.
    /// @return Nonzero aligned code target, or null for insertion failure/non-address/zero.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    AddressPtr layDownCodePointer(Program& program, AddressPtr const& entry) {
        auto defaultPointerSize = program.getDefaultPointerSize();
        try {
            auto data = program.getListing().createData(entry, PointerDataType::getPointer(nullptr, defaultPointerSize));
            auto value = data->getValue();
            if (auto addressValue = std::get_if<AddressPtr>(&value)) {
                auto codeLoc = *addressValue;
                if (codeLoc->getOffset() != 0) {
                    PseudoDisassembler::setTargetContextForDisassembly(program, codeLoc);
                    auto instructionAlignment = program.getLanguage().getInstructionAlignment();
                    if (codeLoc->getOffset() % instructionAlignment != 0) {
                        codeLoc = codeLoc->subtract(codeLoc->getOffset() % instructionAlignment);
                    }
                    return codeLoc;
                }
            }
        }
        catch (CodeUnitInsertionException const&) {
            // An existing definition wins, as in the Java insertion-failure branch.
        }
        return nullptr;
    }

    /// Add default-source external entry symbols while counting all external entries.
    /// @param program Supplies external entry iteration and primary symbols.
    /// @param addressSet Callback memory after execute-set intersection.
    /// @param monitor Cancellation monitor checked before each symbol lookup.
    /// @param set Receives eligible entry addresses.
    /// @return Global external-entry count, not merely the number inserted.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    std::int32_t addExternalSymbolsToSet(Program& program, AddressSetView const& addressSet,
        TaskMonitor& monitor, JavaHashSet<AddressPtr>& set) {
        std::int32_t externalCount = 0;
        auto& symbolTable = program.getSymbolTable();
        auto aiter = program.getSymbolTable().getExternalEntryPointIterator();
        while (aiter.hasNext()) {
            ++externalCount;
            monitor.checkCancelled();
            auto entryAddr = aiter.next();
            auto entry = symbolTable.getPrimarySymbol(entryAddr);
            if (addressSet.contains(entryAddr) && entry->getSource() == SourceType::DEFAULT) {
                set.add(entryAddr);
            }
        }
        return externalCount;
    }

    /// Add label symbols in the callback set before external-entry classification.
    /// @param program Supplies labels in address order.
    /// @param addressSet Eligible memory set.
    /// @param monitor Cancellation monitor checked once per label.
    /// @param set Receives eligible label addresses in original insertion order.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    void addCodeSymbolsToSet(Program& program, AddressSetView const& addressSet,
        TaskMonitor& monitor, JavaHashSet<AddressPtr>& set) {
        auto& symbolTable = program.getSymbolTable();
        auto symbolIter = symbolTable.getSymbols(addressSet, SymbolType::LABEL, true);
        while (symbolIter.hasNext()) {
            monitor.checkCancelled();
            auto entry = symbolIter.next();
            auto entryAddr = entry->getAddress();
            if (addressSet.contains(entryAddr)) {
                set.add(entryAddr);
            }
        }
    }

    /// Disassemble every importer CODE_MAP marker before ordinary candidate discovery.
    /// @param program Supplies the optional named address property map.
    /// @param monitor Monitor forwarded to disassembly and function creation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    void disassembleCodeMapMarkers(Program& program, TaskMonitor& monitor) {
        auto codeProp = program.getAddressSetPropertyMap(Program::CODE_MAP_NAME);
        if (codeProp) {
            JavaHashSet<AddressPtr> codeSet;
            auto aiter = codeProp->getAddresses();
            while (aiter.hasNext()) {
                codeSet.add(aiter.next());
            }
            doDisassembly(program, monitor, codeSet);
        }
    }

    /// Collect code-less functions and independent one-address body-repair candidates.
    /// @param program Supplies functions and entry definitions.
    /// @param set Eligible memory addresses.
    /// @param dummyFunctionSet Receives entries requiring disassembly.
    /// @param redoFunctionSet Receives one-address functions for subsequent repair.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    void findDummyFunctions(Program& program, AddressSetView const& set,
        JavaHashSet<AddressPtr>& dummyFunctionSet, JavaHashSet<AddressPtr>& redoFunctionSet) {
        auto functions = program.getFunctionManager().getFunctions(set, true);
        while (functions.hasNext()) {
            auto function = functions.next();
            auto entryPoint = function->getEntryPoint();
            auto body = function->getBodyOrNull();
            if (!body) {
                continue;
            }
            if (program.getListing().getDefinedDataAt(entryPoint)) {
                continue;
            }
            if (body->getNumAddresses() == 1) {
                redoFunctionSet.add(entryPoint);
            }
            if (program.getListing().getInstructionAt(entryPoint)) {
                continue;
            }
            dummyFunctionSet.add(entryPoint);
        }
    }

    /// Match language-defined entry metadata by address value equality.
    /// @param program Supplies the language's default symbols.
    /// @param addr Candidate address.
    /// @return Entry flag of the first equal-address symbol, or false when absent.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    bool isLanguageDefinedEntry(Program& program, AddressPtr const& addr) {
        auto const& labelList = program.getLanguage().getDefaultSymbols();
        for (auto const& info : labelList) {
            if (addr->equals(info->getAddress())) {
                return info->isEntry();
            }
        }
        return false;
    }

    /// Distinguish code-pointer language symbols from direct code entries.
    /// @param program Supplies default language symbols.
    /// @param addr Candidate address compared by Address::equals.
    /// @return True only for a non-null CODE_PTR processor symbol type.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    bool isLanguageDefinedEntryPointer(Program& program, AddressPtr const& addr) {
        auto const& labelList = program.getLanguage().getDefaultSymbols();
        for (auto const& info : labelList) {
            if (addr->equals(info->getAddress())) {
                auto type = info->getProcessorSymbolType();
                return type && *type == ghidra::program::model::util::ProcessorSymbolType::CODE_PTR;
            }
        }
        return false;
    }

    /// Disassemble a set, notify code discovery, then create missing external-entry functions.
    /// @param program Receives real instruction and function entities.
    /// @param monitor Monitor forwarded to disassembler and create-function command.
    /// @param entries Candidate entry addresses, preserving original HashSet iteration order.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java
    void doDisassembly(Program& program, TaskMonitor& monitor, JavaHashSet<AddressPtr>& entries) {
        if (entries.isEmpty()) {
            return;
        }
        auto iter = entries.iterator();
        AddressSet disSet;
        while (iter.hasNext()) {
            auto entry = iter.next();
            disSet.addRange(entry, entry);
        }
        auto dis = Disassembler::getDisassembler(program, monitor, nullptr);
        auto disassembledSet = dis->disassemble(disSet, nullptr, true);
        AutoAnalysisManager::getAnalysisManager(program).codeDefined(disassembledSet);
        AddressSet functionEntries;
        auto& listing = program.getListing();
        auto entryIter = entries.iterator();
        while (entryIter.hasNext()) {
            auto addr = entryIter.next();
            if (listing.getInstructionAt(addr)) {
                auto s = program.getSymbolTable().getPrimarySymbol(addr);
                if (s && s->isExternalEntryPoint() && !listing.getFunctionContaining(addr)) {
                    functionEntries.addRange(addr, addr);
                }
            }
        }
        if (!functionEntries.isEmpty()) {
            CreateFunctionCmd createFunctionCmd(functionEntries);
            createFunctionCmd.applyTo(program, monitor);
        }
    }
};
}
