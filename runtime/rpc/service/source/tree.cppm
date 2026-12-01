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

/// Carries one physical file record and any already prepared bytes into source-tree publication.
struct SourceTreeFile final {
    /// Canonical identity, path, format, layout settings, and mixed-kind membership for this file.
    core::GeneratedSourceFile file;
    /// Exact renderer output when this pass needed to rebuild the physical file.
    std::optional<core::SourceMaterializedFile> materialized;
    /// Exactly-once global definitions rendered from the same bounded header snapshot.
    std::vector<core::SourceMaterializedFile> companion_materialized;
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
    /// True when generic header records and their filesystem fingerprints match the last publish.
    bool source_files_are_current{};
    /// True when the small global-shard manifest and every shard's filesystem identity match this source revision.
    bool global_files_are_current{};
    /// Generic physical file records whose span remains valid for this publication call.
    std::span<const SourceTreeFile> source_files;
    /// Canonical functions whose span remains valid for this publication call.
    std::span<const core::FunctionSnapshot> functions;
    /// Resolves one function's current definition/header paths by indexed role ownership.
    std::function<std::pair<std::string, std::string>(const core::FunctionSnapshot&)> function_source_paths;
    /// Applies the materialization service's reserved global-shard path grammar during stale-file reconciliation.
    std::function<std::optional<std::size_t>(std::string_view)> global_shard_index_from_path;
    /// Resolves the generic physical file identity for one function role when it has an explicit owner.
    std::function<std::string(const core::FunctionSnapshot&, core::GeneratedSourceEntityRole)>
        function_source_file_id;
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
    /// Renders one generic header using all of its indexed members.
    std::function<std::vector<core::SourceMaterializedFile>(const core::GeneratedSourceFile&)> render_header_file;
    /// Renders one generic implementation file using all of its indexed members.
    std::function<void(const core::GeneratedSourceFile&)> render_implementation_file;
    /// Writes one materialized file and commits its dependency snapshot around the exact output bytes.
    std::function<void(const core::SourceMaterializedFile&)> publish_source_file;
    /// Creates validated directories below the managed `recode/` root.
    std::function<void(std::span<const std::string_view>)> ensure_generated_directories;
    /// Checks one generated artifact through the project-scoped runtime provider.
    std::function<bool(std::string_view)> generated_file_exists;
    /// Publishes one generated metadata file through the runtime-owned atomic writer.
    std::function<void(std::string_view, std::string_view)> publish_generated_file;
    /// Removes one generated file through the runtime-owned permission and serialization policy.
    std::function<bool(std::string_view)> remove_generated_file;
    /// Reconciles one bounded generated directory through the runtime-owned filesystem provider.
    std::function<std::vector<std::string>(std::string_view, std::span<const std::string_view>,
                                           const std::set<std::string>&, bool,
                                           std::span<const std::string_view>,
                                           std::function<bool(std::string_view)>)>
        remove_stale_files;
    /// Reports whether a native/presentation artifact exists for diagnostics when files are unexpectedly missing.
    std::function<bool(const core::FunctionSnapshot&)> function_artifact_available;
    /// Reports whether the function source and header pair was already published to disk.
    std::function<bool(const core::FunctionSnapshot&)> function_files_materialized;
    /// Refreshes the derived global-symbol cache and returns bounded global header shards.
    std::function<std::vector<SourceTreeFile>()> prepare_global_sources;
    /// Queues address-resolved artifacts after all global headers and definitions have been published.
    std::function<void(std::span<const SourceTreeFile>)> global_sources_published;
};

