module recode.runtime.rpc.service.backend_source_rpc;

import std;

namespace recode::runtime::rpc::service {

[[nodiscard]] std::uint32_t BackendSourceRpcService::target_pointer_size() const noexcept {
    const auto& architecture = context_.project_state.descriptor.architecture;
    if (architecture.find("64") != std::string::npos)
        return 8U;
    if (architecture.find("32") != std::string::npos)
        return 4U;
    if (architecture.find("16") != std::string::npos)
        return 2U;
    if (architecture.find("x86") != std::string::npos)
        return 4U;
    return 0U;
}

[[nodiscard]] std::uint32_t BackendSourceRpcService::target_wchar_size() const {
    std::string compiler = context_.project_state.descriptor.compiler;
    for (auto& character : compiler)
        if (character >= 'A' && character <= 'Z')
            character = static_cast<char>(character - 'A' + 'a');
    if (compiler.find("windows") != std::string::npos || compiler.find("msvc") != std::string::npos ||
        compiler.find("mingw") != std::string::npos)
        return 2U;
    return 0U;
}

[[nodiscard]] source::GeneratedSourceTextContext
BackendSourceRpcService::generated_source_text_context(std::shared_ptr<const core::contracts::IProjectQuery> project_query, std::shared_ptr<const SourceProjectMetadata> metadata, bool include_type_files, bool index_type_file_paths) const {
    const auto live_query = project_query                   ? std::move(project_query)
                            : context_.project_state.facade ? context_.project_state.facade->query()
                                                            : nullptr;
    const auto query = metadata ? nullptr : (live_query ? live_query->pinned_snapshot() : nullptr);
    auto namespace_query = query;
    if (!namespace_query && live_query) {
        namespace_query = live_query->pinned_snapshot();
        // A caller may already own a revision-pinned query implementation that cannot create a nested pin.
        // Preserve its indexed name lookups for unresolved source spellings instead of silently dropping the
        // generated-header dependency callback.
        if (!namespace_query)
            namespace_query = live_query;
    }
    const auto namespace_index_result = namespace_path_mapping_index(live_query);
    if (!namespace_index_result)
        throw RpcError{-32001, "Unable to load namespace rename mappings: " + namespace_index_result.error().message};
    const auto namespace_index = *namespace_index_result;
    std::shared_ptr<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>> type_cache;
    if (!metadata) {
        type_cache = std::make_shared<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>();
        type_cache->reserve(64U);
    }
    const auto find_type = [query, type_cache, metadata](std::string_view id) -> const core::DataTypeDescriptor* {
        if (metadata) {
            const auto found = metadata->type_indices.find(id);
            return found == metadata->type_indices.end() ? nullptr
                                                         : std::addressof(metadata->data_types[found->second]);
        }
        const auto key = std::string{id};
        if (const auto found = type_cache->find(key); found != type_cache->end())
            return found->second ? std::addressof(*found->second) : nullptr;
        auto descriptor = query ? query->data_type(id) : std::optional<core::DataTypeDescriptor>{};
        const auto [inserted, unused] = type_cache->emplace(key, std::move(descriptor));
        static_cast<void>(unused);
        return inserted->second ? std::addressof(*inserted->second) : nullptr;
    };
    const auto render_namespace = [namespace_index](std::string_view name_space) {
        return TypeRendering::source_namespace_name(core::current_namespace_path(*namespace_index, name_space));
    };
    const TypeRendering::SourceTypeNameRenderer render_type_name =
        [metadata](const core::DataTypeDescriptor& type) {
            if (metadata) {
                const auto found = metadata->host_safe_source_type_names_by_id.find(type.id);
                if (found != metadata->host_safe_source_type_names_by_id.end())
                    return found->second;
            }
            return TypeRendering::source_name(type);
        };
    auto spelling_cache = std::make_shared<std::map<std::string, std::string, std::less<>>>();
    auto data_type_files = include_type_files ? metadata ? metadata->data_type_files
                                                : query  ? query->data_type_files()
                                                         : std::vector<core::DataTypeFileBinding>{}
                                              : std::vector<core::DataTypeFileBinding>{};
    auto type_file_paths_by_id = index_type_file_paths
                                     ? source::GeneratedSourceTextBuilder::index_type_file_paths(data_type_files)
                                     : std::unordered_map<std::string, std::string>{};
    return source::GeneratedSourceTextContext{
        .data_type_files = std::move(data_type_files),
        .target_pointer_size = target_pointer_size(),
        .target_wchar_size = target_wchar_size(),
        .type_file_paths_by_id = std::move(type_file_paths_by_id),
        .namespace_path_mappings = namespace_index,
        .source_namespace_name = render_namespace,
        .source_type_name = render_type_name,
        .find_type = find_type,
        .source_type_spelling =
            [find_type, render_namespace, render_type_name, spelling_cache](std::string_view id) {
                return TypeRendering::source_spelling(id, find_type, *spelling_cache, render_namespace,
                                                      render_type_name);
            },
        .source_type_declaration =
            [find_type, render_namespace, render_type_name](std::string_view id, std::string declarator) {
                return TypeRendering::source_declaration(id, std::move(declarator), find_type, render_namespace,
                                                         render_type_name);
            },
        .find_type_file_path = [query, find_type](std::string_view id) -> std::optional<std::string> {
            if (!query)
                return std::nullopt;
            const auto* type = find_type(id);
            if (type == nullptr || type->file_id.empty())
                return std::nullopt;
            const auto binding = query->data_type_file(type->file_id);
            if (!binding)
                throw RpcError{-32001,
                               "Unable to resolve generated type-header membership: " + binding.error().message};
            if (!binding->has_value())
                return std::nullopt;
            return binding->value().relative_path;
        },
        .find_type_file_path_by_source_name = [namespace_query](std::string_view spelling)
            -> std::optional<std::string> {
            if (!namespace_query || spelling.empty())
                return std::nullopt;
            const auto namespace_separator = spelling.rfind("::");
            const auto name_space = namespace_separator == std::string_view::npos
                                        ? std::string_view{}
                                        : spelling.substr(0U, namespace_separator);
            const auto name = namespace_separator == std::string_view::npos
                                  ? spelling
                                  : spelling.substr(namespace_separator + 2U);
            auto descriptor = namespace_query->data_type_by_name(name_space, name);
            if (!descriptor) {
                if (descriptor.error().code == core::DiagnosticCode::unsupported)
                    return std::nullopt;
                throw RpcError{-32001,
                               "Unable to resolve a generated type header by source spelling: " +
                                   descriptor.error().message};
            }
            if (!descriptor->has_value() && name_space.empty()) {
                descriptor = namespace_query->data_type_by_unqualified_name(name);
                if (!descriptor) {
                    if (descriptor.error().code == core::DiagnosticCode::unsupported)
                        return std::nullopt;
                    throw RpcError{-32001,
                                   "Unable to resolve a generated type header by unqualified source spelling: " +
                                       descriptor.error().message};
                }
            }
            if (!descriptor->has_value())
                return std::nullopt;
            const std::array type_ids{(**descriptor).id};
            const auto memberships = namespace_query->data_type_file_paths_for_types(type_ids);
            if (!memberships) {
                if (memberships.error().code == core::DiagnosticCode::unsupported)
                    return std::nullopt;
                throw RpcError{-32001,
                               "Unable to resolve generated type-header membership for source spelling: " +
                                   memberships.error().message};
            }
            const auto membership = std::ranges::find(*memberships, (**descriptor).id,
                                                      &core::contracts::ProjectModelTypeFilePath::type_id);
            return membership == memberships->end() ? std::nullopt
                                                    : std::optional<std::string>{membership->relative_path};
        },
        .is_string_data_at_address =
            [metadata](std::string_view space, std::uint64_t address) {
                return metadata &&
                       metadata->string_global_addresses.contains(std::pair{std::string{space}, address});
            }};
}

[[nodiscard]] std::string BackendSourceRpcService::generated_type_file(const std::vector<core::DataTypeDescriptor>& types, std::string_view relative_path) const {
    return source::GeneratedSourceTextBuilder::render_type_file(types, relative_path,
                                                                generated_source_text_context());
}

void BackendSourceRpcService::prefetch_type_descriptor_closure(const std::shared_ptr<const core::contracts::IProjectQuery>& query, const std::unordered_set<std::string>& owner_type_ids, std::vector<std::string> pending_type_ids, std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>& cache, telemetry::Span& span, std::size_t& batch_count, std::size_t& requested_count, std::size_t& result_count, std::size_t& fallback_lookup_count) {
    if (!query || pending_type_ids.empty())
        return;
    const auto result = TypeDependencyClosure::resolve(
        owner_type_ids, std::move(pending_type_ids), cache,
        [query](std::span<const std::string> ids) { return query->data_types_by_identity_checked(ids); },
        [query](std::string_view type_id) { return query->data_type(type_id); });
    if (!result) {
        const auto& error = result.error();
        if (error.code != core::DiagnosticCode::invalid_argument)
            span.fail(error, error.message == "Batched source-map type lookup returned an unexpected or duplicate identity"
                                 ? "validate_type_descriptor_batch"
                                 : "batch_type_descriptor_lookup");
        if (error.code == core::DiagnosticCode::invalid_argument)
            throw RpcError{-32602, error.message};
        if (error.message == "Batched source-map type lookup returned an unexpected or duplicate identity")
            throw RpcError{-32001, error.message};
        throw RpcError{-32001, "Unable to read selected type-header descriptors: " + error.message};
    }
    batch_count += result->batch_count;
    requested_count += result->requested_count;
    result_count += result->result_count;
    fallback_lookup_count += result->fallback_lookup_count;
}

[[nodiscard]] std::string
BackendSourceRpcService::generated_type_file(const std::vector<core::DataTypeDescriptor>& types, std::string_view relative_path, std::shared_ptr<const core::contracts::IProjectQuery> query, const core::DataTypeFileBinding* known_binding, std::shared_ptr<const SourceProjectMetadata> metadata, std::shared_ptr<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>
                        shared_type_cache, const core::GeneratedSourceFile* file_layout, core::SourceMaterializedFile* materialized_output) const {
    if (!query)
        throw RpcError{-32001, "Global Search type rendering requires its pinned project query."};
    std::optional<core::DataTypeFileBinding> queried_binding;
    if (known_binding == nullptr) {
        auto selected_binding = query->data_type_file_by_path(relative_path);
        if (!selected_binding)
            throw RpcError{-32001, "Unable to resolve the selected generated type file: " +
                                       selected_binding.error().message};
        if (!*selected_binding)
            throw RpcError{-32001, "The selected generated type file is no longer present in the pinned query."};
        queried_binding = std::move(**selected_binding);
        known_binding = std::addressof(*queried_binding);
    } else if (known_binding->relative_path != relative_path) {
        throw RpcError{-32001, "The selected generated type-file binding does not match its source-map path."};
    }

    // A small per-render cache shares selected parent descriptors and each referenced type across dependency
    // discovery and C++ spelling, avoiding both whole-catalog copies and repeated hydration of the same event.
    auto type_cache =
        shared_type_cache
            ? std::move(shared_type_cache)
            : std::make_shared<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>();
    type_cache->reserve(type_cache->size() + types.size() + 32U);
    for (const auto& type : types)
        type_cache->try_emplace(type.id, type);
    const auto find_type = [query, type_cache, metadata](std::string_view id) -> const core::DataTypeDescriptor* {
        const std::string key{id};
        if (const auto found = type_cache->find(key); found != type_cache->end())
            return found->second ? std::addressof(*found->second) : nullptr;
        if (metadata) {
            const auto indexed = metadata->type_indices.find(id);
            if (indexed != metadata->type_indices.end())
                return std::addressof(metadata->data_types[indexed->second]);
        }
        auto selected = query->data_type(id);
        const auto [inserted, unused] = type_cache->emplace(key, std::move(selected));
        static_cast<void>(unused);
        return inserted->second ? std::addressof(*inserted->second) : nullptr;
    };

    std::vector<std::string> pending_type_ids;
    for (const auto& type : types) {
        if (!type.element_type.empty())
            pending_type_ids.push_back(type.element_type);
        for (const auto& field : type.fields)
            pending_type_ids.push_back(field.type_id);
        if (type.function_signature) {
            if (!type.function_signature->return_type.empty())
                pending_type_ids.push_back(type.function_signature->return_type);
            for (const auto& parameter : type.function_signature->parameters)
                pending_type_ids.push_back(parameter.type_id);
        }
    }
    if (!metadata) {
        telemetry::Span dependency_span{"source.type_file.dependency_prefetch", telemetry::current_operation_id(),
                                        telemetry::SpanKind::internal, "source"};
        const std::unordered_set<std::string> owner_type_ids;
        std::size_t batch_count{};
        std::size_t requested_count{};
        std::size_t result_count{};
        std::size_t fallback_lookup_count{};
        prefetch_type_descriptor_closure(query, owner_type_ids, pending_type_ids, *type_cache, dependency_span,
                                         batch_count, requested_count, result_count, fallback_lookup_count);
        dependency_span.attribute("recode.source.type_file.dependency.requested_count",
                                  static_cast<std::int64_t>(requested_count));
        dependency_span.attribute("recode.source.type_file.dependency.result_count",
                                  static_cast<std::int64_t>(result_count));
        dependency_span.attribute("recode.source.type_file.dependency.batch_count",
                                  static_cast<std::int64_t>(batch_count));
        dependency_span.attribute("recode.source.type_file.dependency.fallback_lookup_count",
                                  static_cast<std::int64_t>(fallback_lookup_count));
        dependency_span.result("type_dependencies_loaded");
    }
    std::unordered_set<std::string> visited_type_ids;
    std::vector<std::string> emitted_dependency_ids;
    for (std::size_t next = 0U; next < pending_type_ids.size(); ++next) {
        const auto& type_id = pending_type_ids[next];
        if (type_id.empty() || !visited_type_ids.emplace(type_id).second)
            continue;
        const auto type = find_type(type_id);
        if (!type)
            continue;
        // Pointer and array wrappers emit no declaration in the header, so follow their element chain before
        // asking SQLite which file contributes an include, matching GeneratedSourceTextBuilder's rule.
        if (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) {
            if (!type->element_type.empty())
                pending_type_ids.push_back(type->element_type);
        } else {
            emitted_dependency_ids.push_back(type->id);
        }
    }

    auto memberships = query->data_type_file_paths_for_types(emitted_dependency_ids);
    if (!memberships)
        throw RpcError{-32001,
                       "Unable to resolve generated type-header dependencies: " + memberships.error().message};
    std::map<std::string, core::DataTypeFileBinding> bindings_by_path;
    const auto& own_binding = *known_binding;
    bindings_by_path.emplace(own_binding.relative_path, own_binding);
    for (const auto& membership : *memberships) {
        if (membership.relative_path == relative_path)
            continue;
        auto& binding = bindings_by_path[membership.relative_path];
        binding.id = membership.file_id;
        binding.relative_path = membership.relative_path;
        binding.type_ids.push_back(membership.type_id);
    }
    std::vector<core::DataTypeFileBinding> bounded_bindings;
    bounded_bindings.reserve(bindings_by_path.size());
    for (auto& [path, binding] : bindings_by_path) {
        static_cast<void>(path);
        bounded_bindings.push_back(std::move(binding));
    }
    // The runtime owns the indexed reads above, then hands the selected file closure to the materialization
    // service. Keep the RPC path bounded: no project-wide catalog is copied, and write-only publication skips
    // source-map construction while using the same canonical file renderer as navigation requests.
    core::SourceMaterializationInput input;
    input.project_id = context_.project_state.descriptor.id;
    input.project_revision = source_version();
    input.target_pointer_size = target_pointer_size();
    input.target_wchar_size = target_wchar_size();
    input.file_generation = std::max<std::uint64_t>(1U, input.project_revision);
    input.source_identity = file_layout != nullptr
                                ? core::SourceFileIdentity{core::SourceFileIdentityKind::generated_layout,
                                                           file_layout->id}
                                : core::SourceFileIdentity{core::SourceFileIdentityKind::data_type_binding,
                                                           known_binding->id};
    std::optional<core::GeneratedSourceFile> legacy_layout;
    if (file_layout != nullptr) {
        input.file = *file_layout;
    } else {
        // A missing generic layout means this imported file still uses its legacy ordered binding. Preserve that
        // order explicitly; the default GeneratedSourceFile mode is automatic and would otherwise sort every
        // declaration by name after any local type mutation.
        legacy_layout = source::GeneratedSourceTextBuilder::manual_layout_from_type_file_binding(*known_binding);
        input.file = *legacy_layout;
    }
    if (input.file.id.empty())
        input.file.id = known_binding->id;
    input.file.relative_path = std::string{relative_path};
    input.file.kind = core::GeneratedSourceFileKind::header;
    std::unordered_set<std::string> selected_type_ids;
    selected_type_ids.reserve(types.size());
    for (const auto& type : types)
        selected_type_ids.emplace(type.id);
    std::erase_if(input.file.members, [&](const auto& member) {
        return member.entity_kind != core::GeneratedSourceEntityKind::data_type ||
               !selected_type_ids.contains(member.entity_id);
    });
    if (input.file.members.empty() && !legacy_layout)
        for (const auto& type : types)
            input.file.members.push_back(core::GeneratedSourceFileMember{
                core::GeneratedSourceEntityKind::data_type, type.id, core::GeneratedSourceEntityRole::declaration});
    input.file.revision = known_binding->revision;
    input.type_files = std::move(bounded_bindings);
    input.types.reserve(type_cache->size());
    for (const auto& [type_id, type] : *type_cache) {
        static_cast<void>(type_id);
        if (type)
            input.types.push_back(*type);
    }
    apply_current_namespace_paths(input, query);
    input.include_source_map = false;

    const auto& materializer = *context_.materialization_service;
    const auto output = materializer.materialize(input, {});
    if (!output)
        throw RpcError{-32001, "Unable to materialize the selected type header: " + output.error().message};
    if (output->files.size() != 1U)
        throw RpcError{-32001, "Source materialization did not return exactly one type header."};
    if (materialized_output != nullptr)
        *materialized_output = output->files.front();
    return output->files.front().content;
}

[[nodiscard]] std::vector<source::SourceTreeGlobalFile>
BackendSourceRpcService::prepare_default_global_sources(const std::map<std::string, GeneratedGlobalSymbol>& symbols, const std::shared_ptr<const core::contracts::IProjectQuery>& pinned_query, const std::shared_ptr<const SourceProjectMetadata>& metadata, const std::map<std::string, std::string>& global_aliases) const {
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before assigning generated global shards."};
    const auto query = pinned_query ? pinned_query : context_.project_state.facade->query();
    if (!query)
        throw RpcError{-32001, "Unable to query current generated global ownership."};

    std::map<std::size_t, core::GeneratedSourceFile> files_by_shard;
    std::optional<std::string> after_path;
    do {
        const auto page = query->generated_source_file_page({.path_prefix = "globals/default",
                                                             .after_path = after_path,
                                                             .limit = 100U,
                                                             .kind = core::GeneratedSourceFileKind::header});
        if (!page)
            throw RpcError{-32001, "Unable to page generated global shards: " + page.error().message};
        for (const auto& summary : page->files) {
            const auto file = query->generated_source_file(summary.id);
            if (!file)
                throw RpcError{-32001, "Unable to read generated global shard: " + file.error().message};
            if (!file->has_value())
                throw RpcError{-32001, "Generated global shard disappeared during source publication."};
            const auto shard = GeneratedSourceRepository::global_shard_index_from_path(
                file->value().relative_path, context_.project_state.descriptor.rootPath);
            if (shard)
                files_by_shard.insert_or_assign(*shard, file->value());
        }
        after_path = page->next_after_path;
    } while (after_path.has_value());

    auto ownership = context_.materialization_service->normalize_global_shard_ownership(
        core::SourceMaterializationGlobalShardOwnershipRequest{
            .files_by_shard = std::move(files_by_shard),
            .canonical_alias_for_identity = [&global_aliases](const std::string& id)
                -> std::optional<std::string> {
                const auto alias = global_aliases.find(id);
                return alias == global_aliases.end() ? std::nullopt : std::optional{alias->second};
            },
        });
    if (!ownership)
        throw RpcError{-32001, "Unable to normalize generated global ownership: " + ownership.error().message};
    files_by_shard = std::move(ownership->files_by_shard);
    std::set<std::size_t> changed_shards = std::move(ownership->changed_shards);
    auto existing_global_owners = std::move(ownership->existing_global_owner_ids);

    // Imported default headers can outlive an artifact-only descriptor after its owner artifact is evicted or
    // refreshed. Rehydrate only the missing members from indexed project symbols/artifacts; prune a membership
    // only when neither durable source can resolve it, so one orphan cannot make every source-tree request fail.
    std::map<std::string, GeneratedGlobalSymbol, std::less<>> recovered_global_symbols;
    for (auto& [index, file] : files_by_shard) {
        std::vector<std::string> missing_member_ids;
        std::unordered_set<std::string> seen_missing_member_ids;
        for (const auto& member : file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                member.role != core::GeneratedSourceEntityRole::declaration || symbols.contains(member.entity_id) ||
                recovered_global_symbols.contains(member.entity_id))
                continue;
            if (seen_missing_member_ids.emplace(member.entity_id).second)
                missing_member_ids.push_back(member.entity_id);
        }
        constexpr auto recovery_batch_size = core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
        for (std::size_t offset{}; offset < missing_member_ids.size(); offset += recovery_batch_size) {
            const auto count = std::min(recovery_batch_size, missing_member_ids.size() - offset);
            const auto recovered = project_global_symbols_by_identity(
                query, std::span<const std::string>{missing_member_ids}.subspan(offset, count));
            recovered_global_symbols.insert(recovered.begin(), recovered.end());
        }
        std::vector<std::string> artifact_missing_ids;
        artifact_missing_ids.reserve(missing_member_ids.size());
        for (const auto& id : missing_member_ids)
            if (!recovered_global_symbols.contains(id))
                artifact_missing_ids.push_back(id);
        if (!artifact_missing_ids.empty()) {
            const auto recovered = recover_global_symbols_from_durable_artifacts(query, artifact_missing_ids);
            recovered_global_symbols.insert(recovered.begin(), recovered.end());
        }
        const auto previous_member_count = file.members.size();
        std::erase_if(file.members, [&](const auto& member) {
            return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                   member.role == core::GeneratedSourceEntityRole::declaration &&
                   !symbols.contains(member.entity_id) && !recovered_global_symbols.contains(member.entity_id);
        });
        if (file.members.size() != previous_member_count)
            changed_shards.emplace(index);
    }

