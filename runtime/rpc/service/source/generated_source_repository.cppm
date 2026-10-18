// Module purpose: This module owns the process-local cache and lookup of generated artifacts so handlers can reuse
// stable output while canonical state stays elsewhere.
export module recode.runtime.rpc.service.source.generated_source_repository;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_global_symbol;
import recode.runtime.rpc.protocol.error;
import std;

export namespace recode::runtime::rpc::service::source {

/// Owns process-local generated function artifacts and derived global-symbol snapshots.
/// The RPC service serializes access; cached references remain valid until the matching entry is erased.
class GeneratedSourceRepository final {
public:
    /// Returns the stable Ghidra-style source basename derived only from a function entry address.
    /// @param function Canonical function snapshot whose display name must not affect generated paths.
    /// @return Uppercase hexadecimal basename without an address prefix, such as `FUN_140001000`.
    [[nodiscard]] static std::string function_source_name(const recode::core::FunctionSnapshot& function) {
        std::ostringstream address;
        address << std::hex << std::uppercase << function.key.entry.offset;
        return "FUN_" + address.str();
    }

    /// Returns one project-relative generated source path for a function and extension.
    /// @param function Canonical function snapshot whose entry address determines the path.
    /// @param extension Generated suffix, normally `.cpp` or `.h`.
    /// @return Relative path under `functions/<stable-name>/`.
    [[nodiscard]] static std::filesystem::path
    function_source_relative_path(const recode::core::FunctionSnapshot& function, std::string_view extension) {
        const auto name = function_source_name(function);
        return std::filesystem::path("functions") / name / (name + std::string(extension));
    }

    /// Matches a source or header document path to a function after normalizing Windows separators.
    /// @param path Absolute or root-relative frontend document path.
    /// @param function Canonical function snapshot whose generated path is expected.
    /// @param extension Expected generated suffix, normally `.cpp` or `.h`.
    /// @return True when the normalized path ends in the function's generated relative path.
    [[nodiscard]] static bool is_function_document_path(std::string path,
                                                        const recode::core::FunctionSnapshot& function,
                                                        std::string_view extension) {
        std::ranges::replace(path, '\\', '/');
        const auto expected = function_source_relative_path(function, extension).generic_string();
        return path == expected || path.ends_with("/" + expected);
    }

