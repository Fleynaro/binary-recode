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
// Module purpose: Preserve all six original scheduler trigger categories and
// display strings. Function creation, modifier changes and signature changes
// are different categories even when registered analyzers share the same name.
export module analyzers_new.AnalyzerType;
import std;

export namespace ghidra::app::services {

/// Immutable Java enum handles for distinct event-routing categories.
class AnalyzerType final {
    /// Original display name; unique for each fixed enum instance.
    std::string_view name_;
    /// Original description used in analyzer registration and diagnostics.
    std::string_view description_;

    /// Construct a fixed Java enum value with its original display metadata.
    /// @param name Unique original display name, stored with static lifetime.
    /// @param description Original user-facing explanation of the triggering event.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerType.java
    constexpr AnalyzerType(std::string_view name, std::string_view description)
        : name_(name), description_(description) {}

public:
    /// Receives memory-byte additions, including the separate full EXTERNAL-space notification.
    static const AnalyzerType BYTE_ANALYZER;
    /// Receives newly defined instructions, not arbitrary reference insertions.
    static const AnalyzerType INSTRUCTION_ANALYZER;
    /// Receives newly defined functions or body changes.
    static const AnalyzerType FUNCTION_ANALYZER;
    /// Receives thunk/inline/no-return/call-fixup/purge attribute changes.
    static const AnalyzerType FUNCTION_MODIFIERS_ANALYZER;
    /// Receives parameter and return-signature changes.
    static const AnalyzerType FUNCTION_SIGNATURES_ANALYZER;
    /// Receives defined-data notifications independently of instruction notifications.
    static const AnalyzerType DATA_ANALYZER;

    /// Return the original category display name for registration and diagnostics.
    /// @return Static-lifetime Java enum display text, preserving spelling and case.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerType.java
    [[nodiscard]] std::string_view getName() const noexcept { return name_; }

    /// Return the original explanation of this category's trigger.
    /// @return Static-lifetime Java description text.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerType.java
    [[nodiscard]] std::string_view getDescription() const noexcept { return description_; }

    /// Preserve Java's display-name string representation rather than the enum identifier.
    /// @return The exact same text as getName.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerType.java
    [[nodiscard]] std::string_view toString() const noexcept { return name_; }

    /// Model Java enum identity for copied immutable handles; private construction keeps names unique.
    /// @param other Another fixed scheduler category.
    /// @return True exactly when both handles denote the same original enum value.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerType.java
    [[nodiscard]] bool operator==(const AnalyzerType& other) const noexcept { return name_ == other.name_; }

    /// Retain Java's generated enum values order without sharing a mutable returned array.
    /// @return A new ordered array of stable pointers to all six fixed enum instances.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerType.java
    [[nodiscard]] static std::array<const AnalyzerType*, 6> values() noexcept {
        return {&BYTE_ANALYZER, &INSTRUCTION_ANALYZER, &FUNCTION_ANALYZER,
                &FUNCTION_MODIFIERS_ANALYZER, &FUNCTION_SIGNATURES_ANALYZER, &DATA_ANALYZER};
    }
};

inline const AnalyzerType AnalyzerType::BYTE_ANALYZER{"Byte Analyzer", "Triggered when bytes are added (memory block added)."};
inline const AnalyzerType AnalyzerType::INSTRUCTION_ANALYZER{"Instructions Analyzer", "Triggered when instructions are created."};
inline const AnalyzerType AnalyzerType::FUNCTION_ANALYZER{"Function Analyzer", "Triggered when functions are created."};
inline const AnalyzerType AnalyzerType::FUNCTION_MODIFIERS_ANALYZER{"Function-modifiers Analyzer", "Triggered when a function's modifier changes"};
inline const AnalyzerType AnalyzerType::FUNCTION_SIGNATURES_ANALYZER{"Function-Signatures Analyzer", "Triggered when a function's signature changes."};
inline const AnalyzerType AnalyzerType::DATA_ANALYZER{"Data Analyzer", "Triggered when data is created."};

} // namespace ghidra::app::services
