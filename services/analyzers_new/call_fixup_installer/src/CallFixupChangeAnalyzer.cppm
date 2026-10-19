/* ###
 * IP: GHIDRA
 * REVIEWED: YES
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: Preserve the separate function-modifier registration that
// shares the Call-Fixup Installer name and algorithm but has no one-shot action.
export module analyzers_new.CallFixupChangeAnalyzer;
import std;
import analyzers_new.CallFixupAnalyzer;
import analyzers_new.AnalyzerType;

export namespace ghidra::app::plugin::core::disassembler {
/// Routes modifier events to the same repair logic as function-created events.
class CallFixupChangeAnalyzer final : public CallFixupAnalyzer {
    /// Shared visible name does not collapse this distinct analyzer registration.
    static constexpr std::string_view NAME = "Call-Fixup Installer";
public:
    /// Register modifier-event callbacks while leaving one-shot support disabled.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupChangeAnalyzer.java
    CallFixupChangeAnalyzer() : CallFixupAnalyzer(std::string(NAME),
        ghidra::app::services::AnalyzerType::FUNCTION_MODIFIERS_ANALYZER, false) {}
};
}
