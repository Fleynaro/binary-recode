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
    /// Resolved descriptors that will be rendered; an empty list can still be a live mixed header.
    std::vector<core::DataTypeDescriptor> types;
    /// Generic per-file membership and ordering, when this path is shared with other generated entities.
    std::optional<core::GeneratedSourceFile> generated_layout;
};

/// One project-relative global header shard prepared for a synchronous source-tree publication.
struct SourceTreeGlobalFile final {
    /// Stable generic generated-source file identity used by layout and ownership controls.
    std::string file_id;
    /// Managed `.h` path rendered for one bounded global-member set.
    std::string relative_path;
    /// Complete source text for that header or the default umbrella header.
    std::string source;
    /// Canonical materializer output for files that need publication during this tree pass.
    std::optional<core::SourceMaterializedFile> materialized;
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
    /// True when the small global-shard manifest and every shard's filesystem identity match this source revision.
    bool global_files_are_current{};
    /// Type-file inputs whose span remains valid for this publication call.
    std::span<const SourceTreeTypeFile> type_files;
    /// Canonical functions whose span remains valid for this publication call.
    std::span<const core::FunctionSnapshot> functions;
    /// Whole-project function count used to keep default folder-depth decisions consistent across bounded pages.
    std::size_t function_layout_count{};
    /// Resolves one function's current definition/header paths by indexed role ownership.
    std::function<std::pair<std::string, std::string>(const core::FunctionSnapshot&)> function_source_paths;
    /// True while missing function sources are produced outside the RPC request path.
    bool function_materialization_pending{};
    /// True when a persisted manifest proves these source files match this revision.
    bool function_files_are_current{};
    /// True only when the function span represents the complete project inventory.
    /// Partial pages may be published, but must never delete files or replace a whole-project manifest.
    bool function_inventory_complete{true};
    /// Returns all indexed generated-file paths below `functions/`, or no value when the bounded cap is exceeded.
    std::function<std::optional<std::vector<std::string>>()> managed_function_file_paths;
    /// Number of valid process-local function artifacts present before this publication can materialize missing ones.
    std::size_t cached_function_artifact_count{};
    /// Number of function source/header pairs already known to be materialized before publication.
    std::size_t materialized_function_file_count{};
    /// Number of functions missing a materialized source/header pair at request entry.
    std::size_t generation_candidate_count{};
    /// Progress snapshot returned with the generated file inventory.
    SourceTreeGenerationStatus function_generation;
    /// Renders one type file or a mixed header from its indexed file layout.
    std::function<core::SourceMaterializedFile(const SourceTreeTypeFile&)> render_type_file;
    /// Writes one materialized file and commits its dependency snapshot around the exact output bytes.
    std::function<void(const core::SourceMaterializedFile&)> publish_source_file;
    /// Reports whether a native/presentation artifact exists for diagnostics when files are unexpectedly missing.
    std::function<bool(const core::FunctionSnapshot&)> function_artifact_available;
    /// Reports whether the function source and header pair was already published to disk.
    std::function<bool(const core::FunctionSnapshot&)> function_files_materialized;
    /// Refreshes the derived global-symbol cache and returns bounded global header shards.
    std::function<std::vector<SourceTreeGlobalFile>()> prepare_global_sources;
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
        if (!context.render_type_file || !context.publish_source_file || !context.function_artifact_available ||
            !context.function_files_materialized || !context.prepare_global_sources)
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
            const bool has_non_type_members = file.generated_layout &&
                std::ranges::any_of(file.generated_layout->members, [](const auto& member) {
                    return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
                });
            if ((!file.types.empty() || has_non_type_members) &&
                !active_type_paths.insert(file.binding.relative_path).second)
                type_output_paths_unique = false;
        }
        std::size_t type_render_worker_count{};
        std::int64_t type_render_wall_elapsed_us{};
        for (const auto& file : context.type_files) {
            const bool has_non_type_members = file.generated_layout &&
                std::ranges::any_of(file.generated_layout->members, [](const auto& member) {
                    return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
                });
            if (file.types.empty() && !has_non_type_members) {
                if (GeneratedSourceRepository::remove_generated_file(root / file.binding.relative_path))
                    removed_files.emplace_back(file.binding.relative_path);
                continue;
            }
            JsonValue::Array type_ids;
            for (const auto& type : file.types)
                type_ids.emplace_back(type.id);
            const auto source_path = root / file.binding.relative_path;
            const auto& layout = file.generated_layout;
            const auto kind = layout && std::ranges::any_of(layout->members, [](const auto& member) {
                                  return member.entity_kind == core::GeneratedSourceEntityKind::function;
                              })
                                  ? "function-header"
                                  : layout && std::ranges::any_of(layout->members, [](const auto& member) {
                                        return member.entity_kind == core::GeneratedSourceEntityKind::global;
                                    })
                                        ? "global-header"
                                        : "type-header";
            files.push_back(object({{"relativePath", file.binding.relative_path},
                                    {"absolutePath", source_path.generic_string()},
                                    {"kind", kind},
                                    {"materialized", true},
                                    {"entityId", layout && !layout->members.empty()
                                                     ? layout->members.front().entity_id
                                                     : file.binding.id},
                                    {"entityName", std::filesystem::path(file.binding.relative_path).stem().string()},
                                    {"fileId", layout ? layout->id : file.binding.id},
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
            for (const auto& file : context.type_files) {
                const bool has_non_type_members = file.generated_layout &&
                    std::ranges::any_of(file.generated_layout->members, [](const auto& member) {
                        return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
                    });
                nonempty_file_count += file.types.empty() && !has_non_type_members ? 0U : 1U;
            }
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
                    const bool has_non_type_members = file.generated_layout &&
                        std::ranges::any_of(file.generated_layout->members, [](const auto& member) {
                            return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
                        });
                    if (file.types.empty() && !has_non_type_members)
                        continue;
                    try {
                        const auto render_started_at = std::chrono::steady_clock::now();
                        auto materialized = context.render_type_file(file);
                        const auto& source_text = materialized.content;
                        metrics.render_elapsed_us += std::chrono::duration_cast<std::chrono::microseconds>(
                                                         std::chrono::steady_clock::now() - render_started_at)
                                                         .count();
                        metrics.content_bytes += static_cast<std::int64_t>(source_text.size());
                        const auto write_started_at = std::chrono::steady_clock::now();
                        context.publish_source_file(materialized);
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

        // Entity moves clean their old file synchronously. A broad tree refresh must not delete custom mixed headers
        // merely because their path is not currently named by a legacy type binding.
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
        auto global_files = context.prepare_global_sources();
        std::set<std::string> active_global_paths;
        std::set<std::string> unique_global_paths;
        for (const auto& file : global_files) {
            const std::filesystem::path relative{file.relative_path};
            if (file.file_id.empty() || !file.relative_path.starts_with("globals/") ||
                !file.relative_path.ends_with(".h") ||
                relative.is_absolute() || relative.lexically_normal().generic_string() != file.relative_path ||
                !unique_global_paths.emplace(file.relative_path).second)
                throw RpcError{-32001, "Global source preparation returned an invalid or duplicate shard path"};
            active_global_paths.emplace(file.relative_path);
        }
        if (!active_global_paths.contains(GeneratedSourceRepository::global_header_relative_path().generic_string()))
            throw RpcError{-32001, "Global source preparation omitted the default global-header path"};
        // Reconcile only reserved default-shard names. Custom headers in `globals/` are owned by generic file layout
        // records and may share declarations with types/functions; directory-wide cleanup could delete those files.
        std::filesystem::directory_iterator global_iterator{globals_root, error};
        if (error)
            throw RpcError{-32001, "Unable to scan generated global shard directory: " + error.message()};
        for (const std::filesystem::directory_iterator end; global_iterator != end;
             global_iterator.increment(error)) {
            if (error)
                throw RpcError{-32001, "Unable to scan generated global shard directory: " + error.message()};
            const auto path = global_iterator->path();
            const bool regular_file = global_iterator->is_regular_file(error);
            if (error)
                throw RpcError{-32001, "Unable to inspect generated global source: " + path.string()};
            if (!regular_file || std::ranges::find(global_extensions, path.extension().string()) ==
                                     global_extensions.end())
                continue;
            const auto relative_path = std::filesystem::relative(path, root, error).generic_string();
            if (error)
                throw RpcError{-32001, "Unable to resolve generated global source path: " + path.string()};
            if (!GeneratedSourceRepository::global_shard_index_from_path(relative_path, {}) ||
                active_global_paths.contains(relative_path))
                continue;
            if (GeneratedSourceRepository::remove_generated_file(path))
                removed_files.emplace_back(relative_path);
        }
        bool default_global_file_reused{};
        for (std::size_t index = 0U; index < global_files.size(); ++index) {
            const auto& file = global_files[index];
            const auto global_path = root / file.relative_path;
            const bool existed = std::filesystem::is_regular_file(global_path, error);
            if (error == std::errc::no_such_file_or_directory)
                error.clear();
            if (error)
                throw RpcError{-32001, "Unable to inspect generated global source: " + error.message()};
            if (index == 0U && file.relative_path ==
                                   GeneratedSourceRepository::global_header_relative_path().generic_string())
                default_global_file_reused = context.global_files_are_current && existed;
            if (!context.global_files_are_current || !existed) {
                if (!file.materialized)
                    throw RpcError{-32001, "Global source preparation omitted materialization dependencies for " +
                                               file.relative_path};
                context.publish_source_file(*file.materialized);
            }
            files.push_back(object({{"relativePath", file.relative_path},
                                    {"absolutePath", global_path.generic_string()},
                                    {"kind", "global-header"},
                                    {"materialized", true},
                                    {"entityId", file.file_id},
                                    {"fileId", file.file_id},
                                    {"entityName", std::filesystem::path{file.relative_path}.stem().string()},
                                    {"language", "cpp"}}));
        }
        span.attribute("recode.source_tree.global_header_reused", default_global_file_reused);
        const auto global_stage_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                 std::chrono::steady_clock::now() - global_stage_started_at)
                                                 .count();

        std::set<std::string> active_function_paths;
        std::size_t function_files_reused{};
        std::size_t function_artifacts_materialized{};
        std::size_t function_artifacts_pending{};
        for (const auto& function : context.functions) {
            const auto paths = context.function_source_paths
                                   ? context.function_source_paths(function)
                                   : std::pair{GeneratedSourceRepository::function_source_relative_path(
                                                   function, ".cpp", context.function_layout_count).generic_string(),
                                               GeneratedSourceRepository::function_source_relative_path(
                                                   function, ".h", context.function_layout_count).generic_string()};
            if (!paths.first.empty())
                active_function_paths.insert(paths.first);
            if (!paths.second.empty())
                active_function_paths.insert(paths.second);
        }
        constexpr std::array<std::string_view, 2> function_extensions{".cpp", ".h"};
        constexpr std::array<std::string_view, 1> user_owned_function_directories{"build"};
        const auto function_stage_started_at = std::chrono::steady_clock::now();
        failure_stage = "function_files";
        if (context.function_inventory_complete && !context.function_materialization_pending &&
            context.function_generation.errors.empty()) {
            bool can_reconcile_stale_function_files = true;
            if (context.managed_function_file_paths) {
                const auto managed_paths = context.managed_function_file_paths();
                if (managed_paths) {
                    active_function_paths.insert(managed_paths->begin(), managed_paths->end());
                } else {
                    // A user can place non-function headers below `functions/`; leave files alone if the indexed
                    // ownership inventory is too large to gather within the synchronous cleanup bound.
                    can_reconcile_stale_function_files = false;
                }
            }
            if (can_reconcile_stale_function_files)
                append_removed(removed_files, GeneratedSourceRepository::remove_stale_files(
                                                  root, root / "functions", function_extensions,
                                                  active_function_paths, true, user_owned_function_directories));
        }

        for (const auto& function : context.functions) {
            const auto paths = context.function_source_paths
                                   ? context.function_source_paths(function)
                                   : std::pair{GeneratedSourceRepository::function_source_relative_path(
                                                   function, ".cpp", context.function_layout_count).generic_string(),
                                               GeneratedSourceRepository::function_source_relative_path(
                                                   function, ".h", context.function_layout_count).generic_string()};
            const std::filesystem::path relative_source{paths.first};
            const std::filesystem::path relative_header{paths.second};
            const auto source_path = root / relative_source;
            const auto header_path = relative_header.empty() ? std::filesystem::path{} : root / relative_header;
            std::error_code source_status_error;
            std::error_code header_status_error;
            const bool source_file_exists = std::filesystem::is_regular_file(source_path, source_status_error);
            const bool header_file_exists = relative_header.empty() ||
                                            std::filesystem::is_regular_file(header_path, header_status_error);
            // A declaration-less function is complete with its published implementation alone. Otherwise, a
            // manifest or cache marker cannot make a missing/partial filesystem pair appear complete.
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
            if (!relative_header.empty())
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
            GeneratedSourceRepository::write_function_manifest(root, context.source_version, context.functions,
                                                               context.function_layout_count);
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
