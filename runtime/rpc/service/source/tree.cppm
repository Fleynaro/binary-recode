// Module purpose: This module publishes and reconciles generated source-tree files, removing stale paths while
// retaining backend ownership of semantic edits.
export module recode.runtime.rpc.service.source.tree;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_source_repository;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;

/// Supplies one data-type-file binding and the canonical type records that should appear in that file.
struct SourceTreeTypeFile final {
    /// Canonical identity, project-relative path, and order for this generated header.
    core::DataTypeFileBinding binding;
    /// Resolved descriptors that will be rendered; an empty list causes its old header to be removed.
    std::vector<core::DataTypeDescriptor> types;
};

/// Provides generated values and callbacks for one serialized source-tree publication.
/// The request borrows query snapshots and renderer callbacks only until `publish` returns.
struct SourceTreeContext final {
    /// Project directory that owns the generated `recode/` tree.
    std::filesystem::path project_root;
    /// Canonical/project revision reported to editor clients.
    std::uint64_t source_version{};
    /// Type-file inputs whose span remains valid for this publication call.
    std::span<const SourceTreeTypeFile> type_files;
    /// Canonical functions whose span remains valid for this publication call.
    std::span<const core::FunctionSnapshot> functions;
    /// Renders one type file from its bound canonical descriptor sequence.
    std::function<std::string(const std::vector<core::DataTypeDescriptor>&, std::string_view)> render_type_file;
    /// Prepares any uncached function artifacts after type and stale-global reconciliation.
    std::function<void()> prepare_function_artifacts;
    /// Returns the cached/generated function artifact for one canonical function.
    std::function<const GeneratedFunctionArtifact&(const core::FunctionSnapshot&)> function_artifact;
    /// Renders the corresponding function header from its canonical signature and source artifact.
    std::function<std::string(const core::FunctionSnapshot&, const GeneratedFunctionArtifact&)> render_function_header;
    /// Refreshes the backend's derived global-symbol cache and returns generated header text.
    std::function<std::string()> prepare_global_source;
};

