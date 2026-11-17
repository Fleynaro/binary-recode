// Module purpose: This module owns the shared, deterministic policy for turning repeated imported entity-name
// prefixes into namespace components. GZF migration and PDB analysis collect provider-specific evidence before they
// emit project entities, then use this provider-independent plan to keep names, scope paths, and generated file groups
// consistent without changing stable source identities.
export module recode.core.entity_namespace_inference;

import std;

export namespace recode::core {

/// The minimum distinct-entity support for accepting one inferred prefix or namespace-component split.
inline constexpr std::size_t entity_namespace_inference_minimum_support{6U};

/// The minimum length of every inferred namespace component.
inline constexpr std::size_t entity_namespace_inference_minimum_prefix_length{2U};

/// The maximum number of leading name components that may be moved into namespaces.
inline constexpr std::size_t entity_namespace_inference_maximum_name_components{2U};

/// Bounds source namespace-path traversal while leaving deeper path components unchanged.
inline constexpr std::size_t entity_namespace_inference_maximum_path_components{8U};

/// One already-deduplicated logical entity presented to the prefix-frequency planner.
struct EntityNamespaceInferenceObservation final {
    /// Unqualified source spelling of a type, function, global, or namespace component.
    std::string_view name;
    /// Existing `::`-separated scope path; empty denotes the global scope.
    std::string_view namespace_name;
    /// True when `name` is itself an existing namespace path component and can be split as a whole component.
    bool namespace_entity{};
    /// False for member fields and dependency-only records that are not independent project entities.
    bool eligible_entity{true};
};

/// Small allocation-free candidate list for one entity observation.
struct EntityNamespaceInferenceCandidates final {
    /// At most three name prefixes and one whole namespace-entity name.
    std::array<std::string_view, entity_namespace_inference_maximum_name_components + 2U> values{};
    /// Number of populated candidate entries.
    std::size_t count{};
};

/// Result of applying an immutable inference plan to one unqualified spelling and its containing namespace.
struct InferredEntityNamespace final {
    /// Remaining unqualified source name after any accepted prefix was consumed.
    std::string name;
    /// Existing and inferred namespace components joined with `::`.
    std::string namespace_name;
    friend bool operator==(const InferredEntityNamespace&, const InferredEntityNamespace&) = default;
};

/// Counts common name prefixes once before streaming import, then applies the same decisions to every entity.
class EntityNamespaceInferencePlan final {
private:
    /// Tracks output-component provenance without per-path heap allocations during large imports.
    struct NamespacePathComponent final {
        std::size_t begin;
        std::size_t length;
        bool inferred;
    };

    /// Appends namespace components while suppressing repeats introduced by inference, not repeated source scopes.
    /// The common path stays in a fixed stack buffer; unusually deep paths spill provenance to the heap.
    struct NamespacePathBuilder final {
        static constexpr std::size_t tracked_component_capacity{64U};

        std::string value;
        std::array<NamespacePathComponent, tracked_component_capacity> components;
        std::vector<NamespacePathComponent> overflow_components;
        std::size_t component_count{};

        void append(std::string_view component, bool inferred) {
            if (component.empty())
                return;
            const auto current_path = std::string_view{value};
            for (std::size_t index{}; index < component_count; ++index) {
                const auto& existing = index < components.size()
                                           ? components[index]
                                           : overflow_components[index - components.size()];
                if ((inferred || existing.inferred) &&
                    current_path.substr(existing.begin, existing.length) == component)
                    return;
            }
            if (!value.empty())
                value += "::";
            const auto begin = value.size();
            value.append(component);
            if (component_count < components.size())
                components[component_count] = {begin, component.size(), inferred};
            else
                overflow_components.push_back({begin, component.size(), inferred});
            ++component_count;
        }

