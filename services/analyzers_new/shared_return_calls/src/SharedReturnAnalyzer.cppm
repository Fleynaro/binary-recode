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
// Module purpose: Preserve Shared Return Calls registration, language-dependent
// defaults, and option mutations, then invoke the original two-pass command.
// Its callback intentionally invokes the command overload with its own monitor,
// rather than passing the analyzer monitor which Java does not propagate here.
export module analyzers_new.SharedReturnAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.analyzer;
import analyzers_new.MessageLog;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;
import analyzers_new.SharedReturnAnalysisCmd;
import analyzers_new.shared_return_calls.GoRttiMapper;
import analyzers_new.HelpLocation;
import analyzers_new.AnalyzerTelemetry;

export namespace ghidra::app::plugin::core::function {
using namespace ghidra::app::services;
using namespace ghidra::program::model::address;
using ghidra::program::model::listing::Program;
using ghidra::framework::options::Options;
using ghidra::util::task::TaskMonitor;
using ghidra::app::util::importer::MessageLog;
using ghidra::app::cmd::analysis::SharedReturnAnalysisCmd;
using ghidra::app::plugin::core::function::dependencies::GoRttiMapper;
using ghidra::app::plugin::core::analysis::AnalyzerTelemetry;

/// Registers function-created callbacks for the original shared-return command.
/// Options persist on the analyzer instance and language defaults can update them.
class SharedReturnAnalyzer : public AbstractAnalyzer {
    /// Original visible analyzer name and option group.
    static constexpr std::string_view NAME = "Shared Return Calls";
protected:
    /// Original detailed description, retained for analysis-profile metadata.
    static constexpr std::string_view DESCRIPTION =
        "Converts branches to calls, followed by an immediate return, when the destination is a function.  "
        "Since this analysis is triggered by the creation of the destination function, "
        "the one-shot analysis action can be used if functions were created while this "
        "analyzer was disabled or not present.";
private:
    /// Original contiguous-functions option key.
    static constexpr std::string_view OPTION_NAME_ASSUME_CONTIGUOUS_FUNCTIONS = "Assume Contiguous Functions Only";
    /// Original conditional-branch option key, independent of contiguity.
    static constexpr std::string_view OPTION_NAME_CONSIDER_CONDITIONAL_BRANCHES_FUNCTIONS = "Allow Conditional Jumps";
    /// Original help text describing the contiguous-function assumption.
    static constexpr std::string_view OPTION_DESCRIPTION_ASSUME_CONTIGUOUS_FUNCTIONS =
        "Signals to assume all function bodies are contiguous "
        "and all jumps across other functions should be treated as a call-return.";
    /// Original help text for admitting conditional branches.
    static constexpr std::string_view OPTION_DESCRIPTION_CONSIDER_CONDITIONAL_BRANCHES_FUNCTIONS =
        "Signals to allow conditional jumps to be consider for "
        "shared return jumps to other functions.";
    /// Original enabled default for the contiguous-body assumption.
    static constexpr bool OPTION_DEFAULT_ASSUME_CONTIGUOUS_FUNCTIONS_ENABLED = true;
    /// Original disabled default for conditional shared-return branches.
    static constexpr bool OPTION_DEFAULT_CONSIDER_CONDITIONAL_BRANCHES_ENABLED = false;
    /// Effective contiguous-body option, possibly changed by a processor property.
    bool assumeContiguousFunctions = OPTION_DEFAULT_ASSUME_CONTIGUOUS_FUNCTIONS_ENABLED;
    /// Effective conditional-branch option, changed only through analyzer options.
    bool considerConditionalBranches = OPTION_DEFAULT_CONSIDER_CONDITIONAL_BRANCHES_ENABLED;

public:
    /// Register the normal function-created analyzer with its original name.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java
    SharedReturnAnalyzer() : SharedReturnAnalyzer(std::string(NAME), std::string(DESCRIPTION),
        AnalyzerType::FUNCTION_ANALYZER) {}

    /// Register a source-compatible named/type variant at priority 398.
    /// @param name Analyzer name used by scheduler ordering and the options group.
    /// @param description Analyzer description retained in profile metadata.
    /// @param analyzerType Original event category for this registration.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java
    SharedReturnAnalyzer(std::string name, std::string description, AnalyzerType analyzerType)
        : AbstractAnalyzer(std::move(name), std::move(description), analyzerType) {
        setPriority(AnalysisPriority::CODE_ANALYSIS.before().before());
        setSupportsOneTimeAnalysis();
    }

    /// Process notified function entries through a command with its original monitor boundary.
    /// @param program Program whose instruction flow overrides may change.
    /// @param set Notified destination-function addresses, retained until command return.
    /// @param monitor Analyzer monitor; Java does not forward it into this command.
    /// @param log Analyzer message log; the command does not append messages here.
    /// @return True unconditionally after the original command completes.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java
    bool added(Program& program, const AddressSetView& set, TaskMonitor& monitor, MessageLog& log) override {
        auto stage = AnalyzerTelemetry::beginStage("analyzer.shared_return_calls", getName(),
            program, set, monitor, "Shared-return analysis completed");
        SharedReturnAnalysisCmd cmd(set, assumeContiguousFunctions, considerConditionalBranches);
        cmd.applyTo(program);
        stage.complete(true, "Shared-return analysis completed");
        return true;
    }

    /// Apply processor defaults and disable shared returns for the Go compiler specification.
    /// @param program Program whose language and compiler-spec metadata are inspected.
    /// @return Effective shared-return enablement; may mutate contiguous-function default.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java
    bool getDefaultEnablement(Program& program) override {
        auto& language = program.getLanguage();
        bool sharedReturnEnabled = language.getPropertyAsBoolean("enableSharedReturnAnalysis", true);
        if (GoRttiMapper::isGolangProgram(program)) {
            sharedReturnEnabled = false;
        }
        bool contiguousFunctionsEnabled = language.getPropertyAsBoolean(
            "enableContiguousFunctionsOnly", assumeContiguousFunctions);
        assumeContiguousFunctions = contiguousFunctionsEnabled;
        return sharedReturnEnabled;
    }

    /// Register the two original options using the shared auto-analysis help anchor.
    /// @param options Mutable analyzer-local option group.
    /// @param program Original callback parameter, unused by this registration.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java
    void registerOptions(Options& options, Program& program) override {
        ghidra::util::HelpLocation helpLocation("AutoAnalysisPlugin", "Auto_Analysis_Option_Instructions");
        options.registerOption(OPTION_NAME_ASSUME_CONTIGUOUS_FUNCTIONS, assumeContiguousFunctions,
            helpLocation, OPTION_DESCRIPTION_ASSUME_CONTIGUOUS_FUNCTIONS);
        options.registerOption(OPTION_NAME_CONSIDER_CONDITIONAL_BRANCHES_FUNCTIONS,
            considerConditionalBranches, helpLocation,
            OPTION_DESCRIPTION_CONSIDER_CONDITIONAL_BRANCHES_FUNCTIONS);
    }

    /// Refresh effective options while retaining the current language-derived fallback.
    /// @param options Analyzer-local option values read after registration.
    /// @param program Original callback parameter, unused by this refresh.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java
    void optionsChanged(Options& options, Program& program) override {
        assumeContiguousFunctions = options.getBoolean(OPTION_NAME_ASSUME_CONTIGUOUS_FUNCTIONS,
            assumeContiguousFunctions);
        considerConditionalBranches = options.getBoolean(
            OPTION_NAME_CONSIDER_CONDITIONAL_BRANCHES_FUNCTIONS, considerConditionalBranches);
    }
};
}
