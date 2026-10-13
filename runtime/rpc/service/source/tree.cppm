// Module purpose: This module publishes and reconciles generated source-tree files, removing stale paths while
// retaining backend ownership of semantic edits.
export module recode.runtime.rpc.service.source.tree;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Maximum project function count for automatic full-source generation after analysis.
inline constexpr std::size_t automatic_function_generation_limit{500U};

/// Decides whether a source-tree request may generate every function in the project.
/// @param function_count Number of analyzed functions represented by the requested source tree.
/// @param generate_all True when the user explicitly requested full project generation.
/// @return True for automatic generation at or below the limit, or for any explicit full-generation request.
[[nodiscard]] constexpr bool should_generate_all_functions(std::size_t function_count,
                                                           bool generate_all) noexcept {
    return generate_all || function_count <= automatic_function_generation_limit;
}

/// Supplies one data-type-file binding and the canonical type records that should appear in that file.
struct SourceTreeTypeFile final {
    /// Canonical identity, project-relative path, and order for this generated header.
    core::DataTypeFileBinding binding;
    /// Resolved descriptors that will be rendered; an empty list causes its old header to be removed.
    std::vector<core::DataTypeDescriptor> types;
};

/// Reports one function whose source artifact could not be materialized in the current background pass.
struct SourceTreeGenerationError final {
    /// Stable function identity to which the per-function diagnostic applies.
    std::string function_id;
    /// Native decompilation or generated-source failure message.
    std::string message;
};

/// Summarizes asynchronous function artifact progress without returning source contents.
struct SourceTreeGenerationStatus final {
    /// State token: idle, running, complete, or partial.
    std::string state{"idle"};
    /// Number of function attempts settled in this generation pass; failed materializations are listed in errors.
    std::size_t completed_functions{};
    /// Total functions scheduled for this source revision.
    std::size_t total_functions{};
    /// Per-function failures retained for editor diagnostics.
    std::vector<SourceTreeGenerationError> errors;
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
    /// True while missing function sources are produced outside the RPC request path.
    bool function_materialization_pending{};
    /// True when a persisted manifest proves these source files match this revision.
    bool function_files_are_current{};
    /// Number of valid process-local function artifacts present before this publication can materialize missing ones.
    std::size_t cached_function_artifact_count{};
    /// Number of function source/header pairs already known to be materialized before publication.
    std::size_t materialized_function_file_count{};
    /// Number of functions missing both a cached artifact and a materialized file at request entry.
    std::size_t generation_candidate_count{};
    /// Allows one final per-function cache repair after a successful background pass, never a bulk fallback.
    bool allow_single_missing_artifact_repair{};
    /// Progress snapshot returned with the generated file inventory.
    SourceTreeGenerationStatus function_generation;
    /// Renders one type file from its bound canonical descriptor sequence.
    std::function<std::string(const std::vector<core::DataTypeDescriptor>&, std::string_view)> render_type_file;
    /// Prepares any uncached function artifacts after type and stale-global reconciliation.
    std::function<void()> prepare_function_artifacts;
    /// Returns the cached/generated function artifact for one canonical function.
    std::function<const GeneratedFunctionArtifact&(const core::FunctionSnapshot&)> function_artifact;
    /// Reports whether one generated artifact already exists in the process-local cache.
    std::function<bool(const core::FunctionSnapshot&)> function_artifact_available;
    /// Reports whether the function source and header pair was already published to disk.
    std::function<bool(const core::FunctionSnapshot&)> function_files_materialized;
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
        telemetry::Span span{"source.tree.publish", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "rpc"};
        const auto started_at = std::chrono::steady_clock::now();
        span.attribute("recode.source_tree.source_version", static_cast<std::int64_t>(context.source_version));
        span.attribute("recode.source_tree.type_file_count", static_cast<std::int64_t>(context.type_files.size()));
        span.attribute("recode.source_tree.function_count", static_cast<std::int64_t>(context.functions.size()));
        span.attribute("recode.source_tree.generation_state", context.function_generation.state);
        span.attribute("recode.source_tree.generation_pending", context.function_materialization_pending);
        span.attribute("recode.source_tree.manifest_current", context.function_files_are_current);
        span.attribute("recode.source_tree.cached_artifact_count_before_generation",
                       static_cast<std::int64_t>(context.cached_function_artifact_count));
        span.attribute("recode.source_tree.materialized_function_file_count_before_generation",
                       static_cast<std::int64_t>(context.materialized_function_file_count));
        span.attribute("recode.source_tree.generation_candidate_count",
                       static_cast<std::int64_t>(context.generation_candidate_count));
        std::string failure_stage{"callback_validation"};
        struct PublishOutcomeGuard final {
            /// Span collecting source-tree publication stages and aggregate outcomes.
            telemetry::Span& span;
            /// Stage active when an exception escapes publication.
            std::string& failure_stage;
            /// Exception nesting depth at publication entry.
            int initial_exception_depth{std::uncaught_exceptions()};