    std::vector<core::GeneratedSourceFileMember> global_members;
    global_members.reserve(symbols.size());
    for (const auto& [id, symbol] : symbols) {
        static_cast<void>(symbol);
        if (global_aliases.contains(id))
            continue;
        global_members.push_back(
            {core::GeneratedSourceEntityKind::global, id, core::GeneratedSourceEntityRole::declaration});
    }
    std::map<core::GeneratedSourceFileMember, std::string> current_owners;
    constexpr auto owner_page_size = core::contracts::maximum_generated_source_member_owner_batch_size;
    for (std::size_t offset = 0U; offset < global_members.size(); offset += owner_page_size) {
        const auto count = std::min(owner_page_size, global_members.size() - offset);
        const auto owners = query->generated_source_member_owners(
            std::span<const core::GeneratedSourceFileMember>{global_members}.subspan(offset, count));
        if (!owners)
            throw RpcError{-32001, "Unable to resolve generated global owners: " + owners.error().message};
        for (const auto& owner : *owners)
            current_owners.emplace(owner.member, owner.file_id);
    }
    // Imported generated-file snapshots can predate the reverse member-owner projection. Re-emit only the
    // affected bounded shard so the durable file-membership event repairs that projection before editor RPCs
    // query the selected global by identity.
    for (const auto& [index, file] : files_by_shard)
        if (std::ranges::any_of(file.members, [&](const auto& member) {
                return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                       member.role == core::GeneratedSourceEntityRole::declaration &&
                       symbols.contains(member.entity_id) && !current_owners.contains(member);
            }))
            changed_shards.emplace(index);

    bool has_default_file{};
    for (const auto& [index, file] : files_by_shard) {
        has_default_file = has_default_file || index == 0U;
        const auto global_count = std::ranges::count_if(file.members, [](const auto& member) {
            return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                   member.role == core::GeneratedSourceEntityRole::declaration;
        });
        if (global_count > GeneratedSourceRepository::default_global_file_member_limit)
            throw RpcError{-32001, "A default global shard already exceeds its 1000-member capacity."};
    }
    if (!has_default_file) {
        core::GeneratedSourceFile file;
        file.id = "global-shard.default";
        file.relative_path = GeneratedSourceRepository::global_header_relative_path().generic_string();
        file.kind = core::GeneratedSourceFileKind::header;
        files_by_shard.emplace(0U, std::move(file));
        changed_shards.emplace(0U);
    }

    std::map<std::size_t, std::size_t> global_counts;
    for (const auto& [index, file] : files_by_shard)
        global_counts.emplace(index,
                              static_cast<std::size_t>(std::ranges::count_if(file.members, [](const auto& member) {
                                  return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                                         member.role == core::GeneratedSourceEntityRole::declaration;
                              })));
    const auto shard_plan = context_.materialization_service->plan_global_source_shards(
        core::SourceMaterializationGlobalShardPlanRequest{
            .candidate_count = symbols.size(),
            .visit_candidates = [&symbols](const auto& visit) {
                for (const auto& [unused_id, symbol] : symbols) {
                    static_cast<void>(unused_id);
                    visit(symbol);
                }
            },
            .existing_member_counts = std::move(global_counts),
            .is_alias = [&global_aliases](std::string_view id) {
                return global_aliases.contains(std::string{id});
            },
            .has_indexed_owner = [&current_owners](std::string_view id) {
                return current_owners.contains(core::GeneratedSourceFileMember{
                    core::GeneratedSourceEntityKind::global, std::string{id},
                    core::GeneratedSourceEntityRole::declaration});
            },
            .has_legacy_file_owner = [&existing_global_owners](std::string_view id) {
                return existing_global_owners.contains(std::string{id});
            },
            .maximum_candidates = 1000000U,
            .maximum_members_per_shard = GeneratedSourceRepository::default_global_file_member_limit,
        });
    if (!shard_plan)
        throw RpcError{-32001, "Unable to assign generated global shards: " + shard_plan.error().message};
    for (const auto& assignment : shard_plan->assignments) {
        if (assignment.symbol == nullptr)
            throw RpcError{-32001, "Generated global shard plan contains an invalid symbol reference."};
        const auto append_shard = assignment.shard_index;
        auto file = files_by_shard.find(append_shard);
        if (file == files_by_shard.end()) {
            core::GeneratedSourceFile next;
            next.id = "global-shard." +
                      GeneratedSourceRepository::global_shard_relative_path(append_shard).stem().string();
            next.relative_path =
                GeneratedSourceRepository::global_shard_relative_path(append_shard).generic_string();
            next.kind = core::GeneratedSourceFileKind::header;
            files_by_shard.insert_or_assign(append_shard, std::move(next));
            changed_shards.emplace(append_shard);
            file = files_by_shard.find(append_shard);
        }
        file->second.members.push_back({core::GeneratedSourceEntityKind::global, assignment.symbol->id,
                                        core::GeneratedSourceEntityRole::declaration});
        changed_shards.emplace(append_shard);
    }

