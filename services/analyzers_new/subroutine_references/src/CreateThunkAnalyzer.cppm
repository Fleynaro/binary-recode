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
// Module purpose: preserve the distinct priority-202 early-thunk registration
// sharing FunctionAnalyzer's UI name. Its option disables only this early pass,
// and its inherited discovery/body command behavior must remain identical.
export module analyzers_new.CreateThunkAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.FunctionAnalyzer;
import analyzers_new.AnalysisPriority;
import analyzers_new.task;
import analyzers_new.MessageLog;
import analyzers_new.HelpLocation;

export namespace ghidra::app::plugin::core::function {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::app::util::importer;
using ghidra::app::services::AnalysisPriority;
using ghidra::framework::options::Options;
using ghidra::util::task::TaskMonitor;

/// Separate early-thunk analyzer; it inherits normal call discovery unchanged.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/CreateThunkAnalyzer.java
class CreateThunkAnalyzer : public FunctionAnalyzer {
    /// Progress string of the original early pass.
    static constexpr std::string_view FIND_THUNKS_STARTS_MSG = "Create Thunks : ";
    /// Persisted option name shared with the original analyzer settings.
    static constexpr std::string_view OPTION_NAME_CREATE_THUNKS_EARLY = "Create Thunks Early";
    /// Original option documentation.
    static constexpr std::string_view OPTION_DESCRIPTION_CREATE_THUNKS_EARLY = "If checked, create thunk functions early in analysis flow.";
    /// Early creation is enabled unless explicitly changed by user options.
    static constexpr bool OPTION_DEFAULT_CREATE_THUNKS_EARLY_ENABLED = true;

public:
    /// Preserve the original double-after priority and inherited analyzer identity.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/CreateThunkAnalyzer.java
    CreateThunkAnalyzer() : FunctionAnalyzer() {
        setPriority(AnalysisPriority::BLOCK_ANALYSIS.after().after());
        setDefaultEnablement(true);
        createOnlyThunks = OPTION_DEFAULT_CREATE_THUNKS_EARLY_ENABLED;
        analysisMessage = FIND_THUNKS_STARTS_MSG;
    }

    /// Run inherited discovery only when the early-thunk option remains enabled.
    /// @param program Program to analyze.
    /// @param set New instruction notification set.
    /// @param monitor Original progress/cancellation monitor.
    /// @param log Original analysis message log.
    /// @return True for the disabled pass, otherwise the inherited result.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/CreateThunkAnalyzer.java
    bool added(Program& program, AddressSetView const& set, TaskMonitor& monitor, MessageLog& log) override {
        if (!createOnlyThunks) {
            return true;
        }
        return FunctionAnalyzer::added(program, set, monitor, log);
    }

    /// Register the single original setting; the Java help object is not passed.
    /// @param options Mutable analyzer option group.
    /// @param prog Program associated with the options; unused by the Java body.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/CreateThunkAnalyzer.java
    void registerOptions(Options& options, Program& prog) override {
        auto helpLocation = std::make_shared<ghidra::util::HelpLocation>("AutoAnalysisPlugin",
            "Auto_Analysis_Option_Instruction" + std::string(getAnalysisType().toString()));
        // The original constructs this descriptor but passes null to registerOption.
        options.registerOption(OPTION_NAME_CREATE_THUNKS_EARLY, createOnlyThunks, nullptr,
            OPTION_DESCRIPTION_CREATE_THUNKS_EARLY);
    }

    /// Apply the same prior-value fallback used by the original settings callback.
    /// @param options Analyzer option group to read.
    /// @param prog Associated program; unused by the original method.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/CreateThunkAnalyzer.java
    void optionsChanged(Options& options, Program& prog) override {
        createOnlyThunks = options.getBoolean(OPTION_NAME_CREATE_THUNKS_EARLY, createOnlyThunks);
    }
};
}
