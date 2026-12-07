module recode.runtime.rpc.service.backend_source_rpc;

import std;
import recode.runtime.source_materialization.providers;
import recode.services.source_materialization.global_symbol_resolver;

namespace recode::runtime::rpc::service {

[[nodiscard]] core::Result<std::vector<core::GeneratedSourceFile>>
BackendSourceRpcService::generated_source_files_by_identity(
    const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::span<const std::string> file_ids) {
    if (!query)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Project query is required to resolve generated source files"));
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
    std::vector<core::GeneratedSourceFile> files;
    files.reserve(file_ids.size());
    std::unordered_set<std::string> unique_ids;
    unique_ids.reserve(file_ids.size());
    constexpr auto batch_size = core::contracts::maximum_generated_source_file_identity_batch_size;
    constexpr std::string_view member_hydration_limit_message{
        "Generated-source file batch exceeds the 50000-member hydration bound"};
    const auto append_file_batch = [&](auto&& self, std::span<const std::string> batch) -> core::Result<void> {
        const auto loaded = project_provider.generated_source_files_by_identity(batch);
        if (!loaded) {
            const auto& error = loaded.error();
            if (batch.size() <= 1U || error.code != core::DiagnosticCode::invalid_argument ||
                error.message != member_hydration_limit_message)
                return std::unexpected(error);

            // A type dependency closure can touch many physical headers. Split only when their combined member
            // snapshot crosses SQLite's bounded hydration cap; small sets remain one indexed batch.
            const auto middle = batch.size() / 2U;
            if (const auto first = self(self, batch.first(middle)); !first)
                return first;
            return self(self, batch.subspan(middle));
        }
        for (const auto& file : *loaded) {
            if (file.id.empty() || !unique_ids.emplace(file.id).second)
                continue;
            files.push_back(file);
        }
        return {};
    };
    for (std::size_t offset{}; offset < file_ids.size(); offset += batch_size) {
        const auto count = std::min(batch_size, file_ids.size() - offset);
        const auto batch = file_ids.subspan(offset, count);
        if (const auto loaded = append_file_batch(append_file_batch, batch); !loaded)
            return std::unexpected(loaded.error());
    }
    std::ranges::sort(files, [](const auto& left, const auto& right) {
        return std::tie(left.relative_path, left.id) < std::tie(right.relative_path, right.id);
    });
    return files;
}

[[nodiscard]] core::Result<std::vector<core::GeneratedSourceFile>>
BackendSourceRpcService::source_files_for_type_dependencies(
    const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::span<const std::string> type_ids,
    const core::GeneratedSourceFile* own_file, const SourceProjectMetadata* metadata) {
    if (!query)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Project query is required to resolve type source files"));
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
    std::set<std::string, std::less<>> file_ids;
    if (own_file != nullptr && !own_file->id.empty())
        file_ids.emplace(own_file->id);
    if (metadata != nullptr && metadata->all_data_types_loaded) {
        std::unordered_set<std::size_t> selected_file_indices;
        selected_file_indices.reserve(type_ids.size() + 1U);
        for (const auto& type_id : type_ids) {
            const auto owner = metadata->generated_source_file_indices_by_type.find(type_id);
            if (owner != metadata->generated_source_file_indices_by_type.end())
                selected_file_indices.emplace(owner->second);
        }
        std::vector<core::GeneratedSourceFile> files;
        files.reserve(selected_file_indices.size() + (own_file == nullptr ? 0U : 1U));
        for (const auto index : selected_file_indices)
            if (index < metadata->generated_source_files.size())
                files.push_back(metadata->generated_source_files[index]);
        if (own_file != nullptr && std::ranges::none_of(files, [&](const auto& file) {
                return file.id == own_file->id;
            }))
            files.push_back(*own_file);
        std::ranges::sort(files, [](const auto& left, const auto& right) {
            return std::tie(left.relative_path, left.id) < std::tie(right.relative_path, right.id);
        });
        return files;
    }
    std::vector<core::GeneratedSourceFileMember> members;
    members.reserve(std::min(type_ids.size(), core::contracts::maximum_generated_source_member_owner_batch_size));
    constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
    for (std::size_t offset{}; offset < type_ids.size(); offset += owner_batch_size) {
        const auto count = std::min(owner_batch_size, type_ids.size() - offset);
        members.clear();
        for (const auto& type_id : type_ids.subspan(offset, count))
            if (!type_id.empty())
                members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                                   core::GeneratedSourceEntityRole::declaration});
        if (members.empty())
            continue;
        const auto owners = project_provider.generated_source_member_owners(members);
        if (!owners)
            return std::unexpected(owners.error());
        for (const auto& owner : *owners)
            if (!owner.file_id.empty())
                file_ids.emplace(owner.file_id);
    }
    std::vector<std::string> selected_ids(file_ids.begin(), file_ids.end());
    return generated_source_files_by_identity(query, selected_ids);
}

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
BackendSourceRpcService::generated_source_text_context(std::shared_ptr<const core::contracts::IProjectQuery> project_query, std::shared_ptr<const SourceProjectMetadata> metadata, bool include_generated_files, bool index_type_paths) const {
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
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider namespace_provider{
        namespace_query};
    const auto namespace_index_result = namespace_path_mapping_index(live_query);
    if (!namespace_index_result)
        throw RpcError{-32001, "Unable to load namespace rename mappings: " + namespace_index_result.error().message};
    const auto namespace_index = *namespace_index_result;
    std::shared_ptr<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>> type_cache;
    if (!metadata) {
        type_cache = std::make_shared<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>();
        type_cache->reserve(64U);
    }
    const auto find_type = [project_provider, type_cache, metadata](std::string_view id)
        -> const core::DataTypeDescriptor* {
        if (metadata) {
            const auto found = metadata->type_indices.find(id);
            return found == metadata->type_indices.end() ? nullptr
                                                         : std::addressof(metadata->data_types[found->second]);
        }
        const auto key = std::string{id};
        if (const auto found = type_cache->find(key); found != type_cache->end())
            return found->second ? std::addressof(*found->second) : nullptr;
        auto descriptor = project_provider.data_type(id);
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
    std::vector<core::GeneratedSourceFile> generated_source_files;
    if (include_generated_files) {
        if (metadata) {
            generated_source_files = metadata->generated_source_files;
        }
    }
    auto type_source_paths_by_id = index_type_paths
                                       ? source::GeneratedSourceTextBuilder::index_type_source_paths(
                                             generated_source_files)
                                       : std::unordered_map<std::string, std::string>{};
    return source::GeneratedSourceTextContext{
        .generated_source_files = std::move(generated_source_files),
        .target_pointer_size = target_pointer_size(),
        .target_wchar_size = target_wchar_size(),
        .type_source_paths_by_id = std::move(type_source_paths_by_id),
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
        .find_type_source_path = [project_provider, query](std::string_view id) -> std::optional<std::string> {
            if (!query)
                return std::nullopt;
            const auto owner = project_provider.generated_source_file_for_member(
                core::GeneratedSourceEntityKind::data_type, id, core::GeneratedSourceEntityRole::declaration);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve generated source file for type declaration: " +
                                           owner.error().message};
            return owner->has_value() ? std::optional<std::string>{owner->value().relative_path} : std::nullopt;
        },
        .find_type_source_path_by_source_name = [namespace_provider, namespace_query](std::string_view spelling)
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
            auto descriptor = namespace_provider.data_type_by_name(name_space, name);
            if (!descriptor) {
                if (descriptor.error().code == core::DiagnosticCode::unsupported)
                    return std::nullopt;
                throw RpcError{-32001,
                               "Unable to resolve a generated type header by source spelling: " +
                                   descriptor.error().message};
            }
            if (!descriptor->has_value() && name_space.empty()) {
                descriptor = namespace_provider.data_type_by_unqualified_name(name);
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
            const auto owner = namespace_provider.generated_source_file_for_member(
                core::GeneratedSourceEntityKind::data_type, (**descriptor).id,
                core::GeneratedSourceEntityRole::declaration);
            if (!owner) {
                if (owner.error().code == core::DiagnosticCode::unsupported)
                    return std::nullopt;
                throw RpcError{-32001, "Unable to resolve generated source membership by type spelling: " +
                                           owner.error().message};
            }
            return owner->has_value() ? std::optional<std::string>{owner->value().relative_path} : std::nullopt;
        },
        .is_string_data_at_address =
            [metadata](std::string_view space, std::uint64_t address) {
                return metadata &&
                       metadata->string_global_addresses.contains(std::pair{std::string{space}, address});
            }};
}

void BackendSourceRpcService::prefetch_type_descriptor_closure(
    const std::shared_ptr<const core::contracts::IProjectQuery>& query,
    const std::unordered_set<std::string>& owner_type_ids, std::vector<std::string> pending_type_ids,
    std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>& cache, telemetry::Span& span,
    std::size_t& batch_count, std::size_t& requested_count, std::size_t& result_count,
    std::size_t& fallback_lookup_count, const SourceProjectMetadata* metadata, std::string_view owner_relative_path,
    const std::unordered_map<std::string, std::unordered_set<std::string>>* omitted_header_dependencies) {
    if (!query || pending_type_ids.empty())
        return;
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
    std::unordered_set<std::string> expanded_aggregate_type_ids;
    if (metadata != nullptr && metadata->all_data_types_loaded && !owner_relative_path.empty()) {
        const auto owner_path = std::filesystem::path{owner_relative_path}.generic_string();
        const auto& omitted_dependencies = omitted_header_dependencies != nullptr
                                               ? *omitted_header_dependencies
                                               : metadata->omitted_header_dependencies;
        const auto omitted_owner = omitted_dependencies.find(owner_path);
        if (omitted_owner != omitted_dependencies.end() ||
            metadata->cyclic_header_component_by_path.contains(owner_path)) {
            source::GeneratedSourceTextContext text_context;
            if (omitted_owner != omitted_dependencies.end())
                text_context.omitted_header_dependencies.emplace(owner_path, omitted_owner->second);
            text_context.cyclic_header_component_by_path = &metadata->cyclic_header_component_by_path;
            text_context.find_type = [metadata](std::string_view type_id)
                -> const core::DataTypeDescriptor* {
                const auto found = metadata->type_indices.find(type_id);
                return found == metadata->type_indices.end() || found->second >= metadata->data_types.size()
                           ? nullptr
                           : std::addressof(metadata->data_types[found->second]);
            };
            text_context.find_type_source_path = [metadata](std::string_view type_id)
                -> std::optional<std::string> {
                const auto owner = metadata->generated_source_file_indices_by_type.find(type_id);
                return owner == metadata->generated_source_file_indices_by_type.end() ||
                               owner->second >= metadata->generated_source_files.size()
                           ? std::nullopt
                           : std::optional<std::string>{
                                 metadata->generated_source_files[owner->second].relative_path};
            };
            std::vector<core::DataTypeDescriptor> owner_types;
            owner_types.reserve(owner_type_ids.size());
            for (const auto& type_id : owner_type_ids)
                if (const auto* descriptor = text_context.find_type(type_id))
                    owner_types.push_back(*descriptor);
            const auto inline_type_ids =
                source::GeneratedSourceTextBuilder::cycle_inline_type_ids(owner_types, owner_relative_path,
                                                                           text_context);
            for (const auto& type_id : inline_type_ids) {
                const auto* descriptor = text_context.find_type(type_id);
                if (descriptor != nullptr && (descriptor->kind == core::DataTypeKind::structure ||
                                              descriptor->kind == core::DataTypeKind::union_type))
                    expanded_aggregate_type_ids.emplace(type_id);
            }
        }
    }
    span.attribute("recode.source.type_dependency.inline_aggregate_count",
                   static_cast<std::int64_t>(expanded_aggregate_type_ids.size()));
    const auto result = TypeDependencyClosure::resolve(
        owner_type_ids, std::move(pending_type_ids), cache,
        [&project_provider, metadata](std::span<const std::string> ids) {
            if (metadata == nullptr)
                return project_provider.load_type_descriptor_batch(ids);
            std::vector<core::DataTypeDescriptor> descriptors;
            descriptors.reserve(ids.size());
            for (const auto& id : ids) {
                const auto found = metadata->type_indices.find(id);
                if (found != metadata->type_indices.end() && found->second < metadata->data_types.size())
                    descriptors.push_back(metadata->data_types[found->second]);
            }
            return core::Result<std::vector<core::DataTypeDescriptor>>{std::move(descriptors)};
        },
        [&project_provider, metadata](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
            if (metadata == nullptr)
                return project_provider.load_type_descriptor(type_id);
            const auto found = metadata->type_indices.find(type_id);
            if (found == metadata->type_indices.end() || found->second >= metadata->data_types.size())
                return std::nullopt;
            return metadata->data_types[found->second];
        },
        expanded_aggregate_type_ids);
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
            throw RpcError{-32001, "Unable to read selected generated-header members: " + error.message};
    }
    batch_count += result->batch_count;
    requested_count += result->requested_count;
    result_count += result->result_count;
    fallback_lookup_count += result->fallback_lookup_count;
}

[[nodiscard]] std::string
BackendSourceRpcService::generated_source_header_content(
    std::string_view relative_path, std::shared_ptr<const core::contracts::IProjectQuery> query,
    const core::GeneratedSourceFile* file_layout, core::SourceMaterializedFile* materialized_output) const {
    if (!query)
        throw RpcError{-32001, "A pinned project query is required to render a generated source header."};
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
    std::optional<core::GeneratedSourceFile> queried_file;
    if (file_layout == nullptr) {
        const auto selected_file = project_provider.generated_source_file_by_path(relative_path);
        if (!selected_file)
            throw RpcError{-32001, "Unable to resolve the selected generated source file: " +
                                       selected_file.error().message};
        if (!selected_file->has_value())
            throw RpcError{-32001, "The selected generated source file is no longer present in the pinned query."};
        queried_file = std::move(**selected_file);
        file_layout = std::addressof(*queried_file);
    } else if (file_layout->relative_path != relative_path) {
        throw RpcError{-32001, "The selected generated source file does not match its path."};
    }

    core::SourceMaterializedFile composed;
    auto* result = materialized_output != nullptr ? materialized_output : std::addressof(composed);
    static_cast<void>(materialize_generated_source_header_file(*file_layout, std::nullopt, {}, false, result));
    return result->content;
}

