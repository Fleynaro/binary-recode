module recode.runtime.rpc.service.backend_source_rpc;

import std;

namespace recode::runtime::rpc::service {

[[nodiscard]] SourceResolutionService BackendSourceRpcService::source_resolution_service() {
    const auto live_query = type_lookup_query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    const auto metadata = cached_source_project_metadata(query);
    const auto find_type = [metadata](std::string_view id) -> const core::DataTypeDescriptor* {
        if (!metadata)
            return nullptr;
        const auto found = metadata->type_indices.find(id);
        return found == metadata->type_indices.end() ? nullptr
                                                     : std::addressof(metadata->data_types[found->second]);
    };
    return SourceResolutionService{SourceResolutionContext{
        // A type edit can advance canonical descriptors before Listing replaces its request-pinned query.
        .query = query,
        .find_type = find_type,
        .functions = context_.query_state.functions,
        .project_root = context_.project_state.descriptor.rootPath,
        .function_layout_count = context_.query_state.project_function_count,
        .parse_address = [this](std::string_view address) { return context_.parse_address(address); },
        .address_string = [this](const core::Address& address) { return context_.address_string(address); },
        .generated_function_artifact = [this](const core::FunctionSnapshot& function)
            -> source::GeneratedArtifactHandle { return generated_function_artifact(function); },
        .source_map =
            [this, query](const JsonValue& params,
                          std::optional<std::pair<std::uint32_t, std::uint32_t>> cursor_position) {
                return source_map(params, query, {}, cursor_position);
            },
        .type_wire_kind = [](core::DataTypeKind kind) { return type_wire_kind(kind); },
    }};
}

[[nodiscard]] std::optional<core::FunctionSignature>
BackendSourceRpcService::function_signature_for_source(
    const core::FunctionSnapshot& function, std::string_view source,
    std::shared_ptr<const core::contracts::IProjectQuery> project_query, const SourceProjectMetadata* metadata,
    bool prefer_source_signature, bool has_hidden_return_parameter, std::string* declaration_name,
    bool* declaration_has_c_linkage) const {
    if (declaration_name != nullptr)
        declaration_name->clear();
    if (declaration_has_c_linkage != nullptr)
        *declaration_has_c_linkage = false;
    const auto signature_has_weak_origin = [](const core::FunctionSignature& signature) {
        // Persisted source priority treats only user and imported/PDB signatures as authoritative. Any other
        // origin, including archive snapshots, can be a stale or partial prototype and may be repaired from the
        // generated native declaration when that declaration is available.
        return signature.source != "user" && signature.source != "pdb" && signature.source != "imported";
    };
    const bool may_recover_from_native_source =
        function.signature && !prefer_source_signature && signature_has_weak_origin(*function.signature);
    if (function.signature && !prefer_source_signature && !may_recover_from_native_source)
        return function.signature;
    if (const auto preserved =
            context_.source_state.local_type_signature_overrides.find(function.key.entity.value());
        preserved != context_.source_state.local_type_signature_overrides.end() && !prefer_source_signature) {
        auto signature = preserved->second;
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            const auto symbol_id = function.key.entity.value() + ".parameter." + std::to_string(index);
            if (const auto rename = context_.source_state.variable_renames.find(symbol_id);
                rename != context_.source_state.variable_renames.end())
                signature.parameters[index].name = rename->second.second;
        }
        return signature;
    }
    if (!context_.project_state.facade || source.empty())
        return function.signature;

    const auto emitted_function_name = TypeRendering::source_function_declaration_name(
        function.name, function.namespace_name, function.signature && function.signature->this_call);
    std::shared_ptr<const core::contracts::IProjectQuery> fallback_type_query;
    bool pinned_type_query{};
    const auto type_query = [&]() -> const core::contracts::IProjectQuery* {
        if (!pinned_type_query) {
            const auto live_query = project_query ? project_query : context_.project_state.facade->query();
            fallback_type_query = live_query ? live_query->pinned_snapshot() : nullptr;
            pinned_type_query = true;
        }
        return fallback_type_query.get();
    };
    const auto resolve_project_type_spelling = [metadata, &type_query](
                                                    std::string_view spelling)
        -> std::optional<core::DataTypeId> {
        if (metadata != nullptr) {
            const auto found = metadata->type_ids_by_source_spelling.find(std::string{spelling});
            if (found != metadata->type_ids_by_source_spelling.end())
                return core::DataTypeId{found->second};
        }
        // The artifact builder supplies a file-local metadata cache. A miss still needs the same indexed
        // type-name lookup used when the function editor recovers a signature without that cache.
        const auto* query = type_query();
        if (query == nullptr)
            return std::nullopt;
        const auto separator = spelling.rfind("::");
        const auto name_space = separator == std::string_view::npos ? std::string_view{}
                                                                    : spelling.substr(0U, separator);
        const auto name = separator == std::string_view::npos ? spelling : spelling.substr(separator + 2U);
        const auto exact = query->data_type_by_name(name_space, name);
        if (exact && *exact)
            return core::DataTypeId{(**exact).id};
        if (name_space.empty()) {
            // Generated C can omit an archive namespace only when the project name index resolves it uniquely.
            const auto unqualified = query->data_type_by_unqualified_name(name);
            if (unqualified && *unqualified)
                return core::DataTypeId{(**unqualified).id};
        }
        return std::nullopt;
    };
    const auto project_type_identity_exists = [metadata, &type_query](std::string_view identity) {
        if (metadata != nullptr && metadata->type_indices.contains(std::string{identity}))
            return true;
        const auto* query = type_query();
        return query != nullptr && query->data_type(identity).has_value();
    };
    const auto has_usable_archived_source_type = [metadata, &type_query](const core::DataTypeId& identity) {
        if (!identity)
            return false;
        if (metadata != nullptr) {
            const auto found = metadata->type_indices.find(identity.value());
            if (found != metadata->type_indices.end()) {
                const auto& descriptor = metadata->data_types[found->second];
                return descriptor.kind != core::DataTypeKind::unknown ||
                       TypeRendering::has_intrinsic_source_spelling(descriptor);
            }
        }
        const auto* query = type_query();
        if (query == nullptr)
            return false;
        const auto type = query->data_type(identity.value());
        return type && (type->kind != core::DataTypeKind::unknown ||
                        TypeRendering::has_intrinsic_source_spelling(*type));
    };
    const auto recovered = context_.materialization_service->recover_function_signature(
        core::SourceMaterializationFunctionSignatureRecoveryRequest{
            .source = source,
            .function_name = emitted_function_name,
            .resolve_project_type_spelling = resolve_project_type_spelling,
            .project_type_identity_exists = project_type_identity_exists,
        });
    if (!recovered)
        throw RpcError{-32000, "Unable to recover generated function signature: " + recovered.error().message};
    if (!recovered->has_value())
        return function.signature;

