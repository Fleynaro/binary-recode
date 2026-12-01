module recode.runtime.rpc.service.backend_source_rpc;

import recode.runtime.source_materialization.providers;
import std;

namespace recode::runtime::rpc::service {

using recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider;

[[nodiscard]] JsonValue BackendSourceRpcService::collect_structure_methods(const JsonValue& params) {
    telemetry::Span grouping_span{"source.structure_methods.collect", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "source"};
    std::string failure_stage{"request_validation"};
    auto stage_started_at = std::chrono::steady_clock::now();
    std::string type_id;
    if (const auto* value = params.find("typeId"); value != nullptr && value->is_string())
        type_id = value->string().substr(0, 256U);
    grouping_span.attribute("recode.source.structure_methods.type_id", type_id);
    grouping_span.attribute("recode.source.structure_methods.destination_override",
                             params.find("relativePath") != nullptr);

    const auto safe_diagnostic = [](std::string_view message) {
        constexpr std::size_t maximum_bytes{512U};
        const auto bounded = message.substr(0U, maximum_bytes);
        std::string safe;
        safe.reserve(bounded.size());
        for (std::size_t offset{}; offset < bounded.size();) {
            if (std::isspace(static_cast<unsigned char>(bounded[offset])) != 0) {
                safe.push_back(bounded[offset++]);
                continue;
            }
            auto end = offset;
            while (end < bounded.size() && std::isspace(static_cast<unsigned char>(bounded[end])) == 0)
                ++end;
            const auto token = bounded.substr(offset, end - offset);
            const bool path_token = token.find('/') != std::string_view::npos ||
                                    token.find('\\') != std::string_view::npos ||
                                    token.ends_with(".h") || token.ends_with(".cpp");
            safe.append(path_token ? "<generated-path>" : token);
            offset = end;
        }
        if (message.size() > maximum_bytes)
            safe.append("...");
        return safe;
    };

    try {
        auto result = collect_structure_methods_impl(params, grouping_span, failure_stage, stage_started_at);
        const auto grouped_count = result.at("functionCount").integer();
        const auto candidate_count = result.at("candidateFunctionCount").integer();
        const auto skipped_count = result.at("skippedFunctionCount").integer();
        const auto coverage = result.at("indexCoverage").string();
        const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                    std::chrono::steady_clock::now() - stage_started_at)
                                    .count();
        const std::array completion_fields{
            telemetry::Field{"recode.source.structure_methods.phase", failure_stage},
            telemetry::Field{"recode.source.structure_methods.elapsed_us", static_cast<std::int64_t>(elapsed_us)}};
        grouping_span.event("phase_completed", completion_fields);
        grouping_span.attribute("recode.source.structure_methods.phase", "complete");
        grouping_span.attribute("recode.source.structure_methods.function_count", grouped_count);
        grouping_span.attribute("recode.source.structure_methods.candidate_function_count", candidate_count);
        grouping_span.attribute("recode.source.structure_methods.skipped_function_count", skipped_count);
        grouping_span.attribute("recode.source.structure_methods.index_coverage", coverage);
        grouping_span.result("ok");
        telemetry::log(telemetry::Severity::info, "source", "Structure methods grouped",
                       std::array{telemetry::Field{"recode.source.structure_methods.function_count", grouped_count},
                                  telemetry::Field{"recode.source.structure_methods.candidate_function_count",
                                                   candidate_count},
                                  telemetry::Field{"recode.source.structure_methods.skipped_function_count",
                                                   skipped_count},
                                  telemetry::Field{"recode.source.structure_methods.index_coverage", coverage}});
        return result;
    } catch (const RpcError& error) {
        const auto diagnostic = safe_diagnostic(error.what());
        const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                    std::chrono::steady_clock::now() - stage_started_at)
                                    .count();
        grouping_span.attribute("rpc.error.code", error.code());
        grouping_span.attribute("recode.error.category", "rpc_error");
        grouping_span.attribute("recode.source.structure_methods.failure_stage", failure_stage);
        grouping_span.event("phase_failed", std::array{telemetry::Field{"recode.source.structure_methods.phase",
                                                                          failure_stage},
                                                         telemetry::Field{
                                                             "recode.source.structure_methods.elapsed_us",
                                                             static_cast<std::int64_t>(elapsed_us)},
                                                         telemetry::Field{"rpc.error.code", error.code()}});
        grouping_span.fail(diagnostic);
        const bool expected_rejection = error.code() == -32602 ||
                                        diagnostic.find("Retry after the current dependency-index update") !=
                                            std::string::npos ||
                                        diagnostic.find("coverage changed during collection") !=
                                            std::string::npos ||
                                        diagnostic.find("layout changed during collection") != std::string::npos;
        telemetry::log_required(
            expected_rejection ? telemetry::Severity::warning : telemetry::Severity::error, "source",
            "Structure method grouping failed",
            std::array{telemetry::Field{"rpc.method", std::string{"source/collectStructureMethods"}},
                       telemetry::Field{"rpc.error.code", error.code()},
                       telemetry::Field{"recode.error.category", std::string{"rpc_error"}},
                       telemetry::Field{"recode.error.stage", failure_stage},
                       telemetry::Field{"recode.error.message", diagnostic},
                       telemetry::Field{"recode.source.structure_methods.type_id", type_id}});
        throw;
    } catch (const std::exception& error) {
        const auto diagnostic = safe_diagnostic(error.what());
        const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                    std::chrono::steady_clock::now() - stage_started_at)
                                    .count();
        grouping_span.attribute("rpc.error.code", std::int64_t{-32001});
        grouping_span.attribute("recode.error.category", "std_exception");
        grouping_span.attribute("recode.source.structure_methods.failure_stage", failure_stage);
        grouping_span.event("phase_failed", std::array{telemetry::Field{"recode.source.structure_methods.phase",
                                                                          failure_stage},
                                                         telemetry::Field{
                                                             "recode.source.structure_methods.elapsed_us",
                                                             static_cast<std::int64_t>(elapsed_us)},
                                                         telemetry::Field{"recode.error.category",
                                                                          std::string{"std_exception"}}});
        grouping_span.exception("std.exception", diagnostic);
        telemetry::log_required(
            telemetry::Severity::error, "source", "Structure method grouping threw an exception",
            std::array{telemetry::Field{"rpc.method", std::string{"source/collectStructureMethods"}},
                       telemetry::Field{"rpc.error.code", std::int64_t{-32001}},
                       telemetry::Field{"recode.error.category", std::string{"std_exception"}},
                       telemetry::Field{"recode.error.stage", failure_stage},
                       telemetry::Field{"recode.error.message", diagnostic},
                       telemetry::Field{"recode.source.structure_methods.type_id", type_id}});
        throw;
    } catch (...) {
        const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                    std::chrono::steady_clock::now() - stage_started_at)
                                    .count();
        grouping_span.attribute("rpc.error.code", std::int64_t{-32001});
        grouping_span.attribute("recode.error.category", "unknown_exception");
        grouping_span.attribute("recode.source.structure_methods.failure_stage", failure_stage);
        grouping_span.event("phase_failed", std::array{telemetry::Field{"recode.source.structure_methods.phase",
                                                                          failure_stage},
                                                         telemetry::Field{
                                                             "recode.source.structure_methods.elapsed_us",
                                                             static_cast<std::int64_t>(elapsed_us)},
                                                         telemetry::Field{"recode.error.category",
                                                                          std::string{"unknown_exception"}}});
        grouping_span.exception("unknown", "Structure method grouping raised a non-standard exception.");
        telemetry::log_required(
            telemetry::Severity::error, "source", "Structure method grouping raised a non-standard exception",
            std::array{telemetry::Field{"rpc.method", std::string{"source/collectStructureMethods"}},
                       telemetry::Field{"rpc.error.code", std::int64_t{-32001}},
                       telemetry::Field{"recode.error.category", std::string{"unknown_exception"}},
                       telemetry::Field{"recode.error.stage", failure_stage},
                       telemetry::Field{"recode.source.structure_methods.type_id", type_id}});
        throw;
    }
}