[[nodiscard]] std::vector<source::SourceTreeFile>
BackendSourceRpcService::prepare_default_global_sources(const std::map<std::string, GeneratedGlobalSymbol>& symbols, const std::shared_ptr<const core::contracts::IProjectQuery>& pinned_query, const std::shared_ptr<const SourceProjectMetadata>& metadata, const std::map<std::string, std::string>& global_aliases, bool materialize_outputs) const {
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before assigning generated global shards."};
    const auto query = pinned_query ? pinned_query : context_.project_state.facade->query();
    if (!query)
        throw RpcError{-32001, "Unable to query current generated global ownership."};
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};

    using GlobalGroupKey = std::pair<std::string, std::string>;
    struct GlobalGroup final {
        std::string section_name;
        std::string namespace_name;
        std::string namespace_identity;
        std::vector<const GeneratedGlobalSymbol*> candidates;
        std::map<std::size_t, core::GeneratedSourceFile> shards;
        std::set<std::size_t> changed_shards;
    };

    std::vector<core::GeneratedSourceFile> existing_headers;
    std::optional<std::string> after_path;
    do {
        const auto page = project_provider.generated_source_file_page({.path_prefix = "globals/",
                                                                       .after_path = after_path,
                                                                       .limit = 100U,
                                                                       .kind = core::GeneratedSourceFileKind::header});
        if (!page)
            throw RpcError{-32001, "Unable to page generated global headers: " + page.error().message};
        std::vector<std::string> ids;
        ids.reserve(page->files.size());
        for (const auto& summary : page->files)
            ids.push_back(summary.id);
        constexpr auto file_batch_size = core::contracts::maximum_generated_source_file_identity_batch_size;
        for (std::size_t offset{}; offset < ids.size(); offset += file_batch_size) {
            const auto count = std::min(file_batch_size, ids.size() - offset);
            const auto layouts = project_provider.generated_source_files_by_identity(
                std::span<const std::string>{ids}.subspan(offset, count));
            if (!layouts)
                throw RpcError{-32001, "Unable to read generated global header layouts: " + layouts.error().message};
            existing_headers.insert(existing_headers.end(), layouts->begin(), layouts->end());
        }
        after_path = page->next_after_path;
    } while (after_path.has_value());
    std::ranges::sort(existing_headers, {}, &core::GeneratedSourceFile::relative_path);

    // Older generated headers can outlive an evicted artifact. Rehydrate only their bounded member IDs, then
    // reconcile those layouts into the section/namespace groups below.
    std::map<std::string, GeneratedGlobalSymbol, std::less<>> recovered_global_symbols;
    std::vector<std::string> missing_member_ids;
    std::unordered_set<std::string> seen_missing_member_ids;
    for (const auto& file : existing_headers)
        for (const auto& member : file.members)
            if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                member.role == core::GeneratedSourceEntityRole::declaration && !symbols.contains(member.entity_id) &&
                seen_missing_member_ids.emplace(member.entity_id).second)
                missing_member_ids.push_back(member.entity_id);
    constexpr auto recovery_batch_size = core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
    for (std::size_t offset{}; offset < missing_member_ids.size(); offset += recovery_batch_size) {
        const auto count = std::min(recovery_batch_size, missing_member_ids.size() - offset);
        const auto recovered = project_global_symbols_by_identity(
            query, std::span<const std::string>{missing_member_ids}.subspan(offset, count));
        recovered_global_symbols.insert(recovered.begin(), recovered.end());
    }
    std::vector<std::string> artifact_missing_ids;
    for (const auto& id : missing_member_ids)
        if (!recovered_global_symbols.contains(id))
            artifact_missing_ids.push_back(id);
    if (!artifact_missing_ids.empty()) {
        const auto recovered = recover_global_symbols_from_durable_artifacts(query, artifact_missing_ids);
        recovered_global_symbols.insert(recovered.begin(), recovered.end());
    }

    std::map<std::string, std::vector<const core::MemoryRegion*>, std::less<>> regions_by_space;
    std::vector<core::MemoryRegion> selected_memory_regions;
    std::map<std::string, std::pair<std::uint64_t, std::uint64_t>, std::less<>> selected_address_bounds;
    const auto include_symbol_address = [&selected_address_bounds](const GeneratedGlobalSymbol& symbol) {
        if (symbol.space.empty())
            return;
        const auto [found, inserted] = selected_address_bounds.try_emplace(
            symbol.space, std::pair{symbol.address, symbol.address});
        if (!inserted) {
            found->second.first = std::min(found->second.first, symbol.address);
            found->second.second = std::max(found->second.second, symbol.address);
        }
    };
    for (const auto& [id, symbol] : symbols)
        if (!global_aliases.contains(id) && !symbol.name.starts_with("__imp_"))
            include_symbol_address(symbol);
    for (const auto& [id, symbol] : recovered_global_symbols)
        if (!symbols.contains(id) && !global_aliases.contains(id) && !symbol.name.starts_with("__imp_"))
            include_symbol_address(symbol);
    constexpr std::size_t maximum_selected_memory_regions{
        core::contracts::maximum_project_model_enumeration_page_size - 1U};
    for (const auto& [space, bounds] : selected_address_bounds) {
        const core::AddressRange range{
            core::Address{core::AddressSpaceId{space}, bounds.first},
            core::Address{core::AddressSpaceId{space}, bounds.second}};
        const auto selected = project_provider.memory_regions_in_range(range, maximum_selected_memory_regions + 1U);
        if (!selected)
            throw RpcError{-32001, "Unable to resolve memory sections for selected generated globals: " +
                                       selected.error().message};
        if (selected->size() > maximum_selected_memory_regions ||
            selected_memory_regions.size() > maximum_selected_memory_regions - selected->size())
            throw RpcError{-32001, "Selected generated globals exceed the memory-region working-set budget."};
        selected_memory_regions.insert(selected_memory_regions.end(), selected->begin(), selected->end());
    }
    for (const auto& region : selected_memory_regions)
        if (region.range.start.space == region.range.end.space)
            regions_by_space[region.range.start.space.name()].push_back(std::addressof(region));
    for (auto& [space, regions] : regions_by_space) {
        static_cast<void>(space);
        std::ranges::sort(regions, {}, [](const auto* region) { return region->range.start.offset; });
    }
    const auto section_for_symbol = [&](const GeneratedGlobalSymbol& symbol) {
        const auto space = regions_by_space.find(symbol.space);
        if (space != regions_by_space.end()) {
            const auto& regions = space->second;
            auto region = std::upper_bound(regions.begin(), regions.end(), symbol.address,
                                           [](std::uint64_t address, const auto* candidate) {
                                               return address < candidate->range.start.offset;
                                           });
            if (region != regions.begin()) {
                --region;
                if (symbol.address >= (*region)->range.start.offset &&
                    symbol.address <= (*region)->range.end.offset)
                    return (*region)->name;
            }
        }
        return std::string{"_unmapped"};
    };
    const auto group_key_for = [&](const GeneratedGlobalSymbol& symbol) {
        auto section = section_for_symbol(symbol);
        while (section.starts_with('.'))
            section.erase(section.begin());
        if (section.empty())
            section = "_unmapped";
        return GlobalGroupKey{core::generated_source_path_component(section), symbol.namespace_name};
    };
    std::map<GlobalGroupKey, GlobalGroup> groups;
    const auto register_group = [&](const GeneratedGlobalSymbol& symbol) -> GlobalGroup& {
        auto key = group_key_for(symbol);
        auto& group = groups[key];
        group.section_name = key.first;
        group.namespace_name = key.second;
        group.namespace_identity = symbol.namespace_id.empty() ? symbol.namespace_name : symbol.namespace_id.value();
        return group;
    };
    for (const auto& [id, symbol] : symbols)
        if (!global_aliases.contains(id) && !symbol.name.starts_with("__imp_"))
            register_group(symbol).candidates.push_back(std::addressof(symbol));
    for (const auto& [id, symbol] : recovered_global_symbols)
        if (!symbols.contains(id) && !global_aliases.contains(id) && !symbol.name.starts_with("__imp_"))
            register_group(symbol).candidates.push_back(std::addressof(symbol));

    const auto shard_path = [](const GlobalGroup& group, std::size_t index) {
        auto filename = std::string{"default"};
        if (index != 0U)
            filename += "_" + std::format("{:04}", index);
        filename += ".h";
        return core::generated_source_global_header_relative_path(
                   group.section_name, group.namespace_name, filename, group.namespace_identity)
            .generic_string();
    };
    std::map<std::size_t, core::GeneratedSourceFile> normalization_input;
    for (const auto& file : existing_headers)
        if (context_.materialization_service->global_shard_index_from_path(
                file.relative_path, context_.project_state.descriptor.rootPath)) {
            const auto synthetic_index = normalization_input.size();
            normalization_input.emplace(synthetic_index, file);
        }
    const auto ownership = context_.materialization_service->normalize_global_shard_ownership(
        core::SourceMaterializationGlobalShardOwnershipRequest{
            .files_by_shard = std::move(normalization_input),
            .canonical_alias_for_identity = [&global_aliases](const std::string& id)
                -> std::optional<std::string> {
                const auto alias = global_aliases.find(id);
                return alias == global_aliases.end() ? std::nullopt : std::optional{alias->second};
            },
        });
    if (!ownership)
        throw RpcError{-32001, "Unable to normalize generated global ownership: " + ownership.error().message};

    std::vector<core::GeneratedSourceFile> stale_layout_updates;
    std::vector<std::string> stale_layout_removals;
    for (const auto& [synthetic_index, original_file] : ownership->files_by_shard) {
        static_cast<void>(synthetic_index);
        const auto shard_index = context_.materialization_service->global_shard_index_from_path(
            original_file.relative_path, context_.project_state.descriptor.rootPath);
        if (!shard_index)
            continue;
        auto file = original_file;
        std::erase_if(file.members, [&](const auto& member) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                member.role != core::GeneratedSourceEntityRole::declaration)
                return false;
            const auto symbol = symbols.find(member.entity_id);
            if (symbol != symbols.end())
                return symbol->second.name.starts_with("__imp_");
            const auto recovered = recovered_global_symbols.find(member.entity_id);
            return recovered != recovered_global_symbols.end() && recovered->second.name.starts_with("__imp_");
        });
        const bool pruned_imports = file.members.size() != original_file.members.size();
        std::optional<GlobalGroupKey> selected_group;
        bool valid_group = !file.members.empty();
        for (const auto& member : file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                member.role != core::GeneratedSourceEntityRole::declaration) {
                valid_group = false;
                break;
            }
            const auto symbol = symbols.find(member.entity_id);
            const auto recovered = recovered_global_symbols.find(member.entity_id);
            const auto* value = symbol != symbols.end() ? std::addressof(symbol->second)
                                                        : recovered != recovered_global_symbols.end()
                                                              ? std::addressof(recovered->second)
                                                              : nullptr;
            if (value == nullptr) {
                valid_group = false;
                break;
            }
            const auto key = group_key_for(*value);
            if (selected_group && *selected_group != key) {
                valid_group = false;
                break;
            }
            selected_group = key;
        }
        if (valid_group && selected_group && groups.contains(*selected_group) &&
            file.relative_path == shard_path(groups.at(*selected_group), *shard_index)) {
            auto& group = groups.at(*selected_group);
            group.shards.insert_or_assign(*shard_index, file);
            if (ownership->changed_shards.contains(synthetic_index) || pruned_imports)
                group.changed_shards.emplace(*shard_index);
            continue;
        }
        auto stale = original_file;
        std::erase_if(stale.members, [](const auto& member) {
            return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                   member.role == core::GeneratedSourceEntityRole::declaration;
        });
        if (stale.members == original_file.members)
            continue;
        if (stale.members.empty())
            stale_layout_removals.push_back(stale.id);
        else
            stale_layout_updates.push_back(std::move(stale));
    }

    std::map<std::string, std::pair<GlobalGroupKey, std::size_t>, std::less<>> current_owners;
    std::map<core::GeneratedSourceFileMember, std::pair<GlobalGroupKey, std::size_t>> layout_members;
    constexpr auto owner_page_size = core::contracts::maximum_generated_source_member_owner_batch_size;
    for (auto& [key, group] : groups)
        for (const auto& [index, file] : group.shards)
            for (const auto& member : file.members)
                if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                    member.role == core::GeneratedSourceEntityRole::declaration) {
                    current_owners.try_emplace(member.entity_id, key, index);
                    layout_members.try_emplace(member, key, index);
                }

    // Imported file layouts can predate the reverse member-owner projection. Re-persist only the affected bounded
    // shards so selected-global navigation can resolve the durable file owner by identity.
    std::vector<core::GeneratedSourceFileMember> layout_member_batch;
    layout_member_batch.reserve(owner_page_size);
    std::unordered_set<std::string> indexed_layout_member_ids;
    const auto record_indexed_layout_owners = [&](std::span<const core::GeneratedSourceFileMember> members) {
        if (members.empty())
            return;
        const auto owners = project_provider.generated_source_member_owners(members);
        if (!owners)
            throw RpcError{-32001, "Unable to resolve indexed global shard owners: " + owners.error().message};
        for (const auto& owner : *owners)
            indexed_layout_member_ids.emplace(owner.member.entity_id);
    };
    for (const auto& [member, owner] : layout_members) {
        static_cast<void>(owner);
        layout_member_batch.push_back(member);
        if (layout_member_batch.size() == owner_page_size) {
            record_indexed_layout_owners(layout_member_batch);
            layout_member_batch.clear();
        }
    }
    record_indexed_layout_owners(layout_member_batch);
    for (const auto& [member, owner] : layout_members)
        if (!indexed_layout_member_ids.contains(member.entity_id))
            groups.at(owner.first).changed_shards.emplace(owner.second);

    // Keep user-moved globals in whichever generated file currently owns them. The common generated-source file
    // index is authoritative for locations outside the default PE-section/namespace shard directories.
    std::unordered_set<std::string> externally_owned_global_ids;
    std::vector<core::GeneratedSourceFileMember> candidate_members;
    candidate_members.reserve(owner_page_size);
    const auto preserve_external_owners = [&](std::span<const core::GeneratedSourceFileMember> members) {
        if (members.empty())
            return;
        const auto owners = project_provider.generated_source_member_owners(
            members);
        if (!owners)
            throw RpcError{-32001, "Unable to preserve moved global file owners: " + owners.error().message};
        for (const auto& owner : *owners)
            if (!context_.materialization_service->global_shard_index_from_path(
                    owner.relative_path, context_.project_state.descriptor.rootPath))
                externally_owned_global_ids.emplace(owner.member.entity_id);
    };
    for (const auto& [key, group] : groups) {
        static_cast<void>(key);
        for (const auto* candidate : group.candidates) {
            if (current_owners.contains(candidate->id))
                continue;
            candidate_members.push_back({core::GeneratedSourceEntityKind::global, candidate->id,
                                          core::GeneratedSourceEntityRole::declaration});
            if (candidate_members.size() == owner_page_size) {
                preserve_external_owners(candidate_members);
                candidate_members.clear();
            }
        }
    }
    preserve_external_owners(candidate_members);

    for (auto& [key, group] : groups) {
        std::map<std::size_t, std::size_t> counts;
        for (const auto& [index, file] : group.shards) {
            const auto count = std::ranges::count_if(file.members, [](const auto& member) {
                return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                       member.role == core::GeneratedSourceEntityRole::declaration;
            });
            if (count > GeneratedSourceRepository::default_global_file_member_limit)
                throw RpcError{-32001, "A section/namespace global shard exceeds its 1000-member capacity."};
            counts.emplace(index, static_cast<std::size_t>(count));
        }
        const auto plan = context_.materialization_service->plan_global_source_shards(
            core::SourceMaterializationGlobalShardPlanRequest{
                .candidate_count = group.candidates.size(),
                .visit_candidates = [&group](const auto& visit) {
                    for (const auto* candidate : group.candidates)
                        visit(*candidate);
                },
                .existing_member_counts = std::move(counts),
                .is_alias = [&global_aliases](std::string_view id) {
                    return global_aliases.contains(std::string{id});
                },
                .has_indexed_owner = [&current_owners, &externally_owned_global_ids, &key](std::string_view id) {
                    if (externally_owned_global_ids.contains(std::string{id}))
                        return true;
                    const auto owner = current_owners.find(id);
                    return owner != current_owners.end() && owner->second.first == key;
                },
                .maximum_candidates = 1000000U,
                .maximum_members_per_shard = GeneratedSourceRepository::default_global_file_member_limit,
            });
        if (!plan)
            throw RpcError{-32001, "Unable to assign section/namespace global shards: " + plan.error().message};
        for (const auto& assignment : plan->assignments) {
            if (assignment.symbol == nullptr)
                throw RpcError{-32001, "Generated global shard plan contains an invalid symbol reference."};
            auto file = group.shards.find(assignment.shard_index);
            if (file == group.shards.end()) {
                core::GeneratedSourceFile next;
                next.relative_path = shard_path(group, assignment.shard_index);
                next.id = core::generated_source_file_identity(next.relative_path).id;
                next.kind = core::GeneratedSourceFileKind::header;
                group.shards.emplace(assignment.shard_index, std::move(next));
                file = group.shards.find(assignment.shard_index);
            }
            file->second.members.push_back({core::GeneratedSourceEntityKind::global, assignment.symbol->id,
                                            core::GeneratedSourceEntityRole::declaration});
            group.changed_shards.emplace(assignment.shard_index);
            current_owners.insert_or_assign(assignment.symbol->id, std::pair{key, assignment.shard_index});
        }
    }

    // Keep definitions beside their new section/namespace declaration shards. In particular, if a project is
    // rematerialized from the former flat layout, release old globals/default.cpp ownership before the new headers
    // are published so the companion publisher can assign each definition to its matching nested .cpp file.
    std::vector<core::GeneratedSourceFile> stale_definition_updates;
    std::vector<std::string> stale_definition_removals;
    std::optional<std::string> implementation_after_path;
    do {
        const auto page = project_provider.generated_source_file_page(
            {.path_prefix = "globals/",
             .after_path = implementation_after_path,
             .limit = 100U,
             .kind = core::GeneratedSourceFileKind::implementation});
        if (!page)
            throw RpcError{-32001, "Unable to page generated global implementation layouts: " +
                                       page.error().message};
        std::vector<std::string> ids;
        ids.reserve(page->files.size());
        for (const auto& summary : page->files)
            ids.push_back(summary.id);
        constexpr auto file_batch_size = core::contracts::maximum_generated_source_file_identity_batch_size;
        for (std::size_t offset{}; offset < ids.size(); offset += file_batch_size) {
            const auto count = std::min(file_batch_size, ids.size() - offset);
            const auto layouts = project_provider.generated_source_files_by_identity(
                std::span<const std::string>{ids}.subspan(offset, count));
            if (!layouts)
                throw RpcError{-32001, "Unable to read generated global implementation layouts: " +
                                           layouts.error().message};
            for (const auto& file : *layouts) {
                auto stale = file;
                std::erase_if(stale.members, [&](const auto& member) {
                    if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                        member.role != core::GeneratedSourceEntityRole::definition)
                        return false;
                    const auto owner = current_owners.find(member.entity_id);
                    if (owner == current_owners.end())
                        return true;
                    const auto& [group_key, shard_index] = owner->second;
                    const auto declaration_path = shard_path(groups.at(group_key), shard_index);
                    const auto expected_definition_path =
                        core::generated_global_definition_relative_path(declaration_path).generic_string();
                    return expected_definition_path.empty() || file.relative_path != expected_definition_path;
                });
                if (stale.members == file.members)
                    continue;
                if (stale.members.empty())
                    stale_definition_removals.push_back(stale.id);
                else
                    stale_definition_updates.push_back(std::move(stale));
            }
        }
        implementation_after_path = page->next_after_path;
    } while (implementation_after_path.has_value());

    // Retire legacy/mis-grouped memberships before assigning their canonical IDs into the new paths.
    constexpr std::size_t mutation_batch_files{64U};
    const auto commit_file_batches = [&](std::vector<core::GeneratedSourceFile> files,
                                         std::vector<std::string> removals, std::string_view description) {
        for (std::size_t offset{}; offset < files.size(); offset += mutation_batch_files) {
            const auto count = std::min(mutation_batch_files, files.size() - offset);
            std::vector<core::GeneratedSourceFile> batch(files.begin() + static_cast<std::ptrdiff_t>(offset),
                                                          files.begin() + static_cast<std::ptrdiff_t>(offset + count));
            auto batch_removals = offset + count == files.size() ? removals : std::vector<std::string>{};
            const auto committed = context_.project_state.facade->mutate_generated_source_files(
                std::move(batch), std::move(batch_removals), std::nullopt);
            if (!committed)
                throw RpcError{-32001, "Unable to persist " + std::string{description} + ": " +
                                           committed.error().message};
        }
        if (files.empty() && !removals.empty()) {
            const auto committed = context_.project_state.facade->mutate_generated_source_files(
                {}, std::move(removals), std::nullopt);
            if (!committed)
                throw RpcError{-32001, "Unable to remove obsolete global source layouts: " + committed.error().message};
        }
    };
    commit_file_batches(std::move(stale_layout_updates), std::move(stale_layout_removals),
                        "obsolete global source memberships");
    commit_file_batches(std::move(stale_definition_updates), std::move(stale_definition_removals),
                        "obsolete global definition memberships");

    std::vector<std::string> shard_paths;
    for (const auto& [key, group] : groups) {
        static_cast<void>(key);
        for (const auto& [index, file] : group.shards) {
            static_cast<void>(index);
            shard_paths.push_back(file.relative_path);
        }
    }
    std::ranges::sort(shard_paths);
    std::vector<core::GeneratedSourceFile> files_to_persist;
    for (auto& [key, group] : groups) {
        static_cast<void>(key);
        for (const auto index : group.changed_shards)
            files_to_persist.push_back(group.shards.at(index));
    }
    commit_file_batches(std::move(files_to_persist), {}, "section/namespace global shard assignments");

    std::vector<source::SourceTreeFile> result;
    result.reserve(shard_paths.size());
    for (auto& [key, group] : groups) {
        static_cast<void>(key);
        for (const auto& [index, file] : group.shards) {
            static_cast<void>(index);
            std::optional<core::SourceMaterializedFile> materialized;
            std::vector<core::SourceMaterializedFile> companions;
            if (materialize_outputs) {
                core::SourceMaterializedFile output;
                static_cast<void>(materialize_generated_source_header_file(
                    file, std::nullopt, {}, false, std::addressof(output), true, metadata.get(), nullptr,
                    std::addressof(companions)));
                materialized = std::move(output);
            }
            result.push_back({file, std::move(materialized), std::move(companions)});
        }
    }
    std::ranges::sort(result.begin(), result.end(), [](const auto& left, const auto& right) {
        return left.file.relative_path < right.file.relative_path;
    });
    return result;
}

