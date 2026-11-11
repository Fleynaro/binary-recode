module recode.runtime.rpc.service.backend_source_rpc;

import std;

namespace recode::runtime::rpc::service {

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
    const auto selected_type = snapshot->data_type(type_id);
    if (!selected_type || selected_type->kind != core::DataTypeKind::structure)
        throw RpcError{-32602, "The selected type is not a structure."};

    mark_stage("validate_destination");
    std::optional<std::filesystem::path> requested_header_relative;
    if (const auto* requested_path = params.find("relativePath"); requested_path != nullptr) {
        if (!requested_path->is_string())
            throw RpcError{-32602, "The structure-method destination must be a generated header path."};
        auto path_text = requested_path->string();
        // Reject rooted and parent-relative paths before any index traversal so the write stays under recode/.
        if (path_text.empty() || path_text.size() > 4096U || path_text.find('\0') != std::string::npos ||
            path_text.find(':') != std::string::npos)
            throw RpcError{-32602, "The structure-method destination must be a relative path under recode/."};
        for (auto& character : path_text)
            if (character == '\\')
                character = '/';
        const std::filesystem::path candidate{path_text};
        if (candidate.is_absolute() || candidate.has_root_name() || candidate.has_root_directory() ||
            candidate.extension() != ".h")
            throw RpcError{-32602, "The structure-method destination must be a relative `.h` header path."};
        std::size_t component_count{};
        for (const auto& component : candidate) {
            if (++component_count > 128U)
                throw RpcError{-32602, "The structure-method destination cannot exceed 128 path components."};
            if (component == "." || component == "..")
                throw RpcError{-32602, "The structure-method destination cannot traverse outside recode/."};
        }
        // Lexical checks alone do not stop an existing symlink below recode/ from redirecting publication
        // outside the generated tree. Resolve the existing path prefix before any ownership mutation.
        const auto generated_root_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
        std::error_code canonical_error;
        const auto canonical_generated_root = std::filesystem::weakly_canonical(generated_root_path, canonical_error);
        if (canonical_error)
            throw RpcError{-32602, "Unable to verify the generated recode/ destination root."};
        canonical_error.clear();
        const auto canonical_candidate =
            std::filesystem::weakly_canonical(generated_root_path / candidate, canonical_error);
        if (canonical_error)
            throw RpcError{-32602, "Unable to verify the structure-method destination under recode/."};
        const auto canonical_relative = canonical_candidate.lexically_relative(canonical_generated_root);
        if (canonical_relative.empty() || canonical_relative.is_absolute() ||
            canonical_relative.begin() == canonical_relative.end() || *canonical_relative.begin() == "..")
            throw RpcError{-32602, "The structure-method destination must remain inside recode/."};
        requested_header_relative = candidate.lexically_normal();
        grouping_span.attribute("recode.source.structure_methods.destination_path_bytes",
                                static_cast<std::int64_t>(path_text.size()));
    }

