module recode.runtime.rpc.service.backend_source_rpc;

import recode.runtime.source_materialization.providers;
import std;

namespace recode::runtime::rpc::service {

using recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider;
using recode::runtime::source_materialization::ProjectSourceMaterializationFileIndexProvider;

[[nodiscard]] JsonValue BackendSourceRpcService::source_tree(bool background_generation, bool omit_function_inventory,
                                    bool generation_finalizer) {
    telemetry::Span span{"source.tree", telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
    const auto source_tree_started_at = std::chrono::steady_clock::now();
    if (!context_.project_state.facade) {
        span.result("no_project");
        return object({{"rootRelativePath", "recode"},
                       {"rootPath", ""},
                       {"sourceVersion", std::int64_t{0}},
                       {"generationPending", false},
                       {"generation", object({{"state", "idle"},
                                              {"completedFunctions", std::int64_t{0}},
                                              {"totalFunctions", std::int64_t{0}},
                                              {"errors", JsonValue::Array{}}})},
                       {"removedFiles", JsonValue::Array{}},
                       {"files", JsonValue::Array{}}});
    }

    // Function source files are materialized only by explicit task-queue admission or an interactive request.
    const bool function_generation_allowed = context_.project_state.analyzed;
    span.attribute("recode.source.tree.analysis_complete", function_generation_allowed);
    span.attribute("recode.source.tree.function_inventory_omitted", omit_function_inventory);
    auto query = context_.project_state.facade->query()->pinned_snapshot();
    const ProjectSourceMaterializationQueryProvider project_provider{query};
    const auto queued_project_headers = context_.project_state.facade->runtime_project_headers_task();
    if (!queued_project_headers)
        throw RpcError{-32001, "Unable to inspect queued project-header generation: " +
                                   queued_project_headers.error().message};
    if (queued_project_headers->has_value()) {
        const auto& task = queued_project_headers->value();
        if (task.status == "failed" || task.status == "cancelled" || task.status == "superseded") {
            const auto code = task.status == "cancelled" ? core::DiagnosticCode::cancelled
                              : task.status == "superseded" ? core::DiagnosticCode::conflict
                                                             : core::DiagnosticCode::generation_failed;
            const auto detail = !task.last_error.empty() ? task.last_error : task.result_key;
            const auto diagnostic = core::Error::make(
                code, "Required project-header generation ended as " + task.status,
                "Task " + std::to_string(task.task_id) + (detail.empty() ? std::string{} : ": " + detail));
            span.attribute("recode.source.tree.project_headers_task_id", task.task_id);
            span.attribute("recode.source.tree.project_headers_task_status", task.status);
            span.fail(diagnostic, "project_headers_task_failed");
            telemetry::log_required(
                telemetry::Severity::error, "source", "Required project-header generation did not complete",
                std::array{telemetry::Field{"recode.task.id", task.task_id},
                           telemetry::Field{"recode.task.status", task.status},
                           telemetry::Field{"recode.error.code", std::string{core::diagnostic_code_name(code)}},
                           telemetry::Field{"recode.error.message", diagnostic.message},
                           telemetry::Field{"recode.error.remediation", diagnostic.remediation}});
            throw RpcError{-32001, diagnostic.message + ": " + diagnostic.remediation};
        }
    }
    if (queued_project_headers->has_value() &&
        queued_project_headers->value().status != "completed") {
        std::size_t type_count{};
        if (query) {
            const auto types = project_provider.project_model_enumeration_page(
                {core::contracts::ProjectModelEnumerationKind::data_types}, 0U, 1U);
            if (!types)
                throw RpcError{-32001, "Unable to count types while shared headers are queued: " +
                                           types.error().message};
            type_count = types->total_count;
        }
        // The project model count includes declarations that have no local body and cannot produce source. Use the
        // dependency index only once its singleton summary covers the live revision; migration itself never waits
        // for background indexing and reports a zero/unknown denominator until that bounded summary is ready.
        span.attribute("recode.source.tree.defer_reason", "project_headers_task_queue");
        span.attribute("recode.source.tree.global_source_generation_deferred", true);
        telemetry::log(telemetry::Severity::debug, "source",
                       "Deferring source tree before global source publication",
                       std::array{telemetry::Field{"recode.source.tree.defer_reason", "project_headers_task_queue"}});
        return deferred_source_tree(type_count);
    }

    const auto namespace_index_result = namespace_path_mapping_index(query);
    if (!namespace_index_result)
        throw RpcError{-32001, "Unable to load namespace rename mappings: " + namespace_index_result.error().message};
    const auto namespace_index = *namespace_index_result;
    constexpr std::size_t synchronous_catalog_limit{4'096U};
    constexpr std::size_t bounded_complete_inventory_limit{512U};
    if (!generation_finalizer && query && context_.query_state.project_function_count > synchronous_catalog_limit) {
        const auto type_page = project_provider.project_model_enumeration_page(
            {core::contracts::ProjectModelEnumerationKind::data_types}, 0U, 1U);
        if (type_page && core::contracts::validate_project_model_enumeration_page(
                             *type_page, core::contracts::ProjectModelEnumerationKind::data_types, 0U, 1U)) {
            span.attribute("recode.source.tree.defer_reason", "large_function_catalog");
            return deferred_source_tree(type_page->total_count);
        }
    }
    if (!generation_finalizer && (background_generation || omit_function_inventory) && query &&
        context_.query_state.project_function_count <= synchronous_catalog_limit) {
        const auto types = project_provider.project_model_enumeration_page(
            {core::contracts::ProjectModelEnumerationKind::data_types}, 0U, 1U);
        if (types &&
            core::contracts::validate_project_model_enumeration_page(
                *types, core::contracts::ProjectModelEnumerationKind::data_types, 0U, 1U) &&
            types->total_count > synchronous_catalog_limit) {
            const auto file_count = types->total_count;
            span.attribute("recode.source.tree.defer_reason", "large_type_catalog");
            span.attribute("recode.source.tree.global_source_generation_deferred", true);
            span.attribute("recode.source.tree.global_source_type_count",
                           static_cast<std::int64_t>(file_count));
            telemetry::log(telemetry::Severity::debug, "source",
                           "Deferring source tree before global source publication",
                           std::array{telemetry::Field{"recode.source.tree.defer_reason", "large_type_catalog"},
                                      telemetry::Field{"recode.source.tree.type_count",
                                                       static_cast<std::int64_t>(file_count)}});
            return deferred_source_tree(file_count);
        }
    }
    std::vector<std::string> no_code_function_ids;
    if (function_generation_allowed) {
        const auto no_code = context_.project_state.facade->no_code_function_identities();
        if (!no_code)
            throw RpcError{-32000, no_code.error().message};
        no_code_function_ids = std::move(*no_code);
    }
    span.attribute("recode.source.tree.no_code_function_count",
                   static_cast<std::int64_t>(no_code_function_ids.size()));
    std::vector<core::FunctionSnapshot> source_functions;
    std::size_t source_function_count{};
    bool function_inventory_complete =
        context_.query_state.functions.size() >= context_.query_state.project_function_count;
    if (function_generation_allowed) {
        if (omit_function_inventory) {
            // Keep large-project source inventory reads bounded and avoid retaining the full function catalog.
            // retain the count needed for progress. This path must not enqueue or materialize function artifacts.
            source_function_count = static_cast<std::size_t>(
                std::ranges::count_if(context_.query_state.functions, [&](const auto& function) {
                    return source::is_function_source_candidate(function) &&
                           !std::ranges::binary_search(no_code_function_ids, function.key.entity.value());
                }));
            if (context_.query_state.functions.size() < context_.query_state.project_function_count) {
                // The interactive model is only a prefix. Count all local body-backed functions in bounded pages
                // without retaining a project-wide source inventory or treating imported externals as candidates.
                source_function_count = 0U;
                constexpr auto page_size = core::contracts::maximum_project_model_enumeration_page_size;
                std::size_t offset{};
                std::optional<std::size_t> expected_total;
                while (!expected_total || offset < *expected_total) {
                    auto page = project_provider.project_model_enumeration_page(
                        {core::contracts::ProjectModelEnumerationKind::functions}, offset, page_size);
                    if (!page)
                        throw RpcError{-32000, page.error().message};
                    if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                            *page, core::contracts::ProjectModelEnumerationKind::functions, offset, page_size,
                            expected_total);
                        !valid)
                        throw RpcError{-32000, valid.error().message};
                    const auto* functions = std::get_if<std::vector<core::FunctionSnapshot>>(&page->rows);
                    if (functions == nullptr)
                        throw RpcError{-32000, "Project function page returned a different row family"};
                    expected_total = page->total_count;
                    for (const auto& function : *functions)
                        if (source::is_function_source_candidate(function) &&
                            !std::ranges::binary_search(no_code_function_ids, function.key.entity.value()))
                            ++source_function_count;
                    if (functions->empty())
                        break;
                    offset += functions->size();
                }
            }
        } else {
            // The interactive model keeps at most 256 functions. Small projects can still publish a complete,
            // reusable source manifest by reading a strictly bounded inventory; large projects stay page-backed.
            if (!function_inventory_complete &&
                context_.query_state.project_function_count <= bounded_complete_inventory_limit) {
                constexpr auto page_size = core::contracts::maximum_project_model_enumeration_page_size;
                std::size_t offset{};
                std::optional<std::size_t> expected_total;
                while (!expected_total || offset < *expected_total) {
                    auto page = project_provider.project_model_enumeration_page(
                        {core::contracts::ProjectModelEnumerationKind::functions}, offset, page_size);
                    if (!page)
                        throw RpcError{-32000, page.error().message};
                    if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                            *page, core::contracts::ProjectModelEnumerationKind::functions, offset, page_size,
                            expected_total);
                        !valid)
                        throw RpcError{-32000, valid.error().message};
                    auto* functions = std::get_if<std::vector<core::FunctionSnapshot>>(&page->rows);
                    if (functions == nullptr)
                        throw RpcError{-32000, "Project function page returned a different row family"};
                    expected_total = page->total_count;
                    for (const auto& function : *functions)
                        if (source::is_function_source_candidate(function) &&
                            !std::ranges::binary_search(no_code_function_ids, function.key.entity.value()))
                            source_functions.push_back(function);
                    if (functions->empty())
                        break;
                    offset += functions->size();
                }
                function_inventory_complete =
                    expected_total.has_value() && *expected_total == context_.query_state.project_function_count;
            } else {
                source_functions.reserve(context_.query_state.functions.size());
                for (const auto& function : context_.query_state.functions)
                    // A terminal no-code task is searchable but has no source artifact to publish.
                    if (source::is_function_source_candidate(function) &&
                        !std::ranges::binary_search(no_code_function_ids, function.key.entity.value()))
                        source_functions.push_back(function);
            }
            source_function_count = source_functions.size();
        }
    }
    // The interactive model intentionally retains only its first bounded function page. Preserve files recently
    // emitted by queued requests by resolving their names/entries in set-oriented SQLite batches. The 512-ID
    // window and 64-ID batches bound both memory and SQL work independently of project size.
    if (function_generation_allowed && !omit_function_inventory) {
        // A durable single-function task can publish files before the first source/tree request initializes the
        // generation project ID. Preserve those fresh markers on that first request; refresh_model and project
        // close already clear them at lifecycle boundaries. Clear only when replacing a previously known project.
        if (!context_.source_state.generation_project_id.empty() &&
            context_.source_state.generation_project_id != context_.project_state.descriptor.id)
            context_.source_state.materialized_function_ids.clear();
        std::unordered_set<std::string> represented_ids;
        represented_ids.reserve(source_functions.size() + MaterializedFunctionIds::maximum_size);
        for (const auto& function : source_functions)
            represented_ids.insert(function.key.entity.value());
        const auto materialized_ids = context_.source_state.materialized_function_ids.snapshot();
        constexpr auto identity_batch_size = core::contracts::function_identity_metadata_read_batch_size;
        for (std::size_t offset{}; offset < materialized_ids.size(); offset += identity_batch_size) {
            const auto count = std::min(identity_batch_size, materialized_ids.size() - offset);
            const auto batch = std::span<const std::string>{materialized_ids}.subspan(offset, count);
            const auto metadata = project_provider.function_metadata_by_identity(batch);
            if (!metadata)
                throw RpcError{-32000,
                               "Unable to resolve materialized function files: " + metadata.error().message};
            for (const auto& item : *metadata) {
                // A previously attempted function can be terminally classified as no-code by the durable
                // decompilation index. Do not reintroduce it through the bounded materialized-ID overlay after
                // the main catalog correctly omitted it.
                if (represented_ids.contains(item.identity.value()) ||
                    std::ranges::binary_search(no_code_function_ids, item.identity.value()))
                    continue;
                // The queue only publishes source pairs for local, body-backed functions. For file inventory,
                // their canonical identity, name, and entry are sufficient; no function body is hydrated here.
                core::FunctionSnapshot function;
                function.key = core::FunctionKey{item.identity, item.entry};
                function.name = item.name;
                source_functions.push_back(std::move(function));
                represented_ids.insert(item.identity.value());
                ++source_function_count;
            }
        }
        std::ranges::sort(source_functions, [](const auto& left, const auto& right) {
            if (left.key.entry != right.key.entry)
                return left.key.entry < right.key.entry;
            return left.key.entity < right.key.entity;
        });
    }
    const std::span<const core::FunctionSnapshot> functions_to_publish =
        omit_function_inventory ? std::span<const core::FunctionSnapshot>{}
                                : std::span<const core::FunctionSnapshot>{source_functions};

    // Shared-header publication does not need source-map address intervals or the prototype-fallback spelling
    // catalog. Build those project-wide indices only when this pass can materialize function artifacts or a later
    // source-map/prototype request explicitly asks for them.
    const auto generation_population =
        function_inventory_complete ? source_function_count
                                    : std::max(source_function_count, context_.query_state.project_function_count);
    // source/tree only publishes canonical shared files and inventories. The task queue owns all function work.
    const bool full_function_generation_allowed = false;
    const auto project_metadata = source_project_metadata(
        query, function_generation_allowed && full_function_generation_allowed && !omit_function_inventory,
        {}, {}, true, true);
    const auto& types = project_metadata->data_types;
    const auto current_source_version = source_version();
    const auto project_id = context_.project_state.descriptor.id;
    const auto generated_root = std::filesystem::path(context_.project_state.descriptor.rootPath) / "recode";
    const recode::runtime::source_materialization::ProjectGeneratedArtifactProvider generated_artifacts{
        context_.project_state.descriptor.rootPath};
    const auto generated_file_exists = [this, &generated_artifacts, &span](std::string_view relative_path) {
        // A task worker may atomically replace this file while source/tree checks its durable inventory. Share the
        // publisher's path stripe so the filesystem status check cannot observe the replacement window.
        const std::scoped_lock publication_lock{source_file_publication_lock_for(relative_path)};
        const auto exists = generated_artifacts.regular_file_exists(relative_path);
        if (!exists) {
            span.attribute("recode.source.tree.file.inspection_error.path", relative_path);
            span.attribute("recode.source.tree.file.inspection_error.message", exists.error().message);
            span.event("generated_file_inspection_failed");
            telemetry::log_required(
                telemetry::Severity::error, "source", "Unable to inspect generated source tree file",
                std::array{telemetry::Field{"recode.source.tree.file.relative_path", std::string{relative_path}},
                           telemetry::Field{"recode.error.code",
                                            std::string{core::diagnostic_code_name(exists.error().code)}},
                           telemetry::Field{"recode.error.message", exists.error().message}});
            throw RpcError{-32001, "Unable to inspect generated source file '" + std::string{relative_path} +
                                       "': " + exists.error().message};
        }
        return *exists;
    };
    const bool global_files_are_current =
        source::GeneratedHeaderManifest::reusable_global_header_manifest(std::filesystem::path(context_.project_state.descriptor.rootPath),
                                        project_id, current_source_version)
            .has_value();
    std::optional<std::size_t> global_manifest_count_to_persist;
    /// Confirms a function file-pair marker still corresponds to two regular files on disk.
    const auto function_files_exist = [this, &generated_file_exists, query](const auto& function) {
        const auto source_relative =
            assigned_function_source_relative_path(query, function, core::GeneratedSourceEntityRole::definition);
        const auto header_relative =
            assigned_function_source_relative_path(query, function, core::GeneratedSourceEntityRole::declaration);
        return generated_file_exists(source_relative.generic_string()) &&
               (header_relative.empty() || generated_file_exists(header_relative.generic_string()));
    };
    // Function work is intentionally started through taskQueue/startDecompileAll or a selected-function request.
    const bool function_generation_requested = false;
    span.attribute("recode.source.tree.full_generation_allowed", full_function_generation_allowed);
    const bool manifest_current =
        function_generation_allowed && !omit_function_inventory && function_inventory_complete &&
        source::GeneratedSourceRepository::has_current_function_manifest(
            generated_root, current_source_version, functions_to_publish,
            context_.query_state.project_function_count) &&
        std::ranges::all_of(functions_to_publish,
                            [this, query](const auto& function) {
                                const auto expected_paths = context_.materialization_service->function_source_paths(
                                    function, context_.query_state.project_function_count);
                                if (!expected_paths)
                                    return false;
                                return assigned_function_source_relative_path(
                                           query, function, core::GeneratedSourceEntityRole::definition) ==
                                           std::filesystem::path{expected_paths->implementation_relative_path} &&
                                       assigned_function_source_relative_path(
                                           query, function, core::GeneratedSourceEntityRole::declaration) ==
                                           std::filesystem::path{expected_paths->declaration_relative_path};
                            }) &&
        std::ranges::all_of(functions_to_publish, function_files_exist);
    if (context_.source_state.generation_project_id != project_id) {
        // A durable single-function task can publish source files before the first source/tree request records
        // this project ID. refresh_model and project close clear markers at lifecycle boundaries, so only a
        // change from one non-empty project identity means the recent marker window belongs to another project.
        if (!context_.source_state.generation_project_id.empty())
            context_.source_state.materialized_function_ids.clear();
        if (context_.source_state.generation_worker_running) {
            ++context_.source_state.generation_epoch;
            if (context_.generation_worker.joinable())
                context_.generation_worker.request_stop();
            context_.source_state.generation_project_id = project_id;
            context_.source_state.generation_pending = true;
            context_.source_state.generation_complete = false;
            context_.source_state.generation_source_version = current_source_version;
            context_.source_state.generation_completed_functions = 0U;
            context_.source_state.generation_total_functions = source_function_count;
            context_.source_state.generation_errors.clear();
            context_.source_state.generation_repair_attempts = 0U;
        } else {
            context_.source_state.generation_project_id = project_id;
            context_.source_state.generation_pending = false;
            context_.source_state.generation_complete = false;
            context_.source_state.generation_source_version = 0U;
            context_.source_state.generation_completed_functions = 0U;
            // Keep the progress endpoint useful when automatic generation is deferred by policy. The imported
            // candidate count is known, but completed stays zero and no decompilation task is admitted.
            context_.source_state.generation_total_functions = source_function_count;
            context_.source_state.generation_errors.clear();
            context_.source_state.generation_repair_attempts = 0U;
        }
    }
    // Reuse the generic physical file records already loaded for metadata and header rendering.
    const auto& generated_files = project_metadata->generated_source_files;
    std::unordered_map<std::string_view, const core::DataTypeDescriptor*> source_tree_types_by_id;
    source_tree_types_by_id.reserve(types.size());
    for (const auto& type : types)
        source_tree_types_by_id.emplace(type.id, &type);
    std::vector<source::SourceTreeFile> source_files;
    source_files.reserve(generated_files.size());
    for (const auto& file : generated_files)
        source_files.push_back({file});
    using FunctionFileOwnerKey = std::pair<std::string, core::GeneratedSourceEntityRole>;
    std::map<FunctionFileOwnerKey, std::string> function_file_ids_by_role;
    std::vector<core::GeneratedSourceFileMember> function_file_members;
    function_file_members.reserve(functions_to_publish.size() * 2U);
    for (const auto& function : functions_to_publish) {
        function_file_members.push_back({core::GeneratedSourceEntityKind::function,
                                         function.key.entity.value(),
                                         core::GeneratedSourceEntityRole::declaration});
        function_file_members.push_back({core::GeneratedSourceEntityKind::function,
                                         function.key.entity.value(),
                                         core::GeneratedSourceEntityRole::definition});
    }
    constexpr auto function_owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
    for (std::size_t offset{}; offset < function_file_members.size(); offset += function_owner_batch_size) {
        const auto count = std::min(function_owner_batch_size, function_file_members.size() - offset);
        const auto owners = project_provider.generated_source_member_owners(
            std::span<const core::GeneratedSourceFileMember>{function_file_members}.subspan(offset, count));
        if (!owners)
            throw RpcError{-32001, "Unable to read generated function file identities: " + owners.error().message};
        for (const auto& owner : *owners)
            function_file_ids_by_role.emplace(
                FunctionFileOwnerKey{owner.member.entity_id, owner.member.role}, owner.file_id);
    }
    // A backend-model refresh clears the small process-local materialization window. Recover current publication
    // markers from the durable SQLite file index for this bounded source-tree inventory so previously completed
    // function files are not reported as pending merely because their cache marker was reset. The complete inventory
    // is capped at 512 functions and large catalogs remain deferred, so this issues at most three 500-row set reads.
    if (function_generation_allowed && !omit_function_inventory && !source_functions.empty()) {
        std::vector<core::SourceFileIdentity> publication_identities;
        publication_identities.reserve(function_file_ids_by_role.size());
        for (const auto& [owner, file_id] : function_file_ids_by_role) {
            if (context_.source_state.materialized_function_ids.contains(owner.first))
                continue;
            publication_identities.emplace_back(file_id);
        }
        std::ranges::sort(publication_identities, {}, &core::SourceFileIdentity::id);
        publication_identities.erase(
            std::unique(publication_identities.begin(), publication_identities.end()), publication_identities.end());
        std::map<std::string, std::pair<std::string, std::uint64_t>, std::less<>> current_publications;
        constexpr std::size_t source_file_record_batch_size{500U};
        const ProjectSourceMaterializationFileIndexProvider file_index_provider{
            context_.project_state.facade->source_materialization_file_index_provider()};
        for (std::size_t offset{}; offset < publication_identities.size(); offset += source_file_record_batch_size) {
            const auto count = std::min(source_file_record_batch_size, publication_identities.size() - offset);
            const auto records = file_index_provider.source_file_records_if_present(
                std::span<const core::SourceFileIdentity>{publication_identities}.subspan(offset, count));
            if (!records)
                throw RpcError{-32001, "Unable to inspect indexed function source publications: " +
                                           records.error().message};
            for (const auto& record : *records)
                if (!record.pending && record.project_revision == project_provider.current_revision().value)
                    current_publications.emplace(record.identity.id,
                                                 std::pair{record.relative_path, record.project_revision});
        }
        const auto has_current_publication = [&](const core::FunctionSnapshot& function,
                                                 core::GeneratedSourceEntityRole role) {
            const auto owner = function_file_ids_by_role.find({function.key.entity.value(), role});
            if (owner == function_file_ids_by_role.end())
                return false;
            const auto publication = current_publications.find(owner->second);
            return publication != current_publications.end() &&
                   publication->second.first ==
                       assigned_function_source_relative_path(query, function, role).generic_string();
        };
        for (const auto& function : source_functions) {
            const auto& function_id = function.key.entity.value();
            if (context_.source_state.materialized_function_ids.contains(function_id))
                continue;
            const auto header_path =
                assigned_function_source_relative_path(query, function, core::GeneratedSourceEntityRole::declaration);
            if (has_current_publication(function, core::GeneratedSourceEntityRole::definition) &&
                (header_path.empty() ||
                 has_current_publication(function, core::GeneratedSourceEntityRole::declaration)))
                context_.source_state.materialized_function_ids.insert(function_id);
        }
    }
    bool missing_mixed_header{};
    for (const auto& source_file : source_files) {
        const auto& file = source_file.file;
        if (!std::ranges::any_of(file.members, [](const auto& member) {
                return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
            }))
            continue;
        const bool exists = generated_file_exists(file.relative_path);
        missing_mixed_header = missing_mixed_header || !exists;
    }
    const auto current_header_fingerprint =
        missing_mixed_header
            ? std::optional<std::uint64_t>{}
            : source::GeneratedHeaderManifest::generated_header_tree_fingerprint(
                  generated_root, project_id, current_source_version, generated_files, types);
    bool source_files_are_current{};
    {
        const std::scoped_lock fingerprint_lock{context_.source_state.generated_header_fingerprint_mutex};
        source_files_are_current = current_header_fingerprint.has_value() &&
                                   context_.source_state.generated_header_fingerprint == current_header_fingerprint;
    }
    span.attribute("recode.source.tree.source_files_reused", source_files_are_current);

    // Type headers render from this immutable inventory; borrowed pointers keep each referenced-type lookup local.
    const auto find_source_tree_type = [&source_tree_types_by_id](std::string_view id) {
        const auto found = source_tree_types_by_id.find(id);
        return found == source_tree_types_by_id.end() ? nullptr : found->second;
    };
    const auto render_source_tree_namespace = [namespace_index](std::string_view name_space) {
        return TypeRendering::source_namespace_name(core::current_namespace_path(*namespace_index, name_space));
    };
    const auto source_tree_type_paths = source::GeneratedSourceTextBuilder::index_type_source_paths(generated_files);
    const auto source_tree_type_dependency_plan = source::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(
        generated_files, types, source_tree_type_paths);
    auto source_tree_type_names = std::make_shared<std::unordered_map<std::string, std::string>>(
        TypeRendering::index_source_type_names(types));
    const TypeRendering::SourceTypeNameRenderer render_source_tree_type_name =
        [source_tree_type_names](const core::DataTypeDescriptor& type) {
            const auto found = source_tree_type_names->find(type.id);
            return found == source_tree_type_names->end() ? TypeRendering::source_name(type) : found->second;
        };
    const source::GeneratedSourceTextContext source_tree_text_context{
        .generated_source_files = generated_files,
        .type_source_paths_by_id = source_tree_type_paths,
        .omitted_header_dependencies = source_tree_type_dependency_plan.omitted_dependencies,
        .source_namespace_name = render_source_tree_namespace,
        .source_type_name = render_source_tree_type_name,
        .find_type = find_source_tree_type,
        .source_type_spelling =
            [find_source_tree_type, render_source_tree_namespace,
             render_source_tree_type_name](std::string_view id) {
                return TypeRendering::source_spelling(id, find_source_tree_type, render_source_tree_namespace,
                                                      render_source_tree_type_name);
            },
        .source_type_declaration =
            [find_source_tree_type, render_source_tree_namespace,
             render_source_tree_type_name](std::string_view id, std::string declarator) {
                return TypeRendering::source_declaration(id, std::move(declarator), find_source_tree_type,
                                                         render_source_tree_namespace,
                                                         render_source_tree_type_name);
            }};

    if (manifest_current && !context_.source_state.generation_worker_running) {
        context_.source_state.generation_pending = false;
        context_.source_state.generation_complete = true;
        context_.source_state.generation_source_version = current_source_version;
        context_.source_state.generation_completed_functions = source_function_count;
        context_.source_state.generation_total_functions = source_function_count;
        context_.source_state.generation_errors.clear();
        context_.source_state.generation_repair_attempts = 0U;
        for (const auto& function : source_functions)
            context_.source_state.materialized_function_ids.insert(function.key.entity.value());
    }

    // Queue only bounded identity pages; durable tasks identify functions by stable ID and carry native provenance.
    constexpr std::size_t source_generation_page_size{500U};
    std::vector<std::string> pending_function_page;
    pending_function_page.reserve(source_generation_page_size);
    std::size_t pending_function_count{};
    std::size_t queued_function_count{};
    std::size_t cached_function_artifact_count{};
    std::size_t materialized_function_file_count{};
    const bool should_queue_missing_functions =
        function_generation_requested && !omit_function_inventory && !context_.source_state.generation_pending;
    const auto enqueue_pending_page = [&] {
        if (pending_function_page.empty())
            return;
        const auto queued = context_.project_state.facade->enqueue_decompilation_refresh({}, pending_function_page,
                                                                                         false, 20);
        if (!queued)
            throw RpcError{-32001,
                           "Missing generated function files could not be queued: " + queued.error().message};
        queued_function_count += pending_function_page.size();
        pending_function_page.clear();
    };
    if (omit_function_inventory) {
        // A deferred inventory may already have durable tasks queued. Count candidates and observe that task lane
        // without copying snapshots or building a page of every imported function identity here.
        pending_function_count = source_function_count;
    } else {
        for (const auto& function : source_functions) {
            const auto& function_id = function.key.entity.value();
            const bool file_pair_exists = function_files_exist(function);
            if (function_generation_allowed && file_pair_exists &&
                (manifest_current || context_.source_state.materialized_function_ids.contains(function_id))) {
                ++materialized_function_file_count;
                continue;
            }
            // A stale in-memory marker must not make a deleted or partially written pair look complete.
            if (!file_pair_exists)
                context_.source_state.materialized_function_ids.erase(function_id);
            if (function_generation_allowed && has_cached_function_source_artifact(function)) {
                ++cached_function_artifact_count;
            }
            // Cached presentation data still needs a durable task when either generated file is absent.
            ++pending_function_count;
            if (should_queue_missing_functions) {
                pending_function_page.push_back(function_id);
                if (pending_function_page.size() == source_generation_page_size)
                    enqueue_pending_page();
            }
        }
    }
    enqueue_pending_page();

    if (function_generation_allowed && pending_function_count == 0U &&
        !context_.source_state.generation_worker_running) {
        context_.source_state.generation_complete = true;
        context_.source_state.generation_source_version = current_source_version;
        context_.source_state.generation_completed_functions = source_function_count;
        context_.source_state.generation_total_functions = source_function_count;
    }
    const bool generation_revision_matches =
        context_.source_state.generation_complete &&
        context_.source_state.generation_source_version == current_source_version &&
        context_.source_state.generation_errors.empty();
    const bool observe_existing_function_generation = omit_function_inventory && pending_function_count != 0U;
    if (function_generation_allowed && function_generation_requested && !manifest_current &&
        !context_.source_state.generation_worker_running && !generation_revision_matches &&
        (queued_function_count != 0U || observe_existing_function_generation)) {
        if (context_.generation_worker.joinable() &&
            context_.generation_worker.get_id() != std::this_thread::get_id())
            context_.generation_worker.join();
        if (!context_.source_state.generation_pending ||
            context_.source_state.generation_source_version != current_source_version)
            ++context_.source_state.generation_epoch;
        context_.source_state.generation_project_id = context_.project_state.descriptor.id;
        context_.source_state.generation_pending = true;
        context_.source_state.generation_complete = false;
        if (context_.source_state.generation_source_version != current_source_version)
            context_.source_state.generation_repair_attempts = 0U;
        context_.source_state.generation_source_version = current_source_version;
        context_.source_state.generation_completed_functions = source_function_count - pending_function_count;
        context_.source_state.generation_total_functions = source_function_count;
        context_.source_state.generation_errors.clear();
        context_.source_state.generation_worker_running = true;
        try {
            const auto observed_function_count =
                omit_function_inventory ? pending_function_count : queued_function_count;
            start_function_source_generation(context_.project_state.facade, observed_function_count,
                                             context_.source_state.generation_epoch,
                                             telemetry::capture_context(telemetry::current_operation_id()));
        } catch (const std::exception& error) {
            context_.source_state.generation_pending = false;
            context_.source_state.generation_complete = true;
            context_.source_state.generation_worker_running = false;
            context_.source_state.generation_errors.push_back(
                source::SourceTreeGenerationError{"background-worker", error.what()});
        }
    }

    const bool defer_function_materialization =
        omit_function_inventory || !function_generation_allowed || pending_function_count != 0U ||
        context_.source_state.generation_pending ||
        (context_.source_state.generation_worker_running && !generation_finalizer) ||
        !context_.source_state.generation_errors.empty();
    const auto generation_state = !function_generation_allowed                       ? std::string{"idle"}
                                  : context_.source_state.generation_worker_running  ? std::string{"running"}
                                  : context_.source_state.generation_pending         ? std::string{"queued"}
                                  : !context_.source_state.generation_errors.empty() ? std::string{"partial"}
                                  : generation_revision_matches || manifest_current || pending_function_count == 0U
                                      ? std::string{"complete"}
                                      : std::string{"idle"};
    const source::SourceTreeGenerationStatus generation{
        generation_state,
        !function_generation_allowed   ? 0U
        : pending_function_count == 0U ? source_function_count
                                       : context_.source_state.generation_completed_functions,
        !function_generation_allowed                             ? 0U
        : context_.source_state.generation_total_functions == 0U ? source_function_count
                                                                 : context_.source_state.generation_total_functions,
        context_.source_state.generation_errors};
    // These bounded counts make cache misses visible without attaching function IDs or source contents to
    // telemetry.
    span.attribute("recode.source.tree.function_count", static_cast<std::int64_t>(source_function_count));
    span.attribute("recode.source.tree.pending_function_count", static_cast<std::int64_t>(pending_function_count));
    span.attribute("recode.source.tree.reusable_function_count",
                   static_cast<std::int64_t>(source_function_count - pending_function_count));
    span.attribute("recode.source.tree.generation_mode",
                   !function_generation_allowed                                     ? "deferred_until_analysis"
                   : !full_function_generation_allowed                              ? "manual_task_queue_only"
                   : context_.source_state.generation_pending                       ? "queued"
                   : pending_function_count != 0U && !function_generation_requested ? "deferred"
                   : pending_function_count != 0U                                   ? "queued"
                                                                                    : "cached");
    const source::SourceTreeContext context{
        .project_root = std::filesystem::path(context_.project_state.descriptor.rootPath),
        .source_version = current_source_version,
        .source_files_are_current = source_files_are_current,
        .global_files_are_current = global_files_are_current,
        .source_files = std::span<const source::SourceTreeFile>{source_files},
        .functions = functions_to_publish,
        .function_source_paths =
            [this, query](const auto& function) {
                return std::pair{assigned_function_source_relative_path(query, function,
                                                                        core::GeneratedSourceEntityRole::definition)
                                     .generic_string(),
                                 assigned_function_source_relative_path(
                                     query, function, core::GeneratedSourceEntityRole::declaration)
                                     .generic_string()};
            },
        .global_shard_index_from_path = [this](std::string_view path) {
            return context_.materialization_service->global_shard_index_from_path(
                path, context_.project_state.descriptor.rootPath);
        },
        .function_source_file_id = [this, query, &function_file_ids_by_role](
                                      const core::FunctionSnapshot& function,
                                      core::GeneratedSourceEntityRole role) {
            const auto found = function_file_ids_by_role.find({function.key.entity.value(), role});
            if (found != function_file_ids_by_role.end())
                return found->second;
            const auto path = assigned_function_source_relative_path(query, function, role).generic_string();
            return path.empty() ? std::string{} : "generated-source:" + path;
        },
        .function_materialization_pending = defer_function_materialization,
        .function_files_are_current = function_generation_allowed && manifest_current,
        .function_inventory_complete = function_inventory_complete,
        .managed_function_file_paths = [project_provider]() -> std::optional<std::vector<std::string>> {
            constexpr std::size_t maximum_cleanup_inventory{10'000U};
            std::vector<std::string> paths;
            std::optional<std::string> after_path;
            do {
                const auto page = project_provider.generated_source_file_page(
                    {.path_prefix = "functions/", .after_path = after_path, .limit = 100U});
                if (!page)
                    throw RpcError{-32001, "Unable to read managed function-file paths: " + page.error().message};
                if (page->files.size() > maximum_cleanup_inventory - paths.size())
                    return std::nullopt;
                for (const auto& file : page->files)
                    paths.push_back(file.relative_path);
                after_path = page->next_after_path;
            } while (after_path.has_value());
            return paths;
        },
        .cached_function_artifact_count = cached_function_artifact_count,
        .materialized_function_file_count = materialized_function_file_count,
        .generation_candidate_count = pending_function_count,
        .function_generation = generation,
        .render_header_file =
            [this, project_metadata, &source_tree_type_dependency_plan](const core::GeneratedSourceFile& file) {
                core::SourceMaterializedFile materialized;
                std::vector<core::SourceMaterializedFile> companions;
                static_cast<void>(materialize_generated_source_header_file(file, std::nullopt, {}, false,
                                                                          std::addressof(materialized), false,
                                                                          project_metadata.get(),
                                                                          std::addressof(
                                                                              source_tree_type_dependency_plan
                                                                                  .omitted_dependencies),
                                                                          std::addressof(companions)));
                std::vector<core::SourceMaterializedFile> outputs;
                outputs.reserve(1U + companions.size());
                outputs.push_back(std::move(materialized));
                for (auto& companion : companions)
                    outputs.push_back(std::move(companion));
                return outputs;
            },
        .render_implementation_file = [this](const core::GeneratedSourceFile& file) {
            publish_function_file_layout(file);
        },
        .publish_source_file = [this](const core::SourceMaterializedFile& file) {
            publish_materialized_source_file(file);
        },
        .ensure_generated_directories = [&generated_artifacts](std::span<const std::string_view> directories) {
            for (const auto directory : directories) {
                const auto ensured = generated_artifacts.ensure_directory(directory);
                if (!ensured)
                    throw RpcError{-32001, "Unable to prepare generated source directory: " +
                                               ensured.error().message};
            }
        },
        .generated_file_exists = generated_file_exists,
        .publish_generated_file = [&generated_artifacts](std::string_view relative_path,
                                                         std::string_view contents) {
            const auto published = generated_artifacts.publish(relative_path, contents);
            if (!published)
                throw RpcError{-32001, "Unable to publish generated metadata file: " + published.error().message};
        },
        .remove_generated_file = [&generated_artifacts](std::string_view relative_path) {
            const auto removed = generated_artifacts.remove(relative_path);
            if (!removed)
                throw RpcError{-32001, "Unable to remove generated source: " + removed.error().message};
            return *removed;
        },
        .remove_stale_files = [&generated_artifacts](std::string_view relative_scan_path,
                                                     std::span<const std::string_view> extensions,
                                                     const std::set<std::string>& active_paths, bool recursive,
                                                     std::span<const std::string_view> excluded_directories,
                                                     std::function<bool(std::string_view)> candidate_filter) {
            const auto removed = generated_artifacts.remove_stale_files(
                relative_scan_path, extensions, active_paths, recursive, excluded_directories,
                std::move(candidate_filter));
            if (!removed)
                throw RpcError{-32001, "Unable to reconcile generated source files: " + removed.error().message};
            return *removed;
        },
        .function_artifact_available =
            [this, function_generation_allowed](const auto& function) {
                return function_generation_allowed && has_cached_function_source_artifact(function);
            },
        .function_files_materialized =
            [this, function_generation_allowed](const auto& function) {
                return function_generation_allowed &&
                       context_.source_state.materialized_function_ids.contains(function.key.entity.value());
            },
        .prepare_global_sources =
            [this, query, project_provider, project_metadata, global_files_are_current, generated_root,
             &generated_file_exists,
             &global_manifest_count_to_persist, &span] {
                if (global_files_are_current) {
                    std::vector<source::SourceTreeFile> files;
                    std::map<std::string, std::string, std::less<>> relative_paths_by_id;
                    bool all_files_exist = true;
                    std::optional<std::string> after_path;
                    do {
                        const auto page =
                            project_provider.generated_source_file_page({.path_prefix = "globals/",
                                                               .after_path = after_path,
                                                               .limit = 100U,
                                                               .kind = core::GeneratedSourceFileKind::header});
                        if (!page)
                            throw RpcError{-32001, "Unable to read current global shard inventory: " +
                                                       page.error().message};
                        for (const auto& summary : page->files)
                            if (context_.materialization_service->global_shard_index_from_path(
                                    summary.relative_path, context_.project_state.descriptor.rootPath)) {
                                relative_paths_by_id.emplace(summary.id, summary.relative_path);
                            }
                        after_path = page->next_after_path;
                    } while (after_path.has_value());
                    std::vector<std::string> file_ids;
                    file_ids.reserve(relative_paths_by_id.size());
                    for (const auto& [file_id, unused_path] : relative_paths_by_id) {
                        static_cast<void>(unused_path);
                        file_ids.push_back(file_id);
                    }
                    for (std::size_t offset{}; offset < file_ids.size();
                         offset += core::contracts::maximum_generated_source_file_identity_batch_size) {
                        const auto count = std::min(
                            core::contracts::maximum_generated_source_file_identity_batch_size, file_ids.size() - offset);
                        const auto layouts = project_provider.generated_source_files_by_identity(
                            std::span<const std::string>{file_ids}.subspan(offset, count));
                        if (!layouts)
                            throw RpcError{-32001, "Unable to read current global file memberships: " +
                                                       layouts.error().message};
                        if (layouts->size() != count) {
                            all_files_exist = false;
                            continue;
                        }
                        for (const auto& layout : *layouts) {
                            const auto path = relative_paths_by_id.find(layout.id);
                            if (path == relative_paths_by_id.end()) {
                                all_files_exist = false;
                                continue;
                            }
                            files.push_back({layout, std::nullopt, {}});
                            if (!generated_file_exists(path->second))
                                all_files_exist = false;
                            const auto definition_path =
                                core::generated_global_definition_relative_path(path->second);
                            if (!definition_path.empty() &&
                                !generated_file_exists(definition_path.generic_string()))
                                all_files_exist = false;
                        }
                    }
                    std::ranges::sort(files, [](const auto& left, const auto& right) {
                        return left.file.relative_path < right.file.relative_path;
                    });
                    if (all_files_exist) {
                        span.attribute("recode.source.global_header.reused", true);
                        return files;
                    }
                    // A valid on-disk manifest can outlive an incomplete ownership index. Fall through to the
                    // bounded section/namespace assignment path, which restores shard memberships.
                }
                // The source-tree request only renders cached analysis facts; missing functions belong to the
                // queue.
                auto symbols = collect_generated_global_symbols();
                const auto global_aliases = merge_project_global_symbols(symbols, *project_metadata);
                global_manifest_count_to_persist =
                    symbols.size() >= global_aliases.size() ? symbols.size() - global_aliases.size() : 0U;
                context_.source_state.repository.set_generated_global_symbols(symbols);
                telemetry::Span global_header_span{"source.global_header.render", telemetry::current_operation_id(),
                                                   telemetry::SpanKind::internal, "source"};
                global_header_span.attribute("recode.source.global_header.symbol_count",
                                             static_cast<std::int64_t>(symbols.size()));
                global_header_span.attribute("recode.source.global_header.type_count",
                                             static_cast<std::int64_t>(project_metadata->data_types.size()));
                global_header_span.attribute("recode.source.global_header.generated_file_count",
                                             static_cast<std::int64_t>(project_metadata->generated_source_files.size()));
                const auto render_started_at = std::chrono::steady_clock::now();
                telemetry::log(
                    telemetry::Severity::info, "source", "Started imported project global-header rendering",
                    std::array{
                        telemetry::Field{"recode.source.global_header.symbol_count",
                                         static_cast<std::int64_t>(symbols.size())},
                        telemetry::Field{"recode.source.global_header.type_count",
                                         static_cast<std::int64_t>(project_metadata->data_types.size())},
                        telemetry::Field{"recode.source.global_header.generated_file_count",
                                         static_cast<std::int64_t>(project_metadata->generated_source_files.size())}});
                auto files = prepare_default_global_sources(symbols, query, project_metadata, global_aliases);
                std::int64_t total_bytes{};
                for (const auto& file : files)
                    if (file.materialized)
                        total_bytes += static_cast<std::int64_t>(file.materialized->content.size());
                const auto render_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                   std::chrono::steady_clock::now() - render_started_at)
                                                   .count();
                global_header_span.attribute("recode.source.global_header.render_elapsed_us", render_elapsed_us);
                global_header_span.attribute("recode.source.global_header.shard_count",
                                             static_cast<std::int64_t>(files.size()));
                global_header_span.attribute("recode.source.global_header.byte_count", total_bytes);
                global_header_span.result("rendered");
                span.attribute("recode.source.global_header_render_elapsed_us", render_elapsed_us);
                return files;
            },
        .global_sources_published = [this, current_source_version](
                                        std::span<const source::SourceTreeFile> files) {
            std::uint64_t overlay_revision{14695981039346656037ULL};
            const auto mix_text = [&overlay_revision](std::string_view value) {
                for (const unsigned char byte : value) {
                    overlay_revision ^= byte;
                    overlay_revision *= 1099511628211ULL;
                }
                overlay_revision ^= 0xFFU;
                overlay_revision *= 1099511628211ULL;
            };
            mix_text(std::to_string(current_source_version));
            bool has_global_definitions{};
            for (const auto& file : files) {
                bool has_global_declarations{};
                for (const auto& member : file.file.members) {
                    if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                        member.role != core::GeneratedSourceEntityRole::declaration)
                        continue;
                    has_global_declarations = true;
                    has_global_definitions = true;
                    mix_text(member.entity_id);
                }
                if (has_global_declarations) {
                    mix_text(file.file.relative_path);
                    mix_text(std::to_string(file.file.revision));
                }
            }
            if (!has_global_definitions)
                return;
            const auto queued = context_.project_state.facade->enqueue_masm_data_section_generation(overlay_revision);
            if (!queued) {
                telemetry::log_diagnostic(telemetry::Severity::warning, "source",
                                          "queue_masm_data_sections_after_global_publication", queued.error());
                return;
            }
            telemetry::log(telemetry::Severity::debug, "source",
                           "Queued MASM section generation after global source publication",
                           std::array{telemetry::Field{"recode.source.masm.section.refresh_task_count",
                                                       static_cast<std::int64_t>(*queued)}});
        }};
    const auto inventory_prepare_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                  std::chrono::steady_clock::now() - source_tree_started_at)
                                                  .count();
    const auto publish_started_at = std::chrono::steady_clock::now();
    const auto tree = source::GeneratedSourceTreeService::publish(context);
    const auto publish_elapsed_us =
        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - publish_started_at)
            .count();

    if (global_manifest_count_to_persist.has_value()) {
        const bool persisted_global_manifest = source::GeneratedHeaderManifest::persist_global_header_manifest(
            generated_root.parent_path(), project_id, current_source_version, *global_manifest_count_to_persist);
        span.attribute("recode.source.global_header.manifest_persisted", persisted_global_manifest);
        if (!persisted_global_manifest)
            telemetry::log(telemetry::Severity::warning, "source",
                           "Generated global-header currentness marker could not be persisted after source-tree publication",
                           std::array{telemetry::Field{"recode.project.id", project_id}});
    }

    const auto published_generated_header_fingerprint = source::GeneratedHeaderManifest::generated_header_tree_fingerprint(
        generated_root, project_id, current_source_version, generated_files, types);
    {
        const std::scoped_lock fingerprint_lock{context_.source_state.generated_header_fingerprint_mutex};
        context_.source_state.generated_header_fingerprint = published_generated_header_fingerprint;
    }
    const auto finalize_started_at = std::chrono::steady_clock::now();
    if (!omit_function_inventory && function_generation_allowed && manifest_current) {
        for (const auto& function : source_functions)
            context_.source_state.materialized_function_ids.insert(function.key.entity.value());
    } else if (!omit_function_inventory && function_generation_allowed) {
        // The publisher writes every cached artifact it reports as materialized, including artifacts queried before
        // startup generation; record that fact so later projection refreshes cannot lose file inventory state.
        for (const auto& function : source_functions)
            if (has_cached_function_source_artifact(function))
                context_.source_state.materialized_function_ids.insert(function.key.entity.value());
    }
    if (!omit_function_inventory && function_generation_allowed && !defer_function_materialization &&
        !manifest_current && context_.source_state.generation_errors.empty()) {
        context_.source_state.generation_pending = false;
        context_.source_state.generation_complete = true;
        context_.source_state.generation_source_version = current_source_version;
        context_.source_state.generation_completed_functions = source_function_count;
        context_.source_state.generation_total_functions = source_function_count;
        for (const auto& function : source_functions)
            context_.source_state.materialized_function_ids.insert(function.key.entity.value());
    }
    const auto finalize_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                         std::chrono::steady_clock::now() - finalize_started_at)
                                         .count();
    const auto total_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                      std::chrono::steady_clock::now() - source_tree_started_at)
                                      .count();
    const auto output_file_count = static_cast<std::int64_t>(tree.at("files").array().size());
    span.attribute("recode.source.tree.inventory_prepare_elapsed_us", inventory_prepare_elapsed_us);
    span.attribute("recode.source.tree.publish_elapsed_us", publish_elapsed_us);
    span.attribute("recode.source.tree.finalize_elapsed_us", finalize_elapsed_us);
    span.attribute("recode.source.tree.total_elapsed_us", total_elapsed_us);
    span.attribute("recode.source.tree.output_file_count", output_file_count);
    span.result(generation_state);
    // Preserve aggregate phase timings in logs because a source-tree trace can exceed the collector's span budget.
    telemetry::log(
        telemetry::Severity::debug, "source", "Generated source tree request completed",
        std::array{
            telemetry::Field{"recode.source.tree.inventory_prepare_elapsed_us", inventory_prepare_elapsed_us},
            telemetry::Field{"recode.source.tree.publish_elapsed_us", publish_elapsed_us},
            telemetry::Field{"recode.source.tree.finalize_elapsed_us", finalize_elapsed_us},
            telemetry::Field{"recode.source.tree.total_elapsed_us", total_elapsed_us},
            telemetry::Field{"recode.source.tree.function_count", static_cast<std::int64_t>(source_function_count)},
            telemetry::Field{"recode.source.tree.type_count", static_cast<std::int64_t>(types.size())},
            telemetry::Field{"recode.source.tree.source_file_count", static_cast<std::int64_t>(source_files.size())},
            telemetry::Field{"recode.source.tree.output_file_count", output_file_count},
            telemetry::Field{"recode.source.tree.generation_state", generation_state}});
    return tree;
}