    std::vector<core::GeneratedSourceFile> changed_files;
    changed_files.reserve(changed_shards.size());
    for (const auto index : changed_shards)
        changed_files.push_back(files_by_shard.at(index));
    for (std::size_t offset = 0U; offset < changed_files.size(); offset += 256U) {
        const auto end = std::min(changed_files.size(), offset + 256U);
        std::vector<core::GeneratedSourceFile> batch;
        batch.reserve(end - offset);
        for (auto index = offset; index < end; ++index)
            batch.push_back(changed_files[index]);
        const auto committed =
            context_.project_state.facade->mutate_generated_source_files(std::move(batch), {}, std::nullopt);
        if (!committed)
            throw RpcError{-32001,
                           "Unable to persist append-only global shard assignments: " + committed.error().message};
    }

    std::vector<source::SourceTreeGlobalFile> result;
    result.reserve(files_by_shard.size());
    std::vector<std::string> shard_paths;
    shard_paths.reserve(files_by_shard.size());
    for (const auto& [index, file] : files_by_shard) {
        static_cast<void>(index);
        shard_paths.push_back(file.relative_path);
    }
    for (const auto& [index, file] : files_by_shard) {
        std::map<std::string, GeneratedGlobalSymbol> shard_symbols;
        for (const auto& member : file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                member.role != core::GeneratedSourceEntityRole::declaration)
                continue;
            const auto symbol = symbols.find(member.entity_id);
            if (symbol != symbols.end())
                shard_symbols.emplace(symbol->first, symbol->second);
            else if (const auto recovered = recovered_global_symbols.find(member.entity_id);
                     recovered != recovered_global_symbols.end())
                shard_symbols.emplace(recovered->first, recovered->second);
        }
        std::string text;
        std::optional<core::SourceMaterializedFile> materialized;
        const bool mixed_file = std::ranges::any_of(file.members, [](const auto& member) {
            return member.entity_kind != core::GeneratedSourceEntityKind::global;
        });
        if (mixed_file) {
            core::SourceMaterializedFile output;
            static_cast<void>(publish_mixed_header_file_layout(file, std::nullopt, {}, false,
                                                              std::addressof(output)));
            text = output.content;
            materialized = std::move(output);
        } else {
            core::SourceMaterializedFile output;
            text = generated_global_file(shard_symbols, pinned_query, metadata, {}, {}, std::addressof(file),
                                         std::addressof(output));
            if (index == 0U && shard_paths.size() > 1U) {
                std::vector<std::string> later_shards(shard_paths.begin() + 1, shard_paths.end());
                text += "\n" + source::GeneratedSourceTextBuilder::render_global_index_file(later_shards);
            }
            output.content = text;
            output.content_digest = "sha256:" + core::sha256_digest_hex(output.content);
            materialized = std::move(output);
        }
        result.push_back({file.id, file.relative_path, std::move(text), std::move(materialized)});
    }
    return result;
}

[[nodiscard]] std::string
BackendSourceRpcService::generated_global_file(const std::map<std::string, GeneratedGlobalSymbol>& symbols, std::shared_ptr<const core::contracts::IProjectQuery> project_query, std::shared_ptr<const SourceProjectMetadata> metadata, std::string_view renamed_symbol_id, std::string_view renamed_symbol_name, const core::GeneratedSourceFile* file_layout, core::SourceMaterializedFile* materialized_output) const {
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before materializing a generated global header."};
    const auto selected_query = project_query ? project_query : context_.project_state.facade->query();
    const auto query = selected_query ? selected_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin the generated global header's project query."};
    if (!metadata)
        metadata = cached_source_project_metadata(query);
    const auto global_source_text_context = generated_source_text_context(query, metadata, false);

    std::map<std::string, GeneratedGlobalSymbol> effective_symbols = symbols;
    if (file_layout != nullptr) {
        std::vector<std::string> member_ids;
        member_ids.reserve(file_layout->members.size());
        for (const auto& member : file_layout->members)
            if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                member.role == core::GeneratedSourceEntityRole::declaration &&
                effective_symbols.contains(member.entity_id))
                member_ids.push_back(member.entity_id);
        // Cached artifact metadata can lag behind namespace moves. Refresh the durable snapshots for only this
        // file's members in one bounded set query before rendering their current names and namespace paths.
        constexpr auto symbol_batch_size = core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
        for (std::size_t offset{}; offset < member_ids.size(); offset += symbol_batch_size) {
            const auto count = std::min(symbol_batch_size, member_ids.size() - offset);
            const auto current_symbols = query->symbols_by_identity_checked(
                std::span<const std::string>{member_ids}.subspan(offset, count));
            if (!current_symbols)
                throw RpcError{-32001, "Unable to resolve current generated global symbols: " +
                                           current_symbols.error().message};
            for (const auto& current : *current_symbols) {
                if (auto symbol = effective_symbols.find(current.id.value()); symbol != effective_symbols.end()) {
                    symbol->second.name = current.name;
                    symbol->second.namespace_name = current.namespace_name;
                    symbol->second.namespace_id = current.namespace_id;
                }
            }
        }
    }
    apply_global_symbol_overlays(effective_symbols);
    if (!renamed_symbol_id.empty() && !renamed_symbol_name.empty())
        if (const auto symbol = effective_symbols.find(std::string{renamed_symbol_id});
            symbol != effective_symbols.end())
            symbol->second.name = std::string{renamed_symbol_name};

    core::GeneratedSourceFile effective_file;
    if (file_layout != nullptr) {
        effective_file = *file_layout;
    } else {
        effective_file.id = "generated-source:globals/default.h";
        effective_file.relative_path = "globals/default.h";
        effective_file.kind = core::GeneratedSourceFileKind::header;
        effective_file.order_mode = core::GeneratedSourceOrderMode::manual;
        std::vector<const GeneratedGlobalSymbol*> ordered_symbols;
        ordered_symbols.reserve(effective_symbols.size());
        for (const auto& [id, symbol] : effective_symbols) {
            static_cast<void>(id);
            ordered_symbols.push_back(std::addressof(symbol));
        }
        std::ranges::sort(ordered_symbols, [](const auto* left, const auto* right) {
            return std::tie(left->space, left->address, left->name, left->id) <
                   std::tie(right->space, right->address, right->name, right->id);
        });
        for (const auto* symbol : ordered_symbols)
            effective_file.members.push_back({core::GeneratedSourceEntityKind::global, symbol->id,
                                              core::GeneratedSourceEntityRole::declaration});
    }
    if (effective_file.kind != core::GeneratedSourceFileKind::header)
        throw RpcError{-32602, "Generated global declarations require a header file."};

    // File membership is durable, while artifact-only global descriptors are kept in a bounded runtime cache.
    // Recover only members missing from that cache, by stable symbol identity first and by their synthetic
    // address identity second. The indexed batch keeps a cache miss proportional to this file, not the project.
    std::vector<std::string> missing_symbol_ids;
    std::unordered_set<std::string> seen_missing_symbol_ids;
    for (const auto& member : effective_file.members) {
        if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
            member.role != core::GeneratedSourceEntityRole::declaration ||
            effective_symbols.contains(member.entity_id))
            continue;
        if (seen_missing_symbol_ids.emplace(member.entity_id).second)
            missing_symbol_ids.push_back(member.entity_id);
    }
    constexpr auto symbol_lookup_batch_size = core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
    for (std::size_t offset{}; offset < missing_symbol_ids.size(); offset += symbol_lookup_batch_size) {
        const auto count = std::min(symbol_lookup_batch_size, missing_symbol_ids.size() - offset);
        const auto recovered = project_global_symbols_by_identity(
            query, std::span<const std::string>{missing_symbol_ids}.subspan(offset, count));
        for (const auto& [id, symbol] : recovered)
            effective_symbols.try_emplace(id, symbol);
    }
    std::vector<std::string> artifact_missing_ids;
    artifact_missing_ids.reserve(missing_symbol_ids.size());
    for (const auto& id : missing_symbol_ids)
        if (!effective_symbols.contains(id))
            artifact_missing_ids.push_back(id);
    if (!artifact_missing_ids.empty()) {
        // Imported headers can retain address-backed members whose descriptor exists only in durable
        // decompilation artifacts. Resolve those exact IDs through the bounded reverse dependency index rather
        // than making an empty global map look like a project-wide source-tree failure.
        const auto recovered = recover_global_symbols_from_durable_artifacts(query, artifact_missing_ids);
        for (const auto& [id, symbol] : recovered)
            effective_symbols.try_emplace(id, symbol);
    }
    apply_global_symbol_overlays(effective_symbols);

    core::SourceMaterializationInput input;
    input.project_id = context_.project_state.descriptor.id;
    input.project_revision = source_version();
    input.target_pointer_size = target_pointer_size();
    input.target_wchar_size = target_wchar_size();
    input.file_generation = std::max<std::uint64_t>(1U, input.project_revision);
    input.source_identity = {core::SourceFileIdentityKind::generated_layout, effective_file.id};
    input.overlay_revision = input.project_revision;
    input.file = effective_file;
    input.include_source_map = false;
    std::unordered_set<std::string> owner_type_ids;
    std::vector<std::string> pending_type_ids;
    std::unordered_set<std::string> rendered_global_ids;
    std::vector<core::GeneratedSourceFileMember> rendered_global_members;
    rendered_global_members.reserve(input.file.members.size());
    owner_type_ids.reserve(effective_symbols.size());
    pending_type_ids.reserve(effective_symbols.size());
    // A recovered data symbol whose address is also an exact code entry is an overlapping data/code
    // interpretation, not storage that can be declared alongside the function. Resolve the bounded file's
    // distinct addresses through the function-entry index before rendering declarations.
    std::map<std::string, std::map<std::uint64_t, core::Address>, std::less<>> global_addresses_by_space;
    for (const auto& member : input.file.members) {
        if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
            member.role != core::GeneratedSourceEntityRole::declaration)
            continue;
        const auto symbol = effective_symbols.find(member.entity_id);
        if (symbol == effective_symbols.end())
            continue;
        const auto& global = symbol->second;
        global_addresses_by_space[global.space].try_emplace(
            global.address, core::Address{core::AddressSpaceId{global.space}, global.address});
    }
    std::set<std::pair<std::string, std::uint64_t>> function_entry_addresses;
    constexpr auto function_entry_lookup_batch_size =
        core::contracts::maximum_function_prototype_lookup_batch_size;
    for (const auto& [space, address_index] : global_addresses_by_space) {
        std::vector<core::Address> addresses;
        addresses.reserve(address_index.size());
        for (const auto& [offset, address] : address_index) {
            static_cast<void>(offset);
            addresses.push_back(address);
        }
        for (std::size_t offset{}; offset < addresses.size(); offset += function_entry_lookup_batch_size) {
            const auto count = std::min(function_entry_lookup_batch_size, addresses.size() - offset);
            const auto prototypes = query->function_prototypes_at(
                std::span<const core::Address>{addresses}.subspan(offset, count));
            if (!prototypes)
                throw RpcError{-32001, "Unable to resolve global/function address overlaps: " +
                                           prototypes.error().message};
            for (const auto& prototype : *prototypes)
                function_entry_addresses.emplace(prototype.entry.space.name(), prototype.entry.offset);
        }
        static_cast<void>(space);
    }
    const auto enqueue_global_type = [&](std::string_view type_id) {
        if (!type_id.empty() && owner_type_ids.emplace(type_id).second)
            pending_type_ids.emplace_back(type_id);
    };
    for (auto& member : input.file.members) {
        if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
            member.role != core::GeneratedSourceEntityRole::declaration)
            throw RpcError{-32602, "Generated global headers accept global declarations only."};
        const auto symbol = effective_symbols.find(member.entity_id);
        if (symbol == effective_symbols.end())
            throw RpcError{-32001,
                           "A global assigned to the generated header is missing from its bounded inventory: " +
                               member.entity_id};
        if (function_entry_addresses.contains({symbol->second.space, symbol->second.address}))
            continue;
        auto rendered_symbol = symbol->second;
        rendered_symbol.id = member.entity_id;
        rendered_symbol.namespace_name =
            global_source_text_context.source_namespace_name(rendered_symbol.namespace_name);
        member.entity_id = rendered_symbol.id;
        if (!rendered_global_ids.emplace(member.entity_id).second)
            continue;
        rendered_global_members.push_back(member);
        input.globals.push_back(std::move(rendered_symbol));
        enqueue_global_type(symbol->second.type_id);
    }
    input.file.members = std::move(rendered_global_members);

    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> type_cache;
    telemetry::Span dependency_span{"source.global_header.type_dependency_prefetch",
                                    telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
    std::size_t batch_count{};
    std::size_t requested_count{};
    std::size_t result_count{};
    std::size_t fallback_lookup_count{};
    prefetch_type_descriptor_closure(query, owner_type_ids, pending_type_ids, type_cache, dependency_span,
                                     batch_count, requested_count, result_count, fallback_lookup_count);
    dependency_span.attribute("recode.source.type_dependency.requested_count",
                              static_cast<std::int64_t>(requested_count));
    dependency_span.attribute("recode.source.type_dependency.result_count",
                              static_cast<std::int64_t>(result_count));
    dependency_span.attribute("recode.source.type_dependency.batch_count", static_cast<std::int64_t>(batch_count));
    dependency_span.attribute("recode.source.type_dependency.fallback_lookup_count",
                              static_cast<std::int64_t>(fallback_lookup_count));
    dependency_span.result("bounded_type_closure_loaded");
    std::vector<std::string> emitted_type_ids;
    input.types.reserve(type_cache.size());
    emitted_type_ids.reserve(type_cache.size());
    for (const auto& [id, descriptor] : type_cache) {
        static_cast<void>(id);
        if (!descriptor)
            continue;
        input.types.push_back(*descriptor);
        if (descriptor->kind != core::DataTypeKind::pointer && descriptor->kind != core::DataTypeKind::array)
            emitted_type_ids.push_back(descriptor->id);
    }
    std::ranges::sort(input.types, {}, &core::DataTypeDescriptor::id);
    std::ranges::sort(emitted_type_ids);
    emitted_type_ids.erase(std::unique(emitted_type_ids.begin(), emitted_type_ids.end()), emitted_type_ids.end());

    constexpr auto membership_batch_size = core::contracts::maximum_project_model_type_descriptor_lookup_count;
    std::map<std::string, core::DataTypeFileBinding, std::less<>> bindings_by_path;
    for (std::size_t offset{}; offset < emitted_type_ids.size(); offset += membership_batch_size) {
        const auto count = std::min(membership_batch_size, emitted_type_ids.size() - offset);
        const auto memberships = query->data_type_file_paths_for_types(
            std::span<const std::string>{emitted_type_ids}.subspan(offset, count));
        if (!memberships)
            throw RpcError{-32001, "Unable to resolve generated type dependencies for the global header: " +
                                       memberships.error().message};
        for (const auto& membership : *memberships) {
            auto& binding = bindings_by_path[membership.relative_path];
            binding.id = membership.file_id;
            binding.relative_path = membership.relative_path;
            binding.type_ids.push_back(membership.type_id);
        }
    }
    const auto primitive = query->data_type_file("type-file.primitives");
    if (!primitive)
        throw RpcError{-32001, "Unable to resolve the primitive type header: " + primitive.error().message};
    if (primitive->has_value()) {
        const auto& selected = **primitive;
        auto& binding = bindings_by_path[selected.relative_path];
        if (binding.id.empty()) {
            binding.id = selected.id;
            binding.relative_path = selected.relative_path;
            binding.revision = selected.revision;
        }
        binding.type_ids.insert(binding.type_ids.end(), selected.type_ids.begin(), selected.type_ids.end());
        std::ranges::sort(binding.type_ids);
        binding.type_ids.erase(std::unique(binding.type_ids.begin(), binding.type_ids.end()),
                               binding.type_ids.end());
    }
    input.type_files.reserve(bindings_by_path.size());
    for (auto& [path, binding] : bindings_by_path) {
        static_cast<void>(path);
        input.type_files.push_back(std::move(binding));
    }
    if (metadata) {
        for (const auto& global : input.globals)
            if (metadata->string_global_addresses.contains(std::pair{global.space, global.address}))
                input.string_data_addresses.push_back({global.space, global.address});
    } else {
        // A selected global shard must not construct the full project metadata snapshot just to recognize string
        // roots. Probe only this bounded file's global addresses through the indexed data-object query.
        constexpr auto string_address_batch_size = core::contracts::maximum_listing_query_page_size;
        for (std::size_t offset{}; offset < input.globals.size(); offset += string_address_batch_size) {
            const auto count = std::min(string_address_batch_size, input.globals.size() - offset);
            std::vector<core::Address> addresses;
            addresses.reserve(count);
            for (std::size_t index{}; index < count; ++index) {
                const auto& global = input.globals[offset + index];
                addresses.emplace_back(core::AddressSpaceId{global.space}, global.address);
            }
            const auto roots = query->data_objects_starting_at(addresses, true);
            if (!roots) {
                if (roots.error().code == core::DiagnosticCode::unsupported)
                    break;
                throw RpcError{-32001, "Unable to resolve string roots for the selected global header: " +
                                           roots.error().message};
            }
            for (const auto& data_object : *roots)
                if (data_object.string_value)
                    input.string_data_addresses.push_back({data_object.range.start.space.name(),
                                                           data_object.range.start.offset});
        }
    }

    apply_current_namespace_paths(input, query);
    const auto& materializer = *context_.materialization_service;
    const auto output = materializer.materialize(input, {});
    if (!output)
        throw RpcError{-32001, "Unable to materialize the generated global header: " + output.error().message};
    if (output->files.size() != 1U)
        throw RpcError{-32001, "Source materialization did not return exactly one global header."};
    if (materialized_output != nullptr)
        *materialized_output = output->files.front();
    return output->files.front().content;
}

