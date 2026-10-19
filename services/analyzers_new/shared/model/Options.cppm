/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed under
 * the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and limitations under the License.
 */
// Module purpose: translate the typed analyzer-facing Options interface without
// inventing concrete option-storage behavior. GUI editors and additional types are
// separate pending dependencies; these abstract methods cannot return successful no-ops.
export module analyzers_new.model:Options;
import std;
export import analyzers_new.HelpLocation;

export namespace ghidra::framework::options {
/// Java Options contract used by analyzer registration and effective configuration.
class Options {
public:
    /// Destroy a concrete option collection through its source interface.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual ~Options() = default;
    /// Register a Boolean default without overriding a saved value. @param optionName Source key. @param defaultValue Default Boolean. @param help Nullable option help. @param description English source description.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual void registerOption(std::string_view optionName, bool defaultValue, std::optional<ghidra::util::HelpLocation> help, std::string_view description) = 0;
    /// Register a Java int default. @param optionName Source key. @param defaultValue Default signed int. @param help Nullable help. @param description Source description.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual void registerOption(std::string_view optionName, std::int32_t defaultValue, std::optional<ghidra::util::HelpLocation> help, std::string_view description) = 0;
    /// Register a Java long default. @param optionName Source key. @param defaultValue Default signed long. @param help Nullable help. @param description Source description.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual void registerOption(std::string_view optionName, std::int64_t defaultValue, std::optional<ghidra::util::HelpLocation> help, std::string_view description) = 0;
    /// Register a string default. @param optionName Source key. @param defaultValue Default text. @param help Nullable help. @param description Source description.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual void registerOption(std::string_view optionName, std::string defaultValue, std::optional<ghidra::util::HelpLocation> help, std::string_view description) = 0;
    /// Register without help metadata. @param optionName Source key. @param defaultValue Typed default. @param help Explicit Java null. @param description Source description.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    template<class T> void registerOption(std::string_view optionName, T defaultValue, std::nullptr_t help, std::string_view description) { (void)help; registerOption(optionName, std::move(defaultValue), std::nullopt, description); }
    /// Register source-shared help metadata. @param optionName Key. @param defaultValue Typed source default. @param help Nullable Java help reference. @param description Source description.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    template<class T> void registerOption(std::string_view optionName, T defaultValue, const std::shared_ptr<ghidra::util::HelpLocation>& help, std::string_view description) { registerOption(optionName, std::move(defaultValue), help ? std::optional<ghidra::util::HelpLocation>(*help) : std::nullopt, description); }
    /// Read a typed Boolean with source fallback. @param optionName Key. @param defaultValue Fallback for absence/type mismatch. @return Effective Boolean.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual bool getBoolean(std::string_view optionName, bool defaultValue) = 0;
    /// Read a typed Java int. @param optionName Key. @param defaultValue Fallback. @return Effective signed int.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual std::int32_t getInt(std::string_view optionName, std::int32_t defaultValue) = 0;
    /// Read a typed Java long. @param optionName Key. @param defaultValue Fallback. @return Effective signed long.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual std::int64_t getLong(std::string_view optionName, std::int64_t defaultValue) = 0;
    /// Read typed text. @param optionName Key. @param defaultValue Fallback. @return Effective text.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual std::string getString(std::string_view optionName, std::string defaultValue) = 0;
    /// Resolve or create a stable child options group for one dotted source path.
    /// @param path Nonempty relative group path; dot-separated components retain their nested identity.
    /// @return Program-owned child options object whose stored values remain in the parent option namespace.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java (getOptions(String))
    virtual Options& getOptions(std::string_view path) = 0;
    /// Set an effective Boolean. @param optionName Source key. @param value New value, with source listener semantics supplied by implementation.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual void setBoolean(std::string_view optionName, bool value) = 0;
    /// Set an effective signed int. @param optionName Source key. @param value New value.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual void setInt(std::string_view optionName, std::int32_t value) = 0;
    /// Set an effective signed long. @param optionName Source key. @param value New value.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual void setLong(std::string_view optionName, std::int64_t value) = 0;
    /// Set effective text. @param optionName Source key. @param value New text.
    /// Original: Ghidra/Framework/Gui/src/main/java/ghidra/framework/options/Options.java
    virtual void setString(std::string_view optionName, std::string value) = 0;
};
}