[[nodiscard]] JsonValue BackendSourceRpcService::source_tree_status() {
    JsonValue::Array errors;
    for (const auto& error : context_.source_state.generation_errors)
        errors.push_back(object({{"functionId", error.function_id}, {"message", error.message}}));
    const auto state = context_.source_state.generation_worker_running    ? "running"
                       : context_.source_state.generation_pending         ? "queued"
                       : !context_.source_state.generation_errors.empty() ? "partial"
                       : context_.source_state.generation_complete        ? "complete"
                                                                          : "idle";
    auto total_functions = context_.source_state.generation_total_functions;
    if (total_functions == 0U &&
        context_.source_state.generation_project_id == context_.project_state.descriptor.id) {
        if (const auto indexed_count = current_indexed_source_function_count())
            total_functions = *indexed_count;
    }
    return object(
        {{"state", state},
         {"completedFunctions", static_cast<std::int64_t>(context_.source_state.generation_completed_functions)},
         {"totalFunctions", static_cast<std::int64_t>(total_functions)},
         {"errors", std::move(errors)}});
}

[[nodiscard]] std::optional<std::size_t> BackendSourceRpcService::current_indexed_source_function_count() const {
    if (!context_.project_state.facade)
        return std::nullopt;
    const auto query = context_.project_state.facade->query();
    if (!query)
        return std::nullopt;
    const ProjectSourceMaterializationQueryProvider project_provider{query};
    const auto revision = project_provider.current_revision().value;
    const auto backfill = context_.project_state.facade->runtime_dependency_backfill_progress();
    const auto work = context_.project_state.facade->runtime_decompilation_work_summary();
    if (!backfill || !work || !backfill->has_value())
        return std::nullopt;
    const auto& progress = backfill->value();
    if (!progress.enumeration_complete || progress.project_revision != revision ||
        work->indexed_revision != revision || work->eligible_functions != progress.total_functions)
        return std::nullopt;
    return static_cast<std::size_t>(work->eligible_functions);
}