[[nodiscard]] JsonValue BackendSourceRpcService::collect_structure_methods_impl(
    const JsonValue& params, telemetry::Span& grouping_span, std::string& failure_stage,
    std::chrono::steady_clock::time_point& stage_started_at) {
    const auto mark_stage = [&](std::string_view stage) {
        const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                    std::chrono::steady_clock::now() - stage_started_at)
                                    .count();
        if (failure_stage != "request_validation") {
            grouping_span.event("phase_completed",
                                std::array{telemetry::Field{"recode.source.structure_methods.phase", failure_stage},
                                           telemetry::Field{"recode.source.structure_methods.elapsed_us",
                                                            static_cast<std::int64_t>(elapsed_us)}});
        }
        failure_stage.assign(stage);
        stage_started_at = std::chrono::steady_clock::now();
        grouping_span.attribute("recode.source.structure_methods.phase", stage);
        grouping_span.event("phase_started",
                            std::array{telemetry::Field{"recode.source.structure_methods.phase",
                                                        std::string{stage}}});
    };

    mark_stage("pin_project_snapshot");
    if (!context_.project_state.facade)
        throw RpcError{-32001, "No project is open"};
    const auto type_id = required_string(params, "typeId");
    const auto query = context_.project_state.facade->query();
    auto snapshot = query ? query->pinned_snapshot() : nullptr;
    if (!snapshot)
        throw RpcError{-32001, "Unable to pin the project query for structure-method collection."};
    const auto selected_type = ProjectSourceMaterializationQueryProvider{snapshot}.data_type(type_id);
    if (!selected_type || selected_type->kind != core::DataTypeKind::structure)
        throw RpcError{-32602, "The selected type is not a structure."};
    const source_materialization::ProjectGeneratedArtifactProvider generated_artifacts{
        context_.project_state.descriptor.rootPath};

    mark_stage("validate_destination");
    std::optional<core::SourceMaterializationStructureMethodFilePaths> explicit_file_paths;
    if (const auto* requested_path = params.find("relativePath"); requested_path != nullptr) {
        if (!requested_path->is_string())
            throw RpcError{-32602, "The structure-method destination must be a generated header path."};
        const auto path_plan = context_.materialization_service->structure_method_file_paths(
            *selected_type, requested_path->string());
        if (!path_plan)
            throw RpcError{-32602, "Unable to resolve structure-method source paths: " + path_plan.error().message};
        explicit_file_paths = *path_plan;
        const auto destination_exists =
            generated_artifacts.regular_file_exists(explicit_file_paths->header_relative_path);
        if (!destination_exists)
            throw RpcError{-32602, "Unable to verify the structure-method destination under recode/: " +
                                       destination_exists.error().message};
        grouping_span.attribute("recode.source.structure_methods.destination_path_bytes",
                                static_cast<std::int64_t>(requested_path->string().size()));
    }

    std::optional<core::SourceDependencyCoverage> observed_type_use_coverage;
    const auto coverage_name = [](core::SourceDependencyCoverage coverage) -> std::string_view {
        switch (coverage) {
            case core::SourceDependencyCoverage::complete:
                return "complete";
            case core::SourceDependencyCoverage::partial:
                return "partial";
            case core::SourceDependencyCoverage::unknown:
                return "unknown";
        }
        return "unknown";
    };
    constexpr std::size_t maximum_type_use_candidate_count{10'000U};
    mark_stage("discover_type_use_candidates");
    auto captured_candidates = ProjectSourceMaterializationQueryProvider{snapshot, context_.project_state.facade}
                                   .load_structure_method_candidates(type_id, maximum_type_use_candidate_count);
    if (!captured_candidates)
        throw RpcError{-32001, "Unable to capture bounded structure-method candidates: " +
                                   captured_candidates.error().message};
    observed_type_use_coverage = captured_candidates->coverage;
    grouping_span.attribute("recode.source.structure_methods.indexed_revision",
                            static_cast<std::int64_t>(captured_candidates->indexed_revision));
    grouping_span.attribute("recode.source.structure_methods.project_revision",
                            static_cast<std::int64_t>(ProjectSourceMaterializationQueryProvider{snapshot}.current_revision().value));
    grouping_span.attribute("recode.source.structure_methods.index_coverage",
                            coverage_name(captured_candidates->coverage));
    grouping_span.attribute("recode.source.structure_methods.type_use_candidate_count",
                            static_cast<std::int64_t>(captured_candidates->dependency_candidate_count));

    mark_stage("load_candidate_signatures");
    auto candidate_functions = std::move(captured_candidates->functions);
    auto candidate_parameter_types = std::move(captured_candidates->first_parameter_types);
    mark_stage("resolve_pointer_parameter_types");
    const auto matching_candidate_indices = context_.materialization_service->select_structure_method_candidates(
        core::SourceMaterializationStructureMethodSelectionRequest{
            .structure_type_id = type_id,
            .candidate_functions = candidate_functions,
            .candidate_parameter_types = candidate_parameter_types,
        });
    if (!matching_candidate_indices)
        throw RpcError{-32001, "Unable to select structure methods: " + matching_candidate_indices.error().message};
    if (matching_candidate_indices->size() > 9'000U)
        throw RpcError{-32602,
                       "Collecting more than 9000 functions in one synchronous source update is not supported."};
    std::vector<core::FunctionSnapshot> matching_functions;
    matching_functions.reserve(matching_candidate_indices->size());
    mark_stage("load_matching_function_sources");
    for (const auto index : *matching_candidate_indices)
        matching_functions.push_back(std::move(candidate_functions[index]));
    candidate_functions = {};
    candidate_parameter_types = {};
    std::ranges::sort(matching_functions, {}, [](const auto& function) { return function.key.entity.value(); });
    const auto candidate_function_count = matching_functions.size();
    std::size_t skipped_function_count{};
    std::vector<core::FunctionSnapshot> source_ready_functions;
    source_ready_functions.reserve(matching_functions.size());
    // The operation already caps selected methods at 9,000. Retain only shared handles here; source bytes are
    // not copied until the bounded grouped materialization builds its output.
    std::map<std::string, source::GeneratedArtifactHandle, std::less<>> prepared_function_artifacts;
    mark_stage("filter_native_source_candidates");
    for (const auto& function : matching_functions) {
        // A grouped header must contain compilable declarations. Do not let one not-yet-decompiled candidate
        // abort the whole operation after some of its ownership metadata has already moved.
        const auto artifact = generated_function_artifact(function, nullptr, nullptr, snapshot, nullptr, false);
        if (artifact && !artifact->source.empty()) {
            source_ready_functions.push_back(function);
            // Keep the already validated immutable artifact through type relocation. Relocating the type can
            // invalidate its durable source row before the grouped implementation is published.
            prepared_function_artifacts.emplace(function.key.entity.value(), artifact);
        } else {
            ++skipped_function_count;
        }
    }
    matching_functions = std::move(source_ready_functions);
    grouping_span.attribute("recode.source.structure_methods.candidate_function_count",
                            static_cast<std::int64_t>(candidate_function_count));
    grouping_span.attribute("recode.source.structure_methods.source_ready_function_count",
                            static_cast<std::int64_t>(matching_functions.size()));
    grouping_span.attribute("recode.source.structure_methods.skipped_function_count",
                            static_cast<std::int64_t>(skipped_function_count));
    if (!explicit_file_paths) {
        const auto path_plan = context_.materialization_service->structure_method_file_paths(*selected_type);
        if (!path_plan)
            throw RpcError{-32602, "Unable to resolve structure-method source paths: " + path_plan.error().message};
        explicit_file_paths = *path_plan;
    }
    const auto& header_path = explicit_file_paths->header_relative_path;
    const auto& implementation_path = explicit_file_paths->implementation_relative_path;

    mark_stage("resolve_destination_layouts");
    const auto current_type_owner = ProjectSourceMaterializationQueryProvider{snapshot}.generated_source_file_for_member(
        core::GeneratedSourceEntityKind::data_type, type_id, core::GeneratedSourceEntityRole::declaration);
    if (!current_type_owner)
        throw RpcError{-32001,
                       "Unable to resolve the current structure header: " + current_type_owner.error().message};
    std::string current_type_path;
    if (current_type_owner->has_value()) {
        current_type_path = current_type_owner->value().relative_path;
    }

    const auto load_or_create_target = [&](std::string_view relative_path, core::GeneratedSourceFileKind kind,
                                           bool* was_present) {
        const auto existing = ProjectSourceMaterializationQueryProvider{snapshot}.generated_source_file_by_path(relative_path);
        if (!existing)
            throw RpcError{-32001, "Unable to resolve structure-method target file: " + existing.error().message};
        if (existing->has_value()) {
            if (was_present != nullptr)
                *was_present = true;
            auto file = existing->value();
            if (file.kind != kind)
                throw RpcError{-32602, "A structure-method target path is already owned by another file role."};
            if (std::ranges::any_of(file.members, [&](const auto& member) {
                    return member.role != (kind == core::GeneratedSourceFileKind::header
                                               ? core::GeneratedSourceEntityRole::declaration
                                               : core::GeneratedSourceEntityRole::definition);
                }))
                throw RpcError{-32602, "A structure-method target contains an incompatible entity role."};
            return file;
        }
        const auto exists = generated_artifacts.regular_file_exists(relative_path);
        if (!exists)
            throw RpcError{-32001, "Unable to inspect structure-method target path: " + exists.error().message};
        if (*exists && !(kind == core::GeneratedSourceFileKind::header && relative_path == current_type_path))
            throw RpcError{-32602, "The structure-method target path exists but is not a managed generated file."};
        core::GeneratedSourceFile file;
        file.id = "generated-source:" + std::string{relative_path};
        file.relative_path = relative_path;
        file.kind = kind;
        file.group_by_namespace = true;
        return file;
    };
    auto target_header = load_or_create_target(header_path, core::GeneratedSourceFileKind::header, nullptr);
    bool target_implementation_existed{};
    auto target_implementation = load_or_create_target(
        implementation_path, core::GeneratedSourceFileKind::implementation, &target_implementation_existed);
    target_header.order_mode = core::GeneratedSourceOrderMode::automatic;
    target_header.group_by_namespace = true;
    target_implementation.order_mode = core::GeneratedSourceOrderMode::automatic;
    target_implementation.group_by_namespace = true;

    const auto selected_members_result = context_.materialization_service->structure_method_members(
        core::SourceMaterializationStructureMethodMemberRequest{
            .structure_type_id = type_id,
            .functions = matching_functions,
        });
    if (!selected_members_result)
        throw RpcError{-32602, "Unable to prepare structure-method file members: " +
                                   selected_members_result.error().message};
    const auto& selected_members = *selected_members_result;
    // Artifacts are prepared before ownership moves so they survive type-cache invalidation. Capture the old
    // declaration owners now; the grouped implementation will emit the new shared header as its dependency.
    // Verify all declarations can be rendered before moving the type or changing any generated-file ownership.
    // Otherwise an unavailable native artifact could leave a half-applied grouping operation behind.
    const auto preflight_plan = context_.materialization_service->plan_structure_method_files(
        core::SourceMaterializationStructureMethodFilePlanRequest{
            .structure_type_id = type_id,
            .selected_members = selected_members,
            .selected_function_count = matching_functions.size(),
            .target_header = target_header,
            .target_implementation = target_implementation,
            .current_type_header_path = current_type_path,
            .target_implementation_existed = target_implementation_existed,
        });
    if (!preflight_plan)
        throw RpcError{-32602, "Unable to preflight structure-method files: " + preflight_plan.error().message};
    mark_stage("preflight_shared_header");
    static_cast<void>(materialize_generated_source_header_file(preflight_plan->preflight_header, std::nullopt, {}, false));

    // Move the structure through the common generated-file location path first so the old member assignment is
    // removed and dependent files switch to the new include before the shared file is reloaded below.
    mark_stage("move_structure_header");
    const JsonValue type_location_changes = generated_source_entity_location_set(
        object({{"entityKind", "type"},
                {"entityId", type_id},
                {"role", "declaration"},
                {"relativePath", header_path}}),
        true);
    const auto relocated_query = context_.project_state.facade->query();
    mark_stage("reload_after_structure_move");
    snapshot = relocated_query ? relocated_query->pinned_snapshot() : nullptr;
    if (!snapshot)
        throw RpcError{-32001, "Unable to reload project records after moving the structure header."};
    const auto relocated_header = ProjectSourceMaterializationQueryProvider{snapshot}.generated_source_file_by_path(header_path);
    if (!relocated_header || !relocated_header->has_value())
        throw RpcError{-32001, "The structure was not assigned to its shared generated header."};
    target_header = relocated_header->value();
    target_header.order_mode = core::GeneratedSourceOrderMode::automatic;
    target_header.group_by_namespace = true;
    const auto relocated_implementation = ProjectSourceMaterializationQueryProvider{snapshot}.generated_source_file_by_path(implementation_path);
    if (!relocated_implementation)
        throw RpcError{-32001, "Unable to reload the structure-method implementation file."};
    if (relocated_implementation->has_value()) {
        target_implementation = relocated_implementation->value();
        target_implementation.order_mode = core::GeneratedSourceOrderMode::automatic;
        target_implementation.group_by_namespace = true;
    }

    mark_stage("resolve_member_owners");
    const auto ownership_capture = ProjectSourceMaterializationQueryProvider{snapshot}
                                       .capture_structure_method_file_owners(selected_members, target_header.id,
                                                                            target_implementation.id);
    if (!ownership_capture)
        throw RpcError{-32001, "Unable to capture current structure-method file owners: " +
                                   ownership_capture.error().message};
    std::map<std::string, core::GeneratedSourceFile, std::less<>> old_files_by_id;
    for (const auto& file : ownership_capture->existing_files)
        old_files_by_id.emplace(file.id, file);
    mark_stage("load_affected_file_layouts");
    const auto ownership_plan = context_.materialization_service->plan_structure_method_files(
        core::SourceMaterializationStructureMethodFilePlanRequest{
            .structure_type_id = type_id,
            .selected_members = selected_members,
            .selected_function_count = matching_functions.size(),
            .target_header = target_header,
            .target_implementation = target_implementation,
            .member_owners = ownership_capture->member_owners,
            .existing_files = ownership_capture->existing_files,
            .current_type_header_path = current_type_path,
            .target_implementation_existed = target_implementation_existed,
        });
    if (!ownership_plan)
        throw RpcError{-32602, "Unable to plan structure-method ownership: " + ownership_plan.error().message};
    auto superseded_function_header_paths = ownership_plan->superseded_function_header_paths;
    if (!current_type_path.empty() && current_type_path != header_path)
        superseded_function_header_paths.emplace(current_type_path);
    auto files_to_upsert = ownership_plan->files_to_upsert;
    const auto& files_to_remove = ownership_plan->file_ids_to_remove;
    const bool publish_implementation = ownership_plan->publish_implementation;
    std::unique_lock publication_lock{context_.source_publication_mutex, std::defer_lock};
    mark_stage("commit_file_ownership");
    publication_lock.lock();
    const auto current_query = context_.project_state.facade->query();
    if (!current_query || ProjectSourceMaterializationQueryProvider{current_query}.current_revision().value != ProjectSourceMaterializationQueryProvider{snapshot}.current_revision().value)
        throw RpcError{-32001, "The structure-method file layout changed during collection; retry the operation."};
    const auto committed = context_.project_state.facade->mutate_generated_source_files(
        std::move(files_to_upsert), files_to_remove, ProjectSourceMaterializationQueryProvider{snapshot}.current_revision());
    if (!committed)
        throw RpcError{-32001, "Unable to assign the collected structure methods: " + committed.error().message};

    const auto updated_query = context_.project_state.facade->query();
    mark_stage("verify_committed_layouts");
    const auto updated_header = ProjectSourceMaterializationQueryProvider{updated_query}.generated_source_file(target_header.id);
    const auto updated_implementation = ProjectSourceMaterializationQueryProvider{updated_query}.generated_source_file(target_implementation.id);
    if (!updated_header || !updated_header->has_value() || !updated_implementation ||
        updated_implementation->has_value() != publish_implementation)
        throw RpcError{-32001, "The collected structure-method file assignments were not projected."};

    ArtifactChangeSet changes;
    const auto append_unique = [](std::vector<std::string>& destination, std::string_view path) {
        if (std::ranges::find(destination, path) == destination.end())
            destination.emplace_back(path);
    };
    const auto merge_type_paths = [&](std::string_view key, std::vector<std::string>& destination) {
        const auto* paths = type_location_changes.find(key);
        if (paths == nullptr || !paths->is_array())
            return;
        for (const auto& path : paths->array())
            if (path.is_string())
                append_unique(destination, path.string());
    };
    merge_type_paths("changedFiles", changes.changed_files);
    merge_type_paths("removedFiles", changes.removed_files);
    merge_type_paths("invalidatedFiles", changes.invalidated_files);
    mark_stage("publish_grouped_files");
    publish_function_file_layout(updated_header->value());
    append_unique(changes.changed_files, header_path);
    append_unique(changes.invalidated_files, header_path);
    if (publish_implementation) {
        publish_function_file_layout(updated_implementation->value(), std::nullopt, {},
                                     &prepared_function_artifacts, true,
                                     &superseded_function_header_paths);
        append_unique(changes.changed_files, implementation_path);
        append_unique(changes.invalidated_files, implementation_path);
    } else if (target_implementation_existed) {
        append_unique(changes.invalidated_files, implementation_path);
        const auto removed = generated_artifacts.remove(implementation_path);
        if (!removed)
            throw RpcError{-32001, "Unable to remove the stale structure-method implementation: " +
                                       removed.error().message};
        if (*removed)
            append_unique(changes.removed_files, implementation_path);
    }
    for (const auto& [id, file] : old_files_by_id) {
        static_cast<void>(id);
        if (file.members.empty())
            continue;
        publish_function_file_layout(file);
        append_unique(changes.changed_files, file.relative_path);
        append_unique(changes.invalidated_files, file.relative_path);
    }
    for (const auto& id : files_to_remove) {
        const auto retired =
            std::ranges::find_if(old_files_by_id, [&](const auto& entry) { return entry.second.id == id; });
        if (retired == old_files_by_id.end())
            continue;
        const auto removed = generated_artifacts.remove(retired->second.relative_path);
        if (!removed)
            throw RpcError{-32001, "Unable to remove a stale structure-method source file: " +
                                       removed.error().message};
        if (*removed) {
            append_unique(changes.removed_files, retired->second.relative_path);
            append_unique(changes.invalidated_files, retired->second.relative_path);
        }
    }
    changes.source_version = source_version();
    changes.revision = changes.source_version;
    auto result = changes.to_json().object();
    result.emplace("entityId", type_id);
    result.emplace("functionCount", static_cast<std::int64_t>(matching_functions.size()));
    result.emplace("candidateFunctionCount", static_cast<std::int64_t>(candidate_function_count));
    result.emplace("skippedFunctionCount", static_cast<std::int64_t>(skipped_function_count));
    result.emplace("indexCoverage", std::string{coverage_name(*observed_type_use_coverage)});
    return JsonValue{std::move(result)};
}

} // namespace recode::runtime::rpc::service
