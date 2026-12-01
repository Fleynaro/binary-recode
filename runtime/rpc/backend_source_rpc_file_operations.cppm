module recode.runtime.rpc.service.backend_source_rpc;

import recode.runtime.source_materialization.providers;
import std;

namespace recode::runtime::rpc::service {

using recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider;
using recode::runtime::source_materialization::ProjectGeneratedArtifactProvider;

[[noreturn]] static void throw_generated_artifact_error(std::string_view operation, const core::Error& error) {
    const auto rpc_code = error.code == core::DiagnosticCode::invalid_argument ? -32602 : -32001;
    throw RpcError{rpc_code, std::string{operation} + ": " + error.message};
}

[[nodiscard]] static bool generated_artifact_exists(const ProjectGeneratedArtifactProvider& provider,
                                                    std::string_view relative_path,
                                                    std::string_view operation) {
    const auto exists = provider.regular_file_exists(relative_path);
    if (!exists)
        throw_generated_artifact_error(operation, exists.error());
    return *exists;
}

[[nodiscard]] static bool remove_generated_artifact(const ProjectGeneratedArtifactProvider& provider,
                                                    std::string_view relative_path,
                                                    std::string_view operation) {
    const auto removed = provider.remove(relative_path);
    if (!removed)
        throw_generated_artifact_error(operation, removed.error());
    return *removed;
}

struct GeneratedSourceMemberMove final {
    std::uint64_t revision{};
    std::optional<core::GeneratedSourceFile> previous_file;
    core::GeneratedSourceFile target_file;
    bool changed{};
};

/// Moves one role between the shared physical-file records used by every source entity kind.
/// Unrelated project revisions can race this write while background analysis is publishing artifacts, so refresh the
/// bounded source snapshot and retry that expected optimistic conflict before surfacing it.
[[nodiscard]] static GeneratedSourceMemberMove move_generated_source_member(
    const std::shared_ptr<api::ProjectFacade>& facade,
    const std::shared_ptr<const core::contracts::IProjectQuery>& query,
    const std::filesystem::path& generated_root, core::GeneratedSourceFileMember member,
    std::string relative_path, core::GeneratedSourceFileKind file_kind,
    bool preserve_empty_previous_file = false) {
    if (!facade || !query)
        throw RpcError{-32001, "A project query is required to move generated source ownership."};
    constexpr std::size_t maximum_revision_conflict_retries{40U};
    const auto retry_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{1};
    for (std::size_t attempt{};; ++attempt) {
        const auto live_query = facade->query();
        const auto current_query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!current_query)
            throw RpcError{-32001, "Unable to refresh the generated source ownership snapshot."};
        const ProjectSourceMaterializationQueryProvider project_provider{current_query};

        const auto owner = project_provider.generated_source_file_for_member(member.entity_kind, member.entity_id,
                                                                             member.role);
        if (!owner)
            throw RpcError{-32001, "Unable to resolve generated source member ownership: " + owner.error().message};
        std::optional<core::GeneratedSourceFile> previous;
        if (owner->has_value())
            previous = owner->value();

        const auto path_owner = project_provider.generated_source_file_by_path(relative_path);
        if (!path_owner)
            throw RpcError{-32001, "Unable to resolve generated source target path: " + path_owner.error().message};
        core::GeneratedSourceFile target;
        if (path_owner->has_value()) {
            target = path_owner->value();
        } else {
            const ProjectGeneratedArtifactProvider artifact_provider{generated_root.parent_path()};
            if (generated_artifact_exists(artifact_provider, relative_path,
                                          "Unable to inspect the generated source target path"))
                throw RpcError{-32602, "The generated source target path is occupied by an unregistered file."};
            target.id = "generated-source:" + relative_path;
            target.relative_path = relative_path;
            target.kind = file_kind;
        }
        if (target.kind != file_kind)
            throw RpcError{-32602, "The selected generated source file has an incompatible extension."};
        if (const auto invalid = core::validate_generated_source_file(target))
            throw RpcError{-32602, *invalid};

        const bool already_owned = std::ranges::find(target.members, member) != target.members.end();
        const bool same_file = previous && previous->id == target.id &&
                               previous->relative_path == target.relative_path && already_owned;
        if (same_file)
            return {project_provider.current_revision().value, std::move(previous), std::move(target), false};

        std::vector<core::GeneratedSourceFile> upserts;
        std::vector<std::string> removals;
        if (previous && previous->id != target.id) {
            std::erase(previous->members, member);
            if (previous->members.empty() && !preserve_empty_previous_file)
                removals.push_back(previous->id);
            else
                upserts.push_back(*previous);
        }
        if (!already_owned)
            target.members.push_back(member);
        upserts.push_back(target);
        const auto committed = facade->mutate_generated_source_files(std::move(upserts), std::move(removals),
                                                                      project_provider.current_revision());
        if (committed)
            return {committed->value, std::move(previous), std::move(target), true};

        const auto& error = committed.error();
        const bool revision_changed = error.code == core::DiagnosticCode::conflict &&
                                      error.message.find("Project revision changed before commit") !=
                                          std::string::npos;
        if (!revision_changed || attempt >= maximum_revision_conflict_retries ||
            std::chrono::steady_clock::now() >= retry_deadline)
            throw RpcError{-32001, "Unable to move generated source member: " + error.message};
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
}

[[nodiscard]] JsonValue BackendSourceRpcService::deferred_source_tree(std::size_t type_count) {
    telemetry::Span span{"source.workspace_tree.defer_large_project", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    const auto project_id = context_.project_state.descriptor.id;
    const auto project_root = std::filesystem::path{context_.project_state.descriptor.rootPath};
    const auto generated_root = project_root / "recode";
    const ProjectGeneratedArtifactProvider artifact_provider{project_root};
    for (const auto directory : {"types", "functions", "globals"}) {
        const auto ensured = artifact_provider.ensure_directory(directory);
        if (!ensured) {
            span.fail(ensured.error(), "directory_creation");
            throw_generated_artifact_error("Unable to create generated source root during workspace open",
                                           ensured.error());
        }
    }

    const auto current_source_version = source_version();
    const auto function_count = current_indexed_source_function_count().value_or(0U);
    if (context_.source_state.generation_project_id != project_id) {
        context_.source_state.generation_project_id = project_id;
        context_.source_state.generation_pending = false;
        context_.source_state.generation_complete = false;
        context_.source_state.generation_source_version = current_source_version;
        context_.source_state.generation_completed_functions = 0U;
        context_.source_state.generation_total_functions = function_count;
        context_.source_state.generation_errors.clear();
        context_.source_state.generation_repair_attempts = 0U;
    } else if (context_.source_state.generation_total_functions == 0U && function_count != 0U) {
        // The first migration response may precede dependency-index backfill. Refresh deferred progress on later
        // workspace initialization once the exact indexed count becomes available.
        context_.source_state.generation_total_functions = function_count;
    }
    span.attribute("recode.source.workspace_tree.deferred", true);
    span.attribute("recode.source.workspace_tree.type_count", static_cast<std::int64_t>(type_count));
    span.attribute("recode.source.workspace_tree.function_count", static_cast<std::int64_t>(function_count));
    span.attribute("recode.source.workspace_tree.inventory_entity_rows_read", std::int64_t{0});
    span.result("large_project_inventory_deferred");
    telemetry::log(telemetry::Severity::info, "source",
                   "Deferred large source-tree inventory to keep project initialization bounded",
                   std::array{telemetry::Field{"recode.source.workspace_tree.type_count",
                                               static_cast<std::int64_t>(type_count)},
                              telemetry::Field{"recode.source.workspace_tree.function_count",
                                               static_cast<std::int64_t>(function_count)}});
    return object({{"rootRelativePath", "recode"},
                   {"rootPath", generated_root.generic_string()},
                   {"sourceVersion", static_cast<std::int64_t>(current_source_version)},
                   {"generationPending", context_.source_state.generation_pending},
                   {"generation", source_tree_status()},
                   {"removedFiles", JsonValue::Array{}},
                   {"files", JsonValue::Array{}}});
}

[[nodiscard]] JsonValue BackendSourceRpcService::workspace_initial_source_tree() {
    if (!context_.project_state.facade)
        return source_tree(true);
    const auto query = context_.project_state.facade->query();
    if (!query)
        return source_tree(true);
    const ProjectSourceMaterializationQueryProvider project_provider{query};

    using EnumerationKind = core::contracts::ProjectModelEnumerationKind;
    constexpr std::size_t synchronous_type_limit{4'096U};
    auto page = project_provider.project_model_enumeration_page({EnumerationKind::data_types}, 0U, 1U);
    if (!page) {
        if (page.error().code == core::DiagnosticCode::unsupported ||
            page.error().code == core::DiagnosticCode::resource_unavailable)
            return source_tree(true);
        throw RpcError{-32001, "Unable to inspect the type catalog size: " + page.error().message};
    }
    if (const auto valid = core::contracts::validate_project_model_enumeration_page(
            *page, EnumerationKind::data_types, 0U, 1U);
        !valid)
        throw RpcError{-32001, "Invalid type catalog count: " + valid.error().message};
    if (page->total_count <= synchronous_type_limit) {
        auto functions = project_provider.project_model_enumeration_page({EnumerationKind::functions}, 0U, 1U);
        if (!functions) {
            if (functions.error().code == core::DiagnosticCode::unsupported ||
                functions.error().code == core::DiagnosticCode::resource_unavailable) {
                if (!source::should_defer_workspace_function_inventory(context_.query_state.functions.size()))
                    return source_tree(true);
                functions = std::unexpected(functions.error());
            } else {
                throw RpcError{-32001, "Unable to inspect function inventory: " + functions.error().message};
            }
        } else if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                       *functions, EnumerationKind::functions, 0U, 1U);
                   !valid) {
            throw RpcError{-32001, "Invalid function inventory: " + valid.error().message};
        } else if (!source::should_defer_workspace_function_inventory(functions->total_count)) {
            return source_tree(true);
        }

        telemetry::Span function_inventory_span{"source.workspace_tree.defer_function_inventory",
                                                telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                "source"};
        function_inventory_span.attribute(
            "recode.source.workspace_tree.function_row_count",
            static_cast<std::int64_t>(functions ? functions->total_count : context_.query_state.functions.size()));
        function_inventory_span.attribute(
            "recode.source.workspace_tree.function_inventory_sync_limit",
            static_cast<std::int64_t>(source::synchronous_workspace_function_inventory_limit));
        function_inventory_span.result("function_inventory_omitted");
        return deferred_source_tree(page->total_count);
    }

    return deferred_source_tree(page->total_count);
}

[[nodiscard]] JsonValue BackendSourceRpcService::generated_source_file_search(const JsonValue& params) const {
    if (!context_.project_state.facade)
        throw RpcError{-32001, "No project is open"};
    core::contracts::GeneratedSourceFilePageRequest request;
    if (const auto* prefix = params.find("pathPrefix"); prefix != nullptr) {
        if (!prefix->is_string() || prefix->string().size() > 4096U)
            throw RpcError{-32602, "pathPrefix must be a string no longer than 4096 bytes"};
        request.path_prefix = prefix->string();
    }
    if (const auto* cursor = params.find("afterPath"); cursor != nullptr) {
        if (!cursor->is_string() || cursor->string().size() > 4096U)
            throw RpcError{-32602, "afterPath must be a string no longer than 4096 bytes"};
        request.after_path = cursor->string();
    }
    request.limit = 30U;
    if (const auto* limit = params.find("limit"); limit != nullptr) {
        if (!limit->is_number() || limit->integer() < 1 || limit->integer() > 100)
            throw RpcError{-32602, "limit must be between 1 and 100"};
        request.limit = static_cast<std::size_t>(limit->integer());
    }
    if (const auto* kind = params.find("kind"); kind != nullptr) {
        if (!kind->is_string() || (kind->string() != "header" && kind->string() != "implementation"))
            throw RpcError{-32602, "kind must be header or implementation"};
        request.kind = kind->string() == "header" ? core::GeneratedSourceFileKind::header
                                                  : core::GeneratedSourceFileKind::implementation;
    }
    const ProjectSourceMaterializationQueryProvider project_provider{context_.project_state.facade->query()};
    const auto page = project_provider.generated_source_file_page(request);
    if (!page)
        throw RpcError{-32001, "Unable to search generated source files: " + page.error().message};
    JsonValue::Array files;
    files.reserve(page->files.size());
    for (const auto& file : page->files)
        files.push_back(
            object({{"fileId", file.id},
                    {"relativePath", file.relative_path},
                    {"kind", file.kind == core::GeneratedSourceFileKind::header ? "header" : "implementation"}}));
    return object({{"files", std::move(files)},
                   {"hasMore", page->has_more},
                   {"nextAfterPath", page->next_after_path ? JsonValue{*page->next_after_path} : JsonValue{}}});
}

[[nodiscard]] JsonValue BackendSourceRpcService::generated_source_file_get(const JsonValue& params) const {
    if (!context_.project_state.facade)
        throw RpcError{-32001, "No project is open"};
    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin a consistent generated-source layout snapshot"};
    const ProjectSourceMaterializationQueryProvider project_provider{query};
    std::optional<core::GeneratedSourceFile> resolved;
    std::string requested_path;
    if (const auto* id = params.find("fileId"); id != nullptr) {
        if (!id->is_string() || id->string().empty())
            throw RpcError{-32602, "fileId must be a nonempty string"};
        const auto file = project_provider.generated_source_file(id->string());
        if (!file)
            throw RpcError{-32001, "Unable to read generated source layout: " + file.error().message};
        resolved = *file;
    } else if (const auto* path = params.find("relativePath"); path != nullptr) {
        if (!path->is_string() || path->string().empty())
            throw RpcError{-32602, "relativePath must be a nonempty string"};
        requested_path = path->string();
        const auto file = project_provider.generated_source_file_by_path(path->string());
        if (!file)
            throw RpcError{-32001, "Unable to read generated source layout: " + file.error().message};
        resolved = *file;
    } else {
        throw RpcError{-32602, "fileId or relativePath is required"};
    }
    if (!resolved && !requested_path.empty() && requested_path.ends_with(".cpp")) {
        core::GeneratedSourceFile candidate;
        candidate.relative_path = requested_path;
        candidate.kind = core::GeneratedSourceFileKind::implementation;
        auto declaration_path = std::filesystem::path{requested_path};
        const auto normalized = declaration_path.lexically_normal().generic_string();
        declaration_path.replace_extension(".h");
        if (core::generated_global_definition_relative_path(declaration_path.generic_string()).generic_string() == normalized) {
            const auto declaration = project_provider.generated_source_file_by_path(declaration_path.generic_string());
            if (!declaration)
                throw RpcError{-32001, "Unable to read the global declaration layout: " + declaration.error().message};
            if (declaration->has_value() && declaration->value().kind == core::GeneratedSourceFileKind::header) {
                candidate.id = core::generated_source_file_identity(normalized).id;
                for (const auto& member : declaration->value().members)
                    if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                        member.role == core::GeneratedSourceEntityRole::declaration)
                        candidate.members.push_back({member.entity_kind, member.entity_id,
                                                     core::GeneratedSourceEntityRole::definition});
            }
        }
        if (candidate.id.empty())
            candidate.id = "generated-source:" + normalized;
        if (const auto invalid = core::validate_generated_source_file(candidate))
            throw RpcError{-32602, *invalid};
        std::scoped_lock publication_lock{context_.source_publication_mutex};
        const auto current_query = context_.project_state.facade->query();
        if (!current_query)
            throw RpcError{-32001, "Unable to query the current generated-source layout."};
        const ProjectSourceMaterializationQueryProvider current_provider{current_query};
        const auto raced = current_provider.generated_source_file_by_path(requested_path);
        if (!raced)
            throw RpcError{-32001, "Unable to recheck the generated-source path: " + raced.error().message};
        if (raced->has_value()) {
            resolved = raced->value();
        } else {
            const auto committed = context_.project_state.facade->mutate_generated_source_files(
                {candidate}, {}, current_provider.current_revision());
            if (!committed)
                throw RpcError{-32001, "Unable to create generated implementation layout: " +
                                           committed.error().message};
            candidate.revision = committed->value;
            resolved = std::move(candidate);
        }
    }
    if (!resolved) {
        const auto missing_path = requested_path.empty() ? std::string{"by the supplied file identity"}
                                                         : "at relative path " + requested_path;
        throw RpcError{-32602, "Unknown generated source file " + missing_path};
    }
    const auto source_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                             resolved->relative_path;
    auto type_has_source_declaration = std::unordered_map<std::string, bool>{};
    const auto& value = *resolved;
    std::unordered_map<std::string, std::string> type_display_names;
    std::unordered_map<std::string, std::string> global_display_names;
    std::vector<std::string> type_ids;
    std::vector<std::string> global_ids;
    std::vector<std::string> function_ids;
    for (const auto& member : value.members)
        if (member.entity_kind == core::GeneratedSourceEntityKind::data_type)
            type_ids.push_back(member.entity_id);
        else if (member.entity_kind == core::GeneratedSourceEntityKind::global)
            global_ids.push_back(member.entity_id);
        else if (member.entity_kind == core::GeneratedSourceEntityKind::function)
            function_ids.push_back(member.entity_id);
    constexpr std::size_t type_name_batch_size{core::contracts::maximum_project_model_type_size_lookup_count};
    for (std::size_t offset{}; offset < type_ids.size(); offset += type_name_batch_size) {
        const auto count = std::min(type_name_batch_size, type_ids.size() - offset);
        const auto selected_type_ids = std::span<const std::string>{type_ids}.subspan(offset, count);
        if (const auto names = project_provider.data_type_names_checked(selected_type_ids); names)
            for (const auto& name : *names)
                if (!name.name.empty()) {
                    type_display_names.try_emplace(name.type_id, name.name);
                    // Pointer and array descriptors are represented in C++ as declarators, so their generated
                    // marker has comments only. Zero-sized function-signature and aggregate descriptors can
                    // still produce real aliases/declarations and must remain navigable in the layout editor.
                    const bool has_declaration =
                        name.kind != "pointer" && name.kind != "array" &&
                        !(name.kind == "boolean" || name.name == "float" || name.name == "double" ||
                          name.name == "wchar_t" || name.name == "char8_t" || name.name == "char16_t" ||
                          name.name == "char32_t");
                    type_has_source_declaration.try_emplace(name.type_id, has_declaration);
                }
    }
    constexpr std::size_t global_name_batch_size{core::contracts::maximum_project_model_symbol_name_lookup_count};
    for (std::size_t offset{}; offset < global_ids.size(); offset += global_name_batch_size) {
        const auto count = std::min(global_name_batch_size, global_ids.size() - offset);
        const auto selected_global_ids = std::span<const std::string>{global_ids}.subspan(offset, count);
        if (const auto names = project_provider.symbol_names_checked(selected_global_ids); names)
            for (const auto& name : *names)
                if (!name.name.empty())
                    global_display_names.try_emplace(name.symbol_id, name.name);
    }
    // User renames are source presentation overrides; apply them only to the file's bounded global member set.
    for (const auto& global_id : global_ids)
        if (const auto renamed = context_.source_state.global_renames.find(global_id);
            renamed != context_.source_state.global_renames.end())
            if (const auto current_name = global_display_names.find(global_id);
                current_name != global_display_names.end() &&
                global_name_override_matches(current_name->second, renamed->second))
                current_name->second = renamed->second.second;
    std::unordered_map<std::string, std::string> function_display_names;
    if (!function_ids.empty()) {
        const auto source_text_context = generated_source_text_context(query, {}, false, false);
        constexpr std::size_t function_name_batch_size{
            core::contracts::maximum_function_identity_metadata_batch_size};
        for (std::size_t offset{}; offset < function_ids.size(); offset += function_name_batch_size) {
            const auto count = std::min(function_name_batch_size, function_ids.size() - offset);
            const auto selected_function_ids = std::span<const std::string>{function_ids}.subspan(offset, count);
            const auto names = project_provider.function_metadata_by_identity(selected_function_ids);
            if (!names)
                throw RpcError{-32001, "Unable to read generated function display names: " + names.error().message};
            for (const auto& name : *names) {
                const auto function_id = name.identity.value();
                const auto rename = context_.source_state.function_renames.find(function_id);
                const auto& effective_name = rename == context_.source_state.function_renames.end()
                                                 ? name.name
                                                 : rename->second.second;
                function_display_names.insert_or_assign(
                    function_id,
                    TypeRendering::source_qualified_function_name(
                        effective_name, name.namespace_name, source_text_context.source_namespace_name));
            }
        }
    }
    include_materialized_type_declarations(source_path, type_has_source_declaration, std::addressof(*resolved));
    JsonValue::Array members;
    members.reserve(value.members.size());
    for (std::size_t ordinal = 0U; ordinal < value.members.size(); ++ordinal) {
        const auto& member = value.members[ordinal];
        auto serialized =
            object({{"entityKind", std::string{core::generated_source_entity_kind_name(member.entity_kind)}},
                    {"entityId", member.entity_id},
                    {"role", std::string{core::generated_source_entity_role_name(member.role)}},
                    {"ordinal", static_cast<std::int64_t>(ordinal)}});
        if (const auto display_name = type_display_names.find(member.entity_id);
            member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
            display_name != type_display_names.end())
            serialized.object().emplace("displayName", display_name->second);
        if (const auto display_name = global_display_names.find(member.entity_id);
            member.entity_kind == core::GeneratedSourceEntityKind::global &&
            display_name != global_display_names.end())
            serialized.object().emplace("displayName", display_name->second);
        if (const auto display_name = function_display_names.find(member.entity_id);
            member.entity_kind == core::GeneratedSourceEntityKind::function &&
            display_name != function_display_names.end())
            serialized.object().emplace("displayName", display_name->second);
        if (const auto has_declaration = type_has_source_declaration.find(member.entity_id);
            member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
            has_declaration != type_has_source_declaration.end())
            serialized.object().emplace("hasSourceDeclaration", has_declaration->second);
        members.push_back(std::move(serialized));
    }
    const auto path = std::filesystem::path{value.relative_path};
    return object(
        {{"fileId", value.id},
         {"relativePath", value.relative_path},
         {"absolutePath",
          (std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / path).generic_string()},
         {"kind", value.kind == core::GeneratedSourceFileKind::header ? "header" : "implementation"},
         {"generateMasm", core::generated_source_file_generates_masm(value)},
         {"orderMode", value.order_mode == core::GeneratedSourceOrderMode::automatic ? "automatic" : "manual"},
         {"sortKey", value.sort_key},
         {"groupByNamespace", value.group_by_namespace},
         {"namespaceOrder",
          [&] {
              JsonValue::Array order;
              for (const auto& item : value.namespace_order)
                  order.emplace_back(item);
              return JsonValue{std::move(order)};
          }()},
         {"members", std::move(members)},
         {"readonly", true},
         {"revision", static_cast<std::int64_t>(value.revision)}});
}