    /// Returns the stable project-relative path of the generated global header.
    /// @return Relative path shared by source-tree publication and source-map requests.
    [[nodiscard]] static std::filesystem::path global_header_relative_path() {
        return std::filesystem::path{"globals/default.h"};
    }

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
                                                            std::span<const recode::core::FunctionSnapshot> functions) {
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
            if (!std::filesystem::is_regular_file(generated_root / global_header_relative_path()))
                return false;
            std::size_t manifest_index{};
            for (const auto& function : functions) {
                if (!is_source_generatable(function))
                    continue;
                const auto source_path = function_source_relative_path(function, ".cpp");
                const auto header_path = function_source_relative_path(function, ".h");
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
                                        std::span<const recode::core::FunctionSnapshot> functions) {
        recode::runtime::rpc::JsonValue::Array entries;
        entries.reserve(static_cast<std::size_t>(
            std::ranges::count_if(functions, &GeneratedSourceRepository::is_source_generatable)));
        for (const auto& function : functions) {
            if (!is_source_generatable(function))
                continue;
            entries.push_back(recode::runtime::rpc::object(
                {{"functionId", function.key.entity.value()},
                 {"sourcePath", function_source_relative_path(function, ".cpp").generic_string()},
                 {"headerPath", function_source_relative_path(function, ".h").generic_string()}}));
        }
        const auto manifest =
            recode::runtime::rpc::object({{"schemaVersion", std::int64_t{1}},
                                          {"sourceVersion", static_cast<std::int64_t>(source_version)},
                                          {"functions", std::move(entries)}});
        std::error_code error;
        write_generated(generated_root / function_manifest_relative_path(), manifest.stringify(), error);
    }

    /// Matches the generated global header by relative, `recode`-prefixed, or project-absolute path.
    /// @param path Absolute or root-relative frontend document path.
    /// @param project_root Absolute root directory recorded for the open project.
    /// @return True when the normalized path names the generated global header.
    [[nodiscard]] static bool is_global_header_path(std::string_view path, std::string_view project_root) {
        std::string normalized{path};
        std::ranges::replace(normalized, '\\', '/');
        const auto relative = global_header_relative_path().generic_string();
        if (normalized == relative || normalized == "recode/" + relative)
            return true;
        auto absolute = (std::filesystem::path(project_root) / "recode" / relative).generic_string();
        std::ranges::replace(absolute, '\\', '/');
        return normalized == absolute;
    }

    /// Finds one cached artifact by its stable function-and-revision key.
    /// @param key Stable cache key produced by the source generation caller.
    /// @return A borrowed artifact pointer, or null when the key is not cached.
    [[nodiscard]] const GeneratedFunctionArtifact* find_artifact(std::string_view key) const {
        const auto artifact = artifacts_.find(std::string{key});
        return artifact == artifacts_.end() ? nullptr : &artifact->second;
    }

    /// Reports whether the repository has an artifact for a stable function-and-revision key.
    /// @param key Stable cache key produced by the source generation caller.
    /// @return True when the artifact is already cached.
    [[nodiscard]] bool contains_artifact(std::string_view key) const {
        return artifacts_.contains(std::string{key});
    }

    /// Returns a cached artifact or generates and stores it exactly once for the current serialized caller.
    /// @param key Stable cache key produced by the source generation caller.
    /// @param factory Produces the artifact only when no matching entry exists; exceptions leave the cache unchanged.
    /// @return A borrowed artifact reference valid until that cache entry is erased.
    [[nodiscard]] const GeneratedFunctionArtifact&
    get_or_create_artifact(std::string key, std::function<GeneratedFunctionArtifact()> factory) const {
        if (const auto cached = artifacts_.find(key); cached != artifacts_.end())
            return cached->second;
        auto [artifact, inserted] = artifacts_.try_emplace(std::move(key), factory());
        static_cast<void>(inserted);
        return artifact->second;
    }

    /// Removes every generated function artifact while retaining process-local source overlays.
    void clear_artifacts() const noexcept {
        artifacts_.clear();
    }

    /// Removes cached artifacts for one function across every canonical revision.
    /// @param function_id Stable function entity ID followed by the cache-key delimiter.
    void invalidate_function(std::string_view function_id) const {
        const auto prefix = std::string{function_id} + ":";
        std::erase_if(artifacts_, [&](const auto& artifact) { return artifact.first.starts_with(prefix); });
    }

    /// Returns the most recently derived global-symbol view without copying it.
    /// @return A borrowed map whose lifetime is tied to this repository.
    [[nodiscard]] const std::map<std::string, GeneratedGlobalSymbol>& generated_global_symbols() const noexcept {
        return generated_global_symbols_;
    }

    /// Replaces the cached global-symbol view after a source artifact scan.
    /// @param symbols Complete symbol map derived from the current generated function artifacts.
    void set_generated_global_symbols(std::map<std::string, GeneratedGlobalSymbol> symbols) const {
        generated_global_symbols_ = std::move(symbols);
    }

    /// Clears the derived global-symbol view after the canonical query snapshot changes.
    void clear_generated_global_symbols() const noexcept {
        generated_global_symbols_.clear();
    }

    /// Publishes one generated file through the existing temporary-file and rename fallback.
    /// @param path Destination path; its parent directories are created as needed.
    /// @param text Complete UTF-8 file contents to publish.
    /// @param error Receives filesystem errors from permission and rename operations.
    /// @throws RpcError when directory creation, writing, publication, or permission updates fail.
    static void write_generated(const std::filesystem::path& path, std::string_view text, std::error_code& error) {
        error.clear();
        const auto temporary = path.string() + ".tmp";
        std::filesystem::create_directories(path.parent_path(), error);
        if (error)
            throw RpcError{-32001, "Unable to create generated source directory: " + error.message()};
        if (std::filesystem::exists(path, error)) {
            if (error)
                throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
            make_generated_writable(path, error);
            if (error)
                throw RpcError{-32001, "Unable to make generated source writable: " + path.string()};
        } else if (error) {
            throw RpcError{-32001, "Unable to inspect generated source: " + path.string()};
        }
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
        std::filesystem::rename(temporary, path, error);
        if (error) {
            error.clear();
            std::filesystem::remove(path, error);
            error.clear();
            std::filesystem::rename(temporary, path, error);
        }
        if (error) {
            const auto publish_error = error.message();
            std::error_code cleanup_error;
            std::filesystem::remove(temporary, cleanup_error);
            throw RpcError{-32001, "Unable to publish generated source: " + path.string() + " (" + publish_error + ")"};
        }
        make_generated_readonly(path, error);
        if (error)
            throw RpcError{-32001, "Unable to set generated source readonly: " + path.string()};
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
    /// @param path Generated file to remove; a missing path is treated as an already-completed removal.
    /// @return True when a file was removed, or false when it was already absent.
    /// @throws RpcError when inspecting, changing permissions, or removing the path fails.
    [[nodiscard]] static bool remove_generated_file(const std::filesystem::path& path) {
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
                    if (!active_paths.contains(relative) && remove_generated_file(path))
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
    /// @return No value when cleanup succeeds, or a filesystem diagnostic when it fails.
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
        for (const auto& entry : std::filesystem::recursive_directory_iterator(root, error)) {
            if (error)
                break;
            if (!entry.is_regular_file(error))
                continue;
            make_generated_writable(entry.path(), error);
            if (error)
                break;
        }
        if (!error)
            std::filesystem::remove_all(root, error);
        if (error)
            return "Unable to remove generated source root: " + error.message();
        return std::nullopt;
    }

private:
    /// Generated function artifacts cached by their stable cache keys.
    mutable std::map<std::string, GeneratedFunctionArtifact> artifacts_;
    /// Generated global symbols indexed by their stable identities.
    mutable std::map<std::string, GeneratedGlobalSymbol> generated_global_symbols_;
};

} // namespace recode::runtime::rpc::service::source
