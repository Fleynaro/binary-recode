// Module purpose: This module owns the process-local cache and lookup of generated artifacts so handlers can reuse
// stable output while canonical state stays elsewhere.
export module recode.runtime.rpc.service.source.generated_source_repository;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_global_symbol;
import recode.runtime.storage.cache_budget;
import recode.observability.telemetry;
import recode.runtime.rpc.protocol.error;
import recode.services.source_materialization.materialization_service;
import std;

namespace generated_source_repository_detail {

using recode::runtime::rpc::service::source::GeneratedFunctionArtifact;
using recode::runtime::rpc::service::source::GeneratedGlobalSymbol;

/// Compares a normalized path prefix using the filesystem's case rules.
/// @param path Candidate absolute or relative path being classified.
/// @param prefix Expected prefix, including a trailing separator when a directory boundary matters.
/// @return True when the candidate begins with the complete prefix; Windows comparisons ignore ASCII letter case.
[[nodiscard]] bool path_starts_with(std::string_view path, std::string_view prefix) noexcept {
    if (path.size() < prefix.size())
        return false;
#if defined(_WIN32)
    const auto fold_ascii = [](unsigned char character) noexcept {
        return character >= static_cast<unsigned char>('A') && character <= static_cast<unsigned char>('Z')
                   ? static_cast<unsigned char>(character + ('a' - 'A'))
                   : character;
    };
    return std::ranges::equal(prefix, path.substr(0U, prefix.size()), [&](char expected, char actual) {
        return fold_ascii(static_cast<unsigned char>(expected)) == fold_ascii(static_cast<unsigned char>(actual));
    });
#else
    return path.starts_with(prefix);
#endif
}

/// Compares a normalized path suffix using the filesystem's case rules.
/// @param path Candidate normalized path supplied by the editor or RPC caller.
/// @param suffix Expected generated path suffix beginning at a directory boundary.
/// @return True when the candidate ends with the complete suffix.
[[nodiscard]] bool path_ends_with(std::string_view path, std::string_view suffix) noexcept {
    return path.size() >= suffix.size() && path_starts_with(path.substr(path.size() - suffix.size()), suffix);
}

/// Adds estimated allocation bytes without allowing malformed or enormous artifacts to wrap the budget counter.
/// @param current Partial byte estimate accumulated from an artifact value.
/// @param additional Newly measured capacity or object overhead.
/// @return Saturated byte estimate suitable for a later budget rejection.
[[nodiscard]] std::uint64_t saturating_add(std::uint64_t current, std::uint64_t additional) noexcept {
    return additional > std::numeric_limits<std::uint64_t>::max() - current
               ? std::numeric_limits<std::uint64_t>::max()
               : current + additional;
}

/// Estimates dynamic JSON storage recursively without serializing or copying the artifact.
/// @param value Existing immutable JSON node owned by the generated artifact.
/// @param depth Current nesting depth, capped so corrupt or adversarial trees cannot exhaust the stack.
/// @return Approximate node, container, key, and string allocation bytes; saturation means the value is inadmissible.
[[nodiscard]] std::uint64_t estimate_json_bytes(const recode::runtime::rpc::JsonValue& value, std::size_t depth = 0U) {
    using Json = recode::runtime::rpc::JsonValue;
    if (depth > 64U)
        return std::numeric_limits<std::uint64_t>::max();
    auto bytes = static_cast<std::uint64_t>(sizeof(Json));
    return std::visit(
        [&](const auto& storage) {
            using Value = std::decay_t<decltype(storage)>;
            if constexpr (std::is_same_v<Value, std::string>) {
                return saturating_add(bytes, static_cast<std::uint64_t>(storage.capacity()));
            } else if constexpr (std::is_same_v<Value, Json::Array>) {
                bytes = saturating_add(bytes, static_cast<std::uint64_t>(storage.capacity()) * sizeof(Json));
                for (const auto& child : storage)
                    bytes = saturating_add(bytes, estimate_json_bytes(child, depth + 1U));
                return bytes;
            } else if constexpr (std::is_same_v<Value, Json::Object>) {
                using Entry = Json::Object::value_type;
                bytes = saturating_add(bytes, static_cast<std::uint64_t>(storage.size()) * (sizeof(Entry) + 48U));
                for (const auto& [key, child] : storage) {
                    bytes = saturating_add(bytes, static_cast<std::uint64_t>(key.capacity()));
                    bytes = saturating_add(bytes, estimate_json_bytes(child, depth + 1U));
                }
                return bytes;
            } else {
                return bytes;
            }
        },
        value.storage());
}

/// Estimates variable identity, strings, and ABI storage pieces retained by one generated artifact.
/// @param variable Immutable variable binding copied into the generated source and high-Pcode views.
/// @return Conservative byte charge for its fixed object and dynamic text/storage vectors.
[[nodiscard]] std::uint64_t estimate_variable_bytes(const recode::core::VariableDescription& variable) noexcept {
    auto bytes = static_cast<std::uint64_t>(sizeof(variable) + 192U);
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(variable.id.value().size()));
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(variable.name.capacity()));
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(variable.type.value().size()));
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(variable.source.capacity()));
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(variable.storage.pieces.capacity()) *
                                     (sizeof(recode::core::StorageLocation) + 96U));
    return bytes;
}