/// Publishes the generated source tree, removes stale files, and serializes its stable editor-facing inventory.
class GeneratedSourceTreeService final {
public:
    /// Reconciles generic physical files while retaining bounded type, global, and function render stages.
    /// @param context Canonical source snapshot plus backend render/decompile callbacks.
    /// @return The generated root, source version, removed relative paths, and active files.
    /// @throws RpcError when a required callback or filesystem operation fails.
    [[nodiscard]] static JsonValue publish(const SourceTreeContext& context) {
        telemetry::Span span{"source.tree.publish", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "rpc"};
        if (!context.function_source_paths)
            throw RpcError{-32001, "The source tree requires the materialization service's function path policy."};
        const auto started_at = std::chrono::steady_clock::now();
        span.attribute("recode.source_tree.source_version", static_cast<std::int64_t>(context.source_version));
        span.attribute("recode.source_tree.source_file_count", static_cast<std::int64_t>(context.source_files.size()));
        span.attribute("recode.source_tree.source_files_reused", context.source_files_are_current);
        span.attribute("recode.source_tree.function_count", static_cast<std::int64_t>(context.functions.size()));
        const auto source_generatable_count = std::ranges::count_if(
            context.functions, [](const auto& function) { return !function.body.empty(); });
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
        if (!context.render_header_file || !context.render_implementation_file || !context.publish_source_file ||
            !context.ensure_generated_directories || !context.generated_file_exists ||
            !context.publish_generated_file || !context.remove_generated_file || !context.remove_stale_files ||
            !context.function_artifact_available || !context.function_files_materialized ||
            !context.prepare_global_sources || !context.global_sources_published)
            throw std::logic_error("Generated source-tree callbacks are not configured");

        const auto root = context.project_root / "recode";
        // Stable empty roots let the editor open every project area before a background artifact has been written.
        constexpr std::array<std::string_view, 2U> initial_directories{"types", "functions"};
        context.ensure_generated_directories(initial_directories);

        JsonValue::Array files;
        JsonValue::Array removed_files;
        std::unordered_map<std::string, std::size_t> file_rows_by_path;
        const auto serialize_members = [](std::span<const core::GeneratedSourceFileMember> members) {
            JsonValue::Array values;
            values.reserve(members.size());
            for (std::size_t ordinal{}; ordinal < members.size(); ++ordinal) {
                const auto& member = members[ordinal];
                values.push_back(object({{"entityKind", std::string{core::generated_source_entity_kind_name(
                                                               member.entity_kind)}},
                                         {"entityId", member.entity_id},
                                         {"role", std::string{core::generated_source_entity_role_name(
                                                      member.role)}},
                                         {"ordinal", static_cast<std::int64_t>(ordinal)}}));
            }
            return values;
        };
        const auto append_file = [&files, &file_rows_by_path](JsonValue row) {
            const auto relative_path = row.at("relativePath").string();
            const auto [found, inserted] = file_rows_by_path.emplace(relative_path, files.size());
            if (inserted) {
                files.push_back(std::move(row));
                return;
            }
            auto& current = files[found->second].object();
            const auto& incoming = row.object();
            if (current.at("kind").string() != incoming.at("kind").string())
                throw RpcError{-32001, "Generated source path has conflicting file roles: " + relative_path};
            if (current.at("fileId").string() != incoming.at("fileId").string())
                throw RpcError{-32001, "Generated source path has conflicting file identities: " + relative_path};
            current.at("materialized") = JsonValue{current.at("materialized").boolean() &&
                                                    incoming.at("materialized").boolean()};
            auto& current_members = current.at("members").array();
            for (const auto& member : incoming.at("members").array()) {
                const auto same_member = [&member](const JsonValue& existing) {
                    return existing.at("entityKind").string() == member.at("entityKind").string() &&
                           existing.at("entityId").string() == member.at("entityId").string() &&
                           existing.at("role").string() == member.at("role").string();
                };
                if (std::ranges::none_of(current_members, same_member)) {
                    auto ordered = member.object();
                    ordered.insert_or_assign("ordinal", JsonValue{static_cast<std::int64_t>(current_members.size())});
                    current_members.emplace_back(std::move(ordered));
                }
            }
        };
        std::unordered_set<std::string> owned_global_definition_ids;
        for (const auto& source_file : context.source_files)
            for (const auto& member : source_file.file.members)
                if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                    member.role == core::GeneratedSourceEntityRole::definition)
                    owned_global_definition_ids.emplace(member.entity_id);
        std::set<std::string> active_source_paths;
        std::size_t type_count{};
        bool source_output_paths_unique{true};
        std::int64_t source_file_render_elapsed_us{};
        std::int64_t source_file_write_elapsed_us{};
        std::int64_t source_file_content_bytes{};
        std::int64_t source_file_write_count{};
        const auto source_file_stage_started_at = std::chrono::steady_clock::now();
        failure_stage = "source_files";
        for (const auto& source_file : context.source_files) {
            const auto& file = source_file.file;
            type_count += static_cast<std::size_t>(std::ranges::count_if(file.members, [](const auto& member) {
                return member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                       member.role == core::GeneratedSourceEntityRole::declaration;
            }));
            if (!file.members.empty() && !active_source_paths.insert(file.relative_path).second)
                source_output_paths_unique = false;
            if (std::ranges::any_of(file.members, [](const auto& member) {
                    return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                           member.role == core::GeneratedSourceEntityRole::declaration;
                })) {
                const auto definition_path =
                    core::generated_global_definition_relative_path(file.relative_path).generic_string();
                if (!definition_path.empty() && !active_source_paths.insert(definition_path).second)
                    source_output_paths_unique = false;
            }
        }
        std::size_t source_file_render_worker_count{};
        std::int64_t source_file_render_wall_elapsed_us{};
        for (const auto& source_file : context.source_files) {
            const auto& file = source_file.file;
            if (file.members.empty()) {
                if (context.remove_generated_file(file.relative_path))
                    removed_files.emplace_back(file.relative_path);
                continue;
            }
            const auto source_path = root / file.relative_path;
            append_file(object({{"relativePath", file.relative_path},
                                {"absolutePath", source_path.generic_string()},
                                {"kind", file.kind == core::GeneratedSourceFileKind::header ? "header"
                                                                                             : "implementation"},
                                {"generateMasm", core::generated_source_file_generates_masm(file)},
                                {"materialized", true},
                                {"fileId", file.id},
                                {"members", serialize_members(std::span<const core::GeneratedSourceFileMember>{
                                                 file.members})},
                                {"language", "cpp"}}));
        }