/// Publishes the generated source tree, removes stale files, and serializes its stable editor-facing inventory.
class GeneratedSourceTreeService final {
public:
    /// Reconciles files using the historical type, global, and function stage order.
    /// @param context Canonical source snapshot plus backend render/decompile callbacks.
    /// @return The generated root, source version, removed relative paths, and active files.
    /// @throws RpcError when a required callback or filesystem operation fails.
    [[nodiscard]] static JsonValue publish(const SourceTreeContext& context) {
        if (!context.render_type_file || !context.prepare_function_artifacts || !context.function_artifact ||
            !context.render_function_header || !context.prepare_global_source)
            throw std::logic_error("Generated source-tree callbacks are not configured");

        const auto root = context.project_root / "recode";
        std::error_code error;
        std::filesystem::create_directories(root, error);
        if (error)
            throw RpcError{-32001, "Unable to create generated source root: " + error.message()};

        JsonValue::Array files;
        JsonValue::Array removed_files;
        std::set<std::string> active_type_paths;
        for (const auto& file : context.type_files) {
            const auto& binding = file.binding;
            if (file.types.empty()) {
                if (GeneratedSourceRepository::remove_generated_file(root / binding.relative_path))
                    removed_files.emplace_back(binding.relative_path);
                continue;
            }
            active_type_paths.insert(binding.relative_path);
            const auto source_path = root / binding.relative_path;
            GeneratedSourceRepository::write_generated(
                source_path, context.render_type_file(file.types, binding.relative_path), error);
            JsonValue::Array type_ids;
            for (const auto& type : file.types)
                type_ids.emplace_back(type.id);
            files.push_back(object({{"relativePath", binding.relative_path},
                                    {"absolutePath", source_path.generic_string()},
                                    {"kind", "type-header"},
                                    {"entityId", binding.id},
                                    {"entityName", std::filesystem::path(binding.relative_path).stem().string()},
                                    {"fileId", binding.id},
                                    {"typeIds", std::move(type_ids)},
                                    {"language", "cpp"}}));
        }

        constexpr std::array<std::string_view, 1> type_extensions{".h"};
        append_removed(removed_files, GeneratedSourceRepository::remove_stale_files(
                                          root, root / "types", type_extensions, active_type_paths, true));

        const auto globals_root = root / "globals";
        std::filesystem::create_directories(globals_root, error);
        if (error)
            throw RpcError{-32001, "Unable to create generated global source directory: " + error.message()};
        constexpr std::array<std::string_view, 1> global_extensions{".h"};
        const std::set<std::string> active_global_paths{
            GeneratedSourceRepository::global_header_relative_path().generic_string()};
        append_removed(removed_files, GeneratedSourceRepository::remove_stale_files(
                                          root, globals_root, global_extensions, active_global_paths, false));

        context.prepare_function_artifacts();
        const auto global_source = context.prepare_global_source();
        const auto global_relative_path = GeneratedSourceRepository::global_header_relative_path();
        const auto global_source_path = root / global_relative_path;
        GeneratedSourceRepository::write_generated(global_source_path, global_source, error);
        files.push_back(object({{"relativePath", global_relative_path.generic_string()},
                                {"absolutePath", global_source_path.generic_string()},
                                {"kind", "global-header"},
                                {"entityId", "global-file.default"},
                                {"entityName", "default"},
                                {"language", "cpp"}}));

        std::set<std::string> active_function_paths;
        for (const auto& function : context.functions) {
            active_function_paths.insert(
                GeneratedSourceRepository::function_source_relative_path(function, ".cpp").generic_string());
            active_function_paths.insert(
                GeneratedSourceRepository::function_source_relative_path(function, ".h").generic_string());
        }
        constexpr std::array<std::string_view, 2> function_extensions{".cpp", ".h"};
        constexpr std::array<std::string_view, 1> user_owned_function_directories{"build"};
        append_removed(removed_files, GeneratedSourceRepository::remove_stale_files(
                                          root, root / "functions", function_extensions, active_function_paths, true,
                                          user_owned_function_directories));

        for (const auto& function : context.functions) {
            const auto& artifact = context.function_artifact(function);
            const auto relative_source = GeneratedSourceRepository::function_source_relative_path(function, ".cpp");
            const auto relative_header = GeneratedSourceRepository::function_source_relative_path(function, ".h");
            const auto source_path = root / relative_source;
            const auto header_path = root / relative_header;
            GeneratedSourceRepository::write_generated(source_path, artifact.source, error);
            GeneratedSourceRepository::write_generated(header_path, context.render_function_header(function, artifact),
                                                       error);
            files.push_back(object({{"relativePath", relative_source.generic_string()},
                                    {"absolutePath", source_path.generic_string()},
                                    {"kind", "function-source"},
                                    {"entityId", function.key.entity.value()},
                                    {"entityName", function.name},
                                    {"language", "cpp"}}));
            files.push_back(object({{"relativePath", relative_header.generic_string()},
                                    {"absolutePath", header_path.generic_string()},
                                    {"kind", "function-header"},
                                    {"entityId", function.key.entity.value()},
                                    {"entityName", function.name},
                                    {"language", "cpp"}}));
        }

        return object({{"rootRelativePath", "recode"},
                       {"rootPath", root.generic_string()},
                       {"sourceVersion", static_cast<std::int64_t>(context.source_version)},
                       {"removedFiles", std::move(removed_files)},
                       {"files", std::move(files)}});
    }

private:
    /// Appends filesystem-removal results to the source-tree response in reconciliation order.
    /// @param output JSON array receiving the encoded values.
    /// @param paths Project-relative generated-source paths to remove.
    static void append_removed(JsonValue::Array& output, const std::vector<std::string>& paths) {
        for (const auto& path : paths)
            output.emplace_back(path);
    }
};

} // namespace recode::runtime::rpc::service::source