            /// Marks failures that leave the publisher before it can emit its normal summary.
            ~PublishOutcomeGuard() {
                if (std::uncaught_exceptions() > initial_exception_depth) {
                    span.attribute("recode.source_tree.failure_stage", failure_stage);
                    span.fail("Generated source-tree publication threw before completion");
                }
            }
        } outcome_guard{span, failure_stage};
        if (!context.render_type_file || !context.prepare_function_artifacts || !context.function_artifact ||
            !context.function_artifact_available || !context.function_files_materialized ||
            !context.render_function_header || !context.prepare_global_source)
            throw std::logic_error("Generated source-tree callbacks are not configured");

        const auto root = context.project_root / "recode";
        std::error_code error;
        std::filesystem::create_directories(root, error);
        if (error)
            throw RpcError{-32001, "Unable to create generated source root: " + error.message()};
        std::filesystem::create_directories(root / "functions", error);
        if (error)
            throw RpcError{-32001, "Unable to create generated function directory: " + error.message()};

        JsonValue::Array files;
        JsonValue::Array removed_files;
        std::set<std::string> active_type_paths;
        std::size_t type_count{};
        const auto type_stage_started_at = std::chrono::steady_clock::now();
        failure_stage = "type_files";
        for (const auto& file : context.type_files) {
            const auto& binding = file.binding;
            type_count += file.types.size();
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
                                    {"materialized", true},
                                    {"entityId", binding.id},
                                    {"entityName", std::filesystem::path(binding.relative_path).stem().string()},
                                    {"fileId", binding.id},
                                    {"typeIds", std::move(type_ids)},
                                    {"language", "cpp"}}));
        }

        constexpr std::array<std::string_view, 1> type_extensions{".h"};
        append_removed(removed_files, GeneratedSourceRepository::remove_stale_files(
                                          root, root / "types", type_extensions, active_type_paths, true));
        span.attribute("recode.source_tree.type_count", static_cast<std::int64_t>(type_count));
        span.attribute("recode.source_tree.type_stage_duration_ms",
                       static_cast<double>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                               std::chrono::steady_clock::now() - type_stage_started_at)
                                               .count()));

        const auto globals_root = root / "globals";
        const auto global_stage_started_at = std::chrono::steady_clock::now();
        failure_stage = "global_header";
        std::filesystem::create_directories(globals_root, error);
        if (error)
            throw RpcError{-32001, "Unable to create generated global source directory: " + error.message()};
        constexpr std::array<std::string_view, 1> global_extensions{".h"};
        const std::set<std::string> active_global_paths{
            GeneratedSourceRepository::global_header_relative_path().generic_string()};
        append_removed(removed_files, GeneratedSourceRepository::remove_stale_files(
                                          root, globals_root, global_extensions, active_global_paths, false));

        // Background startup snapshots must not turn an RPC response into a project-wide decompilation barrier.
        if (!context.function_materialization_pending && !context.function_files_are_current)
            context.prepare_function_artifacts();
        const auto global_relative_path = GeneratedSourceRepository::global_header_relative_path();
        const auto global_source_path = root / global_relative_path;
        const bool current_global_file =
            context.function_files_are_current && std::filesystem::is_regular_file(global_source_path);
        span.attribute("recode.source_tree.global_header_reused", current_global_file);
        if (!current_global_file)
            GeneratedSourceRepository::write_generated(global_source_path, context.prepare_global_source(), error);
        files.push_back(object({{"relativePath", global_relative_path.generic_string()},
                                {"absolutePath", global_source_path.generic_string()},
                                {"kind", "global-header"},
                                {"materialized", true},
                                {"entityId", "global-file.default"},
                                {"entityName", "default"},
                                {"language", "cpp"}}));

        std::set<std::string> active_function_paths;
        std::size_t function_files_reused{};
        std::size_t function_artifacts_materialized{};
        std::size_t function_artifacts_pending{};
        std::size_t repaired_artifact_count{};
        for (const auto& function : context.functions) {
            active_function_paths.insert(
                GeneratedSourceRepository::function_source_relative_path(function, ".cpp").generic_string());
            active_function_paths.insert(
                GeneratedSourceRepository::function_source_relative_path(function, ".h").generic_string());
        }
        constexpr std::array<std::string_view, 2> function_extensions{".cpp", ".h"};
        constexpr std::array<std::string_view, 1> user_owned_function_directories{"build"};
        const auto function_stage_started_at = std::chrono::steady_clock::now();
        failure_stage = "function_files";
        if (!context.function_materialization_pending && context.function_generation.errors.empty())
            append_removed(removed_files, GeneratedSourceRepository::remove_stale_files(
                                              root, root / "functions", function_extensions, active_function_paths,
                                              true, user_owned_function_directories));

        for (const auto& function : context.functions) {
            const auto relative_source = GeneratedSourceRepository::function_source_relative_path(function, ".cpp");
            const auto relative_header = GeneratedSourceRepository::function_source_relative_path(function, ".h");
            const auto source_path = root / relative_source;
            const auto header_path = root / relative_header;
            const bool files_materialized =
                context.function_files_are_current || context.function_files_materialized(function);
            const bool artifact_cached = context.function_artifact_available(function);
            bool artifact_available = files_materialized || artifact_cached;
            function_files_reused += files_materialized;
            bool repaired_current_artifact{};
            if (!artifact_available && context.allow_single_missing_artifact_repair && repaired_artifact_count == 0U) {
                // Recover one cache entry lost to a concurrent model refresh without converting a tree read into a
                // batch.
                const auto& artifact = context.function_artifact(function);
                GeneratedSourceRepository::write_generated(source_path, artifact.source, error);
                GeneratedSourceRepository::write_generated(header_path,
                                                           context.render_function_header(function, artifact), error);
                artifact_available = true;
                repaired_current_artifact = true;
                ++repaired_artifact_count;
                ++function_artifacts_materialized;
            }
            if (artifact_available && !files_materialized && !repaired_current_artifact) {
                ++function_artifacts_materialized;
                const auto& artifact = context.function_artifact(function);
                GeneratedSourceRepository::write_generated(source_path, artifact.source, error);
                GeneratedSourceRepository::write_generated(header_path,
                                                           context.render_function_header(function, artifact), error);
            } else if (!artifact_available && !context.function_materialization_pending &&
                       context.function_generation.errors.empty() && !context.function_files_are_current) {
                throw RpcError{-32001, "A completed generated-source snapshot is missing a function artifact: " +
                                           function.key.entity.value() + " (cached=" +
                                           (context.function_artifact_available(function) ? "true" : "false") +
                                           ", materialized=" + (files_materialized ? "true" : "false") + ")"};
            } else if (!artifact_available) {
                ++function_artifacts_pending;
            }
            files.push_back(object({{"relativePath", relative_source.generic_string()},
                                    {"absolutePath", source_path.generic_string()},
                                    {"kind", "function-source"},
                                    {"materialized", artifact_available},
                                    {"entityId", function.key.entity.value()},
                                    {"entityName", function.name},
                                    {"language", "cpp"}}));
            files.push_back(object({{"relativePath", relative_header.generic_string()},
                                    {"absolutePath", header_path.generic_string()},
                                    {"kind", "function-header"},
                                    {"materialized", artifact_available},
                                    {"entityId", function.key.entity.value()},
                                    {"entityName", function.name},
                                    {"language", "cpp"}}));
        }

        span.attribute("recode.source_tree.global_stage_duration_ms",
                       static_cast<double>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                               std::chrono::steady_clock::now() - global_stage_started_at)
                                               .count()));
        span.attribute("recode.source_tree.function_stage_duration_ms",
                       static_cast<double>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                               std::chrono::steady_clock::now() - function_stage_started_at)
                                               .count()));

        if (!context.function_materialization_pending && context.function_generation.errors.empty()) {
            failure_stage = "manifest";
            GeneratedSourceRepository::write_function_manifest(root, context.source_version, context.functions);
        }

        JsonValue::Array generation_errors;
        for (const auto& generation_error : context.function_generation.errors)
            generation_errors.push_back(
                object({{"functionId", generation_error.function_id}, {"message", generation_error.message}}));
        JsonValue::Object generation{
            {"state", context.function_generation.state},
            {"completedFunctions", static_cast<std::int64_t>(context.function_generation.completed_functions)},
            {"totalFunctions", static_cast<std::int64_t>(context.function_generation.total_functions)},
            {"errors", std::move(generation_errors)}};
        span.attribute("recode.source_tree.function_files_reused_count",
                       static_cast<std::int64_t>(function_files_reused));
        span.attribute("recode.source_tree.function_artifacts_materialized_count",
                       static_cast<std::int64_t>(function_artifacts_materialized));
        span.attribute("recode.source_tree.function_artifacts_pending_count",
                       static_cast<std::int64_t>(function_artifacts_pending));
        span.attribute("recode.source_tree.function_artifacts_repaired_count",
                       static_cast<std::int64_t>(repaired_artifact_count));
        span.attribute("recode.source_tree.removed_file_count", static_cast<std::int64_t>(removed_files.size()));
        span.attribute("recode.source_tree.file_count", static_cast<std::int64_t>(files.size()));
        span.attribute("recode.source_tree.function_generation_error_count",
                       static_cast<std::int64_t>(context.function_generation.errors.size()));
        span.attribute("recode.source_tree.total_duration_ms",
                       static_cast<double>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                               std::chrono::steady_clock::now() - started_at)
                                               .count()));
        span.result(!context.function_generation.errors.empty() ? "partial"
                      : context.function_materialization_pending      ? "pending"
                                                                      : "complete");
        return object({{"rootRelativePath", "recode"},
                       {"rootPath", root.generic_string()},
                       {"sourceVersion", static_cast<std::int64_t>(context.source_version)},
                       {"generationPending", context.function_generation.state == "running" ||
                                                 context.function_generation.state == "queued"},
                       {"generation", JsonValue{std::move(generation)}},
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
