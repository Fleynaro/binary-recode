/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: Install compiler-defined call fixups and preserve the original
// nonreturn repair sequence: override callers, recompute containing bodies,
// protect entry points, repair fallout, and notify the analysis manager. This
// module intentionally retains the original recursive-thunk guard ordering.
export module analyzers_new.CallFixupAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.analyzer;
import analyzers_new.MessageLog;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;
import analyzers_new.SourceType;
import analyzers_new.reference_types;
import analyzers_new.analysis;
import analyzers_new.CreateFunctionCmd;
import analyzers_new.ClearFlowAndRepairCmd;
import analyzers_new.DataUtilities;
import analyzers_new.AnalyzerTelemetry;

export namespace ghidra::app::plugin::core::disassembler {
using namespace ghidra::app::services;
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::symbol;
using namespace ghidra::program::model::lang;
using ghidra::util::task::TaskMonitor;
using ghidra::util::task::TaskMonitorAdapter;
using ghidra::util::exception::CancelledException;
using ghidra::app::util::importer::MessageLog;
using ghidra::app::plugin::core::analysis::AutoAnalysisManager;
using ghidra::app::plugin::core::analysis::AnalyzerTelemetry;
using ghidra::app::cmd::function::CreateFunctionCmd;
using ghidra::app::plugin::core::clear::ClearFlowAndRepairCmd;

/// Installs selected compiler call-fixups and repairs nonreturning call fallout.
/// Static compiler caches retain their Java lifetime across analyzer instances.
class CallFixupAnalyzer : public AbstractAnalyzer {
    /// Exact original description displayed alongside the analyzer registration.
    static constexpr std::string_view DESCRIPTION =
        "Installs Call-Fixups defined by the compiler specification and fixes any functions calling Non-Returning or CallFixup Functions";
    /// Original shared name used by creation and modifier-event registrations.
    static constexpr std::string_view NAME = "Call-Fixup Installer";
    /// Last language identity for the compiler call-fixup target cache.
    inline static std::optional<LanguageID> cachedLanguageId;
    /// Last compiler-spec identity, checked together with its language.
    inline static std::optional<CompilerSpecID> cachedSpecId;
    /// Shared target-to-payload map returned without making a Java-incompatible copy.
    inline static std::shared_ptr<std::unordered_map<std::string, std::string>> cachedTargetFixupMap;
    /// Prefix used by the original nested repair monitor.
    inline static std::string lastPrimaryStatusMessage;
    /// Java synchronized instance method analogue; cache callers run in scheduler order.
    std::recursive_mutex targetFixupMutex;

    /// Preserve parent cancellation/messages while leaving aggregate progress untouched.
    /// The parent monitor must outlive this nested synchronous repair monitor.
    class SubMonitor final : public TaskMonitorAdapter {
        /// Borrowed aggregate monitor; the source adapter never owns it.
        TaskMonitor& parentMonitor;
    public:
        /// Retain the parent cancellation/message target.
        /// @param parentMonitor Monitor that owns aggregate progress and cancellation.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
        explicit SubMonitor(TaskMonitor& parentMonitor) : parentMonitor(parentMonitor) {}
        /// Read current cancellation directly from the parent.
        /// @return Parent cancellation state, without adapter-local state.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
        bool isCancelled() const override { return parentMonitor.isCancelled(); }
        /// Propagate the parent's cancellation exception.
        /// @throws CancelledException When the parent is cancelled.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
        void checkCancelled() override { parentMonitor.checkCancelled(); }
        /// Cancel the original parent operation.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
        void cancel() override { parentMonitor.cancel(); }
        /// Prefix nested status with the original HTML progress text.
        /// @param message Nested command status, appended verbatim.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
        void setMessage(std::optional<std::string> message) override {
            parentMonitor.setMessage("<html>" + lastPrimaryStatusMessage +
                "&gt;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;" + message.value_or("null"));
        }
    };

