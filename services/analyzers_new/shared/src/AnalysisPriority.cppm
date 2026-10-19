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
// C++23 translation of Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java
// Module purpose: Preserve Ghidra's analysis priority arithmetic and object identity.
// An EntryPointAnalyzer compares its priority to the BLOCK_ANALYSIS singleton by
// identity, so copying this C++ handle must retain the original Java object while
// before/after/getNext must allocate a distinct identity, even for equal numbers.
export module analyzers_new.AnalysisPriority;
import std;

export namespace ghidra::app::services {

/// Immutable shared handles model Java priority objects, including nullable names and identity.
class AnalysisPriority final {
    /// Heap-owned Java-object analogue; handles copied by callers share this exact identity.
    struct State final {
        /// Absent for the numeric-only constructor; Java concatenation still renders it as "null".
        std::optional<std::string> name;
        /// Java's signed 32-bit priority; a smaller value executes earlier.
        std::int32_t priority;
    };
    /// Owns the object's lifetime independently of copies held by queued commands.
    std::shared_ptr<const State> state_;

    /// Apply Java int addition without invoking C++ signed-overflow undefined behavior.
    /// @param value Existing signed priority.
    /// @param delta Signed priority adjustment, interpreted modulo 2^32.
    /// @return The Java int result, including two's-complement wrapping.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java
    static std::int32_t add(std::int32_t value, std::int32_t delta) noexcept {
        return std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(value) + static_cast<std::uint32_t>(delta));
    }

public:
    /// First ordinary format-analysis singleton, numeric priority 100.
    static const AnalysisPriority FORMAT_ANALYSIS;
    /// Initial memory and entry-point stage, numeric priority 200.
    static const AnalysisPriority BLOCK_ANALYSIS;
    /// Ordinary disassembly-command stage, numeric priority 300.
    static const AnalysisPriority DISASSEMBLY;
    /// Instruction-analysis stage, numeric priority 400.
    static const AnalysisPriority CODE_ANALYSIS;
    /// Function-analysis stage, numeric priority 500.
    static const AnalysisPriority FUNCTION_ANALYSIS;
    /// Reference-analysis stage, numeric priority 600.
    static const AnalysisPriority REFERENCE_ANALYSIS;
    /// Data-analysis stage, numeric priority 700.
    static const AnalysisPriority DATA_ANALYSIS;
    /// Function-identification stage, numeric priority 800.
    static const AnalysisPriority FUNCTION_ID_ANALYSIS;
    /// Original misspelled API name is retained; numeric priority 900.
    static const AnalysisPriority DATA_TYPE_PROPOGATION;
    /// Last speculative-analysis singleton, numeric priority 10000.
    static const AnalysisPriority LOW_PRIORITY;
    /// Priority one prevents highest-priority work from yielding to ordinary tasks.
    static const AnalysisPriority HIGHEST_PRIORITY;

    /// Allocate a fresh numeric-only Java priority object.
    /// @param priority Signed priority value; no validation or clamping is performed in Java.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java
    explicit AnalysisPriority(std::int32_t priority) : AnalysisPriority(std::nullopt, priority) {}

    /// Allocate a fresh named Java priority object; null and empty names remain distinct.
    /// @param name Optional label, omitted by toString only when null.
    /// @param priority Signed numeric execution priority.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java
    AnalysisPriority(std::optional<std::string> name, std::int32_t priority)
        : state_(std::make_shared<State>(State{std::move(name), priority})) {}

    /// Expose the unchanged Java signed priority.
    /// @return Numeric queue priority; lower numbers execute first.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java
    [[nodiscard]] std::int32_t priority() const noexcept { return state_->priority; }

    /// Allocate a distinct priority object one numeric step earlier.
    /// @return New object with Java string concatenation and wrapping subtraction.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java
    [[nodiscard]] AnalysisPriority before() const {
        return AnalysisPriority(state_->name.value_or("null") + "-", add(priority(), -1));
    }

    /// Allocate a distinct priority object one numeric step later.
    /// @return New object; its label is suffixed with "+" even when the old label is null.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java
    [[nodiscard]] AnalysisPriority after() const {
        return AnalysisPriority(state_->name.value_or("null") + "+", add(priority(), 1));
    }

    /// Allocate the first major priority with its exact Java numeric value.
    /// @param name Nullable label for the newly allocated object.
    /// @return New priority object with value 100.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java
    [[nodiscard]] static AnalysisPriority getInitial(std::optional<std::string> name) {
        return AnalysisPriority(std::move(name), 100);
    }

    /// Allocate the next major priority without modifying this object.
    /// @param nextName Nullable replacement label rather than a suffix.
    /// @return New priority object 100 numeric steps after this one, with Java overflow.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java
    [[nodiscard]] AnalysisPriority getNext(std::optional<std::string> nextName) const {
        return AnalysisPriority(std::move(nextName), add(priority(), 100));
    }

    /// Render the original diagnostic representation, including its two spaces.
    /// @return "[name]  number" for a present name, or "number" for a null name.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java
    [[nodiscard]] std::string toString() const {
        std::string buffer;
        if (state_->name) {
            // Java distinguishes null from an empty label and emits brackets for the latter.
            buffer.append("[").append(*state_->name).append("]  ");
        }
        buffer.append(std::to_string(priority()));
        return buffer;
    }

    /// Preserve Java reference equality used by EntryPointAnalyzer's deferred-work branch.
    /// @param other Another handle to compare by object identity, never numeric value.
    /// @return True only for handles sharing the same original allocation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java
    [[nodiscard]] bool operator==(const AnalysisPriority& other) const noexcept { return state_ == other.state_; }
};

inline const AnalysisPriority AnalysisPriority::FORMAT_ANALYSIS = AnalysisPriority::getInitial("FORMAT");
inline const AnalysisPriority AnalysisPriority::BLOCK_ANALYSIS = FORMAT_ANALYSIS.getNext("BLOCK");
inline const AnalysisPriority AnalysisPriority::DISASSEMBLY = BLOCK_ANALYSIS.getNext("DISASSEMBLY");
inline const AnalysisPriority AnalysisPriority::CODE_ANALYSIS = DISASSEMBLY.getNext("CODE");
inline const AnalysisPriority AnalysisPriority::FUNCTION_ANALYSIS = CODE_ANALYSIS.getNext("FUNCTION");
inline const AnalysisPriority AnalysisPriority::REFERENCE_ANALYSIS = FUNCTION_ANALYSIS.getNext("REFERENCE");
inline const AnalysisPriority AnalysisPriority::DATA_ANALYSIS = REFERENCE_ANALYSIS.getNext("DATA");
inline const AnalysisPriority AnalysisPriority::FUNCTION_ID_ANALYSIS = DATA_ANALYSIS.getNext("FUNCTION ID");
inline const AnalysisPriority AnalysisPriority::DATA_TYPE_PROPOGATION = FUNCTION_ID_ANALYSIS.getNext("DATA TYPE PROPOGATION");
inline const AnalysisPriority AnalysisPriority::LOW_PRIORITY{"LOW", 10000};
inline const AnalysisPriority AnalysisPriority::HIGHEST_PRIORITY{"HIGH", 1};

} // namespace ghidra::app::services
