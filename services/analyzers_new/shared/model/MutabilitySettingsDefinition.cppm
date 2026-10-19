/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: translate every source mutability setting method, including
// invalid-choice clearing, absent-value NORMAL fallback and exact serialized keys.
export module analyzers_new.model:MutabilitySettingsDefinition;
import std;
export import :EnumSettingsDefinition;

export namespace ghidra::program::model::data {
using ghidra::docking::settings::Settings;
/// Original immutable mutability-definition singleton; instance Settings own values.
class MutabilitySettingsDefinition final : public ghidra::docking::settings::EnumSettingsDefinition {
    /// Original XML-sensitive display choice order.
    static inline const std::array<std::string, 4> choices_{"normal", "volatile", "constant", "writable"};
    /// Construct only the original shared definition identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    MutabilitySettingsDefinition() = default;
public:
    /// Original default mutability choice.
    static constexpr int NORMAL = 0;
    /// Original volatile-memory choice.
    static constexpr int VOLATILE = 1;
    /// Original constant/read-only value choice.
    static constexpr int CONSTANT = 2;
    /// Original writable value choice.
    static constexpr int WRITABLE = 3;
    /// Original serialized instance-setting key.
    static constexpr std::string_view MUTABILITY = "mutability";
    /// Original globally shared setting definition.
    static const std::shared_ptr<MutabilitySettingsDefinition> DEF;
    /// Decode nullable source Long and normalize invalid narrowed ordinals. @param settings Source settings or null. @return NORMAL for no setting/invalid mode, otherwise0..3.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    int getMutabilityMode(const Settings* settings) const { if (!settings) return NORMAL; auto value = settings->getLong(MUTABILITY); if (!value) return NORMAL; auto mode = std::bit_cast<std::int32_t>(std::uint32_t(*value)); return mode < 0 || mode > WRITABLE ? NORMAL : mode; }
    /// Read source effective ordinal. @param settings Collection. @return Source normalized mode.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    int getChoice(const Settings& settings) const override { return getMutabilityMode(&settings); }
    /// Format the source choice. @param settings Collection. @return Original XML-sensitive label.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    std::string getValueString(const Settings& settings) const override { return choices_.at(std::size_t(getChoice(settings))); }
    /// Store valid choice or clear invalid input. @param settings Mutable instance. @param value Requested ordinal; values outside0..3 clear source key.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    void setChoice(Settings& settings, int value) const override { if (value < 0 || value > WRITABLE) settings.clearSetting(MUTABILITY); else settings.setLong(MUTABILITY, value); }
    /// Read original choices. @param settings Source-unused collection. @return Source-order label array.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    std::vector<std::string> getDisplayChoices(const Settings& settings) const override { (void)settings; return {choices_.begin(), choices_.end()}; }
    /// Read source display name. @return Exact Mutability text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    std::string getName() const override { return "Mutability"; }
    /// Read source storage key. @return Exact mutability text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    std::string getStorageKey() const override { return std::string(MUTABILITY); }
    /// Read original metadata. @return Source description text.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    std::string getDescription() const override { return "Selects the data mutability"; }
    /// Read one source label. @param value Original unchecked choice. @param settings Source-unused collection. @return Label; invalid ordinal raises array-index failure.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    std::string getDisplayChoice(int value, const Settings& settings) const override { (void)settings; return choices_.at(std::size_t(value)); }
    /// Clear source instance mutability. @param settings Mutable instance.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    void clear(Settings& settings) const override { settings.clearSetting(MUTABILITY); }
    /// Copy source Long or clear target when absent. @param settings Source collection. @param destSettings Mutable destination.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    void copySetting(const Settings& settings, Settings& destSettings) const override { auto value = settings.getLong(MUTABILITY); if (!value) destSettings.clearSetting(MUTABILITY); else destSettings.setLong(MUTABILITY, *value); }
    /// Test raw source key presence rather than normalized mode. @param setting Source collection. @return True for any nonnull stored Object.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MutabilitySettingsDefinition.java
    bool hasValue(const Settings& setting) const override { return !std::holds_alternative<std::monostate>(setting.getValue(MUTABILITY)); }
};
inline const std::shared_ptr<MutabilitySettingsDefinition> MutabilitySettingsDefinition::DEF{new MutabilitySettingsDefinition()};
}

