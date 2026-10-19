/* ###
 * IP: GHIDRA
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: translate FunctionAnalyzer's call-reference discovery without
// replacing Ghidra's placeholder filtering or early-thunk companion behavior.
// It consumes instruction notifications and schedules the original function
// command through AutoAnalysisManager; listing/model mutations belong to those
// dependencies. Address object identity in fallthroughCall is intentional.
export module analyzers_new.FunctionAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.analyzer;
import analyzers_new.task;
import analyzers_new.MessageLog;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;
import analyzers_new.reference_types;
import analyzers_new.analysis;
import analyzers_new.CreateThunkFunctionCmd;

export namespace ghidra::app::plugin::core::function {
using namespace ghidra::app::services;
using namespace ghidra::app::util::importer;
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::symbol;
using ghidra::util::task::TaskMonitor;
using ghidra::app::plugin::core::analysis::AutoAnalysisManager;
using ghidra::app::cmd::function::CreateThunkFunctionCmd;

/// Instruction-triggered call discovery; the manager owns deferred body creation.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java
class FunctionAnalyzer : public AbstractAnalyzer {
    /// Exact original progress prefix, also overridden by CreateThunkAnalyzer.
    static constexpr std::string_view FIND_FUNCTION_STARTS_MSG = "Find Function Starts : ";
    /// Shared UI/option identity of the normal and early-thunk analyzers.
    static constexpr std::string_view NAME = "Subroutine References";
    /// Original registration description.
    static constexpr std::string_view DESCRIPTION = "Create Function definitions for code that is called.";
    /// Progress updates occur after 257 sources, preserving the original strict comparison.
    static constexpr std::int32_t NOTIFICATION_INTERVAL = 256;

protected:
    /// Restricts discovered starts to actual thunks for the companion registration.
    bool createOnlyThunks = false;
    /// Progress prefix retains its original trailing spaces.
    std::string analysisMessage{FIND_FUNCTION_STARTS_MSG};

public:
    /// Register the instruction analyzer immediately before ordinary code analysis.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java
    FunctionAnalyzer() : AbstractAnalyzer(std::string(NAME), std::string(DESCRIPTION), AnalyzerType::INSTRUCTION_ANALYZER) {
        setPriority(AnalysisPriority::CODE_ANALYSIS.before());
        setDefaultEnablement(true);
    }

    /// Gather call destinations, retain repairable placeholders, and schedule creation.
    /// @param program Program whose instructions and call references are examined.
    /// @param set Newly defined instruction addresses; copied for progress subtraction.
    /// @param monitor Cancellation and original progress/message sink.
    /// @param log Original analysis log; the Java method performs no direct logging.
    /// @return True, including cancellation observed by the source-iteration guard.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java
    bool added(Program& program, AddressSetView const& set, TaskMonitor& monitor, MessageLog& log) override {
        auto& mgr = program.getReferenceManager();
        auto& listing = program.getListing();
        AddressSet funcStarts;
        std::int32_t count = 0;
        auto initial_count = set.getNumAddresses();
        monitor.initialize(initial_count);
        AddressSet leftSet(set);

        auto iter = mgr.getReferenceSourceIterator(set, true);
        while (!monitor.isCancelled() && iter.hasNext()) {
            auto addr = iter.next();
            ++count;
            if (count > NOTIFICATION_INTERVAL) {
                leftSet.deleteRange(leftSet.getMinAddress(), addr);
                monitor.setProgress(initial_count - leftSet.getNumAddresses());
                monitor.setMessage(analysisMessage + addr->toString());
                count = 0;
            }
            auto instr = listing.getInstructionAt(addr);
            if (!instr) {
                continue;
            }
            if (!instr->getFlowType().isCall()) {
                continue;
            }
            auto refs = mgr.getFlowReferencesFrom(addr);
            for (auto const& ref : refs) {
                if (ref->getReferenceType().isCall()) {
                    auto entryAddr = ref->getToAddress();
                    // Calls to their own fallthrough are commonly PC materialization.
                    if (fallthroughCall(program, ref)) {
                        continue;
                    }
                    funcStarts.addRange(entryAddr, entryAddr);
                }
            }
        }

        auto symIter = program.getSymbolTable().getSymbols(funcStarts, SymbolType::FUNCTION, true);
        AddressSet funcEntryPoints;
        while (symIter.hasNext()) {
            auto funcSymbol = symIter.next();
            if (isPlaceHolderFunctionThatShouldBeFixed(program, listing, funcSymbol)) {
                continue;
            }
            funcEntryPoints.addRange(funcSymbol->getAddress(), funcSymbol->getAddress());
        }
        funcStarts.deleteSet(funcEntryPoints);

        if (createOnlyThunks && !funcStarts.isEmpty()) {
            AddressSet thunkStarts;
            auto iterator = funcStarts.getAddresses(true);
            while (iterator.hasNext()) {
                auto entry = iterator.next();
                auto thunkedAddr = CreateThunkFunctionCmd::getThunkedAddr(program, entry, true);
                if (thunkedAddr) {
                    thunkStarts.add(entry);
                }
            }
            funcStarts = std::move(thunkStarts);
        }
        if (!funcStarts.isEmpty()) {
            auto& amgr = AutoAnalysisManager::getAnalysisManager(program);
            amgr.createFunction(funcStarts, false);
        }
        return true;
    }

private:
    /// Recognize importer-created one-byte function bodies that need reconstruction.
    /// @param program Supplies the function manager for the symbol address.
    /// @param listing Supplies the actual entry instruction, if one exists.
    /// @param funcSymbol Existing function symbol under consideration.
    /// @return True only when the one-address body excludes an instruction or its flow.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java
    bool isPlaceHolderFunctionThatShouldBeFixed(Program& program, Listing& listing, SymbolPtr const& funcSymbol) {
        auto func = program.getFunctionManager().getFunctionAt(funcSymbol->getAddress());
        if (!func) {
            return false;
        }
        if (func->getBody().getNumAddresses() > 1) {
            return false;
        }
        auto instr = listing.getInstructionAt(func->getEntryPoint());
        if (!instr) {
            return false;
        }
        if (instr->getLength() > 1 || !instr->getFlowType().isTerminal()) {
            return true;
        }
        return false;
    }

    /// Preserve Java's object-identity test for a call's fallthrough destination.
    /// @param program Supplies the calling instruction.
    /// @param ref Call reference whose source and destination remain alive for this call.
    /// @return True when the fallthrough and reference target are the same address object.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java
    bool fallthroughCall(Program& program, ReferencePtr const& ref) {
        auto from = ref->getFromAddress();
        auto instr = program.getListing().getInstructionAt(from);
        if (!instr) {
            return false;
        }
        // Deliberately do not replace Java == with Address::equals.
        if (instr->getFallThrough() == ref->getToAddress()) {
            return true;
        }
        return false;
    }
};
}