        [[nodiscard]] bool remove_last_component(std::string_view expected) {
            if (component_count == 0U)
                return false;
            const auto& last = component_count <= components.size()
                                   ? components[component_count - 1U]
                                   : overflow_components[component_count - components.size() - 1U];
            if (std::string_view{value}.substr(last.begin, last.length) != expected)
                return false;
            value.resize(last.begin >= 2U ? last.begin - 2U : 0U);
            if (component_count > components.size())
                overflow_components.pop_back();
            --component_count;
            return true;
        }
    };

public:
    /// Builds an immutable plan from a bounded view of already-deduplicated logical entities.
    /// @param observations Types, functions, globals, and existing namespace nodes to consider together.
    /// @return Deterministic plan containing only candidates supported by six or more observations.
    [[nodiscard]] static EntityNamespaceInferencePlan build(
        std::span<const EntityNamespaceInferenceObservation> observations) {
        std::vector<std::string_view> references;
        std::size_t candidate_count{};
        for (const auto& observation : observations)
            candidate_count += candidate_prefixes(observation).count;
        references.reserve(candidate_count);
        for (const auto& observation : observations) {
            const auto candidates = candidate_prefixes(observation);
            for (std::size_t candidate_index{}; candidate_index < candidates.count; ++candidate_index)
                references.push_back(candidates.values[candidate_index]);
        }
        std::ranges::sort(references);

        EntityNamespaceInferencePlan plan;
        for (std::size_t begin{}; begin < references.size();) {
            auto end = begin + 1U;
            while (end < references.size() && references[end] == references[begin])
                ++end;
            if (end - begin >= entity_namespace_inference_minimum_support)
                plan.supported_prefixes_.emplace(references[begin]);
            begin = end;
        }
        return plan;
    }

    /// Builds a plan from qualifying prefix spellings already counted by a disk-backed importer.
    /// @param prefixes Exact, normalized candidate keys whose distinct-entity support reached the threshold.
    /// @return Immutable plan containing the supplied qualifying candidates.
    [[nodiscard]] static EntityNamespaceInferencePlan from_supported_prefixes(
        std::span<const std::string> prefixes) {
        EntityNamespaceInferencePlan plan;
        for (const auto& prefix : prefixes)
            if (valid_candidate(prefix))
                plan.supported_prefixes_.emplace(prefix);
        return plan;
    }

    /// Enumerates prefixes from this entity's own name; its containing namespace is context, not another vote.
    /// @param observation One logical entity; returned views point into its source name and namespace strings.
    /// @return Allocation-free candidates, with duplicate keys removed for this entity.
    [[nodiscard]] static EntityNamespaceInferenceCandidates candidate_prefixes(
        const EntityNamespaceInferenceObservation& observation) noexcept {
        EntityNamespaceInferenceCandidates result;
        if (!observation.eligible_entity)
            return result;
        const auto append = [&](std::string_view candidate) {
            if (!valid_candidate(candidate))
                return;
            for (std::size_t index{}; index < result.count; ++index)
                if (result.values[index] == candidate)
                    return;
            if (result.count < result.values.size())
                result.values[result.count++] = candidate;
        };

        if (observation.namespace_entity || !is_ghidra_ordinal_marker(observation.name))
            append_name_prefixes(observation.name, append);
        if (observation.namespace_entity)
            append(whole_component_candidate(observation.name));
        return result;
    }

