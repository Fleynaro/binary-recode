/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: retain Java's nullable typed data settings boundary. DataDB
// supplies program-backed instance settings; data types and definitions interpret
// values rather than flattening null, missing and cleared settings into zero.
export module analyzers_new.model:Settings;
import std;

export namespace ghidra::docking::settings {
class SettingsDefinition;
/// Source settings Java Object values; monostate preserves null.
using SettingsValue = std::variant<std::monostate, std::int64_t, std::string>;
/// Source named setting collection; concrete owners preserve mutation permission and defaults.
class Settings {
public:
    /// Destroy concrete settings through the original interface.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual ~Settings() = default;
    /// Test source mutation permission. @return True when values cannot be changed.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual bool isImmutableSettings() const = 0;
    /// Test definition-specific permission. @param settingsDefinition Proposed source setting. @return Source allowance.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual bool isChangeAllowed(const SettingsDefinition& settingsDefinition) const = 0;
    /// Read nullable source Long. @param name Source key. @return Signed long or null when no typed value exists.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual std::optional<std::int64_t> getLong(std::string_view name) const = 0;
    /// Read nullable source String. @param name Source key. @return Text or null.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual std::optional<std::string> getString(std::string_view name) const = 0;
    /// Read original source Object category. @param name Source key. @return Long, String or null.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual SettingsValue getValue(std::string_view name) const = 0;
    /// Store original Long subject to source permission. @param name Key. @param value Exact Java long bits.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual void setLong(std::string_view name, std::int64_t value) = 0;
    /// Store original String subject to source permission. @param name Key. @param value Source text.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual void setString(std::string_view name, std::string value) = 0;
    /// Store original supported Object. @param name Key. @param value Source nullable typed value.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual void setValue(std::string_view name, SettingsValue value) = 0;
    /// Remove source instance value. @param name Key; fallback default may still apply.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual void clearSetting(std::string_view name) = 0;
    /// Remove every source instance value while retaining default settings.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual void clearAllSettings() = 0;
    /// Read instance-setting keys. @return Source-order key array.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual std::vector<std::string> getNames() const = 0;
    /// Test instance values independently of defaults. @return True when no instance keys exist.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual bool isEmpty() const = 0;
    /// Read source underlying defaults. @return Nullable borrowed default settings identity.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/Settings.java
    virtual Settings* getDefaultSettings() const = 0;
};
}

