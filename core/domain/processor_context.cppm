// Module purpose: This module defines processor state values needed to interpret instructions at a particular location.
// Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to
// project lifecycle or native implementations.
export module recode.core.processor_context;

import std;

export namespace recode::core {

/// Stores named immutable Sleigh context values for reproducible decode requests.
struct ProcessorContext {
    /// Named processor-context values, ordered by their context-register name.
    std::vector<std::pair<std::string, std::uint64_t>> values;

    /// Finds a context value by Sleigh field name.
    /// @param name Name to resolve, look up, or assign.
    [[nodiscard]] std::optional<std::uint64_t> value(std::string_view name) const {
        const auto iterator = std::ranges::find_if(values, [&](const auto& item) { return item.first == name; });
        return iterator == values.end() ? std::nullopt : std::optional{iterator->second};
    }
};

/// Builds a processor context before a decode request is sealed.
class ProcessorContextBuilder final {
public:
    /// Adds or replaces a named context value.
    /// @param name Name to resolve, look up, or assign.
    /// @param value Register or context value to store under the supplied name.
    void set(std::string name, std::uint64_t value) {
        const auto iterator = std::ranges::find_if(values_, [&](const auto& item) { return item.first == name; });
        if (iterator == values_.end())
            values_.emplace_back(std::move(name), value);
        else
            iterator->second = value;
    }

    /// Seals the builder into an immutable request value.
    [[nodiscard]] ProcessorContext build() && {
        return ProcessorContext{std::move(values_)};
    }

private:
    /// Register and processor attributes accumulated before the context is built.
    std::vector<std::pair<std::string, std::uint64_t>> values_;
};

} // namespace recode::core