    /// Transforms an entity name and existing namespace with this finalized plan.
    /// @param name Original unqualified spelling.
    /// @param namespace_name Original `::`-separated scope path.
    /// @param namespace_entity True when the entity name is itself a namespace component.
    /// @return Rewritten name and namespace; unsupported names are returned unchanged.
    [[nodiscard]] InferredEntityNamespace apply(
        std::string_view name, std::string_view namespace_name, bool namespace_entity = false) const {
        if (namespace_entity) {
            auto transformed_namespace = build_namespace_path(namespace_name);
            const auto transformed_component = apply_namespace_component(name);
            const auto separator = transformed_component.rfind("::");
            if (separator == std::string::npos)
                return {std::move(transformed_component), std::move(transformed_namespace.value)};
            append_namespace_path_components(
                transformed_namespace, std::string_view{transformed_component}.substr(0U, separator), true);
            return {transformed_component.substr(separator + 2U), std::move(transformed_namespace.value)};
        }
        // GZF records PE exports as `Ordinal_*` labels; downstream category detection relies on that spelling.
        if (is_ghidra_ordinal_marker(name)) {
            auto transformed_namespace = build_namespace_path(namespace_name);
            return {std::string{name}, std::move(transformed_namespace.value)};
        }

        // GZF may flatten a type's full source name (`tagVARIANT_u_0_s_0_u_8`) and infer the leading `tagVARIANT`
        // only after this namespace has been read. Defer checking generated ordinal categories until inferred name
        // prefixes have been consumed so the matching `u_0` is visible in the remaining leaf.
        auto remaining = name;
        auto transformed_namespace = build_namespace_path(namespace_name);

        while (!remaining.empty()) {
            const auto selected = selected_name_prefix(remaining);
            if (selected.empty())
                break;
            const auto remaining_begin = selected_name_prefix_end(remaining, selected);
            if (remaining_begin >= remaining.size())
                break;
            append_selected_prefix_components(transformed_namespace, selected);
            remaining.remove_prefix(remaining_begin);
        }
        const auto parent_separator = transformed_namespace.value.rfind("::");
        const auto parent_component = std::string_view{transformed_namespace.value}.substr(
            parent_separator == std::string::npos ? 0U : parent_separator + 2U);
        if (is_ghidra_ordinal_component(parent_component) && remaining.size() > parent_component.size() + 1U &&
            remaining.starts_with(parent_component) && remaining[parent_component.size()] == '_' &&
            transformed_namespace.remove_last_component(parent_component))
            remaining.remove_prefix(parent_component.size() + 1U);
        return {std::string{remaining}, std::move(transformed_namespace.value)};
    }

    /// Normalizes supported underscore- or case-delimited components of an existing namespace path.
    /// @param namespace_name Existing `::`-separated path.
    /// @return Rewritten path with each supported component split into at most two components.
    [[nodiscard]] std::string apply_namespace_path(std::string_view namespace_name) const {
        auto transformed = build_namespace_path(namespace_name);
        return std::move(transformed.value);
    }

    /// Checks whether a normalized prefix was supported by enough distinct entities.
    /// @param prefix Candidate spelling without namespace separators.
    /// @return True only for a qualifying candidate retained by this plan.
    [[nodiscard]] bool supports(std::string_view prefix) const {
        return supported_prefixes_.contains(prefix);
    }

    /// Returns the number of qualifying candidate prefixes retained by the plan.
    [[nodiscard]] std::size_t supported_prefix_count() const noexcept {
        return supported_prefixes_.size();
    }

private:
    /// Appends each component of an already transformed path with the same inference provenance.
    static void append_namespace_path_components(
        NamespacePathBuilder& destination, std::string_view namespace_path, bool inferred) {
        std::size_t begin{};
        while (begin < namespace_path.size()) {
            const auto separator = namespace_path.find("::", begin);
            const auto end = separator == std::string_view::npos ? namespace_path.size() : separator;
            destination.append(namespace_path.substr(begin, end - begin), inferred);
            if (separator == std::string_view::npos)
                break;
            begin = separator + 2U;
        }
    }

    /// Transforms an existing path and removes a repeated component only when inference created at least one copy.
    [[nodiscard]] NamespacePathBuilder build_namespace_path(std::string_view namespace_name) const {
        NamespacePathBuilder result;
        std::size_t begin{};
        while (begin < namespace_name.size()) {
            const auto separator = namespace_name.find("::", begin);
            const auto end = separator == std::string_view::npos ? namespace_name.size() : separator;
            const auto component = namespace_name.substr(begin, end - begin);
            const auto transformed_component = apply_namespace_component(component);
            append_namespace_path_components(
                result, transformed_component, transformed_component != component);
            if (separator == std::string_view::npos)
                break;
            begin = separator + 2U;
        }
        return result;
    }

