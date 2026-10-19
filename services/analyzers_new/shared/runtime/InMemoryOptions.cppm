// Module purpose: provide persistent typed analyzer option groups for the NEW runtime.
// Ghidra's option tree returns stable child objects backed by the same option namespace; this adapter keeps that
// shared storage and child identity while intentionally limiting values to the primitive types currently exposed.
export module analyzers_new.runtime:InMemoryOptions;
import std;
import analyzers_new.model;

export namespace ghidra::framework::options {

/// Shared hierarchical store used by Program properties and analyzer-specific option groups.
class InMemoryOptions final : public Options {
    /// Native value categories currently represented by the abstract analyzer-facing Options contract.
    using Value = std::variant<bool, std::int32_t, std::int64_t, std::string>;
    /// One registered or directly assigned option, with defaults retained separately from its current value.
    struct Entry {
        /// Current value returned when its active type matches a typed getter.
        Value value;
        /// Registration default used when the value has not been explicitly changed.
        std::optional<Value> defaultValue;
        /// Original registration description; direct values have no description.
        std::string description;
    };
    /// Common namespace shared by root and nested children.
    struct Store {
        /// Fully qualified option paths mapped to retained values.
        std::map<std::string, Entry, std::less<>> entries;
    };

    /// Shared backing state; nested objects never copy or shadow values.
    std::shared_ptr<Store> store_;
    /// Qualified prefix applied to every local option/group key.
    std::string prefix_;
    /// Stable child identities indexed by their immediate path segment.
    std::map<std::string, std::unique_ptr<InMemoryOptions>, std::less<>> children_;

    /// Resolve one local option key into the shared backing namespace.
    /// @param name Local nonempty option name.
    /// @return Fully qualified path.
    std::string qualify(std::string_view name) const {
        if (name.empty()) throw std::invalid_argument("Option name must not be empty");
        return prefix_ + std::string(name);
    }

    /// Register a primitive default while preserving an existing value of the same type.
    /// @param name Local option name.
    /// @param value Typed default.
    /// @param description Source description.
    template<class T>
    void registerValue(std::string_view name, T value, std::string_view description) {
        const auto key = qualify(name);
        auto [it, inserted] = store_->entries.try_emplace(key, Entry{Value{value}, Value{value}, std::string(description)});
        if (inserted) return;
        it->second.defaultValue = Value{value};
        it->second.description = std::string(description);
        // Re-registering an option updates its default but not a compatible user/current setting.
        if (!std::holds_alternative<T>(it->second.value)) it->second.value = Value{value};
    }

    /// Read one type-matched value or the caller's source default.
    /// @param name Local option key.
    /// @param fallback Value returned when absent or stored with another primitive type.
    /// @return Current compatible value or unchanged fallback.
    template<class T>
    T readValue(std::string_view name, T fallback) const {
        const auto found = store_->entries.find(qualify(name));
        if (found == store_->entries.end()) return fallback;
        if (const auto* value = std::get_if<T>(&found->second.value)) return *value;
        return fallback;
    }

    /// Store one typed value and reject an incompatible existing registration.
    /// @param name Local option key.
    /// @param value New current value.
    template<class T>
    void writeValue(std::string_view name, T value) {
        const auto key = qualify(name);
        const auto found = store_->entries.find(key);
        if (found == store_->entries.end()) {
            store_->entries.emplace(key, Entry{Value{value}, std::nullopt, {}});
            return;
        }
        if (!std::holds_alternative<T>(found->second.value))
            throw std::invalid_argument("Option value type conflicts with its registered type: " + key);
        found->second.value = Value{value};
    }

    /// Validate dotted source path components and retain the exact qualified prefix.
    /// @param prefix Fully qualified path ending in a delimiter.
    static void validatePrefix(std::string_view prefix) {
        if (prefix.empty() || prefix.back() != '.') throw std::invalid_argument("Nested option prefix is malformed");
        std::size_t start = 0;
        while (start + 1 < prefix.size()) {
            const auto end = prefix.find('.', start);
            if (end == start) throw std::invalid_argument("Option paths cannot contain empty components");
            start = end == std::string_view::npos ? prefix.size() : end + 1;
        }
    }

    /// Construct one stable nested view over an existing option store.
    /// @param store Shared storage retained by root and siblings.
    /// @param prefix Fully qualified prefix for the nested group.
    InMemoryOptions(std::shared_ptr<Store> store, std::string prefix)
        : store_(std::move(store)), prefix_(std::move(prefix)) {
        if (!store_) throw std::invalid_argument("Nested options require shared storage");
        validatePrefix(prefix_);
    }

public:
    /// Construct a new root group with independent option storage.
    /// @param name Optional display/path prefix used by the owning Program property list.
    explicit InMemoryOptions(std::string name = {}) : store_(std::make_shared<Store>()) {
        if (!name.empty()) {
            while (name.ends_with('.')) name.pop_back();
            if (name.find("..") != std::string::npos) throw std::invalid_argument("Option path has an empty component");
            prefix_ = std::move(name) + '.';
        }
    }