[[nodiscard]] ArtifactChangeSet
BackendSourceRpcService::publish_mixed_header_file_layout(const core::GeneratedSourceFile& file, std::optional<core::GeneratedSourceFileMember> replacement_member, std::string_view replacement_text, bool write_file, core::SourceMaterializedFile* materialized_output, bool queue_missing_function_artifacts) const {
        telemetry::Span prepare_span{"source.mixed_header.prepare", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
        prepare_span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(file.members.size()));
        if (file.kind != core::GeneratedSourceFileKind::header)
            throw RpcError{-32602, "Mixed generated entity layouts are supported only in headers."};
        if (!context_.project_state.facade)
            throw RpcError{-32001, "A project must be open before publishing a generated header."};
        const auto live_query = context_.project_state.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to pin the generated header's project query."};

        std::vector<std::string> type_ids;
        std::vector<std::string> function_ids;
        for (const auto& member : file.members) {
            if (member.role != core::GeneratedSourceEntityRole::declaration)
                throw RpcError{-32602, "Generated headers may contain declarations only."};
            if (member.entity_kind == core::GeneratedSourceEntityKind::data_type)
                type_ids.push_back(member.entity_id);
            else if (member.entity_kind == core::GeneratedSourceEntityKind::function)
                function_ids.push_back(member.entity_id);
            else if (member.entity_kind != core::GeneratedSourceEntityKind::global)
                throw RpcError{-32602, "The generated header contains an unsupported entity kind."};
        }
        prepare_span.attribute("recode.source.file.function_count", static_cast<std::int64_t>(function_ids.size()));
        prepare_span.attribute("recode.source.file.type_count", static_cast<std::int64_t>(type_ids.size()));

        core::SourceMaterializationInput input;
        input.project_id = context_.project_state.descriptor.id;
        input.project_revision = source_version();
        input.target_pointer_size = target_pointer_size();
        input.target_wchar_size = target_wchar_size();
        input.file_generation = std::max<std::uint64_t>(1U, input.project_revision);
        input.file = file;
        input.source_identity = {core::SourceFileIdentityKind::generated_layout, file.id};
        input.overlay_revision = input.project_revision;
        input.include_source_map =
            false; // Publication is write-only; navigation builds a generation-pinned map on demand.
        input.replacement_member = replacement_member;
        input.replacement_source = std::string{replacement_text};

        constexpr auto descriptor_batch_size = core::contracts::maximum_project_model_type_descriptor_lookup_count;
        std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> type_cache;
        type_cache.reserve(type_ids.size() + function_ids.size() * 3U + 32U);
        for (std::size_t offset{}; offset < type_ids.size(); offset += descriptor_batch_size) {
            const auto count = std::min(descriptor_batch_size, type_ids.size() - offset);
            const auto descriptors =
                query->data_types_by_identity_checked(std::span<const std::string>{type_ids}.subspan(offset, count));
            if (!descriptors)
                throw RpcError{-32001,
                               "Unable to read types owned by the generated header: " + descriptors.error().message};
            for (const auto& descriptor : *descriptors)
                type_cache.insert_or_assign(descriptor.id, descriptor);
        }
        if (type_cache.size() < type_ids.size())
            throw RpcError{-32001, "A type assigned to the generated header no longer exists."};

        std::map<std::string, GeneratedGlobalSymbol> globals;
        const auto retained_globals = context_.source_state.repository.generated_global_symbols();
        for (const auto& member : file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::global)
                continue;
            std::optional<GeneratedGlobalSymbol> symbol;
            if (retained_globals) {
                if (const auto found = retained_globals->symbols.find(member.entity_id);
                    found != retained_globals->symbols.end())
                    symbol = found->second;
            }
            if (!symbol)
                symbol = project_global_symbol(query, member.entity_id);
            if (!symbol)
                throw RpcError{-32001,
                               "Unable to read global member " + member.entity_id + " for the generated header."};
            globals.emplace(member.entity_id, std::move(*symbol));
        }
        apply_global_symbol_overlays(globals);
        input.globals.reserve(globals.size());
        std::unordered_set<std::string> owner_type_ids;
        std::unordered_set<std::string> scheduled_type_ids;
        std::vector<std::string> pending_type_ids;
        owner_type_ids.reserve(type_ids.size());
        scheduled_type_ids.reserve(type_ids.size() + globals.size() + function_ids.size() * 4U);
        pending_type_ids.reserve(type_ids.size() + globals.size() + function_ids.size() * 4U);
        const auto enqueue_type = [&](std::string_view id) {
            if (!id.empty() && scheduled_type_ids.emplace(id).second)
                pending_type_ids.emplace_back(id);
        };
        for (const auto& id : type_ids) {
            owner_type_ids.emplace(id);
            enqueue_type(id);
        }
        for (const auto& [id, symbol] : globals) {
            static_cast<void>(id);
            input.globals.push_back(symbol);
            enqueue_type(symbol.type_id);
        }

        std::vector<core::FunctionSnapshot> functions;
        std::vector<core::SourceMaterializationFunctionArtifact> function_artifacts;
        constexpr auto function_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
        telemetry::Span function_snapshot_span{"source.mixed_header.function_snapshot_read",
                                               telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                               "source"};
        for (std::size_t offset{}; offset < function_ids.size(); offset += function_batch_size) {
            const auto count = std::min(function_batch_size, function_ids.size() - offset);
            const auto selected = query->function_snapshots_by_identity(
                std::span<const std::string>{function_ids}.subspan(offset, count));
            if (!selected)
                throw RpcError{-32001,
                               "Unable to read function members of the generated header: " + selected.error().message};
            functions.insert(functions.end(), selected->begin(), selected->end());
        }
        function_snapshot_span.attribute("recode.source.file.function_count",
                                         static_cast<std::int64_t>(functions.size()));
        function_snapshot_span.result("function_snapshots_loaded");
        function_snapshot_span.end();
        if (functions.size() != function_ids.size())
            throw RpcError{-32001, "A function assigned to the generated header no longer exists."};
        std::ranges::sort(functions, {}, [](const auto& function) { return function.key.entity.value(); });
        function_artifacts.reserve(functions.size());
        telemetry::Span function_artifact_span{"source.mixed_header.function_artifacts",
                                               telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                               "source"};
        function_artifact_span.attribute("recode.source.function.artifact_build_mode", "source_text");
        std::size_t function_artifact_source_bytes{};
        for (const auto& function : functions) {
            if (function.signature) {
                enqueue_type(function.signature->return_type.value());
                for (const auto& parameter : function.signature->parameters)
                    enqueue_type(parameter.type.value());
            }
            const auto artifact = generated_function_artifact(function, nullptr, nullptr, query, nullptr,
                                                              queue_missing_function_artifacts, false,
                                                              source::GeneratedFunctionArtifactBuildMode::source_text);
            if (!artifact)
                throw MissingGeneratedFunctionArtifact{function.key.entity.value(), "header"};
            if (artifact->signature) {
                enqueue_type(artifact->signature->return_type.value());
                for (const auto& parameter : artifact->signature->parameters)
                    enqueue_type(parameter.type.value());
            }
            function_artifact_source_bytes += artifact->source.size();
            input.function_artifacts.push_back({function.key.entity.value(), artifact->source, artifact->signature});
        }
        function_artifact_span.attribute("recode.source.file.artifact_count",
                                         static_cast<std::int64_t>(input.function_artifacts.size()));
        function_artifact_span.attribute("recode.source.file.artifact_source_bytes",
                                         static_cast<std::int64_t>(function_artifact_source_bytes));
        function_artifact_span.result("source_text_artifacts_loaded");
        function_artifact_span.end();
        input.functions = std::move(functions);
        telemetry::Span function_dependency_span{"source.mixed_header.function_dependencies",
                                                 telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                 "source"};
        populate_function_dependency_snapshots(input, query);
        function_dependency_span.attribute("recode.source.file.function_count",
                                           static_cast<std::int64_t>(input.function_dependencies.size()));
        function_dependency_span.result("skipped_declaration_file");
        function_dependency_span.end();

        telemetry::Span dependency_span{"source.mixed_header.type_dependency_prefetch",
                                        telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        std::size_t batch_count{};
        std::size_t requested_count{};
        std::size_t result_count{};
        std::size_t fallback_lookup_count{};
        prefetch_type_descriptor_closure(query, owner_type_ids, pending_type_ids, type_cache, dependency_span,
                                         batch_count, requested_count, result_count, fallback_lookup_count);
        dependency_span.attribute("recode.source.type_dependency.requested_count",
                                  static_cast<std::int64_t>(requested_count));
        dependency_span.attribute("recode.source.type_dependency.result_count",
                                  static_cast<std::int64_t>(result_count));
        dependency_span.attribute("recode.source.type_dependency.batch_count", static_cast<std::int64_t>(batch_count));
        dependency_span.attribute("recode.source.type_dependency.fallback_lookup_count",
                                  static_cast<std::int64_t>(fallback_lookup_count));
        dependency_span.result("bounded_type_closure_loaded");
        dependency_span.end();
        input.types.reserve(type_cache.size());
        std::vector<std::string> emitted_type_ids;
        emitted_type_ids.reserve(type_cache.size());
        for (const auto& [type_id, descriptor] : type_cache) {
            static_cast<void>(type_id);
            if (!descriptor)
                continue;
            input.types.push_back(*descriptor);
            if (descriptor->kind != core::DataTypeKind::pointer && descriptor->kind != core::DataTypeKind::array)
                emitted_type_ids.push_back(descriptor->id);
        }
        std::ranges::sort(input.types, {}, &core::DataTypeDescriptor::id);
        std::ranges::sort(emitted_type_ids);
        emitted_type_ids.erase(std::unique(emitted_type_ids.begin(), emitted_type_ids.end()), emitted_type_ids.end());

        std::map<std::string, core::DataTypeFileBinding, std::less<>> bindings_by_path;
        if (!type_ids.empty()) {
            core::DataTypeFileBinding selected_binding;
            selected_binding.id = file.id;
            selected_binding.relative_path = file.relative_path;
            selected_binding.revision = file.revision;
            selected_binding.type_ids = type_ids;
            bindings_by_path.emplace(selected_binding.relative_path, std::move(selected_binding));
        }
        for (std::size_t offset{}; offset < emitted_type_ids.size(); offset += descriptor_batch_size) {
            const auto count = std::min(descriptor_batch_size, emitted_type_ids.size() - offset);
            const auto memberships = query->data_type_file_paths_for_types(
                std::span<const std::string>{emitted_type_ids}.subspan(offset, count));
            if (!memberships)
                throw RpcError{-32001, "Unable to resolve generated type dependencies for the mixed header: " +
                                           memberships.error().message};
            for (const auto& membership : *memberships) {
                if (membership.relative_path == file.relative_path)
                    continue;
                auto& binding = bindings_by_path[membership.relative_path];
                binding.id = membership.file_id;
                binding.relative_path = membership.relative_path;
                binding.type_ids.push_back(membership.type_id);
            }
        }
        const auto primitive = query->data_type_file("type-file.primitives");
        if (!primitive)
            throw RpcError{-32001, "Unable to resolve the primitive type header: " + primitive.error().message};
        if (primitive->has_value()) {
            const auto& binding = **primitive;
            auto& selected = bindings_by_path[binding.relative_path];
            if (selected.id.empty()) {
                selected.id = binding.id;
                selected.relative_path = binding.relative_path;
                selected.revision = binding.revision;
                selected.type_ids = binding.type_ids;
            }
        }
        input.type_files.reserve(bindings_by_path.size());
        for (auto& [path, binding] : bindings_by_path) {
            static_cast<void>(path);
            input.type_files.push_back(std::move(binding));
        }

        const auto metadata = cached_source_project_metadata(query);
        if (metadata) {
            for (const auto& [id, symbol] : globals) {
                static_cast<void>(id);
                if (metadata->string_global_addresses.contains(std::pair{symbol.space, symbol.address}))
                    input.string_data_addresses.push_back({symbol.space, symbol.address});
            }
        }

        if (file.relative_path == GeneratedSourceRepository::global_header_relative_path().generic_string()) {
            std::optional<std::string> after_path;
            do {
                const auto page = query->generated_source_file_page({.path_prefix = "globals/default_",
                                                                     .after_path = after_path,
                                                                     .limit = 100U,
                                                                     .kind = core::GeneratedSourceFileKind::header});
                if (!page)
                    throw RpcError{-32001, "Unable to resolve later global shards: " + page.error().message};
                for (const auto& summary : page->files) {
                    if (!GeneratedSourceRepository::global_shard_index_from_path(
                            summary.relative_path, context_.project_state.descriptor.rootPath))
                        continue;
                    if (summary.relative_path == file.relative_path)
                        continue;
                    core::GeneratedSourceFile dependency;
                    dependency.id = summary.id;
                    dependency.relative_path = summary.relative_path;
                    dependency.kind = core::GeneratedSourceFileKind::header;
                    input.additional_include_file_ids.push_back(dependency.id);
                    input.dependency_files.push_back(std::move(dependency));
                }
                after_path = page->next_after_path;
            } while (after_path.has_value());
        }

        apply_current_namespace_paths(input, query);
        prepare_span.attribute("recode.source.file.dependency_file_count",
                               static_cast<std::int64_t>(input.dependency_files.size()));
        prepare_span.attribute("recode.source.file.type_descriptor_count",
                               static_cast<std::int64_t>(input.types.size()));
        prepare_span.result("inputs_ready");
        prepare_span.end();
        const auto& materializer = *context_.materialization_service;
        telemetry::Span materialize_span{"source.mixed_header.materialize", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "source"};
        const auto output = materializer.materialize(input, {});
        materialize_span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(file.members.size()));
        materialize_span.attribute("recode.source.file.type_descriptor_count",
                                   static_cast<std::int64_t>(input.types.size()));
        materialize_span.result(output ? "materialized" : "failed");
        materialize_span.end();
        if (!output)
            throw RpcError{-32001, "Unable to materialize the mixed generated header: " + output.error().message};
        if (output->readiness == core::SourceMaterializationReadiness::native_refresh_required) {
            std::string message{"A function assigned to the generated header needs a current native source artifact."};
            if (!output->native_refresh_entities.empty()) {
                message += " Missing: ";
                constexpr std::size_t maximum_reported_entities{3U};
                const auto count = std::min(output->native_refresh_entities.size(), maximum_reported_entities);
                for (std::size_t index{}; index < count; ++index) {
                    if (index != 0U)
                        message += ", ";
                    message += output->native_refresh_entities[index];
                }
                if (output->native_refresh_entities.size() > count)
                    message += ", ...";
            }
            throw RpcError{-32001, std::move(message)};
        }
        if (output->files.size() != 1U)
            throw RpcError{-32001, "Source materialization did not return exactly one mixed header."};
        const auto& materialized = output->files.front();
        if (materialized_output != nullptr)
            *materialized_output = materialized;
        if (!write_file)
            return {};
        publish_materialized_source_file(materialized);
        ArtifactChangeSet changes;
        changes.changed_files.push_back(materialized.relative_path);
        changes.invalidated_files.push_back(materialized.relative_path);
        changes.source_version = source_version();
        changes.revision = changes.source_version;
        return changes;
    }