[[nodiscard]] JsonValue BackendSourceRpcService::global_get(const JsonValue& params) const {
    if (!context_.project_state.facade)
        throw RpcError{-32001, "No project is open"};
    const auto entity_id = required_string(params, "globalId");
    const auto query = context_.project_state.facade->query();
    const auto declaration_id = canonical_global_symbol_id(query, entity_id);
    const ProjectSourceMaterializationQueryProvider project_provider{query};
    auto selected = project_provider.symbol_by_identity(entity_id);
    const auto is_global = [](const std::optional<core::Symbol>& symbol) {
        return symbol && (symbol->kind == core::SymbolKind::data || symbol->kind == core::SymbolKind::label);
    };
    if (!is_global(selected))
        selected = project_provider.symbol_by_identity(declaration_id);
    auto cached_symbol = known_generated_global_symbol(query, entity_id);
    if (!cached_symbol && declaration_id != entity_id)
        cached_symbol = known_generated_global_symbol(query, declaration_id);
    if (!is_global(selected) && !cached_symbol)
        throw RpcError{-32602, "Unknown global identity: " + entity_id};
    std::string name = is_global(selected) ? selected->name : cached_symbol->name;
    const std::string namespace_name =
        is_global(selected) ? selected->namespace_name : cached_symbol->namespace_name;
    if (const auto renamed = context_.source_state.global_renames.find(entity_id);
        renamed != context_.source_state.global_renames.end() && global_name_override_matches(name, renamed->second))
        name = renamed->second.second;
    else if (const auto renamed = context_.source_state.global_renames.find(declaration_id);
             renamed != context_.source_state.global_renames.end() &&
             global_name_override_matches(name, renamed->second))
        name = renamed->second.second;
    std::string type_id = is_global(selected) && selected->data_type ? selected->data_type->value() : std::string{};
    if (type_id.empty() && cached_symbol)
        type_id = cached_symbol->type_id;
    if (const auto override = context_.source_state.global_type_overrides.find(entity_id);
        override != context_.source_state.global_type_overrides.end())
        type_id = override->second;
    else if (const auto override = context_.source_state.global_type_overrides.find(declaration_id);
             override != context_.source_state.global_type_overrides.end())
        type_id = override->second;
    std::string relative_path;
    std::string owner_member_id;
    if (const auto owner = generated_global_file_owner(query, entity_id, declaration_id, owner_member_id))
        relative_path = owner->relative_path;
    std::string definition_path;
    const core::GeneratedSourceFileMember definition_member{
        core::GeneratedSourceEntityKind::global, declaration_id, core::GeneratedSourceEntityRole::definition};
    const auto definition_owners = project_provider.generated_source_member_owners(
        std::span<const core::GeneratedSourceFileMember>{std::addressof(definition_member), 1U});
    if (!definition_owners)
        throw RpcError{-32001, "Unable to resolve the generated global definition file: " +
                                   definition_owners.error().message};
    if (!definition_owners->empty())
        definition_path = definition_owners->front().relative_path;
    else if (!relative_path.empty()) {
        definition_path = core::generated_global_definition_relative_path(relative_path).generic_string();
        if (definition_path.empty())
            definition_path = "globals/default.cpp";
    }
    return object({{"id", declaration_id},
                   {"name", std::move(name)},
                   {"namespaceName", namespace_name},
                   {"typeId", std::move(type_id)},
                   {"relativePath", std::move(relative_path)},
                   {"definitionPath", std::move(definition_path)}});
}