    /// Register a Boolean source default.
    /// @param optionName Local key. @param defaultValue Source fallback. @param help Optional source help. @param description English description.
    void registerOption(std::string_view optionName, bool defaultValue, std::optional<ghidra::util::HelpLocation> help,
                        std::string_view description) override {
        (void)help;
        registerValue(optionName, defaultValue, description);
    }
    /// Register a signed Java integer default.
    /// @param optionName Local key. @param defaultValue Source fallback. @param help Optional source help. @param description English description.
    void registerOption(std::string_view optionName, std::int32_t defaultValue,
                        std::optional<ghidra::util::HelpLocation> help, std::string_view description) override {
        (void)help;
        registerValue(optionName, defaultValue, description);
    }
    /// Register a signed Java long default.
    /// @param optionName Local key. @param defaultValue Source fallback. @param help Optional source help. @param description English description.
    void registerOption(std::string_view optionName, std::int64_t defaultValue,
                        std::optional<ghidra::util::HelpLocation> help, std::string_view description) override {
        (void)help;
        registerValue(optionName, defaultValue, description);
    }
    /// Register a text default.
    /// @param optionName Local key. @param defaultValue Source fallback. @param help Optional source help. @param description English description.
    void registerOption(std::string_view optionName, std::string defaultValue,
                        std::optional<ghidra::util::HelpLocation> help, std::string_view description) override {
        (void)help;
        registerValue(optionName, std::move(defaultValue), description);
    }
    /// Read a Boolean with source fallback.
    /// @param optionName Local key. @param defaultValue Fallback value.
    /// @return Stored Boolean or fallback when absent/type-mismatched.
    bool getBoolean(std::string_view optionName, bool defaultValue) override { return readValue(optionName, defaultValue); }
    /// Read a signed Java int with source fallback.
    /// @param optionName Local key. @param defaultValue Fallback value.
    /// @return Stored int or fallback when absent/type-mismatched.
    std::int32_t getInt(std::string_view optionName, std::int32_t defaultValue) override { return readValue(optionName, defaultValue); }
    /// Read a signed Java long with source fallback.
    /// @param optionName Local key. @param defaultValue Fallback value.
    /// @return Stored long or fallback when absent/type-mismatched.
    std::int64_t getLong(std::string_view optionName, std::int64_t defaultValue) override { return readValue(optionName, defaultValue); }
    /// Read text with source fallback.
    /// @param optionName Local key. @param defaultValue Fallback value.
    /// @return Stored text or fallback when absent/type-mismatched.
    std::string getString(std::string_view optionName, std::string defaultValue) override {
        return readValue(optionName, std::move(defaultValue));
    }
    /// Resolve/create a stable dotted child group sharing this namespace's values.
    /// @param path Nonempty relative group path; repeated delimiters and edge delimiters are invalid.
    /// @return Stable child object retained by its parent.
    Options& getOptions(std::string_view path) override {
        if (path.empty() || path.front() == '.' || path.back() == '.' || path.find("..") != std::string_view::npos)
            throw std::invalid_argument("Option group path must contain nonempty dot-separated components");
        const auto delimiter = path.find('.');
        const std::string head(path.substr(0, delimiter));
        auto [it, inserted] = children_.try_emplace(head);
        if (inserted) it->second.reset(new InMemoryOptions(store_, prefix_ + head + '.'));
        if (delimiter == std::string_view::npos) return *it->second;
        return it->second->getOptions(path.substr(delimiter + 1));
    }
    /// Set current Boolean value, requiring consistency with a prior registration.
    /// @param optionName Local key. @param value New current value.
    void setBoolean(std::string_view optionName, bool value) override { writeValue(optionName, value); }
    /// Set current int value, requiring consistency with a prior registration.
    /// @param optionName Local key. @param value New current value.
    void setInt(std::string_view optionName, std::int32_t value) override { writeValue(optionName, value); }
    /// Set current long value, requiring consistency with a prior registration.
    /// @param optionName Local key. @param value New current value.
    void setLong(std::string_view optionName, std::int64_t value) override { writeValue(optionName, value); }
    /// Set current text value, requiring consistency with a prior registration.
    /// @param optionName Local key. @param value New current value.
    void setString(std::string_view optionName, std::string value) override { writeValue(optionName, std::move(value)); }
};

} // namespace ghidra::framework::options