[[nodiscard]] ArtifactChangeSet
BackendSourceRpcService::materialize_generated_source_header_file(
    const core::GeneratedSourceFile& file, std::optional<core::GeneratedSourceFileMember> replacement_member,
    std::string_view replacement_text, bool write_file, core::SourceMaterializedFile* materialized_output,
    bool queue_missing_function_artifacts, const SourceProjectMetadata* metadata,
    const std::unordered_map<std::string, std::unordered_set<std::string>>* omitted_header_dependencies,
    std::vector<core::SourceMaterializedFile>* companion_outputs,
    std::shared_ptr<const core::contracts::IProjectQuery> pinned_query) const {
        telemetry::Span prepare_span{"source.header_file.prepare", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
        prepare_span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(file.members.size()));
        if (file.kind != core::GeneratedSourceFileKind::header)
            throw RpcError{-32602, "Generated-source entity layouts are supported only in headers."};
        if (!context_.project_state.facade)
            throw RpcError{-32001, "A project must be open before publishing a generated header."};
        const auto live_query = context_.project_state.facade->query();
        const auto query = pinned_query ? std::move(pinned_query)
                                        : (live_query ? live_query->pinned_snapshot() : nullptr);
        if (!query)
            throw RpcError{-32001, "Unable to pin the generated header's project query."};
        const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{
            query, context_.project_state.facade};
        prepare_span.attribute("recode.source.file.project_revision",
                               static_cast<std::int64_t>(project_provider.current_revision().value));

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
        input.project_revision = project_provider.current_revision().value;
        input.target_pointer_size = target_pointer_size();
        input.target_wchar_size = target_wchar_size();
        const auto overlay_revision = source_version();
        if (file.relative_path == "types/builtins.h" && context_.project_state.facade)
            input.builtin_user_operation_names = context_.project_state.facade->user_operation_names();
        input.file_generation = std::max<std::uint64_t>(1U, overlay_revision);
        input.file = file;
        input.source_identity = {file.id};
        input.overlay_revision = overlay_revision;
        input.include_source_map = true; // Persist typed entity ranges with the exact generated file generation.
        input.replacement_member = replacement_member;
        input.replacement_source = std::string{replacement_text};
        if (metadata != nullptr && metadata->all_data_types_loaded) {
            input.source_type_names_by_id = metadata->host_safe_source_type_names_by_id;
            input.omitted_header_dependencies = metadata->omitted_header_dependencies;
        }
        if (omitted_header_dependencies != nullptr)
            for (const auto& [owner_path, omitted_paths] : *omitted_header_dependencies) {
                auto& merged = input.omitted_header_dependencies[owner_path];
                merged.insert(omitted_paths.begin(), omitted_paths.end());
            }

        constexpr auto descriptor_batch_size = core::contracts::maximum_project_model_type_descriptor_lookup_count;
        std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> type_cache;
        type_cache.reserve(type_ids.size() + function_ids.size() * 3U + 32U);
        if (metadata != nullptr && metadata->all_data_types_loaded) {
            for (const auto& type_id : type_ids) {
                const auto found = metadata->type_indices.find(type_id);
                if (found != metadata->type_indices.end() && found->second < metadata->data_types.size())
                    type_cache.insert_or_assign(type_id, metadata->data_types[found->second]);
            }
        } else {
            for (std::size_t offset{}; offset < type_ids.size(); offset += descriptor_batch_size) {
                const auto count = std::min(descriptor_batch_size, type_ids.size() - offset);
                const auto descriptors = project_provider.data_types_by_identity_checked(
                    std::span<const std::string>{type_ids}.subspan(offset, count));
                if (!descriptors)
                    throw RpcError{-32001,
                                   "Unable to read types owned by the generated header: " + descriptors.error().message};
                for (const auto& descriptor : *descriptors)
                    type_cache.insert_or_assign(descriptor.id, descriptor);
            }
        }
        if (type_cache.size() < type_ids.size())
            throw RpcError{-32001, "A type assigned to the generated header no longer exists."};

        std::map<std::string, GeneratedGlobalSymbol> globals;
        const auto retained_globals = context_.source_state.repository.generated_global_symbols();
        std::vector<std::string> global_ids;
        global_ids.reserve(file.members.size());
        for (const auto& member : file.members) {
            if (member.entity_kind == core::GeneratedSourceEntityKind::global)
                global_ids.push_back(member.entity_id);
        }
        // Resolve the complete bounded member set from the SQLite symbol projection in one batch. Besides
        // avoiding per-global event/type lookups, this resolves stale address-based identities through the
        // same identity/address contract used by source refresh.
        globals = project_global_symbols_by_identity(query, global_ids);
        for (const auto& id : global_ids) {
            auto symbol = [&]() -> std::optional<GeneratedGlobalSymbol> {
                if (const auto found = globals.find(id); found != globals.end())
                    return found->second;
                return known_generated_global_symbol(query, id);
            }();
            if (retained_globals) {
                if (const auto found = retained_globals->symbols.find(id);
                    found != retained_globals->symbols.end())
                    if (!symbol)
                        symbol = found->second;
                    else {
                        if (symbol->type_id.empty())
                            symbol->type_id = found->second.type_id;
                        if (symbol->size == 0U)
                            symbol->size = found->second.size;
                    }
            }
            if (!symbol)
                throw RpcError{-32001,
                               "Unable to read global member " + id + " for the generated header."};
            globals.insert_or_assign(id, std::move(*symbol));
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
        telemetry::Span function_snapshot_span{"source.header_file.function_snapshot_read",
                                               telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                               "source"};
        for (std::size_t offset{}; offset < function_ids.size(); offset += function_batch_size) {
            const auto count = std::min(function_batch_size, function_ids.size() - offset);
            const auto selected = project_provider.function_snapshots_by_identity(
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
        telemetry::Span function_artifact_span{"source.header_file.function_artifacts",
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
            if (function.external) {
                const auto native_name = TypeRendering::source_function_identifier(function.name);
                if (!function.signature) {
                    // A GZF external FUNCTION symbol can lack Function Data, so no ABI prototype is available.
                    // Keep it discoverable and compilable through the same generated library header; the variadic
                    // stub is deliberately type-agnostic and can later be replaced by the SDK header.
                    input.function_artifacts.push_back({
                        function.key.entity.value(),
                        "void " + native_name + "(...) { throw \"No implementation for imported function: " +
                            native_name + "\"; }",
                        std::nullopt,
                        {},
                        {},
                        {}});
                    continue;
                }
                input.function_artifacts.push_back({function.key.entity.value(),
                                                    "void " + native_name + "(void) {}",
                                                    function.signature,
                                                    {},
                                                    {},
                                                    {}});
                continue;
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
            input.function_artifacts.push_back({function.key.entity.value(), artifact->source, artifact->signature,
                                                {}, {}, {}, artifact->has_hidden_return_parameter});
        }
        function_artifact_span.attribute("recode.source.file.artifact_count",
                                         static_cast<std::int64_t>(input.function_artifacts.size()));
        function_artifact_span.attribute("recode.source.file.artifact_source_bytes",
                                         static_cast<std::int64_t>(function_artifact_source_bytes));
        function_artifact_span.result("source_text_artifacts_loaded");
        function_artifact_span.end();
        input.functions = std::move(functions);
        telemetry::Span function_dependency_span{"source.header_file.function_dependencies",
                                                 telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                 "source"};
        function_dependency_span.attribute("recode.source.file.function_count",
                                           static_cast<std::int64_t>(input.function_dependencies.size()));
        function_dependency_span.result("skipped_declaration_file");
        function_dependency_span.end();

        // Recovered signatures can retain a native pointer spelling instead of a descriptor ID. Seed the
        // file-local type closure from the same pointee spelling used by the header renderer. Exact namespace
        // lookup keeps a same-named type in another namespace from becoming a dependency of this declaration.
        std::vector<core::contracts::ProjectModelDataTypeNameOwnerCandidate> native_pointees;
        std::set<std::string> seen_pointees;
        const auto enqueue_pointee = [&](std::string_view pointee) {
            if (!seen_pointees.emplace(pointee).second)
                return;
            const auto separator = pointee.rfind("::");
            native_pointees.push_back({
                std::string{separator == std::string_view::npos ? pointee : pointee.substr(separator + 2U)},
                separator == std::string_view::npos ? std::string{} : std::string{pointee.substr(0U, separator)},
            });
        };
        for (const auto& id : pending_type_ids)
            if (const auto pointee = TypeRendering::native_pointer_pointee_name(id))
                enqueue_pointee(*pointee);
        for (const auto& artifact : input.function_artifacts)
            if (const auto pointee = source::GeneratedSourceTextBuilder::native_thiscall_receiver_pointee_name(
                    artifact.source))
                enqueue_pointee(*pointee);
        for (const auto& artifact : input.function_artifacts)
            if (!artifact.signature)
                for (const auto& pointee : source::GeneratedSourceTextBuilder::native_function_pointer_pointee_names(
                         artifact.source))
                    enqueue_pointee(pointee);
        constexpr auto pointee_batch_size = core::contracts::maximum_project_model_type_name_owner_lookup_count;
        for (std::size_t offset{}; offset < native_pointees.size(); offset += pointee_batch_size) {
            const auto count = std::min(pointee_batch_size, native_pointees.size() - offset);
            const auto owners = project_provider.data_type_name_owners_checked(
                std::span<const core::contracts::ProjectModelDataTypeNameOwnerCandidate>{native_pointees}
                    .subspan(offset, count));
            if (!owners)
                throw RpcError{-32001, "Unable to resolve native pointer types for the generated header: " +
                                           owners.error().message};
            for (const auto& owner : *owners)
                enqueue_type(owner.type_id);
        }

        telemetry::Span dependency_span{"source.header_file.type_dependency_prefetch",
                                        telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        std::size_t batch_count{};
        std::size_t requested_count{};
        std::size_t result_count{};
        std::size_t fallback_lookup_count{};
        prefetch_type_descriptor_closure(query, owner_type_ids, pending_type_ids, type_cache, dependency_span,
                                         batch_count, requested_count, result_count, fallback_lookup_count, metadata,
                                         file.relative_path, std::addressof(input.omitted_header_dependencies));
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

        auto source_files = source_files_for_type_dependencies(query, emitted_type_ids, std::addressof(file),
                                                               metadata);
        if (!source_files)
            throw RpcError{-32001, "Unable to resolve generated type dependencies for the shared header: " +
                                       source_files.error().message};
        const auto primitive = project_provider.generated_source_file("generated-source:types/builtins.h");
        if (!primitive)
            throw RpcError{-32001, "Unable to resolve the primitive generated source file: " +
                                       primitive.error().message};
        if (primitive->has_value() && std::ranges::none_of(*source_files, [&](const auto& candidate) {
                return candidate.id == primitive->value().id;
            }))
            source_files->push_back(std::move(**primitive));
        input.generated_source_files = std::move(*source_files);

        // Capture initial bytes only for this bounded global file. Never attach them to the cached project-wide
        // global-symbol snapshot: the byte and pointer working set dies with this one materialization request.
        struct PointerSlotBinding final {
            std::size_t initializer_index{};
            std::string pointer_type_id;
            std::uint32_t storage_width{};
            core::Address address;
        };
        constexpr std::size_t maximum_initializer_bytes_per_global{4U * 1024U * 1024U};
        constexpr std::size_t maximum_initializer_bytes_per_file{16U * 1024U * 1024U};
        constexpr std::size_t maximum_pointer_slots_per_file{16384U};
        input.require_global_initializers = !input.globals.empty();
        input.global_initializers.reserve(input.globals.size());
        std::vector<PointerSlotBinding> pointer_slot_bindings;
        pointer_slot_bindings.reserve(std::min(maximum_pointer_slots_per_file, input.globals.size() * 4U));
        telemetry::Span initializer_resolution_span{"source.global_initializer.capture_and_resolve",
                                                    telemetry::current_operation_id(),
                                                    telemetry::SpanKind::internal, "source"};
        std::size_t initializer_bytes_read{};
        std::size_t inferred_initializer_extent_count{};
        std::size_t resolved_pointer_target_count{};
        std::size_t unresolved_pointer_target_count{};
        bool big_endian{};
        const auto& architecture = context_.project_state.descriptor.architecture;
        big_endian = architecture.find(":BE:") != std::string::npos || architecture.find("_BE") != std::string::npos;
        for (auto& global : input.globals) {
            core::SourceMaterializationGlobalInitializer snapshot;
            snapshot.global_id = global.id;
            snapshot.pointer_size = input.target_pointer_size;
            snapshot.byte_order = big_endian ? core::SourceMaterializationByteOrder::big
                                             : core::SourceMaterializationByteOrder::little;
            auto global_type = std::ranges::find(input.types, global.type_id, &core::DataTypeDescriptor::id);
            auto string_type = global_type;
            std::unordered_set<std::string_view> string_type_path;
            while (string_type != input.types.end() && string_type->kind == core::DataTypeKind::typedef_type &&
                   !string_type->element_type.empty() && string_type_path.emplace(string_type->id).second)
                string_type = std::ranges::find(input.types, string_type->element_type,
                                                &core::DataTypeDescriptor::id);
            const bool terminated_c_string = string_type != input.types.end() &&
                                             TypeRendering::is_string_type_name(string_type->name);
            if (global.size == 0U) {
                if (global_type != input.types.end())
                    global.size = global_type->size;
                if (global.size == 0U) {
                    const auto inferred = GlobalInitializerPlanner::infer_storage_extent(
                        global.type_id, input.types, input.target_pointer_size, maximum_initializer_bytes_per_global);
                    if (inferred && *inferred <= std::numeric_limits<std::uint32_t>::max()) {
                        global.size = static_cast<std::uint32_t>(*inferred);
                        ++inferred_initializer_extent_count;
                    }
                }
            }
            if (global.size == 0U && !terminated_c_string) {
                snapshot.diagnostics.push_back(
                    "Global has no declared storage extent and its current type layout does not provide a bounded extent");
                input.global_initializers.push_back(std::move(snapshot));
                continue;
            }
            if (global.space.empty()) {
                snapshot.diagnostics.push_back("Global has no address-space identity");
                input.global_initializers.push_back(std::move(snapshot));
                continue;
            }
            if (global.size > maximum_initializer_bytes_per_global ||
                global.size > maximum_initializer_bytes_per_file -
                                  std::min(maximum_initializer_bytes_per_file, initializer_bytes_read)) {
                snapshot.diagnostics.push_back("Global initializer snapshot exceeds the bounded per-file byte budget");
                input.global_initializers.push_back(std::move(snapshot));
                continue;
            }
            const core::Address address{core::AddressSpaceId{global.space}, global.address};
            const auto region_result = project_provider.memory_region_at(address);
            if (!region_result) {
                snapshot.diagnostics.push_back("Unable to classify the global's mapped memory: " +
                                               region_result.error().message);
                input.global_initializers.push_back(std::move(snapshot));
                continue;
            }
            if (!region_result->has_value()) {
                snapshot.diagnostics.push_back("Global address is outside every mapped memory region");
                input.global_initializers.push_back(std::move(snapshot));
                continue;
            }
            const auto& region = **region_result;
            if (terminated_c_string) {
                if (address.offset < region.range.start.offset || address.offset > region.range.end.offset ||
                    region.range.start.space != address.space || region.range.end.space != address.space) {
                    snapshot.diagnostics.push_back("String global address is outside its mapped memory region");
                    input.global_initializers.push_back(std::move(snapshot));
                    continue;
                }
                const auto remaining_file_budget = maximum_initializer_bytes_per_file -
                                                   std::min(maximum_initializer_bytes_per_file,
                                                            initializer_bytes_read);
                const auto available_region_bytes = region.range.end.offset - address.offset + 1U;
                const auto read_limit = static_cast<std::size_t>(std::min<std::uint64_t>(
                    std::min<std::size_t>(maximum_initializer_bytes_per_global, remaining_file_budget),
                    available_region_bytes));
                if (read_limit == 0U) {
                    snapshot.diagnostics.push_back("String global initializer snapshot reached its bounded byte budget");
                    input.global_initializers.push_back(std::move(snapshot));
                    continue;
                }
                if (!region.initialized && !region.file_backed) {
                    snapshot.bytes = {0U};
                    snapshot.bytes_complete = true;
                    global.size = 1U;
                    ++initializer_bytes_read;
                    input.global_initializers.push_back(std::move(snapshot));
                    continue;
                }
                constexpr std::size_t string_read_chunk_bytes{4096U};
                bool terminated{};
                for (std::size_t offset{}; offset < read_limit;) {
                    const auto count = std::min(string_read_chunk_bytes, read_limit - offset);
                    const core::Address chunk_address{address.space, address.offset + offset};
                    const auto bytes = project_provider.read_project_memory(chunk_address, count);
                    if (!bytes) {
                        snapshot.diagnostics.push_back("Unable to read initialized string bytes: " +
                                                       bytes.error().message);
                        break;
                    }
                    const auto values = bytes->values();
                    const auto terminator = std::ranges::find(values, std::uint8_t{0U});
                    const auto consumed = static_cast<std::size_t>(terminator - values.begin());
                    const auto append_count = terminator == values.end() ? values.size() : consumed + 1U;
                    snapshot.bytes.insert(snapshot.bytes.end(), values.begin(), values.begin() + append_count);
                    offset += append_count;
                    if (terminator != values.end()) {
                        terminated = true;
                        break;
                    }
                    if (values.size() != count) {
                        snapshot.diagnostics.push_back("Project memory returned fewer bytes while reading a string");
                        break;
                    }
                }
                snapshot.bytes_complete = terminated;
                global.size = snapshot.bytes.size();
                initializer_bytes_read += snapshot.bytes.size();
                if (!terminated)
                    snapshot.diagnostics.push_back("String global has no NUL terminator within the bounded mapped range");
                input.global_initializers.push_back(std::move(snapshot));
                continue;
            }
            const bool range_fits = region.range.start.space == address.space &&
                                    region.range.end.space == address.space &&
                                    address.offset >= region.range.start.offset &&
                                    address.offset <= region.range.end.offset &&
                                    static_cast<std::uint64_t>(global.size - 1U) <=
                                        region.range.end.offset - address.offset;
            if (!range_fits) {
                snapshot.diagnostics.push_back("Global storage extends beyond its mapped memory region");
                input.global_initializers.push_back(std::move(snapshot));
                continue;
            }
            if (!region.initialized && !region.file_backed) {
                snapshot.zero_fill = true;
                snapshot.bytes_complete = true;
                input.global_initializers.push_back(std::move(snapshot));
                continue;
            }
            const auto bytes = project_provider.read_project_memory(address, global.size);
            if (!bytes) {
                snapshot.diagnostics.push_back("Unable to read initialized global bytes: " + bytes.error().message);
                input.global_initializers.push_back(std::move(snapshot));
                continue;
            }
            snapshot.bytes.assign(bytes->values().begin(), bytes->values().end());
            snapshot.bytes_complete = snapshot.bytes.size() == global.size;
            initializer_bytes_read += snapshot.bytes.size();
            if (!snapshot.bytes_complete)
                snapshot.diagnostics.push_back("Project memory returned fewer bytes than the declared global extent");
            const auto pointer_slots = GlobalInitializerPlanner::collect_pointer_slots(
                global.type_id, global.size, input.types, input.target_pointer_size,
                maximum_pointer_slots_per_file - pointer_slot_bindings.size());
            for (const auto& slot : pointer_slots) {
                const auto pointer_width = slot.storage_width;
                if (slot.offset > global.size || pointer_width > global.size - slot.offset)
                    continue;
                pointer_slot_bindings.push_back(
                    {input.global_initializers.size(), slot.pointer_type_id, pointer_width,
                     core::Address{address.space, address.offset + slot.offset}});
            }
            if (pointer_slot_bindings.size() >= maximum_pointer_slots_per_file)
                snapshot.diagnostics.push_back("Pointer-slot collection reached the 16384-slot per-file bound");
            input.global_initializers.push_back(std::move(snapshot));
        }

        // Prefer an exact, typed, non-control-flow reference beginning at the pointer slot. Bound each source page
        // to 64 rows and retain only its strongest candidate for later address/identity resolution.
        std::vector<std::optional<core::Reference>> selected_pointer_references(pointer_slot_bindings.size());
        std::vector<std::int32_t> selected_reference_scores(pointer_slot_bindings.size(), -1);
        std::vector<bool> conflicted_pointer_references(pointer_slot_bindings.size());
        std::vector<core::Address> pointer_slot_addresses;
        pointer_slot_addresses.reserve(pointer_slot_bindings.size());
        for (const auto& binding : pointer_slot_bindings)
            pointer_slot_addresses.push_back(binding.address);
        const auto reference_target_key = [](const core::Reference& reference) {
            if (reference.target_entity)
                return "entity:" + reference.target_entity->value();
            return reference.target ? "address:" + core::format_address(*reference.target) :
                                      "location:" + reference.location_name;
        };
        const auto reference_score = [](const core::Reference& reference) {
            std::int32_t score{};
            if (reference.origin == core::ReferenceOrigin::user_defined ||
                reference.origin == core::ReferenceOrigin::imported)
                score += 8;
            else if (reference.origin == core::ReferenceOrigin::analysis)
                score += 4;
            else if (reference.origin == core::ReferenceOrigin::ai)
                score += 2;
            if (reference.primary)
                score += 2;
            return score;
        };
        constexpr std::size_t reference_source_batch_size{64U};
        constexpr std::size_t maximum_pointer_reference_pages{4U};
        for (std::size_t batch_offset{}; batch_offset < pointer_slot_bindings.size();
             batch_offset += reference_source_batch_size) {
            const auto batch_count = std::min(reference_source_batch_size, pointer_slot_bindings.size() - batch_offset);
            const auto addresses = std::span<const core::Address>{pointer_slot_addresses}.subspan(batch_offset,
                                                                                                  batch_count);
            for (std::size_t page_offset{}; page_offset < maximum_pointer_reference_pages * 64U; page_offset += 64U) {
                const auto pages = project_provider.references_from_pages(addresses, page_offset, 64U);
                if (!pages) {
                    for (std::size_t local{}; local < batch_count; ++local)
                        input.global_initializers[pointer_slot_bindings[batch_offset + local].initializer_index]
                            .diagnostics.push_back("Unable to query pointer-slot references: " +
                                                   pages.error().message);
                    break;
                }
                bool has_more{};
                for (std::size_t local{}; local < std::min(batch_count, pages->size()); ++local) {
                    const auto slot_index = batch_offset + local;
                    const auto& page = (*pages)[local];
                    const auto initializer_index = pointer_slot_bindings[slot_index].initializer_index;
                    if (page.total_count > page_offset + page.references.size())
                        has_more = true;
                    for (const auto& reference : page.references) {
                        if (reference.source != pointer_slot_bindings[slot_index].address ||
                            reference.source_reference ||
                            (reference.location_kind != core::ReferenceLocationKind::memory &&
                             reference.location_kind != core::ReferenceLocationKind::external))
                            continue;
                        const auto kind = core::effective_reference_kind(reference);
                        if (kind != core::ReferenceKind::data && kind != core::ReferenceKind::scalar &&
                            kind != core::ReferenceKind::external && kind != core::ReferenceKind::read &&
                            kind != core::ReferenceKind::write && kind != core::ReferenceKind::read_write)
                            continue;
                        const auto score = reference_score(reference);
                        if (score > selected_reference_scores[slot_index]) {
                            selected_reference_scores[slot_index] = score;
                            selected_pointer_references[slot_index] = reference;
                            conflicted_pointer_references[slot_index] = false;
                        } else if (score == selected_reference_scores[slot_index] &&
                                   selected_pointer_references[slot_index] &&
                                   reference_target_key(*selected_pointer_references[slot_index]) !=
                                       reference_target_key(reference)) {
                            conflicted_pointer_references[slot_index] = true;
                        }
                    }
                    if (!page.total_count_is_exact && page.references.size() == 64U)
                        has_more = true;
                }
                if (!has_more)
                    break;
                if (page_offset + 64U >= maximum_pointer_reference_pages * 64U)
                    for (std::size_t local{}; local < batch_count; ++local)
                        input.global_initializers[pointer_slot_bindings[batch_offset + local].initializer_index]
                            .diagnostics.push_back("Pointer slot has more than 256 outgoing references; target is ambiguous");
            }
        }

        const auto pointer_value = [&](const PointerSlotBinding& binding) -> std::optional<std::uint64_t> {
            const auto& snapshot = input.global_initializers[binding.initializer_index];
            const auto offset = static_cast<std::size_t>(binding.address.offset -
                                                         input.globals[binding.initializer_index].address);
            const auto width = static_cast<std::size_t>(binding.storage_width);
            if (width == 0U || width > sizeof(std::uint64_t) || offset > snapshot.bytes.size() ||
                width > snapshot.bytes.size() - offset)
                return std::nullopt;
            std::uint64_t value{};
            for (std::size_t byte{}; byte < width; ++byte) {
                const auto index = snapshot.byte_order == core::SourceMaterializationByteOrder::little
                                       ? width - byte - 1U
                                       : byte;
                value = (value << 8U) | snapshot.bytes[offset + index];
            }
            return value;
        };
        const auto address_key = [](const core::Address& address) {
            return address.space.name() + ":" + std::to_string(address.offset);
        };
        std::vector<std::string> referenced_entity_ids;
        std::vector<core::Address> referenced_addresses;
        std::unordered_map<std::string, std::string> imported_function_ids_by_slot_address;
        std::unordered_set<std::string> ambiguous_import_function_slot_addresses;
        referenced_entity_ids.reserve(selected_pointer_references.size());
        referenced_addresses.reserve(selected_pointer_references.size());
        for (std::size_t index{}; index < pointer_slot_bindings.size(); ++index) {
            const auto& binding = pointer_slot_bindings[index];
            if (conflicted_pointer_references[index]) {
                input.global_initializers[binding.initializer_index].diagnostics.push_back(
                    "Conflicting equally-ranked references identify different pointer targets at " +
                    std::to_string(binding.address.offset));
                continue;
            }
            if (selected_pointer_references[index]) {
                const auto& reference = *selected_pointer_references[index];
                if (reference.target_entity)
                    referenced_entity_ids.push_back(reference.target_entity->value());
                if (reference.target)
                    referenced_addresses.push_back(*reference.target);
            } else if (const auto value = pointer_value(binding); value && *value != 0U) {
                referenced_addresses.emplace_back(binding.address.space, *value);
            }
        }

        // IMPORT FunctionSnapshots are indexed at their IAT entry address, which is also the address of the
        // corresponding pointer global. Resolve these candidates by address, never by parsing a `__imp_*` name.
        std::map<std::string, std::vector<core::Address>, std::less<>> import_slot_addresses_by_space;
        for (const auto& binding : pointer_slot_bindings)
            import_slot_addresses_by_space[binding.address.space.name()].push_back(binding.address);
        constexpr std::size_t import_function_address_batch_size{64U};
        for (auto& [unused_space, addresses] : import_slot_addresses_by_space) {
            static_cast<void>(unused_space);
            std::ranges::sort(addresses);
            addresses.erase(std::unique(addresses.begin(), addresses.end()), addresses.end());
            for (std::size_t offset{}; offset < addresses.size(); offset += import_function_address_batch_size) {
                const auto count = std::min(import_function_address_batch_size, addresses.size() - offset);
                const auto prototypes = project_provider.function_prototypes_at(
                    std::span<const core::Address>{addresses}.subspan(offset, count));
                if (!prototypes)
                    continue;
                for (const auto& prototype : *prototypes) {
                    if (!prototype.external || prototype.namespace_name.empty())
                        continue;
                    const auto key = address_key(prototype.entry);
                    const auto [existing, inserted] = imported_function_ids_by_slot_address.emplace(
                        key, prototype.identity.value());
                    if (!inserted && existing->second != prototype.identity.value()) {
                        imported_function_ids_by_slot_address.erase(existing);
                        ambiguous_import_function_slot_addresses.emplace(key);
                    }
                    if (!ambiguous_import_function_slot_addresses.contains(key))
                        referenced_entity_ids.push_back(prototype.identity.value());
                }
            }
        }
        std::ranges::sort(referenced_entity_ids);
        referenced_entity_ids.erase(std::unique(referenced_entity_ids.begin(), referenced_entity_ids.end()),
                                    referenced_entity_ids.end());
        std::ranges::sort(referenced_addresses);
        referenced_addresses.erase(std::unique(referenced_addresses.begin(), referenced_addresses.end()),
                                   referenced_addresses.end());

        std::unordered_map<std::string, core::FunctionSnapshot> functions_by_id;
        std::unordered_map<std::string, core::Symbol> symbols_by_id;
        constexpr auto function_identity_batch_size =
            core::contracts::maximum_function_snapshot_identity_batch_size;
        for (std::size_t offset{}; offset < referenced_entity_ids.size(); offset += function_identity_batch_size) {
            const auto count = std::min(function_identity_batch_size, referenced_entity_ids.size() - offset);
            const auto functions = project_provider.function_snapshots_by_identity(
                std::span<const std::string>{referenced_entity_ids}.subspan(offset, count));
            if (!functions)
                continue;
            for (const auto& function : *functions)
                functions_by_id.insert_or_assign(function.key.entity.value(), function);
        }
        constexpr auto symbol_identity_batch_size =
            core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
        for (std::size_t offset{}; offset < referenced_entity_ids.size(); offset += symbol_identity_batch_size) {
            const auto count = std::min(symbol_identity_batch_size, referenced_entity_ids.size() - offset);
            const auto symbols_by_identity = project_provider.symbols_by_identity_checked(
                std::span<const std::string>{referenced_entity_ids}.subspan(offset, count));
            if (!symbols_by_identity)
                continue;
            for (const auto& symbol : *symbols_by_identity)
                symbols_by_id.insert_or_assign(symbol.id.value(), symbol);
        }

        // A reference without a stable entity identity may still be resolved by an exact indexed address. Function
        // prototype and data-symbol lookups are set-oriented and chunked; no pointer slot causes its own SQL query.
        std::unordered_map<std::string, core::FunctionSnapshot> functions_by_address;
        std::unordered_map<std::string, std::vector<core::Symbol>> data_symbols_by_address;
        std::map<std::string, std::vector<core::Address>, std::less<>> addresses_by_space;
        for (const auto& address : referenced_addresses)
            addresses_by_space[address.space.name()].push_back(address);
        std::vector<std::string> address_function_ids;
        constexpr auto function_address_batch_size = core::contracts::maximum_function_prototype_lookup_batch_size;
        for (auto& [space, addresses] : addresses_by_space) {
            static_cast<void>(space);
            for (std::size_t offset{}; offset < addresses.size(); offset += function_address_batch_size) {
                const auto count = std::min(function_address_batch_size, addresses.size() - offset);
                const auto prototypes = project_provider.function_prototypes_at(
                    std::span<const core::Address>{addresses}.subspan(offset, count));
                if (!prototypes)
                    continue;
                for (const auto& prototype : *prototypes)
                    address_function_ids.push_back(prototype.identity.value());
            }
            constexpr std::size_t data_address_batch_size{core::contracts::maximum_project_model_symbol_address_ranges};
            for (std::size_t offset{}; offset < addresses.size(); offset += data_address_batch_size) {
                const auto count = std::min(data_address_batch_size, addresses.size() - offset);
                std::vector<core::AddressRange> ranges;
                ranges.reserve(count);
                for (const auto& address : std::span<const core::Address>{addresses}.subspan(offset, count))
                    ranges.push_back({address, address});
                const auto symbols_in_ranges = project_provider.symbols_of_kind_in_address_ranges(
                    core::SymbolKind::data, ranges);
                if (!symbols_in_ranges)
                    continue;
                for (const auto& symbol : *symbols_in_ranges) {
                    if (!symbol.address)
                        continue;
                    auto& candidates = data_symbols_by_address[address_key(*symbol.address)];
                    if (std::ranges::none_of(candidates, [&](const auto& candidate) {
                            return candidate.id == symbol.id;
                        }))
                        candidates.push_back(symbol);
                }
            }
        }
        std::ranges::sort(address_function_ids);
        address_function_ids.erase(std::unique(address_function_ids.begin(), address_function_ids.end()),
                                   address_function_ids.end());
        for (std::size_t offset{}; offset < address_function_ids.size(); offset += function_identity_batch_size) {
            const auto count = std::min(function_identity_batch_size, address_function_ids.size() - offset);
            const auto functions = project_provider.function_snapshots_by_identity(
                std::span<const std::string>{address_function_ids}.subspan(offset, count));
            if (!functions)
                continue;
            for (const auto& function : *functions)
                functions_by_address.insert_or_assign(address_key(function.key.entry), function);
        }
        std::vector<std::string> data_symbol_ids;
        data_symbol_ids.reserve(symbols_by_id.size() + data_symbols_by_address.size());
        for (const auto& [id, symbol] : symbols_by_id)
            if (symbol.kind == core::SymbolKind::data)
                data_symbol_ids.push_back(id);
        for (const auto& [unused, symbols] : data_symbols_by_address) {
            static_cast<void>(unused);
            for (const auto& symbol : symbols)
                data_symbol_ids.push_back(symbol.id.value());
        }
        std::ranges::sort(data_symbol_ids);
        data_symbol_ids.erase(std::unique(data_symbol_ids.begin(), data_symbol_ids.end()), data_symbol_ids.end());
        std::map<std::string, GeneratedGlobalSymbol> target_globals;
        constexpr auto global_identity_batch_size =
            core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
        for (std::size_t offset{}; offset < data_symbol_ids.size(); offset += global_identity_batch_size) {
            const auto count = std::min(global_identity_batch_size, data_symbol_ids.size() - offset);
            const auto resolved = project_global_symbols_by_identity(
                query, std::span<const std::string>{data_symbol_ids}.subspan(offset, count));
            target_globals.insert(resolved.begin(), resolved.end());
        }

        // Pointer targets can be arrays owned by a different global shard than the file being rendered. Load their
        // bounded type closure too, so emission can distinguish an address to the array object from array decay to
        // its first element. This is batched by the distinct targets discovered above.
        std::vector<std::string> pointer_target_type_ids;
        pointer_target_type_ids.reserve(target_globals.size());
        for (const auto& [unused, global] : target_globals) {
            static_cast<void>(unused);
            if (!global.type_id.empty())
                pointer_target_type_ids.push_back(global.type_id);
        }
        std::ranges::sort(pointer_target_type_ids);
        pointer_target_type_ids.erase(std::unique(pointer_target_type_ids.begin(), pointer_target_type_ids.end()),
                                      pointer_target_type_ids.end());
        if (!pointer_target_type_ids.empty()) {
            telemetry::Span target_type_span{"source.header_file.pointer_target_type_prefetch",
                                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                             "source"};
            std::unordered_set<std::string> no_owner_type_ids;
            std::size_t target_type_batch_count{};
            std::size_t target_type_requested_count{};
            std::size_t target_type_result_count{};
            std::size_t target_type_fallback_count{};
            prefetch_type_descriptor_closure(query, no_owner_type_ids, std::move(pointer_target_type_ids),
                                             type_cache, target_type_span, target_type_batch_count,
                                             target_type_requested_count, target_type_result_count,
                                             target_type_fallback_count, metadata);
            target_type_span.attribute("recode.source.pointer_target_type.requested_count",
                                       static_cast<std::int64_t>(target_type_requested_count));
            target_type_span.attribute("recode.source.pointer_target_type.result_count",
                                       static_cast<std::int64_t>(target_type_result_count));
            target_type_span.attribute("recode.source.pointer_target_type.batch_count",
                                       static_cast<std::int64_t>(target_type_batch_count));
            target_type_span.end();
        }

        std::vector<core::FunctionSnapshot> target_functions;
        target_functions.reserve(functions_by_id.size() + functions_by_address.size());
        const auto has_generated_declaration = [](const core::FunctionSnapshot& function) {
            return !function.external ||
                   !source::GeneratedSourceRepository::imported_library_header_relative_path(function).empty();
        };
        for (const auto& [unused, function] : functions_by_id) {
            static_cast<void>(unused);
            if (has_generated_declaration(function))
                target_functions.push_back(function);
        }
        for (const auto& [unused, function] : functions_by_address) {
            static_cast<void>(unused);
            if (has_generated_declaration(function) &&
                std::ranges::none_of(target_functions, [&](const auto& existing) {
                    return existing.key.entity == function.key.entity;
                }))
                target_functions.push_back(function);
        }
        std::ranges::sort(target_functions, {}, [](const auto& function) { return function.key.entity.value(); });
        std::unordered_map<std::string, std::string> function_headers_by_id;
        std::vector<core::GeneratedSourceFileMember> target_function_declarations;
        target_function_declarations.reserve(target_functions.size());
        for (const auto& function : target_functions)
            target_function_declarations.push_back({core::GeneratedSourceEntityKind::function,
                                                    function.key.entity.value(),
                                                    core::GeneratedSourceEntityRole::declaration});
        constexpr auto function_owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
        for (std::size_t offset{}; offset < target_function_declarations.size(); offset += function_owner_batch_size) {
            const auto count = std::min(function_owner_batch_size, target_function_declarations.size() - offset);
            const auto owners = project_provider.generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{target_function_declarations}.subspan(offset,
                                                                                                         count));
            if (!owners)
                throw RpcError{-32001, "Unable to resolve generated function declarations for global initializers: " +
                                           owners.error().message};
            for (const auto& owner : *owners)
                if (!owner.relative_path.empty())
                    function_headers_by_id.emplace(owner.member.entity_id, owner.relative_path);
        }

        std::vector<core::GeneratedSourceFileMember> target_global_members;
        target_global_members.reserve(target_globals.size());
        for (const auto& [id, unused] : target_globals) {
            static_cast<void>(unused);
            target_global_members.push_back({core::GeneratedSourceEntityKind::global, id,
                                             core::GeneratedSourceEntityRole::declaration});
        }
        std::unordered_map<std::string, std::string> global_headers_by_id;
        constexpr auto global_owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
        for (std::size_t offset{}; offset < target_global_members.size(); offset += global_owner_batch_size) {
            const auto count = std::min(global_owner_batch_size, target_global_members.size() - offset);
            const auto owners = project_provider.generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{target_global_members}.subspan(offset, count));
            if (!owners)
                continue;
            for (const auto& owner : *owners)
                if (!owner.relative_path.empty())
                    global_headers_by_id.emplace(owner.member.entity_id, owner.relative_path);
        }

        const auto namespace_mapping_result = namespace_path_mapping_index(query);
        const auto namespace_mapping = namespace_mapping_result ? *namespace_mapping_result : nullptr;
        const auto render_namespace = [namespace_mapping](std::string_view name_space) {
            const auto current = namespace_mapping ? core::current_namespace_path(*namespace_mapping, name_space)
                                                   : std::string{name_space};
            return TypeRendering::source_namespace_name(current);
        };
        const auto find_type = [&](std::string_view id) -> const core::DataTypeDescriptor* {
            const auto type = std::ranges::find(input.types, id, &core::DataTypeDescriptor::id);
            if (type != input.types.end())
                return std::addressof(*type);
            const auto cached = type_cache.find(std::string{id});
            return cached != type_cache.end() && cached->second ? std::addressof(*cached->second) : nullptr;
        };
        const auto canonical_type = [&](std::string_view id) -> const core::DataTypeDescriptor* {
            std::unordered_set<std::string_view> visited;
            auto* descriptor = find_type(id);
            while (descriptor != nullptr && descriptor->kind == core::DataTypeKind::typedef_type &&
                   visited.emplace(descriptor->id).second)
                descriptor = find_type(descriptor->element_type);
            return descriptor;
        };
        const auto compatible_function_pointer = [&](const core::SourceMaterializationPointerSlot& slot,
                                                     const core::FunctionSnapshot& function) {
            const auto* pointer_type = find_type(slot.pointer_type_id);
            const auto* pointee = pointer_type == nullptr ? nullptr : find_type(pointer_type->element_type);
            if (pointee == nullptr)
                return false;
            if (pointee->kind == core::DataTypeKind::void_type)
                return pointer_type->size == 0U || pointer_type->size == input.target_pointer_size;
            if (pointee->kind != core::DataTypeKind::function_definition || !pointee->function_signature ||
                !function.signature)
                return false;
            const auto& expected = *pointee->function_signature;
            const auto& actual = *function.signature;
            if (expected.return_type != actual.return_type.value() || expected.variadic != actual.variadic ||
                expected.this_call != actual.this_call || expected.parameters.size() != actual.parameters.size())
                return false;
            auto expected_parameters = expected.parameters;
            std::ranges::stable_sort(expected_parameters, {}, &core::DataTypeParameter::ordinal);
            auto actual_parameters = actual.parameters;
            std::ranges::stable_sort(actual_parameters, {}, &core::FunctionParameter::ordinal);
            for (std::size_t index{}; index < expected_parameters.size(); ++index)
                if (expected_parameters[index].type_id != actual_parameters[index].type.value())
                    return false;
            if (!expected.calling_convention.empty() && !actual.calling_convention.name.empty()) {
                auto normalize_calling_convention = [](std::string value) {
                    std::ranges::transform(value, value.begin(), [](unsigned char character) {
                        return static_cast<char>(std::tolower(character));
                    });
                    while (value.starts_with('_'))
                        value.erase(value.begin());
                    return value;
                };
                if (normalize_calling_convention(expected.calling_convention) !=
                    normalize_calling_convention(actual.calling_convention.name))
                    return false;
            }
            return true;
        };
        const auto render_function_signature_pointer = [this, query](const core::FunctionSignature& signature) {
            auto parameters = signature.parameters;
            std::ranges::stable_sort(parameters, {}, &core::FunctionParameter::ordinal);
            std::string parameter_list;
            for (std::size_t index{}; index < parameters.size(); ++index) {
                if (index != 0U)
                    parameter_list += ", ";
                parameter_list += source_type_declaration_for_id(
                    parameters[index].type.value(), "recode_parameter_" + std::to_string(index), query);
            }
            if (parameters.empty() && !signature.variadic)
                parameter_list = "void";
            else if (signature.variadic) {
                if (!parameter_list.empty())
                    parameter_list += ", ";
                parameter_list += "...";
            }
            auto convention = signature.calling_convention.name;
            if (convention == "cdecl" || convention == "stdcall" || convention == "fastcall" ||
                convention == "thiscall" || convention == "vectorcall")
                convention = "__" + convention;
            if (convention != "__cdecl" && convention != "__stdcall" && convention != "__fastcall" &&
                convention != "__thiscall" && convention != "__vectorcall")
                convention.clear();
            if (convention.empty() && signature.this_call)
                convention = "__thiscall";
            const auto declarator = "(" + (convention.empty() ? std::string{} : convention + " ") + "*) (" +
                                    parameter_list + ")";
            return source_type_declaration_for_id(signature.return_type.value(), declarator, query);
        };
        const auto add_unresolved_pointer_comment = [&](const PointerSlotBinding& binding, std::string target_kind,
                                                        std::string target_name, std::uint64_t target_address,
                                                        std::string reason) {
            const auto slot_offset = static_cast<std::uint32_t>(
                binding.address.offset - input.globals[binding.initializer_index].address);
            std::string comment{"Pointer at byte offset " + std::to_string(slot_offset) + " references " +
                                std::move(target_kind)};
            if (!target_name.empty())
                comment += " " + std::move(target_name);
            comment += " at " + core::format_address(core::Address{binding.address.space, target_address}) +
                       ", but " + std::move(reason) + "; the original address is retained.";
            input.global_initializers[binding.initializer_index].unresolved_pointer_targets.push_back(
                {.slot_offset = slot_offset, .comment = std::move(comment)});
            ++unresolved_pointer_target_count;
        };
        for (std::size_t index{}; index < pointer_slot_bindings.size(); ++index) {
            const auto& binding = pointer_slot_bindings[index];
            if (conflicted_pointer_references[index] || !input.global_initializers[binding.initializer_index].bytes_complete)
                continue;
            const auto& reference = selected_pointer_references[index];
            const auto raw_pointer_value = pointer_value(binding);
            if ((!reference || !reference->target) && raw_pointer_value && *raw_pointer_value == 0U)
                continue;
            std::optional<core::FunctionSnapshot> function;
            std::optional<GeneratedGlobalSymbol> global_target;
            if (reference && reference->target_entity) {
                const auto id = reference->target_entity->value();
                if (const auto found = functions_by_id.find(id); found != functions_by_id.end())
                    function = found->second;
                if (const auto found = target_globals.find(id); found != target_globals.end())
                    global_target = found->second;
            }
            std::optional<core::Address> target_address;
            if (reference && reference->target)
                target_address = reference->target;
            else if (raw_pointer_value && *raw_pointer_value != 0U)
                target_address = core::Address{binding.address.space, *raw_pointer_value};
            if (target_address) {
                if (!function) {
                    const auto found = functions_by_address.find(address_key(*target_address));
                    if (found != functions_by_address.end())
                        function = found->second;
                }
                const auto found = data_symbols_by_address.find(address_key(*target_address));
                if (found != data_symbols_by_address.end()) {
                    const bool current_target_is_emitted =
                        global_target && global_headers_by_id.contains(global_target->id);
                    if (!current_target_is_emitted) {
                        const core::Symbol* selected_symbol{};
                        std::optional<GeneratedGlobalSymbol> selected_global;
                        for (const auto& candidate : found->second) {
                            const auto global = target_globals.find(candidate.id.value());
                            if (global == target_globals.end() || !global_headers_by_id.contains(global->first))
                                continue;
                            const auto better = [&] {
                                if (selected_symbol == nullptr)
                                    return true;
                                const auto candidate_rank = std::tuple{candidate.data_type.has_value(),
                                                                      candidate.primary,
                                                                      candidate.source_priority};
                                const auto selected_rank = std::tuple{selected_symbol->data_type.has_value(),
                                                                     selected_symbol->primary,
                                                                     selected_symbol->source_priority};
                                return candidate_rank > selected_rank ||
                                       (candidate_rank == selected_rank &&
                                        candidate.id.value() < selected_symbol->id.value());
                            }();
                            if (better) {
                                selected_symbol = std::addressof(candidate);
                                selected_global = global->second;
                            }
                        }
                        if (selected_global)
                            global_target = std::move(selected_global);
                    }
                }
            }
            if (!function && !global_target) {
                const auto slot_key = address_key(binding.address);
                if (ambiguous_import_function_slot_addresses.contains(slot_key)) {
                    input.global_initializers[binding.initializer_index].diagnostics.push_back(
                        "Multiple IMPORT functions occupy pointer-slot address " +
                        std::to_string(binding.address.offset));
                    continue;
                }
                if (const auto imported = imported_function_ids_by_slot_address.find(slot_key);
                    imported != imported_function_ids_by_slot_address.end()) {
                    if (const auto found = functions_by_id.find(imported->second); found != functions_by_id.end())
                        function = found->second;
                }
            }
            const auto* pointer_type = find_type(binding.pointer_type_id);
            const auto* pointee = pointer_type == nullptr ? nullptr : find_type(pointer_type->element_type);
            const bool expects_function = pointee != nullptr &&
                                          pointee->kind == core::DataTypeKind::function_definition;
            const bool expects_data = pointee != nullptr && pointee->kind != core::DataTypeKind::void_type &&
                                      pointee->kind != core::DataTypeKind::function_definition;
            if ((expects_function && !function) || (expects_data && !global_target) ||
                (!expects_function && !expects_data && function.has_value() == global_target.has_value())) {
                input.global_initializers[binding.initializer_index].diagnostics.push_back(
                    "Pointer destination could not be resolved unambiguously at " + std::to_string(binding.address.offset));
                if (target_address && expects_function) {
                    std::string target_name;
                    if (reference && reference->target_entity) {
                        const auto symbol = symbols_by_id.find(reference->target_entity->value());
                        if (symbol != symbols_by_id.end())
                            target_name = symbol->second.name;
                    }
                    add_unresolved_pointer_comment(binding, "function", std::move(target_name),
                                                   target_address->offset,
                                                   "no materialized function declaration is available");
                }
                continue;
            }
            if (function) {
                auto expression = TypeRendering::source_qualified_function_name(function->name,
                                                                                 function->namespace_name,
                                                                                 render_namespace);
                const auto header = function_headers_by_id.find(function->key.entity.value());
                if (header == function_headers_by_id.end()) {
                    input.global_initializers[binding.initializer_index].diagnostics.push_back(
                        "Function pointer target is not materialized with a generated declaration: " +
                        function->key.entity.value());
                    add_unresolved_pointer_comment(binding, "function", function->name,
                                                   function->key.entry.offset,
                                                   "no generated declaration is available");
                    continue;
                }
                const auto compatible = compatible_function_pointer(
                    {static_cast<std::uint32_t>(binding.address.offset -
                                                input.globals[binding.initializer_index].address),
                     binding.pointer_type_id},
                    *function);
                std::optional<std::uint64_t> image_relative_base;
                if (!function->external) {
                    const auto preferred_image_base = context_.query_state.preferred_image_base;
                    if (raw_pointer_value && target_address &&
                        target_address->space.name() == function->key.entry.space.name() &&
                        preferred_image_base != 0U && target_address->offset >= preferred_image_base &&
                        *raw_pointer_value == target_address->offset - preferred_image_base)
                        image_relative_base = preferred_image_base;
                }
                input.global_initializers[binding.initializer_index].pointer_targets.push_back(
                    {.slot_offset = static_cast<std::uint32_t>(binding.address.offset -
                                                               input.globals[binding.initializer_index].address),
                     .target_id = function->key.entity.value(),
                     .target_function_signature_type =
                         !function->external && !compatible && function->signature
                             ? render_function_signature_pointer(*function->signature)
                             : std::string{},
                     .target_kind = core::GeneratedSourceEntityKind::function,
                     .target_expression = std::move(expression),
                     .declaration_header_path = header->second,
                     .target_space = function->key.entry.space.name(),
                     .target_address = function->key.entry.offset,
                     .image_relative_base = image_relative_base,
                     .target_is_imported_function = function->external,
                     .type_compatible = compatible});
                ++resolved_pointer_target_count;
                continue;
            }
            if (global_target) {
                const auto target_id = global_target->id;
                std::map<std::string, GeneratedGlobalSymbol> overlay{{target_id, *global_target}};
                apply_global_symbol_overlays(overlay);
                const auto& emitted_global = overlay.begin()->second;
                const auto expression = TypeRendering::source_global_qualified_name(
                    emitted_global.name, emitted_global.namespace_name, emitted_global.id, render_namespace);
                auto header = global_headers_by_id.find(target_id);
                std::string header_path;
                if (header != global_headers_by_id.end())
                    header_path = header->second;
                if (header_path.empty()) {
                    input.global_initializers[binding.initializer_index].diagnostics.push_back(
                        "Data pointer target is not materialized with a generated declaration: " + target_id);
                    add_unresolved_pointer_comment(binding, "global", emitted_global.name, emitted_global.address,
                                                   "no generated declaration is available");
                    continue;
                }
                const auto target_address_value = target_address ? target_address->offset : emitted_global.address;
                std::optional<std::uint64_t> image_relative_base;
                const auto preferred_image_base = context_.query_state.preferred_image_base;
                if (raw_pointer_value && target_address && target_address->space.name() == emitted_global.space &&
                    preferred_image_base != 0U && target_address_value >= preferred_image_base &&
                    *raw_pointer_value == target_address_value - preferred_image_base)
                    image_relative_base = preferred_image_base;
                const auto interior_offset = target_address && target_address->space.name() == emitted_global.space &&
                                                     target_address_value >= emitted_global.address
                                                 ? static_cast<std::int64_t>(target_address_value - emitted_global.address)
                                                 : 0;
                const auto* canonical_pointee = pointee == nullptr ? nullptr : canonical_type(pointee->id);
                const auto* canonical_global_type = canonical_type(emitted_global.type_id);
                const bool global_type_overridden =
                    context_.source_state.global_type_overrides.contains(target_id);
                const bool target_is_string_storage =
                    (!global_type_overridden && metadata != nullptr &&
                     metadata->string_global_addresses.contains(
                         std::pair{emitted_global.space, emitted_global.address})) ||
                    (canonical_global_type != nullptr &&
                     TypeRendering::is_string_type_name(canonical_global_type->name));
                bool compatible = canonical_pointee != nullptr &&
                                  (canonical_pointee->kind == core::DataTypeKind::void_type ||
                                   (canonical_global_type != nullptr &&
                                    canonical_pointee->id == canonical_global_type->id));
                if (!compatible && canonical_global_type != nullptr &&
                    canonical_global_type->kind == core::DataTypeKind::array) {
                    const auto* canonical_element = canonical_type(canonical_global_type->element_type);
                    compatible = canonical_element != nullptr && canonical_pointee != nullptr &&
                                 (canonical_pointee->id == canonical_element->id ||
                                  (canonical_pointee->kind == core::DataTypeKind::array &&
                                   canonical_pointee->id == canonical_global_type->id));
                }
                input.global_initializers[binding.initializer_index].pointer_targets.push_back(
                    {.slot_offset = static_cast<std::uint32_t>(binding.address.offset -
                                                               input.globals[binding.initializer_index].address),
                     .target_id = target_id,
                     .target_kind = core::GeneratedSourceEntityKind::global,
                     .target_expression = expression,
                     .declaration_header_path = std::move(header_path),
                     .target_space = emitted_global.space,
                     .target_address = emitted_global.address,
                     .image_relative_base = image_relative_base,
                     .interior_offset = interior_offset,
                     .target_is_array = target_is_string_storage ||
                                        (canonical_global_type != nullptr &&
                                         canonical_global_type->kind == core::DataTypeKind::array),
                     .target_pointer_to_array = canonical_global_type != nullptr &&
                                                canonical_global_type->kind == core::DataTypeKind::array &&
                                                canonical_pointee != nullptr &&
                                                canonical_pointee->kind == core::DataTypeKind::array,
                     .target_is_string_storage = target_is_string_storage,
                     .type_compatible = compatible});
                ++resolved_pointer_target_count;
            }
        }

        std::set<std::string, std::less<>> pointer_declaration_paths;
        for (const auto& initializer : input.global_initializers)
            for (const auto& target : initializer.pointer_targets)
                if (!target.declaration_header_path.empty())
                    pointer_declaration_paths.emplace(target.declaration_header_path);
        std::vector<std::string> pointer_declaration_path_batch(pointer_declaration_paths.begin(),
                                                                 pointer_declaration_paths.end());
        constexpr auto declaration_path_batch_size = core::contracts::maximum_generated_source_file_path_lookup_count;
        for (std::size_t offset{}; offset < pointer_declaration_path_batch.size();
             offset += declaration_path_batch_size) {
            const auto count = std::min(declaration_path_batch_size, pointer_declaration_path_batch.size() - offset);
            const auto summaries = project_provider.generated_source_file_summaries_by_path(
                std::span<const std::string>{pointer_declaration_path_batch}.subspan(offset, count));
            if (!summaries) {
                for (auto& initializer : input.global_initializers)
                    initializer.diagnostics.push_back("Unable to resolve generated pointer declarations: " +
                                                      summaries.error().message);
                continue;
            }
            std::vector<std::string> file_ids;
            file_ids.reserve(summaries->size());
            for (const auto& summary : *summaries)
                file_ids.push_back(summary.id);
            const auto files = generated_source_files_by_identity(query, file_ids);
            if (!files) {
                for (auto& initializer : input.global_initializers)
                    initializer.diagnostics.push_back("Unable to load generated pointer declaration owners: " +
                                                      files.error().message);
                continue;
            }
            for (const auto& dependency : *files)
                if (std::ranges::none_of(input.dependency_files, [&](const auto& existing) {
                        return existing.id == dependency.id;
                    }))
                    input.dependency_files.push_back(dependency);
        }

        initializer_resolution_span.attribute("recode.source.global_initializer.global_count",
                                               static_cast<std::int64_t>(input.global_initializers.size()));
        initializer_resolution_span.attribute("recode.source.global_initializer.inferred_extent_count",
                                               static_cast<std::int64_t>(inferred_initializer_extent_count));
        initializer_resolution_span.attribute("recode.source.global_initializer.bytes_read",
                                               static_cast<std::int64_t>(initializer_bytes_read));
        initializer_resolution_span.attribute("recode.source.global_initializer.pointer_slot_count",
                                               static_cast<std::int64_t>(pointer_slot_bindings.size()));
        initializer_resolution_span.attribute("recode.source.global_initializer.reference_count",
                                               static_cast<std::int64_t>(std::ranges::count_if(
                                                   selected_reference_scores,
                                                   [](const auto score) { return score >= 0; })));
        initializer_resolution_span.attribute("recode.source.global_initializer.resolved_target_count",
                                               static_cast<std::int64_t>(resolved_pointer_target_count));
        initializer_resolution_span.attribute("recode.source.global_initializer.unresolved_target_count",
                                               static_cast<std::int64_t>(unresolved_pointer_target_count));
        initializer_resolution_span.attribute("recode.source.global_initializer.declaration_header_count",
                                               static_cast<std::int64_t>(pointer_declaration_paths.size()));
        initializer_resolution_span.end();

        const auto cached_metadata = metadata != nullptr ? nullptr : cached_source_project_metadata(query);
        const auto* string_metadata = metadata != nullptr ? metadata : cached_metadata.get();
        if (string_metadata != nullptr) {
            for (const auto& [id, symbol] : globals) {
                static_cast<void>(id);
                if (string_metadata->string_global_addresses.contains(std::pair{symbol.space, symbol.address}))
                    input.string_data_addresses.push_back({symbol.space, symbol.address});
            }
        }

        apply_current_namespace_paths(input, query);
        prepare_span.attribute("recode.source.file.dependency_file_count",
                               static_cast<std::int64_t>(input.dependency_files.size()));
        prepare_span.attribute("recode.source.file.type_descriptor_count",
                               static_cast<std::int64_t>(input.types.size()));
        prepare_span.result("inputs_ready");
        prepare_span.end();
        const auto& materializer = *context_.materialization_service;
        telemetry::Span materialize_span{"source.header_file.materialize", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "source"};
        const auto output = materializer.materialize(input, {});
        materialize_span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(file.members.size()));
        materialize_span.attribute("recode.source.file.type_descriptor_count",
                                   static_cast<std::int64_t>(input.types.size()));
        materialize_span.attribute("recode.source.map.generation_enabled", input.include_source_map);
        if (output) {
            const auto mapped_file = std::ranges::find(output->files, file.relative_path,
                                                       &core::SourceMaterializedFile::relative_path);
            if (mapped_file != output->files.end())
                materialize_span.attribute("recode.source.map.generated_entry_count",
                                           static_cast<std::int64_t>(mapped_file->source_map.size()));
        }
        materialize_span.result(output ? "materialized" : "failed");
        materialize_span.end();
        if (!output)
            throw RpcError{-32001, "Unable to materialize the generated source header: " + output.error().message};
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
        const auto materialized_file = std::ranges::find(output->files, file.relative_path,
                                                          &core::SourceMaterializedFile::relative_path);
        if (materialized_file == output->files.end() || output->files.size() > 2U)
            throw RpcError{-32001, "Source materialization did not return its header and at most one definition file."};
        const auto& materialized = *materialized_file;
        if (companion_outputs != nullptr) {
            companion_outputs->clear();
            for (const auto& candidate : output->files)
                if (std::addressof(candidate) != std::addressof(materialized))
                    companion_outputs->push_back(candidate);
        }
        if (materialized_output != nullptr)
            *materialized_output = materialized;
        if (!write_file)
            return {};
        publish_materialized_source_file(materialized);
        ArtifactChangeSet changes;
        changes.changed_files.push_back(materialized.relative_path);
        changes.invalidated_files.push_back(materialized.relative_path);
        for (const auto& candidate : output->files)
            if (std::addressof(candidate) != std::addressof(materialized)) {
                publish_materialized_source_file(candidate);
                changes.changed_files.push_back(candidate.relative_path);
                changes.invalidated_files.push_back(candidate.relative_path);
            }
        changes.source_version = source_version();
        changes.revision = changes.source_version;
        return changes;
    }

void BackendSourceRpcService::append_generated_file_namespace_source_map_entries(JsonValue::Array& entries, std::string_view source, const std::map<std::string, GeneratedGlobalSymbol>& symbols, const std::shared_ptr<const core::contracts::IProjectQuery>& query, const core::GeneratedSourceFile* file_layout) const {
    if (!query || !file_layout || symbols.empty())
        return;
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};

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

    const auto namespace_mappings = project_provider.namespace_ids_by_current_paths_checked(namespace_paths);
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

[[nodiscard]] std::map<std::string, std::string>
BackendSourceRpcService::merge_project_global_symbols(std::map<std::string, GeneratedGlobalSymbol>& symbols, const SourceProjectMetadata& metadata) const {
    // Older imported global-header artifacts can contain a code label at a function entry. Resolve those selected
    // artifact identities by address and remove code aliases before merging them with true data symbols; otherwise
    // a label such as `guard::check_icall` can be materialized beside a function with the same C++ name.
    if (!symbols.empty() && context_.project_state.facade) {
        const auto live_query = context_.project_state.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!query)
            throw RpcError{-32001, "Unable to pin the project query while filtering generated code labels."};
        const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{
            query, context_.project_state.facade};
        std::vector<std::string> identities;
        identities.reserve(symbols.size());
        for (const auto& [id, symbol] : symbols) {
            static_cast<void>(symbol);
            identities.push_back(id);
        }
        std::map<std::string, core::Address, std::less<>> selected_label_addresses;
        constexpr auto identity_batch_size =
            core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
        for (std::size_t offset{}; offset < identities.size(); offset += identity_batch_size) {
            const auto count = std::min(identity_batch_size, identities.size() - offset);
            const auto selected = project_provider.symbols_by_identity_checked(
                std::span<const std::string>{identities}.subspan(offset, count));
            if (!selected)
                throw RpcError{-32001, "Unable to resolve cached generated-global identities: " +
                                            selected.error().message};
            for (const auto& symbol : *selected)
                if (symbol.kind == core::SymbolKind::label && symbol.address)
                    selected_label_addresses.insert_or_assign(symbol.id.value(), *symbol.address);
        }
        std::vector<core::Address> addresses;
        addresses.reserve(selected_label_addresses.size());
        std::set<std::pair<std::string, std::uint64_t>> unique_addresses;
        for (const auto& [id, address] : selected_label_addresses) {
            static_cast<void>(id);
            if (unique_addresses.emplace(address.space.name(), address.offset).second)
                addresses.push_back(address);
        }
        std::set<std::pair<std::string, std::uint64_t>> function_entries;
        constexpr std::size_t function_entry_batch_size{64U};
        for (std::size_t offset{}; offset < addresses.size(); offset += function_entry_batch_size) {
            const auto count = std::min(function_entry_batch_size, addresses.size() - offset);
            const auto functions = project_provider.function_prototypes_at(
                std::span<const core::Address>{addresses}.subspan(offset, count));
            if (!functions)
                throw RpcError{-32001, "Unable to resolve generated-global code labels: " +
                                            functions.error().message};
            for (const auto& function : *functions)
                function_entries.emplace(function.entry.space.name(), function.entry.offset);
        }
        std::erase_if(symbols, [&](const auto& entry) {
            const auto address = selected_label_addresses.find(entry.first);
            return address != selected_label_addresses.end() &&
                   function_entries.contains({address->second.space.name(), address->second.offset});
        });
    }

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
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
    const auto symbol = project_provider.symbol_by_identity(symbol_id);
    if (!symbol || (symbol->kind != core::SymbolKind::data && symbol->kind != core::SymbolKind::label) ||
        !symbol->address || symbol->name.empty())
        return std::nullopt;
    std::uint32_t size{};
    std::string type_id;
    if (symbol->data_type) {
        type_id = symbol->data_type->value();
        if (const auto type = project_provider.data_type(type_id); type)
            size = type->size;
    }
    return GeneratedGlobalSymbol{
        symbol->id.value(),      symbol->name, std::move(type_id),    symbol->address->space.name(),
        symbol->address->offset, size,         symbol->namespace_name, symbol->namespace_id};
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
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
    const auto artifact_symbol = known_generated_global_symbol(query, symbol_id);
    telemetry::Span span{"source.global.identity.resolve", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.source.global.requested_id_bytes", static_cast<std::int64_t>(symbol_id.size()));
    span.attribute("recode.source.global.known_alias", known_alias != symbol_id);
    const auto resolved = context_.materialization_service->resolve_global_symbol_identity(
        core::SourceMaterializationGlobalCanonicalIdentityRequest{
            .requested_id = symbol_id,
            .known_canonical_id = known_alias,
            .artifact_symbol = artifact_symbol,
            .lookup_by_identity = [project_provider](std::string_view identity)
                -> core::Result<std::optional<core::Symbol>> {
                return project_provider.symbol_by_identity(identity);
            },
            .lookup_at_address = [project_provider](core::SymbolKind kind, const core::AddressRange& range) {
                return project_provider.symbols_of_kind_in_address_ranges(
                    kind, std::span<const core::AddressRange>{std::addressof(range), 1U});
            },
            .has_declaration_owner = [project_provider](std::string_view identity) -> core::Result<bool> {
                const auto owner = project_provider.generated_source_file_for_member(
                    core::GeneratedSourceEntityKind::global, identity,
                    core::GeneratedSourceEntityRole::declaration);
                if (!owner)
                    return std::unexpected(owner.error());
                return owner->has_value();
            },
        });
    if (!resolved) {
        span.fail(resolved.error(), "canonical_identity_resolution_failed");
        throw RpcError{-32001, "Unable to resolve address-backed global identity: " + resolved.error().message};
    }
    const auto& canonical = *resolved;
    span.attribute("recode.source.global.canonical_id_bytes", static_cast<std::int64_t>(canonical.size()));
    span.result(canonical == symbol_id ? "identity_unchanged" : "canonical_owner_selected");
    if (canonical == symbol_id || canonical == known_alias)
        return canonical;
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
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
    const auto selection = project_provider.generated_global_file_owner(requested_id, canonical_id);
    if (!selection)
        throw RpcError{-32001, "Unable to resolve global file assignment: " + selection.error().message};
    owner_member_id = selection->owner_member_id;
    return selection->owner;
}

[[nodiscard]] std::optional<std::string>
BackendSourceRpcService::generated_global_file_path(const std::shared_ptr<const core::contracts::IProjectQuery>& query, const GeneratedGlobalSymbol& global) const {
    if (!query)
        return std::nullopt;
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
    const auto lookup_owner = [&](std::string_view identity) -> std::optional<std::string> {
        const auto owner = project_provider.generated_global_file_owner(identity, identity);
        if (!owner)
            throw RpcError{-32001, "Unable to resolve generated global file assignment: " + owner.error().message};
        return owner->owner ? std::optional<std::string>{owner->owner->relative_path} : std::nullopt;
    };
    if (const auto requested_owner = lookup_owner(global.id); requested_owner)
        return requested_owner;

    const auto known_alias = canonical_global_symbol_id(global.id);
    if (known_alias != global.id) {
        const auto canonical_symbol = project_provider.symbol_by_identity(known_alias);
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
        const auto related = project_provider.symbols_of_kind_in_address_ranges(kind, range);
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
    if (!query || !context_.project_state.facade || symbol_ids.empty())
        return {};
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{
        query, context_.project_state.facade};
    const auto recovered = project_provider.recover_global_symbols_from_durable_artifacts(symbol_ids);
    if (!recovered)
        throw RpcError{-32001, "Unable to recover evicted generated globals: " + recovered.error().message};
    return std::move(*recovered);
}

[[nodiscard]] std::map<std::string, GeneratedGlobalSymbol>
BackendSourceRpcService::project_global_symbols_by_identity(const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::span<const std::string> symbol_ids) const {
    if (!query)
        throw RpcError{-32001, "Unable to resolve generated globals without a pinned project query."};
    if (symbol_ids.size() > core::contracts::maximum_project_model_symbol_descriptor_lookup_count)
        throw RpcError{-32602, "Generated-global identity recovery exceeds its bounded lookup size."};
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
    auto resolved = context_.materialization_service->resolve_global_symbol_identities(
        core::SourceMaterializationGlobalSymbolIdentityResolutionRequest{
            .requested_ids = symbol_ids,
            .lookup_by_identity = [project_provider](std::span<const std::string> identities) {
                return project_provider.symbols_by_identity_checked(identities);
            },
            .lookup_by_address = [project_provider](core::SymbolKind kind, std::span<const core::AddressRange> ranges) {
                return project_provider.symbols_of_kind_in_address_ranges(kind, ranges);
            },
            .lookup_type_sizes = [project_provider](std::span<const std::string> type_ids)
                -> core::Result<std::vector<std::pair<std::string, std::uint64_t>>> {
                const auto sizes = project_provider.data_type_sizes_checked(type_ids);
                if (!sizes)
                    return std::unexpected(sizes.error());
                std::vector<std::pair<std::string, std::uint64_t>> result;
                result.reserve(sizes->size());
                for (const auto& size : *sizes)
                    result.emplace_back(size.type_id, size.size);
                return result;
            },
            .lookup_function_entries = [project_provider](std::span<const core::Address> addresses) {
                const auto functions = project_provider.function_prototypes_at(addresses);
                if (!functions)
                    return core::Result<std::vector<core::Address>>{std::unexpected(functions.error())};
                std::vector<core::Address> entries;
                entries.reserve(functions->size());
                for (const auto& function : *functions)
                    entries.push_back(function.entry);
                return core::Result<std::vector<core::Address>>{std::move(entries)};
            },
        });
    if (!resolved)
        throw RpcError{-32001, "Unable to resolve generated globals: " + resolved.error().message};
    auto result = std::move(resolved->symbols);
    std::vector<std::string> unresolved_synthetic_ids;
    unresolved_synthetic_ids.reserve(symbol_ids.size());
    for (const auto& symbol_id : symbol_ids) {
        const auto current = result.find(symbol_id);
        // An address lookup can find a project symbol whose identity and presentation are current while its type is
        // absent. Keep that row, but also consult bounded durable artifacts for type evidence used by decompilation.
        if (current == result.end() ? symbol_id.starts_with("global.")
                                    : current->second.type_id.empty() || current->second.size == 0U)
            unresolved_synthetic_ids.push_back(symbol_id);
    }

    // A generated declaration can be fully published while the process-local generated-global snapshot is cold.
    // In that case its current source-file linker row is a bounded durable identity record: use it before opening
    // related function artifacts, and only accept an identity that still owns a generated declaration header.
    if (context_.project_state.facade && !unresolved_synthetic_ids.empty()) {
        telemetry::Span linkage_span{"source.global.linkage_identity_fallback", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
        std::vector<std::string> address_global_ids;
        address_global_ids.reserve(unresolved_synthetic_ids.size());
        for (const auto& id : unresolved_synthetic_ids)
            if (id.starts_with("global.") && id.find(".0x") != std::string::npos)
                address_global_ids.push_back(id);
        std::ranges::sort(address_global_ids);
        address_global_ids.erase(std::unique(address_global_ids.begin(), address_global_ids.end()),
                                 address_global_ids.end());
        std::size_t linkage_row_count{};
        std::size_t recovered_count{};
        constexpr std::size_t linkage_batch_size{500U};
        for (std::size_t offset{}; offset < address_global_ids.size(); offset += linkage_batch_size) {
            const auto count = std::min(linkage_batch_size, address_global_ids.size() - offset);
            const auto batch = std::span<const std::string>{address_global_ids}.subspan(offset, count);
            const auto linkages = context_.project_state.facade->source_global_linkages(batch);
            if (!linkages)
                throw RpcError{-32001, "Unable to resolve generated global linker identities: " +
                                           linkages.error().message};
            linkage_row_count += linkages->size();
            for (const auto& linkage : *linkages) {
                if (linkage.diagnostic.size() != 0U || linkage.link_name.empty() || result.contains(linkage.global_id))
                    continue;
                constexpr std::string_view global_prefix{"global."};
                const auto address_separator = linkage.global_id.find(".0x", global_prefix.size());
                if (address_separator == std::string::npos || address_separator == global_prefix.size())
                    continue;
                const auto space = std::string_view{linkage.global_id}.substr(
                    global_prefix.size(), address_separator - global_prefix.size());
                const auto address_text = std::string_view{linkage.global_id}.substr(address_separator + 3U);
                if (space.empty() || address_text.empty() || address_text.size() > 16U)
                    continue;
                std::uint64_t address{};
                const auto parsed = std::from_chars(address_text.data(), address_text.data() + address_text.size(),
                                                    address, 16);
                if (parsed.ec != std::errc{} || parsed.ptr != address_text.data() + address_text.size())
                    continue;
                const auto declaration_owner = query->generated_source_file_for_member(
                    core::GeneratedSourceEntityKind::global, linkage.global_id,
                    core::GeneratedSourceEntityRole::declaration);
                if (!declaration_owner)
                    throw RpcError{-32001, "Unable to resolve generated global declaration ownership: " +
                                               declaration_owner.error().message};
                if (!declaration_owner->has_value())
                    continue;
                result.try_emplace(linkage.global_id,
                                   GeneratedGlobalSymbol{linkage.global_id, linkage.qualified_name, {},
                                                         std::string{space}, address, 0U, {}, {}});
                if (result.contains(linkage.global_id))
                    ++recovered_count;
            }
        }
        linkage_span.attribute("recode.source.global.linkage_requested_count",
                               static_cast<std::int64_t>(address_global_ids.size()));
        linkage_span.attribute("recode.source.global.linkage_row_count",
                               static_cast<std::int64_t>(linkage_row_count));
        linkage_span.attribute("recode.source.global.linkage_recovered_count",
                               static_cast<std::int64_t>(recovered_count));
        linkage_span.result(recovered_count != 0U ? "current_linkage_recovered" : "no_current_linkage");
    }

    // Generated linker identities preserve the exact address/name of prior declarations, while the indexed
    // project DataObject owns the current type and storage width. Consult those bounded exact roots before opening
    // function artifacts; ordinary symbol rows do not carry DataObject type facts.
    using GlobalAddressKey = std::pair<std::string, std::uint64_t>;
    std::map<GlobalAddressKey, std::vector<std::string>> unresolved_ids_by_address;
    // Named project/PDB globals can have exactly the same missing-type problem as synthesized DAT labels.
    // The selected object lookup is by exact address, independent of the spelling of the symbol identity.
    for (const auto& id : symbol_ids) {
        const auto current = result.find(id);
        if (current == result.end() || !current->second.type_id.empty() || current->second.space.empty())
            continue;
        unresolved_ids_by_address[{current->second.space, current->second.address}].push_back(id);
    }
    if (!unresolved_ids_by_address.empty()) {
        telemetry::Span data_object_span{"source.global.data_object_type_fallback", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "source"};
        std::vector<core::Address> addresses;
        addresses.reserve(unresolved_ids_by_address.size());
        for (const auto& [key, ids] : unresolved_ids_by_address) {
            static_cast<void>(ids);
            addresses.emplace_back(core::AddressSpaceId{key.first}, key.second);
        }
        data_object_span.attribute("recode.source.global.data_object.requested_symbol_count",
                                   static_cast<std::int64_t>(symbol_ids.size()));
        data_object_span.attribute("recode.source.global.data_object.address_count",
                                   static_cast<std::int64_t>(addresses.size()));
        recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
        std::vector<core::DataObject> selected_roots;
        selected_roots.reserve(addresses.size());
        constexpr std::size_t address_batch_size{128U};
        for (std::size_t offset{}; offset < addresses.size(); offset += address_batch_size) {
            const auto count = std::min(address_batch_size, addresses.size() - offset);
            const auto roots = project_provider.data_objects_starting_at(
                std::span<const core::Address>{addresses}.subspan(offset, count), true);
            if (!roots)
                throw RpcError{-32001, "Unable to resolve generated global data-object types: " +
                                           roots.error().message};
            for (const auto& object : *roots) {
                if (object.selection != core::CandidateSelectionState::selected ||
                    object.type_state != core::FactState::present || !object.type ||
                    !unresolved_ids_by_address.contains(
                        {std::string{object.range.start.space.name()}, object.range.start.offset}))
                    continue;
                selected_roots.push_back(object);
            }
        }
        std::vector<std::string> data_type_ids;
        data_type_ids.reserve(selected_roots.size());
        for (const auto& object : selected_roots)
            if (std::ranges::find(data_type_ids, object.type.value()) == data_type_ids.end())
                data_type_ids.push_back(object.type.value());
        std::unordered_map<std::string, std::uint32_t> data_type_sizes;
        if (!data_type_ids.empty()) {
            const auto sizes = project_provider.data_type_sizes_checked(data_type_ids);
            if (!sizes)
                throw RpcError{-32001, "Unable to resolve generated global data-object type sizes: " +
                                           sizes.error().message};
            data_type_sizes.reserve(sizes->size());
            for (const auto& size : *sizes)
                data_type_sizes.insert_or_assign(
                    size.type_id,
                    static_cast<std::uint32_t>(std::min<std::uint64_t>(
                        size.size, std::numeric_limits<std::uint32_t>::max())));
        }
        std::size_t recovered_data_object_types{};
        for (const auto& object : selected_roots) {
            const GlobalAddressKey key{std::string{object.range.start.space.name()}, object.range.start.offset};
            const auto ids = unresolved_ids_by_address.find(key);
            if (ids == unresolved_ids_by_address.end())
                continue;
            const auto size = data_type_sizes.find(object.type.value());
            const auto declared_size = size == data_type_sizes.end() ? 0U : size->second;
            for (const auto& id : ids->second) {
                const auto current = result.find(id);
                if (current != result.end() &&
                    recode::services::source_materialization::GlobalSymbolResolver::merge_data_object_type_evidence(
                        current->second, object, declared_size))
                    ++recovered_data_object_types;
            }
        }
        data_object_span.attribute("recode.source.global.data_object.selected_root_count",
                                   static_cast<std::int64_t>(selected_roots.size()));
        data_object_span.attribute("recode.source.global.data_object.type_id_count",
                                   static_cast<std::int64_t>(data_type_ids.size()));
        data_object_span.attribute("recode.source.global.data_object.recovered_type_count",
                                   static_cast<std::int64_t>(recovered_data_object_types));
        data_object_span.result(recovered_data_object_types != 0U ? "types_recovered"
                                                                  : selected_roots.empty() ? "no_typed_roots"
                                                                                           : "no_type_merge");
    }

    std::size_t cache_type_recovered_count{};
    std::size_t cache_identity_recovered_count{};
    if (!unresolved_synthetic_ids.empty()) {
        telemetry::Span cache_span{"source.global.artifact_type_cache_fallback", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "source"};
        cache_span.attribute("recode.source.global.type_cache.requested_count",
                             static_cast<std::int64_t>(unresolved_synthetic_ids.size()));
        const auto merge_cached_symbol = [&](const std::string& id,
                                             const GeneratedGlobalSymbol& cached_symbol) {
            if (cached_symbol.id != id)
                return;
            const auto current = result.find(id);
            if (current == result.end()) {
                result.emplace(std::string{id}, cached_symbol);
                ++cache_identity_recovered_count;
                if (!cached_symbol.type_id.empty())
                    ++cache_type_recovered_count;
                return;
            }
            if (recode::services::source_materialization::GlobalSymbolResolver::merge_missing_type_evidence(
                    current->second, cached_symbol))
                ++cache_type_recovered_count;
        };
        const auto retained_globals = context_.source_state.repository.generated_global_symbols();
        for (const auto& id : unresolved_synthetic_ids) {
            auto current = result.find(id);
            if (current != result.end() && !current->second.type_id.empty() && current->second.size != 0U)
                continue;
            if (retained_globals) {
                const auto retained = retained_globals->symbols.find(id);
                if (retained != retained_globals->symbols.end()) {
                    merge_cached_symbol(id, retained->second);
                    current = result.find(id);
                    if (current != result.end() && !current->second.type_id.empty() && current->second.size != 0U)
                        continue;
                }
            }
            if (const auto cached = context_.source_state.repository.find_cached_global_symbol(id); cached)
                merge_cached_symbol(id, *cached);
        }
        cache_span.attribute("recode.source.global.type_cache.recovered_type_count",
                             static_cast<std::int64_t>(cache_type_recovered_count));
        cache_span.attribute("recode.source.global.type_cache.recovered_identity_count",
                             static_cast<std::int64_t>(cache_identity_recovered_count));
        cache_span.result(cache_type_recovered_count != 0U ? "types_recovered"
                                                           : cache_identity_recovered_count != 0U ? "identities_recovered"
                                                                                                 : "no_cache_facts");
    }

    std::vector<std::string> unresolved_artifact_ids;
    unresolved_artifact_ids.reserve(unresolved_synthetic_ids.size());
    for (const auto& id : unresolved_synthetic_ids) {
        const auto current = result.find(id);
        if (current == result.end() || current->second.type_id.empty() || current->second.size == 0U)
            unresolved_artifact_ids.push_back(id);
    }
    if (unresolved_artifact_ids.empty())
        return result;
    telemetry::Span artifact_type_span{"source.global.artifact_type_fallback", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "source"};
    artifact_type_span.attribute("recode.source.global.type_fallback.requested_count",
                                 static_cast<std::int64_t>(unresolved_artifact_ids.size()));
    const auto artifact_globals = recover_global_symbols_from_durable_artifacts(query, unresolved_artifact_ids);
    std::size_t recovered_type_count{};
    std::size_t recovered_identity_count{};
    for (const auto& [id, symbol] : artifact_globals) {
        const auto current = result.find(id);
        if (current == result.end()) {
            result.emplace(id, symbol);
            ++recovered_identity_count;
            continue;
        }
        if (recode::services::source_materialization::GlobalSymbolResolver::merge_missing_type_evidence(
                current->second, symbol))
            ++recovered_type_count;
    }
    artifact_type_span.attribute("recode.source.global.type_fallback.recovered_type_count",
                                 static_cast<std::int64_t>(recovered_type_count));
    artifact_type_span.attribute("recode.source.global.type_fallback.recovered_identity_count",
                                 static_cast<std::int64_t>(recovered_identity_count));
    artifact_type_span.result(recovered_type_count != 0U ? "types_recovered"
                                                         : recovered_identity_count != 0U ? "identities_recovered"
                                                                                         : "no_artifact_facts");
    return result;
}

[[nodiscard]] ArtifactChangeSet BackendSourceRpcService::publish_generated_source_header_file_layout(
    const core::GeneratedSourceFile& file,
    std::optional<core::GeneratedSourceFileMember> replacement_member, std::string_view replacement_text,
    bool queue_missing_function_artifacts, const SourceProjectMetadata* metadata) const {
    const bool contains_global_declarations =
        file.kind == core::GeneratedSourceFileKind::header &&
        std::ranges::any_of(file.members, [](const auto& member) {
            return member.entity_kind == core::GeneratedSourceEntityKind::global &&
                   member.role == core::GeneratedSourceEntityRole::declaration;
        });
    std::unique_ptr<telemetry::Span> global_definition_span;
    if (contains_global_declarations) {
        global_definition_span = std::make_unique<telemetry::Span>(
            "source.global_definition.layout_publish", telemetry::current_operation_id(),
            telemetry::SpanKind::internal, "source");
        global_definition_span->attribute("recode.source.global_definition.header_path", file.relative_path);
        global_definition_span->attribute("recode.source.global_definition.header_member_count",
                                          static_cast<std::int64_t>(file.members.size()));
    }
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before publishing a generated source header."};
    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin the generated source header's project query."};
    const auto cached_metadata = metadata != nullptr ? nullptr : cached_source_project_metadata(query);
    const auto* effective_metadata = metadata != nullptr ? metadata : cached_metadata.get();
    core::SourceMaterializedFile materialized;
    std::vector<core::SourceMaterializedFile> companion_outputs;
    static_cast<void>(materialize_generated_source_header_file(file, replacement_member, replacement_text, false,
                                                               std::addressof(materialized),
                                                               queue_missing_function_artifacts, effective_metadata,
                                                               nullptr, std::addressof(companion_outputs)));
    materialized.content_digest = "sha256:" + core::sha256_digest_hex(materialized.content);
    publish_materialized_source_file(materialized);
    ArtifactChangeSet changes;
    changes.changed_files.push_back(file.relative_path);
    changes.invalidated_files.push_back(file.relative_path);
    std::vector<core::GeneratedSourceFileMember> definition_members;
    for (const auto& member : file.members)
        if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
            member.role == core::GeneratedSourceEntityRole::declaration)
            definition_members.push_back(
                {core::GeneratedSourceEntityKind::global, member.entity_id,
                 core::GeneratedSourceEntityRole::definition});
    if (global_definition_span)
        global_definition_span->attribute("recode.source.global_definition.member_count",
                                          static_cast<std::int64_t>(definition_members.size()));
    if (global_definition_span)
        telemetry::log(
            telemetry::Severity::info, "source", "Publishing generated global definition layout",
            std::array{telemetry::Field{"recode.source.global_definition.member_count",
                                        static_cast<std::int64_t>(definition_members.size())},
                       telemetry::Field{"recode.source.global_definition.companion_count",
                                        static_cast<std::int64_t>(companion_outputs.size())}});
    if (!definition_members.empty()) {
        auto default_path = core::generated_global_definition_relative_path(file.relative_path).generic_string();
        if (default_path.empty())
            default_path = "globals/default.cpp";
        const auto appended = context_.project_state.facade->append_generated_source_file_members(
            default_path, core::GeneratedSourceFileKind::implementation, definition_members);
        if (!appended)
            throw RpcError{-32001, "Unable to persist the default global definition layout: " +
                                       appended.error().message};
        auto current_query = context_.project_state.facade->query();
        if (!current_query)
            throw RpcError{-32001, "Unable to refresh the project after persisting the default global layout."};
        auto current_provider = recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider{
            current_query, context_.project_state.facade};
        if (global_definition_span) {
            global_definition_span->attribute("recode.source.global_definition.layout_append_revision",
                                              static_cast<std::int64_t>(appended->value));
            telemetry::log(telemetry::Severity::debug, "source",
                           "Merged generated global definitions into the current default layout",
                           std::array{telemetry::Field{"recode.source.global_definition.path", default_path},
                                      telemetry::Field{"recode.source.global_definition.appended_revision",
                                                       static_cast<std::int64_t>(appended->value)}});
        }
        constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
        std::set<std::string, std::less<>> definition_file_ids;
        for (std::size_t offset{}; offset < definition_members.size(); offset += owner_batch_size) {
            const auto count = std::min(owner_batch_size, definition_members.size() - offset);
            const auto owners = current_provider.generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{definition_members}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001, "Unable to reload global definition owners: " + owners.error().message};
            for (const auto& owner : *owners)
                definition_file_ids.emplace(owner.file_id);
        }
        const std::vector<std::string> ids{definition_file_ids.begin(), definition_file_ids.end()};
        const auto layouts = current_provider.generated_source_files_by_identity(ids);
        if (!layouts)
            throw RpcError{-32001, "Unable to read current global definition layouts: " + layouts.error().message};
        for (const auto& definition_layout : *layouts) {
            auto publish_layout = definition_layout;
            std::vector<std::string> definition_symbol_ids;
            for (const auto& member : publish_layout.members)
                if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                    member.role == core::GeneratedSourceEntityRole::definition)
                    definition_symbol_ids.push_back(member.entity_id);
            std::map<std::string, GeneratedGlobalSymbol, std::less<>> definition_symbols;
            constexpr auto definition_symbol_batch_size =
                core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
            for (std::size_t offset{}; offset < definition_symbol_ids.size(); offset += definition_symbol_batch_size) {
                const auto count = std::min(definition_symbol_batch_size, definition_symbol_ids.size() - offset);
                const auto resolved = project_global_symbols_by_identity(
                    current_query, std::span<const std::string>{definition_symbol_ids}.subspan(offset, count));
                definition_symbols.insert(resolved.begin(), resolved.end());
            }
            const auto original_definition_member_count = publish_layout.members.size();
            std::erase_if(publish_layout.members, [&](const auto& member) {
                if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                    member.role != core::GeneratedSourceEntityRole::definition)
                    return false;
                const auto symbol = definition_symbols.find(member.entity_id);
                return symbol != definition_symbols.end() && symbol->second.name.starts_with("__imp_");
            });
            const auto removed_import_definition_count =
                original_definition_member_count - publish_layout.members.size();
            if (removed_import_definition_count != 0U) {
                const auto committed = context_.project_state.facade->mutate_generated_source_files(
                    {publish_layout}, {}, current_provider.current_revision());
                if (!committed)
                    throw RpcError{-32001, "Unable to prune import-address cells from the global definition layout: " +
                                               committed.error().message};
                current_query = context_.project_state.facade->query();
                current_provider = recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider{
                    current_query, context_.project_state.facade};
                if (!current_query)
                    throw RpcError{-32001, "Unable to reload the global definition layout after pruning imports."};
                if (global_definition_span)
                    global_definition_span->attribute(
                        "recode.source.global_definition.pruned_import_definition_count",
                        static_cast<std::int64_t>(removed_import_definition_count));
            }
            try {
                publish_function_file_layout(publish_layout);
            } catch (const std::exception& error) {
                if (global_definition_span) {
                    global_definition_span->attribute("recode.source.global_definition.failure_reason", error.what());
                    telemetry::log_required(
                        telemetry::Severity::error, "source", "Failed to publish generated global definition source",
                        std::array{telemetry::Field{"recode.source.global_definition.path",
                                                    publish_layout.relative_path},
                                   telemetry::Field{"recode.source.global_definition.member_count",
                                                    static_cast<std::int64_t>(publish_layout.members.size())},
                                   telemetry::Field{"recode.source.global_definition.failure_reason", error.what()}});
                }
                throw;
            }
            if (global_definition_span) {
                const recode::runtime::source_materialization::ProjectGeneratedArtifactProvider artifact_provider{
                    context_.project_state.descriptor.rootPath};
                const auto publication = artifact_provider.inspect_bounded(
                    publish_layout.relative_path, std::numeric_limits<std::uintmax_t>::max());
                const bool published = publication && publication->has_value();
                const auto byte_count = published ? publication->value() : 0U;
                if (!publication)
                    telemetry::log_diagnostic(telemetry::Severity::warning, "source",
                                              "Unable to inspect published generated global definition",
                                              publication.error());
                telemetry::log(
                     telemetry::Severity::info, "source", "Published generated global definition source",
                    std::array{telemetry::Field{"recode.source.global_definition.path",
                                                publish_layout.relative_path},
                               telemetry::Field{"recode.source.global_definition.member_count",
                                                static_cast<std::int64_t>(publish_layout.members.size())},
                               telemetry::Field{"recode.source.global_definition.published",
                                                published},
                               telemetry::Field{"recode.source.global_definition.bytes",
                                                static_cast<std::int64_t>(
                                                    std::min<std::uintmax_t>(
                                                        byte_count,
                                                        static_cast<std::uintmax_t>(
                                                            std::numeric_limits<std::int64_t>::max())))}});
            }
            if (global_definition_span) {
                global_definition_span->attribute("recode.source.global_definition.definition_path",
                                                  publish_layout.relative_path);
                global_definition_span->attribute("recode.source.global_definition.definition_member_count",
                                                  static_cast<std::int64_t>(publish_layout.members.size()));
            }
            changes.changed_files.push_back(publish_layout.relative_path);
            changes.invalidated_files.push_back(publish_layout.relative_path);
        }
        if (global_definition_span)
            global_definition_span->result("definition_layouts_published");
    } else {
        for (auto& companion : companion_outputs) {
            publish_materialized_source_file(companion);
            changes.changed_files.push_back(companion.relative_path);
            changes.invalidated_files.push_back(companion.relative_path);
        }
        if (global_definition_span) {
            global_definition_span->attribute("recode.source.global_definition.companion_count",
                                              static_cast<std::int64_t>(companion_outputs.size()));
            global_definition_span->result("header_and_companions_published");
            if (definition_members.empty())
                telemetry::log(telemetry::Severity::warning, "source",
                               "Default global header had no definition members to publish",
                               std::array{telemetry::Field{"recode.source.global_definition.header_member_count",
                                                           static_cast<std::int64_t>(file.members.size())}});
        }
    }
    changes.source_version = source_version();
    changes.revision = changes.source_version;
    return changes;
}
/// Rebuilds global definition blocks into the generic `.cpp` layout that owns their definition roles.
core::SourceMaterializedFile BackendSourceRpcService::materialize_global_definition_file_layout(
    const core::GeneratedSourceFile& file) const {
    telemetry::Span materialize_span{"source.global_definition.materialize", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
    materialize_span.attribute("recode.source.global_definition.member_count",
                               static_cast<std::int64_t>(file.members.size()));
    if (file.kind != core::GeneratedSourceFileKind::implementation)
        throw RpcError{-32602, "Global definitions require a generated .cpp file."};
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before publishing global definitions."};
    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin the global definition layout snapshot."};
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{
        query, context_.project_state.facade};
    const auto project_revision = project_provider.current_revision();
    materialize_span.attribute("recode.source.global_definition.project_revision",
                               static_cast<std::int64_t>(project_revision.value));

    std::vector<core::GeneratedSourceFileMember> declaration_members;
    for (const auto& member : file.members)
        if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
            member.role == core::GeneratedSourceEntityRole::definition)
            declaration_members.push_back(
                {core::GeneratedSourceEntityKind::global, member.entity_id,
                 core::GeneratedSourceEntityRole::declaration});
    if (declaration_members.empty()) {
        materialize_span.result("no_global_definitions");
        return {};
    }

    std::map<std::string, std::string, std::less<>> declaration_paths_by_id;
    constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
    for (std::size_t offset{}; offset < declaration_members.size(); offset += owner_batch_size) {
        const auto count = std::min(owner_batch_size, declaration_members.size() - offset);
        const auto owners = project_provider.generated_source_member_owners(
            std::span<const core::GeneratedSourceFileMember>{declaration_members}.subspan(offset, count));
        if (!owners)
            throw RpcError{-32001, "Unable to resolve global declaration owners: " + owners.error().message};
        for (const auto& owner : *owners)
            declaration_paths_by_id.insert_or_assign(owner.file_id, owner.relative_path);
    }
    std::vector<std::string> declaration_file_ids;
    declaration_file_ids.reserve(declaration_paths_by_id.size());
    for (const auto& [id, unused_path] : declaration_paths_by_id) {
        static_cast<void>(unused_path);
        declaration_file_ids.push_back(id);
    }
    const auto declaration_files = project_provider.generated_source_files_by_identity(declaration_file_ids);
    if (!declaration_files)
        throw RpcError{-32001, "Unable to read global declaration layouts: " + declaration_files.error().message};

    std::vector<std::string> definition_global_ids;
    for (const auto& member : file.members)
        if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
            member.role == core::GeneratedSourceEntityRole::definition)
            definition_global_ids.push_back(member.entity_id);
    std::map<std::string, GeneratedGlobalSymbol, std::less<>> resolved_definition_globals;
    constexpr auto global_identity_batch_size = core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
    for (std::size_t offset{}; offset < definition_global_ids.size(); offset += global_identity_batch_size) {
        const auto count = std::min(global_identity_batch_size, definition_global_ids.size() - offset);
        const auto batch = project_global_symbols_by_identity(
            query, std::span<const std::string>{definition_global_ids}.subspan(offset, count));
        resolved_definition_globals.insert(batch.begin(), batch.end());
    }

    std::map<std::string, std::string, std::less<>> namespace_fallbacks;
    for (const auto& [global_id, global] : resolved_definition_globals)
        if (!global.namespace_name.empty())
            namespace_fallbacks.emplace(global_id, TypeRendering::source_namespace_name(global.namespace_name));

    std::vector<core::SourceMaterializationGlobalDefinitionFragments> fragments;
    fragments.reserve(declaration_files->size());
    std::size_t captured_block_count{};
    std::size_t captured_source_bytes{};
    std::size_t captured_map_entry_count{};
    for (const auto& declaration : *declaration_files) {
        if (declaration.kind != core::GeneratedSourceFileKind::header)
            throw RpcError{-32001, "A global declaration owner is not a generated header."};
        std::vector<core::SourceMaterializedFile> companions;
        static_cast<void>(materialize_generated_source_header_file(
            declaration, std::nullopt, {}, false, nullptr, true, nullptr, nullptr,
            std::addressof(companions), query));
        const auto definition_path = core::generated_global_definition_relative_path(declaration.relative_path);
        const auto companion = std::ranges::find(companions,
                                                  core::generated_source_file_identity(
                                                      definition_path.generic_string()).id,
                                                  &core::SourceMaterializedFile::file_id);
        if (companion == companions.end())
            throw RpcError{-32001, "Unable to materialize definitions for global declaration file " +
                                       declaration.relative_path};
        const auto extracted = context_.materialization_service->extract_global_definition_fragments(
            *companion, definition_global_ids, namespace_fallbacks, core::SourceFileIdentity{declaration.id});
        if (!extracted)
            throw RpcError{-32001, "Unable to capture global definition fragments: " + extracted.error().message};
        materialize_span.attribute("recode.source.global_definition.fragment_project_revision",
                                   static_cast<std::int64_t>(extracted->project_revision));
        captured_block_count += extracted->blocks.size();
        for (const auto& block : extracted->blocks) {
            captured_source_bytes += block.source.size();
            captured_map_entry_count += block.source_map.size();
        }
        fragments.push_back(std::move(*extracted));
    }

    std::map<std::string, std::string, std::less<>> symbol_names;
    if (file.order_mode == core::GeneratedSourceOrderMode::automatic && definition_global_ids.size() > 1U) {
        constexpr auto name_batch_size = core::contracts::maximum_project_model_symbol_name_lookup_count;
        for (std::size_t offset{}; offset < definition_global_ids.size(); offset += name_batch_size) {
            const auto count = std::min(name_batch_size, definition_global_ids.size() - offset);
            const auto page = project_provider.symbol_names_checked(
                std::span<const std::string>{definition_global_ids}.subspan(offset, count));
            if (!page)
                throw RpcError{-32001, "Unable to sort generated global definitions: " + page.error().message};
            for (const auto& item : *page)
                symbol_names.emplace(item.symbol_id, item.name);
        }
    }

    core::GeneratedSourceFile composition_file = file;
    std::erase_if(composition_file.members, [](const auto& member) {
        return member.entity_kind != core::GeneratedSourceEntityKind::global ||
               member.role != core::GeneratedSourceEntityRole::definition;
    });
    core::SourceMaterializationGlobalDefinitionCompositionRequest composition_request{
        .file = std::move(composition_file),
        .fragments = std::move(fragments),
        .symbol_names = std::move(symbol_names),
        .file_generation = std::max<std::uint64_t>(1U, source_version()),
        .project_revision = project_revision.value,
    };
    const auto composed = context_.materialization_service->compose_global_definition_file(std::move(composition_request));
    if (!composed)
        throw RpcError{-32001, "Unable to compose global definition file: " + composed.error().message};
    auto output = std::move(*composed);
    materialize_span.attribute("recode.source.global_definition.emitted_member_count",
                               static_cast<std::int64_t>(captured_block_count));
    materialize_span.attribute("recode.source.global_definition.captured_source_bytes",
                               static_cast<std::int64_t>(captured_source_bytes));
    materialize_span.attribute("recode.source.global_definition.captured_source_map_entry_count",
                               static_cast<std::int64_t>(captured_map_entry_count));
    materialize_span.attribute("recode.source.global_definition.linkage_count",
                               static_cast<std::int64_t>(output.global_linkages.size()));
    materialize_span.attribute("recode.source.global_definition.source_map_entry_count",
                               static_cast<std::int64_t>(output.source_map.size()));
    materialize_span.result("global_implementation_composed");
    return output;
}

