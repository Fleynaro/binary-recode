/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: preserve source data-setting metadata, null-array concatenation
// and value transfer contracts. The original concat body retains duplicates despite
// the source prose suggesting otherwise; no deduplication is introduced.
export module analyzers_new.model:SettingsDefinition;
import std;
export import :Settings;

export namespace ghidra::docking::settings {
class SettingsDefinition;
/// Nullable source settings-definition identity.
using SettingsDefinitionPtr = std::shared_ptr<SettingsDefinition>;
/// Source metadata/interpretation boundary; settings remain external mutable owners.
class SettingsDefinition {
public:
    /// Destroy a concrete source definition polymorphically.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsDefinition.java
    virtual ~SettingsDefinition() = default;
    /// Test source stored value. @param setting Source collection. @return True when a typed definition value is present.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsDefinition.java
    virtual bool hasValue(const Settings& setting) const = 0;
    /// Format effective source setting value. @param settings Source collection. @return Definition-specific text.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsDefinition.java
    virtual std::string getValueString(const Settings& settings) const = 0;
    /// Read source display name. @return Original metadata.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsDefinition.java
    virtual std::string getName() const = 0;
    /// Read original serialized setting key. @return Source key.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsDefinition.java
    virtual std::string getStorageKey() const = 0;
    /// Read original description. @return Source English metadata.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsDefinition.java
    virtual std::string getDescription() const = 0;
    /// Clear definition-owned source keys. @param settings Mutable target.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsDefinition.java
    virtual void clear(Settings& settings) const = 0;
    /// Copy source definition value with null/clear semantics. @param srcSettings Source. @param destSettings Mutable destination.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsDefinition.java
    virtual void copySetting(const Settings& srcSettings, Settings& destSettings) const = 0;
    /// Compare source definition values. @param settings1 First collection. @param settings2 Second collection. @return Original equality.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsDefinition.java
    virtual bool hasSameValue(const Settings& settings1, const Settings& settings2) const = 0;
    /// Preserve original concat including null-array identity and duplicate definitions.
    /// @param settings Nullable first array. @param additional Nullable second array.
    /// @return Original array when the other is null, otherwise concatenated source references.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsDefinition.java
    static std::shared_ptr<std::vector<SettingsDefinitionPtr>> concat(const std::shared_ptr<std::vector<SettingsDefinitionPtr>>& settings, const std::shared_ptr<std::vector<SettingsDefinitionPtr>>& additional) {
        if (!additional) return settings;
        if (!settings) return additional;
        auto result = std::make_shared<std::vector<SettingsDefinitionPtr>>(*settings);
        result->insert(result->end(), additional->begin(), additional->end());
        return result;
    }
};
}

