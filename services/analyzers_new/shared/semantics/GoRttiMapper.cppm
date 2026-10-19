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
// Module purpose: Transfer the exact Go-program identification predicate used by
// SharedReturnAnalyzer. Go RTTI parsing is outside this selected dependency;
// format names and language names must not replace compiler-spec description.
export module analyzers_new.GoRttiMapper;
import std;
import analyzers_new.model;

export namespace ghidra::app::util::bin::format::golang::rtti {
/// Provides the selected GoRttiMapper predicate without constructing an RTTI mapper.
class GoRttiMapper final {
public:
    /// Identify the Go compiler specification using its exact original description name.
    /// @param program Program whose compiler specification carries the Go marker.
    /// @return True only for the case-sensitive compiler-spec name "golang".
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/golang/rtti/GoRttiMapper.java
    static bool isGolangProgram(ghidra::program::model::listing::Program& program) {
        return program.getCompilerSpec().getCompilerSpecDescription().getCompilerSpecName() == "golang";
    }
};
}