[[nodiscard]] JsonValue BackendSourceRpcService::generated_source_file_layout_set(const JsonValue& params) {
    if (!context_.project_state.facade)
        throw RpcError{-32001, "No project is open"};
    const ProjectGeneratedArtifactProvider artifact_provider{context_.project_state.descriptor.rootPath};
    std::scoped_lock publication_lock{context_.source_publication_mutex};
    const auto id = required_string(params, "fileId");
    const auto query = context_.project_state.facade->query();
    const ProjectSourceMaterializationQueryProvider project_provider{query};
    const auto selected = project_provider.generated_source_file(id);
    if (!selected)
        throw RpcError{-32001, "Unable to read generated source layout: " + selected.error().message};
    core::GeneratedSourceFile file;
    if (!selected->has_value())
        throw RpcError{-32602, "Unknown generated source file: " + id};
    file = selected->value();
    if (const auto* expected = params.find("expectedRevision"); expected != nullptr) {
        if (!expected->is_number() || expected->integer() < 0 ||
            static_cast<std::uint64_t>(expected->integer()) != file.revision)
            throw RpcError{-32602, "Stale generated source layout revision for " + id};
    }
    if (const auto* generate_masm = params.find("generateMasm"); generate_masm != nullptr) {
        if (!generate_masm->is_boolean())
            throw RpcError{-32602, "generateMasm must be a boolean"};
        if (file.kind != core::GeneratedSourceFileKind::implementation && generate_masm->boolean())
            throw RpcError{-32602, "MASM companion generation is available only for .cpp files"};
        file.generate_masm = generate_masm->boolean();
    }
    if (const auto* order_mode = params.find("orderMode"); order_mode != nullptr) {
        if (!order_mode->is_string() || (order_mode->string() != "automatic" && order_mode->string() != "manual"))
            throw RpcError{-32602, "orderMode must be automatic or manual"};
        file.order_mode = order_mode->string() == "automatic" ? core::GeneratedSourceOrderMode::automatic
                                                              : core::GeneratedSourceOrderMode::manual;
    }
    if (const auto* sort_key = params.find("sortKey"); sort_key != nullptr) {
        if (!sort_key->is_string() || sort_key->string() != "name")
            throw RpcError{-32602, "sortKey currently supports only name"};
        file.sort_key = sort_key->string();
    }
    if (const auto* grouped = params.find("groupByNamespace"); grouped != nullptr) {
        if (!grouped->is_boolean())
            throw RpcError{-32602, "groupByNamespace must be a boolean"};
        file.group_by_namespace = grouped->boolean();
    }
    if (const auto* namespaces = params.find("namespaceOrder"); namespaces != nullptr) {
        if (!namespaces->is_array() || namespaces->array().size() > 4096U)
            throw RpcError{-32602, "namespaceOrder must be an array of at most 4096 strings"};
        file.namespace_order.clear();
        for (const auto& item : namespaces->array()) {
            if (!item.is_string())
                throw RpcError{-32602, "namespaceOrder entries must be strings"};
            file.namespace_order.push_back(item.string());
        }
    }
    if (file.order_mode == core::GeneratedSourceOrderMode::manual) {
        // Namespace grouping is an automatic-sort option. Ignore stale grouping settings from older clients.
        file.group_by_namespace = false;
        file.namespace_order.clear();
    }
    if (const auto* ordering = params.find("memberOrder"); ordering != nullptr) {
        if (!ordering->is_array() || ordering->array().size() != file.members.size())
            throw RpcError{-32602, "memberOrder must contain every current member exactly once"};
        std::vector<core::GeneratedSourceFileMember> next_members;
        next_members.reserve(ordering->array().size());
        for (const auto& item : ordering->array()) {
            const auto* kind = item.find("entityKind");
            const auto* entity_id = item.find("entityId");
            const auto* role = item.find("role");
            if (!item.is_object() || kind == nullptr || !kind->is_string() || entity_id == nullptr ||
                !entity_id->is_string() || role == nullptr || !role->is_string())
                throw RpcError{-32602, "memberOrder entries require entityKind, entityId, and role"};
            const auto parsed_kind = core::generated_source_entity_kind_from_name(kind->string());
            const auto parsed_role = core::generated_source_entity_role_from_name(role->string());
            if (!parsed_kind || !parsed_role)
                throw RpcError{-32602, "memberOrder contains an unknown entity kind or role"};
            next_members.push_back({*parsed_kind, entity_id->string(), *parsed_role});
        }
        auto expected_members = file.members;
        auto actual_members = next_members;
        std::ranges::sort(expected_members);
        std::ranges::sort(actual_members);
        if (expected_members != actual_members)
            throw RpcError{-32602, "memberOrder must contain every current member exactly once"};
        file.members = std::move(next_members);
        file.order_mode = core::GeneratedSourceOrderMode::manual;
    }
    if (file.order_mode == core::GeneratedSourceOrderMode::manual) {
        file.group_by_namespace = false;
        file.namespace_order.clear();
    }

    // Moving members between physical files updates every old owner in the same event batch. Bound the extra
    // work by the selected members' indexed owners so a layout edit cannot turn into a project-wide rewrite.
    std::set<core::GeneratedSourceFileMember> target_members(file.members.begin(), file.members.end());
    std::set<std::string, std::less<>> old_owner_ids;
    std::vector<core::GeneratedSourceFileMember> target_member_page(target_members.begin(), target_members.end());
    constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
    for (std::size_t offset{}; offset < target_member_page.size(); offset += owner_batch_size) {
        const auto count = std::min(owner_batch_size, target_member_page.size() - offset);
        const auto owners = project_provider.generated_source_member_owners(
            std::span<const core::GeneratedSourceFileMember>{target_member_page}.subspan(offset, count));
        if (!owners)
            throw RpcError{-32001,
                           "Unable to resolve current generated-source layout owners: " + owners.error().message};
        for (const auto& owner : *owners)
            if (owner.file_id != file.id)
                old_owner_ids.emplace(owner.file_id);
    }
    constexpr std::size_t maximum_relocated_owner_files{256U};
    constexpr std::size_t maximum_relocated_owner_members{50'000U};
    if (old_owner_ids.size() > maximum_relocated_owner_files)
        throw RpcError{-32602, "Moving these generated-source members would update more than 256 owner files."};
    std::vector<std::string> old_owner_page(old_owner_ids.begin(), old_owner_ids.end());
    std::vector<core::GeneratedSourceFile> files_to_upsert;
    std::vector<core::GeneratedSourceFile> changed_owner_files;
    std::vector<std::string> files_to_remove;
    std::vector<std::pair<std::string, std::string>> removed_owner_paths;
    std::size_t relocated_owner_member_count{};
    constexpr auto file_batch_size = core::contracts::maximum_generated_source_file_identity_batch_size;
    for (std::size_t offset{}; offset < old_owner_page.size(); offset += file_batch_size) {
        const auto count = std::min(file_batch_size, old_owner_page.size() - offset);
        const auto owners = project_provider.generated_source_files_by_identity(
            std::span<const std::string>{old_owner_page}.subspan(offset, count));
        if (!owners)
            throw RpcError{-32001,
                           "Unable to load current generated-source owner files: " + owners.error().message};
        for (auto owner_file : *owners) {
            if (owner_file.members.size() > maximum_relocated_owner_members - relocated_owner_member_count)
                throw RpcError{-32602,
                               "Moving these generated-source members would rewrite more than 50000 old-owner "
                               "members; no layout was changed."};
            relocated_owner_member_count += owner_file.members.size();
            std::erase_if(owner_file.members, [&](const auto& member) { return target_members.contains(member); });
            if (owner_file.members.empty()) {
                files_to_remove.push_back(owner_file.id);
                removed_owner_paths.emplace_back(owner_file.id, owner_file.relative_path);
            } else {
                changed_owner_files.push_back(owner_file);
                files_to_upsert.push_back(std::move(owner_file));
            }
        }
    }
    files_to_upsert.push_back(file);
    if (files_to_upsert.size() + files_to_remove.size() > maximum_relocated_owner_files + 1U)
        throw RpcError{-32602, "Generated-source layout mutation exceeds the 257-file synchronous limit."};
    const auto committed = context_.project_state.facade->mutate_generated_source_files(
        std::move(files_to_upsert), std::move(files_to_remove), project_provider.current_revision());
    if (!committed)
        throw RpcError{-32001, "Unable to save generated source layout: " + committed.error().message};
    std::vector<std::string> changed_files;
    std::vector<std::string> removed_files;
    std::vector<std::string> invalidated_files;
    const auto updated_query = context_.project_state.facade->query();
    const ProjectSourceMaterializationQueryProvider updated_provider{updated_query};
    const auto updated_file = updated_provider.generated_source_file(id);
    if (!updated_file)
        throw RpcError{-32001,
                       "Unable to reload the updated generated source layout: " + updated_file.error().message};
    const auto publish_layout = [this](const core::GeneratedSourceFile& layout) {
        ArtifactChangeSet changes;
        if (layout.kind == core::GeneratedSourceFileKind::header)
            changes = publish_generated_source_header_file_layout(layout);
        else {
            publish_function_file_layout(layout);
            changes.changed_files.push_back(layout.relative_path);
            changes.invalidated_files.push_back(layout.relative_path);
            changes.source_version = source_version();
            changes.revision = changes.source_version;
        }
        return changes;
    };
    std::optional<std::string> disabled_masm_companion_path;
    bool disabled_masm_companion_existed{};
    if (updated_file->has_value()) {
        const auto& layout = updated_file->value();
        if (layout.kind == core::GeneratedSourceFileKind::implementation &&
            !core::generated_source_file_generates_masm(layout)) {
            auto companion = std::filesystem::path{layout.relative_path};
            companion.replace_extension(".asm");
            disabled_masm_companion_path = companion.generic_string();
            disabled_masm_companion_existed = generated_artifact_exists(
                artifact_provider, *disabled_masm_companion_path,
                "Unable to inspect the MASM companion before disabling it");
        }
        auto published = publish_layout(updated_file->value());
        changed_files = std::move(published.changed_files);
        removed_files = std::move(published.removed_files);
        invalidated_files = std::move(published.invalidated_files);
    }
    for (const auto& owner_file : changed_owner_files) {
        const auto published = publish_layout(owner_file);
        const auto append_paths = [](std::vector<std::string>& destination, const std::vector<std::string>& paths) {
            for (const auto& path : paths)
                if (std::ranges::find(destination, path) == destination.end())
                    destination.push_back(path);
        };
        append_paths(changed_files, published.changed_files);
        append_paths(removed_files, published.removed_files);
        append_paths(invalidated_files, published.invalidated_files);
    }
    if (disabled_masm_companion_path) {
        const bool removed = remove_generated_artifact(artifact_provider, *disabled_masm_companion_path,
                                                       "Unable to remove the disabled MASM companion");
        if (removed || disabled_masm_companion_existed) {
            if (std::ranges::find(removed_files, *disabled_masm_companion_path) == removed_files.end())
                removed_files.push_back(*disabled_masm_companion_path);
            if (std::ranges::find(invalidated_files, *disabled_masm_companion_path) == invalidated_files.end())
                invalidated_files.push_back(*disabled_masm_companion_path);
        }
    }
    for (const auto& [owner_id, relative_path] : removed_owner_paths) {
        static_cast<void>(owner_id);
        if (remove_generated_artifact(artifact_provider, relative_path,
                                      "Unable to remove an obsolete generated source file")) {
            if (std::ranges::find(removed_files, relative_path) == removed_files.end())
                removed_files.push_back(relative_path);
            if (std::ranges::find(invalidated_files, relative_path) == invalidated_files.end())
                invalidated_files.push_back(relative_path);
        }
    }
    return object({{"fileId", id},
                   {"revision", static_cast<std::int64_t>(committed->value)},
                   {"sourceVersion", static_cast<std::int64_t>(source_version())},
                   {"entityId", id},
                   {"changedFiles",
                    [&] {
                        JsonValue::Array values;
                        for (auto& path : changed_files)
                            values.emplace_back(std::move(path));
                        return JsonValue{std::move(values)};
                    }()},
                   {"removedFiles",
                    [&] {
                        JsonValue::Array values;
                        for (auto& path : removed_files)
                            values.emplace_back(std::move(path));
                        return JsonValue{std::move(values)};
                    }()},
                   {"invalidatedFiles", [&] {
                        JsonValue::Array values;
                        for (auto& path : invalidated_files)
                            values.emplace_back(std::move(path));
                        return JsonValue{std::move(values)};
                    }()}});
}

[[nodiscard]] std::set<std::string, std::less<>>
BackendSourceRpcService::function_users_from_reference_targets(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                      std::span<const core::Address> target_addresses,
                                      std::size_t maximum_reference_count) const {
    if (!query)
        throw RpcError{-32001, "Unable to resolve direct reference users without a pinned project query."};
    const ProjectSourceMaterializationQueryProvider project_provider{query};
    const auto users = project_provider.function_users_from_reference_targets(target_addresses, maximum_reference_count);
    if (!users)
        throw RpcError{-32001, "Unable to resolve function owners for moved-entity references: " +
                                   users.error().message};
    return std::move(*users);
}

[[nodiscard]] JsonValue BackendSourceRpcService::generated_source_entity_location_set(const JsonValue& params,
                                                             bool allow_partial_dependency_coverage) {
    constexpr std::size_t maximum_revision_retries{32U};
    const auto retry_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{1};
    telemetry::Span span{"source.entity.location.assignment", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    std::size_t revision_retry_count{};
    for (std::size_t attempt{};; ++attempt) {
        try {
            auto result = generated_source_entity_location_set_once(params, allow_partial_dependency_coverage);
            span.attribute("recode.source.location.revision_retry_count",
                           static_cast<std::int64_t>(revision_retry_count));
            span.result(revision_retry_count == 0U ? "completed" : "completed_after_revision_retry");
            return result;
        } catch (const RpcError& error) {
            constexpr std::string_view stale_layout_message{
                "The function file layout changed during reassignment; retry the operation."};
            if (error.code() != -32001 || std::string_view{error.what()}.find(stale_layout_message) ==
                                                std::string_view::npos ||
                attempt >= maximum_revision_retries || std::chrono::steady_clock::now() >= retry_deadline) {
                span.attribute("recode.source.location.revision_retry_count",
                               static_cast<std::int64_t>(revision_retry_count));
                span.fail(error.what());
                throw;
            }
            ++revision_retry_count;
            span.attribute("recode.source.location.revision_retry_count",
                           static_cast<std::int64_t>(revision_retry_count));
            span.event("project_revision_conflict_retry");
            telemetry::log(
                telemetry::Severity::debug, "source",
                "Retrying generated-source location assignment from a fresh snapshot after a revision conflict",
                std::array{telemetry::Field{"recode.source.location.revision_retry_count",
                                            static_cast<std::int64_t>(revision_retry_count)}});
            std::this_thread::sleep_for(std::chrono::milliseconds{5});
        }
    }
}

[[nodiscard]] JsonValue BackendSourceRpcService::generated_source_entity_location_set_once(
    const JsonValue& params, bool allow_partial_dependency_coverage) {
    if (!context_.project_state.facade)
        throw RpcError{-32001, "No project is open"};
    const auto entity_kind = required_string(params, "entityKind");
    if (entity_kind == "global")
        return generated_global_entity_location_set(params);
    const ProjectGeneratedArtifactProvider artifact_provider{context_.project_state.descriptor.rootPath};
    if (entity_kind == "type") {
        const auto* role = params.find("role");
        if (role == nullptr || !role->is_string() || role->string() != "declaration")
            throw RpcError{-32602, "Data types only support the declaration role."};
        const auto entity_id = required_string(params, "entityId");
        const auto relative_path = required_string(params, "relativePath");
        const auto query = context_.project_state.facade->query();
        const auto snapshot = query ? query->pinned_snapshot() : nullptr;
        if (!snapshot)
            throw RpcError{-32001, "Unable to pin the project query for generated source reassignment."};
        const ProjectSourceMaterializationQueryProvider snapshot_provider{snapshot};
        const auto selected_type = snapshot_provider.data_type(entity_id);
        if (!selected_type)
            throw RpcError{-32602, "Unknown data type identity: " + entity_id};
        core::GeneratedSourceFile validator;
        validator.id = "generated-source:path-validation";
        validator.relative_path = relative_path;
        validator.kind = core::GeneratedSourceFileKind::header;
        if (const auto invalid = core::validate_generated_source_file(validator))
            throw RpcError{-32602, *invalid};
        std::string current_type_path;
        const auto current_type_owner = snapshot_provider.generated_source_file_for_member(
            core::GeneratedSourceEntityKind::data_type, entity_id, core::GeneratedSourceEntityRole::declaration);
        if (!current_type_owner)
            throw RpcError{-32001,
                           "Unable to resolve the current type header: " + current_type_owner.error().message};
        if (current_type_owner->has_value()) {
            current_type_path = current_type_owner->value().relative_path;
        }
        if (current_type_path == relative_path) {
            auto unchanged = ArtifactChangeSet{};
            unchanged.source_version = source_version();
            unchanged.revision = unchanged.source_version;
            auto result = unchanged.to_json().object();
            result.emplace("entityId", entity_id);
            result.emplace("fileId", current_type_owner->value().id);
            return JsonValue{std::move(result)};
        }
        std::vector<core::GeneratedSourceFile> dependent_files;
        if (current_type_owner->has_value()) {
            // Moving an already-published declaration refreshes direct source-file includers as well as semantic
            // function users. A new unowned type has no existing include edges to refresh.
            std::set<std::string> dependent_file_ids;
            std::optional<std::string> after_function_id;
            std::size_t candidate_count{};
            constexpr std::size_t maximum_candidates{10'000U};
            constexpr std::size_t maximum_files{256U};
            constexpr std::uint32_t dependency_page_size{500U};
            constexpr auto function_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
            constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
            const auto dependency_coverage = context_.project_state.facade->runtime_dependency_coverage_summary();
            if (!dependency_coverage)
                throw RpcError{-32001,
                               "Unable to verify source dependency coverage: " + dependency_coverage.error().message};
            if (dependency_coverage->indexed_revision != snapshot_provider.current_revision().value)
                throw RpcError{-32001, "The dependency index is stale for the current project revision; "
                                       "the source location was not changed."};
            if (!allow_partial_dependency_coverage &&
                dependency_coverage->artifact_ready_functions > dependency_coverage->complete_functions)
                throw RpcError{-32001, "Published function sources are not fully represented in the current "
                                       "dependency index; the source location was not changed."};
            do {
                const auto page = context_.project_state.facade->source_dependent_functions(
                    {core::SourceDependencyEntityKind::data_type, entity_id, {}},
                    after_function_id.value_or(std::string{}), dependency_page_size);
                if (!page)
                    throw RpcError{-32001, "Unable to resolve dependent function headers: " + page.error().message};
                if (page->indexed_revision != snapshot_provider.current_revision().value)
                    throw RpcError{-32001, "Function type-use indexing is stale for the current project revision; "
                                           "the source location was not changed."};
                if (page->function_identities.size() > maximum_candidates - candidate_count)
                    throw RpcError{-32001, "Moving this entity would synchronously update more than 10000 "
                                           "function-use candidates; no file locations were changed."};
                candidate_count += page->function_identities.size();
                for (std::size_t offset{}; offset < page->function_identities.size(); offset += function_batch_size) {
                    const auto count = std::min(function_batch_size, page->function_identities.size() - offset);
                    const auto functions = snapshot_provider.function_snapshots_by_identity(
                        std::span<const std::string>{page->function_identities}.subspan(offset, count));
                    if (!functions)
                        throw RpcError{-32001, "Unable to inspect dependent functions: " + functions.error().message};
                    std::vector<core::GeneratedSourceFileMember> members;
                    members.reserve(functions->size());
                    for (const auto& function : *functions)
                        members.push_back({core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                                           core::GeneratedSourceEntityRole::declaration});
                    for (std::size_t owner_offset{}; owner_offset < members.size(); owner_offset += owner_batch_size) {
                        const auto owner_count = std::min(owner_batch_size, members.size() - owner_offset);
                        const auto owners = snapshot_provider.generated_source_member_owners(
                            std::span<const core::GeneratedSourceFileMember>{members}.subspan(owner_offset,
                                                                                              owner_count));
                        if (!owners)
                            throw RpcError{-32001, "Unable to resolve dependent function header owners: " +
                                                       owners.error().message};
                        for (const auto& owner : *owners) {
                            dependent_file_ids.emplace(owner.file_id);
                            if (dependent_file_ids.size() > maximum_files)
                                throw RpcError{-32001, "Moving this entity would synchronously update more than 256 "
                                                       "function header files; no file locations were changed."};
                        }
                    }
                }
                after_function_id = page->next_cursor;
            } while (after_function_id.has_value());

            // A generated header can be included by another shared header even when the consuming function's
            // semantic type-use edge is incomplete or the include is only visible in the rendered declaration.
            // Follow the physical-file reverse index as well as the type-use index so moving one file refreshes
            // every directly included source file, regardless of which entity kinds each file contains.
            core::SourceFileIdentity after_includer;
            do {
                const auto page = context_.project_state.facade->dependent_source_includers(
                    {current_type_owner->value().id}, after_includer, dependency_page_size);
                if (!page)
                    throw RpcError{-32001, "Unable to resolve generated-source includers: " + page.error().message};
                if (!allow_partial_dependency_coverage &&
                    page->indexed_revision != snapshot_provider.current_revision().value)
                    throw RpcError{-32001, "Generated-source include index is stale for the current project revision; "
                                           "the source location was not changed."};
                for (const auto& identity : page->source_files)
                    if (dependent_file_ids.emplace(identity.id).second && dependent_file_ids.size() > maximum_files)
                        throw RpcError{-32001,
                                       "Moving this header would synchronously refresh more than 256 included "
                                       "source files; no file locations were changed."};
                after_includer = page->next_cursor.value_or(core::SourceFileIdentity{});
                if (!page->next_cursor)
                    break;
            } while (true);

            std::vector<std::string> dependent_file_id_list(dependent_file_ids.begin(), dependent_file_ids.end());
            dependent_files.reserve(dependent_file_id_list.size());
            for (std::size_t offset{}; offset < dependent_file_id_list.size();
                 offset += core::contracts::maximum_generated_source_file_identity_batch_size) {
                const auto count = std::min(core::contracts::maximum_generated_source_file_identity_batch_size,
                                            dependent_file_id_list.size() - offset);
                const auto files = snapshot_provider.generated_source_files_by_identity(
                    std::span<const std::string>{dependent_file_id_list}.subspan(offset, count));
                if (!files)
                    throw RpcError{-32001,
                                   "Unable to load dependent generated header layouts: " + files.error().message};
                dependent_files.insert(dependent_files.end(), files->begin(), files->end());
            }
            std::size_t affected_member_count{};
            for (const auto& file : dependent_files) {
                affected_member_count += file.members.size();
                if (affected_member_count > maximum_candidates)
                    throw RpcError{-32001,
                                   "Dependent headers contain more than 10000 members; the source location was not "
                                   "changed."};
            }
        }

        std::scoped_lock publication_lock{context_.source_publication_mutex};
        const auto moved_member = move_generated_source_member(
            context_.project_state.facade, snapshot,
            std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode",
            {core::GeneratedSourceEntityKind::data_type, entity_id,
             core::GeneratedSourceEntityRole::declaration},
            relative_path, core::GeneratedSourceFileKind::header);
        ArtifactChangeSet move_changes;
        move_changes.revision = moved_member.revision;
        move_changes.source_version = source_version();
        auto result = move_changes.to_json().object();
        result.emplace("entityId", entity_id);
        result.emplace("fileId", moved_member.target_file.id);
        if (!moved_member.changed) {
            result["sourceVersion"] = static_cast<std::int64_t>(source_version());
            return JsonValue{std::move(result)};
        }
        const auto append_paths = [&result](std::string_view key, const std::vector<std::string>& paths) {
            auto& destination = result.at(std::string{key}).array();
            for (const auto& path : paths)
                if (std::ranges::none_of(destination, [&](const auto& entry) {
                        return entry.is_string() && entry.string() == path;
                    }))
                    destination.emplace_back(path);
        };
        const auto updated_query = context_.project_state.facade->query();
        const ProjectSourceMaterializationQueryProvider updated_provider{updated_query};
        const auto target_changes = publish_generated_source_header_file_layout(moved_member.target_file);
        append_paths("changedFiles", target_changes.changed_files);
        append_paths("removedFiles", target_changes.removed_files);
        append_paths("invalidatedFiles", target_changes.invalidated_files);
        for (const auto& stale_file : dependent_files) {
            const auto current_file = updated_provider.generated_source_file(stale_file.id);
            if (!current_file)
                throw RpcError{-32001,
                               "Unable to reload a dependent generated header: " + current_file.error().message};
            if (!current_file->has_value())
                continue;
            const auto& file = current_file->value();
            ArtifactChangeSet changes;
            if (file.kind == core::GeneratedSourceFileKind::header)
                changes = publish_generated_source_header_file_layout(file);
            else {
                publish_function_file_layout(file);
                changes.changed_files.push_back(file.relative_path);
                changes.invalidated_files.push_back(file.relative_path);
            }
            append_paths("changedFiles", changes.changed_files);
            append_paths("removedFiles", changes.removed_files);
            append_paths("invalidatedFiles", changes.invalidated_files);
        }
        if (moved_member.previous_file && moved_member.previous_file->id != moved_member.target_file.id) {
            const auto previous = updated_provider.generated_source_file(moved_member.previous_file->id);
            if (!previous)
                throw RpcError{-32001, "Unable to reload the previous generated file: " + previous.error().message};
            if (previous->has_value()) {
                const auto changes = publish_generated_source_header_file_layout(previous->value());
                append_paths("changedFiles", changes.changed_files);
                append_paths("removedFiles", changes.removed_files);
                append_paths("invalidatedFiles", changes.invalidated_files);
            } else {
                if (remove_generated_artifact(artifact_provider, moved_member.previous_file->relative_path,
                                              "Unable to remove the previous generated source file")) {
                    const std::vector<std::string> removed{moved_member.previous_file->relative_path};
                    append_paths("removedFiles", removed);
                    append_paths("invalidatedFiles", removed);
                }
            }
        }
        result["sourceVersion"] = static_cast<std::int64_t>(source_version());
        result["revision"] = static_cast<std::int64_t>(source_version());
        return result;
    }
    if (entity_kind != "function")
        throw RpcError{-32602, "Unknown source entity kind."};
    const auto entity_id = required_string(params, "entityId");
    const auto* role_value = params.find("role");
    if (role_value == nullptr || !role_value->is_string() ||
        (role_value->string() != "declaration" && role_value->string() != "definition"))
        throw RpcError{-32602, "role must be declaration or definition"};
    const auto role = role_value->string() == "declaration" ? core::GeneratedSourceEntityRole::declaration
                                                            : core::GeneratedSourceEntityRole::definition;
    const auto* path_value = params.find("relativePath");
    if (path_value == nullptr || !path_value->is_string())
        throw RpcError{-32602, "Missing or invalid parameter: relativePath"};
    const auto relative_path = path_value->string();
    const bool remove_declaration = role == core::GeneratedSourceEntityRole::declaration && relative_path.empty();
    if (relative_path.empty() && !remove_declaration)
        throw RpcError{-32602, "A function definition path must not be empty."};
    const auto file_kind = role == core::GeneratedSourceEntityRole::declaration
                               ? core::GeneratedSourceFileKind::header
                               : core::GeneratedSourceFileKind::implementation;
    if (!remove_declaration) {
        core::GeneratedSourceFile validator;
        validator.id = "generated-source:path-validation";
        validator.relative_path = relative_path;
        validator.kind = file_kind;
        if (const auto invalid = core::validate_generated_source_file(validator))
            throw RpcError{-32602, *invalid};
    }

    const auto query = context_.project_state.facade->query();
    const auto snapshot = query ? query->pinned_snapshot() : nullptr;
    if (!snapshot)
        throw RpcError{-32001, "Unable to pin the project query for function file reassignment."};
    const ProjectSourceMaterializationQueryProvider snapshot_provider{snapshot};
    const auto selected = snapshot_provider.function_by_identity(entity_id);
    if (!selected)
        throw RpcError{-32001, "Unable to resolve function identity: " + selected.error().message};
    if (!selected->has_value())
        throw RpcError{-32602, "Unknown function identity: " + entity_id};
    const auto function = selected->value();
    const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::function, entity_id, role};
    const auto current_owner =
        snapshot_provider.generated_source_file_for_member(member.entity_kind, member.entity_id, member.role);
    if (!current_owner)
        throw RpcError{-32001, "Unable to resolve the current function file: " + current_owner.error().message};
    auto current_relative =
        current_owner->has_value()
            ? std::filesystem::path{current_owner->value().relative_path}
            : source::GeneratedSourceRepository::function_source_relative_path(
                  function, role == core::GeneratedSourceEntityRole::declaration ? ".h" : ".cpp",
                  context_.query_state.project_function_count);
    if (role == core::GeneratedSourceEntityRole::declaration && !current_owner->has_value()) {
        const core::GeneratedSourceFileMember definition_member{
            core::GeneratedSourceEntityKind::function, entity_id, core::GeneratedSourceEntityRole::definition};
        const auto definition_owner = snapshot_provider.generated_source_file_for_member(
            definition_member.entity_kind, definition_member.entity_id, definition_member.role);
        if (!definition_owner)
            throw RpcError{-32001,
                           "Unable to resolve the function definition file: " + definition_owner.error().message};
        // An implementation owner without a declaration owner records an intentional definition-only function.
        if (definition_owner->has_value())
            current_relative.clear();
    }
    if (current_relative.generic_string() == relative_path) {
        ArtifactChangeSet unchanged;
        unchanged.source_version = source_version();
        unchanged.revision = unchanged.source_version;
        auto result = unchanged.to_json().object();
        result.emplace("entityId", entity_id);
        result.emplace("fileId", current_owner->has_value() ? current_owner->value().id : std::string{});
        return JsonValue{std::move(result)};
    }
    const auto artifact_before_move =
        generated_function_artifact(function, nullptr, nullptr, snapshot, nullptr, false);
    if (!artifact_before_move && current_relative.generic_string() != relative_path) {
        const bool old_exists = !current_relative.empty() && generated_artifact_exists(
            artifact_provider, current_relative.generic_string(), "Unable to inspect the old generated function file");
        if (old_exists)
            throw RpcError{
                -32001, "The function source is materialized but its decompilation-index artifact is unavailable."};
    }
    std::map<std::string, std::string, std::less<>> dependent_implementation_by_function;
    std::vector<core::GeneratedSourceFile> dependent_implementation_files;
    if (role == core::GeneratedSourceEntityRole::declaration &&
        current_relative.generic_string() != relative_path) {
        constexpr std::size_t maximum_dependent_functions{10'000U};
        constexpr std::size_t maximum_dependent_files{256U};
        constexpr std::size_t maximum_dependent_file_members{10'000U};
        constexpr std::uint32_t dependency_page_size{500U};
        constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
        const auto coverage = context_.project_state.facade->runtime_dependency_coverage_summary();
        if (!coverage)
            throw RpcError{-32001, "Unable to verify caller dependency coverage: " + coverage.error().message};
        std::set<std::string, std::less<>> caller_file_ids;
        std::set<std::string, std::less<>> caller_function_ids;
        const bool dependency_index_complete = coverage->indexed_revision == snapshot_provider.current_revision().value &&
                                               coverage->artifact_ready_functions <= coverage->complete_functions;
        if (dependency_index_complete) {
            std::optional<std::string> after_function_id;
            do {
                const auto page = context_.project_state.facade->source_dependent_functions(
                    {core::SourceDependencyEntityKind::function, entity_id, {}},
                    after_function_id.value_or(std::string{}), dependency_page_size);
                if (!page)
                    throw RpcError{-32001, "Unable to find callers of the moved function: " + page.error().message};
                if (page->indexed_revision != snapshot_provider.current_revision().value)
                    throw RpcError{
                        -32001,
                        "Function-caller indexing changed during the move; no file locations were changed."};
                for (const auto& candidate : page->function_identities)
                    if (candidate != entity_id)
                        caller_function_ids.emplace(candidate);
                after_function_id = page->next_cursor;
            } while (after_function_id.has_value());
        } else {
            // Direct call references provide an indexed, target-scoped fallback while background dependency
            // extraction is incomplete. This touches only the moved entry's references and their source bodies.
            const std::array targets{function.key.entry};
            caller_function_ids = function_users_from_reference_targets(snapshot, targets);
            caller_function_ids.erase(entity_id);
        }
        if (caller_function_ids.size() > maximum_dependent_functions)
            throw RpcError{-32001, "Moving this declaration would synchronously update more than 10000 callers; "
                                   "no file locations were changed."};
        std::vector<core::GeneratedSourceFileMember> members;
        members.reserve(caller_function_ids.size());
        for (const auto& candidate : caller_function_ids)
            members.push_back({core::GeneratedSourceEntityKind::function, candidate,
                               core::GeneratedSourceEntityRole::definition});
        for (std::size_t offset{}; offset < members.size(); offset += owner_batch_size) {
            const auto count = std::min(owner_batch_size, members.size() - offset);
            const auto owners = snapshot_provider.generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{members}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001, "Unable to resolve caller implementation files: " + owners.error().message};
            for (const auto& owner : *owners) {
                dependent_implementation_by_function.emplace(owner.member.entity_id, owner.file_id);
                caller_file_ids.emplace(owner.file_id);
                if (caller_file_ids.size() > maximum_dependent_files)
                    throw RpcError{-32001,
                                   "Moving this declaration would synchronously update more than 256 caller "
                                   "files; no file locations were changed."};
            }
        }

        const std::vector<std::string> file_ids{caller_file_ids.begin(), caller_file_ids.end()};
        std::size_t total_members{};
        for (std::size_t offset{}; offset < file_ids.size();
             offset += core::contracts::maximum_generated_source_file_identity_batch_size) {
            const auto count = std::min(core::contracts::maximum_generated_source_file_identity_batch_size,
                                        file_ids.size() - offset);
            const auto files = snapshot_provider.generated_source_files_by_identity(
                std::span<const std::string>{file_ids}.subspan(offset, count));
            if (!files)
                throw RpcError{-32001, "Unable to inspect caller implementation layouts: " + files.error().message};
            for (const auto& file : *files) {
                if (file.kind != core::GeneratedSourceFileKind::implementation ||
                    std::ranges::any_of(file.members, [](const auto& member) {
                        return member.entity_kind != core::GeneratedSourceEntityKind::function ||
                               member.role != core::GeneratedSourceEntityRole::definition;
                    }))
                    throw RpcError{-32001, "A caller has an incompatible implementation layout."};
                if (file.members.size() > maximum_dependent_file_members - total_members)
                    throw RpcError{-32001,
                                   "Caller implementation layouts exceed the 10000-member synchronous limit; "
                                   "the declaration location was not changed."};
                total_members += file.members.size();
                dependent_implementation_files.push_back(file);
            }
        }
    }
    core::GeneratedSourceFile target;
    std::vector<core::GeneratedSourceFile> upserts;
    std::vector<std::string> removals;
    std::optional<core::GeneratedSourceFile> updated_old_file;
    std::unique_lock publication_lock{context_.source_publication_mutex};
    const auto current_query = context_.project_state.facade->query();
    const ProjectSourceMaterializationQueryProvider current_provider{current_query};
    if (!current_query || current_provider.current_revision().value != snapshot_provider.current_revision().value)
        throw RpcError{-32001, "The function file layout changed during reassignment; retry the operation."};
    if (!remove_declaration) {
        // Function declarations and definitions use the same generic file-member move as types and globals. The
        // indexed caller work above remains function-specific because those bodies may include this declaration.
        const auto moved_member = move_generated_source_member(
            context_.project_state.facade, snapshot,
            std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode", member, relative_path,
            file_kind);
        target = moved_member.target_file;
        if (moved_member.previous_file && !moved_member.previous_file->members.empty())
            updated_old_file = moved_member.previous_file;
    } else {
        if (current_owner->has_value()) {
            auto old_file = current_owner->value();
            std::erase(old_file.members, member);
            if (old_file.members.empty())
                removals.push_back(old_file.id);
            else {
                updated_old_file = old_file;
                upserts.push_back(std::move(old_file));
            }
        }
        // Keep a definition owner as the durable marker that declaration absence is intentional. A function
        // opened before its first materialization gets its stable default .cpp binding here.
        const core::GeneratedSourceFileMember definition_member{
            core::GeneratedSourceEntityKind::function, entity_id, core::GeneratedSourceEntityRole::definition};
        const auto definition_owner = snapshot_provider.generated_source_file_for_member(
            definition_member.entity_kind, definition_member.entity_id, definition_member.role);
        if (!definition_owner)
            throw RpcError{-32001,
                           "Unable to resolve the function definition file: " + definition_owner.error().message};
        if (!definition_owner->has_value()) {
            const auto definition_relative = source::GeneratedSourceRepository::function_source_relative_path(
                                                 function, ".cpp", context_.query_state.project_function_count)
                                                 .generic_string();
            const auto existing = snapshot_provider.generated_source_file_by_path(definition_relative);
            if (!existing)
                throw RpcError{-32001, "Unable to resolve the default function definition file: " +
                                           existing.error().message};
            core::GeneratedSourceFile definition_file;
            if (existing->has_value()) {
                definition_file = existing->value();
                if (definition_file.kind != core::GeneratedSourceFileKind::implementation)
                    throw RpcError{-32602, "The default function definition path has an incompatible file role."};
            } else {
                const bool exists_on_disk = generated_artifact_exists(
                    artifact_provider, definition_relative, "Unable to inspect the default function definition file");
                if (exists_on_disk)
                    throw RpcError{-32602, "The default function definition path contains an unmanaged file."};
                definition_file.id = "generated-source:" + definition_relative;
                definition_file.relative_path = definition_relative;
                definition_file.kind = core::GeneratedSourceFileKind::implementation;
            }
            if (std::ranges::find(definition_file.members, definition_member) == definition_file.members.end())
                definition_file.members.push_back(definition_member);
            if (const auto invalid = core::validate_generated_source_file(definition_file))
                throw RpcError{-32602, *invalid};
            upserts.push_back(std::move(definition_file));
        }
    }
    if (!upserts.empty() || !removals.empty()) {
        const auto committed = context_.project_state.facade->mutate_generated_source_files(
            std::move(upserts), std::move(removals), snapshot_provider.current_revision());
        if (!committed)
            throw RpcError{-32001, "Unable to move function file ownership: " + committed.error().message};
    }

    context_.invalidate_function_source_artifacts(entity_id);
    const auto updated_query = context_.project_state.facade->query();
    const auto artifact =
        current_relative.generic_string() != relative_path
            ? generated_function_artifact(function, nullptr, nullptr, updated_query, nullptr, false, true)
            : artifact_before_move;
    ArtifactChangeSet changes;
    if (artifact) {
        const auto& source_text = artifact->source;
        const auto source_relative = assigned_function_source_relative_path(
            updated_query, function, core::GeneratedSourceEntityRole::definition);
        const auto header_relative = assigned_function_source_relative_path(
            updated_query, function, core::GeneratedSourceEntityRole::declaration);
        const auto header_text =
            header_relative.empty()
                ? std::string{}
                : generated_function_header(function, source_text, artifact->signature, updated_query);
        const auto function_files = ensure_function_file_layouts(function, source_relative, header_relative);
        for (const auto& file : function_files) {
            const auto function_member = core::GeneratedSourceFileMember{
                core::GeneratedSourceEntityKind::function, entity_id,
                file.kind == core::GeneratedSourceFileKind::header ? core::GeneratedSourceEntityRole::declaration
                                                                   : core::GeneratedSourceEntityRole::definition};
            publish_function_file_layout(file, function_member,
                                         file.kind == core::GeneratedSourceFileKind::header ? header_text
                                                                                            : source_text);
            changes.changed_files.push_back(file.relative_path);
            changes.invalidated_files.push_back(file.relative_path);
        }
        if (updated_old_file) {
            publish_function_file_layout(*updated_old_file);
            changes.changed_files.push_back(updated_old_file->relative_path);
            changes.invalidated_files.push_back(updated_old_file->relative_path);
        }
    }

    if (!dependent_implementation_by_function.empty()) {
        const auto updated_snapshot = updated_query->pinned_snapshot();
        if (!updated_snapshot)
            throw RpcError{-32001, "Unable to pin the updated function declaration layout."};
        const ProjectSourceMaterializationQueryProvider updated_snapshot_provider{updated_snapshot};
        std::vector<std::string> function_ids;
        function_ids.reserve(dependent_implementation_by_function.size());
        for (const auto& [function_id, file_id] : dependent_implementation_by_function) {
            static_cast<void>(file_id);
            function_ids.push_back(function_id);
        }
        std::map<std::string, std::map<std::string, source::GeneratedArtifactHandle, std::less<>>, std::less<>>
            prepared_artifacts_by_file;
        constexpr auto function_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
        for (std::size_t offset{}; offset < function_ids.size(); offset += function_batch_size) {
            const auto count = std::min(function_batch_size, function_ids.size() - offset);
            const auto functions = updated_snapshot_provider.function_snapshots_by_identity(
                std::span<const std::string>{function_ids}.subspan(offset, count));
            if (!functions)
                throw RpcError{-32001,
                               "Unable to reload callers of the moved declaration: " + functions.error().message};
            for (const auto& caller : *functions) {
                const auto caller_file = dependent_implementation_by_function.find(caller.key.entity.value());
                if (caller_file == dependent_implementation_by_function.end())
                    continue;
                const auto caller_artifact =
                    generated_function_artifact(caller, nullptr, nullptr, updated_query, nullptr, false, true);
                if (!caller_artifact)
                    throw RpcError{-32001,
                                   "Unable to rebuild the durable source for caller " + caller.key.entity.value()};
                prepared_artifacts_by_file[caller_file->second].emplace(caller.key.entity.value(), caller_artifact);
            }
        }
        for (const auto& file : dependent_implementation_files) {
            const auto prepared = prepared_artifacts_by_file.find(file.id);
            if (prepared == prepared_artifacts_by_file.end())
                continue;
            publish_function_file_layout(file, std::nullopt, {}, std::addressof(prepared->second));
            changes.changed_files.push_back(file.relative_path);
            changes.invalidated_files.push_back(file.relative_path);
        }
    }

    // Leave an empty old declaration file in place until the moved function and its callers use the new header.
    if (artifact && !current_relative.empty() && current_relative.generic_string() != relative_path &&
        !updated_old_file) {
        if (remove_generated_artifact(artifact_provider, current_relative.generic_string(),
                                      "Unable to remove the previous function source file")) {
            changes.removed_files.push_back(current_relative.generic_string());
            changes.invalidated_files.push_back(current_relative.generic_string());
        }
    }
    changes.source_version = source_version();
    changes.revision = changes.source_version;
    auto result = changes.to_json().object();
    result.emplace("entityId", entity_id);
    result.emplace("fileId", remove_declaration ? std::string{} : target.id);
    return JsonValue{std::move(result)};
}

[[nodiscard]] JsonValue BackendSourceRpcService::generated_global_entity_location_set(const JsonValue& params) {
    const ProjectGeneratedArtifactProvider artifact_provider{context_.project_state.descriptor.rootPath};
    const auto entity_id = required_string(params, "entityId");
    const auto relative_path = required_string(params, "relativePath");
    const auto* role_value = params.find("role");
    if (role_value != nullptr && role_value->is_string() && role_value->string() == "definition") {
        core::GeneratedSourceFile validator;
        validator.id = "generated-source:path-validation";
        validator.relative_path = relative_path;
        validator.kind = core::GeneratedSourceFileKind::implementation;
        if (const auto invalid = core::validate_generated_source_file(validator))
            throw RpcError{-32602, *invalid};
        auto live_query = context_.project_state.facade->query();
        auto snapshot = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!snapshot)
            throw RpcError{-32001, "Unable to pin the project query for global definition reassignment."};
        ProjectSourceMaterializationQueryProvider snapshot_provider{snapshot};
        std::scoped_lock publication_lock{context_.source_publication_mutex};
        telemetry::Span preparation_span{"source.global_definition.layout_prepare", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "source"};
        const auto is_global = [](const std::optional<core::Symbol>& symbol) {
            return symbol && (symbol->kind == core::SymbolKind::data || symbol->kind == core::SymbolKind::label);
        };
        auto declaration_id = canonical_global_symbol_id(snapshot, entity_id);
        constexpr std::size_t maximum_revision_retries{32U};
        const auto retry_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{1};
        std::size_t preparation_retry_count{};
        for (std::size_t attempt{};; ++attempt) {
            live_query = context_.project_state.facade->query();
            snapshot = live_query ? live_query->pinned_snapshot() : nullptr;
            if (!snapshot)
                throw RpcError{-32001, "Unable to refresh the global definition reassignment snapshot."};
            snapshot_provider = ProjectSourceMaterializationQueryProvider{snapshot};
            declaration_id = canonical_global_symbol_id(snapshot, entity_id);
            auto selected = snapshot_provider.symbol_by_identity(declaration_id);
            if (!is_global(selected))
                selected = snapshot_provider.symbol_by_identity(entity_id);
            if (!is_global(selected) && !known_generated_global_symbol(live_query, entity_id))
                throw RpcError{-32602, "Unknown global symbol identity: " + entity_id};

            std::string declaration_member_id;
            const auto declaration_owner = generated_global_file_owner(
                snapshot, entity_id, declaration_id, declaration_member_id);
            if (!declaration_owner) {
                preparation_span.attribute("recode.source.global_definition.revision_retry_count",
                                           static_cast<std::int64_t>(preparation_retry_count));
                preparation_span.result("no_declaration_layout");
                break;
            }

            auto default_path = core::generated_global_definition_relative_path(
                                   declaration_owner->relative_path).generic_string();
            if (default_path.empty())
                default_path = "globals/default.cpp";
            const auto existing_default = snapshot_provider.generated_source_file_by_path(default_path);
            if (!existing_default)
                throw RpcError{-32001, "Unable to inspect the default global definition layout: " +
                                           existing_default.error().message};
            core::GeneratedSourceFile default_layout;
            bool default_layout_changed = !existing_default->has_value();
            if (existing_default->has_value()) {
                default_layout = existing_default->value();
            } else {
                default_layout.id = core::generated_source_file_identity(default_path).id;
                default_layout.relative_path = default_path;
                default_layout.kind = core::GeneratedSourceFileKind::implementation;
            }
            std::vector<core::GeneratedSourceFileMember> declaration_definitions;
            for (const auto& declaration_member : declaration_owner->members)
                if (declaration_member.entity_kind == core::GeneratedSourceEntityKind::global &&
                    declaration_member.role == core::GeneratedSourceEntityRole::declaration)
                    declaration_definitions.push_back({core::GeneratedSourceEntityKind::global,
                                                       declaration_member.entity_id,
                                                       core::GeneratedSourceEntityRole::definition});
            if (!declaration_definitions.empty()) {
                const auto definition_owners = snapshot_provider.generated_source_member_owners(declaration_definitions);
                if (!definition_owners)
                    throw RpcError{-32001, "Unable to inspect existing global definition owners: " +
                                               definition_owners.error().message};
                for (const auto& definition_member : declaration_definitions) {
                    const bool already_owned = std::ranges::any_of(*definition_owners, [&](const auto& owner) {
                        return owner.member == definition_member;
                    });
                    if (!already_owned &&
                        std::ranges::find(default_layout.members, definition_member) == default_layout.members.end()) {
                        default_layout.members.push_back(definition_member);
                        default_layout_changed = true;
                    }
                }
            }
            if (!default_layout_changed) {
                preparation_span.attribute("recode.source.global_definition.revision_retry_count",
                                           static_cast<std::int64_t>(preparation_retry_count));
                preparation_span.result("already_prepared");
                break;
            }

            const auto committed = context_.project_state.facade->mutate_generated_source_files(
                {default_layout}, {}, snapshot_provider.current_revision());
            if (committed) {
                const auto refreshed_query = context_.project_state.facade->query();
                snapshot = refreshed_query ? refreshed_query->pinned_snapshot() : nullptr;
                if (!snapshot)
                    throw RpcError{-32001, "Unable to reload the global definition layout after preparation."};
                snapshot_provider = ProjectSourceMaterializationQueryProvider{snapshot};
                preparation_span.attribute("recode.source.global_definition.revision_retry_count",
                                           static_cast<std::int64_t>(preparation_retry_count));
                preparation_span.result("prepared");
                break;
            }
            const auto& error = committed.error();
            const bool revision_changed = error.code == core::DiagnosticCode::conflict &&
                                          error.message.find("Project revision changed before commit") !=
                                              std::string::npos;
            if (!revision_changed || attempt >= maximum_revision_retries ||
                std::chrono::steady_clock::now() >= retry_deadline) {
                preparation_span.attribute("recode.source.global_definition.revision_retry_count",
                                           static_cast<std::int64_t>(preparation_retry_count));
                preparation_span.fail(error.message);
                throw RpcError{-32001, "Unable to prepare the default global definition layout: " + error.message};
            }
            ++preparation_retry_count;
            preparation_span.attribute("recode.source.global_definition.revision_retry_count",
                                       static_cast<std::int64_t>(preparation_retry_count));
            preparation_span.event("project_revision_conflict_retry");
            telemetry::log(
                telemetry::Severity::debug, "source",
                "Retrying global definition layout preparation from a fresh snapshot after a revision conflict",
                std::array{telemetry::Field{"recode.source.global_definition.revision_retry_count",
                                            static_cast<std::int64_t>(preparation_retry_count)}});
            std::this_thread::sleep_for(std::chrono::milliseconds{5});
        }
        const core::GeneratedSourceFileMember member{
            core::GeneratedSourceEntityKind::global, declaration_id, core::GeneratedSourceEntityRole::definition};
        const auto owners = snapshot_provider.generated_source_member_owners(
            std::span<const core::GeneratedSourceFileMember>{std::addressof(member), 1U});
        if (!owners)
            throw RpcError{-32001, "Unable to read current global definition ownership: " + owners.error().message};
        if (!owners->empty() && owners->front().relative_path == relative_path) {
            ArtifactChangeSet unchanged;
            unchanged.source_version = source_version();
            unchanged.revision = unchanged.source_version;
            auto result = unchanged.to_json().object();
            result.emplace("entityId", entity_id);
            result.emplace("fileId", owners->front().file_id);
            return JsonValue{std::move(result)};
        }
        const auto moved = move_generated_source_member(
            context_.project_state.facade, snapshot,
            std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode", member,
            relative_path, core::GeneratedSourceFileKind::implementation);
        ArtifactChangeSet changes;
        if (moved.changed) {
            publish_function_file_layout(moved.target_file);
            changes.changed_files.push_back(moved.target_file.relative_path);
            changes.invalidated_files.push_back(moved.target_file.relative_path);
            if (moved.previous_file) {
                if (!moved.previous_file->members.empty()) {
                    publish_function_file_layout(*moved.previous_file);
                    changes.changed_files.push_back(moved.previous_file->relative_path);
                    changes.invalidated_files.push_back(moved.previous_file->relative_path);
                } else if (remove_generated_artifact(artifact_provider, moved.previous_file->relative_path,
                                                     "Unable to remove the previous generated global file")) {
                    changes.removed_files.push_back(moved.previous_file->relative_path);
                    changes.invalidated_files.push_back(moved.previous_file->relative_path);
                }
            }
        }
        changes.source_version = source_version();
        changes.revision = changes.source_version;
        auto result = changes.to_json().object();
        result.emplace("entityId", entity_id);
        result.emplace("fileId", moved.target_file.id);
        return JsonValue{std::move(result)};
    }
    if (role_value == nullptr || !role_value->is_string() || role_value->string() != "declaration")
        throw RpcError{-32602, "Global variables support declaration and definition roles."};
    core::GeneratedSourceFile validator;
    validator.id = "generated-source:path-validation";
    validator.relative_path = relative_path;
    validator.kind = core::GeneratedSourceFileKind::header;
    if (const auto invalid = core::validate_generated_source_file(validator))
        throw RpcError{-32602, *invalid};

    const auto query = context_.project_state.facade->query();
    const auto snapshot = query ? query->pinned_snapshot() : nullptr;
    if (!snapshot)
        throw RpcError{-32001, "Unable to pin the project query for global file reassignment."};
    const ProjectSourceMaterializationQueryProvider snapshot_provider{snapshot};
    const auto declaration_id = canonical_global_symbol_id(snapshot, entity_id);
    auto selected = snapshot_provider.symbol_by_identity(declaration_id);
    if (!selected && declaration_id != entity_id)
        selected = snapshot_provider.symbol_by_identity(entity_id);
    auto cached_symbol = known_generated_global_symbol(query, entity_id);
    if (!cached_symbol && declaration_id != entity_id)
        cached_symbol = known_generated_global_symbol(query, declaration_id);
    const bool selected_is_global =
        selected && (selected->kind == core::SymbolKind::data || selected->kind == core::SymbolKind::label);
    if (!selected_is_global && !cached_symbol)
        throw RpcError{-32602, "Unknown global symbol identity: " + entity_id};

    std::string owner_member_id;
    const auto current_owner = generated_global_file_owner(snapshot, entity_id, declaration_id, owner_member_id);
    if (!current_owner)
        owner_member_id = declaration_id;
    const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::global, owner_member_id,
                                                 core::GeneratedSourceEntityRole::declaration};
    const auto current_relative_path = current_owner ? current_owner->relative_path : std::string{};
    if (current_owner && current_relative_path == relative_path) {
        ArtifactChangeSet unchanged;
        unchanged.source_version = source_version();
        unchanged.revision = unchanged.source_version;
        auto result = unchanged.to_json().object();
        result.emplace("entityId", entity_id);
        result.emplace("fileId", current_owner->id);
        return JsonValue{std::move(result)};
    }

    // The durable decompilation index is the reverse edge source for generated global includes. Capture all
    // affected implementation owners and enforce the synchronous work bounds before changing any ownership.
    constexpr std::size_t maximum_dependent_functions{10'000U};
    constexpr std::size_t maximum_dependent_files{256U};
    constexpr std::size_t maximum_dependent_file_members{10'000U};
    constexpr std::uint32_t dependency_page_size{500U};
    constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
    std::set<std::string, std::less<>> dependent_function_ids;
    std::set<std::string, std::less<>> dependent_file_ids;
    std::map<std::string, std::string, std::less<>> implementation_file_by_function;
    std::string global_space;
    std::uint64_t global_address{};
    bool has_global_address{};
    if (selected_is_global && selected->address) {
        global_space = selected->address->space.name();
        global_address = selected->address->offset;
        has_global_address = true;
    } else if (cached_symbol) {
        global_space = cached_symbol->space;
        global_address = cached_symbol->address;
        has_global_address = true;
    }
    if (has_global_address && global_space == "ram") {
        const auto dependency_coverage = context_.project_state.facade->runtime_dependency_coverage_summary();
        if (!dependency_coverage)
            throw RpcError{-32001, "Unable to verify global-use coverage: " + dependency_coverage.error().message};
        const bool dependency_index_complete =
            dependency_coverage->indexed_revision == snapshot_provider.current_revision().value &&
            dependency_coverage->artifact_ready_functions <= dependency_coverage->complete_functions;
        if (dependency_coverage->indexed_revision != snapshot_provider.current_revision().value)
            throw RpcError{-32001, "Global-use indexing is stale for the current project revision; "
                                   "no file locations were changed."};
        // Even incomplete current coverage contains useful exact users. Keep those indexed candidates and union
        // the bounded XREF lookup below; requiring complete coverage here would silently skip known users.
        const auto dependency_identity = std::format("global.{}.0x{:X}", global_space, global_address);
        std::optional<std::string> after_function_id;
        do {
            const auto page = context_.project_state.facade->source_dependent_functions(
                {core::SourceDependencyEntityKind::global_symbol, dependency_identity, {}},
                after_function_id.value_or(std::string{}), dependency_page_size);
            if (!page)
                throw RpcError{-32001, "Unable to resolve dependent global users: " + page.error().message};
            if (page->indexed_revision != snapshot_provider.current_revision().value)
                throw RpcError{-32001,
                               "Global-use indexing changed during the move; no file locations were changed."};
            if (page->function_identities.size() > maximum_dependent_functions - dependent_function_ids.size())
                throw RpcError{-32001,
                               "Moving this global would synchronously update more than 10000 function users; "
                               "no file locations were changed."};
            for (const auto& function_id : page->function_identities)
                dependent_function_ids.emplace(function_id);
            after_function_id = page->next_cursor;
        } while (after_function_id.has_value());
        // Union in the exact target-reference index even when dependency extraction reports complete coverage.
        // Older or untyped artifacts can omit a global identity edge while still retaining canonical XREF rows.
        std::uint32_t global_size{};
        if (cached_symbol)
            global_size = cached_symbol->size;
        else if (selected_is_global && selected->data_type) {
            if (const auto type = snapshot_provider.data_type(selected->data_type->value()))
                global_size = type->size;
        }
        if (global_size <= 4096U) {
            const auto target_count = std::max<std::uint32_t>(global_size, 1U);
            if (target_count - 1U > std::numeric_limits<std::uint64_t>::max() - global_address)
                throw RpcError{-32001, "The global address range overflows; the global location was not changed."};
            std::vector<core::Address> targets;
            targets.reserve(target_count);
            for (std::uint32_t offset{}; offset < target_count; ++offset)
                targets.emplace_back(core::AddressSpaceId{global_space}, global_address + offset);
            const auto reference_users = function_users_from_reference_targets(snapshot, targets);
            dependent_function_ids.insert(reference_users.begin(), reference_users.end());
        } else if (!dependency_index_complete) {
            throw RpcError{-32001, "The global extent exceeds the bounded direct-reference fallback; "
                                   "the global location was not changed."};
        }
        if (dependent_function_ids.size() > maximum_dependent_functions)
            throw RpcError{-32001, "Moving this global would synchronously update more than 10000 function users; "
                                   "no file locations were changed."};
        std::vector<core::GeneratedSourceFileMember> members;
        members.reserve(dependent_function_ids.size());
        for (const auto& function_id : dependent_function_ids)
            members.push_back({core::GeneratedSourceEntityKind::function, function_id,
                               core::GeneratedSourceEntityRole::definition});
        for (std::size_t offset{}; offset < members.size(); offset += owner_batch_size) {
            const auto count = std::min(owner_batch_size, members.size() - offset);
            const auto owners = snapshot_provider.generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{members}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001,
                               "Unable to resolve dependent function implementations: " + owners.error().message};
            for (const auto& function_owner : *owners) {
                implementation_file_by_function.emplace(function_owner.member.entity_id, function_owner.file_id);
                dependent_file_ids.emplace(function_owner.file_id);
                if (dependent_file_ids.size() > maximum_dependent_files)
                    throw RpcError{-32001, "Moving this global would synchronously update more than 256 "
                                           "implementation files; no file locations were changed."};
            }
        }
    }
    std::vector<std::string> dependent_file_id_list(dependent_file_ids.begin(), dependent_file_ids.end());
    std::vector<core::GeneratedSourceFile> dependent_implementation_files;
    dependent_implementation_files.reserve(dependent_file_id_list.size());
    std::size_t dependent_file_member_count{};
    for (std::size_t offset{}; offset < dependent_file_id_list.size();
         offset += core::contracts::maximum_generated_source_file_identity_batch_size) {
        const auto count = std::min(core::contracts::maximum_generated_source_file_identity_batch_size,
                                    dependent_file_id_list.size() - offset);
        const auto files = snapshot_provider.generated_source_files_by_identity(
            std::span<const std::string>{dependent_file_id_list}.subspan(offset, count));
        if (!files)
            throw RpcError{-32001, "Unable to inspect dependent implementation layouts: " + files.error().message};
        for (const auto& file : *files) {
            if (file.kind != core::GeneratedSourceFileKind::implementation ||
                std::ranges::any_of(file.members, [](const auto& member) {
                    return member.role != core::GeneratedSourceEntityRole::definition ||
                           (member.entity_kind != core::GeneratedSourceEntityKind::function &&
                            member.entity_kind != core::GeneratedSourceEntityKind::global);
                }))
                throw RpcError{-32001,
                               "A dependent function belongs to an implementation with unsupported members."};
            if (file.members.size() > maximum_dependent_file_members - dependent_file_member_count)
                throw RpcError{-32001,
                               "Dependent implementation layouts exceed the 10000-member synchronous limit; "
                               "the global location was not changed."};
            dependent_file_member_count += file.members.size();
            dependent_implementation_files.push_back(file);
        }
    }

    // The reverse index can identify valid callers whose generated definitions have not been materialized yet.
    // There is no source artifact to republish for those owners; their next materialization will resolve the
    // global's new header from the updated ownership projection. Restrict synchronous regeneration to existing
    // implementation files so a location move does not demand unavailable durable builder input for untouched
    // source files.
    std::set<std::string, std::less<>> materialized_implementation_file_ids;
    for (const auto& file : dependent_implementation_files) {
        const bool file_exists = generated_artifact_exists(
            artifact_provider, file.relative_path, "Unable to inspect a dependent generated implementation");
        if (file_exists)
            materialized_implementation_file_ids.emplace(file.id);
    }
    std::erase_if(dependent_implementation_files,
                  [&](const auto& file) { return !materialized_implementation_file_ids.contains(file.id); });
    std::erase_if(implementation_file_by_function, [&](const auto& assignment) {
        return !materialized_implementation_file_ids.contains(assignment.second);
    });

    // Types, functions, and globals all use this one path/member mutation. The global-specific work above only
    // gathers the function artifacts whose include text depends on the moved declaration.
    std::unique_lock publication_lock{context_.source_publication_mutex};
    const auto moved_member = move_generated_source_member(
        context_.project_state.facade, snapshot,
        std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode", member, relative_path,
        core::GeneratedSourceFileKind::header, false);
    const bool moving = moved_member.changed;
    if (!moving) {
        ArtifactChangeSet unchanged;
        unchanged.source_version = source_version();
        unchanged.revision = unchanged.source_version;
        auto result = unchanged.to_json().object();
        result.emplace("entityId", entity_id);
        result.emplace("fileId", moved_member.target_file.id);
        return JsonValue{std::move(result)};
    }
    const auto updated_old_file = moved_member.previous_file;
    const auto updated_query = context_.project_state.facade->query();
    if (!updated_query)
        throw RpcError{-32001, "Unable to query the moved global source file."};
    const auto& target = moved_member.target_file;
    auto changes = publish_generated_source_header_file_layout(target);
    if (updated_old_file) {
        auto old_changes = publish_generated_source_header_file_layout(*updated_old_file);
        changes.changed_files.insert(changes.changed_files.end(), old_changes.changed_files.begin(),
                                     old_changes.changed_files.end());
        changes.invalidated_files.insert(changes.invalidated_files.end(), old_changes.invalidated_files.begin(),
                                         old_changes.invalidated_files.end());
    }

    // Rebuild only published function users from their durable decompilation-index inputs. The renderer receives
    // these prepared artifacts so grouped files can update their shared include set without another native pass.
    if (!implementation_file_by_function.empty()) {
        const auto updated_snapshot = updated_query->pinned_snapshot();
        if (!updated_snapshot)
            throw RpcError{-32001, "Unable to pin the updated source layout for dependent functions."};
        const ProjectSourceMaterializationQueryProvider updated_snapshot_provider{updated_snapshot};
        std::vector<std::string> implementation_function_ids;
        implementation_function_ids.reserve(implementation_file_by_function.size());
        for (const auto& [function_id, file_id] : implementation_file_by_function) {
            static_cast<void>(file_id);
            implementation_function_ids.push_back(function_id);
        }
        std::map<std::string, std::map<std::string, source::GeneratedArtifactHandle, std::less<>>, std::less<>>
            prepared_artifacts_by_file;
        constexpr auto function_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
        for (std::size_t offset{}; offset < implementation_function_ids.size(); offset += function_batch_size) {
            const auto count = std::min(function_batch_size, implementation_function_ids.size() - offset);
            const auto functions = updated_snapshot_provider.function_snapshots_by_identity(
                std::span<const std::string>{implementation_function_ids}.subspan(offset, count));
            if (!functions)
                throw RpcError{-32001, "Unable to reload dependent global users: " + functions.error().message};
            for (const auto& function : *functions) {
                const auto owner_file = implementation_file_by_function.find(function.key.entity.value());
                if (owner_file == implementation_file_by_function.end())
                    continue;
                const auto artifact =
                    generated_function_artifact(function, nullptr, nullptr, updated_query, nullptr, false, true);
                if (!artifact)
                    throw RpcError{-32001, "Unable to rebuild the durable source for dependent function " +
                                               function.key.entity.value()};
                prepared_artifacts_by_file[owner_file->second].emplace(function.key.entity.value(), artifact);
            }
        }
        for (const auto& file : dependent_implementation_files) {
            const auto prepared = prepared_artifacts_by_file.find(file.id);
            if (prepared == prepared_artifacts_by_file.end())
                continue;
            publish_function_file_layout(file, std::nullopt, {}, std::addressof(prepared->second));
            changes.changed_files.push_back(file.relative_path);
            changes.invalidated_files.push_back(file.relative_path);
        }
    }

    // Keep the old file available until every dependent implementation has switched to its new include path.
    if (moving && !updated_old_file && !current_relative_path.empty()) {
        if (remove_generated_artifact(artifact_provider, current_relative_path,
                                      "Unable to remove the previous global source file")) {
            changes.removed_files.push_back(current_relative_path);
            changes.invalidated_files.push_back(current_relative_path);
        }
    }
    changes.source_version = source_version();
    changes.revision = changes.source_version;
    auto result = changes.to_json().object();
    result.emplace("entityId", entity_id);
    result.emplace("fileId", target.id);
    return JsonValue{std::move(result)};
}

} // namespace recode::runtime::rpc::service
