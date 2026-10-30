// Module purpose: This module publishes and reconciles generated source-tree files, removing stale paths while
// retaining backend ownership of semantic edits.
export module recode.runtime.rpc.service.source.tree;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Caps the generated-function file inventory returned synchronously by workspace initialization.
inline constexpr std::size_t synchronous_workspace_function_inventory_limit{4'096U};

/// Checks whether workspace initialization should omit its project-wide generated-function file inventory.
/// @param function_count Total canonical function rows in the active project.
/// @return True when constructing a JSON row for every function would exceed the synchronous cap.
[[nodiscard]] constexpr bool should_defer_workspace_function_inventory(std::size_t function_count) noexcept {
    return function_count > synchronous_workspace_function_inventory_limit;
}

/// Identifies function snapshots with saved machine-code coverage that can produce generated source artifacts.
/// @param function Imported or analyzed function snapshot whose durable body ranges determine decompilability.
/// @return True when the function has a nonempty persisted body; declarations and external API records remain in
/// workspace/search models but are omitted from decompilation progress and generated-source inventories.
[[nodiscard]] inline bool is_function_source_candidate(const core::FunctionSnapshot& function) noexcept {
    return !function.external && !function.body.empty();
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
    /// True when the current type model and every readonly header's filesystem fingerprint match the last publish.
    bool type_files_are_current{};
    /// Type-file inputs whose span remains valid for this publication call.
    std::span<const SourceTreeTypeFile> type_files;
    /// Canonical functions whose span remains valid for this publication call.
    std::span<const core::FunctionSnapshot> functions;
    /// True while missing function sources are produced outside the RPC request path.
    bool function_materialization_pending{};
    /// True when a persisted manifest proves these source files match this revision.
    bool function_files_are_current{};
    /// True only when the function span represents the complete project inventory.
    /// Partial pages may be published, but must never delete files or replace a whole-project manifest.
    bool function_inventory_complete{true};
    /// Number of valid process-local function artifacts present before this publication can materialize missing ones.
    std::size_t cached_function_artifact_count{};
    /// Number of function source/header pairs already known to be materialized before publication.
    std::size_t materialized_function_file_count{};
    /// Number of functions missing a materialized source/header pair at request entry.
    std::size_t generation_candidate_count{};
    /// Progress snapshot returned with the generated file inventory.
    SourceTreeGenerationStatus function_generation;
    /// Renders one type file from its bound canonical descriptor sequence.
    std::function<std::string(const std::vector<core::DataTypeDescriptor>&, std::string_view)> render_type_file;
    /// Reports whether a native/presentation artifact exists for diagnostics when files are unexpectedly missing.
    std::function<bool(const core::FunctionSnapshot&)> function_artifact_available;
    /// Reports whether the function source and header pair was already published to disk.
    std::function<bool(const core::FunctionSnapshot&)> function_files_materialized;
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
        span.attribute("recode.source_tree.type_headers_reused", context.type_files_are_current);
        span.attribute("recode.source_tree.function_count", static_cast<std::int64_t>(context.functions.size()));
        const auto source_generatable_count = std::ranges::count_if(
            context.functions, &GeneratedSourceRepository::is_source_generatable);
        span.attribute("recode.source_tree.source_generatable_function_count",
                       static_cast<std::int64_t>(source_generatable_count));
        span.attribute("recode.source_tree.generation_state", context.function_generation.state);
        span.attribute("recode.source_tree.generation_pending", context.function_materialization_pending);
        span.attribute("recode.source_tree.manifest_current", context.function_files_are_current);
        span.attribute("recode.source_tree.function_inventory_complete", context.function_inventory_complete);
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
        if (!context.render_type_file || !context.function_artifact_available ||
            !context.function_files_materialized || !context.prepare_global_source)
            throw std::logic_error("Generated source-tree callbacks are not configured");

        const auto root = context.project_root / "recode";
        std::error_code error;
        std::filesystem::create_directories(root, error);
        if (error)
            throw RpcError{-32001, "Unable to create generated source root: " + error.message()};
        // Stable empty roots let the editor open every project area before a background artifact has been written.
        std::filesystem::create_directories(root / "types", error);
        if (error)
            throw RpcError{-32001, "Unable to create generated data type directory: " + error.message()};
        std::filesystem::create_directories(root / "functions", error);
        if (error)
            throw RpcError{-32001, "Unable to create generated function directory: " + error.message()};

        JsonValue::Array files;
        JsonValue::Array removed_files;
        std::set<std::string> active_type_paths;
        std::size_t type_count{};
        bool type_output_paths_unique{true};
        std::int64_t type_render_elapsed_us{};
        std::int64_t type_write_elapsed_us{};
        std::int64_t type_content_bytes{};
        std::int64_t type_write_file_count{};
        const auto type_stage_started_at = std::chrono::steady_clock::now();
        failure_stage = "type_files";
        for (const auto& file : context.type_files) {
            type_count += file.types.size();
            if (!file.types.empty() && !active_type_paths.insert(file.binding.relative_path).second)
                type_output_paths_unique = false;
        }
        std::size_t type_render_worker_count{};
        std::int64_t type_render_wall_elapsed_us{};
        for (const auto& file : context.type_files) {
            if (file.types.empty()) {
                if (GeneratedSourceRepository::remove_generated_file(root / file.binding.relative_path))
                    removed_files.emplace_back(file.binding.relative_path);
                continue;
            }
            JsonValue::Array type_ids;
            for (const auto& type : file.types)
                type_ids.emplace_back(type.id);
            const auto source_path = root / file.binding.relative_path;
            files.push_back(object({{"relativePath", file.binding.relative_path},
                                    {"absolutePath", source_path.generic_string()},
                                    {"kind", "type-header"},
                                    {"materialized", true},
                                    {"entityId", file.binding.id},
                                    {"entityName", std::filesystem::path(file.binding.relative_path).stem().string()},
                                    {"fileId", file.binding.id},
                                    {"typeIds", std::move(type_ids)},
                                    {"language", "cpp"}}));
        }

        if (!context.type_files_are_current) {
            // Each bound header is independent. Render and publish a small, bounded number concurrently; each worker
            // releases its one header buffer immediately after writing so the working set does not grow with the
            // total type catalog.
            constexpr std::size_t type_render_worker_limit{4U};
            constexpr std::size_t parallel_type_render_minimum_files{8U};
            std::size_t nonempty_file_count{};
            for (const auto& file : context.type_files)
                nonempty_file_count += file.types.empty() ? 0U : 1U;
            const auto hardware_worker_count = static_cast<std::size_t>(std::thread::hardware_concurrency());
            type_render_worker_count = nonempty_file_count == 0U
                                           ? 0U
                                           : !type_output_paths_unique ||
                                                     nonempty_file_count < parallel_type_render_minimum_files
                                                 ? 1U
                                                 : std::min(type_render_worker_limit,
                                                            std::max<std::size_t>(1U, hardware_worker_count));
            struct TypeRenderWorkerMetrics final {
                std::int64_t render_elapsed_us{};
                std::int64_t write_elapsed_us{};
                std::int64_t content_bytes{};
                std::int64_t completed_file_count{};
                std::exception_ptr error;
            };
            std::vector<TypeRenderWorkerMetrics> worker_metrics(type_render_worker_count);
            std::atomic_size_t next_file{};
            const auto render_and_publish = [&](std::size_t worker_index) {
                auto& metrics = worker_metrics[worker_index];
                while (true) {
                    const auto index = next_file.fetch_add(1U, std::memory_order_relaxed);
                    if (index >= context.type_files.size())
                        return;
                    const auto& file = context.type_files[index];
                    if (file.types.empty())
                        continue;
                    try {
                        const auto render_started_at = std::chrono::steady_clock::now();
                        auto source_text = context.render_type_file(file.types, file.binding.relative_path);
                        metrics.render_elapsed_us += std::chrono::duration_cast<std::chrono::microseconds>(
                                                         std::chrono::steady_clock::now() - render_started_at)
                                                         .count();
                        metrics.content_bytes += static_cast<std::int64_t>(source_text.size());
                        const auto write_started_at = std::chrono::steady_clock::now();
                        std::error_code write_error;
                        GeneratedSourceRepository::write_generated(root / file.binding.relative_path, source_text,
                                                                   write_error);
                        if (write_error)
                            throw std::system_error(write_error, "Unable to publish generated Ghidra type header");
                        metrics.write_elapsed_us += std::chrono::duration_cast<std::chrono::microseconds>(
                                                        std::chrono::steady_clock::now() - write_started_at)
                                                        .count();
                        ++metrics.completed_file_count;
                    } catch (...) {
                        if (!metrics.error)
                            metrics.error = std::current_exception();
                        return;
                    }
                }
            };
            const auto render_wall_started_at = std::chrono::steady_clock::now();
            if (type_render_worker_count <= 1U) {
                if (type_render_worker_count == 1U)
                    render_and_publish(0U);
            } else {
                std::vector<std::jthread> workers;
                workers.reserve(type_render_worker_count);
                try {
                    for (std::size_t worker_index{}; worker_index < type_render_worker_count; ++worker_index)
                        workers.emplace_back(render_and_publish, worker_index);
                } catch (const std::system_error&) {
                    // Threads already started can consume the full atomic worklist; fall back inline only if none
                    // could be created so a constrained host still completes the same deterministic work.
                    if (workers.empty()) {
                        type_render_worker_count = 1U;
                        worker_metrics.resize(1U);
                        render_and_publish(0U);
                    } else {
                        type_render_worker_count = workers.size();
                    }
                }
                for (auto& worker : workers)
                    if (worker.joinable())
                        worker.join();
            }
            type_render_wall_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                              std::chrono::steady_clock::now() - render_wall_started_at)
                                              .count();
            for (const auto& metrics : worker_metrics) {
                if (metrics.error)
                    std::rethrow_exception(metrics.error);
                type_render_elapsed_us += metrics.render_elapsed_us;
                type_write_elapsed_us += metrics.write_elapsed_us;
                type_content_bytes += metrics.content_bytes;
                type_write_file_count += metrics.completed_file_count;
            }
        }

        constexpr std::array<std::string_view, 1> type_extensions{".h"};
        append_removed(removed_files, GeneratedSourceRepository::remove_stale_files(
                                          root, root / "types", type_extensions, active_type_paths, true));
        span.attribute("recode.source_tree.type_count", static_cast<std::int64_t>(type_count));
        span.attribute("recode.source_tree.type_render_worker_count", static_cast<std::int64_t>(type_render_worker_count));
        span.attribute("recode.source_tree.type_render_wall_elapsed_us", type_render_wall_elapsed_us);
        const auto type_stage_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                               std::chrono::steady_clock::now() - type_stage_started_at)
                                               .count();
        span.attribute("recode.source_tree.type_stage_duration_ms",
                       static_cast<double>(type_stage_elapsed_us) / 1000.0);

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
        const auto global_stage_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                 std::chrono::steady_clock::now() - global_stage_started_at)
                                                 .count();

        std::set<std::string> active_function_paths;
        std::size_t function_files_reused{};
        std::size_t function_artifacts_materialized{};
        std::size_t function_artifacts_pending{};
        for (const auto& function : context.functions) {
            if (!GeneratedSourceRepository::is_source_generatable(function))
                continue;
            active_function_paths.insert(
                GeneratedSourceRepository::function_source_relative_path(function, ".cpp").generic_string());
            active_function_paths.insert(
                GeneratedSourceRepository::function_source_relative_path(function, ".h").generic_string());
        }
        constexpr std::array<std::string_view, 2> function_extensions{".cpp", ".h"};
        constexpr std::array<std::string_view, 1> user_owned_function_directories{"build"};
        const auto function_stage_started_at = std::chrono::steady_clock::now();
        failure_stage = "function_files";
        if (context.function_inventory_complete && !context.function_materialization_pending &&
            context.function_generation.errors.empty())
            append_removed(removed_files, GeneratedSourceRepository::remove_stale_files(
                                              root, root / "functions", function_extensions, active_function_paths,
                                              true, user_owned_function_directories));

        for (const auto& function : context.functions) {
            // PE unwind metadata may expose a provisional function entry before code analysis supplies any owned body.
            // Keep that entity queryable while omitting an impossible-to-decompile source artifact from the tree.
            if (!GeneratedSourceRepository::is_source_generatable(function))
                continue;
            const auto relative_source = GeneratedSourceRepository::function_source_relative_path(function, ".cpp");
            const auto relative_header = GeneratedSourceRepository::function_source_relative_path(function, ".h");
            const auto source_path = root / relative_source;
            const auto header_path = root / relative_header;
            std::error_code source_status_error;
            std::error_code header_status_error;
            const bool source_file_exists = std::filesystem::is_regular_file(source_path, source_status_error);
            const bool header_file_exists = std::filesystem::is_regular_file(header_path, header_status_error);
            // A manifest or cache marker cannot make a missing/partial filesystem pair appear complete.
            const bool files_materialized = (context.function_files_are_current ||
                                             context.function_files_materialized(function)) &&
                                            source_file_exists && header_file_exists && !source_status_error &&
                                            !header_status_error;
            function_files_reused += files_materialized;
            if (files_materialized) {
                ++function_artifacts_materialized;
            } else if (!context.function_materialization_pending && context.function_generation.errors.empty()) {
                // Function file writes belong to the durable source-output queue task, never this inventory pass.
                throw RpcError{-32001, "A completed generated-source snapshot is missing a published function file: " +
                                           function.key.entity.value() + " (cached=" +
                                           (context.function_artifact_available(function) ? "true" : "false") +
                                           ", materialized=false)"};
            } else {
                ++function_artifacts_pending;
            }
            files.push_back(object({{"relativePath", relative_source.generic_string()},
                                    {"absolutePath", source_path.generic_string()},
                                    {"kind", "function-source"},
                                    {"materialized", files_materialized},
                                    {"entityId", function.key.entity.value()},
                                    {"entityName", function.name},
                                    {"language", "cpp"}}));
            files.push_back(object({{"relativePath", relative_header.generic_string()},
                                    {"absolutePath", header_path.generic_string()},
                                    {"kind", "function-header"},
                                    {"materialized", files_materialized},
                                    {"entityId", function.key.entity.value()},
                                    {"entityName", function.name},
                                    {"language", "cpp"}}));
        }
        const auto function_stage_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                   std::chrono::steady_clock::now() - function_stage_started_at)
                                                   .count();
        span.attribute("recode.source_tree.global_stage_duration_ms",
                       static_cast<double>(global_stage_elapsed_us) / 1000.0);
        span.attribute("recode.source_tree.function_stage_duration_ms",
                       static_cast<double>(function_stage_elapsed_us) / 1000.0);

        const auto manifest_stage_started_at = std::chrono::steady_clock::now();
        if (context.function_inventory_complete && !context.function_materialization_pending &&
            context.function_generation.errors.empty()) {
            failure_stage = "manifest";
            GeneratedSourceRepository::write_function_manifest(root, context.source_version, context.functions);
        }
        const auto manifest_stage_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                   std::chrono::steady_clock::now() - manifest_stage_started_at)
                                                   .count();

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
        span.attribute("recode.source_tree.removed_file_count", static_cast<std::int64_t>(removed_files.size()));
        span.attribute("recode.source_tree.file_count", static_cast<std::int64_t>(files.size()));
        span.attribute("recode.source_tree.function_generation_error_count",
                       static_cast<std::int64_t>(context.function_generation.errors.size()));
        const auto total_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                          std::chrono::steady_clock::now() - started_at)
                                          .count();
        span.attribute("recode.source_tree.manifest_stage_duration_ms",
                       static_cast<double>(manifest_stage_elapsed_us) / 1000.0);
        span.attribute("recode.source_tree.total_duration_ms", static_cast<double>(total_elapsed_us) / 1000.0);
        span.result(!context.function_generation.errors.empty() ? "partial"
                      : context.function_materialization_pending      ? "pending"
                                                                      : "complete");
        // Keep phase totals queryable when thousands of nested model reads crowd detailed spans out of a trace.
        telemetry::log(telemetry::Severity::debug, "source",
                       "Generated source tree publication stages completed",
                       std::array{telemetry::Field{"recode.source.tree.type_stage_elapsed_us", type_stage_elapsed_us},
                                  telemetry::Field{"recode.source.tree.type_render_elapsed_us", type_render_elapsed_us},
                                  telemetry::Field{"recode.source.tree.type_write_elapsed_us", type_write_elapsed_us},
                                  telemetry::Field{"recode.source.tree.type_content_bytes", type_content_bytes},
                                  telemetry::Field{"recode.source.tree.type_write_file_count", type_write_file_count},
                                  telemetry::Field{"recode.source.tree.type_render_worker_count",
                                                   static_cast<std::int64_t>(type_render_worker_count)},
                                  telemetry::Field{"recode.source.tree.type_render_wall_elapsed_us",
                                                   type_render_wall_elapsed_us},
                                  telemetry::Field{"recode.source.tree.global_stage_elapsed_us", global_stage_elapsed_us},
                                  telemetry::Field{"recode.source.tree.function_stage_elapsed_us",
                                                   function_stage_elapsed_us},
                                  telemetry::Field{"recode.source.tree.manifest_stage_elapsed_us",
                                                   manifest_stage_elapsed_us},
                                  telemetry::Field{"recode.source.tree.total_elapsed_us", total_elapsed_us},
                                  telemetry::Field{"recode.source.tree.type_count", static_cast<std::int64_t>(type_count)},
                                  telemetry::Field{"recode.source.tree.type_file_count",
                                                   static_cast<std::int64_t>(context.type_files.size())},
                                  telemetry::Field{"recode.source.tree.function_count",
                                                   static_cast<std::int64_t>(context.functions.size())},
                                  telemetry::Field{"recode.source.tree.output_file_count",
                                                   static_cast<std::int64_t>(files.size())},
                                  telemetry::Field{"recode.source.tree.removed_file_count",
                                                   static_cast<std::int64_t>(removed_files.size())}});
        return object({{"rootRelativePath", "recode"},
                       {"rootPath", root.generic_string()},
                       {"sourceVersion", static_cast<std::int64_t>(context.source_version)},
                       {"generationPending", context.function_generation.state == "running" ||
                                                 context.function_generation.state == "queued"},
                       {"functionInventoryComplete", context.function_inventory_complete},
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