void BackendSourceRpcService::start_function_source_generation(std::shared_ptr<api::ProjectFacade> facade, std::size_t function_count,
                                      std::uint64_t generation_epoch, telemetry::ContextSnapshot parent_context) {
    context_.generation_worker = std::jthread([this, facade = std::move(facade), function_count, generation_epoch,
                                               parent_context =
                                                   std::move(parent_context)](std::stop_token stop) mutable {
        telemetry::ContextScope context_scope{parent_context};
        telemetry::Span span{"source.functions.queue_observer", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source", &parent_context};
        std::uint64_t active_task_count{};
        bool backfill_complete{};
        bool observer_failed{};
        while (!stop.stop_requested()) {
            const auto progress = facade->runtime_dependency_backfill_progress();
            const auto counts = facade->runtime_task_counts();
            if (!progress || !counts) {
                const auto& error = !progress ? progress.error() : counts.error();
                telemetry::log_diagnostic(telemetry::Severity::warning, "source",
                                          "Unable to observe decompilation queue completion", error);
                std::scoped_lock lock{context_.state_mutex};
                if (context_.source_state.generation_epoch != generation_epoch)
                    return;
                if (context_.source_state.generation_errors.size() < 100U)
                    context_.source_state.generation_errors.push_back(
                        source::SourceTreeGenerationError{"decompilation-queue", error.message});
                observer_failed = true;
                break;
            }
            active_task_count = counts->pending + counts->running + counts->retry_wait;
            backfill_complete = progress->has_value() && progress->value().registry_initialized &&
                                progress->value().enumeration_complete;
            {
                std::scoped_lock lock{context_.state_mutex};
                if (context_.source_state.generation_epoch != generation_epoch)
                    return;
                const auto total = context_.source_state.generation_total_functions;
                context_.source_state.generation_completed_functions =
                    backfill_complete && active_task_count < total
                        ? total - static_cast<std::size_t>(active_task_count)
                        : 0U;
            }
            // The first empty queue page is not completion evidence: dependency backfill may still be admitting
            // later keyset pages. Wait for its durable cursor and the task lane to agree on a finished pass.
            if (backfill_complete && active_task_count == 0U)
                break;
            std::this_thread::sleep_for(std::chrono::milliseconds{250});
        }
        if (stop.stop_requested()) {
            std::unique_lock lock{context_.state_mutex};
            context_.source_state.generation_worker_running = false;
            if (context_.source_state.generation_epoch == generation_epoch) {
                context_.source_state.generation_pending = false;
                context_.source_state.generation_complete = false;
            }
            return;
        }
        std::size_t failures{};
        {
            std::unique_lock lock{context_.state_mutex};
            if (context_.source_state.generation_epoch != generation_epoch) {
                context_.source_state.generation_worker_running = false;
                return;
            }
            context_.source_state.generation_completed_functions =
                backfill_complete && !observer_failed ? context_.source_state.generation_total_functions
                                                      : context_.source_state.generation_completed_functions;
            context_.source_state.generation_pending = false;
            context_.source_state.generation_complete = false;
            context_.source_state.generation_source_version = source_version();
        }
        bool finalization_failed{};
        try {
            // Keep status as running until the final inventory and manifest are durable. Ordinary concurrent
            // source/tree requests defer publication while the worker owns this finalization pass.
            static_cast<void>(source_tree(true, false, true));
        } catch (const std::exception& error) {
            std::scoped_lock lock{context_.state_mutex};
            context_.source_state.generation_errors.push_back(
                source::SourceTreeGenerationError{"source-tree-finalize", error.what()});
            finalization_failed = true;
        }
        {
            std::scoped_lock lock{context_.state_mutex};
            if (context_.source_state.generation_epoch != generation_epoch)
                return;
            context_.source_state.generation_complete = true;
            context_.source_state.generation_worker_running = false;
            failures = context_.source_state.generation_errors.size();
        }
        span.attribute("recode.source.generation.function_count", static_cast<std::int64_t>(function_count));
        span.attribute("recode.source.generation.active_task_count", static_cast<std::int64_t>(active_task_count));
        span.attribute("recode.source.generation.failure_count", static_cast<std::int64_t>(failures));
        const auto outcome = failures == 0U ? "complete" : "partial";
        span.result(outcome);
        if (finalization_failed)
            span.fail("Background source-tree finalization failed");
        telemetry::log(failures == 0U ? telemetry::Severity::info : telemetry::Severity::warning, "source",
                       "Background source-tree observer finished",
                       std::array{telemetry::Field{"recode.source.generation.outcome", outcome},
                                  telemetry::Field{"recode.source.generation.function_count",
                                                   static_cast<std::int64_t>(function_count)},
                                  telemetry::Field{"recode.source.generation.failure_count",
                                                   static_cast<std::int64_t>(failures)}});
    });
}

} // namespace recode::runtime::rpc::service
