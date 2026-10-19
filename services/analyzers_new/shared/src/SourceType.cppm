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
// C++23 translation of Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java
// Module purpose: Retain source precedence independently of serialization IDs.
// ANALYSIS and AI have equal priority but different identities; collapsing them
// or comparing storage IDs would change replacement of symbols and references.
export module analyzers_new.SourceType;
import std;

export namespace ghidra::program::model::symbol {

/// Immutable Java enum values with stable storage IDs and explicit precedence.
class SourceType final {
    /// User-visible Java display string, backed by a static literal.
    std::string_view displayString_;
    /// Persistent Ghidra ID; it deliberately differs from priority and declaration order.
    std::int32_t storageId_;
    /// Protection priority; higher values protect stronger user/import markup.
    std::int32_t priority_;

    /// Construct one of the fixed Java enum instances.
    /// @param displayString Original user-visible label with static lifetime.
    /// @param priority Precedence, with ANALYSIS and AI both equal to two.
    /// @param storageId Stable serialized identifier, never inferred from declaration order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java
    constexpr SourceType(std::string_view displayString, std::int32_t priority, std::int32_t storageId)
        : displayString_(displayString), storageId_(storageId), priority_(priority) {}

public:
    /// Dynamically generated markup: priority one, storage ID two.
    static const SourceType DEFAULT;
    /// Analyzer-produced markup: priority two, storage ID zero.
    static const SourceType ANALYSIS;
    /// AI-produced markup: priority two, storage ID four; distinct from ANALYSIS.
    static const SourceType AI;
    /// Reliable imported markup: priority three, storage ID three.
    static const SourceType IMPORTED;
    /// User-produced markup: priority four, storage ID one.
    static const SourceType USER_DEFINED;

    /// Decode the fixed storage map, rejecting every undefined positive or negative ID.
    /// @param storageId Serialized Ghidra source identity.
    /// @return Reference to the corresponding static enum instance.
    /// @throws std::out_of_range For an unknown ID, corresponding to NoSuchElementException.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java
    [[nodiscard]] static const SourceType& getSourceType(std::int32_t storageId) {
        const SourceType* const sources[] = {&ANALYSIS, &USER_DEFINED, &DEFAULT, &IMPORTED, &AI};
        if (storageId >= 0 && static_cast<std::size_t>(storageId) < std::size(sources)) {
            return *sources[storageId];
        }
        // Retain the original diagnostic spelling for a mechanically comparable failure.
        throw std::out_of_range("SourceType storgae ID not defined: " + std::to_string(storageId));
    }

    /// Read precedence independently of enum identity.
    /// @return One through four, with two shared by ANALYSIS and AI.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java
    [[nodiscard]] std::int32_t getPriority() const noexcept { return priority_; }

    /// Read the immutable serialized source identity.
    /// @return Stable Ghidra storage ID.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java
    [[nodiscard]] std::int32_t getStorageId() const noexcept { return storageId_; }

    /// Read the original enum display text without allocating or changing case.
    /// @return Static-lifetime user-visible label.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java
    [[nodiscard]] std::string_view getDisplayString() const noexcept { return displayString_; }

    /// Decide whether this markup may outrank another source's precedence.
    /// @param source Source whose precedence is compared, not its storage ID.
    /// @return True only for strictly greater precedence.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java
    [[nodiscard]] bool isHigherPriorityThan(const SourceType& source) const noexcept { return priority_ > source.priority_; }

    /// Decide whether this source has equal or greater protection.
    /// @param source Source to compare by precedence.
    /// @return True also for the distinct ANALYSIS and AI values.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java
    [[nodiscard]] bool isHigherOrEqualPriorityThan(const SourceType& source) const noexcept { return priority_ >= source.priority_; }

    /// Decide whether another source has strictly greater protection.
    /// @param source Source to compare by precedence.
    /// @return True only for strictly smaller precedence.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java
    [[nodiscard]] bool isLowerPriorityThan(const SourceType& source) const noexcept { return priority_ < source.priority_; }

    /// Decide whether this source has equal or smaller protection.
    /// @param source Source to compare by precedence.
    /// @return True also for the distinct ANALYSIS and AI values.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java
    [[nodiscard]] bool isLowerOrEqualPriorityThan(const SourceType& source) const noexcept { return priority_ <= source.priority_; }

    /// Model Java enum identity, preserving AI versus ANALYSIS despite equal priority.
    /// @param other Another immutable enum handle.
    /// @return True only for equal serialized identities.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java
    [[nodiscard]] bool operator==(const SourceType& other) const noexcept { return storageId_ == other.storageId_; }
};

inline const SourceType SourceType::DEFAULT{"Default", 1, 2};
inline const SourceType SourceType::ANALYSIS{"Analysis", 2, 0};
inline const SourceType SourceType::AI{"AI", 2, 4};
inline const SourceType SourceType::IMPORTED{"Imported", 3, 3};
inline const SourceType SourceType::USER_DEFINED{"User Defined", 4, 1};

} // namespace ghidra::program::model::symbol
