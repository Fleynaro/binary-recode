module recode.runtime.rpc.service.backend_source_rpc;

import std;
import recode.services.source_materialization.import_definition_files;
import recode.runtime.source_materialization.providers;

namespace recode::runtime::rpc::service {

using recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider;
using recode::runtime::source_materialization::ProjectSourceMaterializationFileIndexProvider;

namespace detail {
[[nodiscard]] std::vector<core::Address>
external_call_targets_from_callsite_pages(std::span<const core::ReferencePage> pages,
                                          bool include_migrated_import_links) {
    std::set<core::Address> unique_targets;
    for (const auto& page : pages)
        for (const auto& reference : page.references)
            if (reference.external && reference.target &&
                (core::is_call_reference(reference.kind) ||
                 (include_migrated_import_links && reference.kind == core::ReferenceKind::data &&
                  reference.target->space.name() == "ghidra-key"))) {
                auto target = *reference.target;
                // Migration preserves opaque ProgramDB keys on reference endpoints as `ghidra-key`, while the
                // corresponding external FunctionSnapshot is indexed in `ghidra-external`. Both carry the same
                // stable key; translate only this typed external-call relationship before function lookup.
                if (target.space.name() == "ghidra-key")
                    target.space = core::AddressSpaceId{"ghidra-external"};
                unique_targets.emplace(std::move(target));
            }
    return {unique_targets.begin(), unique_targets.end()};
}

[[nodiscard]] std::vector<core::Address>
indirect_call_pointer_cells(std::span<const core::ReferencePage> pages,
                            const std::set<core::Address>& indirect_callsites) {
    std::set<core::Address> cells;
    for (const auto& page : pages)
        for (const auto& reference : page.references)
            if (reference.target && !reference.external && reference.source != *reference.target &&
                reference.source.space == reference.target->space &&
                core::effective_reference_kind(reference) == core::ReferenceKind::read &&
                indirect_callsites.contains(reference.source))
                cells.insert(*reference.target);
    return {cells.begin(), cells.end()};
}
} // namespace detail

[[nodiscard]] std::shared_ptr<const SourceProjectMetadata>
BackendSourceRpcService::cached_source_project_metadata(const std::shared_ptr<const core::contracts::IProjectQuery>& query) const {
    return source_project_metadata_repository_.cached(
        query, context_.project_state.descriptor.id, context_.project_state.descriptor.rootPath,
        context_.source_state.project_metadata_epoch.load(std::memory_order_acquire));
}

[[nodiscard]] std::shared_ptr<const SourceProjectMetadata>
BackendSourceRpcService::source_project_metadata(const std::shared_ptr<const core::contracts::IProjectQuery>& query, bool build_source_type_spellings, std::string_view project_id_override, std::string_view project_root_override, bool load_global_data_symbols, bool load_all_data_types) const {
    return source_project_metadata_repository_.load(
        query, context_.project_state.descriptor.id, context_.project_state.descriptor.rootPath,
        context_.source_state.project_metadata_epoch.load(std::memory_order_acquire),
        build_source_type_spellings, project_id_override, project_root_override, load_global_data_symbols,
        load_all_data_types);
}

[[nodiscard]] std::vector<core::FunctionSnapshot>
BackendSourceRpcService::called_functions(
    const core::FunctionSnapshot& function, std::span<const core::Instruction> instruction_snapshot,
    std::shared_ptr<const core::contracts::IProjectQuery> query_override,
    std::span<const core::Address> decompiler_call_targets,
    std::span<const core::Address> decompiler_call_sites,
    std::span<const core::Address> decompiler_indirect_call_sites,
    bool decompiler_callsite_provenance_complete) const {
    telemetry::Span span{"rpc.backend.source.called_functions", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.function.id", function.key.entity.value());
    const auto live_query = query_override ? std::move(query_override) : context_.query_state.project_query;
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    const ProjectSourceMaterializationQueryProvider project_provider{query};
    std::vector<core::FunctionSnapshot> indexed_callees;
    bool used_indexed_callee_snapshot{};
    if (query) {
        if (instruction_snapshot.empty() && decompiler_callsite_provenance_complete) {
            if (const auto indexed_identities = source_callee_identities_from_index(function)) {
                auto result = source_callee_function_snapshots_from_identities(function, query, *indexed_identities);
                if (result.size() == indexed_identities->size()) {
                    indexed_callees = std::move(result);
                    used_indexed_callee_snapshot = true;
                }
            }
        } else if (instruction_snapshot.empty() && decompiler_call_targets.empty()) {
            // Existing callers without durable callsite evidence keep the established complete-index shortcut.
            if (const auto indexed_identities = source_callee_identities_from_index(function)) {
                auto result = source_callee_function_snapshots_from_identities(function, query, *indexed_identities);
                span.attribute("recode.function.instruction_source", "decompilation_dependency_index");
                span.attribute("recode.function.indexed_callee_count",
                               static_cast<std::int64_t>(indexed_identities->size()));
                span.attribute("recode.function.called_function_count", static_cast<std::int64_t>(result.size()));
                span.attribute("recode.function.callee_lookup", "decompilation_dependency_index");
                span.result("decompilation_dependency_index");
                return result;
            }
        }
    }
    // Collect distinct exact entries from this function's bounded body, then resolve them in indexed batches.
    constexpr std::size_t maximum_direct_targets{32'768U};
    std::map<std::string, std::map<std::uint64_t, core::Address>, std::less<>> targets_by_space;
    std::map<std::string, std::map<std::uint64_t, core::Address>, std::less<>> callsites_by_space;
    std::set<core::Address> indirect_import_reference_sources;
    std::set<core::Address> indirect_callsites;
    /// Adds a direct target from one instruction when its flow metadata identifies a call or branch.
    /// @param instruction Instruction already owned by the function body query or decompiler snapshot.
    const auto add_callee = [&](const core::Instruction& instruction) {
        const bool is_callsite = instruction.flow.kind == core::FlowKind::call ||
                                 instruction.flow.kind == core::FlowKind::conditional_call ||
                                 instruction.flow.kind == core::FlowKind::indirect_call;
        if (is_callsite)
            callsites_by_space[instruction.key.address.space.name()].try_emplace(
                instruction.key.address.offset, instruction.key.address);
        if (instruction.flow.kind == core::FlowKind::indirect_call ||
            (is_callsite && instruction.flow.indirect_target)) {
            indirect_callsites.insert(instruction.key.address);
            indirect_import_reference_sources.insert(instruction.key.address);
            if (const auto& slot = instruction.flow.indirect_target; slot && slot->space == instruction.key.address.space)
                indirect_import_reference_sources.emplace(core::Address{slot->space, slot->offset});
        }
        const bool is_call = instruction.flow.kind == core::FlowKind::call ||
                             instruction.flow.kind == core::FlowKind::conditional_call ||
                             instruction.flow.kind == core::FlowKind::indirect_call ||
                             instruction.flow.kind == core::FlowKind::branch ||
                             instruction.flow.kind == core::FlowKind::conditional_branch;
        if (!is_call || !instruction.flow.target)
            return;
        const auto& target = *instruction.flow.target;
        if (target != function.key.entry)
            targets_by_space[target.space.name()].try_emplace(target.offset, target);
    };
    if (!instruction_snapshot.empty()) {
        // The decompiler already loaded this function's revision-pinned body for source-map generation. Resolve
        // includes from those exact rows so call targets cannot diverge from report/decompiler output, and avoid
        // a second SQLite listing query for the same function.
        span.attribute("recode.function.instruction_source", "decompiler_snapshot");
        span.attribute("recode.function.body_instruction_count",
                       static_cast<std::int64_t>(instruction_snapshot.size()));
        for (const auto& instruction : instruction_snapshot)
            add_callee(instruction);
    } else if (used_indexed_callee_snapshot) {
        span.attribute("recode.function.instruction_source",
                       "decompilation_dependency_index_with_pcode_callsite_provenance");
        span.attribute("recode.function.indexed_callee_count",
                       static_cast<std::int64_t>(indexed_callees.size()));
        span.attribute("recode.function.body_instruction_count", std::int64_t{0});
        span.attribute("recode.function.pcode_callsite_count",
                       static_cast<std::int64_t>(decompiler_call_sites.size()));
        span.attribute("recode.function.pcode_indirect_callsite_count",
                       static_cast<std::int64_t>(decompiler_indirect_call_sites.size()));
        for (const auto& callsite : decompiler_call_sites)
            callsites_by_space[callsite.space.name()].try_emplace(callsite.offset, callsite);
        for (const auto& callsite : decompiler_indirect_call_sites) {
            indirect_callsites.insert(callsite);
            indirect_import_reference_sources.insert(callsite);
        }
    } else if (query) {
        const auto owned_instructions = project_provider.instructions_in(function.body);
        span.attribute("recode.function.instruction_source", "indexed_body_range");
        span.attribute("recode.function.body_instruction_count",
                       static_cast<std::int64_t>(owned_instructions.size()));
        for (const auto& instruction : owned_instructions)
            add_callee(instruction);
    } else {
        const auto instruction_indices =
            core::instruction_indices_in_function(function, context_.query_state.instructions);
        span.attribute("recode.function.body_instruction_count",
                       static_cast<std::int64_t>(instruction_indices.size()));
        span.attribute("recode.function.instruction_lookup", "legacy_snapshot_scan");
        for (const auto instruction_index : instruction_indices)
            if (instruction_index < context_.query_state.instructions.size())
                add_callee(context_.query_state.instructions[instruction_index]);
    }
    // Native call-target provenance supplements instruction flow metadata when restoring durable decompilation.
    for (const auto& target : decompiler_call_targets) {
        if (target != function.key.entry) {
            targets_by_space[target.space.name()].try_emplace(target.offset, target);
            // Native CALL provenance binds promoted IAT calls to the slot itself even when a source-text read
            // did not load the decoded instruction. Require a typed external archive link at this exact address.
            if (target.space == function.key.entry.space)
                indirect_import_reference_sources.insert(target);
        }
    }

    // Some import records have a synthetic address in the external space, while the decoded CALL points at an IAT
    // slot in RAM. Resolve those imports through the exact outgoing call references attached to each callsite, then
    // feed their stable external addresses into the same prototype lookup used for ordinary callees.
    std::size_t callsite_count{};
    for (const auto& [unused_space, callsites] : callsites_by_space) {
        static_cast<void>(unused_space);
        callsite_count += callsites.size();
    }
    if (query && (callsite_count != 0U || !indirect_import_reference_sources.empty())) {
        if (callsite_count > maximum_direct_targets)
            throw RpcError{-32000, "Function source has more than 32768 distinct direct callsites"};
        constexpr std::size_t reference_address_batch_size{1024U};
        constexpr std::size_t reference_page_size{64U};
        std::set<core::Address> unique_external_targets;
        for (const auto& [unused_space, callsites] : callsites_by_space) {
            static_cast<void>(unused_space);
            std::vector<core::Address> addresses;
            addresses.reserve(callsites.size());
            for (const auto& [unused_offset, address] : callsites) {
                static_cast<void>(unused_offset);
                addresses.push_back(address);
            }
            for (std::size_t batch_offset{}; batch_offset < addresses.size();
                 batch_offset += reference_address_batch_size) {
                const auto batch_count = std::min(reference_address_batch_size, addresses.size() - batch_offset);
                const auto batch = std::span<const core::Address>{addresses}.subspan(batch_offset, batch_count);
                for (std::size_t reference_offset{};; reference_offset += reference_page_size) {
                    const auto pages = project_provider.control_flow_references_from_pages(
                        batch, reference_offset, reference_page_size);
                    if (!pages)
                        throw RpcError{-32000, "Unable to resolve imported call references: " +
                                                   pages.error().message};
                    const auto external_targets = detail::external_call_targets_from_callsite_pages(*pages);
                    unique_external_targets.insert(external_targets.begin(), external_targets.end());
                    if (unique_external_targets.size() > maximum_direct_targets)
                        throw RpcError{-32000, "Function source has more than 32768 distinct direct call targets"};
                    for (const auto& target : external_targets)
                        if (target != function.key.entry)
                            targets_by_space[target.space.name()].try_emplace(target.offset, target);

                    const bool has_more = std::ranges::any_of(*pages, [&](const auto& page) {
                        return page.total_count > reference_offset + reference_page_size;
                    });
                    if (!has_more)
                        break;
                }
            }
        }
        // The archive can attach an external data reference to an indirect CALL or its exact IAT slot.
        // Admit only those decoded sites and slots and let the indexed prototype lookup below verify the
        // resulting ghidra-external identity. Ordinary data references never enter the call-target set.
        if (indirect_import_reference_sources.size() > maximum_direct_targets)
            throw RpcError{-32000, "Function source has more than 32768 indirect import reference sources"};
        std::set<core::Address> reference_pointer_cells;
        const auto collect_import_targets = [&](const std::set<core::Address>& sources, bool collect_pointer_cells) {
            const std::vector<core::Address> addresses(sources.begin(), sources.end());
            for (std::size_t start{}; start < addresses.size(); start += reference_address_batch_size) {
                const auto batch = std::span<const core::Address>{addresses}.subspan(
                    start, std::min(reference_address_batch_size, addresses.size() - start));
                for (std::size_t offset{};; offset += reference_page_size) {
                    const auto pages = project_provider.references_from_pages(batch, offset, reference_page_size);
                    if (!pages)
                        throw RpcError{-32000, "Unable to resolve migrated import links: " + pages.error().message};
                    const auto targets = detail::external_call_targets_from_callsite_pages(*pages, true);
                    unique_external_targets.insert(targets.begin(), targets.end());
                    if (unique_external_targets.size() > maximum_direct_targets)
                        throw RpcError{-32000, "Function source has more than 32768 distinct external call targets"};
                    for (const auto& target : targets)
                        if (target != function.key.entry)
                            targets_by_space[target.space.name()].try_emplace(target.offset, target);
                    if (collect_pointer_cells) {
                        for (const auto& cell : detail::indirect_call_pointer_cells(*pages, indirect_callsites)) {
                            if (!indirect_import_reference_sources.contains(cell))
                                reference_pointer_cells.insert(cell);
                            if (reference_pointer_cells.size() >
                                maximum_direct_targets - indirect_import_reference_sources.size())
                                throw RpcError{-32000, "Function source has more than 32768 indirect import reference sources"};
                        }
                    }
                    if (std::ranges::none_of(*pages, [&](const auto& page) {
                            return page.total_count > offset + reference_page_size;
                        }))
                        break;
                }
            }
        };
        // Migrated listing rows can store the pointer cell only in a READ reference, with no flow.indirect_target.
        // Follow exactly one such cell from a decoded indirect call, then require an external import link there.
        collect_import_targets(indirect_import_reference_sources, true);
        collect_import_targets(reference_pointer_cells, false);
        span.attribute("recode.function.import_cells_from_read_reference",
                       static_cast<std::int64_t>(reference_pointer_cells.size()));
        span.attribute("recode.function.callsite_reference_count", static_cast<std::int64_t>(callsite_count));
        span.attribute("recode.function.external_callee_count",
                       static_cast<std::int64_t>(unique_external_targets.size()));
    }

    std::size_t target_count{};
    for (const auto& [unused_space, targets] : targets_by_space) {
        static_cast<void>(unused_space);
        target_count += targets.size();
    }
    if (target_count > maximum_direct_targets)
        throw RpcError{-32000, "Function source has more than 32768 distinct direct call targets"};
    span.attribute("recode.function.direct_target_count", static_cast<std::int64_t>(target_count));

    std::vector<core::FunctionSnapshot> result;
    std::unordered_set<std::string> seen_identities;
    seen_identities.reserve(target_count + indexed_callees.size());
    for (auto& callee : indexed_callees) {
        if (seen_identities.emplace(callee.key.entity.value()).second)
            result.push_back(std::move(callee));
    }
    if (query) {
        constexpr auto batch_size = core::contracts::maximum_function_prototype_lookup_batch_size;
        for (const auto& [unused_space, targets] : targets_by_space) {
            static_cast<void>(unused_space);
            std::vector<core::Address> addresses;
            addresses.reserve(targets.size());
            for (const auto& [unused_offset, address] : targets) {
                static_cast<void>(unused_offset);
                addresses.push_back(address);
            }
            for (std::size_t offset{}; offset < addresses.size(); offset += batch_size) {
                const auto count = std::min(batch_size, addresses.size() - offset);
                const auto prototypes = project_provider.function_prototypes_at(
                    std::span<const core::Address>{addresses}.subspan(offset, count));
                if (!prototypes)
                    throw RpcError{-32000,
                                   "Unable to resolve direct callee prototypes: " + prototypes.error().message};
                for (const auto& prototype : *prototypes) {
                    if (prototype.identity == function.key.entity ||
                        !seen_identities.emplace(prototype.identity.value()).second)
                        continue;
                    core::FunctionSnapshot callee;
                    callee.key = {prototype.identity, prototype.entry};
                    callee.name = prototype.name;
                    callee.namespace_name = prototype.namespace_name;
                    callee.external = prototype.external;
                    callee.no_return = prototype.no_return;
                    callee.signature = prototype.signature;
                    callee.thunk_target = prototype.thunk_target;
                    result.push_back(std::move(callee));
                }
            }
        }
        span.attribute("recode.function.callee_lookup",
                       used_indexed_callee_snapshot ? "decompilation_index_and_indexed_prototype_batches"
                                                    : "indexed_prototype_batches");
    } else {
        // Compatibility fallback for lightweight test contexts without a project query provider.
        for (const auto& [unused_space, targets] : targets_by_space) {
            static_cast<void>(unused_space);
            for (const auto& [unused_offset, target] : targets) {
                static_cast<void>(unused_offset);
                const auto index = find_function_index_by_entry(context_.query_state.functions, target);
                if (index &&
                    seen_identities.emplace(context_.query_state.functions[*index].key.entity.value()).second)
                    result.push_back(context_.query_state.functions[*index]);
            }
        }
        span.attribute("recode.function.callee_lookup", "bounded_legacy_snapshot_fallback");
    }
    std::ranges::sort(result, [](const auto& left, const auto& right) {
        return GeneratedSourceRepository::function_source_name(left) <
               GeneratedSourceRepository::function_source_name(right);
    });
    span.attribute("recode.function.called_function_count", static_cast<std::int64_t>(result.size()));
    span.result(!instruction_snapshot.empty() ? "decompiler_snapshot"
                : used_indexed_callee_snapshot ? "decompilation_index_with_pcode_callsites"
                : query                        ? "indexed_body_range"
                                               : "legacy_snapshot_scan");
    return result;
}

[[nodiscard]] std::optional<std::vector<std::string>>
BackendSourceRpcService::source_callee_identities_from_index(const core::FunctionSnapshot& function) const {
    telemetry::Span span{"source.function.callee_index_lookup", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    const auto facade = context_.project_state.facade;
    if (!facade) {
        span.result("dependency_index_unavailable");
        return std::nullopt;
    }
    const ProjectSourceMaterializationFileIndexProvider file_index_provider{
        facade->source_materialization_file_index_provider()};
    if (!file_index_provider.available()) {
        span.result("dependency_index_unavailable");
        return std::nullopt;
    }
    const auto snapshot = file_index_provider.query_direct_source_callee_snapshot(function.key.entity.value());
    if (!snapshot)
        throw RpcError{-32000, "Unable to read indexed source callees: " + snapshot.error().message};
    if (!snapshot->has_value()) {
        span.result("snapshot_missing");
        return std::nullopt;
    }
    span.attribute("recode.source.function.callee_index_cache_hit", snapshot->value().cache_hit);
    span.attribute("recode.source.function.callee_identity_count",
                   static_cast<std::int64_t>(snapshot->value().function_identities.size()));
    if (!snapshot->value().complete) {
        span.result("snapshot_partial");
        return std::nullopt;
    }
    span.result("snapshot_complete");
    return snapshot->value().function_identities;
}

[[nodiscard]] std::vector<core::FunctionSnapshot>
BackendSourceRpcService::source_callee_function_snapshots_from_identities(const core::FunctionSnapshot& function, const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::span<const std::string> callee_identities) const {
    telemetry::Span span{"source.function.callee_identity_refresh", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.source.function.callee_lookup", "bounded_identity_batch");
    span.attribute("recode.source.function.callee_identity_count",
                   static_cast<std::int64_t>(callee_identities.size()));
    if (!query) {
        span.result("project_query_unavailable");
        return {};
    }
    const ProjectSourceMaterializationQueryProvider project_provider{query};

    std::vector<std::string> identities;
    identities.reserve(callee_identities.size());
    std::unordered_set<std::string> seen;
    seen.reserve(callee_identities.size());
    for (const auto& identity : callee_identities)
        if (!identity.empty() && identity != function.key.entity.value() && seen.emplace(identity).second)
            identities.push_back(identity);
    constexpr std::size_t maximum_direct_targets{32'768U};
    if (identities.size() > maximum_direct_targets)
        throw RpcError{-32000, "Function source has more than 32768 distinct direct callee identities"};

    std::vector<core::FunctionSnapshot> result;
    result.reserve(identities.size());
    constexpr auto batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
    std::size_t query_batches{};
    for (std::size_t offset{}; offset < identities.size(); offset += batch_size) {
        const auto count = std::min(batch_size, identities.size() - offset);
        const auto selected = project_provider.function_snapshots_by_identity(
            std::span<const std::string>{identities}.subspan(offset, count));
        if (!selected)
            throw RpcError{-32000, "Unable to refresh indexed callee snapshots: " + selected.error().message};
        result.insert(result.end(), selected->begin(), selected->end());
        ++query_batches;
    }
    // Function metadata can recover a missing prototype from the callee's durable native output. Apply those
    // already-known prototypes to this bounded direct-callee page so callers receive the same pointer boundaries
    // regardless of whether the callee's indexed FunctionSnapshot already persisted an explicit signature.
    constexpr std::size_t maximum_cached_callee_signatures{256U};
    constexpr std::size_t maximum_cached_callee_signature_bytes{2U * 1024U * 1024U};
    std::size_t cached_signature_count{};
    std::size_t cached_signature_bytes{};
    const auto current_source_version = source_version();
    {
        const std::scoped_lock signature_cache_lock{recovered_function_signatures_mutex_};
        for (auto& callee : result) {
            if (callee.signature || cached_signature_count >= maximum_cached_callee_signatures)
                continue;
            const auto cached = context_.source_state.recovered_function_signatures.find(
                callee.key.entity.value());
            if (cached == context_.source_state.recovered_function_signatures.end() ||
                cached->second.source_version != current_source_version || !cached->second.signature)
                continue;
            const auto& signature = *cached->second.signature;
            std::size_t estimate = sizeof(core::FunctionSignature) + signature.parameters.capacity() *
                                                                        sizeof(core::FunctionParameter) +
                                   signature.comment.size() + signature.return_type.value().size() +
                                   signature.calling_convention.name.size() +
                                   signature.calling_convention.compiler_spec_id.size() + signature.source.size();
            for (const auto& parameter : signature.parameters)
                estimate += parameter.name.size() + parameter.type.value().size() + parameter.comment.size() +
                            parameter.id.size() + parameter.storage.capacity() * sizeof(core::StorageLocation);
            if (estimate > maximum_cached_callee_signature_bytes - cached_signature_bytes)
                continue;
            callee.signature = signature;
            cached_signature_bytes += estimate;
            ++cached_signature_count;
        }
    }
    std::ranges::sort(result, [](const auto& left, const auto& right) {
        return std::tuple{GeneratedSourceRepository::function_source_name(left), left.key.entity.value()} <
               std::tuple{GeneratedSourceRepository::function_source_name(right), right.key.entity.value()};
    });
    span.attribute("recode.source.function.callee_identity_count", static_cast<std::int64_t>(identities.size()));
    span.attribute("recode.source.function.callee_returned_count", static_cast<std::int64_t>(result.size()));
    span.attribute("recode.source.function.callee_snapshot_batches", static_cast<std::int64_t>(query_batches));
    span.attribute("recode.source.function.cached_callee_signature_count",
                   static_cast<std::int64_t>(cached_signature_count));
    span.attribute("recode.source.function.cached_callee_signature_bytes",
                   static_cast<std::int64_t>(cached_signature_bytes));
    span.result(result.size() == identities.size() ? "refreshed" : "missing_callee_identity");
    return result;
}

[[nodiscard]] std::vector<source::GeneratedFunctionCalleeDependency>
BackendSourceRpcService::current_callee_source_dependencies(const core::FunctionSnapshot& function, std::shared_ptr<const core::contracts::IProjectQuery> project_query, std::span<const core::Address> decompiler_call_targets) const {
    if (!project_query && context_.project_state.facade)
        project_query = context_.project_state.facade->query();
    auto query = project_query ? project_query->pinned_snapshot() : nullptr;
    if (!query)
        return {};
    const ProjectSourceMaterializationQueryProvider project_provider{query};
    const auto callees = called_functions(function, {}, project_query, decompiler_call_targets);
    const auto header_paths = assigned_function_source_relative_paths(query, callees);
    std::vector<source::GeneratedFunctionCalleeDependency> result;
    result.reserve(callees.size());
    for (std::size_t index{}; index < callees.size(); ++index) {
        const auto& callee = callees[index];
        result.push_back({callee.key.entity.value(), callee.name, callee.namespace_name,
                          GeneratedSourceRepository::function_source_name(callee),
                          header_paths[index].generic_string()});
    }
    std::ranges::sort(result);
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

[[nodiscard]] std::vector<source::GeneratedFunctionCalleeDependency>
BackendSourceRpcService::current_callee_source_dependencies_from_identities(const core::FunctionSnapshot& function, std::shared_ptr<const core::contracts::IProjectQuery> project_query, std::span<const std::string> callee_identities) const {
    if (!project_query && context_.project_state.facade)
        project_query = context_.project_state.facade->query();
    auto query = project_query ? project_query->pinned_snapshot() : nullptr;
    if (!query)
        return {};
    auto callees = source_callee_function_snapshots_from_identities(function, query, callee_identities);
    const auto header_paths = assigned_function_source_relative_paths(query, callees);
    std::vector<source::GeneratedFunctionCalleeDependency> result;
    result.reserve(callees.size());
    for (std::size_t index{}; index < callees.size(); ++index) {
        const auto& callee = callees[index];
        result.push_back({callee.key.entity.value(), callee.name, callee.namespace_name,
                          GeneratedSourceRepository::function_source_name(callee),
                          header_paths[index].generic_string()});
    }
    std::ranges::sort(result);
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

[[nodiscard]] std::optional<std::vector<source::GeneratedFunctionCalleeDependency>>
BackendSourceRpcService::current_callee_source_dependencies_from_index(const core::FunctionSnapshot& function, std::shared_ptr<const core::contracts::IProjectQuery> project_query) const {
    const auto indexed_identities = source_callee_identities_from_index(function);
    if (!indexed_identities)
        return std::nullopt;
    return current_callee_source_dependencies_from_identities(
        function, std::move(project_query), *indexed_identities);
}

[[nodiscard]] std::vector<core::Address> BackendSourceRpcService::durable_pcode_call_targets(const JsonValue& envelope) {
    const auto* input = envelope.find("rpcBuildInput");
    const auto* operations = input != nullptr && input->is_object() ? input->find("pcodeOperations") : nullptr;
    if (operations == nullptr || !operations->is_array())
        return {};
    constexpr std::size_t maximum_targets{32'768U};
    std::set<core::Address> unique_targets;
    for (const auto& operation : operations->array()) {
        if (unique_targets.size() >= maximum_targets)
            break;
        if (!operation.is_object())
            continue;
        const auto* opcode = operation.find("opcode");
        if (opcode == nullptr || !opcode->is_string() ||
            (opcode->string() != "CALL" && opcode->string() != "CALLIND" && opcode->string() != "call" &&
             opcode->string() != "callind"))
            continue;
        const auto* space = operation.find("callTargetSpace");
        const auto* address = operation.find("callTargetAddress");
        if (space == nullptr || !space->is_string() || space->string().empty() || address == nullptr ||
            !address->is_string())
            continue;
        std::uint64_t offset{};
        const auto& text = address->string();
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), offset);
        if (error == std::errc{} && end == text.data() + text.size())
            unique_targets.emplace(core::Address{core::AddressSpaceId{space->string()}, offset});
    }
    return {unique_targets.begin(), unique_targets.end()};
}

[[nodiscard]] std::optional<std::pair<std::vector<core::Address>, std::vector<core::Address>>>
BackendSourceRpcService::durable_pcode_call_sites(const JsonValue& envelope) {
    const auto* input = envelope.find("rpcBuildInput");
    const auto* operations = input != nullptr && input->is_object() ? input->find("pcodeOperations") : nullptr;
    if (operations == nullptr || !operations->is_array())
        return std::nullopt;

    constexpr std::size_t maximum_call_sites{32'768U};
    std::set<core::Address> callsites;
    std::set<core::Address> indirect_callsites;
    for (const auto& operation : operations->array()) {
        if (!operation.is_object())
            return std::nullopt;
        const auto* opcode = operation.find("opcode");
        if (opcode == nullptr || !opcode->is_string())
            return std::nullopt;
        const auto& opcode_text = opcode->string();
        const bool indirect = opcode_text == "CALLIND" || opcode_text == "callind";
        if (!indirect && opcode_text != "CALL" && opcode_text != "call")
            continue;

        const auto* space = operation.find("addressSpace");
        const auto* address = operation.find("address");
        if (space == nullptr || !space->is_string() || space->string().empty() || address == nullptr ||
            !address->is_string())
            return std::nullopt;
        std::uint64_t offset{};
        const auto& text = address->string();
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), offset);
        if (error != std::errc{} || end != text.data() + text.size())
            return std::nullopt;

        const core::Address callsite{core::AddressSpaceId{space->string()}, offset};
        callsites.emplace(callsite);
        if (indirect)
            indirect_callsites.emplace(callsite);
        if (callsites.size() > maximum_call_sites || indirect_callsites.size() > maximum_call_sites)
            return std::nullopt;
    }
    return std::pair{
        std::vector<core::Address>{callsites.begin(), callsites.end()},
        std::vector<core::Address>{indirect_callsites.begin(), indirect_callsites.end()}};
}

[[nodiscard]] std::optional<std::vector<source::GeneratedFunctionCalleeDependency>>
BackendSourceRpcService::durable_callee_source_dependencies(const JsonValue& presentation) {
    const auto* dependencies = presentation.find("calleeDependencies");
    if (dependencies == nullptr)
        return std::nullopt;
    if (!dependencies->is_array())
        throw std::runtime_error("Generated artifact callee dependencies must be an array");
    std::vector<source::GeneratedFunctionCalleeDependency> result;
    result.reserve(dependencies->array().size());
    for (const auto& dependency : dependencies->array()) {
        if (!dependency.is_object())
            throw std::runtime_error("Generated artifact callee dependency must be an object");
        result.push_back({dependency.at("functionId").string(), dependency.at("name").string(),
                          dependency.at("namespaceName").string(), dependency.at("sourceName").string(),
                          dependency.at("headerPath").string()});
    }
    return result;
}

[[nodiscard]] core::Result<void> BackendSourceRpcService::publish_project_headers() {
    telemetry::Span span{"source.project_headers.publish", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    std::unique_lock state_lock{context_.state_mutex, std::defer_lock};
    while (!state_lock.try_lock()) {
        // A source read can hold the backend lock while it waits for this startup gate; let the publisher use
        // the stable open-project snapshot instead of waiting on the RPC that is waiting on the task queue.
        if (context_.queued_task_waiters.load(std::memory_order_acquire) != 0U)
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    const bool owns_state_lock = state_lock.owns_lock();
    if (!context_.project_state.facade) {
        const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                             "No project is open for initial source-header publication");
        span.fail(error, "project_unavailable");
        return std::unexpected(error);
    }
    try {
        const auto project_query = context_.project_state.facade->query();
        if (!project_query) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The current project query is unavailable");
            span.fail(error, "query_unavailable");
            return std::unexpected(error);
        }
        auto query = project_query->pinned_snapshot();
        if (!query) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The current project snapshot is unavailable");
            span.fail(error, "snapshot_unavailable");
            return std::unexpected(error);
        }
        const auto project_id = context_.project_state.descriptor.id;
        const auto project_root = context_.project_state.descriptor.rootPath;
        auto source_revision = source_version();
        // Metadata construction walks the full imported type/symbol catalog. Pin all project identity first,
        // then let interactive workspace/search RPCs acquire the backend state lock during that indexed scan.
        if (owns_state_lock)
            state_lock.unlock();
        const ProjectSourceMaterializationFileIndexProvider file_index_provider{
            context_.project_state.facade->source_materialization_file_index_provider()};
        if (file_index_provider.available()) {
            const auto file_index_summary = file_index_provider.source_file_index_summary();
            const auto latest_file_revision = file_index_provider.latest_source_file_project_revision();
            // Dependency-edge completeness is unrelated to whether the bytes and manifests were published; only
            // a pending physical publication makes the header reuse decision unsafe.
            if (file_index_summary && latest_file_revision && file_index_summary->pending_files == 0U) {
                const auto indexed_type_headers =
                    source::GeneratedHeaderManifest::reusable_generated_header_fingerprint_from_source_index(
                        std::filesystem::path{project_root}, project_id, *latest_file_revision,
                        target_pointer_size(), target_wchar_size());
                const auto indexed_global_count =
                    source::GeneratedHeaderManifest::reusable_global_header_manifest_from_source_index(
                        std::filesystem::path{project_root}, project_id, *latest_file_revision);
                if (indexed_type_headers && indexed_global_count) {
                    if (owns_state_lock) {
                        state_lock.lock();
                        if (context_.project_state.descriptor.id != project_id ||
                            context_.project_state.descriptor.rootPath != project_root ||
                            source_version() != source_revision) {
                            const auto diagnostic = core::Error::make(
                                core::DiagnosticCode::conflict,
                                "The active project changed while its source-file ledger was checked");
                            span.fail(diagnostic, "project_changed_during_source_index_reuse_check");
                            return std::unexpected(diagnostic);
                        }
                    }
                    {
                        const std::scoped_lock fingerprint_lock{
                            context_.source_state.generated_header_fingerprint_mutex};
                        context_.source_state.generated_header_fingerprint = *indexed_type_headers;
                    }
                    span.attribute("recode.source.headers.reused_existing", true);
                    span.attribute("recode.source.headers.reused_from_source_index", true);
                    span.attribute("recode.source.headers.source_index_latest_revision",
                                   static_cast<std::int64_t>(*latest_file_revision));
                    span.attribute("recode.source.headers.generated_header_fingerprint",
                                   static_cast<std::int64_t>(*indexed_type_headers & 0x7fffffffffffffffULL));
                    span.attribute("recode.source.headers.global_count",
                                   static_cast<std::int64_t>(*indexed_global_count));
                    span.result("reused_existing_headers_from_source_index");
                    return {};
                }
            }
        }
        const auto reusable_type_headers =
            source::GeneratedHeaderManifest::reusable_generated_header_fingerprint(std::filesystem::path{project_root}, project_id, source_revision,
                                             target_pointer_size(), target_wchar_size());
        const auto reusable_global_count =
            source::GeneratedHeaderManifest::reusable_global_header_manifest(std::filesystem::path{project_root}, project_id, source_revision);
        if (reusable_type_headers && reusable_global_count) {
            if (owns_state_lock) {
                state_lock.lock();
                if (context_.project_state.descriptor.id != project_id ||
                    context_.project_state.descriptor.rootPath != project_root ||
                    source_version() != source_revision) {
                    const auto diagnostic = core::Error::make(
                        core::DiagnosticCode::conflict,
                        "The active project changed while its generated-header inventory was being checked");
                    span.fail(diagnostic, "project_changed_during_header_reuse_check");
                    return std::unexpected(diagnostic);
                }
            }
            {
                const std::scoped_lock fingerprint_lock{context_.source_state.generated_header_fingerprint_mutex};
                context_.source_state.generated_header_fingerprint = *reusable_type_headers;
            }
            span.attribute("recode.source.headers.reused_existing", true);
            span.attribute("recode.source.headers.generated_header_fingerprint",
                           static_cast<std::int64_t>(*reusable_type_headers & 0x7fffffffffffffffULL));
            span.attribute("recode.source.headers.global_count", static_cast<std::int64_t>(*reusable_global_count));
            span.result("reused_existing_headers");
            return {};
        }
        span.attribute("recode.source.headers.reused_existing", false);
        span.attribute("recode.source.headers.type_headers_reused", reusable_type_headers.has_value());
        span.attribute("recode.source.headers.global_header_reused", reusable_global_count.has_value());
        const bool selective_global_repair = reusable_type_headers.has_value() && !reusable_global_count;
        const auto metadata =
            source_project_metadata(query, false, project_id, project_root, true, !selective_global_repair);
        const auto root = std::filesystem::path{project_root} / "recode";
        const recode::runtime::source_materialization::ProjectGeneratedArtifactProvider artifact_provider{
            project_root};

        // Reuse only a manifest produced by this renderer version and target ABI. If a previous process completed
        // file writes but did not persist that manifest, regenerate once because the existing bytes' layout policy
        // cannot be verified without reading every large generated header.
        const auto existing_tree_fingerprint = reusable_type_headers;

        // The type tree can remain current while grouped global headers are absent, stale, or were generated by
        // an older publisher that skipped imported data symbols. Repair the global files in that case; do not
        // touch the already-current type headers or walk unrelated functions/symbols.
        if (existing_tree_fingerprint && !reusable_global_count) {
            if (owns_state_lock) {
                state_lock.lock();
                if (context_.project_state.descriptor.id != project_id ||
                    context_.project_state.descriptor.rootPath != project_root ||
                    source_version() != source_revision) {
                    const auto diagnostic = core::Error::make(
                        core::DiagnosticCode::conflict,
                        "The active project changed while its generated global header was being repaired");
                    span.fail(diagnostic, "project_changed_during_global_header_repair");
                    return std::unexpected(diagnostic);
                }
            }
            std::unique_lock publication_lock{context_.source_publication_mutex};
            if (owns_state_lock)
                state_lock.unlock();
            auto globals = collect_generated_global_symbols();
            const auto global_aliases = merge_project_global_symbols(globals, *metadata);
            context_.source_state.repository.set_generated_global_symbols(globals);
            // Shared-cache in-memory SQLite cannot commit while this startup read snapshot is open. The
            // metadata above owns the bounded type/symbol rows needed by the renderer, so release the snapshot
            // and let each subsequent live-query lookup use its own short-lived reader.
            query.reset();
            const auto global_files =
                prepare_default_global_sources(globals, project_query, metadata, global_aliases);
            source_revision = source_version();
            std::set<std::string> active_global_paths;
            std::uint64_t global_file_bytes{};
            std::uint64_t global_definition_bytes{};
            std::size_t global_definition_file_count{};
            for (const auto& file : global_files) {
                active_global_paths.emplace(file.file.relative_path);
                if (file.materialized)
                    global_file_bytes += file.materialized->content.size();
                for (const auto& companion : file.companion_materialized) {
                    global_definition_bytes += companion.content.size();
                    ++global_definition_file_count;
                }
            }
            constexpr std::array<std::string_view, 1> global_extensions{".h"};
            const auto stale_globals = artifact_provider.remove_stale_files(
                "globals", global_extensions, active_global_paths, true);
            if (!stale_globals) {
                span.fail(stale_globals.error(), "global_header_repair_stale_cleanup");
                return std::unexpected(stale_globals.error());
            }
            for (const auto& file : global_files) {
                const auto parent = std::filesystem::path{file.file.relative_path}.parent_path().generic_string();
                if (!parent.empty()) {
                    const auto ensured = artifact_provider.ensure_directory(parent);
                    if (!ensured) {
                        span.fail(ensured.error(), "global_header_repair_directory");
                        return std::unexpected(ensured.error());
                    }
                }
                if (!file.materialized)
                    throw RpcError{-32001, "Global header repair omitted source dependencies for " +
                                               file.file.relative_path};
                publish_materialized_source_file(*file.materialized);
                for (const auto& companion : file.companion_materialized)
                    publish_materialized_source_file(companion);
            }
            const bool global_manifest_persisted =
                source::GeneratedHeaderManifest::persist_global_header_manifest(std::filesystem::path{project_root}, project_id, source_revision,
                                               globals.size() - global_aliases.size());
            const auto repaired_inventory = source::GeneratedHeaderManifest::generated_header_inventory_signature(root);
            const bool type_manifest_persisted =
                repaired_inventory &&
                source::GeneratedHeaderManifest::persist_generated_header_manifest(std::filesystem::path{project_root}, project_id, source_revision,
                                             *existing_tree_fingerprint, *repaired_inventory, target_pointer_size(),
                                             target_wchar_size());
            publication_lock.unlock();
            if (owns_state_lock) {
                state_lock.lock();
                if (context_.project_state.descriptor.id != project_id ||
                    context_.project_state.descriptor.rootPath != project_root ||
                    source_version() != source_revision) {
                    const auto diagnostic = core::Error::make(
                        core::DiagnosticCode::conflict,
                        "The active project changed while its generated global header was being published");
                    span.fail(diagnostic, "project_changed_during_global_header_repair_publish");
                    return std::unexpected(diagnostic);
                }
            }
            {
                const std::scoped_lock fingerprint_lock{context_.source_state.generated_header_fingerprint_mutex};
                context_.source_state.generated_header_fingerprint = *existing_tree_fingerprint;
            }
            span.attribute("recode.source.headers.global_count", static_cast<std::int64_t>(globals.size()));
            span.attribute("recode.source.headers.global_file_count",
                           static_cast<std::int64_t>(global_files.size()));
            span.attribute("recode.source.headers.global_file_bytes", static_cast<std::int64_t>(global_file_bytes));
            span.attribute("recode.source.headers.global_definition_file_count",
                           static_cast<std::int64_t>(global_definition_file_count));
            span.attribute("recode.source.headers.global_definition_bytes",
                           static_cast<std::int64_t>(global_definition_bytes));
            span.attribute("recode.source.headers.global_manifest_persisted", global_manifest_persisted);
            span.attribute("recode.source.headers.manifest_persisted", type_manifest_persisted);
            span.result("repaired_global_header_only");
            return {};
        }

        if (owns_state_lock) {
            state_lock.lock();
            if (context_.project_state.descriptor.id != project_id ||
                context_.project_state.descriptor.rootPath != project_root || source_version() != source_revision) {
                const auto diagnostic = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "The active project changed while source metadata was being prepared for header publication");
                span.fail(diagnostic, "project_changed_during_metadata_snapshot");
                return std::unexpected(diagnostic);
            }
        }
        // Preserve the normal state-lock -> publication-lock order for user mutations. A task publisher that
        // bypassed the state lock to satisfy an RPC waiting on its task still takes only the publication lock.
        std::unique_lock publication_lock{context_.source_publication_mutex};
        // Global shard assignment and header materialization can walk tens of thousands of imported symbols and
        // take minutes on a large migration. The project query and metadata are already pinned, and this path
        // already supports publishing without the state lock when an RPC waiter is present, so do not keep
        // interactive RPCs behind the full startup publication pass.
        if (owns_state_lock)
            state_lock.unlock();
        auto globals = collect_generated_global_symbols();
        const auto global_aliases = merge_project_global_symbols(globals, *metadata);
        context_.source_state.repository.set_generated_global_symbols(globals);
        // The new file assignments are SQLite writes. A pinned snapshot would retain shared-cache read locks,
        // so render through short-lived readers from the live query, then pin the committed layout below.
        query.reset();
        const auto global_files = prepare_default_global_sources(globals, project_query, metadata, global_aliases);
        source_revision = source_version();
        query = project_query->pinned_snapshot();
        if (!query)
            throw RpcError{-32001, "Unable to pin generated source layouts after global-shard assignment."};
        const ProjectSourceMaterializationQueryProvider project_provider{query};
        const auto current_type_revision =
            project_provider.project_model_family_revision(core::contracts::ProjectModelFamily::types);
        const auto current_symbol_revision =
            project_provider.project_model_family_revision(core::contracts::ProjectModelFamily::symbols);
        if (!current_type_revision || !current_symbol_revision ||
            *current_type_revision != metadata->type_family_revision ||
            *current_symbol_revision != metadata->symbol_family_revision)
            throw RpcError{-32001,
                           "Project type or symbol data changed while initial generated headers were being prepared."};
        auto text_context = generated_source_text_context(query, metadata, true, true);
        const auto type_dependency_plan = source::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(
            metadata->generated_source_files, metadata->data_types, text_context.type_source_paths_by_id);
        text_context.omitted_header_dependencies = type_dependency_plan.omitted_dependencies;

        // The immutable query and metadata snapshot now contain every input needed for publication. Release the
        // backend state lock before rendering/writing tens of thousands of imported headers, so workspace and
        // search RPCs can continue while startup decompilation waits behind this publication barrier.
        if (owns_state_lock && state_lock.owns_lock())
            state_lock.unlock();
        telemetry::Span type_render_span{"source.project_headers.render_generated_files",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                         "source"};
        type_render_span.attribute("recode.source.headers.input_file_count",
                                   static_cast<std::int64_t>(metadata->generated_source_files.size()));
        const auto type_render_started_at = std::chrono::steady_clock::now();
        std::size_t rendered_type_count{};
        std::size_t written_generated_file_count{};
        std::size_t scanned_generated_file_count{};
        std::uint64_t generated_file_bytes{};
        std::chrono::microseconds type_membership_selection_elapsed{};
        std::chrono::microseconds directory_prepare_elapsed{};
        std::chrono::microseconds type_render_elapsed{};
        std::chrono::microseconds type_write_elapsed{};
        constexpr std::size_t generated_file_progress_interval{8'192U};
        for (const auto& file : metadata->generated_source_files) {
                ++scanned_generated_file_count;
                const auto membership_selection_started_at = std::chrono::steady_clock::now();
                std::vector<core::DataTypeDescriptor> bound_types;
                bound_types.reserve(file.members.size());
                std::unordered_set<std::string_view> inserted_type_ids;
                inserted_type_ids.reserve(file.members.size());
                for (const auto& member : file.members) {
                    if (member.entity_kind != core::GeneratedSourceEntityKind::data_type ||
                        member.role != core::GeneratedSourceEntityRole::declaration)
                        continue;
                    const auto& type_id = member.entity_id;
                    const auto found = metadata->type_indices.find(type_id);
                    if (found == metadata->type_indices.end() || !inserted_type_ids.emplace(type_id).second)
                        continue;
                    const auto& descriptor = metadata->data_types[found->second];
                    if (descriptor.kind == core::DataTypeKind::pointer ||
                        descriptor.kind == core::DataTypeKind::array)
                        continue;
                    bound_types.push_back(descriptor);
                }
                type_membership_selection_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - membership_selection_started_at);
                const bool has_other_members = std::ranges::any_of(file.members, [](const auto& member) {
                    return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
                });
                if (bound_types.empty() && !has_other_members)
                    continue;
                const auto directory_started_at = std::chrono::steady_clock::now();
                const auto parent = std::filesystem::path{file.relative_path}.parent_path().generic_string();
                const auto ensured = parent.empty() ? core::Result<void>{}
                                                    : artifact_provider.ensure_directory(parent);
                directory_prepare_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - directory_started_at);
                if (!ensured) {
                    const auto diagnostic =
                        core::Error::make(core::DiagnosticCode::io_failure,
                                          "Unable to create a generated-source directory", ensured.error().message);
                    span.fail(diagnostic, "generated_source_directory");
                    return std::unexpected(diagnostic);
                }
                const auto type_render_started_at = std::chrono::steady_clock::now();
                core::SourceMaterializedFile materialized;
                static_cast<void>(materialize_generated_source_header_file(file, std::nullopt, {}, false,
                                                                  std::addressof(materialized), true,
                                                                  metadata.get(),
                                                                  std::addressof(type_dependency_plan.omitted_dependencies)));
                const auto& source_text = materialized.content;
                type_render_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - type_render_started_at);
                const auto type_write_started_at = std::chrono::steady_clock::now();
                publish_materialized_source_file(materialized);
                type_write_elapsed += std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - type_write_started_at);
                rendered_type_count += bound_types.size();
                ++written_generated_file_count;
                generated_file_bytes += source_text.size();
                if (scanned_generated_file_count % generated_file_progress_interval == 0U) {
                    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                                             std::chrono::steady_clock::now() - type_render_started_at)
                                             .count();
                    telemetry::log(
                        telemetry::Severity::info, "source", "Generated-source publication is progressing",
                        std::array{telemetry::Field{"recode.source.headers.scanned_file_count",
                                                    static_cast<std::int64_t>(scanned_generated_file_count)},
                                   telemetry::Field{"recode.source.headers.input_file_count",
                                                    static_cast<std::int64_t>(metadata->generated_source_files.size())},
                                   telemetry::Field{"recode.source.headers.written_file_count",
                                                    static_cast<std::int64_t>(written_generated_file_count)},
                                   telemetry::Field{"recode.source.headers.elapsed_ms", elapsed}});
                }
        }
        type_render_span.attribute("recode.source.headers.type_membership_selection_elapsed_us",
                                   type_membership_selection_elapsed.count());
        type_render_span.attribute("recode.source.headers.directory_prepare_elapsed_us",
                                   directory_prepare_elapsed.count());
        type_render_span.attribute("recode.source.headers.type_render_elapsed_us", type_render_elapsed.count());
        type_render_span.attribute("recode.source.headers.type_write_elapsed_us", type_write_elapsed.count());
        type_render_span.attribute("recode.source.headers.scanned_file_count",
                                   static_cast<std::int64_t>(scanned_generated_file_count));
        type_render_span.attribute("recode.source.headers.written_file_count",
                                   static_cast<std::int64_t>(written_generated_file_count));
        type_render_span.attribute("recode.source.headers.rendered_type_count",
                                   static_cast<std::int64_t>(rendered_type_count));
        type_render_span.attribute("recode.source.headers.output_bytes",
                                   static_cast<std::int64_t>(generated_file_bytes));
        type_render_span.result("published");

        std::set<std::string> active_global_paths;
        std::uint64_t global_file_bytes{};
        std::uint64_t global_definition_bytes{};
        std::size_t global_definition_file_count{};
        for (const auto& file : global_files) {
            active_global_paths.emplace(file.file.relative_path);
            if (file.materialized)
                global_file_bytes += file.materialized->content.size();
            for (const auto& companion : file.companion_materialized) {
                global_definition_bytes += companion.content.size();
                ++global_definition_file_count;
            }
        }
        constexpr std::array<std::string_view, 1> global_extensions{".h"};
        const auto stale_globals = artifact_provider.remove_stale_files(
            "globals", global_extensions, active_global_paths, true);
        if (!stale_globals)
            return std::unexpected(stale_globals.error());
        for (const auto& file : global_files) {
            const auto parent = std::filesystem::path{file.file.relative_path}.parent_path().generic_string();
            if (!parent.empty()) {
                const auto ensured = artifact_provider.ensure_directory(parent);
                if (!ensured)
                    return std::unexpected(ensured.error());
            }
            if (!file.materialized)
                throw RpcError{-32001, "Initial global-header publication omitted source dependencies for " +
                                           file.file.relative_path};
            publish_materialized_source_file(*file.materialized);
            for (const auto& companion : file.companion_materialized)
                publish_materialized_source_file(companion);
        }
        const bool global_manifest_persisted =
            source::GeneratedHeaderManifest::persist_global_header_manifest(std::filesystem::path{project_root}, project_id, source_revision,
                                           globals.size() - global_aliases.size());
        span.attribute("recode.source.headers.global_manifest_persisted", global_manifest_persisted);
        if (!global_manifest_persisted)
            telemetry::log(telemetry::Severity::warning, "source",
                           "Generated global-header currentness marker could not be persisted",
                           std::array{telemetry::Field{"recode.project.id", project_id}});
        const auto header_fingerprint = source::GeneratedHeaderManifest::generated_header_tree_fingerprint(
            root, project_id, source_revision, metadata->generated_source_files, metadata->data_types);
        const auto header_inventory =
            header_fingerprint ? source::GeneratedHeaderManifest::generated_header_inventory_signature(root) : std::nullopt;
        publication_lock.unlock();
        if (owns_state_lock) {
            state_lock.lock();
            if (context_.project_state.descriptor.id != project_id ||
                context_.project_state.descriptor.rootPath != project_root || source_version() != source_revision) {
                const auto diagnostic = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "The active project changed while initial generated headers were being published");
                span.fail(diagnostic, "project_changed_during_publication");
                return std::unexpected(diagnostic);
            }
        }
        if (header_fingerprint && header_inventory) {
            const std::scoped_lock fingerprint_lock{context_.source_state.generated_header_fingerprint_mutex};
            context_.source_state.generated_header_fingerprint = header_fingerprint;
            const bool persisted = source::GeneratedHeaderManifest::persist_generated_header_manifest(
                std::filesystem::path{project_root}, project_id, source_revision, *header_fingerprint,
                *header_inventory, target_pointer_size(), target_wchar_size());
            span.attribute("recode.source.headers.manifest_persisted", persisted);
            if (!persisted)
                telemetry::log(telemetry::Severity::warning, "source",
                               "Generated project-header inventory cache could not be persisted",
                               std::array{telemetry::Field{"recode.project.id", project_id}});
        } else {
            span.attribute("recode.source.headers.manifest_persisted", false);
        }
        span.attribute("recode.source.headers.type_count", static_cast<std::int64_t>(rendered_type_count));
        span.attribute("recode.source.headers.generated_file_count",
                       static_cast<std::int64_t>(written_generated_file_count));
        span.attribute("recode.source.headers.global_count", static_cast<std::int64_t>(globals.size()));
        span.attribute("recode.source.headers.global_file_count", static_cast<std::int64_t>(global_files.size()));
        span.attribute("recode.source.headers.generated_file_bytes", static_cast<std::int64_t>(generated_file_bytes));
        span.attribute("recode.source.headers.global_file_bytes", static_cast<std::int64_t>(global_file_bytes));
        span.attribute("recode.source.headers.global_definition_file_count",
                       static_cast<std::int64_t>(global_definition_file_count));
        span.attribute("recode.source.headers.global_definition_bytes",
                       static_cast<std::int64_t>(global_definition_bytes));
        telemetry::log(
            telemetry::Severity::info, "source", "Published initial global definition sources",
            std::array{telemetry::Field{"recode.source.headers.global_definition_file_count",
                                        static_cast<std::int64_t>(global_definition_file_count)},
                       telemetry::Field{"recode.source.headers.global_definition_bytes",
                                        static_cast<std::int64_t>(global_definition_bytes)},
                       telemetry::Field{"recode.project.id", project_id}});
        span.result("published_before_decompilation");
        return {};
    } catch (const std::exception& exception) {
        const auto error =
            core::Error::make(core::DiagnosticCode::io_failure,
                              "Unable to publish initial generated project headers", exception.what());
        span.fail(error, "exception");
        return std::unexpected(error);
    } catch (...) {
        const auto error = core::Error::make(core::DiagnosticCode::io_failure,
                                             "Unable to publish initial generated project headers",
                                             "The source-header publisher raised an unknown exception.");
        span.fail(error, "unknown_exception");
        return std::unexpected(error);
    }
}