void BackendSourceRpcService::append_generated_file_namespace_source_map_entries(JsonValue::Array& entries, std::string_view source, const std::map<std::string, GeneratedGlobalSymbol>& symbols, const std::shared_ptr<const core::contracts::IProjectQuery>& query, const core::GeneratedSourceFile* file_layout) const {
    if (!query || !file_layout || symbols.empty())
        return;

    constexpr std::size_t maximum_namespace_prefixes{4096U};
    std::vector<std::string> namespace_paths;
    namespace_paths.reserve(std::min(symbols.size() * 2U, maximum_namespace_prefixes));
    std::unordered_set<std::string> seen_namespace_paths;
    seen_namespace_paths.reserve(namespace_paths.capacity());
    std::unordered_set<std::string_view> seen_member_namespace_paths;
    seen_member_namespace_paths.reserve(symbols.size());
    bool namespace_prefix_limit_reached{};
    for (const auto& [id, symbol] : symbols) {
        static_cast<void>(id);
        const std::string_view path{symbol.namespace_name};
        if (path.empty() || !seen_member_namespace_paths.emplace(path).second)
            continue;
        std::string prefix;
        for (std::size_t component_start{}; component_start < path.size();) {
            const auto separator = path.find("::", component_start);
            const auto component_end = separator == std::string_view::npos ? path.size() : separator;
            if (component_end == component_start)
                break;
            if (!prefix.empty())
                prefix += "::";
            prefix.append(path.substr(component_start, component_end - component_start));
            if (!seen_namespace_paths.contains(prefix)) {
                if (namespace_paths.size() >= maximum_namespace_prefixes) {
                    namespace_prefix_limit_reached = true;
                    break;
                }
                seen_namespace_paths.emplace(prefix);
                namespace_paths.push_back(prefix);
            }
            if (separator == std::string_view::npos)
                break;
            component_start = separator + 2U;
        }
        if (namespace_prefix_limit_reached)
            break;
    }
    if (namespace_paths.empty())
        return;

    const auto namespace_mappings = query->namespace_ids_by_current_paths_checked(namespace_paths);
    if (!namespace_mappings)
        throw RpcError{-32001, "Unable to resolve generated global namespace identities: " +
                                   namespace_mappings.error().message};
    std::unordered_map<std::string, core::NamespaceId> namespace_ids_by_path;
    namespace_ids_by_path.reserve(namespace_mappings->size());
    for (const auto& mapping : *namespace_mappings)
        namespace_ids_by_path.insert_or_assign(mapping.current_path, mapping.namespace_id);
    if (namespace_ids_by_path.empty())
        return;

    const auto text_context = generated_source_text_context(query, {}, false, false);
    std::vector<core::SourceMaterializationNamespaceMapTarget> targets;
    targets.reserve(namespace_ids_by_path.size());
    for (const auto& path : namespace_paths) {
        const auto namespace_id = namespace_ids_by_path.find(path);
        if (namespace_id == namespace_ids_by_path.end())
            continue;
        auto emitted_path = text_context.source_namespace_name
                                ? text_context.source_namespace_name(path)
                                : TypeRendering::source_namespace_name(path);
        if (!emitted_path.empty())
            targets.push_back({path, std::move(emitted_path), namespace_id->second});
    }
    if (targets.empty())
        return;

    const core::SourceMaterializationNamespaceBatchMapRequest request{
        .source = source,
        .targets = targets,
        .context = core::SourceMaterializationSourceMapContext{
            .file_id = file_layout->id,
            .relative_path = file_layout->relative_path,
            .file_generation = source_version(),
        },
    };
    const auto mapped = context_.materialization_service->map_namespace_declarations_batch(request);
    if (!mapped)
        throw RpcError{-32001, "Generated global namespace source mapping failed: " + mapped.error().message};
    entries.reserve(entries.size() + mapped->size());
    for (const auto& entry : *mapped)
        entries.push_back(object({
            {"range", source_range(entry.start_line, entry.start_column, entry.end_line, entry.end_column)},
            {"entityType", "namespace"},
            {"entityId", entry.namespace_id.value()},
            {"namespaceId", entry.namespace_id.value()},
            {"name", entry.name},
            {"editTarget", entry.edit_target},
            {"namespacePath", entry.namespace_path},
        }));
}

[[nodiscard]] std::map<std::string, GeneratedGlobalSymbol>
BackendSourceRpcService::generated_global_symbols_for_shard(const std::map<std::string, GeneratedGlobalSymbol>& symbols, std::size_t shard_index) {
    std::vector<const GeneratedGlobalSymbol*> ordered;
    ordered.reserve(symbols.size());
    for (const auto& [id, symbol] : symbols) {
        static_cast<void>(id);
        ordered.push_back(std::addressof(symbol));
    }
    std::ranges::sort(ordered, [](const auto* left, const auto* right) {
        return std::tie(left->space, left->address, left->name, left->id) <
               std::tie(right->space, right->address, right->name, right->id);
    });
    constexpr auto shard_limit = source::GeneratedSourceRepository::default_global_file_member_limit;
    if (shard_index > std::numeric_limits<std::size_t>::max() / shard_limit)
        return {};
    const auto begin = shard_index * shard_limit;
    if (begin >= ordered.size())
        return {};
    const auto end = std::min(ordered.size(), begin + shard_limit);
    std::map<std::string, GeneratedGlobalSymbol> result;
    for (auto index = begin; index < end; ++index)
        result.emplace(ordered[index]->id, *ordered[index]);
    return result;
}

[[nodiscard]] std::map<std::string, std::string>
BackendSourceRpcService::merge_project_global_symbols(std::map<std::string, GeneratedGlobalSymbol>& symbols, const SourceProjectMetadata& metadata) const {
    auto merged = context_.materialization_service->merge_global_symbols(
        core::SourceMaterializationGlobalSymbolMergeRequest{
            .artifact_symbols = std::move(symbols),
            .project_symbols = metadata.global_data_symbols,
            .project_type_size = [&metadata](std::string_view type_id) {
                const auto type = metadata.type_indices.find(type_id);
                return type == metadata.type_indices.end() ? 0U : metadata.data_types[type->second].size;
            },
        });
    if (!merged)
        throw RpcError{-32001, "Unable to merge generated global declarations: " + merged.error().message};
    symbols = std::move(merged->symbols);
    auto aliases = std::move(merged->aliases);
    {
        std::unique_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
        for (const auto& [alias, canonical] : aliases) {
            if (const auto current = context_.source_state.global_symbol_aliases.find(alias);
                current != context_.source_state.global_symbol_aliases.end() && current->second != canonical) {
                if (const auto reverse =
                        context_.source_state.global_symbol_aliases_by_canonical.find(current->second);
                    reverse != context_.source_state.global_symbol_aliases_by_canonical.end()) {
                    std::erase(reverse->second, alias);
                    if (reverse->second.empty())
                        context_.source_state.global_symbol_aliases_by_canonical.erase(reverse);
                }
            }
            context_.source_state.global_symbol_aliases.insert_or_assign(alias, canonical);
            auto& reverse = context_.source_state.global_symbol_aliases_by_canonical[canonical];
            if (std::ranges::find(reverse, alias) == reverse.end())
                reverse.push_back(alias);
        }
    }
    apply_global_symbol_overlays(symbols);
    return aliases;
}

