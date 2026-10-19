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
// C++23 translation of Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
// Module purpose: Preserve each independent Ghidra flow predicate rather than
// inferring them from opcode categories. Call-return overrides, computed calls,
// conditional terminal instructions and INDIRECTION retain their original flags.
export module analyzers_new.reference_types:FlowType;
import :RefType;
import std;

export namespace ghidra::program::model::symbol {
/// Final immutable flow type assembled only by its original nested Builder.
class FlowType final : public RefType {
public:
    /// Accumulate exactly the Java builder flags before creating a distinct flow object.
    class Builder final {
        friend class FlowType;
        /// Original signed-byte reference storage ID.
        std::int8_t type_;
        /// Name copied into the finished immutable flow type.
        std::string name_;
        /// Whether execution may continue at the instruction's fallthrough address.
        bool hasFall_{};
        /// Whether the flow calls another subroutine.
        bool isCall_{};
        /// Whether the flow jumps to another instruction.
        bool isJump_{};
        /// Whether this instruction terminates the current subroutine flow.
        bool isTerminal_{};
        /// Whether destination computation is dynamic rather than direct.
        bool isComputed_{};
        /// Whether taking this flow is conditional.
        bool isConditional_{};
        /// Whether this type represents a primary-reference override.
        bool isOverride_{};
    public:
        /// Start a builder with all flags false, matching Java's explicit defaults.
        /// @param type Original signed-byte storage ID.
        /// @param name Internal name copied into the finished object.
        /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
        Builder(std::int8_t type, std::string name) : type_(type), name_(std::move(name)) {}

        /// Enable fallthrough without changing any other independent flag.
        /// @return This same builder for Java-style chaining; valid until its owning expression ends.
        /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
        Builder& setHasFall() noexcept { hasFall_ = true; return *this; }
        /// Enable call semantics without implying fallthrough or terminal behavior.
        /// @return This same builder.
        /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
        Builder& setIsCall() noexcept { isCall_ = true; return *this; }
        /// Enable jump semantics without implying computed or conditional behavior.
        /// @return This same builder.
        /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
        Builder& setIsJump() noexcept { isJump_ = true; return *this; }
        /// Mark the flow terminal without silently clearing any other flag.
        /// @return This same builder.
        /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
        Builder& setIsTerminal() noexcept { isTerminal_ = true; return *this; }
        /// Mark a dynamically computed destination without deciding call versus jump.
        /// @return This same builder.
        /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
        Builder& setIsComputed() noexcept { isComputed_ = true; return *this; }
        /// Enable conditional behavior independently of the fallthrough flag.
        /// @return This same builder.
        /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
        Builder& setIsConditional() noexcept { isConditional_ = true; return *this; }
        /// Mark the type as a primary-reference override.
        /// @return This same builder.
        /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
        Builder& setIsOverride() noexcept { isOverride_ = true; return *this; }
        /// Create a distinct immutable object, preserving every independent flag.
        /// @return New flow object; guaranteed copy elision retains its new Java identity.
        /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
        [[nodiscard]] FlowType build() const { return FlowType(*this); }
    };

private:
    /// Immutable fallthrough flag copied exactly from the builder.
    const bool hasFall_;
    /// Immutable call flag copied exactly from the builder.
    const bool isCall_;
    /// Immutable jump flag copied exactly from the builder.
    const bool isJump_;
    /// Immutable terminal flag copied exactly from the builder.
    const bool isTerminal_;
    /// Immutable conditional flag copied exactly from the builder.
    const bool isConditional_;
    /// Immutable computed-destination flag copied exactly from the builder.
    const bool isComputed_;
    /// Immutable primary-reference override flag copied exactly from the builder.
    const bool isOverride_;

    /// Snapshot the original builder without coupling any independently set flags.
    /// @param builder Builder whose name, ID and all seven flags are copied.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
    explicit FlowType(const Builder& builder)
        : RefType(builder.type_, builder.name_), hasFall_(builder.hasFall_), isCall_(builder.isCall_),
          isJump_(builder.isJump_), isTerminal_(builder.isTerminal_), isConditional_(builder.isConditional_),
          isComputed_(builder.isComputed_), isOverride_(builder.isOverride_) {}

public:
    /// Read the independent fallthrough flag.
    /// @return The original hasFall value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
    [[nodiscard]] bool hasFallthrough() const noexcept override { return hasFall_; }
    /// Read call semantics without implying fallthrough.
    /// @return The original isCall value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
    [[nodiscard]] bool isCall() const noexcept override { return isCall_; }
    /// Read destination computation semantics independently of call versus jump.
    /// @return The original isComputed value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
    [[nodiscard]] bool isComputed() const noexcept override { return isComputed_; }
    /// Read conditionality independently of terminal and fallthrough flags.
    /// @return The original isConditional value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
    [[nodiscard]] bool isConditional() const noexcept override { return isConditional_; }
    /// Identify every instance as flow, including INVALID, FLOW and INDIRECTION.
    /// @return True for every FlowType instance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
    [[nodiscard]] bool isFlow() const noexcept override { return true; }
    /// Read the independent jump flag.
    /// @return The original isJump value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
    [[nodiscard]] bool isJump() const noexcept override { return isJump_; }
    /// Read terminal semantics, retaining terminal calls and jumps.
    /// @return The original isTerminal value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
    [[nodiscard]] bool isTerminal() const noexcept override { return isTerminal_; }
    /// Preserve the original spelling and complement of the conditional flag.
    /// @return True when the original conditional flag is false.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
    [[nodiscard]] bool isUnConditional() const noexcept override { return !isConditional_; }
    /// Read primary-reference override semantics independently of other flags.
    /// @return The original isOverride value.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java
    [[nodiscard]] bool isOverride() const noexcept override { return isOverride_; }
};
} // namespace ghidra::program::model::symbol