        if (!context.source_files_are_current) {
            // Each physical header is rendered from its complete shared membership record. A small bounded worker
            // set releases each buffer after publication so the retained working set stays bounded.
            constexpr std::size_t source_file_render_worker_limit{4U};
            constexpr std::size_t parallel_source_file_render_minimum_files{8U};
            std::size_t nonempty_file_count{};
            for (const auto& file : context.source_files)
                nonempty_file_count += file.file.members.empty() ? 0U : 1U;
            const auto hardware_worker_count = static_cast<std::size_t>(std::thread::hardware_concurrency());
            source_file_render_worker_count = nonempty_file_count == 0U
                                           ? 0U
                                           : !source_output_paths_unique ||
                                                     nonempty_file_count < parallel_source_file_render_minimum_files
                                                 ? 1U
                                                 : std::min(source_file_render_worker_limit,
                                                            std::max<std::size_t>(1U, hardware_worker_count));
            struct SourceFileRenderWorkerMetrics final {
                std::int64_t render_elapsed_us{};
                std::int64_t write_elapsed_us{};
                std::int64_t content_bytes{};
                std::int64_t completed_file_count{};
                std::exception_ptr error;
            };
            std::vector<SourceFileRenderWorkerMetrics> worker_metrics(source_file_render_worker_count);
            std::atomic_size_t next_file{};
            const auto render_and_publish = [&](std::size_t worker_index) {
                auto& metrics = worker_metrics[worker_index];
                while (true) {
                    const auto index = next_file.fetch_add(1U, std::memory_order_relaxed);
                    if (index >= context.source_files.size())
                        return;
                    const auto& file = context.source_files[index].file;
                    if (file.members.empty())
                        continue;
                    try {
                        const auto render_started_at = std::chrono::steady_clock::now();
                        if (file.kind == core::GeneratedSourceFileKind::implementation) {
                            context.render_implementation_file(file);
                            metrics.render_elapsed_us += std::chrono::duration_cast<std::chrono::microseconds>(
                                                             std::chrono::steady_clock::now() - render_started_at)
                                                             .count();
                            metrics.completed_file_count += 1;
                            continue;
                        }
                        auto materialized_files = context.render_header_file(file);
                        if (materialized_files.empty())
                            throw RpcError{-32001, "Generated-source renderer returned no file for " +
                                                       file.relative_path};
                        auto& materialized = materialized_files.front();
                        const auto& source_text = materialized.content;
                        metrics.render_elapsed_us += std::chrono::duration_cast<std::chrono::microseconds>(
                                                         std::chrono::steady_clock::now() - render_started_at)
                                                         .count();
                        metrics.content_bytes += static_cast<std::int64_t>(source_text.size());
                        const auto write_started_at = std::chrono::steady_clock::now();
                        context.publish_source_file(materialized);
                        for (std::size_t file_index = 1U; file_index < materialized_files.size(); ++file_index) {
                            metrics.content_bytes += static_cast<std::int64_t>(materialized_files[file_index].content.size());
                            context.publish_source_file(materialized_files[file_index]);
                        }
                        metrics.write_elapsed_us += std::chrono::duration_cast<std::chrono::microseconds>(
                                                        std::chrono::steady_clock::now() - write_started_at)
                                                        .count();
                        metrics.completed_file_count += static_cast<std::int64_t>(materialized_files.size());
                    } catch (...) {
                        if (!metrics.error)
                            metrics.error = std::current_exception();
                        return;
                    }
                }
            };
            const auto render_wall_started_at = std::chrono::steady_clock::now();
            if (source_file_render_worker_count <= 1U) {
                if (source_file_render_worker_count == 1U)
                    render_and_publish(0U);
            } else {
                std::vector<std::jthread> workers;
                workers.reserve(source_file_render_worker_count);
                try {
                    for (std::size_t worker_index{}; worker_index < source_file_render_worker_count; ++worker_index)
                        workers.emplace_back(render_and_publish, worker_index);
                } catch (const std::system_error&) {
                    // Threads already started can consume the full atomic worklist; fall back inline only if none
                    // could be created so a constrained host still completes the same deterministic work.
                    if (workers.empty()) {
                        source_file_render_worker_count = 1U;
                        worker_metrics.resize(1U);
                        render_and_publish(0U);
                    } else {
                        source_file_render_worker_count = workers.size();
                    }
                }
                for (auto& worker : workers)
                    if (worker.joinable())
                        worker.join();
            }
            source_file_render_wall_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                              std::chrono::steady_clock::now() - render_wall_started_at)
                                              .count();
            for (const auto& metrics : worker_metrics) {
                if (metrics.error)
                    std::rethrow_exception(metrics.error);
                source_file_render_elapsed_us += metrics.render_elapsed_us;
                source_file_write_elapsed_us += metrics.write_elapsed_us;
                source_file_content_bytes += metrics.content_bytes;
                source_file_write_count += metrics.completed_file_count;
            }
        }

        // Entity moves clean their old file synchronously. A broad tree refresh preserves registered mixed files
        // outside the current bounded source-member inventory.
        span.attribute("recode.source_tree.type_count", static_cast<std::int64_t>(type_count));
        span.attribute("recode.source_tree.source_file_render_worker_count", static_cast<std::int64_t>(source_file_render_worker_count));
        span.attribute("recode.source_tree.source_file_render_wall_elapsed_us", source_file_render_wall_elapsed_us);
        const auto source_file_stage_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                               std::chrono::steady_clock::now() - source_file_stage_started_at)
                                               .count();
        span.attribute("recode.source_tree.source_file_stage_duration_ms",
                       static_cast<double>(source_file_stage_elapsed_us) / 1000.0);

        const auto global_stage_started_at = std::chrono::steady_clock::now();
        failure_stage = "global_header";
        constexpr std::array<std::string_view, 1U> global_directories{"globals"};
        context.ensure_generated_directories(global_directories);
        auto global_files = context.prepare_global_sources();
        std::set<std::string> active_global_paths;
        std::set<std::string> active_global_definition_paths;
        std::set<std::string> unique_global_paths;
        for (const auto& file : global_files) {
            const auto& record = file.file;
            const std::filesystem::path relative{record.relative_path};
            if (record.id.empty() || !record.relative_path.starts_with("globals/") ||
                record.kind != core::GeneratedSourceFileKind::header || !record.relative_path.ends_with(".h") ||
                relative.is_absolute() || relative.lexically_normal().generic_string() != record.relative_path ||
                !unique_global_paths.emplace(record.relative_path).second)
                throw RpcError{-32001, "Global source preparation returned an invalid or duplicate shard path"};
            active_global_paths.emplace(record.relative_path);
            const bool has_global_declarations = std::ranges::any_of(record.members, [](const auto& member) {
                return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                       member.role == core::GeneratedSourceEntityRole::declaration;
            });
            if (has_global_declarations) {
                const auto definition_path = core::generated_global_definition_relative_path(record.relative_path);
                if (!definition_path.empty())
                    active_global_definition_paths.emplace(definition_path.generic_string());
            }
        }
        // Reconcile only reserved generated default-shard names. Other custom headers in `globals/` remain owned by
        // generic source-file layouts and may share declarations with types/functions. Runtime owns the traversal;
        // this predicate applies the generated-global naming policy without exposing absolute paths to the caller.
        auto active_generated_global_paths = active_global_paths;
        active_generated_global_paths.insert(active_global_definition_paths.begin(),
                                             active_global_definition_paths.end());
        constexpr std::array<std::string_view, 2U> global_extensions{".h", ".cpp"};
        append_removed(removed_files, context.remove_stale_files(
                                         "globals", global_extensions, active_generated_global_paths, true, {},
                                         [&context](std::string_view relative_path) {
                                             auto header_relative_path = std::string{relative_path};
                                             if (header_relative_path.ends_with(".cpp"))
                                                 header_relative_path.replace(header_relative_path.size() - 4U, 4U,
                                                                              ".h");
                                             return context.global_shard_index_from_path &&
                                                    context.global_shard_index_from_path(header_relative_path)
                                                        .has_value();
                                         }));
        for (std::size_t index = 0U; index < global_files.size(); ++index) {
            const auto& file = global_files[index];
            const auto& record = file.file;
            const auto global_path = root / record.relative_path;
            const bool existed = context.generated_file_exists(record.relative_path);
            if (!context.global_files_are_current || !existed) {
                if (!file.materialized)
                    throw RpcError{-32001, "Global source preparation omitted materialization dependencies for " +
                                               record.relative_path};
                context.publish_source_file(*file.materialized);
                const auto global_members = std::ranges::count_if(record.members, [](const auto& member) {
                    return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                           member.role == core::GeneratedSourceEntityRole::declaration;
                });
                const auto owned_global_members = std::ranges::count_if(record.members, [&](const auto& member) {
                    return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                           member.role == core::GeneratedSourceEntityRole::declaration &&
                           owned_global_definition_ids.contains(member.entity_id);
                });
                if (global_members == 0U || owned_global_members != global_members)
                    for (const auto& companion : file.companion_materialized)
                        context.publish_source_file(companion);
            }
            append_file(object({{"relativePath", record.relative_path},
                                {"absolutePath", global_path.generic_string()},
                                {"kind", "header"},
                                {"generateMasm", false},
                                {"materialized", true},
                                {"fileId", record.id},
                                {"members", serialize_members(record.members)},
                                {"language", "cpp"}}));
            const bool has_global_declarations = std::ranges::any_of(record.members, [](const auto& member) {
                return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                       member.role == core::GeneratedSourceEntityRole::declaration;
            });
            if (has_global_declarations) {
                auto definition_members = record.members;
                for (auto& member : definition_members)
                    if (member.entity_kind == core::GeneratedSourceEntityKind::global)
                        member.role = core::GeneratedSourceEntityRole::definition;
                std::erase_if(definition_members, [&](const auto& member) {
                    return member.entity_kind != core::GeneratedSourceEntityKind::global ||
                           owned_global_definition_ids.contains(member.entity_id);
                });
                const auto definition_path = core::generated_global_definition_relative_path(record.relative_path);
                if (!definition_path.empty() && !definition_members.empty()) {
                    const auto definition_identity =
                        core::generated_source_file_identity(definition_path.generic_string());
                    const auto absolute_definition_path = root / definition_path;
                    append_file(object({{"relativePath", definition_path.generic_string()},
                                        {"absolutePath", absolute_definition_path.generic_string()},
                                        {"kind", "implementation"},
                                        {"generateMasm", true},
                                        {"materialized", context.generated_file_exists(
                                                             definition_path.generic_string())},
                                        {"fileId", definition_identity.id},
                                        {"members", serialize_members(definition_members)},
                                        {"language", "cpp"}}));
                }
            }
        }
        // A separate callback makes the dependency barrier explicit: global .cpp definitions must be durable
        // before address-backed MASM section artifacts are queued.
        context.global_sources_published(global_files);
        const auto global_stage_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                 std::chrono::steady_clock::now() - global_stage_started_at)
                                                 .count();

        std::set<std::string> active_function_paths;
        std::size_t function_files_reused{};
        std::size_t function_artifacts_materialized{};
        std::size_t function_artifacts_pending{};
        for (const auto& function : context.functions) {
            if (function.body.empty())
                continue;
            const auto paths = context.function_source_paths(function);
            if (!paths.first.empty())
                active_function_paths.insert(paths.first);
            if (!paths.second.empty())
                active_function_paths.insert(paths.second);
        }
        constexpr std::array<std::string_view, 3> function_extensions{".cpp", ".h", ".asm"};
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
                append_removed(removed_files, context.remove_stale_files(
                                                  "functions", function_extensions, active_function_paths, true,
                                                  user_owned_function_directories, {}));
        }

        for (const auto& function : context.functions) {
            // Empty-body PE placeholders remain visible as functions, but have no decompilable source artifact.
            if (function.body.empty())
                continue;
            const auto paths = context.function_source_paths(function);
            const std::filesystem::path relative_source{paths.first};
            const std::filesystem::path relative_header{paths.second};
            const auto source_path = root / relative_source;
            const auto header_path = relative_header.empty() ? std::filesystem::path{} : root / relative_header;
            const bool source_file_exists = context.generated_file_exists(paths.first);
            const bool header_file_exists = relative_header.empty() ||
                                            context.generated_file_exists(paths.second);
            // A declaration-less function is complete with its published implementation alone. Otherwise, a
            // manifest or cache marker cannot make a missing/partial filesystem pair appear complete.
            const bool files_materialized = (context.function_files_are_current ||
                                             context.function_files_materialized(function)) &&
                                            source_file_exists && header_file_exists;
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
            const std::array definition_member{core::GeneratedSourceFileMember{
                core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                core::GeneratedSourceEntityRole::definition}};
            append_file(object({{"relativePath", relative_source.generic_string()},
                                {"absolutePath", source_path.generic_string()},
                                {"kind", "implementation"},
                                {"generateMasm", true},
                                {"materialized", files_materialized},
                                {"fileId", context.function_source_file_id
                                               ? context.function_source_file_id(
                                                     function, core::GeneratedSourceEntityRole::definition)
                                               : "generated-source:" + relative_source.generic_string()},
                                {"members", serialize_members(std::span<const core::GeneratedSourceFileMember>{
                                                 definition_member})},
                                {"language", "cpp"}}));
            if (!relative_header.empty()) {
                const std::array declaration_member{core::GeneratedSourceFileMember{
                    core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                    core::GeneratedSourceEntityRole::declaration}};
                append_file(object({{"relativePath", relative_header.generic_string()},
                                    {"absolutePath", header_path.generic_string()},
                                    {"kind", "header"},
                                    {"generateMasm", false},
                                    {"materialized", files_materialized},
                                    {"fileId", context.function_source_file_id
                                                   ? context.function_source_file_id(
                                                         function, core::GeneratedSourceEntityRole::declaration)
                                                   : "generated-source:" + relative_header.generic_string()},
                                    {"members", serialize_members(std::span<const core::GeneratedSourceFileMember>{
                                                     declaration_member})},
                                    {"language", "cpp"}}));
            }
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
            JsonValue::Array manifest_entries;
            manifest_entries.reserve(static_cast<std::size_t>(std::ranges::count_if(
                context.functions, [](const auto& function) { return !function.body.empty(); })));
            for (const auto& function : context.functions) {
                if (function.body.empty())
                    continue;
                const auto paths = context.function_source_paths(function);
                manifest_entries.push_back(object(
                    {{"functionId", function.key.entity.value()},
                     {"sourcePath", paths.first},
                     {"headerPath", paths.second}}));
            }
            const auto manifest = object({{"schemaVersion", std::int64_t{1}},
                                          {"sourceVersion", static_cast<std::int64_t>(context.source_version)},
                                          {"functions", std::move(manifest_entries)}});
            context.publish_generated_file(
                GeneratedSourceRepository::function_manifest_relative_path().generic_string(),
                                           manifest.stringify());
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
                       std::array{telemetry::Field{"recode.source.tree.source_file_stage_elapsed_us", source_file_stage_elapsed_us},
                                  telemetry::Field{"recode.source.tree.source_file_render_elapsed_us", source_file_render_elapsed_us},
                                  telemetry::Field{"recode.source.tree.source_file_write_elapsed_us", source_file_write_elapsed_us},
                                  telemetry::Field{"recode.source.tree.source_file_content_bytes", source_file_content_bytes},
                                  telemetry::Field{"recode.source.tree.source_file_write_count", source_file_write_count},
                                  telemetry::Field{"recode.source.tree.source_file_render_worker_count",
                                                   static_cast<std::int64_t>(source_file_render_worker_count)},
                                  telemetry::Field{"recode.source.tree.source_file_render_wall_elapsed_us",
                                                   source_file_render_wall_elapsed_us},
                                  telemetry::Field{"recode.source.tree.global_stage_elapsed_us", global_stage_elapsed_us},
                                  telemetry::Field{"recode.source.tree.function_stage_elapsed_us",
                                                   function_stage_elapsed_us},
                                  telemetry::Field{"recode.source.tree.manifest_stage_elapsed_us",
                                                   manifest_stage_elapsed_us},
                                  telemetry::Field{"recode.source.tree.total_elapsed_us", total_elapsed_us},
                                  telemetry::Field{"recode.source.tree.type_count", static_cast<std::int64_t>(type_count)},
                                  telemetry::Field{"recode.source.tree.source_file_count",
                                                   static_cast<std::int64_t>(context.source_files.size())},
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
