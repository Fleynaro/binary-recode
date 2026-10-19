/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: translate the package-private one-shot analyzer that creates
// possible pattern-derived functions after disassembly settles. Existing overlap
// and conditional-reference rejection are retained; function creation uses the
// same original command rather than synthesizing function bodies here.
export module analyzers_new.PossibleDelayedFunctionCreator;
import std;
import analyzers_new.model;
import analyzers_new.analyzer;
import analyzers_new.AnalyzerAdapter;
import analyzers_new.task;
import analyzers_new.MessageLog;
import analyzers_new.AnalysisPriority;
import analyzers_new.CreateFunctionCmd;

export namespace ghidra::app::analyzers {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using ghidra::app::services::AnalyzerAdapter;
using ghidra::app::services::AnalysisPriority;
using ghidra::util::task::TaskMonitor;
using ghidra::app::util::importer::MessageLog;
using ghidra::app::cmd::function::CreateFunctionCmd;

/// One-shot deferred creation phase of FunctionStartAnalyzer.
/// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
class PossibleDelayedFunctionCreator final : public AnalyzerAdapter {
public:
    /// Register the exact original title and data-analysis-after priority.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    PossibleDelayedFunctionCreator()
        : AnalyzerAdapter("Function Start Search delayed", AnalysisPriority::DATA_ANALYSIS.after()) {}

    /// Filter conditional targets/overlaps and create the surviving function starts.
    /// @param addedProgram Program receiving bookmarks and function definitions.
    /// @param addedSet Possible function starts found by the pattern analyzer.
    /// @param addedMonitor Original cancellation/progress monitor.
    /// @param addedLog Original message log; unused directly by the source body.
    /// @return True after command completion, including cancellation stopping candidate iteration.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    bool added(Program& addedProgram, AddressSetView const& addedSet,
        TaskMonitor& addedMonitor, MessageLog& addedLog) override {
        auto addresses = addedSet.getAddresses(true);
        AddressSet functionStarts;
        while (addresses.hasNext() && !addedMonitor.isCancelled()) {
            auto address = addresses.next();
            if (hasConditionalReferences(addedProgram, address)) {
                continue;
            }
            auto funcAt = addedProgram.getFunctionManager().getFunctionContaining(address);
            if (funcAt) {
                if (funcAt->getEntryPoint()->equals(address)) {
                    continue;
                }
                auto& bookmarkManager = addedProgram.getBookmarkManager();
                bookmarkManager.setBookmark(address, BookmarkType::ANALYSIS, getName() + " Overlap",
                    "Function exists at probable good function start");
                continue;
            }
            functionStarts.add(address);
        }
        CreateFunctionCmd(functionStarts, false).applyTo(addedProgram, addedMonitor);
        return true;
    }

private:
    /// Reject possible starts having any conditional incoming reference.
    /// @param addedProgram Supplies ordered incoming-reference iteration.
    /// @param address Candidate function start.
    /// @return True when any reference type is conditional.
    /// Original: Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java
    bool hasConditionalReferences(Program& addedProgram, AddressPtr const& address) {
        auto refsTo = addedProgram.getReferenceManager().getReferencesTo(address);
        while (refsTo.hasNext()) {
            auto reference = refsTo.next();
            if (reference->getReferenceType().isConditional()) {
                return true;
            }
        }
        return false;
    }
};
}