/// Estimates the bytes owned by a function signature, including parameter text and ABI storage pieces.
/// @param signature Canonical signature retained with the generated source artifact.
/// @return Conservative resident-byte charge for the signature tree.
[[nodiscard]] std::uint64_t estimate_signature_bytes(const recode::core::FunctionSignature& signature) noexcept {
    auto bytes = static_cast<std::uint64_t>(sizeof(signature) + 256U);
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(signature.comment.capacity()));
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(signature.return_type.value().size()));
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(signature.return_storage.capacity()) *
                                     (sizeof(recode::core::StorageLocation) + 96U));
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(signature.calling_convention.name.capacity()));
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(signature.calling_convention.compiler_spec_id.capacity()));
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(signature.source.capacity()));
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(signature.parameters.capacity()) *
                                     sizeof(recode::core::FunctionParameter));
    for (const auto& parameter : signature.parameters) {
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(parameter.name.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(parameter.type.value().size()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(parameter.comment.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(parameter.id.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(parameter.storage.capacity()) *
                                         (sizeof(recode::core::StorageLocation) + 96U));
    }
    return bytes;
}

/// Estimates the owned allocations of one complete generated function artifact without creating a serialized copy.
/// @param artifact Immutable generated source, graph, and navigation snapshot retained by the source repository.
/// @return Conservative estimate used for admission; saturation causes the repository to reject the artifact.
[[nodiscard]] std::uint64_t estimate_artifact_bytes(const GeneratedFunctionArtifact& artifact) {
    auto bytes = static_cast<std::uint64_t>(sizeof(artifact) + 512U);
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(artifact.source.capacity()));
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(artifact.high_pcode.capacity()));
    if (artifact.signature)
        bytes = saturating_add(bytes, estimate_signature_bytes(*artifact.signature));
    const auto add_json_array = [&](const recode::runtime::rpc::JsonValue::Array& array) {
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(array.capacity()) *
                                         sizeof(recode::runtime::rpc::JsonValue));
        for (const auto& value : array)
            bytes = saturating_add(bytes, estimate_json_bytes(value));
    };
    add_json_array(artifact.high_pcode_operations);
    add_json_array(artifact.high_pcode_values);
    add_json_array(artifact.high_pcode_local_variables);
    add_json_array(artifact.source_local_types);
    add_json_array(artifact.high_pcode_instructions);
    add_json_array(artifact.high_control_flow_blocks);
    add_json_array(artifact.high_control_flow_edges);
    add_json_array(artifact.high_pcode_source_nodes);
    add_json_array(artifact.entries);
    add_json_array(artifact.instruction_mappings);
    add_json_array(artifact.instruction_coverage_mappings);
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(artifact.local_symbol_bindings.size()) *
                                     (sizeof(std::pair<const std::string, recode::core::VariableDescription>) + 64U));
    for (const auto& [key, variable] : artifact.local_symbol_bindings) {
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(key.capacity()));
        bytes = saturating_add(bytes, estimate_variable_bytes(variable));
    }
    bytes = saturating_add(bytes, static_cast<std::uint64_t>(artifact.globals.capacity()) *
                                     sizeof(GeneratedGlobalSymbol));
    for (const auto& global : artifact.globals) {
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(global.id.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(global.name.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(global.type_id.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(global.space.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(global.namespace_name.capacity()));
    }
    return bytes;
}

/// Estimates the map nodes, identities, names, types, and spaces in a derived global-symbol snapshot.
/// @param symbols Complete symbol map proposed for process-local source lookup.
/// @return Conservative resident-byte charge for all retained map entries and their text.
[[nodiscard]] std::uint64_t estimate_global_symbols_bytes(
    const std::map<std::string, GeneratedGlobalSymbol>& symbols) noexcept {
    auto bytes = static_cast<std::uint64_t>(symbols.size()) *
                 (sizeof(std::pair<const std::string, GeneratedGlobalSymbol>) + 64U);
    for (const auto& [key, symbol] : symbols) {
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(key.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(symbol.id.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(symbol.name.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(symbol.type_id.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(symbol.space.capacity()));
        bytes = saturating_add(bytes, static_cast<std::uint64_t>(symbol.namespace_name.capacity()));
    }
    return bytes;
}

} // namespace generated_source_repository_detail

export namespace recode::runtime::rpc::service::source {

namespace telemetry = recode::observability::telemetry;

/// Pins one immutable generated function artifact independently from its repository LRU entry.
using GeneratedArtifactHandle = std::shared_ptr<const GeneratedFunctionArtifact>;

/// Pins one immutable global-symbol snapshot independently from the repository's current view.
struct GeneratedGlobalSymbolsSnapshot final {
    /// Complete derived global-symbol lookup map for one canonical source snapshot.
    std::map<std::string, GeneratedGlobalSymbol> symbols;
    /// Stable pointers into the immutable map, addressed by compact 32-bit candidate ordinals.
    std::vector<const GeneratedGlobalSymbol*> ordered_symbols;
    /// Lowercased name, identity, and hexadecimal address used for exact substring verification.
    std::vector<std::string> searchable_text;
    /// Three-byte ASCII/UTF-8 substring postings, bounded by a fixed membership cap.
    std::unordered_map<std::string, std::vector<std::uint32_t>> ngram_postings;
    /// False when the bounded index cannot represent the complete retained map.
    bool search_index_complete{true};

    /// Releases every auxiliary allocation when index construction exceeds its resource budget.
    void discard_search_index() noexcept {
        std::vector<const GeneratedGlobalSymbol*>{}.swap(ordered_symbols);
        std::vector<std::string>{}.swap(searchable_text);
        std::unordered_map<std::string, std::vector<std::uint32_t>>{}.swap(ngram_postings);
    }

    /// Builds the bounded substring index once when a new global snapshot is installed.
    void build_search_index() {
        constexpr std::size_t maximum_postings{4'000'000U};
        std::size_t posting_count{};
        discard_search_index();
        search_index_complete = symbols.size() <= std::numeric_limits<std::uint32_t>::max();
        if (!search_index_complete)
            return;
        ordered_symbols.reserve(symbols.size());
        searchable_text.reserve(symbols.size());
        for (const auto& [id, symbol] : symbols) {
            const auto ordinal = static_cast<std::uint32_t>(ordered_symbols.size());
            ordered_symbols.push_back(&symbol);
            auto text = symbol.name + " " + id + " " + std::format("0x{:X}", symbol.address);
            for (auto& character : text)
                character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
            searchable_text.push_back(std::move(text));
            const auto& indexed_text = searchable_text.back();
            std::vector<std::string_view> grams;
            constexpr std::size_t trigram_width{3U};
            if (indexed_text.size() >= trigram_width)
                for (std::size_t offset{}; offset + trigram_width <= indexed_text.size(); ++offset)
                    grams.emplace_back(indexed_text.data() + offset, trigram_width);
            std::ranges::sort(grams);
            grams.erase(std::unique(grams.begin(), grams.end()), grams.end());
            for (const auto gram : grams) {
                if (posting_count >= maximum_postings) {
                    search_index_complete = false;
                    discard_search_index();
                    return;
                }
                std::string key;
                key.reserve(gram.size() + 1U);
                key.push_back(static_cast<char>('0' + gram.size()));
                key.append(gram);
                ngram_postings[std::move(key)].push_back(ordinal);
                ++posting_count;
            }
        }
        if (search_index_resident_bytes() > maximum_search_index_bytes) {
            search_index_complete = false;
            discard_search_index();
        }
    }

    /// Returns a bounded candidate ordinal list for a lowercased substring query.
    /// @param query Lowercased query string using the same character folding as `searchable_text`.
    /// @return Empty when no candidate exists, ordinals for exact verification, or no value when the bounded index
    /// cannot answer the query without exceeding its candidate budget.
    [[nodiscard]] std::optional<std::vector<std::uint32_t>> search_candidates(std::string_view query) const {
        constexpr std::size_t maximum_candidates{50'000U};
        if (!search_index_complete || query.empty())
            return std::nullopt;
        // Short queries have no selective trigram. The symbol cache is explicitly capped by the shared 64 MiB
        // generated-global budget, so scan it only when the complete candidate set also fits this hard limit.
        if (query.size() < 3U) {
            if (ordered_symbols.size() > maximum_candidates)
                return std::nullopt;
            std::vector<std::uint32_t> candidates;
            candidates.reserve(ordered_symbols.size());
            for (std::size_t ordinal{}; ordinal < ordered_symbols.size(); ++ordinal)
                candidates.push_back(static_cast<std::uint32_t>(ordinal));
            return candidates;
        }
        std::vector<std::string_view> grams;
        constexpr std::size_t trigram_width{3U};
        for (std::size_t offset{}; offset + trigram_width <= query.size(); ++offset)
            grams.emplace_back(query.data() + offset, trigram_width);
        std::ranges::sort(grams);
        grams.erase(std::unique(grams.begin(), grams.end()), grams.end());
        const std::vector<std::uint32_t>* selected{};
        for (const auto gram : grams) {
            std::string key;
            key.reserve(gram.size() + 1U);
            key.push_back(static_cast<char>('0' + gram.size()));
            key.append(gram);
            const auto found = ngram_postings.find(key);
            if (found == ngram_postings.end())
                return std::vector<std::uint32_t>{};
            if (selected == nullptr || found->second.size() < selected->size())
                selected = &found->second;
        }
        if (selected == nullptr || selected->size() > maximum_candidates)
            return std::nullopt;
        return *selected;
    }

    /// Returns one symbol by the stable candidate ordinal produced by `search_candidates`.
    [[nodiscard]] const GeneratedGlobalSymbol* symbol(std::uint32_t ordinal) const noexcept {
        return ordinal < ordered_symbols.size() ? ordered_symbols[ordinal] : nullptr;
    }

    /// Returns exact normalized search text for one candidate ordinal.
    [[nodiscard]] std::string_view text(std::uint32_t ordinal) const noexcept {
        return ordinal < searchable_text.size() ? std::string_view{searchable_text[ordinal]} : std::string_view{};
    }

    /// Estimates the bounded auxiliary index retained beside the symbol map.
    [[nodiscard]] std::uint64_t search_index_resident_bytes() const noexcept {
        std::uint64_t bytes = static_cast<std::uint64_t>(ordered_symbols.capacity()) *
                                  sizeof(const GeneratedGlobalSymbol*) +
                              static_cast<std::uint64_t>(searchable_text.capacity()) * sizeof(std::string) +
                              static_cast<std::uint64_t>(ngram_postings.bucket_count()) * sizeof(void*);
        for (const auto& value : searchable_text)
            bytes = generated_source_repository_detail::saturating_add(
                bytes, static_cast<std::uint64_t>(value.capacity()));
        for (const auto& [gram, postings] : ngram_postings) {
            bytes = generated_source_repository_detail::saturating_add(
                bytes, static_cast<std::uint64_t>(gram.capacity() + sizeof(std::pair<const std::string,
                                                                                     std::vector<std::uint32_t>>) +
                                                                         64U));
            bytes = generated_source_repository_detail::saturating_add(
                bytes, static_cast<std::uint64_t>(postings.capacity()) * sizeof(std::uint32_t));
        }
        return bytes;
    }

    /// Maximum retained RAM for this optional search index, independent of symbol-map size.
    static constexpr std::uint64_t maximum_search_index_bytes{32U * 1024U * 1024U};
};

using GeneratedGlobalSymbolsHandle = std::shared_ptr<const GeneratedGlobalSymbolsSnapshot>;

/// Owns process-local generated function artifacts and derived global-symbol snapshots.
/// A narrow internal mutex protects cache bookkeeping because bounded report batches and queue publishers can now
/// request independent artifacts concurrently; expensive artifact construction remains outside the lock.
class GeneratedSourceRepository final {
public:
    /// Binds this repository to the process-wide cache budget or an isolated test budget.
    /// @param cache_budget Shared ledger used to bound generated artifacts and global-symbol snapshots; null selects the process default.
    explicit GeneratedSourceRepository(
        std::shared_ptr<recode::runtime::storage::CacheBudgetManager> cache_budget =
            recode::runtime::storage::shared_runtime_cache_budget())
        : cache_budget_(cache_budget ? std::move(cache_budget)
                                     : recode::runtime::storage::shared_runtime_cache_budget()) {}

    /// Returns the stable Ghidra-style source basename derived only from a function entry address.
    /// @param function Canonical function snapshot whose display name must not affect generated paths.
    /// @return Uppercase hexadecimal basename without an address prefix, such as `FUN_140001000`.
    [[nodiscard]] static std::string function_source_name(const recode::core::FunctionSnapshot& function) {
        return recode::services::source_materialization::function_source_name(function);
    }

    /// Maximum project function count before address-prefix grouping is enabled within each namespace.
    static constexpr std::size_t default_function_directory_member_limit{
        recode::services::source_materialization::default_function_directory_member_limit};

    /// Returns the leaf directory for one function beneath its sanitized namespace path.
    /// @param function Canonical function snapshot whose entry address determines the stable directory.
    /// @param function_count Number of functions considered by the default project layout.
    /// @return A namespace-relative per-function directory, with address-prefix groups for large projects.
    [[nodiscard]] static std::filesystem::path
    function_source_directory_relative_path(const recode::core::FunctionSnapshot& function,
                                            std::size_t function_count = 0U) {
        return function_source_relative_path(function, ".cpp", function_count).parent_path();
    }

    /// Returns the deterministic include spelling emitted by the function artifact renderer before layout overrides.
    /// @param function Canonical function snapshot whose entry address determines the stable directory.
    /// @param function_count Number of functions considered by the current default project layout.
    /// @return The renderer's default header path, which publication replaces with the assigned file path.
    [[nodiscard]] static std::filesystem::path
    function_artifact_default_include_path(const recode::core::FunctionSnapshot& function,
                                           std::size_t function_count = 0U) {
        return function_source_relative_path(function, ".h",
                                             std::max(function_count, default_function_directory_member_limit + 1U));
    }

    /// Returns one project-relative generated source path for a function and extension.
    /// @param function Canonical function snapshot whose entry address determines the path.
    /// @param extension Generated suffix, normally `.cpp` or `.h`.
    /// @param function_count Number of functions considered by the default project layout.
    /// @return Namespace-aligned relative path with bounded address-prefix sharding.
    [[nodiscard]] static std::filesystem::path
    function_source_relative_path(const recode::core::FunctionSnapshot& function, std::string_view extension,
                                  std::size_t function_count = 0U) {
        const auto paths = recode::services::source_materialization::function_source_paths(function, function_count);
        if (!paths)
            return {};
        auto path = std::filesystem::path{paths->implementation_relative_path};
        if (extension != ".cpp")
            path.replace_extension(extension);
        return path;
    }

    /// Returns the shared generated include path for one Ghidra imported-function library namespace.
    /// @param function External function whose namespace begins with its Ghidra library component.
    /// @return One stable `libs/<library>.h` path, or an empty path when the function has no library namespace.
    [[nodiscard]] static std::filesystem::path
    imported_library_header_relative_path(const recode::core::FunctionSnapshot& function) {
        if (!function.external || function.namespace_name.empty())
            return {};
        const auto separator = function.namespace_name.find("::");
        std::string library = function.namespace_name.substr(0U, separator);
        if (library.empty())
            return {};
        std::ranges::transform(library, library.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        constexpr std::string_view dll_suffix{".dll"};
        if (library.size() > dll_suffix.size() && std::string_view{library}.ends_with(dll_suffix))
            library.resize(library.size() - dll_suffix.size());
        constexpr std::string_view sanitized_dll_suffix{"_dll"};
        if (library.size() > sanitized_dll_suffix.size() && std::string_view{library}.ends_with(sanitized_dll_suffix))
            library.resize(library.size() - sanitized_dll_suffix.size());
        if (library.empty())
            return {};
        return std::filesystem::path{"libs"} /
               (recode::core::generated_source_path_component(library) + ".h");
    }

    /// Matches a source or header document path to a function after normalizing Windows separators.
    /// @param path Absolute or root-relative frontend document path.
    /// @param function Canonical function snapshot whose generated path is expected.
    /// @param extension Expected generated suffix, normally `.cpp` or `.h`.
    /// @return True when the normalized path ends in the function's generated relative path.
    [[nodiscard]] static bool is_function_document_path(std::string path,
                                                        const recode::core::FunctionSnapshot& function,
                                                        std::string_view extension,
                                                        std::size_t function_count = 0U) {
        std::ranges::replace(path, '\\', '/');
        const auto expected = function_source_relative_path(function, extension, function_count).generic_string();
        const auto absolute_suffix = "/" + expected;
        return (path.size() == expected.size() &&
                generated_source_repository_detail::path_starts_with(path, expected)) ||
               generated_source_repository_detail::path_ends_with(path, absolute_suffix);
    }

    /// Identifies function source/header paths before a caller scans the function inventory for an exact match.
    /// @param path Absolute or root-relative frontend document path.
    /// @param project_root Absolute root directory recorded for the open project.
    /// @return True only for a generated `.cpp` or `.h` path below the function-source directory.
    [[nodiscard]] static bool is_function_document_path_shape(std::string path, std::string_view project_root) {
        std::ranges::replace(path, '\\', '/');
        if (!path.ends_with(".cpp") && !path.ends_with(".h"))
            return false;
        const auto relative_prefix = std::string{"functions/"};
        const auto recode_prefix = std::string{"recode/functions/"};
        const auto absolute_prefix =
            (std::filesystem::path(project_root) / "recode" / "functions").generic_string() + "/";
        return generated_source_repository_detail::path_starts_with(path, relative_prefix) ||
               generated_source_repository_detail::path_starts_with(path, recode_prefix) ||
               generated_source_repository_detail::path_starts_with(path, absolute_prefix);
    }

    /// Converts a generated-source document path into its exact project-relative key.
    /// @param path Absolute, `recode`-prefixed, or project-relative path under the generated root.
    /// @param project_root Absolute root directory recorded for the open project.
    /// @return A normalized relative key for a path inside `recode/`, or null for paths outside it.
    [[nodiscard]] static std::optional<std::string> generated_source_relative_path(std::string path,
                                                                                   std::string_view project_root) {
        std::ranges::replace(path, '\\', '/');
        const auto absolute_prefix =
            (std::filesystem::path(project_root) / "recode").generic_string() + "/";
        std::string relative_path;
        if (generated_source_repository_detail::path_starts_with(path, absolute_prefix))
            relative_path = path.substr(absolute_prefix.size());
        else if (generated_source_repository_detail::path_starts_with(path, "recode/"))
            relative_path = path.substr(std::string_view{"recode/"}.size());
        else {
            const std::filesystem::path candidate{path};
            if (candidate.is_absolute() || candidate.has_root_name() || candidate.has_root_directory())
                return std::nullopt;
            relative_path = std::move(path);
        }

        const std::filesystem::path candidate{relative_path};
        const auto normalized = candidate.lexically_normal().generic_string();
        if (relative_path.empty() || relative_path.find(':') != std::string::npos || normalized != relative_path ||
            normalized == "." || normalized.starts_with("../") || normalized == ".." ||
            candidate.is_absolute() || candidate.has_root_name() || candidate.has_root_directory())
            return std::nullopt;
        return normalized;
    }

    /// Maximum global declaration members in one section/namespace generated header shard.
    static constexpr std::size_t default_global_file_member_limit{1000U};

    /// Returns the persisted source-version manifest that permits generated functions to be reused on startup.
    /// @return Relative hidden metadata path below `recode/`.
    [[nodiscard]] static std::filesystem::path function_manifest_relative_path() {
        return std::filesystem::path{".function-generation.json"};
    }

    /// Decides whether a canonical function has enough owned bytes to produce a meaningful source artifact.
    /// @param function Current canonical function snapshot whose body determines source eligibility.
    /// @return True when the function body has at least one owned address range.
    [[nodiscard]] static bool is_source_generatable(const recode::core::FunctionSnapshot& function) noexcept {
        return !function.body.empty();
    }

    /// Verifies a prior complete source tree against the current revision and all source-generatable functions.
    /// @param generated_root Absolute `recode/` root containing the manifest and function files.
    /// @param source_version Current canonical/source overlay revision used to generate the files.
    /// @param functions Canonical function ordering; empty-body PE placeholders are excluded from source generation.
    /// @return True only when the manifest and every expected source/header path match and exist on disk.
    [[nodiscard]] static bool has_current_function_manifest(const std::filesystem::path& generated_root,
                                                            std::uint64_t source_version,
                                                            std::span<const recode::core::FunctionSnapshot> functions,
                                                            std::size_t function_layout_count = 0U) {
        const auto manifest_path = generated_root / function_manifest_relative_path();
        std::ifstream input(manifest_path, std::ios::binary);
        if (!input)
            return false;
        std::error_code manifest_error;
        const auto manifest_size = std::filesystem::file_size(manifest_path, manifest_error);
        if (manifest_error || manifest_size > 16U * 1024U * 1024U)
            return false;
        const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
        try {
            const auto manifest = recode::runtime::rpc::JsonValue::parse(contents);
            if (!manifest.is_object() || manifest.at("schemaVersion").integer() != 1 ||
                manifest.at("sourceVersion").integer() != static_cast<std::int64_t>(source_version))
                return false;
            const auto& recorded_functions = manifest.at("functions").array();
            const auto expected_function_count = static_cast<std::size_t>(
                std::ranges::count_if(functions, &GeneratedSourceRepository::is_source_generatable));
            if (recorded_functions.size() != expected_function_count)
                return false;
            std::size_t manifest_index{};
            for (const auto& function : functions) {
                if (!is_source_generatable(function))
                    continue;
                const auto effective_function_count = function_layout_count == 0U ? functions.size()
                                                                                  : function_layout_count;
                const auto source_path =
                    function_source_relative_path(function, ".cpp", effective_function_count);
                const auto header_path = function_source_relative_path(function, ".h", effective_function_count);
                const auto& recorded = recorded_functions[manifest_index++];
                if (recorded.at("functionId").string() != function.key.entity.value() ||
                    recorded.at("sourcePath").string() != source_path.generic_string() ||
                    recorded.at("headerPath").string() != header_path.generic_string() ||
                    !std::filesystem::is_regular_file(generated_root / source_path) ||
                    !std::filesystem::is_regular_file(generated_root / header_path))
                    return false;
            }
            return true;
        } catch (...) {
            return false;
        }
    }

    /// Persists every source-generatable function after its generated source and header have been published.
    /// @param generated_root Absolute `recode/` root receiving the manifest.
    /// @param source_version Canonical/source overlay revision represented by the completed files.
    /// @param functions Deterministic project function inventory; empty-body placeholders are not serialized.
    /// @throws RpcError when manifest publication fails.
    static void write_function_manifest(const std::filesystem::path& generated_root, std::uint64_t source_version,
                                        std::span<const recode::core::FunctionSnapshot> functions,
                                        std::size_t function_layout_count = 0U) {
        recode::runtime::rpc::JsonValue::Array entries;
        entries.reserve(static_cast<std::size_t>(
            std::ranges::count_if(functions, &GeneratedSourceRepository::is_source_generatable)));
        const auto effective_function_count = function_layout_count == 0U ? functions.size() : function_layout_count;
        for (const auto& function : functions) {
            if (!is_source_generatable(function))
                continue;
            entries.push_back(recode::runtime::rpc::object(
                {{"functionId", function.key.entity.value()},
                 {"sourcePath", function_source_relative_path(function, ".cpp", effective_function_count).generic_string()},
                 {"headerPath", function_source_relative_path(function, ".h", effective_function_count).generic_string()}}));
        }
        const auto manifest =
            recode::runtime::rpc::object({{"schemaVersion", std::int64_t{1}},
                                          {"sourceVersion", static_cast<std::int64_t>(source_version)},
                                          {"functions", std::move(entries)}});
        std::error_code error;
        write_generated(generated_root / function_manifest_relative_path(), manifest.stringify(), error);
    }

    /// Resolves a generated global shard from relative, `recode`-prefixed, or project-absolute paths.
    /// @param path Absolute or root-relative frontend document path.
    /// @param project_root Absolute root directory recorded for the open project.
    /// @return Stable shard index when the path names a default global shard.
    [[nodiscard]] static std::optional<std::size_t> global_shard_index_from_path(std::string_view path,
                                                                                 std::string_view project_root) {
        std::string normalized{path};
        std::ranges::replace(normalized, '\\', '/');
        constexpr std::string_view global_prefix{"globals/"};
        constexpr std::string_view default_name{"default"};
        if (normalized.starts_with("recode/"))
            normalized.erase(0U, std::string_view{"recode/"}.size());
        auto absolute_root = (std::filesystem::path(project_root) / "recode").generic_string();
        std::ranges::replace(absolute_root, '\\', '/');
        const auto absolute_prefix = absolute_root + "/";
        if (normalized.size() >= absolute_prefix.size() &&
            std::equal(absolute_prefix.begin(), absolute_prefix.end(), normalized.begin(),
                       [](unsigned char expected, unsigned char actual) {
                           return std::tolower(expected) == std::tolower(actual);
                       }))
            normalized.erase(0U, absolute_prefix.size());
        if (!normalized.starts_with(global_prefix) || !normalized.ends_with(".h"))
            return std::nullopt;
        const std::filesystem::path relative{normalized};
        if (relative.lexically_normal().generic_string() != normalized || relative.is_absolute() ||
            relative.has_root_name() || relative.has_root_directory())
            return std::nullopt;
        const auto filename = relative.filename().generic_string();
        const auto name = std::string_view{filename}.substr(0U, filename.size() - 2U);
        if (name == default_name)
            return 0U;
        if (!name.starts_with("default_") || name.size() <= std::string_view{"default_"}.size())
            return std::nullopt;
        const auto digits = name.substr(std::string_view{"default_"}.size());
        std::size_t index{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), index);
        if (error != std::errc{} || end != digits.data() + digits.size() || index == 0U)
            return std::nullopt;
        return index;
    }

    /// Finds and pins one cached artifact by its stable function-and-revision key.
    /// @param key Stable cache key produced by the source generation caller.
    /// @return Shared immutable handle, or empty when the key is not cached; the handle survives LRU eviction.
    [[nodiscard]] GeneratedArtifactHandle find_artifact(std::string_view key) const {
        const std::scoped_lock lock{mutex_};
        return find_artifact_locked(key);
    }

    /// Reports whether the repository has an artifact for a stable function-and-revision key.
    /// @param key Stable cache key produced by the source generation caller.
    /// @return True when the artifact is already cached.
    [[nodiscard]] bool contains_artifact(std::string_view key) const {
        return static_cast<bool>(find_artifact(key));
    }

    /// Returns a cached artifact or generates one budgeted immutable handle for the requested key.
    /// @param key Stable cache key produced by the source generation caller.
    /// @param factory Produces the artifact only when no matching entry is cached; it runs without the cache lock.
    /// @return Shared artifact handle that remains valid when its cache entry is later evicted.
    /// @throws RpcError when the generated artifact alone exceeds its category budget or process admission is full.
    [[nodiscard]] GeneratedArtifactHandle
    get_or_create_artifact(std::string key, std::function<GeneratedFunctionArtifact()> factory) const {
        if (const auto cached = find_artifact(key))
            return cached;
        auto entry = std::make_shared<CachedArtifact>();
        entry->value = factory();
        entry->resident_bytes = generated_source_repository_detail::estimate_artifact_bytes(entry->value);
        const auto limits = cache_budget_->limits();
        constexpr auto generated_category_index =
            static_cast<std::size_t>(recode::runtime::storage::CacheCategory::generated_artifacts);
        constexpr auto transient_generated_category_index =
            static_cast<std::size_t>(recode::runtime::storage::CacheCategory::transient_generated_artifacts);
        const auto category_limit = limits.category_limits[generated_category_index].resident_bytes;
        const auto transient_category_limit =
            limits.category_limits[transient_generated_category_index].resident_bytes;
        const auto maximum_supported_artifact_bytes = std::max(category_limit, transient_category_limit);
        if (entry->resident_bytes > maximum_supported_artifact_bytes) {
            const auto reported_bytes = std::min<std::uint64_t>(
                entry->resident_bytes, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()));
            telemetry::log(
                telemetry::Severity::warning, "source", "Generated function artifact exceeded its bounded cache limits",
                std::array{telemetry::Field{"recode.cache.category", std::string{"transient_generated_artifacts"}},
                           telemetry::Field{"recode.cache.requested_resident_bytes",
                                            static_cast<std::int64_t>(reported_bytes)}});
            throw RpcError{-32001,
                           "Generated function source and graph data exceed the bounded runtime cache budget; "
                           "split the function artifact or close another project before retrying."};
        }

        constexpr std::uint64_t maximum_cached_artifact_bytes{64ULL * 1024ULL * 1024ULL};
        // The shared 64 MiB byte budget remains the hard resident-memory bound. A larger item cap lets one bounded
        // all-functions source pass retain compact source-text artifacts between each function's header and body.
        constexpr std::size_t maximum_cached_artifact_count{512U};
        const bool local_cache_eligible = entry->resident_bytes <= maximum_cached_artifact_bytes &&
                                          entry->resident_bytes <= category_limit;
        const auto footprint = recode::runtime::storage::CacheFootprint{entry->resident_bytes, 0U, 0U};
        auto budget = local_cache_eligible
                          ? cache_budget_->try_reserve(recode::runtime::storage::CacheCategory::generated_artifacts,
                                                       footprint,
                                                       recode::runtime::storage::CacheAccessPattern::interactive)
                          : std::optional<recode::runtime::storage::CacheBudgetLease>{};
        bool transient_admission = !local_cache_eligible;
        // Only cache bookkeeping is serialized during pressure relief; other functions can keep rendering concurrently.
        if (!budget && local_cache_eligible) {
            const std::scoped_lock lock{mutex_};
            while (!budget && evict_one_unpinned_artifact())
                budget = cache_budget_->try_reserve(recode::runtime::storage::CacheCategory::generated_artifacts,
                                                    footprint,
                                                    recode::runtime::storage::CacheAccessPattern::interactive);
        }
        // Artifacts larger than the retained LRU, or blocked by interactive cache pressure, are still valid outputs.
        // Account them only for their live publish/decompile handle, using the explicitly bounded transient reserve.
        if (!budget) {
            budget = cache_budget_->try_reserve(recode::runtime::storage::CacheCategory::transient_generated_artifacts,
                                                footprint,
                                                recode::runtime::storage::CacheAccessPattern::bounded_transient);
            transient_admission = static_cast<bool>(budget);
        }
        if (!budget) {
            const auto reported_bytes = std::min<std::uint64_t>(
                entry->resident_bytes, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()));
            const auto usage = cache_budget_->snapshot();
            constexpr auto listing_category_index =
                static_cast<std::size_t>(recode::runtime::storage::CacheCategory::listing_chunks);
            const auto to_telemetry_integer = [](std::uint64_t value) noexcept {
                return static_cast<std::int64_t>(std::min<std::uint64_t>(
                    value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
            };
            telemetry::log(
                telemetry::Severity::warning, "source", "Generated function artifact was rejected by shared cache pressure",
                std::array{telemetry::Field{"recode.cache.category", std::string{"generated_artifacts"}},
                           telemetry::Field{"recode.cache.requested_resident_bytes",
                                            static_cast<std::int64_t>(reported_bytes)},
                           telemetry::Field{"recode.cache.total_resident_bytes",
                                            to_telemetry_integer(usage.total.resident_bytes)},
                           telemetry::Field{"recode.cache.generated_artifacts_resident_bytes",
                                            to_telemetry_integer(
                                                usage.by_category[generated_category_index].resident_bytes)},
                           telemetry::Field{"recode.cache.transient_generated_artifacts_resident_bytes",
                                            to_telemetry_integer(usage.by_category[static_cast<std::size_t>(
                                                recode::runtime::storage::CacheCategory::transient_generated_artifacts)]
                                                                     .resident_bytes)},
                           telemetry::Field{"recode.cache.listing_chunks_resident_bytes",
                                            to_telemetry_integer(
                                                usage.by_category[listing_category_index].resident_bytes)},
                           telemetry::Field{"recode.cache.total_resident_limit_bytes",
                                            to_telemetry_integer(limits.total_resident_bytes)},
                           telemetry::Field{"recode.cache.bounded_transient_reserve_bytes",
                                            to_telemetry_integer(limits.bounded_transient_reserve_bytes)}});
            throw RpcError{-32001,
                           "The shared runtime cache budget is full for generated function data; finish or cancel "
                           "other large reads, reduce concurrent project activity, or retry this function."};
        }
        entry->budget = std::move(*budget);

        if (transient_admission) {
            const auto usage = cache_budget_->snapshot();
            const auto to_telemetry_integer = [](std::uint64_t value) noexcept {
                return static_cast<std::int64_t>(std::min<std::uint64_t>(
                    value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
            };
            telemetry::log(
                telemetry::Severity::info, "source", "Generated function artifact uses bounded transient cache admission",
                std::array{telemetry::Field{"recode.cache.category", std::string{"transient_generated_artifacts"}},
                           telemetry::Field{"recode.cache.admission", std::string{"bounded_transient"}},
                           telemetry::Field{"recode.cache.requested_resident_bytes",
                                            to_telemetry_integer(entry->resident_bytes)},
                           telemetry::Field{"recode.cache.total_resident_bytes",
                                            to_telemetry_integer(usage.total.resident_bytes)}});
        }
        const std::scoped_lock lock{mutex_};
        // A queue publisher or another report worker may have populated this key while the factory ran.
        if (const auto cached = find_artifact_locked(key))
            return cached;
        while (local_cache_eligible && !recent_artifact_keys_.empty() &&
               (artifacts_.size() >= maximum_cached_artifact_count ||
                cached_artifact_bytes_ > maximum_cached_artifact_bytes - entry->resident_bytes)) {
            if (!evict_one_unpinned_artifact())
                break;
        }
        if (!transient_admission && local_cache_eligible && artifacts_.size() < maximum_cached_artifact_count &&
            cached_artifact_bytes_ <= maximum_cached_artifact_bytes - entry->resident_bytes) {
            recent_artifact_keys_.push_front(key);
            entry->recent_position = recent_artifact_keys_.begin();
            entry->in_lru = true;
            cached_artifact_bytes_ += entry->resident_bytes;
            artifacts_.emplace(std::move(key), entry);
        }
        return make_artifact_handle(entry);
    }

    /// Removes every generated function artifact while retaining process-local source overlays.
    void clear_artifacts() const {
        const std::scoped_lock lock{mutex_};
        artifacts_.clear();
        recent_artifact_keys_.clear();
        cached_artifact_bytes_ = 0U;
    }

    /// Removes cached artifacts for one function across every canonical revision.
    /// @param function_id Stable function entity ID followed by the cache-key delimiter.
    void invalidate_function(std::string_view function_id) const {
        const std::scoped_lock lock{mutex_};
        const auto prefix = std::string{function_id} + ":";
        for (auto artifact = artifacts_.begin(); artifact != artifacts_.end();) {
            if (!artifact->first.starts_with(prefix)) {
                ++artifact;
                continue;
            }
            cached_artifact_bytes_ -= artifact->second->resident_bytes;
            recent_artifact_keys_.erase(artifact->second->recent_position);
            artifact = artifacts_.erase(artifact);
        }
    }

    /// Returns a pinned global-symbol view whose cache charge survives replacement while a caller reads it.
    /// @return Immutable handle to the current snapshot, or empty after it has been cleared.
    [[nodiscard]] GeneratedGlobalSymbolsHandle generated_global_symbols() const {
        const std::scoped_lock lock{mutex_};
        return generated_global_symbols_;
    }

    /// Finds one global declaration in the bounded function-artifact LRU without scanning the project function list.
    /// @param symbol_id Stable generated global identity to recover from a cached artifact.
    /// @return The newest cached declaration that mentions the identity, or no value after LRU eviction.
    [[nodiscard]] std::optional<GeneratedGlobalSymbol>
    find_cached_global_symbol(std::string_view symbol_id) const {
        std::vector<GeneratedArtifactHandle> artifacts;
        {
            const std::scoped_lock lock{mutex_};
            artifacts.reserve(recent_artifact_keys_.size());
            for (const auto& key : recent_artifact_keys_)
                if (const auto artifact = artifacts_.find(key); artifact != artifacts_.end())
                    artifacts.push_back(make_artifact_handle(artifact->second));
        }
        // The LRU is deliberately capped at 128 artifacts and 64 MiB; this lookup never scales with project size.
        for (const auto& artifact : artifacts) {
            const auto found = std::ranges::find(artifact->globals, symbol_id, &GeneratedGlobalSymbol::id);
            if (found != artifact->globals.end())
                return *found;
        }
        return std::nullopt;
    }

    /// Finds a bounded identity set in one pass over the function-artifact LRU.
    /// @param symbol_ids Stable generated-global identities selected by the caller.
    /// @return Cached descriptors keyed by their stable identities; misses remain absent.
    [[nodiscard]] std::map<std::string, GeneratedGlobalSymbol>
    find_cached_global_symbols(std::span<const std::string> symbol_ids) const {
        std::unordered_set<std::string_view> remaining;
        remaining.reserve(symbol_ids.size());
        for (const auto& symbol_id : symbol_ids)
            if (!symbol_id.empty())
                remaining.emplace(symbol_id);
        if (remaining.empty())
            return {};

        std::vector<GeneratedArtifactHandle> artifacts;
        {
            const std::scoped_lock lock{mutex_};
            artifacts.reserve(recent_artifact_keys_.size());
            for (const auto& key : recent_artifact_keys_)
                if (const auto artifact = artifacts_.find(key); artifact != artifacts_.end())
                    artifacts.push_back(make_artifact_handle(artifact->second));
        }

        std::map<std::string, GeneratedGlobalSymbol> found_symbols;
        for (const auto& artifact : artifacts) {
            for (const auto& symbol : artifact->globals) {
                if (!remaining.erase(symbol.id))
                    continue;
                found_symbols.try_emplace(symbol.id, symbol);
            }
            if (remaining.empty())
                break;
        }
        return found_symbols;
    }

    /// Copies the retained global snapshot and merges declarations from the bounded function-artifact LRU.
    /// @return A transient global inventory containing retained symbols and currently cached artifact discoveries.
    [[nodiscard]] std::map<std::string, GeneratedGlobalSymbol> collect_cached_global_symbols() const {
        GeneratedGlobalSymbolsHandle retained;
        std::vector<GeneratedArtifactHandle> artifacts;
        {
            const std::scoped_lock lock{mutex_};
            retained = generated_global_symbols_;
            artifacts.reserve(recent_artifact_keys_.size());
            for (const auto& key : recent_artifact_keys_)
                if (const auto artifact = artifacts_.find(key); artifact != artifacts_.end())
                    artifacts.push_back(make_artifact_handle(artifact->second));
        }

        std::map<std::string, GeneratedGlobalSymbol> symbols;
        if (retained)
            symbols = retained->symbols;
        for (const auto& artifact : artifacts)
            for (const auto& symbol : artifact->globals) {
                const auto [existing, inserted] = symbols.try_emplace(symbol.id, symbol);
                if (!inserted && !symbol.type_id.empty())
                    existing->second.type_id = symbol.type_id;
            }
        return symbols;
    }

    /// Replaces the cached global-symbol view after a source artifact scan.
    /// @param symbols Complete symbol map derived from the current generated function artifacts.
    /// @throws RpcError when the aggregate symbol view exceeds its configured budget.
    void set_generated_global_symbols(std::map<std::string, GeneratedGlobalSymbol> symbols) const {
        const std::scoped_lock lock{mutex_};
        auto retained = std::make_shared<CachedGlobalSymbols>();
        retained->value.symbols = std::move(symbols);
        retained->value.build_search_index();
        const auto resident_bytes = generated_source_repository_detail::estimate_global_symbols_bytes(
            retained->value.symbols);
        auto charged_bytes = generated_source_repository_detail::saturating_add(
            generated_source_repository_detail::saturating_add(
                resident_bytes, retained->value.search_index_resident_bytes()),
            sizeof(CachedGlobalSymbols));
        auto budget = cache_budget_->try_reserve(
            recode::runtime::storage::CacheCategory::generated_global_symbols, {charged_bytes, 0U, 0U},
            recode::runtime::storage::CacheAccessPattern::interactive);
        // Replace an unpinned snapshot only when it is the reason admission failed; active readers keep its lease.
        if (!budget && generated_global_symbols_ && generated_global_symbols_.use_count() == 1L) {
            generated_global_symbols_.reset();
            budget = cache_budget_->try_reserve(
                recode::runtime::storage::CacheCategory::generated_global_symbols, {charged_bytes, 0U, 0U},
                recode::runtime::storage::CacheAccessPattern::interactive);
        }
        // Preserve the canonical global map if its optional substring index is what exceeds the shared cache cap.
        // A later search reports its derived overlay as incomplete instead of failing source publication outright.
        if (!budget && retained->value.search_index_complete) {
            retained->value.search_index_complete = false;
            retained->value.discard_search_index();
            charged_bytes = generated_source_repository_detail::saturating_add(resident_bytes, sizeof(CachedGlobalSymbols));
            budget = cache_budget_->try_reserve(
                recode::runtime::storage::CacheCategory::generated_global_symbols, {charged_bytes, 0U, 0U},
                recode::runtime::storage::CacheAccessPattern::interactive);
        }
        if (!budget) {
            const auto reported_bytes = std::min<std::uint64_t>(
                charged_bytes, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()));
            telemetry::log(
                telemetry::Severity::warning, "source", "Generated global-symbol snapshot exceeded its cache budget",
                std::array{telemetry::Field{"recode.cache.category", std::string{"generated_global_symbols"}},
                           telemetry::Field{"recode.cache.requested_resident_bytes",
                                            static_cast<std::int64_t>(reported_bytes)}});
            throw RpcError{-32001,
                           "The global generated-symbol snapshot exceeds the shared cache budget; reduce the "
                           "selected project scope or retry after other cache entries are released."};
        }
        if (!retained->value.search_index_complete)
            telemetry::log(
                telemetry::Severity::warning, "source",
                "Generated global-symbol search index exceeded its bounded build or cache limit",
                std::array{telemetry::Field{"recode.cache.category", std::string{"generated_global_symbols"}},
                           telemetry::Field{"recode.search.generated_global_cache.symbol_count",
                                            static_cast<std::int64_t>(std::min<std::size_t>(
                                                retained->value.symbols.size(),
                                                static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())))}});
        retained->budget = std::move(*budget);
        generated_global_symbols_ = GeneratedGlobalSymbolsHandle{retained, &retained->value};
    }

    /// Clears the derived global-symbol view after the canonical query snapshot changes.
    void clear_generated_global_symbols() const {
        const std::scoped_lock lock{mutex_};
        generated_global_symbols_.reset();
    }

    /// Publishes one generated file through the existing temporary-file and rename fallback.
    /// @param path Destination path; its parent directories are created as needed.
    /// @param text Complete UTF-8 file contents to publish.
    /// @param error Receives filesystem errors from permission and rename operations.
    /// @throws RpcError when directory creation, writing, publication, or permission updates fail.
    static void write_generated(const std::filesystem::path& path, std::string_view text, std::error_code& error,
                                telemetry::Span* timing_span = nullptr) {
        // Source-tree reconciliation, source refresh, and queued function publication can overlap. Serialize writes
        // to the same destination while allowing independent generated files to publish concurrently.
        const auto elapsed_us = [](const auto started_at) {
            return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - started_at)
                .count();
        };
        const auto write_started_at = std::chrono::steady_clock::now();
        const auto lock_started_at = std::chrono::steady_clock::now();
        const std::scoped_lock publication_lock{generated_file_publication_mutex(path)};
        const auto lock_wait_us = elapsed_us(lock_started_at);
        if (timing_span) {
            timing_span->attribute("recode.source.file.write.lock_wait_us", lock_wait_us);
            timing_span->attribute("recode.source.file.write.content_bytes",
                                   static_cast<std::int64_t>(text.size()));
        }
        error.clear();
        const auto temporary = path.string() + ".tmp";
        const auto directory_started_at = std::chrono::steady_clock::now();
        std::filesystem::create_directories(path.parent_path(), error);
        if (timing_span)
            timing_span->attribute("recode.source.file.write.directory_create_us", elapsed_us(directory_started_at));
        if (error)
            throw RpcError{-32001, "Unable to create generated source directory: " + error.message()};
        const auto exists_started_at = std::chrono::steady_clock::now();
        if (std::filesystem::exists(path, error)) {
            if (timing_span)
                timing_span->attribute("recode.source.file.write.exists_check_us", elapsed_us(exists_started_at));
            if (error)
                throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
            // Repeated source-tree reads often produce identical headers; skip their temporary-file and permission
            // churn when the canonical bytes already match, while preserving the generated-readonly contract.
            const auto compare_started_at = std::chrono::steady_clock::now();
            if (generated_file_matches(path, text, error)) {
                if (timing_span) {
                    timing_span->attribute("recode.source.file.write.compare_us", elapsed_us(compare_started_at));
                    timing_span->attribute("recode.source.file.write.existing_file_unchanged", true);
                }
                if (error)
                    throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
                const auto existing_permissions = std::filesystem::status(path, error).permissions();
                if (error)
                    throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
                constexpr auto writable_permissions = std::filesystem::perms::owner_write |
                                                     std::filesystem::perms::group_write |
                                                     std::filesystem::perms::others_write;
                if ((existing_permissions & writable_permissions) != std::filesystem::perms::none) {
                    const auto permission_started_at = std::chrono::steady_clock::now();
                    make_generated_readonly(path, error);
                    if (timing_span)
                        timing_span->attribute("recode.source.file.write.permission_us",
                                               elapsed_us(permission_started_at));
                    if (error)
                        throw RpcError{-32001, "Unable to set generated source readonly: " + path.string()};
                }
                return;
            }
            if (timing_span) {
                timing_span->attribute("recode.source.file.write.compare_us", elapsed_us(compare_started_at));
                timing_span->attribute("recode.source.file.write.existing_file_unchanged", false);
            }
            if (error)
                throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
            const auto permission_started_at = std::chrono::steady_clock::now();
            make_generated_writable(path, error);
            if (timing_span)
                timing_span->attribute("recode.source.file.write.permission_us", elapsed_us(permission_started_at));
            if (error)
                throw RpcError{-32001, "Unable to make generated source writable: " + path.string()};
        } else if (error) {
            if (timing_span)
                timing_span->attribute("recode.source.file.write.exists_check_us", elapsed_us(exists_started_at));
            throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
        } else if (timing_span) {
            timing_span->attribute("recode.source.file.write.exists_check_us", elapsed_us(exists_started_at));
        }
        const auto temporary_write_started_at = std::chrono::steady_clock::now();
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output)
            throw RpcError{-32001, "Unable to write generated source: " + path.string()};
        output.write(text.data(), static_cast<std::streamsize>(text.size()));
        output.close();
        if (!output) {
            std::error_code cleanup_error;
            std::filesystem::remove(temporary, cleanup_error);
            throw RpcError{-32001, "Unable to write generated source: " + path.string()};
        }
        if (timing_span)
            timing_span->attribute("recode.source.file.write.temporary_write_us", elapsed_us(temporary_write_started_at));
        const auto rename_started_at = std::chrono::steady_clock::now();
        std::filesystem::rename(temporary, path, error);
        std::int64_t rename_retry_count{};
        if (error) {
            // Windows readers such as antivirus/indexing hooks may briefly deny delete sharing after a readonly
            // generated file is opened. Retry only this exceptional replacement path; the steady-state writer is
            // still one indexed render and one filesystem operation.
            constexpr std::array retry_delays{std::chrono::milliseconds{25}, std::chrono::milliseconds{75},
                                              std::chrono::milliseconds{175}};
            for (const auto delay : retry_delays) {
                ++rename_retry_count;
                std::error_code remove_error;
                static_cast<void>(std::filesystem::remove(path, remove_error));
                if (remove_error && remove_error != std::errc::no_such_file_or_directory) {
                    error = remove_error;
                    if (remove_error != std::errc::permission_denied &&
                        remove_error != std::errc::device_or_resource_busy &&
                        remove_error != std::errc::resource_unavailable_try_again)
                        break;
                    std::this_thread::sleep_for(delay);
                    continue;
                }
                std::filesystem::rename(temporary, path, error);
                if (!error)
                    break;
                std::this_thread::sleep_for(delay);
            }
        }
        if (timing_span) {
            timing_span->attribute("recode.source.file.write.rename_us", elapsed_us(rename_started_at));
            timing_span->attribute("recode.source.file.write.rename_retry_count", rename_retry_count);
        }
        if (error) {
            const auto publish_error = error.message();
            std::error_code cleanup_error;
            std::filesystem::remove(temporary, cleanup_error);
            throw RpcError{-32001, "Unable to publish generated source: " + path.string() + " (" + publish_error + ")"};
        }
        const auto readonly_started_at = std::chrono::steady_clock::now();
        make_generated_readonly(path, error);
        if (timing_span)
            timing_span->attribute("recode.source.file.write.permission_us", elapsed_us(readonly_started_at));
        if (error)
            throw RpcError{-32001, "Unable to set generated source readonly: " + path.string()};
        const auto total_write_us = elapsed_us(write_started_at);
        if (timing_span) {
            timing_span->attribute("recode.source.file.write.total_us", total_write_us);
            if (total_write_us >= 250'000) {
                telemetry::log(
                    telemetry::Severity::warning, "source", "Generated source file write exceeded the slow-path threshold",
                    std::array{telemetry::Field{"recode.source.file.write.total_us", total_write_us},
                               telemetry::Field{"recode.source.file.write.lock_wait_us", lock_wait_us},
                               telemetry::Field{"recode.source.file.write.content_bytes",
                                                static_cast<std::int64_t>(text.size())}});
            }
        }
    }

    /// Publishes a large generated file from a stream without retaining a second complete text copy in memory.
    /// The producer should write bounded chunks (the MASM renderer uses a 64 KiB sink) and may throw to abort;
    /// an aborted producer leaves the current destination untouched and removes its temporary file.
    /// @param path Destination path whose parent directories are created as needed.
    /// @param produce Writes the candidate file to the provided binary output stream.
    /// @param error Receives filesystem errors from directory, compare, and publication operations.
    /// @param timing_span Optional span receiving write and publication timings.
    /// @throws RpcError when the temporary file cannot be written, compared, published, or made read-only.
    static void write_generated_stream(const std::filesystem::path& path,
                                       const std::function<void(std::ostream&)>& produce,
                                       std::error_code& error, telemetry::Span* timing_span = nullptr) {
        if (!produce)
            throw RpcError{-32001, "Generated source stream producer is empty."};
        const auto started_at = std::chrono::steady_clock::now();
        const auto elapsed_us = [started_at] {
            return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - started_at)
                .count();
        };
        const std::scoped_lock publication_lock{generated_file_publication_mutex(path)};
        error.clear();
        std::filesystem::create_directories(path.parent_path(), error);
        if (error)
            throw RpcError{-32001, "Unable to create generated source directory: " + error.message()};

        const auto temporary = path.string() + ".tmp";
        bool owns_temporary{};
        const auto cleanup_temporary = [&] {
            if (!owns_temporary)
                return;
            std::error_code cleanup_error;
            std::filesystem::remove(temporary, cleanup_error);
            owns_temporary = false;
        };
        try {
            {
                std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
                if (!output)
                    throw RpcError{-32001, "Unable to write generated source: " + path.string()};
                owns_temporary = true;
                produce(output);
                output.flush();
                output.close();
                if (!output)
                    throw RpcError{-32001, "Unable to write generated source: " + path.string()};
            }

            const bool destination_exists = std::filesystem::exists(path, error);
            if (error)
                throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
            if (destination_exists && generated_files_match(path, temporary, error)) {
                if (error)
                    throw RpcError{-32001, "Unable to compare generated source: " + path.string()};
                cleanup_temporary();
                const auto permissions = std::filesystem::status(path, error).permissions();
                if (error)
                    throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
                constexpr auto writable = std::filesystem::perms::owner_write | std::filesystem::perms::group_write |
                                          std::filesystem::perms::others_write;
                if ((permissions & writable) != std::filesystem::perms::none) {
                    make_generated_readonly(path, error);
                    if (error)
                        throw RpcError{-32001, "Unable to set generated source readonly: " + path.string()};
                }
                if (timing_span) {
                    timing_span->attribute("recode.source.file.write.existing_file_unchanged", true);
                    timing_span->attribute("recode.source.file.write.total_us", elapsed_us());
                }
                return;
            }
            if (error)
                throw RpcError{-32001, "Unable to compare generated source: " + path.string()};

            if (destination_exists) {
                make_generated_writable(path, error);
                if (error)
                    throw RpcError{-32001, "Unable to make generated source writable: " + path.string()};
            }
            std::filesystem::rename(temporary, path, error);
            if (error) {
                constexpr std::array retry_delays{std::chrono::milliseconds{25}, std::chrono::milliseconds{75},
                                                  std::chrono::milliseconds{175}};
                for (const auto delay : retry_delays) {
                    std::error_code remove_error;
                    static_cast<void>(std::filesystem::remove(path, remove_error));
                    if (remove_error && remove_error != std::errc::no_such_file_or_directory) {
                        error = remove_error;
                        if (remove_error != std::errc::permission_denied &&
                            remove_error != std::errc::device_or_resource_busy &&
                            remove_error != std::errc::resource_unavailable_try_again)
                            break;
                        std::this_thread::sleep_for(delay);
                        continue;
                    }
                    std::filesystem::rename(temporary, path, error);
                    if (!error)
                        break;
                    std::this_thread::sleep_for(delay);
                }
            }
            if (error)
                throw RpcError{-32001, "Unable to publish generated source: " + path.string() + " (" +
                                           error.message() + ")"};
            make_generated_readonly(path, error);
            if (error)
                throw RpcError{-32001, "Unable to set generated source readonly: " + path.string()};
            if (timing_span) {
                timing_span->attribute("recode.source.file.write.existing_file_unchanged", false);
                timing_span->attribute("recode.source.file.write.total_us", elapsed_us());
            }
        } catch (...) {
            cleanup_temporary();
            throw;
        }
    }

    /// Adds the owner write permission before replacing or removing a generated file.
    /// @param path Existing generated file or directory to make writable.
    /// @param error Receives the operating system permission error, if any.
    static void make_generated_writable(const std::filesystem::path& path, std::error_code& error) {
        std::filesystem::permissions(path, std::filesystem::perms::owner_write, std::filesystem::perm_options::add,
                                     error);
    }

    /// Removes write permission after publishing a generated file.
    /// @param path Existing generated file to mark read-only.
    /// @param error Receives the operating system permission error, if any.
    static void make_generated_readonly(const std::filesystem::path& path, std::error_code& error) {
        const auto writable = std::filesystem::perms::owner_write | std::filesystem::perms::group_write |
                              std::filesystem::perms::others_write;
        std::filesystem::permissions(path, writable, std::filesystem::perm_options::remove, error);
    }

    /// Removes one generated file after restoring owner-write permission, if the path still exists.
    /// @param path Generated file to remove; a missing file is treated as an already-completed removal.
    /// @return True when a file was removed, or false when it was already absent.
    /// @throws RpcError when inspecting, changing permissions, or removing the path fails.
    [[nodiscard]] static bool remove_generated_file(const std::filesystem::path& path) {
        const std::scoped_lock publication_lock{generated_file_publication_mutex(path)};
        std::error_code error;
        if (!std::filesystem::exists(path, error)) {
            if (error)
                throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
            return false;
        }
        make_generated_writable(path, error);
        if (error)
            throw RpcError{-32001, "Unable to make generated source writable: " + path.string()};
        const auto removed = std::filesystem::remove(path, error);
        if (error)
            throw RpcError{-32001,
                           "Unable to remove generated source: " + path.string() + " (" + error.message() + ")"};
        return removed;
    }

    /// Deletes inactive generated files below one directory and returns their project-relative paths.
    /// @param generated_root Root used to produce stable project-relative paths.
    /// @param scan_root Directory whose generated files are reconciled.
    /// @param extensions File extensions eligible for cleanup, such as `.h`, `.cpp`, or both.
    /// @param active_paths Project-relative files retained by the current generated snapshot.
    /// @param recursive Whether nested directories are eligible for stale-file removal.
    /// @param excluded_directories Directory names whose contents belong to user-owned build output and must survive.
    /// @return Removed file paths in filesystem traversal order.
    /// @throws RpcError when directory traversal, permission restoration, or removal fails.
    [[nodiscard]] static std::vector<std::string>
    remove_stale_files(const std::filesystem::path& generated_root, const std::filesystem::path& scan_root,
                       std::span<const std::string_view> extensions, const std::set<std::string>& active_paths,
                       bool recursive, std::span<const std::string_view> excluded_directories = {}) {
        std::error_code error;
        if (!std::filesystem::exists(scan_root, error)) {
            if (error)
                throw RpcError{-32001, "Unable to inspect generated source directory: " + scan_root.string()};
            return {};
        }
        std::filesystem::recursive_directory_iterator iterator(scan_root, error);
        if (error)
            throw RpcError{-32001, "Unable to scan generated source directory: " + error.message()};
        const std::filesystem::recursive_directory_iterator end;
        std::vector<std::string> removed_paths;
        while (iterator != end) {
            const auto path = iterator->path();
            const auto is_directory = iterator->is_directory(error);
            if (error)
                throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
            if (is_directory &&
                std::ranges::find(excluded_directories, path.filename().string()) != excluded_directories.end()) {
                // Editable function sources and test projects live below `build`; reconciliation owns only the
                // generated siblings at the function root and must not delete or traverse developer work.
                iterator.disable_recursion_pending();
            }
            if (!recursive) {
                // Match directory_iterator semantics for global headers without walking unrelated child directories.
                if (is_directory)
                    iterator.disable_recursion_pending();
            }
            if (recursive || path.parent_path() == scan_root) {
                const auto is_regular_file = iterator->is_regular_file(error);
                if (error)
                    throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
                if (is_regular_file && std::ranges::find(extensions, path.extension().string()) != extensions.end()) {
                    const auto relative = std::filesystem::relative(path, generated_root, error).generic_string();
                    if (error)
                        throw RpcError{-32001, "Unable to resolve generated source path: " + path.string()};
                    bool active = active_paths.contains(relative);
                    if (!active && path.extension() == ".asm") {
                        auto companion_source = std::filesystem::path{relative};
                        companion_source.replace_extension(".cpp");
                        // The per-file layout publisher removes disabled companions. During tree reconciliation, a
                        // live C++ owner keeps its adjacent MASM path active without a second project-sized path set.
                        active = active_paths.contains(companion_source.generic_string());
                    }
                    if (!active && remove_generated_file(path))
                        removed_paths.push_back(relative);
                }
            }
            iterator.increment(error);
            if (error)
                throw RpcError{-32001, "Unable to scan generated source directory: " + error.message()};
        }
        return removed_paths;
    }

    /// Removes one project's generated source tree after making its files writable.
    /// @param project_root Absolute root directory recorded for the project.
    /// @return No value when cleanup succeeds, or a filesystem diagnostic when cleanup fails.
    [[nodiscard]] static std::optional<std::string> remove_generated_root(std::string_view project_root) noexcept {
        if (project_root.empty())
            return std::nullopt;
        std::error_code error;
        const auto root = std::filesystem::path(project_root) / "recode";
        if (!std::filesystem::exists(root, error)) {
            if (error)
                return "Unable to inspect generated source root: " + error.message();
            return std::nullopt;
        }
        constexpr std::array retry_delays{std::chrono::milliseconds{25}, std::chrono::milliseconds{75},
                                          std::chrono::milliseconds{175}};
        for (std::size_t attempt{};; ++attempt) {
            error.clear();
            for (const auto& entry : std::filesystem::recursive_directory_iterator(root, error)) {
                if (error)
                    break;
                if (!entry.is_regular_file(error))
                    continue;
                make_generated_writable(entry.path(), error);
                if (error)
                    break;
            }
            if (error)
                return "Unable to prepare generated source root for removal: " + error.message();

            std::filesystem::remove_all(root, error);
            if (!error)
                return std::nullopt;
            if (attempt == retry_delays.size())
                return "Unable to remove generated source root after bounded retries: " + error.message();

            // Antivirus and editor file-system hooks can briefly hold a just-published source file on Windows.
            // Retry the bounded cleanup instead of reporting a false project-close failure for a transient lock.
            std::this_thread::sleep_for(retry_delays[attempt]);
            if (!std::filesystem::exists(root, error) && !error)
                return std::nullopt;
            if (error)
                return "Unable to inspect generated source root during retry: " + error.message();
        }
    }

private:
    /// Selects a bounded per-path publication lock so unrelated generated files can be replaced concurrently.
    /// Hash collisions only serialize unrelated destinations; lock memory does not grow with project size.
    [[nodiscard]] static std::mutex& generated_file_publication_mutex(const std::filesystem::path& path) {
        static std::array<std::mutex, 128> stripes;
        return stripes[std::hash<std::filesystem::path>{}(path) % stripes.size()];
    }

    /// Finds and pins an artifact while the caller owns `mutex_`.
    /// @param key Stable cache key produced by the source generation caller.
    /// @return Shared immutable handle, or empty when the key is not cached.
    [[nodiscard]] GeneratedArtifactHandle find_artifact_locked(std::string_view key) const {
        const auto artifact = artifacts_.find(std::string{key});
        if (artifact == artifacts_.end())
            return {};
        touch_artifact(artifact);
        return make_artifact_handle(artifact->second);
    }

    /// Compares candidate source bytes with an existing generated file using fixed memory regardless of file size.
    /// @param path Existing generated file whose bytes are checked.
    /// @param text Candidate UTF-8 contents that would replace the file.
    /// @param error Receives file-size, open, or read errors; a byte mismatch leaves it clear.
    /// @return True only when the complete file and candidate contents are identical.
    [[nodiscard]] static bool generated_file_matches(const std::filesystem::path& path, std::string_view text,
                                                     std::error_code& error) {
        error.clear();
        const auto existing_size = std::filesystem::file_size(path, error);
        if (error || existing_size != text.size())
            return false;

        std::ifstream input(path, std::ios::binary);
        if (!input) {
            error = std::make_error_code(std::errc::io_error);
            return false;
        }

        // A bounded buffer prevents an unchanged large generated function from becoming a duplicate RAM allocation.
        std::array<char, 16U * 1024U> buffer{};
        std::size_t offset{};
        while (offset < text.size()) {
            const auto chunk_size = std::min(buffer.size(), text.size() - offset);
            input.read(buffer.data(), static_cast<std::streamsize>(chunk_size));
            if (input.gcount() != static_cast<std::streamsize>(chunk_size)) {
                if (input.bad())
                    error = std::make_error_code(std::errc::io_error);
                return false;
            }
            const auto buffer_end = buffer.begin() + static_cast<std::ptrdiff_t>(chunk_size);
            const auto text_begin = text.begin() + static_cast<std::ptrdiff_t>(offset);
            if (!std::equal(buffer.begin(), buffer_end, text_begin))
                return false;
            offset += chunk_size;
        }
        if (input.peek() != std::char_traits<char>::eof())
            return false;
        if (input.bad()) {
            error = std::make_error_code(std::errc::io_error);
            return false;
        }
        return true;
    }

    /// Compares two generated files with fixed memory so a streamed candidate can skip unnecessary replacement.
    [[nodiscard]] static bool generated_files_match(const std::filesystem::path& left,
                                                    const std::filesystem::path& right,
                                                    std::error_code& error) {
        error.clear();
        const auto left_size = std::filesystem::file_size(left, error);
        if (error)
            return false;
        const auto right_size = std::filesystem::file_size(right, error);
        if (error || left_size != right_size)
            return false;
        std::ifstream left_input(left, std::ios::binary);
        std::ifstream right_input(right, std::ios::binary);
        if (!left_input || !right_input) {
            error = std::make_error_code(std::errc::io_error);
            return false;
        }
        std::array<char, 64U * 1024U> left_buffer{};
        std::array<char, 64U * 1024U> right_buffer{};
        std::uintmax_t remaining = left_size;
        while (remaining != 0U) {
            const auto chunk_size = static_cast<std::streamsize>(std::min<std::uintmax_t>(remaining, left_buffer.size()));
            left_input.read(left_buffer.data(), chunk_size);
            right_input.read(right_buffer.data(), chunk_size);
            if (left_input.gcount() != chunk_size || right_input.gcount() != chunk_size) {
                error = std::make_error_code(std::errc::io_error);
                return false;
            }
            if (!std::equal(left_buffer.begin(), left_buffer.begin() + chunk_size, right_buffer.begin()))
                return false;
            remaining -= static_cast<std::uintmax_t>(chunk_size);
        }
        return true;
    }

    /// Couples one immutable artifact to its shared budget charge and optional LRU position.
    /// The shared control block is aliased by returned handles so evicted artifacts remain accounted while in use.
    struct CachedArtifact final {
        /// Generated source, graph DTOs, and navigation data owned by the cache entry.
        GeneratedFunctionArtifact value;
        /// Process-wide charge retained until the cache entry and every returned handle are released.
        recode::runtime::storage::CacheBudgetLease budget;
        /// Conservative resident-byte estimate used by the repository's local LRU limit.
        std::uint64_t resident_bytes{};
        /// Recency node owned by `recent_artifact_keys_` when `in_lru` is true.
        std::list<std::string>::iterator recent_position{};
        /// Whether the map currently retains this value as a reusable LRU entry.
        bool in_lru{};
    };

    /// Couples one immutable global-symbol snapshot to its shared cache charge.
    /// Aliasing handles keep both the map and reservation alive after repository replacement or invalidation.
    struct CachedGlobalSymbols final {
        /// Complete derived symbol map plus its bounded substring index for one canonical source snapshot.
        GeneratedGlobalSymbolsSnapshot value;
        /// Process-wide reservation held until the repository and every active query handle release the map.
        recode::runtime::storage::CacheBudgetLease budget;
    };

    /// Map type for immutable artifact entries and their aliasing pin handles.
    using ArtifactMap = std::map<std::string, std::shared_ptr<CachedArtifact>>;

    /// Creates an aliasing shared pointer that keeps both artifact storage and its budget lease alive.
    /// @param entry Shared cache value owning the immutable artifact and accounting reservation.
    /// @return Const artifact pointer whose owner control block is the complete `CachedArtifact`.
    [[nodiscard]] static GeneratedArtifactHandle make_artifact_handle(const std::shared_ptr<CachedArtifact>& entry) {
        return GeneratedArtifactHandle{entry, &entry->value};
    }

    /// Promotes a retained artifact while the repository mutex protects its LRU node.
    /// @param artifact Existing map entry with a valid LRU iterator; the caller must own `mutex_`.
    void touch_artifact(const ArtifactMap::const_iterator& artifact) const {
        if (!artifact->second->in_lru)
            return;
        recent_artifact_keys_.splice(recent_artifact_keys_.begin(), recent_artifact_keys_,
                                     artifact->second->recent_position);
        artifact->second->recent_position = recent_artifact_keys_.begin();
    }

    /// Removes one least-recently-used artifact only when no caller currently pins its handle.
    /// The caller must own `mutex_` so the map, LRU list, and resident-byte total change atomically.
    /// @return True when one reusable entry was evicted and its budget lease can be released.
    [[nodiscard]] bool evict_one_unpinned_artifact() const {
        for (auto recent = recent_artifact_keys_.rbegin(); recent != recent_artifact_keys_.rend(); ++recent) {
            const auto artifact = artifacts_.find(*recent);
            if (artifact == artifacts_.end())
                continue;
            if (artifact->second.use_count() != 1L)
                continue;
            const auto recency_node = std::next(recent).base();
            recent_artifact_keys_.erase(recency_node);
            cached_artifact_bytes_ -= artifact->second->resident_bytes;
            artifacts_.erase(artifact);
            return true;
        }
        return false;
    }

    /// Process-wide coordinator shared with revision-pinned listing caches.
    std::shared_ptr<recode::runtime::storage::CacheBudgetManager> cache_budget_;
    /// Protects cache maps, LRU links, byte accounting, and the shared-symbol snapshot.
    mutable std::mutex mutex_;
    /// Generated function artifacts retained by their stable function-and-revision keys.
    mutable ArtifactMap artifacts_;
    /// Newest-first artifact keys used for bounded LRU admission and eviction.
    mutable std::list<std::string> recent_artifact_keys_;
    /// Estimated resident bytes held by entries present in `artifacts_`, excluding externally pinned evictions.
    mutable std::uint64_t cached_artifact_bytes_{};
    /// Current derived global-symbol snapshot with shared ownership and budget tracking.
    mutable GeneratedGlobalSymbolsHandle generated_global_symbols_;
};

} // namespace recode::runtime::rpc::service::source