    /// Keeps Ghidra PE export metadata labels recognizable by the export classifier.
    [[nodiscard]] static bool is_ghidra_ordinal_marker(std::string_view name) noexcept {
        return name.starts_with("Ordinal_") && name.size() > std::string_view{"Ordinal_"}.size();
    }

    /// Recognizes generated Ghidra composite categories such as union `u_0` or structure `s_1`.
    [[nodiscard]] static bool is_ghidra_ordinal_component(std::string_view component) noexcept {
        if (component.size() < 3U || component[1U] != '_' ||
            (component.front() != 'u' && component.front() != 's' && component.front() != 'e'))
            return false;
        return std::ranges::all_of(component.substr(2U), [](unsigned char character) {
            return character >= '0' && character <= '9';
        });
    }

    /// Counts the complete leading underscore run so frequent prefixes can be normalized without a family allow-list.
    [[nodiscard]] static std::size_t leading_underscore_count(std::string_view value) noexcept {
        std::size_t count{};
        while (count < value.size() && value[count] == '_')
            ++count;
        return count;
    }

    /// Accepts conservative ASCII C++ identifier spellings while avoiding short or reserved components.
    [[nodiscard]] static bool valid_identifier(std::string_view value) noexcept {
        // A leading underscore or embedded double underscore is reserved to the implementation in generated source.
        if (value.empty() || value.front() == '_' || value.find("__") != std::string_view::npos)
            return false;
        // These runtime namespaces are owned by the C++ standard library or the Windows implementation.
        if (value == "std" || value == "stdext")
            return false;
        const auto valid_initial = [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   character == '_';
        };
        const auto valid_continuation = [&](unsigned char character) {
            return valid_initial(character) || (character >= '0' && character <= '9');
        };
        if (!valid_initial(static_cast<unsigned char>(value.front())))
            return false;
        if (!std::ranges::all_of(value.substr(1U), [&](unsigned char character) {
            return valid_continuation(character);
        }))
            return false;
        return !is_cpp_keyword(value) && !is_operation_word(value);
    }

    /// Rejects common operation verbs so case-boundary names such as `getTime` remain entity names, not `get::time`.
    /// This list is intentionally limited to standalone namespace components; domain nouns remain eligible.
    [[nodiscard]] static bool is_operation_word(std::string_view value) noexcept {
        static constexpr auto words = std::to_array<std::string_view>({
            "acquire", "add", "attach", "begin", "bind", "build", "calculate", "can", "check", "clear",
            "close", "compare", "compute", "connect", "construct", "convert", "count", "create", "delete",
            "detach", "disable", "disconnect", "enable", "end", "erase", "execute", "fetch", "find", "get",
            "handle", "has", "init", "initialize", "insert", "is", "load", "lock", "lookup", "make", "open", "parse",
            "peek", "pop", "process", "put", "push", "query", "read", "receive", "register", "release", "remove",
            "request", "reset", "run", "save", "search", "send", "set", "should", "start", "stop", "take", "try", "unbind",
            "unlock", "unregister", "update", "validate", "will", "write"});
        return std::ranges::binary_search(words, value);
    }

    /// Rejects reserved C++ words because a lexical identifier can still be invalid as an emitted namespace name.
    /// @param value Candidate namespace component after lexical validation.
    /// @return True when the spelling is a language keyword or alternative operator token.
    [[nodiscard]] static bool is_cpp_keyword(std::string_view value) noexcept {
        static constexpr auto keywords = std::to_array<std::string_view>({
            "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break", "case",
            "catch", "char", "char16_t", "char32_t", "char8_t", "class", "co_await", "co_return", "co_yield",
            "compl", "concept", "const", "const_cast", "consteval", "constexpr", "constinit", "continue",
            "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit", "export",
            "extern", "false", "float", "for", "friend", "goto", "if", "import", "inline", "int", "long", "module",
            "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq",
            "private", "protected", "public", "register", "reinterpret_cast", "requires", "return", "short", "signed",
            "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template", "this", "thread_local",
            "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using", "virtual", "void",
            "volatile", "wchar_t", "while", "xor", "xor_eq"});
        return std::ranges::binary_search(keywords, value);
    }

