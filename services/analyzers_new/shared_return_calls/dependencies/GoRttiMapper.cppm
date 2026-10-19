/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: Supply SharedReturnAnalyzer's original Go-program eligibility predicate
// without pulling the Go RTTI parser, build-info reader, or markup framework into this analyzer.
export module analyzers_new.shared_return_calls.GoRttiMapper;
import std;
import analyzers_new.model;

export namespace ghidra::app::plugin::core::function::dependencies {

/// Provides the narrow source GoRttiMapper guard without colliding with the broader shared helper.
class GoRttiMapper final {
public:
    /// Match the exact compiler-spec description name used by the original Go gate.
    /// @param program Program whose selected compiler specification is inspected.
    /// @return True only when its compiler-spec description name equals "golang" exactly.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/golang/rtti/GoRttiMapper.java (isGolangProgram)
    static bool isGolangProgram(ghidra::program::model::listing::Program& program) {
        return program.getCompilerSpec().getCompilerSpecDescription().getCompilerSpecName() == "golang";
    }
};
}
