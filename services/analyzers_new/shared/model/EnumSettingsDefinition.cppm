/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: retain the original enum-valued settings specialization and
// its source default equality operation, used by mutability and other data options.
export module analyzers_new.model:EnumSettingsDefinition;
import std;
export import :SettingsDefinition;

export namespace ghidra::docking::settings {
/// Source settings whose stored value selects one display choice.
class EnumSettingsDefinition : public SettingsDefinition {
public:
    /// Read effective choice. @param settings Source collection. @return Source ordinal.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/EnumSettingsDefinition.java
    virtual int getChoice(const Settings& settings) const = 0;
    /// Store or clear a source choice. @param settings Mutable target. @param value Requested source ordinal.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/EnumSettingsDefinition.java
    virtual void setChoice(Settings& settings, int value) const = 0;
    /// Read source display choices. @param settings Source collection. @return Original-order labels.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/EnumSettingsDefinition.java
    virtual std::vector<std::string> getDisplayChoices(const Settings& settings) const = 0;
    /// Read one display label. @param value Source choice. @param settings Source collection. @return Original label or source index failure.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/EnumSettingsDefinition.java
    virtual std::string getDisplayChoice(int value, const Settings& settings) const = 0;
    /// Compare source ordinals rather than raw storage. @param settings1 First source collection. @param settings2 Second source collection. @return True for equal effective choices.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/EnumSettingsDefinition.java
    bool hasSameValue(const Settings& settings1, const Settings& settings2) const override { return getChoice(settings1) == getChoice(settings2); }
};
}