void BackendSourceRpcService::apply_global_symbol_overlays(std::map<std::string, GeneratedGlobalSymbol>& symbols) const {
    for (auto& [symbol_id, symbol] : symbols) {
        const auto applied = context_.materialization_service->apply_global_symbol_overlay(
            core::SourceMaterializationGlobalSymbolOverlayRequest{
                .symbol = symbol,
                .name_override_for_identity = [this](std::string_view identity)
                    -> std::optional<std::pair<std::string, std::string>> {
                    const auto rename = context_.source_state.global_renames.find(std::string{identity});
                    return rename == context_.source_state.global_renames.end()
                               ? std::nullopt
                               : std::optional{rename->second};
                },
                .type_override_for_identity = [this](std::string_view identity) -> std::optional<std::string> {
                    const auto type = context_.source_state.global_type_overrides.find(std::string{identity});
                    return type == context_.source_state.global_type_overrides.end()
                               ? std::nullopt
                               : std::optional{type->second};
                },
                .visit_aliases = [this](std::string_view canonical_id,
                                        const std::function<bool(std::string_view)>& visitor) {
                    std::shared_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
                    const auto aliases = context_.source_state.global_symbol_aliases_by_canonical.find(
                        std::string{canonical_id});
                    if (aliases != context_.source_state.global_symbol_aliases_by_canonical.end())
                        for (const auto& alias : aliases->second)
                            if (!visitor(alias))
                                break;
                },
            });
        if (!applied)
            throw RpcError{-32001, "Unable to apply generated global overlays: " + applied.error().message};
    }
}

[[nodiscard]] std::map<std::string, GeneratedGlobalSymbol> BackendSourceRpcService::collect_generated_global_symbols() const {
    // The repository's artifact LRU is capped at 128 entries and 64 MiB, so source inventory recovery is
    // independent of the project's potentially much larger function list.
    return context_.source_state.repository.collect_cached_global_symbols();
}

[[nodiscard]] std::optional<GeneratedGlobalSymbol>
BackendSourceRpcService::project_global_symbol(const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::string_view symbol_id) const {
    const auto symbol = query ? query->symbol_by_identity(symbol_id) : std::nullopt;
    if (!symbol || (symbol->kind != core::SymbolKind::data && symbol->kind != core::SymbolKind::label) ||
        !symbol->address || symbol->name.empty())
        return std::nullopt;
    std::uint32_t size{};
    std::string type_id;
    if (symbol->data_type) {
        type_id = symbol->data_type->value();
        if (const auto type = query->data_type(type_id); type)
            size = type->size;
    }
    return GeneratedGlobalSymbol{
        symbol->id.value(),      symbol->name, std::move(type_id),    symbol->address->space.name(),
        symbol->address->offset, size,         symbol->namespace_name};
}

[[nodiscard]] std::string BackendSourceRpcService::canonical_global_symbol_id(std::string_view symbol_id) const {
    std::shared_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
    auto current = std::string{symbol_id};
    // The alias table is built from one pass over IDs and is normally one hop; the small cap also protects against
    // malformed cycles if an imported identity is reused by a later project revision.
    for (std::size_t depth{}; depth < 4U; ++depth) {
        const auto alias = context_.source_state.global_symbol_aliases.find(current);
        if (alias == context_.source_state.global_symbol_aliases.end() || alias->second == current)
            break;
        current = alias->second;
    }
    return current;
}

[[nodiscard]] std::string
BackendSourceRpcService::canonical_global_symbol_id(const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::string_view symbol_id) const {
    const auto known_alias = canonical_global_symbol_id(symbol_id);
    if (!query)
        return known_alias;
    if (known_alias != symbol_id) {
        const auto canonical_symbol = query->symbol_by_identity(known_alias);
        if (canonical_symbol &&
            (canonical_symbol->kind == core::SymbolKind::data || canonical_symbol->kind == core::SymbolKind::label))
            return known_alias;
    }
    const auto artifact_symbol = known_generated_global_symbol(query, symbol_id);
    std::string address_space;
    std::uint64_t address_offset{};
    if (artifact_symbol && !artifact_symbol->space.empty() && !artifact_symbol->name.empty()) {
        address_space = artifact_symbol->space;
        address_offset = artifact_symbol->address;
    } else {
        // Generated address identities can outlive the bounded artifact cache. Recover their canonical symbol
        // from the exact SQLite address index so moving a global file does not make its editor identity stale.
        constexpr std::string_view identity_prefix{"global."};
        const auto address_marker = symbol_id.rfind(".0x");
        if (!symbol_id.starts_with(identity_prefix) || address_marker == std::string_view::npos ||
            address_marker <= identity_prefix.size() || address_marker + 3U >= symbol_id.size())
            return known_alias;
        address_space =
            std::string{symbol_id.substr(identity_prefix.size(), address_marker - identity_prefix.size())};
        const auto hexadecimal = symbol_id.substr(address_marker + 3U);
        const auto [end, error] =
            std::from_chars(hexadecimal.data(), hexadecimal.data() + hexadecimal.size(), address_offset, 16);
        if (address_space.empty() || error != std::errc{} || end != hexadecimal.data() + hexadecimal.size())
            return known_alias;
    }
    const core::Address address{core::AddressSpaceId{address_space}, address_offset};
    const std::array<core::AddressRange, 1U> range{core::AddressRange{address, address}};
    std::optional<core::Symbol> selected;
    for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
        const auto related = query->symbols_of_kind_in_address_ranges(kind, range);
        if (!related)
            throw RpcError{-32001, "Unable to resolve address-backed global identity: " + related.error().message};
        for (const auto& candidate : *related) {
            if (!candidate.address || candidate.address->space.name() != address_space ||
                candidate.address->offset != address_offset ||
                (artifact_symbol && (candidate.name != artifact_symbol->name ||
                                     candidate.namespace_name != artifact_symbol->namespace_name)) ||
                candidate.id.value() == symbol_id)
                continue;
            const auto better = [&] {
                if (!selected)
                    return true;
                const auto candidate_rank =
                    std::tuple{candidate.data_type.has_value(), candidate.primary, candidate.source_priority};
                const auto selected_rank =
                    std::tuple{selected->data_type.has_value(), selected->primary, selected->source_priority};
                return candidate_rank > selected_rank ||
                       (candidate_rank == selected_rank && candidate.id.value() < selected->id.value());
            };
            if (better())
                selected = candidate;
        }
    }
    if (!selected || selected->address->space.name() != address_space)
        return known_alias;

    const auto selected_owner =
        query->generated_source_file_for_member(core::GeneratedSourceEntityKind::global, selected->id.value(),
                                                core::GeneratedSourceEntityRole::declaration);
    if (!selected_owner)
        throw RpcError{-32001,
                       "Unable to resolve the project global's generated file: " + selected_owner.error().message};
    if (!selected_owner->has_value())
        return known_alias;

    const auto canonical = selected->id.value();
    {
        std::unique_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
        context_.source_state.global_symbol_aliases.insert_or_assign(std::string{symbol_id}, canonical);
        auto& aliases = context_.source_state.global_symbol_aliases_by_canonical[canonical];
        if (std::ranges::find(aliases, symbol_id) == aliases.end())
            aliases.emplace_back(symbol_id);
    }
    return canonical;
}

[[nodiscard]] std::optional<core::GeneratedSourceFile>
BackendSourceRpcService::generated_global_file_owner(const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::string_view requested_id, std::string_view canonical_id, std::string& owner_member_id) const {
    owner_member_id = std::string{requested_id};
    if (!query)
        return std::nullopt;
    const auto requested = query->generated_source_file_for_member(
        core::GeneratedSourceEntityKind::global, requested_id, core::GeneratedSourceEntityRole::declaration);
    if (!requested)
        throw RpcError{-32001, "Unable to resolve global file assignment: " + requested.error().message};
    if (requested->has_value())
        return requested->value();
    if (canonical_id == requested_id)
        return std::nullopt;
    const auto canonical = query->generated_source_file_for_member(
        core::GeneratedSourceEntityKind::global, canonical_id, core::GeneratedSourceEntityRole::declaration);
    if (!canonical)
        throw RpcError{-32001, "Unable to resolve canonical global file assignment: " + canonical.error().message};
    if (!canonical->has_value())
        return std::nullopt;
    owner_member_id = std::string{canonical_id};
    return canonical->value();
}

[[nodiscard]] std::optional<std::string>
BackendSourceRpcService::generated_global_file_path(const std::shared_ptr<const core::contracts::IProjectQuery>& query, const GeneratedGlobalSymbol& global) const {
    if (!query)
        return std::nullopt;
    const auto lookup_owner = [&](std::string_view identity) -> std::optional<std::string> {
        const auto owner = query->generated_source_file_for_member(
            core::GeneratedSourceEntityKind::global, identity, core::GeneratedSourceEntityRole::declaration);
        if (!owner)
            throw RpcError{-32001, "Unable to resolve generated global file assignment: " + owner.error().message};
        return owner->has_value() ? std::optional<std::string>{owner->value().relative_path} : std::nullopt;
    };
    if (const auto requested_owner = lookup_owner(global.id); requested_owner)
        return requested_owner;

    const auto known_alias = canonical_global_symbol_id(global.id);
    if (known_alias != global.id) {
        const auto canonical_symbol = query->symbol_by_identity(known_alias);
        if (canonical_symbol &&
            (canonical_symbol->kind == core::SymbolKind::data || canonical_symbol->kind == core::SymbolKind::label))
            if (const auto canonical_owner = lookup_owner(known_alias); canonical_owner)
                return canonical_owner;
    }
    if (global.space.empty() || global.name.empty())
        return std::nullopt;

    const core::Address address{core::AddressSpaceId{global.space}, global.address};
    const std::array<core::AddressRange, 1U> range{core::AddressRange{address, address}};
    std::optional<core::Symbol> selected;
    for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
        const auto related = query->symbols_of_kind_in_address_ranges(kind, range);
        if (!related)
            throw RpcError{-32001, "Unable to resolve generated global address aliases: " + related.error().message};
        for (const auto& candidate : *related) {
            if (!candidate.address || candidate.address->space.name() != global.space ||
                candidate.address->offset != global.address || candidate.name != global.name ||
                candidate.namespace_name != global.namespace_name || candidate.id.value() == global.id)
                continue;
            const auto better = [&] {
                if (!selected)
                    return true;
                const auto candidate_rank =
                    std::tuple{candidate.data_type.has_value(), candidate.primary, candidate.source_priority};
                const auto selected_rank =
                    std::tuple{selected->data_type.has_value(), selected->primary, selected->source_priority};
                return candidate_rank > selected_rank ||
                       (candidate_rank == selected_rank && candidate.id.value() < selected->id.value());
            };
            if (better())
                selected = candidate;
        }
    }
    if (!selected)
        return std::nullopt;
    const auto canonical_owner = lookup_owner(selected->id.value());
    if (!canonical_owner)
        return std::nullopt;

    {
        std::unique_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
        if (const auto current = context_.source_state.global_symbol_aliases.find(global.id);
            current != context_.source_state.global_symbol_aliases.end() && current->second != selected->id.value()) {
            if (const auto reverse = context_.source_state.global_symbol_aliases_by_canonical.find(current->second);
                reverse != context_.source_state.global_symbol_aliases_by_canonical.end()) {
                std::erase(reverse->second, global.id);
                if (reverse->second.empty())
                    context_.source_state.global_symbol_aliases_by_canonical.erase(reverse);
            }
        }
        context_.source_state.global_symbol_aliases.insert_or_assign(global.id, selected->id.value());
        auto& aliases = context_.source_state.global_symbol_aliases_by_canonical[selected->id.value()];
        if (std::ranges::find(aliases, global.id) == aliases.end())
            aliases.emplace_back(global.id);
    }
    return canonical_owner;
}

[[nodiscard]] std::optional<GeneratedGlobalSymbol>
BackendSourceRpcService::known_generated_global_symbol(const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::string_view symbol_id) const {
    if (auto symbol = project_global_symbol(query, symbol_id))
        return symbol;
    if (const auto retained = context_.source_state.repository.generated_global_symbols())
        if (const auto found = retained->symbols.find(std::string{symbol_id}); found != retained->symbols.end())
            return found->second;
    if (auto cached = context_.source_state.repository.find_cached_global_symbol(symbol_id))
        return cached;
    const std::array<std::string, 1U> selected_ids{std::string{symbol_id}};
    const auto recovered = recover_global_symbols_from_durable_artifacts(query, selected_ids);
    if (const auto found = recovered.find(std::string{symbol_id}); found != recovered.end())
        return found->second;
    return std::nullopt;
}