[[nodiscard]] JsonValue BackendSourceRpcService::queue_global_source_file(std::string_view symbol_id) const {
    telemetry::Span span{"source.global_source_file.queue", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before publishing a generated source file."};
    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin project metadata for the global source-file update."};

    const auto canonical_id = canonical_global_symbol_id(query, symbol_id);
    std::string owner_member_id;
    const auto owner = generated_global_file_owner(query, symbol_id, canonical_id, owner_member_id);
    if (!owner)
        throw RpcError{-32001, "The selected global has no registered generated source file."};

    core::SourceMaterializationGlobalRefreshRequest refresh_request{
        .requested_global_id = std::string{symbol_id},
        .canonical_global_id = canonical_id,
        .declaration_file = core::SourceFileIdentity{owner->id},
    };
    const auto refresh_plan = context_.materialization_service->plan_global_symbol_refresh(refresh_request);
    if (!refresh_plan)
        throw RpcError{-32001, "Unable to plan the global source refresh: " + refresh_plan.error().message};
    const auto queued = context_.project_state.facade->enqueue_source_materialization_refresh_plan(
        *refresh_plan, false, 0,
        [this](std::span<const std::string> function_ids) {
            // Presentation edits do not change native input fingerprints; evict only indexed users.
            for (const auto& function_id : function_ids)
                context_.invalidate_function_source_artifacts(function_id);
        },
        true, context_.source_state.source_revision);
    if (!queued)
        throw RpcError{-32001, "The global's generated header could not be queued: " + queued.error().message};
    JsonValue::Array changed_files;
    JsonValue::Array removed_files;
    JsonValue::Array invalidated_files{owner->relative_path};
    auto result = object({{"changedFiles", std::move(changed_files)},
                          {"removedFiles", std::move(removed_files)},
                          {"invalidatedFiles", std::move(invalidated_files)},
                          {"sourceVersion", static_cast<std::int64_t>(source_version())},
                          {"publicationPending", true}})
                      .object();
    result.emplace("entityId", std::string{symbol_id});
    span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(owner->members.size()));
    span.attribute("recode.source.refresh.dependency_seed_count",
                   static_cast<std::int64_t>(refresh_plan->dependency_seeds.size()));
    span.attribute("recode.source.refresh.physical_file_seed_count",
                   static_cast<std::int64_t>(refresh_plan->physical_file_seeds.size()));
    span.attribute("recode.source.file.relative_path", owner->relative_path);
    span.result("queued");
    return JsonValue{std::move(result)};
}
[[nodiscard]] JsonValue BackendSourceRpcService::publish_global_source_file(std::string_view symbol_id) const {
    telemetry::Span span{"source.global_source_file.publish", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before publishing a generated source file."};
    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin project metadata for the global source-file update."};

    const auto canonical_id = canonical_global_symbol_id(query, symbol_id);
    std::string owner_member_id;
    const auto owner = generated_global_file_owner(query, symbol_id, canonical_id, owner_member_id);
    if (!owner)
        throw RpcError{-32001, "The selected global has no registered generated source file."};

    const auto changes = publish_generated_source_header_file_layout(*owner);
    auto result = changes.to_json().object();
    result.emplace("entityId", std::string{symbol_id});
    span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(owner->members.size()));
    span.attribute("recode.source.file.relative_path", owner->relative_path);
    span.result("published");
    return JsonValue{std::move(result)};
}
[[nodiscard]] ArtifactChangeSet BackendSourceRpcService::publish_generated_source_file(std::string_view file_id) const {
    telemetry::Span span{"source.file.publish", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                         "source"};
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before publishing a generated source file."};
    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin project metadata for the generated source file."};
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{
        query, context_.project_state.facade};

    const auto selected = project_provider.generated_source_file(file_id);
    if (!selected)
        throw RpcError{-32001, "Unable to resolve generated source file: " + selected.error().message};
    if (!selected->has_value()) {
        span.result("no_current_file");
        return {};
    }

    ArtifactChangeSet changes;
    const auto& file = selected->value();
    if (file.kind == core::GeneratedSourceFileKind::header) {
        changes = publish_generated_source_header_file_layout(file);
    } else {
        publish_function_file_layout(file);
        changes.changed_files.push_back(file.relative_path);
        changes.invalidated_files.push_back(file.relative_path);
    }
    changes.source_version = source_version();
    changes.revision = changes.source_version;
    span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(file.members.size()));
    span.result("published");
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
    if (!query || file_layout == nullptr)
        throw RpcError{-32001, "A current generated source-file record is required for global source mapping."};
    const recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_provider{query};
    std::string composed_source;
    if (source_override.empty()) {
        if (file_layout->kind == core::GeneratedSourceFileKind::header) {
            core::SourceMaterializedFile composed;
            static_cast<void>(materialize_generated_source_header_file(*file_layout, std::nullopt, {}, false,
                                                                       std::addressof(composed)));
            composed_source = std::move(composed.content);
        } else {
            constexpr std::uintmax_t maximum_global_map_source_bytes{64U * 1024U * 1024U};
            const recode::runtime::source_materialization::ProjectGeneratedArtifactProvider artifact_provider{
                context_.project_state.descriptor.rootPath};
            const auto source_text = artifact_provider.read_bounded(
                file_layout->relative_path, maximum_global_map_source_bytes);
            if (!source_text || !source_text->has_value())
                throw RpcError{-32001, "Unable to read the bounded generated global-definition source: " +
                                           (source_text ? std::string{"file is missing"}
                                                        : source_text.error().message)};
            composed_source = std::move(source_text->value());
        }
    }
    const auto source = source_override.empty() ? std::string_view{composed_source} : source_override;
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
        fallback_type = project_provider.data_type(id);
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
        .file_id = file_layout->id,
        .relative_path = file_layout->relative_path,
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