    /// Validates every underscore-separated token of a candidate key.
    [[nodiscard]] static bool valid_candidate(std::string_view value) noexcept {
        std::size_t begin{};
        while (begin < value.size()) {
            const auto separator = value.find('_', begin);
            const auto end = separator == std::string_view::npos ? value.size() : separator;
            if (end - begin < entity_namespace_inference_minimum_prefix_length ||
                !valid_identifier(value.substr(begin, end - begin)))
                return false;
            if (separator == std::string_view::npos)
                return true;
            begin = separator + 1U;
        }
        return false;
    }

    /// Returns one whole namespace component with any leading underscore run removed for candidate validation.
    [[nodiscard]] static std::string_view whole_component_candidate(std::string_view component) noexcept {
        return component.substr(leading_underscore_count(component));
    }

    /// Emits at most two underscore-delimited prefixes and one case-transition prefix.
    template <class Visitor>
    static void append_name_prefixes(std::string_view name, Visitor&& visitor) {
        const auto start = leading_underscore_count(name);
        if (start >= name.size())
            return;
        const auto first_separator = name.find('_', start);
        if (first_separator != std::string_view::npos) {
            // A source entity named with a prefix and Ghidra's trailing-underscore convention (for example `DEC_`)
            // supports that prefix even though the entity itself has no suffix to move into the namespace.
            visitor(name.substr(start, first_separator - start));
            if (first_separator + 1U < name.size()) {
                const auto second_separator = name.find('_', first_separator + 1U);
                if (second_separator != std::string_view::npos && second_separator + 1U < name.size())
                    visitor(name.substr(start, second_separator - start));
            }
        }
        const auto camel_case_prefix = leading_camel_case_prefix(name);
        if (!camel_case_prefix.empty()) {
            visitor(camel_case_prefix);
            // A flattened name can encode multiple namespace levels before its underscore-delimited leaf, for
            // example `tagDEC_u_2`. Count the next component (`DEC`) as evidence too, so the final plan can emit
            // `tag::DEC::u_2` instead of stopping after the first case boundary.
            const auto prefix_end = start + camel_case_prefix.size();
            if (prefix_end < name.size()) {
                const auto suffix = name.substr(prefix_end);
                if (valid_candidate(suffix))
                    visitor(suffix);
                append_name_prefixes(suffix, visitor);
            }
        }
    }

    /// Prefers a supported case-boundary prefix, then the longest supported underscore-delimited prefix.
    [[nodiscard]] std::string_view selected_name_prefix(std::string_view name) const {
        const auto start = leading_underscore_count(name);
        if (start >= name.size())
            return {};
        const auto camel_case_prefix = leading_camel_case_prefix(name);
        if (!camel_case_prefix.empty() && supports(camel_case_prefix))
            return camel_case_prefix;
        const auto first_separator = name.find('_', start);
        if (first_separator == std::string_view::npos || first_separator + 1U >= name.size())
            return {};
        const auto first = name.substr(start, first_separator - start);
        const auto second_separator = name.find('_', first_separator + 1U);
        if (second_separator != std::string_view::npos && second_separator + 1U < name.size()) {
            const auto second = name.substr(start, second_separator - start);
            if (supports(second))
                return second;
        }
        return supports(first) ? first : std::string_view{};
    }