[[nodiscard]] core::Result<void>
BackendSourceRpcService::prepare_project_header_layouts_for_queue(std::stop_token stop) {
    telemetry::Span span{"source.project_headers.queue_prepare", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    if (stop.stop_requested())
        return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                 "Project-header layout preparation was cancelled"));
    if (!context_.project_state.facade)
        return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                 "No project is open for shared-header layout preparation"));
    const auto facade = context_.project_state.facade;
    const auto project_id = context_.project_state.descriptor.id;
    const auto project_root = context_.project_state.descriptor.rootPath;
    const recode::runtime::source_materialization::ProjectGeneratedArtifactProvider artifact_provider{project_root};
    std::unique_lock publication_lock{context_.source_publication_mutex};
    const auto project_query = facade->query();
    if (!project_query)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The project query is unavailable for shared-header layout preparation"));
    const auto query = project_query->pinned_snapshot();
    if (!query)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The project snapshot is unavailable for shared-header layout preparation"));
    const ProjectSourceMaterializationQueryProvider query_provider{query};
    try {
        const auto metadata = source_project_metadata(query, false, project_id, project_root, true, true);
        auto globals = collect_generated_global_symbols();
        const auto global_aliases = merge_project_global_symbols(globals, *metadata);
        context_.source_state.repository.set_generated_global_symbols(globals);
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Project-header layout preparation was cancelled"));
        const auto layouts = prepare_default_global_sources(globals, project_query, metadata, global_aliases, false);
        span.attribute("recode.source.headers.queued.global_layout_count",
                       static_cast<std::int64_t>(layouts.size()));

        // Imported APIs remain ordinary external FunctionSnapshots. Register their declaration memberships in
        // one grouped generated header per Ghidra library namespace. The inventory is deliberately paged because
        // migrated projects can have hundreds of thousands of functions; this broad pass runs on the background
        // source-header queue, never on project open or an interactive function request.
        std::map<std::string, std::vector<core::GeneratedSourceFileMember>, std::less<>> imported_members_by_path;
        std::vector<recode::services::source_materialization::ImportedFunctionExport> imported_exports;
        constexpr std::size_t maximum_imported_function_members{65'536U};
        std::size_t imported_function_count{};
        std::optional<core::contracts::ProjectModelFunctionCursor> function_cursor;
        do {
            if (stop.stop_requested())
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "Imported library header layout preparation was cancelled"));
            const auto page_query = facade->query();
            const auto page_snapshot = page_query ? page_query->pinned_snapshot() : nullptr;
            if (!page_snapshot)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Unable to pin functions while preparing imported headers"));
            const core::contracts::ProjectModelFunctionCursorPageRequest request{
                .cursor = function_cursor,
                .limit = core::contracts::maximum_project_model_enumeration_page_size};
            const ProjectSourceMaterializationQueryProvider page_provider{page_snapshot};
            const auto function_page = page_provider.project_model_function_cursor_page(request);
            if (!function_page)
                return std::unexpected(function_page.error());
            if (const auto valid = core::contracts::validate_project_model_function_cursor_page(*function_page,
                                                                                                request);
                !valid)
                return std::unexpected(valid.error());
            for (const auto& function : function_page->functions) {
                if (!function.external)
                    continue;
                const auto library_path = source::GeneratedSourceRepository::imported_library_header_relative_path(
                    function);
                if (library_path.empty())
                    continue;
                auto& library_members = imported_members_by_path[library_path.generic_string()];
                library_members.push_back({core::GeneratedSourceEntityKind::function,
                                           function.key.entity.value(),
                                           core::GeneratedSourceEntityRole::declaration});
                imported_exports.push_back({function.namespace_name, function.name});
                if (++imported_function_count > maximum_imported_function_members)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Imported library header layout exceeds its 65,536-function working-set bound"));
            }
            function_cursor = function_page->next_cursor;
            if (!function_page->has_more)
                break;
        } while (function_cursor.has_value());

        // Materialize DEF inputs once during background layout preparation, using the same bounded DB inventory
        // that assigns imported declaration headers. The pure service owns formatting; runtime owns the project
        // path, filesystem publication, and the point in the lifecycle at which this one-time output is produced.
        const auto definition_files =
            recode::services::source_materialization::render_import_definition_files(imported_exports);
        if (!definition_files)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Unable to generate imported DLL definition files: " +
                                                         definition_files.error()));
        const auto ensured_library_directory = artifact_provider.ensure_directory("libs");
        if (!ensured_library_directory)
            return std::unexpected(ensured_library_directory.error());
        for (const auto& definition : *definition_files) {
            const auto published = artifact_provider.publish(definition.relative_path.generic_string(),
                                                              definition.content);
            if (!published)
                return std::unexpected(published.error());
        }

        if (!imported_members_by_path.empty()) {
            std::vector<core::GeneratedSourceFileMember> all_imported_members;
            all_imported_members.reserve(imported_function_count);
            for (const auto& [unused_path, members] : imported_members_by_path) {
                static_cast<void>(unused_path);
                all_imported_members.insert(all_imported_members.end(), members.begin(), members.end());
            }
            std::ranges::sort(all_imported_members);
            all_imported_members.erase(std::unique(all_imported_members.begin(), all_imported_members.end()),
                                       all_imported_members.end());
            std::set<core::GeneratedSourceFileMember> already_owned_members;
            constexpr std::size_t owner_batch_size =
                core::contracts::maximum_generated_source_member_owner_batch_size;
            for (std::size_t offset{}; offset < all_imported_members.size(); offset += owner_batch_size) {
                const auto current_query = facade->query();
                const auto current_snapshot = current_query ? current_query->pinned_snapshot() : nullptr;
                if (!current_snapshot)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Unable to query generated-source ownership for imported functions"));
                const auto count = std::min(owner_batch_size, all_imported_members.size() - offset);
                const ProjectSourceMaterializationQueryProvider current_provider{current_snapshot};
                const auto owners = current_provider.generated_source_member_owners(
                    std::span<const core::GeneratedSourceFileMember>{all_imported_members}.subspan(offset, count));
                if (!owners)
                    return std::unexpected(owners.error());
                for (const auto& owner : *owners)
                    already_owned_members.emplace(owner.member);
            }

            std::vector<std::string> library_paths;
            library_paths.reserve(imported_members_by_path.size());
            for (const auto& [path, unused_members] : imported_members_by_path) {
                static_cast<void>(unused_members);
                library_paths.push_back(path);
            }
            std::map<std::string, core::contracts::GeneratedSourceFileSummary, std::less<>> summaries_by_path;
            constexpr std::size_t path_batch_size =
                core::contracts::maximum_generated_source_file_path_lookup_count;
            for (std::size_t offset{}; offset < library_paths.size(); offset += path_batch_size) {
                const auto current_query = facade->query();
                const auto current_snapshot = current_query ? current_query->pinned_snapshot() : nullptr;
                if (!current_snapshot)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Unable to query generated library header paths"));
                const auto count = std::min(path_batch_size, library_paths.size() - offset);
                const ProjectSourceMaterializationQueryProvider current_provider{current_snapshot};
                const auto summaries = current_provider.generated_source_file_summaries_by_path(
                    std::span<const std::string>{library_paths}.subspan(offset, count));
                if (!summaries)
                    return std::unexpected(summaries.error());
                for (const auto& summary : *summaries)
                    summaries_by_path.emplace(summary.relative_path, summary);
            }

            std::vector<std::string> existing_file_ids;
            existing_file_ids.reserve(summaries_by_path.size());
            for (const auto& [unused_path, summary] : summaries_by_path) {
                static_cast<void>(unused_path);
                existing_file_ids.push_back(summary.id);
            }
            std::map<std::string, core::GeneratedSourceFile, std::less<>> existing_files_by_id;
            for (std::size_t offset{}; offset < existing_file_ids.size(); offset += path_batch_size) {
                const auto current_query = facade->query();
                const auto current_snapshot = current_query ? current_query->pinned_snapshot() : nullptr;
                if (!current_snapshot)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Unable to load existing generated library headers"));
                const auto count = std::min(path_batch_size, existing_file_ids.size() - offset);
                const ProjectSourceMaterializationQueryProvider current_provider{current_snapshot};
                const auto files = current_provider.generated_source_files_by_identity(
                    std::span<const std::string>{existing_file_ids}.subspan(offset, count));
                if (!files)
                    return std::unexpected(files.error());
                for (const auto& file : *files)
                    existing_files_by_id.emplace(file.id, file);
            }

            std::vector<core::GeneratedSourceFile> pending_upserts;
            pending_upserts.reserve(imported_members_by_path.size());
            for (auto& [path, members] : imported_members_by_path) {
                const auto summary = summaries_by_path.find(path);
                core::GeneratedSourceFile file;
                if (summary != summaries_by_path.end()) {
                    const auto existing = existing_files_by_id.find(summary->second.id);
                    if (existing == existing_files_by_id.end())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::projection_failure,
                            "Generated library-header path points to a missing source file"));
                    file = existing->second;
                    if (file.kind != core::GeneratedSourceFileKind::header)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::invalid_argument,
                            "A generated library-header path is already assigned to an implementation"));
                } else {
                    file.id = "generated-source:" + path;
                    file.relative_path = path;
                    file.kind = core::GeneratedSourceFileKind::header;
                }
                file.group_by_namespace = true;
                for (const auto& member : members) {
                    if (already_owned_members.contains(member))
                        continue;
                    if (!std::ranges::contains(file.members, member))
                        file.members.push_back(member);
                }
                if (file.members.empty())
                    continue;
                std::ranges::sort(file.members);
                if (const auto invalid = core::validate_generated_source_file(file))
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, *invalid));
                pending_upserts.push_back(std::move(file));
            }
            constexpr std::size_t layout_mutation_batch_size{64U};
            for (std::size_t offset{}; offset < pending_upserts.size(); offset += layout_mutation_batch_size) {
                const auto current_query = facade->query();
                if (!current_query)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Unable to query the active project before imported-header layout mutation"));
                const ProjectSourceMaterializationQueryProvider current_provider{current_query};
                const auto count = std::min(layout_mutation_batch_size, pending_upserts.size() - offset);
                std::vector<core::GeneratedSourceFile> batch;
                batch.reserve(count);
                for (std::size_t index{}; index < count; ++index)
                    batch.push_back(std::move(pending_upserts[offset + index]));
                const auto updated = facade->mutate_generated_source_files(
                    std::move(batch), {}, current_provider.current_revision(), false);
                if (!updated)
                    return std::unexpected(updated.error());
            }
        }
        span.attribute("recode.source.headers.queued.imported_function_count",
                       static_cast<std::int64_t>(imported_function_count));
        const auto refreshed = facade->query()->pinned_snapshot();
        if (!refreshed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Unable to refresh the project snapshot after global layout setup"));
        const auto refreshed_metadata = source_project_metadata(refreshed, false, project_id, project_root, true,
                                                                 true);
        if (!refreshed_metadata)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Unable to refresh generated-source metadata after layout setup"));
        span.attribute("recode.source.headers.queued.type_file_count",
                       static_cast<std::int64_t>(refreshed_metadata->generated_source_files.size()));
        span.result("layouts_ready_for_file_tasks");
        return {};
    } catch (const RpcError& error) {
        const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                  "Unable to prepare shared project-header layouts", error.what());
        span.fail(diagnostic, "layout_preparation");
        return std::unexpected(diagnostic);
    } catch (const std::exception& error) {
        const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                  "Unable to prepare shared project-header layouts", error.what());
        span.fail(diagnostic, "layout_preparation");
        return std::unexpected(diagnostic);
    }
}

