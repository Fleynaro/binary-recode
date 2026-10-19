/* ###
 * IP: GHIDRA
 * REVIEWED: YES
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
// Module purpose: preserve the data-triggered companion registration of operand
// reference analysis. All classification logic remains inherited unchanged;
// its explicit no-function-creation hook matches the original active Java body.
export module analyzers_new.DataOperandReferenceAnalyzer;
import std;
import analyzers_new.model;
import analyzers_new.OperandReferenceAnalyzer;
import analyzers_new.AnalysisPriority;
import analyzers_new.AnalyzerType;

export namespace ghidra::app::plugin::core::analysis {
/// Data-notification companion of Reference, registered two priorities later.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/DataOperandReferenceAnalyzer.java
class DataOperandReferenceAnalyzer : public OperandReferenceAnalyzer {
    /// Original analyzer option-group identity.
    static constexpr std::string_view NAME = "Data Reference";
    /// Original registration description.
    static constexpr std::string_view DESCRIPTION = "Analyzes data referenced by data.";
public:
    /// Register the data callback and original two-after reference-analysis priority.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/DataOperandReferenceAnalyzer.java
    DataOperandReferenceAnalyzer()
        : OperandReferenceAnalyzer(std::string(NAME), std::string(DESCRIPTION), ghidra::app::services::AnalyzerType::DATA_ANALYZER) {
        setPriority(ghidra::app::services::AnalysisPriority::REFERENCE_ANALYSIS.after().after());
    }
protected:
    /// Preserve the original explicit policy that data pointers do not create functions.
    /// @param program Program containing discovered code; unused by the Java method.
    /// @param functionStarts Potential function starts; deliberately unused upstream.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/DataOperandReferenceAnalyzer.java
    void createFunctions(ghidra::program::model::listing::Program& program,
        ghidra::program::model::address::AddressSet const& functionStarts) override {
        // The original override contains no active statements.
    }
};
}