[[nodiscard]] std::map<std::string, GeneratedGlobalSymbol>
BackendSourceRpcService::recover_global_symbols_from_durable_artifacts(const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::span<const std::string> symbol_ids) const {
    std::map<std::string, GeneratedGlobalSymbol> recovered;
    if (!query || !context_.project_state.facade || symbol_ids.empty())
        return recovered;

    constexpr std::uint32_t dependency_page_size{16U};
    constexpr std::size_t maximum_owner_artifact_reads{32U};
    std::size_t owner_artifact_reads{};

    const auto parse_global = [](const JsonValue& value) -> std::optional<GeneratedGlobalSymbol> {
        if (!value.is_object())
            return std::nullopt;
        const auto* id = value.find("id");
        const auto* name = value.find("name");
        const auto* type_id = value.find("typeId");
        const auto* space = value.find("space");
        const auto* address_value = value.find("address");
        const auto* size_value = value.find("size");
        if (id == nullptr || !id->is_string() || id->string().empty() || name == nullptr || !name->is_string() ||
            name->string().empty() || type_id == nullptr || !type_id->is_string() || space == nullptr ||
            !space->is_string() || space->string().empty() || address_value == nullptr ||
            !address_value->is_string() || size_value == nullptr || !size_value->is_integer() ||
            size_value->integer() < 0 ||
            static_cast<std::uint64_t>(size_value->integer()) > std::numeric_limits<std::uint32_t>::max())
            return std::nullopt;
        std::uint64_t address{};
        const auto& address_text = address_value->string();
        const auto [end, error] =
            std::from_chars(address_text.data(), address_text.data() + address_text.size(), address);
        if (error != std::errc{} || end != address_text.data() + address_text.size())
            return std::nullopt;
        std::string namespace_name;
        if (const auto* namespace_value = value.find("namespaceName");
            namespace_value != nullptr && namespace_value->is_string())
            namespace_name = namespace_value->string();
        return GeneratedGlobalSymbol{id->string(),
                                     name->string(),
                                     type_id->string(),
                                     space->string(),
                                     address,
                                     static_cast<std::uint32_t>(size_value->integer()),
                                     std::move(namespace_name)};
    };

    for (const auto& symbol_id : symbol_ids) {
        if (recovered.contains(symbol_id) || !symbol_id.starts_with("global."))
            continue;
        const auto address_marker = symbol_id.rfind(".0x");
        if (address_marker == std::string::npos || address_marker <= std::string_view{"global."}.size())
            continue;
        auto after_function_id = std::optional<std::string>{};
        do {
            const auto page = context_.project_state.facade->dependent_functions(
                {decompilation_index::DependencyEntityKind::global_symbol, symbol_id, {}},
                after_function_id.value_or(std::string{}), dependency_page_size);
            if (!page)
                throw RpcError{-32001, "Unable to recover an evicted generated global from indexed users: " +
                                           page.error().message};
            // The reverse index is a candidate locator here, not the authority for the declaration. An older
            // page may still name a function whose durable artifact has the current input fingerprint; verify
            // the exact global identity in that artifact below before accepting its descriptor.
            for (const auto& function_id : page->function_identities) {
                if (owner_artifact_reads >= maximum_owner_artifact_reads)
                    return recovered;
                ++owner_artifact_reads;
                const auto durable = context_.project_state.facade->durable_artifact(function_id);
                if (!durable)
                    throw RpcError{-32001, "Unable to read a durable generated-global owner artifact: " +
                                               durable.error().message};
                if (!durable->has_value())
                    continue;
                JsonValue envelope;
                try {
                    envelope = JsonValue::parse(durable->value().artifact_json);
                } catch (const std::exception&) {
                    throw RpcError{-32001, "A durable generated-global owner artifact is malformed."};
                }
                const auto* presentation = envelope.find("rpcArtifact");
                const auto* globals =
                    presentation != nullptr && presentation->is_object() ? presentation->find("globals") : nullptr;
                if (globals == nullptr || !globals->is_array())
                    continue;
                for (const auto& value : globals->array())
                    if (const auto global = parse_global(value); global)
                        recovered.try_emplace(global->id, *global);
                if (recovered.contains(symbol_id))
                    break;
            }
            if (recovered.contains(symbol_id))
                break;
            after_function_id = page->next_cursor;
        } while (after_function_id.has_value());
    }
    return recovered;
}

[[nodiscard]] std::map<std::string, GeneratedGlobalSymbol>
BackendSourceRpcService::project_global_symbols_by_identity(const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::span<const std::string> symbol_ids) const {
    if (!query)
        throw RpcError{-32001, "Unable to resolve generated globals without a pinned project query."};
    if (symbol_ids.size() > core::contracts::maximum_project_model_symbol_descriptor_lookup_count)
        throw RpcError{-32602, "Generated-global identity recovery exceeds its bounded lookup size."};
    auto resolved = context_.materialization_service->resolve_global_symbol_identities(
        core::SourceMaterializationGlobalSymbolIdentityResolutionRequest{
            .requested_ids = symbol_ids,
            .lookup_by_identity = [query](std::span<const std::string> identities) {
                return query->symbols_by_identity_checked(identities);
            },
            .lookup_by_address = [query](core::SymbolKind kind, std::span<const core::AddressRange> ranges) {
                return query->symbols_of_kind_in_address_ranges(kind, ranges);
            },
            .lookup_type_sizes = [query](std::span<const std::string> type_ids)
                -> core::Result<std::vector<std::pair<std::string, std::uint64_t>>> {
                const auto sizes = query->data_type_sizes_checked(type_ids);
                if (!sizes)
                    return std::unexpected(sizes.error());
                std::vector<std::pair<std::string, std::uint64_t>> result;
                result.reserve(sizes->size());
                for (const auto& size : *sizes)
                    result.emplace_back(size.type_id, size.size);
                return result;
            },
        });
    if (!resolved)
        throw RpcError{-32001, "Unable to resolve generated globals: " + resolved.error().message};
    auto result = std::move(resolved->symbols);
    std::vector<std::string> unresolved_synthetic_ids;
    unresolved_synthetic_ids.reserve(symbol_ids.size());
    for (const auto& symbol_id : symbol_ids)
        if (!result.contains(symbol_id) && symbol_id.starts_with("global."))
            unresolved_synthetic_ids.push_back(symbol_id);
    const auto artifact_globals = recover_global_symbols_from_durable_artifacts(query, unresolved_synthetic_ids);
    for (const auto& [id, symbol] : artifact_globals)
        result.try_emplace(id, symbol);
    return result;
}