    /// Add incoming thunk entry points that were outside this callback's initial set.
    /// @param program Program used to resolve thunk functions.
    /// @param initialSet Original event addresses, which must remain unchanged.
    /// @param function Function whose thunk addresses are inspected.
    /// @param functionAddresses Mutable union of protected/repaired destinations.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    void addInThunkedFunctionsToList(Program& program, const AddressSetView& initialSet,
        const FunctionPtr& function, AddressSet& functionAddresses) {
        auto thunkAddrs = function->getFunctionThunkAddresses(false);
        if (thunkAddrs) {
            for (const auto& addr : *thunkAddrs) {
                if (!initialSet.contains(addr)) {
                    functionAddresses.add(addr);
                    auto thunkingFunc = program.getFunctionManager().getFunctionAt(addr);
                    // Preserve the source's post-add guard, even though it prevents recursion.
                    if (functionAddresses.contains(addr)) {
                        continue;
                    }
                    if (thunkingFunc != nullptr) {
                        addInThunkedFunctionsToList(program, initialSet, thunkingFunc, functionAddresses);
                    }
                }
            }
        }
    }

    /// Apply the exact library-conflict stripping and underscore name fallback order.
    /// @param targetFixupMap Compiler target names mapped to call-fixup payload names.
    /// @param function Function whose unqualified name is inspected.
    /// @return Matching payload name or null when all three lookups miss.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    std::optional<std::string> getCallFixupNameForFunction(
        const std::unordered_map<std::string, std::string>& targetFixupMap, const FunctionPtr& function) {
        std::optional<std::string> fixupName;
        auto funcName = function->getName();
        if (funcName.starts_with("libID_conflict_")) {
            // Java String.replace removes every occurrence once the prefix test passes.
            constexpr std::string_view conflict = "libID_conflict_";
            std::size_t offset = 0;
            while ((offset = funcName.find(conflict, offset)) != std::string::npos) {
                funcName.erase(offset, conflict.size());
            }
        }
        if (auto found = targetFixupMap.find(funcName); found != targetFixupMap.end()) {
            fixupName = found->second;
        }
        if (!fixupName) {
            if (auto found = targetFixupMap.find("_" + funcName); found != targetFixupMap.end()) {
                fixupName = found->second;
            }
        }
        if (!fixupName) {
            if (auto found = targetFixupMap.find("__" + funcName); found != targetFixupMap.end()) {
                fixupName = found->second;
            }
        }
        return fixupName;
    }

    /// Repair call sites to a nonreturning destination and their containing bodies.
    /// @param program Program that contains both callee and callers.
    /// @param func Callee supplying the original status name.
    /// @param entry Real or thunked destination to which incoming calls are repaired.
    /// @param monitor Parent progress/cancellation monitor.
    /// @return Sites whose overrides removed fallthrough; cancellation retains partial sites.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    AddressSet repairLocationsForNonReturningFunction(Program& program, const FunctionPtr& func,
        const AddressPtr& entry, TaskMonitor& monitor) {
        AddressSet fixedCallLocations;
        try {
            auto name = func->getName();
            monitor.setMessage("Clearing fallthrough for: " + name);
            fixedCallLocations = setNoFallThru(program, entry);
            if (fixedCallLocations.isEmpty()) {
                return fixedCallLocations;
            }
            monitor.setMessage("Fixup function bodies for: " + name);
            fixCallingFunctionBody(program, fixedCallLocations, monitor);
        }
        catch (const CancelledException&) {
            // Java retains the partial repaired-site set after operation cancellation.
        }
        return fixedCallLocations;
    }

    /// Run fallout repair with the exact original cancellation boundary.
    /// @param program Program with changed call flow.
    /// @param repairedCallLocations Sites whose fallthrough was removed.
    /// @param protectedLocs Entry points and manager-protected addresses to preserve.
    /// @param monitor Parent operation monitor.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    void repairDamage(Program& program, AddressSet& repairedCallLocations,
        AddressSet& protectedLocs, TaskMonitor& monitor) {
        try {
            monitor.setMessage("Clearing and repairing flows");
            clearAndRepairFlows(program, repairedCallLocations, protectedLocs, monitor);
        }
        catch (const CancelledException&) {
            // The caller continues its original notification sequence after cancellation.
        }
    }

    /// Test whether an explicit flow reference protects the fallthrough address.
    /// @param program Program whose incoming references are read.
    /// @param addr Address being considered for fallout clearing.
    /// @return True for any incoming reference whose type is flow.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    bool hasFlowRefInto(Program& program, const AddressPtr& addr) {
        auto refs = program.getReferenceManager().getReferencesTo(addr);
        while (refs.hasNext()) {
            auto ref = refs.next();
            const auto& refType = ref->getReferenceType();
            if (refType.isFlow()) {
                return true;
            }
        }
        return false;
    }

    /// Rebuild target mappings only when either compiler-spec or language identity changes.
    /// @param program Program whose injection library supplies the payload targets.
    /// @return Shared cached map; compiler target order controls last-writer selection.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    std::shared_ptr<std::unordered_map<std::string, std::string>> getTargetFixupMap(Program& program) {
        std::lock_guard lock(targetFixupMutex);
        auto languageid = program.getLanguageID();
        auto& compilerSpec = program.getCompilerSpec();
        if (cachedSpecId && compilerSpec.getCompilerSpecID().equals(*cachedSpecId) &&
            cachedLanguageId && languageid.equals(*cachedLanguageId)) {
            return cachedTargetFixupMap;
        }
        cachedLanguageId = languageid;
        cachedSpecId = compilerSpec.getCompilerSpecID();
        cachedTargetFixupMap = std::make_shared<std::unordered_map<std::string, std::string>>();
        auto& snippetLibrary = compilerSpec.getPcodeInjectLibrary();
        auto callFixupNames = snippetLibrary.getCallFixupNames();
        for (const auto& fixupName : callFixupNames) {
            auto payload = snippetLibrary.getPayload(InjectPayload::CALLFIXUP_TYPE, fixupName);
            auto callFixupTargets = std::dynamic_pointer_cast<InjectPayloadCallfixup>(payload)->getTargets();
            for (const auto& name : callFixupTargets) {
                (*cachedTargetFixupMap)[name] = fixupName;
            }
        }
        return cachedTargetFixupMap;
    }