    if (declaration_name != nullptr)
        *declaration_name = recovered->value().declaration_name;
    if (declaration_has_c_linkage != nullptr)
        *declaration_has_c_linkage = recovered->value().c_linkage;

    auto recovered_signature = std::move(recovered->value().signature);
    if (may_recover_from_native_source && function.signature) {
        const auto& previous = *function.signature;
        recovered_signature.comment = previous.comment;
        recovered_signature.no_return = recovered_signature.no_return || previous.no_return;
        recovered_signature.variadic = recovered_signature.variadic || previous.variadic;
        recovered_signature.inline_hint = recovered_signature.inline_hint || previous.inline_hint;
        recovered_signature.this_call = recovered_signature.this_call || previous.this_call;
        if (recovered_signature.return_storage.empty())
            recovered_signature.return_storage = previous.return_storage;
        if (recovered_signature.calling_convention.name.empty())
            recovered_signature.calling_convention = previous.calling_convention;
        recovered_signature.source = previous.source;
        std::size_t source_parameter_offset = has_hidden_return_parameter ? 1U : 0U;
        if (!has_hidden_return_parameter && !recovered_signature.parameters.empty() &&
            (recovered_signature.parameters.front().name == "__return_storage_ptr__" ||
             recovered_signature.parameters.front().name == "rethidden"))
            source_parameter_offset = 1U;
        auto calling_convention = previous.calling_convention.name;
        std::ranges::transform(calling_convention, calling_convention.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        const bool has_this_calling_convention =
            previous.this_call || calling_convention == "__thiscall" || calling_convention == "thiscall";
        if (has_this_calling_convention && source_parameter_offset < recovered_signature.parameters.size() &&
            recovered_signature.parameters.size() - source_parameter_offset > previous.parameters.size())
            ++source_parameter_offset;

        std::size_t previous_parameter_index{};
        for (std::size_t source_parameter_index = source_parameter_offset;
             source_parameter_index < recovered_signature.parameters.size() &&
             previous_parameter_index < previous.parameters.size();
             ++source_parameter_index, ++previous_parameter_index) {
            auto& recovered_parameter = recovered_signature.parameters[source_parameter_index];
            const auto& previous_parameter = previous.parameters[previous_parameter_index];
            recovered_parameter.id = previous_parameter.id;
            recovered_parameter.comment = previous_parameter.comment;
            recovered_parameter.storage = previous_parameter.storage;
            // Native C declarations can erase an aggregate pointer's precise receiver type to a base pointer.
            // Preserve an archived parameter type when it has a usable source spelling. Some ABI intrinsics
            // (for example wchar_t) are stored as unknown GZF descriptors, yet carry a more precise C++ type
            // than the width-only integer emitted by the native decompiler.
            if (has_usable_archived_source_type(previous_parameter.type))
                recovered_parameter.type = previous_parameter.type;
        }
        // Native C output can omit trailing ABI parameters that the body never reads. Keep those parameters from the
        // persisted weak signature instead of silently publishing a shorter C++ prototype; callers still pass them,
        // and Ghidra's function signature remains the best available evidence for their type and ABI slot.
        const auto recovered_explicit_parameter_count = recovered_signature.parameters.size() -
            std::min(source_parameter_offset, recovered_signature.parameters.size());
        if (recovered_explicit_parameter_count < previous.parameters.size())
            recovered_signature.parameters.insert(recovered_signature.parameters.end(),
                                                  previous.parameters.begin() + static_cast<std::ptrdiff_t>(
                                                      recovered_explicit_parameter_count),
                                                  previous.parameters.end());
    }
    return recovered_signature;
}

[[nodiscard]] std::optional<std::string_view>
BackendSourceRpcService::durable_source_for_signature_recovery(const JsonValue& envelope) noexcept {
    if (!envelope.is_object())
        return std::nullopt;
    if (const auto* presentation = envelope.find("rpcArtifact");
        presentation != nullptr && presentation->is_object()) {
        const auto* source = presentation->find("source");
        if (source != nullptr && source->is_string() && !source->string().empty())
            return source->string();
    }
    // Native task artifacts always retain the decompiler C body at the envelope root. Generated RPC source is
    // published to files separately, so older/current durable rows may have no nested rpcArtifact at all.
    const auto* native_source = envelope.find("source");
    if (native_source != nullptr && native_source->is_string() && !native_source->string().empty())
        return native_source->string();
    return std::nullopt;
}

[[nodiscard]] bool BackendSourceRpcService::signature_artifact_precedes_run_watermark(std::uint64_t source_run_id, std::uint64_t exclusive_ceiling) noexcept {
    return exclusive_ceiling == 0U || source_run_id < exclusive_ceiling;
}

[[nodiscard]] std::optional<core::FunctionSignature>
BackendSourceRpcService::recoverable_function_signature(const core::FunctionSnapshot& function, std::shared_ptr<const core::contracts::IProjectQuery> project_query, bool allow_source_reconstruction, bool retain_recovered_signature, std::uint64_t artifact_source_run_id_exclusive_ceiling, bool reuse_native_abi_during_refresh) const {
    if (function.signature)
        return function.signature;
    const auto function_id = function.key.entity.value();
    const auto current_source_version = source_version();
    {
        const std::scoped_lock cache_lock{recovered_function_signatures_mutex_};
        if (const auto cached = context_.source_state.recovered_function_signatures.find(function_id);
            cached != context_.source_state.recovered_function_signatures.end() &&
             (!reuse_native_abi_during_refresh || cached->second.signature.has_value()) &&
            cached->second.source_version == current_source_version &&
            (artifact_source_run_id_exclusive_ceiling == 0U ||
             (cached->second.durable_artifact_source &&
              signature_artifact_precedes_run_watermark(cached->second.source_task_run_id,
                                                        artifact_source_run_id_exclusive_ceiling))))
            return cached->second.signature;
    }
    if (context_.project_state.facade) {
        // An inferred local-type lock is a session edit to the ABI input and must outrank older durable metadata.
        if (const auto override = context_.source_state.local_type_signature_overrides.find(function_id);
            override != context_.source_state.local_type_signature_overrides.end())
            return override->second;
        const auto prototype_revision = reuse_native_abi_during_refresh && project_query
                                            ? std::optional{project_query->current_revision()}
                                            : std::nullopt;
        const auto durable = context_.project_state.facade->durable_artifact(function_id, prototype_revision);
        if (!durable)
            throw RpcError{-32000, durable.error().message};
        if (durable->has_value() && signature_artifact_precedes_run_watermark(
                                        durable->value().run_id, artifact_source_run_id_exclusive_ceiling)) {
            JsonValue envelope;
            try {
                envelope = JsonValue::parse(durable->value().artifact_json);
            } catch (const std::exception&) {
                throw RpcError{-32000, "Durable function artifact is malformed while recovering its prototype"};
            }
            auto signature = signature_from_durable_artifact(durable->value(), envelope);
            if (signature) {
                if (retain_recovered_signature) {
                    const std::scoped_lock cache_lock{recovered_function_signatures_mutex_};
                    context_.source_state.recovered_function_signatures.insert_or_assign(
                        function_id, BackendSourceState::CachedFunctionSignature{current_source_version, signature,
                                                                                 durable->value().run_id, true});
                }
                return signature;
            }
            // A durable native artifact retains its original C source even before an RPC presentation exists.
            // Recover its prototype with indexed type-name lookups; this bounded read does not enqueue or
            // decompile the callee and therefore remains safe on a call-site query path.
            if (const auto source = durable_source_for_signature_recovery(envelope)) {
                auto live_query = project_query ? project_query : context_.project_state.facade->query();
                const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
                signature = function_signature_for_source(function, *source, query);
                if (signature) {
                    if (retain_recovered_signature) {
                        const std::scoped_lock cache_lock{recovered_function_signatures_mutex_};
                        context_.source_state.recovered_function_signatures.insert_or_assign(
                            function_id, BackendSourceState::CachedFunctionSignature{
                                             current_source_version, signature, durable->value().run_id, true});
                    }
                    return signature;
                }
            }
            // Durable rows can have complete generated C but no inferred-prototype payload. Continue through the
            // artifact parser so an absent optional column does not hide an ABI that the stored source still shows.
        }
    }
    if (!allow_source_reconstruction) {
        // function/get is an interactive metadata read. It may report a prototype already stored by analysis or
        // a completed durable decompilation, but it must not reconstruct one by walking every project type.
        return std::nullopt;
    }
    // The artifact builder owns source-generation decompilation and stores its output in the bounded LRU. Metadata
    // can then reuse that same source immediately, while this smaller map retains the ABI after artifact eviction.
    const auto artifact = generated_function_artifact(function, nullptr, nullptr, project_query);
    std::optional<core::FunctionSignature> signature;
    if (artifact) {
        const auto live_query = project_query                   ? std::move(project_query)
                                : context_.project_state.facade ? context_.project_state.facade->query()
                                                                : nullptr;
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        signature = artifact->signature ? artifact->signature
                                        : function_signature_for_source(function, artifact->source, query);
    }
    if (retain_recovered_signature) {
        const std::scoped_lock cache_lock{recovered_function_signatures_mutex_};
        context_.source_state.recovered_function_signatures.insert_or_assign(
            function_id, BackendSourceState::CachedFunctionSignature{current_source_version, signature, 0U, false});
    }
    return signature;
}

[[nodiscard]] std::optional<core::FunctionSignature>
BackendSourceRpcService::signature_from_durable_artifact(const decompilation_index::FunctionArtifactEnvelope& artifact, const JsonValue& envelope) {
    if (const auto signature = parse_durable_signature(artifact.inferred_prototype_json); signature)
        return signature;
    const auto* recovered_signature = envelope.find("recoveredSignature");
    if (recovered_signature == nullptr || recovered_signature->is_null())
        return std::nullopt;
    if (!recovered_signature->is_object())
        throw RpcError{-32000, "Durable recovered signature must be a JSON object"};
    return parse_durable_signature(recovered_signature->stringify());
}

[[nodiscard]] std::optional<core::FunctionSignature> BackendSourceRpcService::parse_durable_signature(std::string_view serialized) {
    if (serialized.empty())
        return std::nullopt;
    JsonValue document;
    try {
        document = JsonValue::parse(serialized);
    } catch (const std::exception&) {
        throw RpcError{-32000, "Durable inferred prototype JSON is malformed"};
    }
    if (!document.is_object())
        throw RpcError{-32000, "Durable inferred prototype must be a JSON object"};
    const auto* return_type = document.find("returnType");
    const auto* convention = document.find("callingConvention");
    const auto* parameters = document.find("parameters");
    if (return_type == nullptr || !return_type->is_string() || convention == nullptr || !convention->is_string() ||
        parameters == nullptr || !parameters->is_array())
        throw RpcError{-32000, "Durable inferred prototype is missing required signature fields"};
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{return_type->string()};
    signature.calling_convention.name = convention->string();
    const auto read_boolean = [&](std::string_view key) {
        const auto* value = document.find(key);
        if (value == nullptr || !value->is_boolean())
            throw RpcError{-32000, "Durable inferred prototype contains an invalid " + std::string{key}};
        return value->boolean();
    };
    signature.no_return = read_boolean("noReturn");
    signature.variadic = read_boolean("variadic");
    signature.inline_hint = read_boolean("inline");
    signature.this_call = read_boolean("thisCall");
    if (const auto* source = document.find("source"); source != nullptr && source->is_string())
        signature.source = source->string();
    for (const auto& value : parameters->array()) {
        if (!value.is_object())
            throw RpcError{-32000, "Durable inferred prototype contains a non-object parameter"};
        const auto* id = value.find("id");
        const auto* name = value.find("name");
        const auto* type = value.find("type");
        const auto* ordinal = value.find("ordinal");
        const auto* indirect = value.find("indirect");
        if (id == nullptr || !id->is_string() || name == nullptr || !name->is_string() || type == nullptr ||
            !type->is_string() || ordinal == nullptr || !ordinal->is_integer() || indirect == nullptr ||
            !indirect->is_boolean() || ordinal->integer() < 0 ||
            ordinal->integer() > std::numeric_limits<std::uint32_t>::max())
            throw RpcError{-32000, "Durable inferred prototype contains an invalid parameter"};
        core::FunctionParameter parameter;
        parameter.id = id->string();
        parameter.name = name->string();
        parameter.type = core::DataTypeId{type->string()};
        parameter.ordinal = static_cast<std::uint32_t>(ordinal->integer());
        parameter.indirect = indirect->boolean();
        signature.parameters.push_back(std::move(parameter));
    }
    return signature;
}

[[nodiscard]] std::pair<std::uint32_t, std::uint32_t> BackendSourceRpcService::source_position(std::string_view source, std::size_t offset) {
    const auto bounded_offset = std::min(offset, source.size());
    const auto line_start = source.rfind('\n', bounded_offset);
    const auto line = static_cast<std::uint32_t>(std::count(source.begin(), source.begin() + bounded_offset, '\n'));
    const auto character = bounded_offset - (line_start == std::string_view::npos ? 0U : line_start + 1U);
    return {line, static_cast<std::uint32_t>(character)};
}

[[nodiscard]] JsonValue BackendSourceRpcService::refresh_source_entity(const JsonValue& params) {
    const auto entity_id = required_string(params, "entityId");
    const auto* ensure_only_value = params.find("ensureOnly");
    if (ensure_only_value != nullptr && !ensure_only_value->is_boolean())
        throw RpcError{-32602, "ensureOnly must be a boolean"};
    const bool ensure_only = ensure_only_value != nullptr && ensure_only_value->boolean();
    const auto facade = context_.project_state.facade;
    const auto query = facade ? facade->query() : nullptr;
    const auto snapshot = query ? query->pinned_snapshot() : nullptr;
    if (!snapshot)
        return source_mutation(params, "refresh");
    if (!context_.project_state.facade || !context_.project_state.analyzed)
        throw RpcError{-32001, "Analyze the project before generating function source."};

    // The interactive workspace retains only a bounded function page. Resolve a selected identity directly from
    // the indexed project query so listing navigation works even when source/tree deliberately deferred its
    // project-wide function inventory.
    const auto selected = snapshot->function_by_identity(entity_id);
    if (!selected)
        throw RpcError{-32001, "Selected function could not be resolved: " + selected.error().message};
    if (!selected->has_value())
        return source_mutation(params, "refresh");
    const auto& function = selected->value();
    if (function.external)
        throw RpcError{-32001, "External functions cannot be queued for local decompilation."};
    if (!source::is_function_source_candidate(function))
        throw RpcError{-32001, "Selected function has no body range to decompile."};

    telemetry::Span span{"source.function.refresh.enqueue", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.source.materialization.scope", "single_function");
    span.attribute("recode.function.external", false);
    span.attribute("recode.function.body_range_count", static_cast<std::int64_t>(function.body.ranges().size()));
    const auto source_relative =
        assigned_function_source_relative_path(snapshot, function, core::GeneratedSourceEntityRole::definition);
    const auto header_relative =
        assigned_function_source_relative_path(snapshot, function, core::GeneratedSourceEntityRole::declaration);
    span.attribute("recode.source.materialization.file_count",
                   static_cast<std::int64_t>(header_relative.empty() ? 1 : 2));
    if (ensure_only) {
        const auto source_path =
            std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / source_relative;
        std::error_code status_error;
        const auto header_path =
            std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" / header_relative;
        const bool source_exists = std::filesystem::is_regular_file(source_path, status_error);
        // A missing selected artifact is the expected case; Windows may report it through the error code.
        if (status_error == std::errc::no_such_file_or_directory)
            status_error.clear();
        if (status_error) {
            span.fail(
                core::Error::make(core::DiagnosticCode::resource_unavailable,
                                  "Unable to inspect the selected generated source: " + status_error.message()),
                "inspect_selected_source");
            throw RpcError{-32001, "Unable to inspect the selected generated source: " + status_error.message()};
        }
        const bool header_exists =
            header_relative.empty() || std::filesystem::is_regular_file(header_path, status_error);
        if (status_error == std::errc::no_such_file_or_directory)
            status_error.clear();
        if (status_error) {
            span.fail(
                core::Error::make(core::DiagnosticCode::resource_unavailable,
                                  "Unable to inspect the selected generated header: " + status_error.message()),
                "inspect_selected_header");
            throw RpcError{-32001, "Unable to inspect the selected generated header: " + status_error.message()};
        }
        const bool materialized = source_exists && header_exists;
        span.attribute("recode.source.materialization.already_present", materialized);
        if (materialized) {
            span.result("already_materialized");
            return object(
                {{"entityId", entity_id},
                 {"changedFiles", JsonValue::Array{}},
                 {"removedFiles", JsonValue::Array{}},
                 {"invalidatedFiles", header_relative.empty() ? JsonValue::Array{source_relative.generic_string()}
                                                              : JsonValue::Array{source_relative.generic_string(),
                                                                                 header_relative.generic_string()}},
                 {"sourceVersion", static_cast<std::int64_t>(source_version())}});
        }
    }
    context_.invalidate_function_source_artifacts(entity_id);
    const auto queued =
        context_.project_state.facade->enqueue_decompilation_refresh({}, {entity_id}, false, 0, {}, true);
    if (!queued) {
        span.fail(queued.error(), "enqueue_selected_function");
        throw RpcError{-32001, "Selected function source could not be queued: " + queued.error().message};
    }
    span.result("queued");
    return object({{"entityId", entity_id},
                   {"changedFiles", JsonValue::Array{}},
                   {"removedFiles", JsonValue::Array{}},
                   {"invalidatedFiles",
                    header_relative.empty()
                        ? JsonValue::Array{source_relative.generic_string()}
                        : JsonValue::Array{source_relative.generic_string(), header_relative.generic_string()}},
                   {"sourceVersion", static_cast<std::int64_t>(source_version())}});
}

[[nodiscard]] JsonValue BackendSourceRpcService::rename_namespace(const JsonValue& params) {
    telemetry::Span span{"rpc.source.rename_namespace", telemetry::current_operation_id(),
                         telemetry::SpanKind::server, "rpc"};
    span.attribute("rpc.method", "source/renameNamespace");
    const auto namespace_id_text = required_string(params, "namespaceId");
    const auto new_name = required_string(params, "newName");
    const auto document_path = required_string(params, "documentPath");
    const auto* selected_function_id = params.find("functionId");
    if (selected_function_id != nullptr &&
        (!selected_function_id->is_string() || selected_function_id->string().empty() ||
         selected_function_id->string().size() > 512U))
        throw RpcError{-32602, "functionId must be a nonempty stable function identity"};
    if (namespace_id_text.size() > 256U || new_name.size() > 4096U)
        throw RpcError{-32602, "namespaceId and newName exceed their supported lengths"};
    const auto is_identifier_start = [](unsigned char character) {
        return (character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
               character == '_';
    };
    const auto is_identifier_continue = [&](unsigned char character) {
        return is_identifier_start(character) || (character >= '0' && character <= '9');
    };
    if (new_name.empty() || !is_identifier_start(static_cast<unsigned char>(new_name.front())) ||
        !std::ranges::all_of(std::string_view{new_name}.substr(1U), [&](char character) {
            return is_identifier_continue(static_cast<unsigned char>(character));
        }))
        throw RpcError{-32602, "newName must be a valid C++ namespace identifier"};
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before renaming a namespace"};
    const auto query_owner = context_.project_state.facade->query();
    auto query = query_owner ? query_owner->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "The project query is unavailable while renaming a namespace"};
    const core::NamespaceId namespace_id{namespace_id_text};
    const auto selected_path = query->namespace_path_by_id_checked(namespace_id);
    if (!selected_path)
        throw RpcError{-32001, "Unable to resolve namespace identity: " + selected_path.error().message};
    if (!selected_path->has_value())
        throw RpcError{-32602, "The selected namespace identity is no longer current"};
    const auto namespace_path = **selected_path;

    const auto relative_path = GeneratedSourceRepository::generated_source_relative_path(
        document_path, context_.project_state.descriptor.rootPath);
    if (!relative_path || !relative_path->ends_with(".h"))
        throw RpcError{-32602, "Namespace rename requires a generated header"};

    // Namespace edits operate on the generic file record that owns the selected declaration.
    const auto file_result = query->generated_source_file_by_path(*relative_path);
    if (!file_result)
        throw RpcError{-32001, "Unable to resolve the generated header: " + file_result.error().message};
    if (!file_result->has_value() || file_result->value().relative_path != *relative_path)
        throw RpcError{-32602, "The selected path is not an indexed generated header"};
    const auto& selected_file = file_result->value();
    std::optional<std::string> publish_file_id;
    std::optional<core::SourceFileIdentity> source_file_seed;
    bool selected_generated_header{};
    if (selected_function_id != nullptr) {
        const core::GeneratedSourceFileMember selected_member{
            core::GeneratedSourceEntityKind::function, selected_function_id->string(),
            core::GeneratedSourceEntityRole::declaration};
        selected_generated_header = selected_file.kind == core::GeneratedSourceFileKind::header &&
                                    std::ranges::find(selected_file.members, selected_member) !=
                                        selected_file.members.end();
        if (!selected_generated_header)
            throw RpcError{-32602, "The selected function does not own the generated header"};
    } else {
        selected_generated_header = selected_file.kind == core::GeneratedSourceFileKind::header &&
                                    !selected_file.members.empty();
        if (!selected_generated_header)
            throw RpcError{-32602, "The selected path is not an indexed generated header"};
    }
    publish_file_id = selected_file.id;
    source_file_seed = core::SourceFileIdentity{selected_file.id};

    JsonValue::Object source_map_params{{"documentPath", document_path}};
    if (selected_function_id != nullptr)
        source_map_params.emplace("functionId", selected_function_id->string());
    const auto selected_map = source_map(JsonValue{std::move(source_map_params)}, query);
    const auto mapped_namespace = std::ranges::find_if(selected_map.at("entries").array(),
                                                       [&](const auto& entry) {
        const auto* type = entry.find("entityType");
        const auto* id = entry.find("namespaceId");
        return type != nullptr && type->is_string() && type->string() == "namespace" && id != nullptr &&
               id->is_string() && id->string() == namespace_id.value();
    });
    if (mapped_namespace == selected_map.at("entries").array().end())
        throw RpcError{-32602, "The namespace is not mapped in the selected generated header"};
    const auto separator = namespace_path.rfind("::");
    auto new_path = namespace_path.substr(0U, separator == std::string::npos ? 0U : separator + 2U);
    new_path += new_name;
    if (new_path == namespace_path)
        return object({{"entityId", namespace_id.value()},
                       {"changedFiles", JsonValue::Array{}},
                       {"removedFiles", JsonValue::Array{}},
                       {"invalidatedFiles", JsonValue::Array{}},
                       {"sourceVersion", static_cast<std::int64_t>(source_version())}});

    const auto selected_file_id = selected_file.id;
    auto expected_revision = query->current_revision();
    // The namespace path and selected-file evidence are now copied into local values. Release the shared-cache
    // reader before committing. Background source publishers may advance unrelated project revisions while this
    // request is in flight, so retry only that optimistic conflict after confirming the namespace and selected
    // generated header still have the same identities.
    query.reset();
    constexpr std::size_t maximum_revision_retries{32U};
    const auto retry_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{1};
    std::size_t revision_retries{};
    std::optional<core::Revision> committed_revision;
    while (true) {
        const auto committed = context_.project_state.facade->rename_namespace(
            namespace_id, namespace_path, new_path, expected_revision, source_file_seed);
        if (committed) {
            committed_revision = *committed;
            break;
        }
        const auto& error = committed.error();
        if (error.code != core::DiagnosticCode::conflict ||
            error.message.find("Project revision changed before commit") == std::string::npos ||
            revision_retries >= maximum_revision_retries || std::chrono::steady_clock::now() >= retry_deadline)
            throw RpcError{-32001, "Namespace rename was not committed: " + error.message};

        const auto current_query_owner = context_.project_state.facade->query();
        auto current_query = current_query_owner ? current_query_owner->pinned_snapshot() : nullptr;
        if (!current_query)
            throw RpcError{-32001, "Namespace rename lost its project snapshot while retrying a revision conflict"};
        const auto current_path = current_query->namespace_path_by_id_checked(namespace_id);
        if (!current_path || !current_path->has_value() || **current_path != namespace_path)
            throw RpcError{-32001, "Namespace path changed before this rename could be committed"};
        const auto current_file = current_query->generated_source_file_by_path(*relative_path);
        if (!current_file || !current_file->has_value() || current_file->value().id != selected_file_id ||
            current_file->value().kind != core::GeneratedSourceFileKind::header)
            throw RpcError{-32001, "The selected generated header changed before namespace rename could be committed"};
        expected_revision = current_query->current_revision();
        current_query.reset();
        ++revision_retries;
        span.attribute("recode.source.namespace.revision_retries", static_cast<std::int64_t>(revision_retries));
        std::this_thread::sleep_for(std::chrono::milliseconds{5});
    }
    static_cast<void>(committed_revision);

    auto result = object({{"entityId", namespace_id.value()},
                          {"changedFiles", JsonValue::Array{}},
                          {"removedFiles", JsonValue::Array{}},
                          {"invalidatedFiles", JsonValue::Array{*relative_path}},
                          {"sourceVersion", static_cast<std::int64_t>(source_version())}})
                      .object();
    span.attribute("recode.source.namespace.id", namespace_id.value());
    span.attribute("recode.source.namespace.new_path", new_path);
    span.attribute("recode.source.namespace.selected_file", *relative_path);
    span.attribute("recode.source.namespace.selected_generated_header", selected_generated_header);
    span.result("source_refresh_queued");
    return JsonValue{std::move(result)};
}

[[nodiscard]] JsonValue BackendSourceRpcService::source_mutation(const JsonValue& params, std::string_view operation) {
    std::string source_owner_function_id;
    const JsonValue* requested_owner = params.find("symbolId");
    if (requested_owner == nullptr)
        requested_owner = params.find("entityId");
    if (requested_owner == nullptr)
        requested_owner = params.find("functionId");
    std::optional<std::unique_lock<std::recursive_mutex>> source_header_publication_lock;
    if (operation == "rename" && requested_owner != nullptr && requested_owner->is_string() &&
        context_.project_state.facade) {
        std::optional<std::string> selected_header_path;
        {
            const auto live_query = context_.project_state.facade->query();
            const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (query) {
                const auto requested_id = requested_owner->string();
                if (const auto type = query->data_type(requested_id)) {
                    const auto owner = query->generated_source_file_for_member(
                        core::GeneratedSourceEntityKind::data_type, type->id,
                        core::GeneratedSourceEntityRole::declaration);
                    if (!owner)
                        throw RpcError{-32001, "Unable to resolve the renamed type's generated header: " +
                                                   owner.error().message};
                    if (owner->has_value())
                        selected_header_path = owner->value().relative_path;
                } else {
                    const auto global_id = canonical_global_symbol_id(query, requested_id);
                    const auto symbol = query->symbol_by_identity(global_id);
                    if (symbol && (symbol->kind == core::SymbolKind::data ||
                                   symbol->kind == core::SymbolKind::label) && symbol->address) {
                        const auto owner = query->generated_source_file_for_member(
                            core::GeneratedSourceEntityKind::global, global_id,
                            core::GeneratedSourceEntityRole::declaration);
                        if (!owner)
                            throw RpcError{-32001, "Unable to resolve the renamed global's generated header: " +
                                                       owner.error().message};
                        if (owner->has_value())
                            selected_header_path = owner->value().relative_path;
                    }
                }
            }
        }
        if (selected_header_path && std::filesystem::path{*selected_header_path}.extension() == ".h") {
            telemetry::Span lock_span{"source.mutation.header_path_reservation", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "source"};
            lock_span.attribute("recode.source.file.relative_path", *selected_header_path);
            const auto started_at = std::chrono::steady_clock::now();
            source_header_publication_lock.emplace(source_file_publication_lock_for(*selected_header_path));
            lock_span.attribute("recode.source.file.path_lock_wait_us",
                                std::chrono::duration_cast<std::chrono::microseconds>(
                                    std::chrono::steady_clock::now() - started_at)
                                    .count());
            lock_span.result("reserved_before_mutation");
        }
    }
    if (requested_owner != nullptr && requested_owner->is_string()) {
        source_owner_function_id = requested_owner->string();
        const auto parameter_separator = source_owner_function_id.find(".parameter.");
        const auto local_separator = source_owner_function_id.find(".local.");
        const auto owner_separator = parameter_separator == std::string::npos ? local_separator
                                     : local_separator == std::string::npos
                                         ? parameter_separator
                                         : std::min(parameter_separator, local_separator);
        if (owner_separator != std::string::npos)
            source_owner_function_id.resize(owner_separator);
    }
    std::optional<std::string> source_owner_definition_path;
    std::optional<std::string> source_owner_declaration_path;
    if (!source_owner_function_id.empty() && context_.project_state.facade) {
        const auto live_query = context_.project_state.facade->query();
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (query) {
            const auto copy_owner_path = [&](core::GeneratedSourceEntityRole role) -> std::optional<std::string> {
                const auto owner = query->generated_source_file_for_member(
                    core::GeneratedSourceEntityKind::function, source_owner_function_id, role);
                if (!owner)
                    throw RpcError{-32001, "Unable to resolve function source ownership before mutation: " +
                                               owner.error().message};
                return owner->has_value() ? std::optional<std::string>{owner->value().relative_path} : std::nullopt;
            };
            source_owner_definition_path = copy_owner_path(core::GeneratedSourceEntityRole::definition);
            source_owner_declaration_path = copy_owner_path(core::GeneratedSourceEntityRole::declaration);
        }
    }
    return source::SourceMutationCoordinator::apply(
        params, operation,
        source::SourceMutationContext{
            .facade = context_.project_state.facade,
            .resolve_project_global =
                [this](std::string_view symbol_id) -> std::optional<source::ProjectGlobalSymbol> {
                const auto query = context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
                if (!query)
                    return std::nullopt;
                const auto identity = canonical_global_symbol_id(query, symbol_id);
                const auto symbol = query->symbol_by_identity(identity);
                if (!symbol ||
                    (symbol->kind != core::SymbolKind::data && symbol->kind != core::SymbolKind::label) ||
                    !symbol->address)
                    return std::nullopt;
                return source::ProjectGlobalSymbol{identity, symbol->name};
            },
            .source_owner_function_id = std::move(source_owner_function_id),
            .source_owner_definition_path = std::move(source_owner_definition_path),
            .source_owner_declaration_path = std::move(source_owner_declaration_path),
            .project_id = context_.project_state.descriptor.id,
            .functions = context_.query_state.functions,
            .variable_renames = context_.source_state.variable_renames,
            .global_renames = context_.source_state.global_renames,
            .function_renames = context_.source_state.function_renames,
            .global_symbol_names = context_.source_state.global_symbol_names,
            .parameter_symbol_names = context_.source_state.parameter_symbol_names,
            .local_symbol_names = context_.source_state.local_symbol_names,
            .symbol_names_mutex = context_.source_state.symbol_names_mutex,
            .global_type_overrides = context_.source_state.global_type_overrides,
            .local_type_overrides = context_.source_state.local_type_overrides,
            .local_variable_type_bindings = context_.source_state.local_variable_type_bindings,
            .local_type_signature_overrides = context_.source_state.local_type_signature_overrides,
            .source_revision = context_.source_state.source_revision,
            .repository = context_.source_state.repository,
            .refresh_function_snapshot =
                [this](std::string_view function_id) { invoke_refresh_function_snapshot(function_id); },
            .publish_global_header =
                [this](std::string_view symbol_id) { return queue_global_source_file(symbol_id); },
            .invalidate_function_source_artifacts =
                [this](std::string_view function_id) {
                    context_.invalidate_function_source_artifacts(function_id);
                },
            .enqueue_global_symbol_dependents =
                [this](std::string_view symbol_id) {
                    const std::vector<decompilation_index::DependencyKey> keys{
                        {decompilation_index::DependencyEntityKind::global_symbol, std::string{symbol_id}, {}}};
                    const auto queued = context_.project_state.facade->enqueue_decompilation_refresh(
                        keys, {}, false, 0,
                        [this](std::span<const std::string> function_ids) {
                            // Overlays change source presentation without changing native input fingerprints. Evict
                            // only the indexed users so the durable publisher cannot reuse their old cached text.
                            for (const auto& function_id : function_ids)
                                context_.invalidate_function_source_artifacts(function_id);
                        },
                        true, context_.source_state.source_revision);
                    if (!queued)
                        throw RpcError{-32001,
                                       "Global symbol dependents could not be queued: " + queued.error().message};
                },
            .generated_function_artifact = [this](const auto& function) -> source::GeneratedArtifactHandle {
                return generated_function_artifact(function);
            },
            .function_signature_for_source =
                [this](const auto& function, std::string_view source_text) {
                    return function_signature_for_source(function, source_text);
                },
            .build_type_mutation_result =
                [this](std::string entity_id, std::uint64_t revision, std::string affected_type_id) {
                    return type_mutation_result(std::move(entity_id), revision, std::move(affected_type_id));
                },
            .integer_bitfield_type_width =
                [this](std::string_view type_id, std::set<std::string>& active_types) {
                    return type_rpc_service().integer_bitfield_type_width(type_id, active_types);
                },
            .source_version = [this] { return source_version(); },
            .source_artifact_cache_key =
                [this](const auto& function) { return source_artifact_cache_key(function); },
            .find_identifier = [](std::string_view text, std::string_view identifier,
                                  std::size_t start) { return find_identifier(text, identifier, start); }});
}

[[nodiscard]] std::string BackendSourceRpcService::type_wire_kind(core::DataTypeKind kind) {
    return TypeRendering::wire_kind(kind);
}

[[nodiscard]] std::optional<std::size_t> BackendSourceRpcService::find_identifier(std::string_view line, std::string_view token, std::size_t start) {
    return TypeRendering::find_identifier(line, token, start);
}

[[nodiscard]] std::string BackendSourceRpcService::current_namespace_path_for(std::string_view imported_path, std::shared_ptr<const core::contracts::IProjectQuery> project_query) const {
    const auto live_query = project_query ? std::move(project_query) : type_lookup_query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    const auto mappings = namespace_path_mapping_index(query);
    if (!mappings)
        throw RpcError{-32001, "Unable to load namespace rename mappings: " + mappings.error().message};
    return core::current_namespace_path(**mappings, imported_path);
}

[[nodiscard]] std::string BackendSourceRpcService::current_namespace_path_for(const core::NamespaceId& namespace_id, std::shared_ptr<const core::contracts::IProjectQuery> project_query) const {
    if (namespace_id.empty())
        return {};
    const auto live_query = project_query ? std::move(project_query) : type_lookup_query();
    if (!live_query)
        throw RpcError{-32001, "Cannot resolve a namespace identity without an open project query"};
    const auto query = live_query->pinned_snapshot();
    if (!query)
        throw RpcError{-32001, "Cannot resolve a namespace identity without a pinned project query"};
    const auto path = query->namespace_path_by_id_checked(namespace_id);
    if (!path)
        throw RpcError{-32001, "Unable to resolve namespace identity: " + path.error().message};
    if (!*path)
        throw RpcError{-32001, "Namespace identity is absent from the current project catalog"};
    return **path;
}

[[nodiscard]] std::string BackendSourceRpcService::original_namespace_path_for(std::string_view current_path, std::shared_ptr<const core::contracts::IProjectQuery> project_query) const {
    const auto live_query = project_query ? std::move(project_query) : type_lookup_query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    const auto mappings = namespace_path_mapping_index(query);
    if (!mappings)
        throw RpcError{-32001, "Unable to load namespace rename mappings: " + mappings.error().message};
    return core::original_namespace_path(**mappings, current_path);
}

[[nodiscard]] std::string
BackendSourceRpcService::source_type_spelling_for_id(std::string_view id, std::shared_ptr<const core::contracts::IProjectQuery> project_query) const {
    const auto live_query = project_query ? std::move(project_query) : type_lookup_query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    const auto mappings = namespace_path_mapping_index(query);
    if (!mappings)
        throw RpcError{-32001, "Unable to load namespace rename mappings: " + mappings.error().message};
    const auto resolver = [query, mappings](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
        auto type = query ? query->data_type(type_id) : std::nullopt;
        if (type)
            type->namespace_name = core::current_namespace_path(**mappings, type->namespace_name);
        return type;
    };
    return TypeRendering::source_spelling(id, resolver);
}

[[nodiscard]] std::string
BackendSourceRpcService::source_type_declaration_for_id(std::string_view id, std::string declarator, std::shared_ptr<const core::contracts::IProjectQuery> project_query, std::optional<core::DataTypeDescriptor> root_type) const {
    // Keep a caller-supplied query view intact so the root descriptor and dependent type lookups use the same
    // current or pinned catalog. Callers without one get a fresh pinned source query.
    const auto query = project_query ? std::move(project_query) : [&] {
        const auto live_query = type_lookup_query();
        return live_query ? live_query->pinned_snapshot() : nullptr;
    }();
    const auto mappings = namespace_path_mapping_index(query);
    if (!mappings)
        throw RpcError{-32001, "Unable to load namespace rename mappings: " + mappings.error().message};
    const auto resolver = [query, mappings, id, root_type = std::move(root_type)](
                              std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
        std::optional<core::DataTypeDescriptor> type;
        if (root_type && type_id == id)
            type = root_type;
        else
            type = query ? query->data_type(type_id) : std::nullopt;
        if (type)
            type->namespace_name = core::current_namespace_path(**mappings, type->namespace_name);
        return type;
    };
    return TypeRendering::source_declaration(id, std::move(declarator), resolver);
}

[[nodiscard]] std::string
BackendSourceRpcService::type_name_for_id(std::string_view id, std::shared_ptr<const core::contracts::IProjectQuery> project_query) const {
    const auto live_query = project_query ? std::move(project_query) : type_lookup_query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    const auto mappings = namespace_path_mapping_index(query);
    if (!mappings)
        throw RpcError{-32001, "Unable to load namespace rename mappings: " + mappings.error().message};
    const auto resolver = [query, mappings](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
        auto type = query ? query->data_type(type_id) : std::nullopt;
        if (type)
            type->namespace_name = core::current_namespace_path(**mappings, type->namespace_name);
        return type;
    };
    return TypeRendering::display_name(id, resolver);
}

[[nodiscard]] TypeRpcService BackendSourceRpcService::type_rpc_service() {
    // Scope descriptor and rendered-name reuse to this RPC so field types share SQLite reads without stale cache
    // state surviving a project mutation or a later request.
    auto descriptors = std::make_shared<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>();
    auto rendered_names = std::make_shared<std::unordered_map<std::string, std::string>>();
    const auto resolve_type_name = [this, descriptors, rendered_names](std::string_view id) {
        if (const auto cached = rendered_names->find(std::string{id}); cached != rendered_names->end())
            return cached->second;

        // Remember absent IDs as well, because partial project models can repeat one unresolved type reference.
        const auto resolve_descriptor = [this, descriptors](std::string_view requested_id) {
            const auto [cached, inserted] = descriptors->try_emplace(std::string{requested_id});
            if (inserted)
                cached->second = context_.project_state.facade
                                     ? context_.project_state.facade->query()->data_type(requested_id)
                                     : std::nullopt;
            return cached->second;
        };
        auto name = TypeRendering::display_name(id, resolve_descriptor);
        rendered_names->emplace(std::string{id}, name);
        return name;
    };
    return TypeRpcService{TypeRpcContext{
        context_.project_state.facade, context_.project_state.descriptor.rootPath,
        context_.listing_state.marker_sequence, resolve_type_name,
        [this](std::string_view id) {
            // Type detail timestamps include the entity kind so SQLite seeks the recent target index instead of
            // scanning unrelated project history for the same stable ID.
            if (!context_.project_state.facade)
                return std::uint64_t{};
            const auto query = context_.project_state.facade->query();
            if (!query)
                return std::uint64_t{};
            const std::array<std::string, 1U> identities{std::string{id}};
            const auto timestamps = query->last_modified_at_batch(identities, "type");
            return timestamps && timestamps->size() == 1U ? timestamps->front() : std::uint64_t{};
        },
        [this] { return source_version(); },
        [this](std::string_view id) { context_.invalidate_function_source_artifacts_for_type(id); },
        [this](std::string entity_id, std::uint64_t revision, std::string function_id) {
            return function_source_mutation_result(std::move(entity_id), revision, function_id);
        },
        [this](std::string_view file_id) {
            return publish_generated_source_file(file_id);
        },
        [this](const core::DataTypeDescriptor& type, std::shared_ptr<const core::contracts::IProjectQuery> query) {
            if (!query)
                throw RpcError{-32001, "A pinned project query is required to render a type report declaration."};
            const auto owner = query->generated_source_file_for_member(
                core::GeneratedSourceEntityKind::data_type, type.id,
                core::GeneratedSourceEntityRole::declaration);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve a type report's generated header: " + owner.error().message};
            core::GeneratedSourceFile file;
            if (owner->has_value())
                file = owner->value();
            else {
                file.id = "generated-source:type-report-preview";
                file.kind = core::GeneratedSourceFileKind::header;
            }
            // A report renders one canonical type in an isolated header context. Using a preview path also prevents
            // special whole-file declarations (for example the built-in helper aliases) from leaking into the report.
            file.relative_path = "types/type_report_preview.h";
            file.members.clear();
            file.members.push_back({core::GeneratedSourceEntityKind::data_type, type.id,
                                    core::GeneratedSourceEntityRole::declaration});
            return generated_source_header_content(file.relative_path, std::move(query), std::addressof(file));
        },
        [this, descriptors, rendered_names](std::span<const std::string> type_ids) {
            if (type_ids.empty())
                return;
            // `type_detail` is request-scoped: replace any descriptors gathered while parsing a mutation with the
            // current post-commit closure before resolving all field spellings in bounded batches.
            descriptors->clear();
            rendered_names->clear();
            const auto live_query = type_lookup_query();
            const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (!query)
                throw RpcError{-32001, "Unable to pin a project query for type detail names"};
            std::vector<std::string> pending_type_ids(type_ids.begin(), type_ids.end());
            const std::unordered_set<std::string> no_owner_types;
            const auto closure = TypeDependencyClosure::resolve(
                no_owner_types, std::move(pending_type_ids), *descriptors,
                [query](std::span<const std::string> ids) { return query->data_types_by_identity_checked(ids); },
                [query](std::string_view id) { return query->data_type(id); });
            if (!closure)
                throw RpcError{-32001, "Unable to prefetch type detail names: " + closure.error().message};
        }}};
}

[[nodiscard]] JsonValue BackendSourceRpcService::function_source_mutation_result(std::string entity_id, std::uint64_t revision, std::string_view function_id) const {
    if (!context_.project_state.facade)
        throw RpcError{-32001, "No project is open"};
    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "The function source mutation owner query is unavailable"};
    const auto projected = query->function_by_identity(function_id);
    if (!projected)
        throw RpcError{-32000, "Unable to read the function source mutation owner: " + projected.error().message};
    if (!projected->has_value())
        throw RpcError{-32001, "The function source mutation owner is absent from the current project projection"};
    const auto& function = projected->value();

    ArtifactChangeSet changes;
    changes.invalidated_files = {source::GeneratedSourceRepository::function_source_relative_path(
                                     function, ".cpp", context_.query_state.project_function_count)
                                     .generic_string(),
                                 source::GeneratedSourceRepository::function_source_relative_path(
                                     function, ".h", context_.query_state.project_function_count)
                                     .generic_string()};
    changes.source_version = source_version();
    changes.revision = revision;
    auto result = changes.to_json().object();
    result.emplace("entityId", std::move(entity_id));
    return JsonValue{std::move(result)};
}

void BackendSourceRpcService::queue_type_source_dependents(std::string_view type_id) const {
    if (!context_.project_state.facade || type_id.empty())
        return;
    const auto live_query = context_.project_state.facade->query();
    auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin project metadata for the type source refresh."};
    if (!query->data_type(type_id))
        return;

    const std::vector<decompilation_index::DependencyKey> refresh_keys{
        {decompilation_index::DependencyEntityKind::data_type, std::string{type_id}, {}}};
    std::vector<core::SourceFileIdentity> source_file_seeds;
    const auto owner = query->generated_source_file_for_member(
        core::GeneratedSourceEntityKind::data_type, type_id,
        core::GeneratedSourceEntityRole::declaration);
    if (!owner)
        throw RpcError{-32001, "Unable to resolve the changed type's generated header: " + owner.error().message};
    if (owner->has_value())
        source_file_seeds.emplace_back(owner->value().id);
    // Release the read snapshot before the queue inserts its durable task rows.
    query.reset();

    // The durable coordinator expands this one indexed type dependency into bounded function pages. Cache
    // invalidation happens as each page is admitted, and the exact owner header is a separate file seed.
    const auto queued = context_.project_state.facade->enqueue_decompilation_refresh(
        refresh_keys, {}, false, 0,
        [this](std::span<const std::string> function_ids) {
            for (const auto& function_id : function_ids)
                context_.invalidate_function_source_artifacts(function_id);
        },
        true, context_.source_state.source_revision, {}, source_file_seeds);
    if (!queued)
        throw RpcError{-32001, "Type source dependents could not be queued: " + queued.error().message};
}

[[nodiscard]] JsonValue BackendSourceRpcService::type_update(const JsonValue& params) {
    const auto type_id = required_string(params, "typeId");
    // Dependents are invalidated by the durable coordinator as its indexed pages are admitted; publishing the
    // selected header is likewise queued so unrelated RPCs do not wait for source rendering.
    auto result = type_rpc_service().type_update(params, false, false, true);
    queue_type_source_dependents(type_id);
    result.object().insert_or_assign("publicationPending", true);
    return result;
}

[[nodiscard]] JsonValue BackendSourceRpcService::type_mutation_result(std::string entity_id, std::uint64_t revision,
                                                                     std::string affected_type_id) {
    const auto changed_type_id = affected_type_id.empty() ? entity_id : affected_type_id;
    auto result = type_rpc_service().type_mutation_result(std::move(entity_id), revision, changed_type_id,
                                                          false, false, false);
    queue_type_source_dependents(changed_type_id);
    result.object().insert_or_assign("publicationPending", true);
    return result;
}

void BackendSourceRpcService::validate_image(const JsonValue& params) const {
    if (required_string(params, "imageId") != context_.query_state.image_id)
        throw RpcError{-32602, "Unknown image ID"};
}

[[nodiscard]] std::uint64_t BackendSourceRpcService::source_version() const {
    const auto canonical = context_.project_state.facade
                               ? context_.project_state.facade->query()->current_revision().value
                               : std::uint64_t{};
    const auto maximum = std::numeric_limits<std::uint64_t>::max();
    if (context_.source_state.source_revision > maximum - canonical)
        return maximum;
    return canonical + context_.source_state.source_revision;
}

} // namespace recode::runtime::rpc::service