[[nodiscard]] ArtifactChangeSet BackendSourceRpcService::publish_global_file_layout(const core::GeneratedSourceFile& file) const {
    if (std::ranges::any_of(file.members, [](const auto& member) {
            return member.entity_kind != core::GeneratedSourceEntityKind::global;
        }))
        return publish_mixed_header_file_layout(file);
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before publishing a generated global header."};
    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin the generated global header's project query."};
    const auto cached_symbols = context_.source_state.repository.generated_global_symbols();
    if (!cached_symbols)
        throw RpcError{-32001, "The selected global shard inventory is not available in the bounded source cache."};

    std::map<std::string, GeneratedGlobalSymbol> symbols;
    for (const auto& member : file.members) {
        if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
            member.role != core::GeneratedSourceEntityRole::declaration)
            continue;
        const auto symbol = cached_symbols->symbols.find(member.entity_id);
        if (symbol != cached_symbols->symbols.end())
            symbols.emplace(symbol->first, symbol->second);
    }

    core::SourceMaterializedFile materialized;
    auto generated_source = generated_global_file(symbols, query, cached_source_project_metadata(query), {}, {},
                                                  std::addressof(file), std::addressof(materialized));
    if (file.relative_path == source::GeneratedSourceRepository::global_header_relative_path().generic_string()) {
        std::vector<std::string> later_shards;
        std::optional<std::string> after_path;
        do {
            const auto page = query->generated_source_file_page({.path_prefix = "globals/default_",
                                                                 .after_path = after_path,
                                                                 .limit = 100U,
                                                                 .kind = core::GeneratedSourceFileKind::header});
            if (!page)
                throw RpcError{-32001, "Unable to enumerate later global shards: " + page.error().message};
            for (const auto& summary : page->files)
                if (source::GeneratedSourceRepository::global_shard_index_from_path(
                        summary.relative_path, context_.project_state.descriptor.rootPath))
                    later_shards.push_back(summary.relative_path);
            after_path = page->next_after_path;
        } while (after_path.has_value());
        if (!later_shards.empty())
            generated_source += "\n" + source::GeneratedSourceTextBuilder::render_global_index_file(later_shards);
    }

    materialized.content = std::move(generated_source);
    materialized.content_digest = core::sha256_digest_hex(materialized.content);
    publish_materialized_source_file(materialized);
    ArtifactChangeSet changes;
    changes.changed_files.push_back(file.relative_path);
    changes.invalidated_files.push_back(file.relative_path);
    const auto version = source_version();
    changes.revision = version;
    changes.source_version = version;
    return changes;
}
[[nodiscard]] JsonValue BackendSourceRpcService::publish_global_type_header(std::string_view symbol_id) const {
    telemetry::Span span{"source.global_type_header.publish", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.source.global_header.file_count", std::int64_t{1});
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before publishing a global type change."};
    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin project metadata for the global type change."};
    const auto metadata = cached_source_project_metadata(query);
    auto symbols = context_.source_state.repository.generated_global_symbols();
    span.attribute("recode.source.global_header.inventory_mode",
                   symbols && !symbols->symbols.empty() ? "cached_inventory" : "selected_shard_recovery");
    const auto declaration_id = canonical_global_symbol_id(query, symbol_id);
    if (!symbols || !symbols->symbols.contains(std::string{symbol_id})) {
        // A nonempty snapshot can predate a symbol first discovered in a later source artifact. Repair only that
        // entry from its exact project identity, bounded cache, or related durable artifact.
        auto recovered = known_generated_global_symbol(query, symbol_id);
        if (!recovered && declaration_id != symbol_id)
            recovered = known_generated_global_symbol(query, declaration_id);
        if (recovered) {
            auto expanded = symbols ? symbols->symbols : std::map<std::string, GeneratedGlobalSymbol>{};
            apply_global_symbol_overlays(expanded);
            expanded.insert_or_assign(std::string{symbol_id}, *recovered);
            const auto recovered_id = recovered->id;
            if (recovered_id != symbol_id)
                expanded.insert_or_assign(recovered_id, std::move(*recovered));
            apply_global_symbol_overlays(expanded);
            symbols.reset();
            context_.source_state.repository.set_generated_global_symbols(std::move(expanded));
            symbols = context_.source_state.repository.generated_global_symbols();
            span.attribute("recode.source.global_header.inventory_repaired", true);
        }
    }
    if (!symbols || !symbols->symbols.contains(std::string{symbol_id}))
        throw RpcError{-32001, "The selected global is not present in the generated symbol inventory."};

    std::string declaration_member_id;
    const auto assigned_file = generated_global_file_owner(query, symbol_id, declaration_id, declaration_member_id);
    if (assigned_file && std::ranges::any_of(assigned_file->members, [](const auto& member) {
            return member.entity_kind != core::GeneratedSourceEntityKind::global;
        })) {
        const auto changes = publish_mixed_header_file_layout(*assigned_file);
        auto result = changes.to_json().object();
        result.emplace("entityId", std::string{symbol_id});
        span.result("published_mixed_header");
        return JsonValue{std::move(result)};
    }
    std::map<std::string, GeneratedGlobalSymbol> shard_symbols;
    std::filesystem::path shard_path;
    std::optional<std::size_t> default_shard_index;
    const core::GeneratedSourceFile* file_layout{};
    if (assigned_file) {
        const auto& file = *assigned_file;
        file_layout = std::addressof(file);
        shard_path = file.relative_path;
        default_shard_index = source::GeneratedSourceRepository::global_shard_index_from_path(
            file.relative_path, context_.project_state.descriptor.rootPath);
        for (const auto& member : file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                member.role != core::GeneratedSourceEntityRole::declaration)
                continue;
            if (const auto symbol = symbols->symbols.find(member.entity_id); symbol != symbols->symbols.end())
                shard_symbols.emplace(symbol->first, symbol->second);
        }
    } else {
        std::vector<const GeneratedGlobalSymbol*> ordered_symbols;
        ordered_symbols.reserve(symbols->symbols.size());
        for (const auto& [id, symbol] : symbols->symbols) {
            static_cast<void>(id);
            ordered_symbols.push_back(std::addressof(symbol));
        }
        std::ranges::sort(ordered_symbols, [](const auto* left, const auto* right) {
            return std::tie(left->space, left->address, left->name, left->id) <
                   std::tie(right->space, right->address, right->name, right->id);
        });
        const auto selected =
            std::ranges::find(ordered_symbols, symbol_id, [](const auto* candidate) { return candidate->id; });
        if (selected == ordered_symbols.end())
            throw RpcError{-32001, "The selected global is missing from its stable address ordering."};
        *default_shard_index = static_cast<std::size_t>(selected - ordered_symbols.begin()) /
                               source::GeneratedSourceRepository::default_global_file_member_limit;
        shard_path = source::GeneratedSourceRepository::global_shard_relative_path(*default_shard_index);
        shard_symbols = generated_global_symbols_for_shard(symbols->symbols, *default_shard_index);
    }
    std::vector<std::string> shard_global_ids;
    shard_global_ids.reserve(shard_symbols.size());
    for (const auto& [id, symbol] : shard_symbols) {
        static_cast<void>(symbol);
        shard_global_ids.push_back(id);
    }
    constexpr std::size_t shard_name_batch_size{core::contracts::maximum_project_model_symbol_name_lookup_count};
    for (std::size_t offset{}; offset < shard_global_ids.size(); offset += shard_name_batch_size) {
        const auto count = std::min(shard_name_batch_size, shard_global_ids.size() - offset);
        const auto names = query->symbol_names_checked(
            std::span<const std::string>{shard_global_ids}.subspan(offset, count));
        if (!names)
            throw RpcError{-32001, "Unable to refresh generated global names: " + names.error().message};
        for (const auto& name : *names)
            if (auto symbol = shard_symbols.find(name.symbol_id); symbol != shard_symbols.end())
                symbol->second.name = name.name;
    }
    const auto generated_root = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
    const auto global_path = generated_root / shard_path;
    std::error_code error;
    std::filesystem::create_directories(global_path.parent_path(), error);
    if (error)
        throw RpcError{-32001, "Unable to create the generated global-header directory: " + error.message()};
    const auto rename = context_.source_state.global_renames.find(std::string{symbol_id});
    const auto canonical_rename = context_.source_state.global_renames.find(declaration_id);
    auto effective_rename = rename != context_.source_state.global_renames.end() ? rename : canonical_rename;
    auto current_symbol = shard_symbols.find(declaration_member_id.empty() ? declaration_id : declaration_member_id);
    if (current_symbol == shard_symbols.end())
        current_symbol = shard_symbols.find(std::string{symbol_id});
    if (effective_rename != context_.source_state.global_renames.end() &&
        (current_symbol == shard_symbols.end() ||
         !global_name_override_matches(current_symbol->second.name, effective_rename->second)))
        effective_rename = context_.source_state.global_renames.end();
    const auto renamed_symbol_id =
        effective_rename == context_.source_state.global_renames.end()
            ? std::string_view{}
            : std::string_view{declaration_member_id.empty() ? declaration_id : declaration_member_id};
    const auto effective_name = effective_rename == context_.source_state.global_renames.end()
                                    ? std::string_view{}
                                    : std::string_view{effective_rename->second.second};
    if (const auto type_override = context_.source_state.global_type_overrides.find(std::string{symbol_id});
        type_override != context_.source_state.global_type_overrides.end()) {
        const auto selected_member = declaration_member_id.empty() ? declaration_id : declaration_member_id;
        if (const auto selected = shard_symbols.find(selected_member); selected != shard_symbols.end())
            selected->second.type_id = type_override->second;
        else if (const auto canonical = shard_symbols.find(declaration_id); canonical != shard_symbols.end())
            canonical->second.type_id = type_override->second;
    } else if (const auto type_override = context_.source_state.global_type_overrides.find(declaration_id);
               type_override != context_.source_state.global_type_overrides.end()) {
        if (const auto canonical = shard_symbols.find(declaration_id); canonical != shard_symbols.end())
            canonical->second.type_id = type_override->second;
    }
    core::SourceMaterializedFile materialized;
    auto generated_source = generated_global_file(shard_symbols, query, metadata, renamed_symbol_id, effective_name,
                                                  file_layout, std::addressof(materialized));
    if (default_shard_index == std::optional<std::size_t>{0U}) {
        std::vector<std::string> later_shards;
        std::optional<std::string> after_path;
        do {
            auto later_page = query->generated_source_file_page({.path_prefix = "globals/default_",
                                                                 .after_path = after_path,
                                                                 .limit = 100U,
                                                                 .kind = core::GeneratedSourceFileKind::header});
            if (!later_page)
                throw RpcError{-32001, "Unable to resolve later global shards: " + later_page.error().message};
            for (const auto& file : later_page->files)
                if (source::GeneratedSourceRepository::global_shard_index_from_path(
                        file.relative_path, context_.project_state.descriptor.rootPath))
                    later_shards.push_back(file.relative_path);
            after_path = later_page->next_after_path;
        } while (after_path.has_value());
        if (!later_shards.empty())
            generated_source += "\n" + source::GeneratedSourceTextBuilder::render_global_index_file(later_shards);
    }
    materialized.content = generated_source;
    materialized.content_digest = core::sha256_digest_hex(materialized.content);
    publish_materialized_source_file(materialized);

    ArtifactChangeSet changes;
    changes.changed_files.emplace_back(shard_path.generic_string());
    changes.invalidated_files = changes.changed_files;
    changes.source_version = source_version();
    changes.revision = changes.source_version;
    auto result = changes.to_json().object();
    result.emplace("entityId", std::string{symbol_id});
    span.attribute("recode.source.global_header.symbol_count", static_cast<std::int64_t>(shard_symbols.size()));
    span.attribute("recode.source.global_header.byte_count", static_cast<std::int64_t>(generated_source.size()));
    span.result("published");
    return JsonValue{std::move(result)};
}
[[nodiscard]] ArtifactChangeSet BackendSourceRpcService::publish_type_header(std::string_view entity_id,
                                                    std::string_view affected_type_id) const {
    telemetry::Span span{"source.type_header.publish", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.source.type_header.scope", "single_binding");
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before publishing a generated type header."};
    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin project metadata for the generated type header."};

    const auto find_binding = [&](std::string_view file_id) -> std::optional<core::DataTypeFileBinding> {
        if (file_id.empty())
            return std::nullopt;
        const auto result = query->data_type_file(file_id);
        if (!result)
            throw RpcError{-32001, "Unable to resolve generated type-file binding: " + result.error().message};
        return result->has_value() ? std::optional<core::DataTypeFileBinding>{std::move(**result)} : std::nullopt;
    };

    auto binding = find_binding(entity_id);
    const auto type_id = affected_type_id.empty() ? entity_id : affected_type_id;
    if (!binding) {
        const auto type = query->data_type(type_id);
        if (type && !type->file_id.empty())
            binding = find_binding(type->file_id);
    }
    if (!binding) {
        std::string generic_file_id{entity_id};
        if (const auto type = query->data_type(type_id); type && !type->file_id.empty())
            generic_file_id = type->file_id;
        auto generic = query->generated_source_file(generic_file_id);
        if (!generic)
            throw RpcError{-32001, "Unable to resolve generated source file: " + generic.error().message};
        if (!generic->has_value()) {
            const auto owner = query->generated_source_file_for_member(
                core::GeneratedSourceEntityKind::data_type, type_id, core::GeneratedSourceEntityRole::declaration);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve generated type owner: " + owner.error().message};
            if (owner->has_value())
                generic = query->generated_source_file(owner->value().id);
        }
        if (!generic)
            throw RpcError{-32001, "Unable to resolve generated source file: " + generic.error().message};
        if (generic->has_value()) {
            core::DataTypeFileBinding synthesized;
            synthesized.id = generic->value().id;
            synthesized.relative_path = generic->value().relative_path;
            for (const auto& member : generic->value().members) {
                if (member.role != core::GeneratedSourceEntityRole::declaration)
                    continue;
                if (member.entity_kind != core::GeneratedSourceEntityKind::data_type)
                    return publish_mixed_header_file_layout(generic->value());
                synthesized.type_ids.push_back(member.entity_id);
            }
            binding = std::move(synthesized);
        }
    }
    if (!binding) {
        span.result("no_generated_binding");
        return {};
    }

    const auto assigned_layout = query->generated_source_file_by_path(binding->relative_path);
    if (!assigned_layout)
        throw RpcError{-32001, "Unable to resolve the selected generated type-file layout: " +
                                   assigned_layout.error().message};
    if (assigned_layout->has_value() &&
        std::ranges::any_of(assigned_layout->value().members, [](const auto& member) {
            return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
        }))
        return publish_mixed_header_file_layout(assigned_layout->value());

    // Resolve only IDs owned by this file; neither the full type catalog nor other generated headers are copied.
    std::vector<core::DataTypeDescriptor> bound_types;
    bound_types.reserve(binding->type_ids.size());
    constexpr auto type_lookup_batch_size = core::contracts::maximum_project_model_type_descriptor_lookup_count;
    for (std::size_t offset{}; offset < binding->type_ids.size(); offset += type_lookup_batch_size) {
        const auto count = std::min(type_lookup_batch_size, binding->type_ids.size() - offset);
        const auto ids = std::span<const std::string>{binding->type_ids}.subspan(offset, count);
        const auto types = query->data_types_by_identity_checked(ids);
        if (!types)
            throw RpcError{-32001, "Unable to resolve generated types owned by the selected header: " +
                                       types.error().message};
        for (const auto& type : *types)
            if (type.kind != core::DataTypeKind::pointer && type.kind != core::DataTypeKind::array)
                bound_types.push_back(type);
    }

    ArtifactChangeSet changes;
    const auto relative_path = binding->relative_path;
    const auto generated_root = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode";
    const auto target = generated_root / relative_path;
    std::error_code error;
    if (bound_types.empty()) {
        const bool removed = source::GeneratedSourceRepository::remove_generated_file(target);
        if (removed) {
            changes.removed_files.push_back(relative_path);
            changes.invalidated_files.push_back(relative_path);
            span.result("removed_empty_header");
        } else {
            span.result("empty_binding");
        }
    } else {
        std::filesystem::create_directories(target.parent_path(), error);
        if (error)
            throw RpcError{-32001, "Unable to create the generated type-header directory: " + error.message()};
        const auto generic_file_result = query->generated_source_file_by_path(relative_path);
        if (!generic_file_result)
            throw RpcError{-32001, "Unable to resolve generic layout for the generated type header: " +
                                       generic_file_result.error().message};
        const auto generic_file = std::move(*generic_file_result);
        core::SourceMaterializedFile materialized;
        static_cast<void>(generated_type_file(bound_types, relative_path, query, std::addressof(*binding), {}, {},
                                              generic_file ? std::addressof(*generic_file) : nullptr,
                                              std::addressof(materialized)));
        publish_materialized_source_file(materialized);
        changes.changed_files.push_back(relative_path);
        changes.invalidated_files.push_back(relative_path);
        span.attribute("recode.source.type_header.type_count", static_cast<std::int64_t>(bound_types.size()));
        span.attribute("recode.source.type_header.byte_count", static_cast<std::int64_t>(materialized.content.size()));
        span.result("published");
    }
    changes.source_version = source_version();
    changes.revision = changes.source_version;
    return changes;
}
JsonValue::Array BackendSourceRpcService::generated_global_source_entries(
    const std::map<std::string, GeneratedGlobalSymbol>& symbols,
    std::shared_ptr<const core::contracts::IProjectQuery> query,
    std::shared_ptr<const SourceProjectMetadata> metadata,
    const core::GeneratedSourceFile* file_layout,
    std::string_view source_override) const {
    telemetry::Span span{"source.global_header.entry_map", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.source.global_header.entry_map.symbol_count", static_cast<std::int64_t>(symbols.size()));
    const auto relative_path = file_layout != nullptr
                                   ? file_layout->relative_path
                                   : source::GeneratedSourceRepository::global_header_relative_path().generic_string();
    const auto file_id = file_layout != nullptr ? file_layout->id : "generated-source:" + relative_path;
    const auto source = source_override.empty()
                            ? generated_global_file(symbols, query, metadata, {}, {}, file_layout)
                            : std::string{source_override};
    span.attribute("recode.source.global_header.entry_map.source_bytes", static_cast<std::int64_t>(source.size()));

    std::size_t metadata_type_lookup_count{};
    std::size_t fallback_type_lookup_count{};
    std::optional<core::DataTypeDescriptor> fallback_type;
    const auto type_by_id = [&](std::string_view id) -> const core::DataTypeDescriptor* {
        ++metadata_type_lookup_count;
        if (metadata != nullptr) {
            const auto indexed = metadata->type_indices.find(id);
            if (indexed != metadata->type_indices.end())
                return std::addressof(metadata->data_types[indexed->second]);
        }
        if (!query)
            return nullptr;
        ++fallback_type_lookup_count;
        fallback_type = query->data_type(id);
        return fallback_type ? std::addressof(*fallback_type) : nullptr;
    };
    const auto global_by_id = [&symbols](std::string_view id) -> const core::GeneratedGlobalSymbol* {
        const auto found = symbols.find(std::string{id});
        return found == symbols.end() ? nullptr : std::addressof(found->second);
    };
    const auto effective_type_id = [this](const core::GeneratedGlobalSymbol& symbol) {
        const auto direct = context_.source_state.global_type_overrides.find(symbol.id);
        if (direct != context_.source_state.global_type_overrides.end())
            return direct->second;
        std::vector<std::string> aliases;
        {
            std::shared_lock lock{context_.source_state.symbol_names_mutex};
            if (const auto found = context_.source_state.global_symbol_aliases_by_canonical.find(symbol.id);
                found != context_.source_state.global_symbol_aliases_by_canonical.end())
                aliases = found->second;
        }
        for (const auto& alias : aliases)
            if (const auto found = context_.source_state.global_type_overrides.find(alias);
                found != context_.source_state.global_type_overrides.end())
                return found->second;
        return symbol.type_id;
    };
    const auto map_context = core::SourceMaterializationSourceMapContext{
        .file_id = file_id,
        .relative_path = relative_path,
        .file_generation = std::max<std::uint64_t>(1U, source_version()),
        .maximum_source_bytes = 64U * 1024U * 1024U,
        .maximum_entries = 250'000U,
    };
    const auto mapped = GlobalSourceMapBuilder::map(
        source, map_context,
        [this](std::string_view id) { return canonical_global_symbol_id(id); }, global_by_id, type_by_id,
        effective_type_id);
    if (!mapped)
        throw RpcError{-32001, "Generated global source-map failed: " + mapped.error().message};

    JsonValue::Array entries;
    entries.reserve(mapped->entries.size());
    for (const auto& entry : mapped->entries) {
        const auto& mapping = entry.mapping;
        auto value = object({{"range", source_range(mapping.start_line, mapping.start_column,
                                                    mapping.end_line, mapping.end_column)},
                             {"entityId", mapping.entity_id}, {"name", mapping.name}}).object();
        if (mapping.entity_kind == core::SourceMaterializationEntityKind::global) {
            value.emplace("entityType", "global");
            value.emplace("editTarget", mapping.edit_target);
            if (mapping.edit_target == "type") {
                value.emplace("typeId", entry.declared_type_id);
                value.emplace("typeKind", type_wire_kind(entry.declared_type_kind));
            }
        } else {
            value.emplace("entityType", "type");
            value.emplace("typeId", entry.declared_type_id);
        }
        entries.emplace_back(std::move(value));
    }
    append_generated_file_namespace_source_map_entries(entries, source, symbols, query, file_layout);
    span.attribute("recode.source.global_header.entry_map.marker_count", static_cast<std::int64_t>(mapped->marker_count));
    span.attribute("recode.source.global_header.entry_map.type_lookup_count",
                   static_cast<std::int64_t>(metadata_type_lookup_count));
    span.attribute("recode.source.global_header.entry_map.fallback_type_lookup_count",
                   static_cast<std::int64_t>(fallback_type_lookup_count));
    span.attribute("recode.source.global_header.entry_map.entry_count", static_cast<std::int64_t>(entries.size()));
    span.result("mapped_global_header");
    return entries;
}

} // namespace recode::runtime::rpc::service