protected:
    /// Set call-return overrides only for calls that currently possess fallthrough.
    /// @param program Program whose instruction model updates flow/reference state.
    /// @param nonReturningFunctionEntry Destination of incoming call references.
    /// @return Sites whose resulting flow no longer falls through.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    AddressSet setNoFallThru(Program& program, const AddressPtr& nonReturningFunctionEntry) {
        AddressSet calledLocations;
        auto refIter = program.getReferenceManager().getReferencesTo(nonReturningFunctionEntry);
        while (refIter.hasNext()) {
            auto ref = refIter.next();
            if (!ref->getReferenceType().isCall()) {
                continue;
            }
            auto fromAddr = ref->getFromAddress();
            auto instr = program.getListing().getInstructionAt(fromAddr);
            if (instr == nullptr) {
                continue;
            }
            auto fallthruAddr = instr->getFallThrough();
            if (instr->getFlowOverride() != FlowOverride::CALL_RETURN && fallthruAddr != nullptr) {
                instr->setFlowOverride(FlowOverride::CALL_RETURN);
                if (instr->getFlowType().hasFallthrough()) {
                    continue; // Conditional calls may retain fallthrough after this override.
                }
                calledLocations.add(instr->getMinAddress());
            }
        }
        return calledLocations;
    }

    /// Recompute each affected containing body once according to its newly computed body.
    /// @param program Program whose functions contain changed call instructions.
    /// @param callLocations Changed call starts, traversed in ascending address order.
    /// @param monitor Monitor passed to the original function-body command.
    /// @return Entry points for all functions whose bodies were recomputed.
    /// @throws CancelledException When body recomputation observes cancellation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    AddressSet fixCallingFunctionBody(Program& program, AddressSet& callLocations, TaskMonitor& monitor) {
        AddressSet fixedSet;
        AddressSet repairedFunctions;
        auto addrIter = callLocations.getAddresses(true);
        while (addrIter.hasNext()) {
            auto fromAddr = addrIter.next();
            if (fixedSet.contains(fromAddr)) {
                continue;
            }
            auto fixFunc = program.getFunctionManager().getFunctionContaining(fromAddr);
            if (fixFunc == nullptr) {
                continue;
            }
            repairedFunctions.add(fixFunc->getEntryPoint());
            CreateFunctionCmd::fixupFunctionBody(program, fixFunc, monitor);
            fixedSet.add(fixFunc->getBody());
        }
        return repairedFunctions;
    }

    /// Identify and repair unreferenced fallout while respecting explicit entry/protection data.
    /// @param program Program whose listing, bookmarks, and flow graph are repaired.
    /// @param repairedCallLocations Call starts after nonreturn override application.
    /// @param protectedLocs Additional manager-protected destinations.
    /// @param monitor Aggregate monitor, with a SubMonitor for nested command messages.
    /// @throws CancelledException When a scan or bookmark removal observes cancellation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    void clearAndRepairFlows(Program& program, AddressSet& repairedCallLocations,
        AddressSet& protectedLocs, TaskMonitor& monitor) {
        auto numRefs = repairedCallLocations.getNumAddresses();
        std::int32_t refCnt = 0;
        lastPrimaryStatusMessage = "Repair";
        SubMonitor subMonitor(monitor);
        AddressSet clearInstSet;
        AddressSet clearDataSet;
        auto addrIter = repairedCallLocations.getAddresses(true);
        while (addrIter.hasNext()) {
            monitor.checkCancelled();
            monitor.setMaximum(numRefs);
            monitor.setProgress(refCnt++);
            auto fromAddr = addrIter.next();
            auto instr = program.getListing().getInstructionAt(fromAddr);
            if (instr == nullptr) {
                continue;
            }
            auto fallthruAddr = instr->getFallThrough();
            if (fallthruAddr == nullptr) {
                try {
                    fallthruAddr = instr->getMinAddress()->addNoWrap(instr->getDefaultFallThroughOffset());
                }
                catch (const AddressOverflowException&) {
                    // The original handles overflow via the following null check.
                }
            }
            if (fallthruAddr == nullptr) {
                continue;
            }
            if (program.getSymbolTable().isExternalEntryPoint(fallthruAddr)) {
                continue;
            }
            auto functionBelow = program.getFunctionManager().getFunctionAt(fallthruAddr);
            if (functionBelow != nullptr && functionBelow->getSymbol()->getSource() != SourceType::DEFAULT) {
                continue;
            }
            if (!hasFlowRefInto(program, fallthruAddr)) {
                auto inst = program.getListing().getInstructionAt(fallthruAddr);
                if (inst != nullptr) {
                    clearInstSet.add(fallthruAddr);
                }
                else {
                    clearDataSet.add(fallthruAddr);
                }
            }
        }
        program.getBookmarkManager().removeBookmarks(repairedCallLocations, BookmarkType::ERROR, monitor);
        if (!clearInstSet.isEmpty()) {
            AddressSet protect = AddressSet(repairedCallLocations).unionSet(protectedLocs);
            ClearFlowAndRepairCmd cmd(clearInstSet, protect, true, false, true);
            cmd.applyTo(program, subMonitor);
        }
        if (!clearDataSet.isEmpty()) {
            ClearFlowAndRepairCmd::clearBadBookmarks(program, clearDataSet, subMonitor);
        }
    }

