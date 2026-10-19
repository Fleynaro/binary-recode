/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: provide SettingsImpl's immutable NO_SETTINGS singleton and the
// small typed settings store required by datatype value rendering. Program-backed
// settings remain owned by runtime DataDB; this helper does not replace those
// persistent settings objects or invent definition-specific formatting.
export module analyzers_new.model:SettingsImpl;
import std;
export import :Settings;

export namespace ghidra::docking::settings {

/// Mutable/immutable source Settings implementation for transient analyzer calls.
class SettingsImpl : public Settings {
    /// Retained source instance values; defaults are queried only when a key is absent.
    std::unordered_map<std::string, SettingsValue> values_;
    /// Borrowed source default-settings chain; this instance does not own it.
    Settings* defaultSettings_ = nullptr;
    /// Immutable source mode suppresses mutations, as used by NO_SETTINGS.
    bool immutable_;

public:
    /// Immutable source singleton passed to built-in datatype value decoders.
    static const SettingsImpl NO_SETTINGS;

    /// Construct the default mutable settings collection.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    SettingsImpl() : SettingsImpl(false) {}

    /// Construct a settings collection with source mutability semantics.
    /// @param immutable True prevents instance-value mutation.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    explicit SettingsImpl(bool immutable) : immutable_(immutable) {}

    /// Replace the borrowed defaults chain.
    /// @param settings Nullable source default settings object; ownership remains with the caller.
    /// @throws std::logic_error when called on the original NO_SETTINGS singleton.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    void setDefaultSettings(Settings* settings) {
        if (static_cast<const SettingsImpl*>(this) == &NO_SETTINGS) {
            // The source singleton is an anonymous subclass that forbids changing defaults.
            throw std::logic_error("NO_SETTINGS does not permit default settings");
        }
        defaultSettings_ = settings;
    }

    /// Test source mutation permission.
    /// @return True when this settings object is immutable.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    bool isImmutableSettings() const override { return immutable_; }

    /// Test whether the source setting definition may be changed.
    /// @param settingsDefinition Definition whose storage key would be changed.
    /// @return False for immutable settings and true otherwise; custom predicates are not modeled.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    bool isChangeAllowed(const SettingsDefinition& settingsDefinition) const override {
        (void)settingsDefinition;
        return !immutable_;
    }

    /// Read a nullable source Long value.
    /// @param name Serialized setting key.
    /// @return Stored integer, default integer, or null when absent/wrongly typed.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    std::optional<std::int64_t> getLong(std::string_view name) const override {
        auto value = getValue(name);
        if (auto integer = std::get_if<std::int64_t>(&value)) return *integer;
        return std::nullopt;
    }

    /// Read a nullable source String value.
    /// @param name Serialized setting key.
    /// @return Stored text, default text, or null when absent/wrongly typed.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    std::optional<std::string> getString(std::string_view name) const override {
        auto value = getValue(name);
        if (auto text = std::get_if<std::string>(&value)) return *text;
        return std::nullopt;
    }

    /// Read the nullable source Object category.
    /// @param name Serialized setting key.
    /// @return Stored value, inherited default, or monostate when absent.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    SettingsValue getValue(std::string_view name) const override {
        auto stored = values_.find(std::string(name));
        if (stored != values_.end()) return stored->second;
        return defaultSettings_ ? defaultSettings_->getValue(name) : SettingsValue{};
    }

    /// Store a source Long value unless this instance is immutable.
    /// @param name Serialized setting key.
    /// @param value Exact signed Java long value.
    /// Immutable writes remain ignored, matching SettingsImpl's nonthrowing contract.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    void setLong(std::string_view name, std::int64_t value) override {
        if (!immutable_) values_.insert_or_assign(std::string(name), value);
    }

    /// Store a source String value unless this instance is immutable.
    /// @param name Serialized setting key.
    /// @param value Source text.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    void setString(std::string_view name, std::string value) override {
        if (!immutable_) values_.insert_or_assign(std::string(name), std::move(value));
    }

    /// Store a supported source Object value unless this instance is immutable.
    /// @param name Serialized setting key.
    /// @param value Nullable integer/string value.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    void setValue(std::string_view name, SettingsValue value) override {
        if (!immutable_) values_.insert_or_assign(std::string(name), std::move(value));
    }

    /// Remove one source instance value unless this instance is immutable.
    /// @param name Serialized setting key to clear.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    void clearSetting(std::string_view name) override {
        if (!immutable_) values_.erase(std::string(name));
    }

    /// Remove all source instance values while leaving borrowed defaults intact.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    void clearAllSettings() override {
        if (!immutable_) values_.clear();
    }

    /// Enumerate locally stored source setting keys.
    /// @return Keys in the underlying map's iteration order.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    std::vector<std::string> getNames() const override {
        std::vector<std::string> names;
        names.reserve(values_.size());
        for (const auto& [name, value] : values_) {
            (void)value;
            names.push_back(name);
        }
        return names;
    }

    /// Test whether this object has local instance values.
    /// @return True when the source instance-value map is empty, regardless of defaults.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    bool isEmpty() const override { return values_.empty(); }

    /// Return the borrowed source defaults object.
    /// @return Default settings pointer, or null when no default chain exists.
    /// Original: Ghidra/Framework/Docking/src/main/java/ghidra/docking/settings/SettingsImpl.java
    Settings* getDefaultSettings() const override { return defaultSettings_; }
};

/// Define the original immutable empty settings singleton used by datatype decoders.
inline const SettingsImpl SettingsImpl::NO_SETTINGS{true};

}