    /// Finds a frequent prefix boundary inside a camel-cased token, including acronym-to-word transitions.
    /// Examples: `tagBSTRBLOB` -> `tag`, `URLDownload` -> `URL`, and `D3DDevice` -> `D3D`.
    [[nodiscard]] static std::string_view leading_camel_case_prefix(std::string_view name) noexcept {
        const auto start = leading_underscore_count(name);
        const auto token_end = name.find('_', start);
        const auto end = token_end == std::string_view::npos ? name.size() : token_end;
        if (start >= end)
            return {};

        const auto is_lower = [](unsigned char character) { return character >= 'a' && character <= 'z'; };
        const auto is_upper = [](unsigned char character) { return character >= 'A' && character <= 'Z'; };
        const auto is_digit = [](unsigned char character) { return character >= '0' && character <= '9'; };
        bool uppercase_or_digit_prefix =
            is_upper(static_cast<unsigned char>(name[start])) || is_digit(static_cast<unsigned char>(name[start]));
        const bool lowercase_leading_prefix = is_lower(static_cast<unsigned char>(name[start]));
        for (auto boundary = start + 1U; boundary < end; ++boundary) {
            const auto previous = static_cast<unsigned char>(name[boundary - 1U]);
            const auto current = static_cast<unsigned char>(name[boundary]);
            const auto next = boundary + 1U < end ? static_cast<unsigned char>(name[boundary + 1U]) : 0U;
            const bool lower_or_digit_to_upper =
                lowercase_leading_prefix &&
                (is_lower(previous) || (is_digit(previous) && !uppercase_or_digit_prefix)) && is_upper(current);
            const bool acronym_to_word = is_upper(previous) && is_upper(current) && is_lower(next);
            uppercase_or_digit_prefix =
                uppercase_or_digit_prefix && (is_upper(current) || is_digit(current));
            if (lower_or_digit_to_upper || acronym_to_word) {
                const auto prefix = name.substr(start, boundary - start);
                return valid_candidate(prefix) ? prefix : std::string_view{};
            }
        }
        return {};
    }

    /// Returns the first byte after a selected prefix and its separating underscore, when present.
    [[nodiscard]] static std::size_t selected_name_prefix_end(
        std::string_view name, std::string_view selected) noexcept {
        const auto end = leading_underscore_count(name) + selected.size();
        return end < name.size() && name[end] == '_' ? end + 1U : end;
    }

    /// Appends selected underscore-separated prefix tokens as inferred namespace components.
    static void append_selected_prefix_components(NamespacePathBuilder& destination, std::string_view selected) {
        std::size_t begin{};
        while (begin < selected.size()) {
            const auto separator = selected.find('_', begin);
            const auto end = separator == std::string_view::npos ? selected.size() : separator;
            destination.append(selected.substr(begin, end - begin), true);
            if (separator == std::string_view::npos)
                break;
            begin = separator + 1U;
        }
    }

    /// Splits a supported existing component, including a supported leading prefix of a longer flattened scope.
    [[nodiscard]] std::string apply_namespace_component(std::string_view component) const {
        // Prefer a supported leading name prefix even if the complete component is also frequent. Namespace records
        // can repeat one long component under different parents; the whole-component candidate must not hide a more
        // specific inferred prefix such as `__acrt_get_process_end_policy` -> `acrt`, leaving `get` in the name.
        std::string result;
        auto remaining = component;
        while (!remaining.empty()) {
            const auto selected = selected_name_prefix(remaining);
            if (selected.empty())
                break;
            const auto remaining_begin = selected_name_prefix_end(remaining, selected);
            if (remaining_begin >= remaining.size())
                break;
            std::size_t prefix_begin{};
            while (prefix_begin < selected.size()) {
                const auto separator = selected.find('_', prefix_begin);
                const auto end = separator == std::string_view::npos ? selected.size() : separator;
                if (!result.empty())
                    result += "::";
                result += selected.substr(prefix_begin, end - prefix_begin);
                if (separator == std::string_view::npos)
                    break;
                prefix_begin = separator + 1U;
            }
            result += "::";
            remaining.remove_prefix(remaining_begin);
        }
        if (!result.empty())
            return result + std::string{remaining};

        // A scope observed only as a component of another entity's path may support the complete component without
        // separately supporting its leading name prefixes. In that case, conservatively split it once.
        const auto candidate = whole_component_candidate(component);
        const auto separator = candidate.find('_');
        if (separator != std::string_view::npos && supports(candidate)) {
            std::string result{candidate.substr(0U, separator)};
            result += "::";
            result += candidate.substr(separator + 1U);
            return result;
        }
        return std::string{component};
    }

    std::set<std::string, std::less<>> supported_prefixes_;
};

} // namespace recode::core