public:
    /// Register the ordinary function-created event analyzer with one-shot support.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    CallFixupAnalyzer() : CallFixupAnalyzer(std::string(NAME), AnalyzerType::FUNCTION_ANALYZER, true) {}

    /// Register the source-compatible event variant at disassembly priority plus one.
    /// @param name Original visible analyzer/options name.
    /// @param analyzerType Function-created or function-modifier event category.
    /// @param supportsOneTimeAnalysis Whether this registration exposes a one-shot action.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    CallFixupAnalyzer(std::string name, AnalyzerType analyzerType, bool supportsOneTimeAnalysis)
        : AbstractAnalyzer(std::move(name), std::string(DESCRIPTION), analyzerType) {
        setPriority(AnalysisPriority::DISASSEMBLY.after());
        setDefaultEnablement(true);
        if (supportsOneTimeAnalysis) {
            setSupportsOneTimeAnalysis();
        }
    }

    /// Execute the original installation, nonreturn repair, and feedback-notification sequence.
    /// @param program Program owning compiler payloads and analyzer-visible entities.
    /// @param set Original notified function starts; unchanged throughout thunk checks.
    /// @param monitor Operation cancellation/progress monitor.
    /// @param log Original callback log, unused by the source algorithm.
    /// @return True after all original feedback notifications are queued.
    /// @throws CancelledException At original explicit cancellation checkpoints.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java
    bool added(Program& program, const AddressSetView& set, TaskMonitor& monitor, MessageLog& log) override {
        auto stage = AnalyzerTelemetry::beginStage("analyzer.call_fixup_installer", getName(),
            program, set, monitor, "Call-fixup analysis completed");
        auto& analysisMgr = AutoAnalysisManager::getAnalysisManager(program);
        auto targetFixupMap = getTargetFixupMap(program);
        AddressSet codeChangeSet;
        AddressSet funcsToFixupSet;
        AddressSet protectedLocs;
        AddressSet repairedCallLocations;
        std::vector<FunctionPtr> nonFixedFuncs;
        auto functionIter = program.getFunctionManager().getFunctions(set, true);
        while (functionIter.hasNext()) {
            monitor.checkCancelled();
            auto function = functionIter.next();
            auto fixupName = getCallFixupNameForFunction(*targetFixupMap, function);
            if (fixupName && !function->getCallFixup()) {
                function->setCallFixup(*fixupName);
            }
            auto callFixupApplied = function->getCallFixup();
            bool noReturn = function->hasNoReturn();
            bool mustFix = noReturn || (callFixupApplied && !callFixupApplied->empty());
            if (mustFix) {
                auto& snippetLibrary = program.getCompilerSpec().getPcodeInjectLibrary();
                auto callFixup = snippetLibrary.getPayload(InjectPayload::CALLFIXUP_TYPE, callFixupApplied);
                bool isfallthru = true;
                if (callFixup != nullptr) {
                    isfallthru = callFixup->isFallThru();
                }
                if (noReturn) {
                    isfallthru = false;
                }
                if (!isfallthru) {
                    AddressSet functionAddresses;
                    functionAddresses.add(function->getEntryPoint());
                    addInThunkedFunctionsToList(program, set, function, functionAddresses);
                    auto iterator = functionAddresses.getAddresses(true);
                    while (iterator.hasNext()) {
                        auto functionAddr = iterator.next();
                        protectedLocs.add(functionAddr);
                        repairedCallLocations.add(repairLocationsForNonReturningFunction(
                            program, function, functionAddr, monitor));
                    }
                }
            }
            if (!fixupName) {
                if (std::ranges::find(nonFixedFuncs, function) == nonFixedFuncs.end()) {
                    nonFixedFuncs.push_back(function);
                }
            }
        }
        protectedLocs.add(analysisMgr.getProtectedLocations());
        repairDamage(program, repairedCallLocations, protectedLocs, monitor);
        codeChangeSet.add(repairedCallLocations);
        auto addresses = codeChangeSet.getAddresses(true);
        while (addresses.hasNext()) {
            auto address = addresses.next();
            monitor.checkCancelled();
            auto func = program.getFunctionManager().getFunctionContaining(address);
            if (func != nullptr) {
                address = func->getEntryPoint();
            }
            funcsToFixupSet.addRange(address, address);
        }
        for (const auto& function : nonFixedFuncs) {
            auto entryPoint = function->getEntryPoint();
            funcsToFixupSet.deleteRange(entryPoint, entryPoint);
            codeChangeSet.deleteRange(entryPoint, entryPoint);
        }
        if (!funcsToFixupSet.isEmpty()) {
            analysisMgr.functionDefined(funcsToFixupSet);
        }
        if (!codeChangeSet.isEmpty()) {
            analysisMgr.codeDefined(codeChangeSet);
            analysisMgr.blockAdded(codeChangeSet);
        }
        stage.complete(true, "Call-fixup analysis completed");
        return true;
    }
};
}