    std::vector<std::string> function_ids;
    std::optional<std::string> after_function_id;
    std::optional<decompilation_index::DependencyCoverage> observed_type_use_coverage;
    const auto coverage_name = [](decompilation_index::DependencyCoverage coverage) -> std::string_view {
        switch (coverage) {
            case decompilation_index::DependencyCoverage::complete:
                return "complete";
            case decompilation_index::DependencyCoverage::partial:
                return "partial";
            case decompilation_index::DependencyCoverage::unknown:
                return "unknown";
        }
        return "unknown";
    };
    constexpr std::uint32_t dependency_page_size{500U};
    constexpr std::size_t maximum_type_use_candidate_count{10'000U};
    mark_stage("discover_type_use_candidates");
    do {
        const auto page = context_.project_state.facade->dependent_functions(
            {decompilation_index::DependencyEntityKind::data_type, type_id, {}},
            after_function_id.value_or(std::string{}), dependency_page_size);
        if (!page)
            throw RpcError{-32001, "Unable to search the decompilation type-use index: " + page.error().message};
        if (page->indexed_revision != snapshot->current_revision().value)
            throw RpcError{
                -32001, std::format("Function type-use index is at revision {} but the project is at revision {}. "
                                    "Retry after the current dependency-index update completes.",
                                    page->indexed_revision, snapshot->current_revision().value)};
        if (observed_type_use_coverage && *observed_type_use_coverage != page->coverage)
            throw RpcError{-32001,
                           "Function type-use index coverage changed during collection; retry the operation."};
        observed_type_use_coverage = page->coverage;
        grouping_span.attribute("recode.source.structure_methods.indexed_revision",
                                static_cast<std::int64_t>(page->indexed_revision));
        grouping_span.attribute("recode.source.structure_methods.project_revision",
                                static_cast<std::int64_t>(snapshot->current_revision().value));
        grouping_span.attribute("recode.source.structure_methods.index_coverage", coverage_name(page->coverage));
        if (page->function_identities.size() > maximum_type_use_candidate_count - function_ids.size())
            throw RpcError{-32001, "Structure-method collection exceeds its 10000 type-use candidate limit; "
                                   "no ownership changes were made."};
        function_ids.insert(function_ids.end(), page->function_identities.begin(), page->function_identities.end());
        after_function_id = page->next_cursor;
    } while (after_function_id.has_value());
    grouping_span.attribute("recode.source.structure_methods.type_use_candidate_count",
                            static_cast<std::int64_t>(function_ids.size()));

    std::unordered_set<std::string> unique_first_parameter_type_ids;
    unique_first_parameter_type_ids.reserve(function_ids.size());
    constexpr auto function_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
    mark_stage("load_candidate_signatures");
    std::vector<core::FunctionSnapshot> candidate_functions;
    candidate_functions.reserve(function_ids.size());
    for (std::size_t offset{}; offset < function_ids.size(); offset += function_batch_size) {
        const auto count = std::min(function_batch_size, function_ids.size() - offset);
        const auto functions = snapshot->function_snapshots_by_identity(
            std::span<const std::string>{function_ids}.subspan(offset, count));
        if (!functions)
            throw RpcError{-32001, "Unable to inspect indexed functions: " + functions.error().message};
        candidate_functions.insert(candidate_functions.end(), functions->begin(), functions->end());
        for (const auto& function : *functions)
            if (function.signature && !function.signature->parameters.empty()) {
                const auto& first_parameter_type = function.signature->parameters.front().type.value();
                if (!first_parameter_type.empty())
                    unique_first_parameter_type_ids.emplace(first_parameter_type);
            }
    }
    std::vector<std::string> unique_type_id_batch;
    unique_type_id_batch.reserve(unique_first_parameter_type_ids.size());
    for (const auto& id : unique_first_parameter_type_ids)
        unique_type_id_batch.push_back(id);
    std::vector<core::DataTypeDescriptor> candidate_parameter_types;
    candidate_parameter_types.reserve(unique_type_id_batch.size());
    constexpr auto type_descriptor_batch_size = core::contracts::maximum_project_model_type_descriptor_lookup_count;
    mark_stage("resolve_pointer_parameter_types");
    for (std::size_t offset{}; offset < unique_type_id_batch.size(); offset += type_descriptor_batch_size) {
        const auto count = std::min(type_descriptor_batch_size, unique_type_id_batch.size() - offset);
        const auto types = snapshot->data_types_by_identity_checked(
            std::span<const std::string>{unique_type_id_batch}.subspan(offset, count));
        if (!types)
            throw RpcError{-32001, "Unable to inspect indexed first-parameter types: " + types.error().message};
        candidate_parameter_types.insert(candidate_parameter_types.end(), types->begin(), types->end());
    }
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
    std::string explicit_header_path;
    std::optional<std::string_view> validated_header_path;
    if (requested_header_relative) {
        explicit_header_path = requested_header_relative->generic_string();
        validated_header_path = explicit_header_path;
    }
    const auto selected_file_paths = context_.materialization_service->structure_method_file_paths(
        *selected_type, validated_header_path);
    if (!selected_file_paths)
        throw RpcError{-32602, "Unable to resolve structure-method source paths: " +
                                   selected_file_paths.error().message};
    const auto& header_path = selected_file_paths->header_relative_path;
    const auto& implementation_path = selected_file_paths->implementation_relative_path;

    mark_stage("resolve_destination_layouts");
    const auto current_type_owner = snapshot->generated_source_file_for_member(
        core::GeneratedSourceEntityKind::data_type, type_id, core::GeneratedSourceEntityRole::declaration);
    if (!current_type_owner)
        throw RpcError{-32001,
                       "Unable to resolve the current structure header: " + current_type_owner.error().message};
    std::string current_type_path;
    if (current_type_owner->has_value()) {
        current_type_path = current_type_owner->value().relative_path;
    } else if (!selected_type->file_id.empty()) {
        const auto legacy_owner = snapshot->data_type_file(selected_type->file_id);
        if (!legacy_owner)
            throw RpcError{-32001, "Unable to resolve the current legacy structure header: " +
                                       legacy_owner.error().message};
        if (legacy_owner->has_value())
            current_type_path = legacy_owner->value().relative_path;
    }

    const auto load_or_create_target = [&](std::string_view relative_path, core::GeneratedSourceFileKind kind,
                                           bool* was_present) {
        const auto existing = snapshot->generated_source_file_by_path(relative_path);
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
        const auto absolute = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                              std::filesystem::path{relative_path};
        std::error_code status_error;
        const bool exists = std::filesystem::is_regular_file(absolute, status_error);
        if (status_error == std::errc::no_such_file_or_directory)
            status_error.clear();
        if (status_error)
            throw RpcError{-32001, "Unable to inspect structure-method target path: " + status_error.message()};
        if (exists && !(kind == core::GeneratedSourceFileKind::header && relative_path == current_type_path))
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
    static_cast<void>(publish_mixed_header_file_layout(preflight_plan->preflight_header, std::nullopt, {}, false));

    // Move the structure through the common type-location path first so old ownership is removed and dependent
    // headers switch to the new include. Legacy type-file bindings at this same path are promoted directly into
    // the generic file-membership projection before the shared header is reloaded below.
    mark_stage("move_structure_header");
    JsonValue type_location_changes{ArtifactChangeSet{}.to_json()};
    if (current_type_path != header_path) {
        type_location_changes = generated_source_entity_location_set(object({{"entityKind", "type"},
                                                                             {"entityId", type_id},
                                                                             {"role", "declaration"},
                                                                             {"relativePath", header_path}}),
                                                                     true);
    } else if (!current_type_owner->has_value()) {
        type_location_changes = type_rpc_service().type_update(
            object({{"typeId", type_id},
                    {"relativePath", header_path},
                    {"expectedRevision", static_cast<std::int64_t>(selected_type->revision)}}),
            false, false, true, false);
    }
    const auto relocated_query = context_.project_state.facade->query();
    mark_stage("reload_after_structure_move");
    snapshot = relocated_query ? relocated_query->pinned_snapshot() : nullptr;
    if (!snapshot)
        throw RpcError{-32001, "Unable to reload project records after moving the structure header."};
    const auto relocated_header = snapshot->generated_source_file_by_path(header_path);
    if (!relocated_header || !relocated_header->has_value())
        throw RpcError{-32001, "The structure was not assigned to its shared generated header."};
    target_header = relocated_header->value();
    target_header.order_mode = core::GeneratedSourceOrderMode::automatic;
    target_header.group_by_namespace = true;
    const auto relocated_implementation = snapshot->generated_source_file_by_path(implementation_path);
    if (!relocated_implementation)
        throw RpcError{-32001, "Unable to reload the structure-method implementation file."};
    if (relocated_implementation->has_value()) {
        target_implementation = relocated_implementation->value();
        target_implementation.order_mode = core::GeneratedSourceOrderMode::automatic;
        target_implementation.group_by_namespace = true;
    }

    std::vector<core::SourceMaterializationGeneratedSourceMemberOwner> owners_by_member;
    owners_by_member.reserve(selected_members.size());
    std::set<std::string, std::less<>> old_file_ids;
    constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
    mark_stage("resolve_member_owners");
    for (std::size_t offset{}; offset < selected_members.size(); offset += owner_batch_size) {
        const auto count = std::min(owner_batch_size, selected_members.size() - offset);
        const auto owners = snapshot->generated_source_member_owners(
            std::span<const core::GeneratedSourceFileMember>{selected_members}.subspan(offset, count));
        if (!owners)
            throw RpcError{-32001, "Unable to resolve current structure-method owners: " + owners.error().message};
        for (const auto& owner : *owners) {
            owners_by_member.push_back({owner.member, owner.file_id, owner.relative_path});
            if (owner.file_id != target_header.id && owner.file_id != target_implementation.id)
                old_file_ids.emplace(owner.file_id);
        }
    }

    std::vector<std::string> old_file_id_batch;
    old_file_id_batch.reserve(old_file_ids.size());
    for (const auto& id : old_file_ids)
        old_file_id_batch.push_back(id);
    std::map<std::string, core::GeneratedSourceFile, std::less<>> old_files_by_id;
    mark_stage("load_affected_file_layouts");
    for (std::size_t offset{}; offset < old_file_id_batch.size();
         offset += core::contracts::maximum_generated_source_file_identity_batch_size) {
        const auto count = std::min(core::contracts::maximum_generated_source_file_identity_batch_size,
                                    old_file_id_batch.size() - offset);
        const auto files = snapshot->generated_source_files_by_identity(
            std::span<const std::string>{old_file_id_batch}.subspan(offset, count));
        if (!files)
            throw RpcError{-32001, "Unable to load current structure-method files: " + files.error().message};
        for (const auto& file : *files)
            old_files_by_id.emplace(file.id, file);
    }
    std::vector<core::GeneratedSourceFile> existing_file_layouts;
    existing_file_layouts.reserve(old_files_by_id.size());
    for (const auto& [id, file] : old_files_by_id) {
        static_cast<void>(id);
        existing_file_layouts.push_back(file);
    }
    const auto ownership_plan = context_.materialization_service->plan_structure_method_files(
        core::SourceMaterializationStructureMethodFilePlanRequest{
            .structure_type_id = type_id,
            .selected_members = selected_members,
            .selected_function_count = matching_functions.size(),
            .target_header = target_header,
            .target_implementation = target_implementation,
            .member_owners = owners_by_member,
            .existing_files = existing_file_layouts,
            .current_type_header_path = current_type_path,
            .target_implementation_existed = target_implementation_existed,
        });
    if (!ownership_plan)
        throw RpcError{-32602, "Unable to plan structure-method ownership: " + ownership_plan.error().message};
    auto superseded_function_header_paths = ownership_plan->superseded_function_header_paths;
    auto files_to_upsert = ownership_plan->files_to_upsert;
    const auto& files_to_remove = ownership_plan->file_ids_to_remove;
    const bool publish_implementation = ownership_plan->publish_implementation;
    std::unique_lock publication_lock{context_.source_publication_mutex, std::defer_lock};
    mark_stage("commit_file_ownership");
    publication_lock.lock();
    const auto current_query = context_.project_state.facade->query();
    if (!current_query || current_query->current_revision().value != snapshot->current_revision().value)
        throw RpcError{-32001, "The structure-method file layout changed during collection; retry the operation."};
    const auto committed = context_.project_state.facade->mutate_generated_source_files(
        std::move(files_to_upsert), files_to_remove, snapshot->current_revision());
    if (!committed)
        throw RpcError{-32001, "Unable to assign the collected structure methods: " + committed.error().message};

    const auto updated_query = context_.project_state.facade->query();
    mark_stage("verify_committed_layouts");
    const auto updated_header = updated_query->generated_source_file(target_header.id);
    const auto updated_implementation = updated_query->generated_source_file(target_implementation.id);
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
        const auto stale_implementation_path =
            std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / implementation_path;
        append_unique(changes.invalidated_files, implementation_path);
        if (source::GeneratedSourceRepository::remove_generated_file(stale_implementation_path))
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
        const auto old_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                              std::filesystem::path{retired->second.relative_path};
        if (source::GeneratedSourceRepository::remove_generated_file(old_path)) {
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