[[nodiscard]] core::Result<void>
BackendSourceRpcService::finalize_queued_project_headers(std::uint64_t expected_project_revision) {
    telemetry::Span span{"source.project_headers.queue_finalize", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.project.revision", static_cast<std::int64_t>(expected_project_revision));
    if (!context_.project_state.facade)
        return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                 "No project is open to finalize queued shared headers"));
    const auto facade = context_.project_state.facade;
    const auto project_id = context_.project_state.descriptor.id;
    const auto project_root = std::filesystem::path{context_.project_state.descriptor.rootPath};
    const recode::runtime::source_materialization::ProjectGeneratedArtifactProvider artifact_provider{project_root};
    std::unique_lock publication_lock{context_.source_publication_mutex};
    const auto expected_source_version = source_version();
    try {
        const auto query = facade->query()->pinned_snapshot();
        const ProjectSourceMaterializationQueryProvider query_provider{query};
        if (!query || query_provider.current_revision().value != expected_project_revision)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "The project changed before queued shared-header generation could be finalized"));
        const auto metadata = source_project_metadata(query, false, project_id, project_root.generic_string(), true,
                                                      true);
        const auto generated_root = project_root / "recode";
        std::size_t imported_library_header_count{};
        std::optional<std::string> after_library_header_path;
        do {
            const auto library_page = query_provider.generated_source_file_page(
                {.path_prefix = "libs/", .after_path = after_library_header_path, .limit = 100U,
                 .kind = core::GeneratedSourceFileKind::header});
            if (!library_page)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Unable to enumerate imported DLL declaration headers: " + library_page.error().message));
            std::vector<std::string> library_file_ids;
            library_file_ids.reserve(library_page->files.size());
            for (const auto& summary : library_page->files)
                library_file_ids.push_back(summary.id);
            if (!library_file_ids.empty()) {
                const auto library_files = query_provider.generated_source_files_by_identity(library_file_ids);
                if (!library_files)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Unable to read imported DLL declaration headers: " + library_files.error().message));
                for (const auto& generated_file : *library_files) {
                    // Imported APIs have canonical signatures in the database but no local implementation artifact.
                    // Render declarations directly from those snapshots before users request recovered function bodies.
                    static_cast<void>(publish_generated_source_header_file_layout(generated_file));
                    ++imported_library_header_count;
                }
            }
            after_library_header_path = library_page->next_after_path;
        } while (after_library_header_path.has_value());
        span.attribute("recode.source.headers.imported_library_header_count",
                       static_cast<std::int64_t>(imported_library_header_count));
        const auto header_fingerprint = source::GeneratedHeaderManifest::generated_header_tree_fingerprint(
            generated_root, project_id, expected_source_version, metadata->generated_source_files,
            metadata->data_types);
        if (!header_fingerprint)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure,
                "Queued shared-header generation did not produce every current type header"));
        const auto header_inventory = source::GeneratedHeaderManifest::generated_header_inventory_signature(generated_root);
        if (!header_inventory)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure,
                "Unable to inspect the queued generated-header inventory"));
        auto globals = collect_generated_global_symbols();
        const auto global_aliases = merge_project_global_symbols(globals, *metadata);
        if (query_provider.current_revision().value != expected_project_revision ||
            source_version() != expected_source_version)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "The project changed while queued shared-header manifests were being prepared"));
        const bool type_manifest_persisted = source::GeneratedHeaderManifest::persist_generated_header_manifest(
            project_root, project_id, expected_source_version, *header_fingerprint, *header_inventory,
            target_pointer_size(), target_wchar_size());
        const bool global_manifest_persisted = source::GeneratedHeaderManifest::persist_global_header_manifest(
            project_root, project_id, expected_source_version,
            globals.size() >= global_aliases.size() ? globals.size() - global_aliases.size() : 0U);
        if (!type_manifest_persisted || !global_manifest_persisted)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure,
                "Unable to persist currentness manifests for queued shared project headers"));
        {
            const std::scoped_lock fingerprint_lock{context_.source_state.generated_header_fingerprint_mutex};
            context_.source_state.generated_header_fingerprint = *header_fingerprint;
        }
        span.attribute("recode.source.headers.queued.type_count",
                       static_cast<std::int64_t>(metadata->data_types.size()));
        span.attribute("recode.source.headers.queued.file_count",
                       static_cast<std::int64_t>(header_inventory->file_count));
        span.result("manifests_persisted");
        return {};
    } catch (const RpcError& error) {
        const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                  "Unable to finalize queued shared project headers", error.what());
        span.fail(diagnostic, "manifest_finalization");
        return std::unexpected(diagnostic);
    } catch (const std::exception& error) {
        const auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                  "Unable to finalize queued shared project headers", error.what());
        span.fail(diagnostic, "manifest_finalization");
        return std::unexpected(diagnostic);
    }
}

} // namespace recode::runtime::rpc::service
