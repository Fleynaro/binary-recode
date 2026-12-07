module recode.runtime.rpc.service.backend_source_rpc;

import std;
import recode.services.source_materialization.source_text_rewriter;
import recode.runtime.source_materialization.providers;

namespace recode::runtime::rpc::service {
namespace {

/// Extracts exact imported API identifiers used by one decompiled source buffer without scanning unrelated project
/// symbols. Ghidra may print an imported function as a direct named call or as an IAT slot, so recognize both forms.
/// The resolver is intentionally bounded to calls visible in this function and ignores non-code text.
[[nodiscard]] std::vector<std::pair<std::string, bool>> imported_names_in_source(std::string_view source) {
    constexpr std::string_view prefix{"__imp_"};
    constexpr std::size_t maximum_names{64U};
    const auto is_identifier = [](char value) {
        const auto character = static_cast<unsigned char>(value);
        return std::isalnum(character) != 0 || value == '_';
    };
    std::map<std::string, bool, std::less<>> names;
    for (std::size_t cursor{}; cursor < source.size();) {
        if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
            const auto end = source.find('\n', cursor + 2U);
            cursor = end == std::string_view::npos ? source.size() : end + 1U;
            continue;
        }
        if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
            const auto end = source.find("*/", cursor + 2U);
            cursor = end == std::string_view::npos ? source.size() : end + 2U;
            continue;
        }
        if (source.compare(cursor, 2U, "R\"") == 0) {
            const auto delimiter_end = source.find('(', cursor + 2U);
            if (delimiter_end != std::string_view::npos && delimiter_end - cursor <= 18U) {
                const auto delimiter = source.substr(cursor + 2U, delimiter_end - cursor - 2U);
                const auto terminator = ")" + std::string{delimiter} + "\"";
                const auto end = source.find(terminator, delimiter_end + 1U);
                cursor = end == std::string_view::npos ? source.size() : end + terminator.size();
                continue;
            }
        }
        if (source[cursor] == '"' || source[cursor] == '\'') {
            const auto quote = source[cursor++];
            while (cursor < source.size()) {
                if (source[cursor] == '\\') {
                    cursor = std::min(source.size(), cursor + 2U);
                    continue;
                }
                if (source[cursor++] == quote)
                    break;
            }
            continue;
        }
        const bool has_import_prefix = source.compare(cursor, prefix.size(), prefix) == 0;
        if ((has_import_prefix || is_identifier(source[cursor])) &&
            (cursor == 0U || !is_identifier(source[cursor - 1U]))) {
            auto end = cursor + (has_import_prefix ? prefix.size() : 0U);
            if (!has_import_prefix && std::isalpha(static_cast<unsigned char>(source[cursor])) == 0 &&
                source[cursor] != '_') {
                ++cursor;
                continue;
            }
            while (end < source.size() && is_identifier(source[end]))
                ++end;
            auto call = end;
            while (call < source.size() && std::isspace(static_cast<unsigned char>(source[call])) != 0)
                ++call;
                if (end > cursor + (has_import_prefix ? prefix.size() : 0U)) {
                    bool is_call = call < source.size() && source[call] == '(';
                    if (!is_call && call < source.size() && source[call] == ')') {
                        auto wrapped_call = call;
                        for (;;) {
                            while (wrapped_call < source.size() &&
                                   std::isspace(static_cast<unsigned char>(source[wrapped_call])) != 0)
                                ++wrapped_call;
                            if (wrapped_call >= source.size() || source[wrapped_call] != ')')
                                break;
                            ++wrapped_call;
                        }
                        while (wrapped_call < source.size() &&
                               std::isspace(static_cast<unsigned char>(source[wrapped_call])) != 0)
                            ++wrapped_call;
                        is_call = wrapped_call > call && wrapped_call < source.size() && source[wrapped_call] == '(';
                    }
                if (is_call) {
                    const auto name_start = cursor + (has_import_prefix ? prefix.size() : 0U);
                    // Keep namespace-qualified calls too. The rewriter verifies the full spelling before
                    // adapting a call that is already qualified.
                    const bool member_access = !has_import_prefix && cursor >= 1U &&
                                               (source[cursor - 1U] == '.' || source[cursor - 1U] == '>');
                    if (!member_access) {
                        auto [entry, inserted] = names.try_emplace(
                            std::string{source.substr(name_start, end - name_start)}, has_import_prefix);
                        if (!inserted)
                            entry->second = entry->second || has_import_prefix;
                    }
                    if (names.size() > maximum_names)
                        return {};
                    cursor = end;
                    continue;
                }
            }
        }
        ++cursor;
    }
    std::vector<std::pair<std::string, bool>> result;
    result.reserve(names.size());
    for (const auto& [name, is_iat] : names)
        result.emplace_back(name, is_iat);
    return result;
}

/// Finds data-type name candidates from native locals, casts, and ABI receiver declarations.
/// The SLEIGH/decompiler-facing type text carries names, not stable ReCode identities; the caller resolves these
/// candidates through the indexed SQLite type-name owner query before loading any descriptors.
[[nodiscard]] std::vector<core::contracts::ProjectModelDataTypeNameOwnerCandidate>
native_type_name_candidates(std::span<const std::string> local_spellings,
                            std::span<const core::SourceMaterializationFunctionArtifact> artifacts) {
    constexpr std::size_t maximum_candidates{8192U};
    static constexpr std::array ignored_keywords{
        std::string_view{"auto"},      std::string_view{"bool"},      std::string_view{"char"},
        std::string_view{"class"},     std::string_view{"const"},     std::string_view{"double"},
        std::string_view{"enum"},      std::string_view{"float"},     std::string_view{"int"},
        std::string_view{"long"},      std::string_view{"short"},     std::string_view{"signed"},
        std::string_view{"struct"},    std::string_view{"union"},     std::string_view{"unsigned"},
        std::string_view{"volatile"},  std::string_view{"void"},      std::string_view{"wchar_t"},
    };
    const auto is_identifier_character = [](unsigned char character) {
        return std::isalnum(character) != 0 || character == '_';
    };
    std::vector<core::contracts::ProjectModelDataTypeNameOwnerCandidate> result;
    std::set<std::pair<std::string, std::string>> seen;
    const auto add = [&](std::string name, std::string name_space) {
        if (name.empty() || std::ranges::find(ignored_keywords, name) != ignored_keywords.end() ||
            !seen.emplace(name_space, name).second)
            return;
        if (result.size() >= maximum_candidates)
            throw RpcError{-32001, "Native type-name candidates exceed the 8,192-name source budget."};
        result.push_back({std::move(name), std::move(name_space)});
    };

    for (const auto& artifact : artifacts) {
        // An ABI receiver is often absent from the persisted signature. Its field types can still supply
        // body dependencies, such as the definition of an enum used by a receiver member.
        const auto receiver =
            source::GeneratedSourceTextBuilder::native_thiscall_receiver_pointee_name(artifact.source);
        if (!receiver)
            continue;
        const auto separator = receiver->rfind("::");
        if (separator == std::string::npos)
            add(*receiver, {});
        else
            add(receiver->substr(separator + 2U), receiver->substr(0U, separator));
    }
    for (const auto& spelling : local_spellings) {
        std::vector<std::string> qualified_parts;
        for (std::size_t cursor{}; cursor < spelling.size();) {
            const auto character = static_cast<unsigned char>(spelling[cursor]);
            if (!is_identifier_character(character) || std::isdigit(character) != 0) {
                ++cursor;
                continue;
            }
            const auto begin = cursor++;
            while (cursor < spelling.size() &&
                   is_identifier_character(static_cast<unsigned char>(spelling[cursor])))
                ++cursor;
            qualified_parts.emplace_back(spelling.substr(begin, cursor - begin));

            auto separator = cursor;
            while (separator < spelling.size() && std::isspace(static_cast<unsigned char>(spelling[separator])) != 0)
                ++separator;
            if (separator + 1U < spelling.size() && spelling[separator] == ':' && spelling[separator + 1U] == ':') {
                cursor = separator + 2U;
                continue;
            }

            auto name_space = std::string{};
            for (std::size_t index{}; index + 1U < qualified_parts.size(); ++index) {
                if (!name_space.empty())
                    name_space += "::";
                name_space += qualified_parts[index];
            }
            add(qualified_parts.back(), {});
            if (!name_space.empty())
                add(qualified_parts.back(), std::move(name_space));
            qualified_parts.clear();
        }
    }
    return result;
}

} // namespace

[[nodiscard]] JsonValue BackendSourceRpcService::source_range(std::uint32_t start_line, std::uint32_t start_character, std::uint32_t end_line, std::uint32_t end_character) {
    return object({{"startLine", static_cast<std::int64_t>(start_line)},
                   {"startCharacter", static_cast<std::int64_t>(start_character)},
                   {"endLine", static_cast<std::int64_t>(end_line)},
                   {"endCharacter", static_cast<std::int64_t>(end_character)}});
}

[[nodiscard]] std::string BackendSourceRpcService::function_comment_text(const core::FunctionSignature& signature) {
    /// Replaces source line breaks so one model comment always occupies one generated line.
    const auto single_line = [](std::string_view value) {
        std::string result{value};
        for (auto& character : result)
            if (character == '\r' || character == '\n')
                character = ' ';
        return result;
    };
    std::string result;
    if (!signature.comment.empty())
        result += "// Function comment: " + single_line(signature.comment) + "\n";
    for (const auto& parameter : signature.parameters)
        if (!parameter.comment.empty())
            result += "// Parameter comment (" + parameter.name + "): " + single_line(parameter.comment) + "\n";
    return result;
}

void BackendSourceRpcService::append_function_declaration_source_map_entries(
    JsonValue::Array& entries, const core::FunctionSnapshot& function,
    const std::optional<core::FunctionSignature>& signature, std::string_view source_text, std::size_t search_start,
    std::shared_ptr<const core::contracts::IProjectQuery> query, std::string relative_path,
    const core::FunctionSignature* comment_signature, bool include_prototype, bool include_comments,
    const source::GeneratedSourceTextContext* source_text_context,
    const core::GeneratedSourceFile* indexed_file_layout) const {
    std::vector<core::DataTypeDescriptor> types;
    constexpr std::size_t maximum_signature_type_closure{4096U};
    if (signature && query) {
        auto loaded_types = recode::runtime::source_materialization::source_map_signature_type_closure(
            query, *signature, maximum_signature_type_closure);
        if (!loaded_types)
            throw RpcError{-32001, "Unable to load function signature source-map types: " +
                                       loaded_types.error().message};
        types = std::move(*loaded_types);
    }

    const auto normalized_relative_path = GeneratedSourceRepository::generated_source_relative_path(
        std::move(relative_path), context_.project_state.descriptor.rootPath);
    if (normalized_relative_path)
        relative_path = *normalized_relative_path;
    else
        relative_path = "functions/recovered_source.cpp";

    auto file_id = function.key.entity.value() + ".source-map";
    if (indexed_file_layout != nullptr && indexed_file_layout->relative_path == relative_path) {
        file_id = indexed_file_layout->id;
    } else if (query) {
        recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_query_provider{
            query};
        const auto selected_file = project_query_provider.generated_source_file_by_path(relative_path);
        if (!selected_file)
            throw RpcError{-32001, "Unable to resolve generated source-map file identity: " +
                                       selected_file.error().message};
        if (selected_file->has_value())
            file_id = selected_file->value().id;
    }
    core::SourceMaterializationSourceMapContext map_context{
        .file_id = std::move(file_id),
        .relative_path = std::move(relative_path),
        .file_generation = source_version(),
    };
    if (source_text_context != nullptr) {
        map_context.source_type_name = source_text_context->source_type_name;
        map_context.source_namespace_name = source_text_context->source_namespace_name;
    }
    const auto typed_entries = context_.materialization_service->map_function_declaration(
        core::SourceMaterializationFunctionDeclarationMapRequest{
            .source = source_text,
            .function = std::addressof(function),
            .signature = std::addressof(signature),
            .types = types,
            .context = std::move(map_context),
            .search_start = search_start,
            .comment_signature = comment_signature,
            .include_prototype = include_prototype,
            .include_comments = include_comments,
        });
    if (!typed_entries)
        throw RpcError{-32001, "Source-map service failed: " + typed_entries.error().message};

    for (const auto& entry : *typed_entries) {
        std::string entity_type;
        switch (entry.entity_kind) {
            case core::SourceMaterializationEntityKind::function:
                entity_type = "function";
                break;
            case core::SourceMaterializationEntityKind::function_parameter:
                entity_type = "parameter";
                break;
            case core::SourceMaterializationEntityKind::local:
                entity_type = "local";
                break;
            case core::SourceMaterializationEntityKind::data_type:
                entity_type = "type";
                break;
            case core::SourceMaterializationEntityKind::field:
                entity_type = "field";
                break;
            case core::SourceMaterializationEntityKind::enum_value:
                entity_type = "enum-value";
                break;
            case core::SourceMaterializationEntityKind::type_parameter:
                entity_type = "type-parameter";
                break;
            case core::SourceMaterializationEntityKind::global:
                entity_type = "global";
                break;
            case core::SourceMaterializationEntityKind::name_space:
                entity_type = "namespace";
                break;
        }
        JsonValue::Object mapped{
            {"range", source_range(entry.start_line, entry.start_column, entry.end_line, entry.end_column)},
            {"entityType", std::move(entity_type)},
            {"entityId", entry.entity_id},
            {"name", entry.name}};
        if (!entry.referenced_type_id.empty())
            mapped.emplace("typeId", entry.referenced_type_id);
        if (!entry.owner_id.empty() && entry.entity_kind != core::SourceMaterializationEntityKind::function)
            mapped.emplace("ownerTypeId", entry.owner_id);
        if (!entry.related_entity_id.empty())
            mapped.emplace("fieldId", entry.related_entity_id);
        if (!entry.edit_target.empty())
            mapped.emplace("editTarget", entry.edit_target);
        if (entry.numeric_value && entry.edit_target == "value")
            mapped.emplace("value", std::to_string(*entry.numeric_value));
        if (entry.numeric_value && entry.edit_target == "bit-size")
            mapped.emplace("bitSize", *entry.numeric_value);
        if (!entry.comment_value.empty() || entry.edit_target == "comment")
            mapped.emplace("comment", entry.comment_value);
        entries.emplace_back(std::move(mapped));
    }
}

[[nodiscard]] std::string BackendSourceRpcService::replace_identifier(std::string source, std::string_view old_name, std::string_view new_name) {
    if (old_name.empty() || old_name == new_name)
        return source;
    std::size_t cursor = 0;
    while ((cursor = source.find(old_name, cursor)) != std::string::npos) {
        const auto is_identifier = [](char character) {
            return std::isalnum(static_cast<unsigned char>(character)) || character == '_';
        };
        const bool left_boundary = cursor == 0 || !is_identifier(source[cursor - 1]);
        const auto end = cursor + old_name.size();
        const bool right_boundary = end == source.size() || !is_identifier(source[end]);
        if (left_boundary && right_boundary) {
            source.replace(cursor, old_name.size(), new_name);
            cursor += new_name.size();
        } else {
            cursor = end;
        }
    }
    return source;
}

[[nodiscard]] std::string BackendSourceRpcService::source_artifact_cache_key(const core::FunctionSnapshot& function) const {
    return function.key.entity.value() + ":source:complete";
}

[[nodiscard]] std::string BackendSourceRpcService::source_text_artifact_cache_key(const core::FunctionSnapshot& function) const {
    return function.key.entity.value() + ":source";
}

[[nodiscard]] bool BackendSourceRpcService::has_cached_function_source_artifact(const core::FunctionSnapshot& function) const {
    return context_.source_state.repository.contains_artifact(source_text_artifact_cache_key(function)) ||
           context_.source_state.repository.contains_artifact(source_artifact_cache_key(function));
}

[[nodiscard]] std::optional<std::string>
BackendSourceRpcService::preceding_branch_condition_address(const core::FunctionSnapshot& function, std::uint64_t address, std::span<const core::Instruction> function_instructions) const {
    const core::Address branch_address{function.key.entry.space, address};
    const auto current = std::ranges::lower_bound(
        function_instructions, branch_address, std::ranges::less{},
        [](const core::Instruction& instruction) -> const core::Address& { return instruction.key.address; });
    if (current == function_instructions.end() || current->key.address != branch_address)
        return std::nullopt;
    const auto& branch = *current;
    if (!branch.mnemonic.starts_with("J") && !branch.mnemonic.starts_with("B"))
        return std::nullopt;
    std::optional<std::size_t> previous;
    const auto instruction_indices = core::instruction_indices_in_function(function, function_instructions);
    for (const auto instruction_index : instruction_indices) {
        const auto& candidate = function_instructions[instruction_index];
        if (candidate.key.address.offset < address &&
            (candidate.mnemonic == "CMP" || candidate.mnemonic == "TEST" || candidate.mnemonic == "TST") &&
            (!previous || candidate.key.address.offset > function_instructions[*previous].key.address.offset))
            previous = instruction_index;
    }
    if (!previous)
        return std::nullopt;
    return context_.address_string(function_instructions[*previous].key.address);
}

[[nodiscard]] source::GeneratedArtifactHandle
BackendSourceRpcService::generated_function_artifact(
    const core::FunctionSnapshot& function, const core::Decompilation* supplied_decompilation, bool* cache_hit,
    std::shared_ptr<const core::contracts::IProjectQuery> project_query, const JsonValue* supplied_durable_envelope,
    bool queue_missing_when_unavailable, bool force_rebuild_from_durable_input,
    source::GeneratedFunctionArtifactBuildMode build_mode,
    std::span<const core::Instruction> supplied_function_instructions,
    bool retry_completed_missing_artifact) const {
    if (cache_hit != nullptr)
        *cache_hit = false;
    auto cache_key = build_mode == source::GeneratedFunctionArtifactBuildMode::source_text
                         ? source_text_artifact_cache_key(function)
                         : source_artifact_cache_key(function);
    if (!context_.project_state.facade)
        throw RpcError{-32001, "No project is open"};
    const auto function_id = function.key.entity.value();
    telemetry::Span artifact_span{"source.function.artifact", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "source"};
    artifact_span.attribute("recode.source.function.artifact_build_mode",
                            build_mode == source::GeneratedFunctionArtifactBuildMode::source_text ? "source_text"
                                                                                                  : "complete");
    // Process-local edits can change the presentation without changing the durable native generation. They must
    // be applied while reconstructing a missing file pair from saved builder provenance.
    const bool has_process_local_overlays = has_process_local_source_overlays(function_id);
    // Durable RPC presentations do not include session-only symbol spelling. Scope these checks to the requested
    // function so one edit does not force unrelated functions to rebuild from native decompilation.
    if (has_process_local_overlays && supplied_durable_envelope == nullptr && !force_rebuild_from_durable_input) {
        // The overlay map is process-local input and the canonical sidecar cannot validate this presentation.
        if (const auto cached = context_.source_state.repository.find_artifact(cache_key)) {
            if (cache_hit != nullptr)
                *cache_hit = true;
            return cached;
        }
    }
    const auto source_generation_id = active_source_artifact_cache_generation_id_;
    const bool generation_scoped_source_text_cache =
        build_mode == source::GeneratedFunctionArtifactBuildMode::source_text && source_generation_id != 0U &&
        !has_process_local_overlays && supplied_durable_envelope == nullptr && !force_rebuild_from_durable_input;
    std::unique_lock<std::mutex> source_generation_cache_lock;
    if (generation_scoped_source_text_cache) {
        source_generation_cache_lock =
            std::unique_lock<std::mutex>{source_artifact_cache_generation_mutex(function_id)};
        cache_key += ":source-run:" + std::to_string(source_generation_id);
        if (const auto cached = context_.source_state.repository.find_artifact(cache_key)) {
            artifact_span.attribute("recode.source.function.artifact_cache_generation_id",
                                    static_cast<std::int64_t>(source_generation_id));
            artifact_span.attribute("recode.source.function.source_run_cache_hit", true);
            artifact_span.attribute("recode.source.function.artifact_source_bytes",
                                    static_cast<std::int64_t>(cached->source.size()));
            artifact_span.result("source_run_cache_hit");
            if (cache_hit != nullptr)
                *cache_hit = true;
            return cached;
        }
        artifact_span.attribute("recode.source.function.artifact_cache_generation_id",
                                static_cast<std::int64_t>(source_generation_id));
        artifact_span.attribute("recode.source.function.source_run_cache_hit", false);
    }
    std::optional<JsonValue> durable_envelope;
    std::optional<core::FunctionSignature> durable_inferred_signature;
    bool existing_artifact_needs_upgrade{};
    if (supplied_durable_envelope != nullptr) {
        // A queue publisher already owns the generation-fenced artifact even if SQLite has not exposed its row yet.
        durable_envelope = *supplied_durable_envelope;
    } else {
        // Rebuildable presentation data is part of the durable artifact envelope. Load it even when session
        // overlays are active so they can be rendered over native provenance without a second decompiler run.
        telemetry::Span durable_read_span{"source.function.durable_artifact_read", telemetry::current_operation_id(),
                                          telemetry::SpanKind::internal, "source"};
        const auto durable = context_.project_state.facade->durable_artifact(function.key.entity.value());
        if (!durable)
            throw RpcError{-32000, durable.error().message};
        durable_read_span.attribute("recode.source.function.durable_artifact_found",
                                    durable->has_value());
        if (durable->has_value()) {
            durable_read_span.attribute("recode.source.function.durable_artifact_bytes",
                                        static_cast<std::int64_t>(durable->value().artifact_json.size()));
        }
        durable_read_span.result(durable->has_value() ? "durable_artifact_loaded" : "no_durable_artifact");
        durable_read_span.end();
        // Source-only file rendering uses the durable native generation as its cache generation. Headers and
        // implementations for the same function can then reuse one bounded immutable artifact without an extra
        // durable SQLite write. A changed generation selects a different key and removes the prior entry below.
        if (build_mode == source::GeneratedFunctionArtifactBuildMode::source_text && !has_process_local_overlays &&
            !force_rebuild_from_durable_input && durable->has_value()) {
            if (!generation_scoped_source_text_cache) {
                cache_key += ":" + durable->value().input_fingerprint;
            }
        }
        // Another process can publish a different function generation while this service stays alive. A
        // fingerprint-keyed source-text hit above is safe to retain; otherwise discard older local presentations
        // only after the authoritative durable read succeeded.
        context_.source_state.repository.invalidate_function(function.key.entity.value());
        if (durable->has_value()) {
            existing_artifact_needs_upgrade = true;
            try {
                telemetry::Span envelope_parse_span{"source.function.durable_envelope_parse",
                                                    telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                    "source"};
                const auto envelope = build_mode == source::GeneratedFunctionArtifactBuildMode::source_text
                                           ? JsonValue::parse_source_materialization(
                                                 durable->value().artifact_json)
                                           : JsonValue::parse(durable->value().artifact_json);
                envelope_parse_span.attribute("recode.source.function.durable_artifact_bytes",
                                              static_cast<std::int64_t>(durable->value().artifact_json.size()));
                envelope_parse_span.result("durable_envelope_parsed");
                envelope_parse_span.end();
                if (!function.signature)
                    durable_inferred_signature = signature_from_durable_artifact(durable->value(), envelope);
                const auto* presentation = envelope.find("rpcArtifact");
                if (presentation != nullptr) {
                    if (!presentation->is_object())
                        throw RpcError{-32000, "Durable generated-function presentation is malformed"};
                    const auto* presented_source = presentation->find("source");
                    if (presented_source == nullptr || !presented_source->is_string())
                        throw RpcError{-32000, "Durable generated-function presentation has no source text"};
                    auto signature = function.signature;
                    if (!signature)
                        signature = durable_inferred_signature;
                    const bool has_current_presentation =
                        GeneratedFunctionArtifact::has_current_presentation_schema(*presentation);
                    const bool presentation_signature_matches =
                        GeneratedFunctionArtifact::source_signature_matches(*presentation, signature);
                    artifact_span.attribute("recode.source.function.durable_signature_matches_current",
                                            presentation_signature_matches);
                    if (!force_rebuild_from_durable_input && !presented_source->string().empty() &&
                        has_current_presentation && !has_process_local_overlays) {
                        const auto durable_call_targets = durable_pcode_call_targets(envelope);
                        auto dependency_query = project_query ? project_query
                                                              : context_.project_state.facade->query();
                        const auto stored_dependencies = durable_callee_source_dependencies(*presentation);
                        // Decompilation already captured the exact flow and P-Code callee set. Refresh those
                        // identities from the current query instead of reopening large listing chunks. The
                        // presentation list supports generations from before that indexed snapshot existed.
                        const auto indexed_dependencies =
                            current_callee_source_dependencies_from_index(function, dependency_query);
                        std::vector<std::string> stored_callee_identities;
                        if (stored_dependencies) {
                            stored_callee_identities.reserve(stored_dependencies->size());
                            for (const auto& dependency : *stored_dependencies)
                                stored_callee_identities.push_back(dependency.function_id);
                        }
                        const auto current_dependencies = indexed_dependencies
                            ? *indexed_dependencies
                            : stored_dependencies
                                  ? current_callee_source_dependencies_from_identities(
                                        function, dependency_query, stored_callee_identities)
                                  : current_callee_source_dependencies(function, dependency_query,
                                                                       durable_call_targets);
                        if (build_mode == source::GeneratedFunctionArtifactBuildMode::source_text) {
                            // Compare only the compact callee dependency list before taking the source-only fast
                            // path. A changed/missing dependency forces a rebuild from durable native input while
                            // avoiding restoration of debugger-only graph DTOs on the common cache hit.
                            if (stored_dependencies && *stored_dependencies == current_dependencies &&
                                presentation_signature_matches) {
                                // A durable input fingerprint covers native decompiler inputs, but editable
                                // prototypes/comments live in the canonical function snapshot and can change without
                                // changing that fingerprint. Validate the process-local source-text copy against the
                                // same current signature and dependency generation before reusing its bytes.
                                if (!generation_scoped_source_text_cache) {
                                    if (const auto cached = context_.source_state.repository.find_artifact(cache_key)) {
                                        const auto cached_presentation = cached->to_json();
                                        const bool cached_signature_matches =
                                            GeneratedFunctionArtifact::has_current_presentation_schema(
                                                cached_presentation) &&
                                            GeneratedFunctionArtifact::source_signature_matches(
                                                cached_presentation, signature);
                                        if (cached_signature_matches &&
                                            cached->callee_dependencies == current_dependencies) {
                                            artifact_span.attribute("recode.source.function.artifact_path",
                                                                    "process_source_text_cache");
                                            artifact_span.attribute(
                                                "recode.source.function.artifact_source_bytes",
                                                static_cast<std::int64_t>(cached->source.size()));
                                            artifact_span.result("process_source_text_cache_hit");
                                            if (cache_hit != nullptr)
                                                *cache_hit = true;
                                            return cached;
                                        }
                                        artifact_span.attribute(
                                            "recode.source.function.process_cache_signature_matches_current",
                                            cached_signature_matches);
                                    }
                                }
                                auto artifact = source::GeneratedFunctionArtifact::from_source_text_json(
                                    *presentation, std::move(signature), *stored_dependencies);
                                artifact_span.attribute("recode.source.function.artifact_path",
                                                        "durable_source_text_fast_path");
                                artifact_span.attribute("recode.source.function.artifact_source_bytes",
                                                        static_cast<std::int64_t>(artifact.source.size()));
                                artifact_span.result("durable_source_text_fast_path");
                                return context_.source_state.repository.get_or_create_artifact(
                                    cache_key, [&] { return std::move(artifact); });
                            }
                        } else {
                            auto artifact =
                                source::GeneratedFunctionArtifact::from_json(*presentation, std::move(signature));
                            const auto* build_input = envelope.find("rpcBuildInput");
                            const auto has_recoverable_source_map_input = [&] {
                                if (build_input == nullptr || !build_input->is_object())
                                    return false;
                                for (const auto key :
                                     {"instructionProvenance", "debugMappings", "pcodeOperations"}) {
                                    const auto* values = build_input->find(key);
                                    if (values != nullptr && values->is_array() && !values->array().empty())
                                        return true;
                                }
                                return false;
                            }();
                            const bool navigation_data_missing = artifact.instruction_mappings.empty() &&
                                                                 artifact.instruction_coverage_mappings.empty() &&
                                                                 has_recoverable_source_map_input;
                            if (artifact.callee_dependencies == current_dependencies &&
                                presentation_signature_matches &&
                                artifact.high_pcode_complete && !navigation_data_missing)
                                return context_.source_state.repository.get_or_create_artifact(
                                    cache_key, [&] { return std::move(artifact); });
                        }
                        // Source-only presentations are valid for source requests; graph requests rebuild the
                        // retained native input when dependencies changed or debugger DTOs are incomplete.
                    }
                    // Empty or older presentation text is rebuilt from durable native provenance so builder fixes
                    // take effect without repeating expensive native decompilation when rpcBuildInput is present.
                }
                // The durable task retains native provenance as well as display-only graph summaries. Defer RPC
                // artifact construction until the project lookups below are captured, then rebuild from this copy.
                if (envelope.find("rpcBuildInput") != nullptr) {
                    durable_envelope = envelope;
                }
            } catch (const RpcError&) {
                throw;
            } catch (const std::exception&) {
                throw RpcError{-32000, "Durable generated-function artifact is malformed"};
            }
        }
        if (!durable_envelope) {
            if (force_rebuild_from_durable_input)
                throw RpcError{
                    -32001,
                    "The durable function artifact has no builder input for synchronous source regeneration: " +
                        function_id};
            if (!queue_missing_when_unavailable)
                return {};
            // Reads may request native work, but only the durable queue owns execution and publication. Returning
            // a pending result keeps the RPC thread free while preserving queue retries and generation fencing.
            if (!context_.project_state.analyzed)
                throw RpcError{-32001, "Analyze the project before generating function source."};
            const auto refresh_plan = context_.materialization_service->plan_function_refresh(
                core::SourceMaterializationFunctionRefreshRequest{.function_id = function_id});
            if (!refresh_plan)
                throw RpcError{-32001, "Function source refresh could not be planned: " +
                                           refresh_plan.error().message};
            const auto queued = context_.project_state.facade->enqueue_source_materialization_refresh_plan(
                *refresh_plan, existing_artifact_needs_upgrade, 0, {}, false,
                context_.source_state.source_revision, {}, retry_completed_missing_artifact);
            if (!queued)
                throw RpcError{-32001, "Function source could not be queued for " + function_id + ": " +
                                           queued.error().message};
            throw RpcError{-32001, "Function source is queued for asynchronous generation: " + function_id};
        }
    }
    const core::Decompilation* result = supplied_decompilation;
    std::optional<core::Decompilation> restored_durable_decompilation;
    if (result == nullptr) {
        if (!durable_envelope)
            throw RpcError{-32001, "Durable generated-function input is unavailable for " + function_id};
        // Restore the requested evidence subset once so source publication avoids copying debugger-only graph
        // provenance while retaining varnodes needed for local overlays and global-name resolution.
        restored_durable_decompilation =
            source::GeneratedFunctionArtifactBuilder::restore_from_durable(function, *durable_envelope, build_mode);
        result = std::addressof(*restored_durable_decompilation);
    }

    // Pin only after native decompilation has returned: a long-lived request reader must not block the commit
    // that the decompiler itself may be waiting to observe.
    const auto live_query = project_query ? std::move(project_query) : context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin project metadata for generated function source."};
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_query_provider{
        query, context_.project_state.facade};
    // Function publication needs the types and globals referenced by this function only. Loading the complete
    // project type catalog here turns one queued function into an 82k-type walk on large imports and blocks
    // unrelated RPCs behind the backend request gate. Keep project-wide source metadata on explicit inventory
    // paths; this publisher resolves type IDs lazily from its pinned query and retains only this function's set.
    auto metadata = std::make_shared<SourceProjectMetadata>();
    metadata->project_id = context_.project_state.descriptor.id;
    metadata->project_root = context_.project_state.descriptor.rootPath;
    metadata->revision = recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider{query}.current_revision().value;
    struct FunctionTypeCache final {
        std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> descriptors;
        std::unordered_map<std::string, std::optional<std::string>> type_source_paths;
        std::size_t estimated_bytes{};
        bool budget_exceeded{};
    };
    constexpr std::size_t maximum_function_type_cache_entries{1'024U};
    constexpr std::size_t maximum_function_type_cache_bytes{8U * 1024U * 1024U};
    auto function_type_cache = std::make_shared<FunctionTypeCache>();
    function_type_cache->descriptors.reserve(64U);
    const auto find_function_type =
        [project_query_provider, function_type_cache](std::string_view type_id) -> const core::DataTypeDescriptor* {
        if (type_id.empty())
            return nullptr;
        const std::string key{type_id};
        if (const auto found = function_type_cache->descriptors.find(key);
            found != function_type_cache->descriptors.end())
            return found->second ? std::addressof(*found->second) : nullptr;
        if (function_type_cache->descriptors.size() >= maximum_function_type_cache_entries) {
            function_type_cache->budget_exceeded = true;
            return nullptr;
        }
        auto descriptor = project_query_provider.data_type(type_id);
        if (descriptor) {
            // Bound concurrent queue workers to at most 64 MiB of retained type descriptors. The estimate
            // includes nested fields, enum members, and function parameters, not only the outer vector slots.
            std::size_t estimate = sizeof(core::DataTypeDescriptor) + descriptor->id.capacity() +
                                   descriptor->name.capacity() + descriptor->namespace_name.capacity() +
                                   descriptor->fields.capacity() * sizeof(core::DataTypeField) +
                                   descriptor->enum_values.capacity() * sizeof(core::DataTypeEnumValue);
            for (const auto& field : descriptor->fields)
                estimate += field.id.capacity() + field.name.capacity() + field.comment.capacity() +
                            field.type_id.capacity() + 64U;
            for (const auto& member : descriptor->enum_values)
                estimate += member.name.capacity() + member.comment.capacity() + 48U;
            if (descriptor->function_signature) {
                estimate += sizeof(core::FunctionSignature) +
                            descriptor->function_signature->parameters.capacity() * sizeof(core::DataTypeParameter);
                for (const auto& parameter : descriptor->function_signature->parameters)
                    estimate += parameter.name.capacity() + parameter.comment.capacity() + parameter.id.capacity() +
                                parameter.type_id.capacity() + 48U;
            }
            if (estimate > maximum_function_type_cache_bytes - function_type_cache->estimated_bytes) {
                function_type_cache->budget_exceeded = true;
                return nullptr;
            }
            function_type_cache->estimated_bytes += estimate;
        }
        const auto [inserted, unused] = function_type_cache->descriptors.emplace(key, std::move(descriptor));
        static_cast<void>(unused);
        return inserted->second ? std::addressof(*inserted->second) : nullptr;
    };
    const auto find_function_type_source_path =
        [project_query_provider, function_type_cache, find_function_type](std::string_view type_id)
            -> std::optional<std::string> {
        const std::string key{type_id};
        if (const auto found = function_type_cache->type_source_paths.find(key);
            found != function_type_cache->type_source_paths.end())
            return found->second;
        const auto* type = find_function_type(type_id);
        if (type == nullptr) {
            function_type_cache->type_source_paths.emplace(key, std::nullopt);
            return std::nullopt;
        }
        const auto generic_owner = project_query_provider.generated_source_file_for_member(
            core::GeneratedSourceEntityKind::data_type, type->id, core::GeneratedSourceEntityRole::declaration);
        if (!generic_owner)
            throw RpcError{-32001,
                           "Unable to resolve generated source-file ownership: " + generic_owner.error().message};
        if (generic_owner->has_value()) {
            const auto path = std::optional<std::string>{generic_owner->value().relative_path};
            function_type_cache->type_source_paths.emplace(key, path);
            return path;
        }
        function_type_cache->type_source_paths.emplace(key, std::nullopt);
        return std::nullopt;
    };
    telemetry::Span global_context_span{"source.function.global_context", telemetry::current_operation_id(),
                                        telemetry::SpanKind::internal, "source"};
    global_context_span.attribute("recode.function.id", function.key.entity.value());
    global_context_span.attribute("recode.function.entry_address", core::format_address(function.key.entry));
    const auto global_address_index_started = std::chrono::steady_clock::now();
    std::vector<std::uint64_t> global_address_offsets;
    std::vector<std::uint64_t> constant_address_candidates;
    global_address_offsets.reserve(result->varnode_provenance.size());
    constant_address_candidates.reserve(std::min<std::size_t>(result->varnode_provenance.size(), 128U));
    for (const auto& varnode : result->varnode_provenance) {
        if (varnode.space == "ram" && !varnode.high_variable_name.empty())
            global_address_offsets.push_back(varnode.offset);
        else if (varnode.space == "const" && varnode.size >= sizeof(std::uint32_t))
            constant_address_candidates.push_back(varnode.offset);
    }
    std::ranges::sort(global_address_offsets);
    global_address_offsets.erase(std::unique(global_address_offsets.begin(), global_address_offsets.end()),
                                 global_address_offsets.end());
    std::ranges::sort(constant_address_candidates);
    constant_address_candidates.erase(
        std::unique(constant_address_candidates.begin(), constant_address_candidates.end()),
        constant_address_candidates.end());
    constexpr auto maximum_global_symbol_ranges = core::contracts::maximum_project_model_symbol_address_ranges;
    constexpr std::size_t maximum_native_global_source_bytes{64U * 1024U * 1024U};
    const auto native_global_references =
        ::recode::services::source_materialization::SourceTextRewriter::collect_native_address_global_references(
            result->c_source, maximum_native_global_source_bytes, maximum_global_symbol_ranges);
    global_context_span.attribute("recode.source.function.native_global_reference_count",
                                  static_cast<std::int64_t>(native_global_references.size()));
    std::size_t added_native_global_addresses{};
    for (const auto& [unused_name, address] : native_global_references) {
        static_cast<void>(unused_name);
        if (std::ranges::binary_search(global_address_offsets, address))
            continue;
        if (global_address_offsets.size() >= maximum_global_symbol_ranges)
            break;
        global_address_offsets.push_back(address);
        ++added_native_global_addresses;
    }
    std::ranges::sort(global_address_offsets);
    global_address_offsets.erase(std::unique(global_address_offsets.begin(), global_address_offsets.end()),
                                 global_address_offsets.end());
    global_context_span.attribute("recode.source.function.native_global_address_added_count",
                                  static_cast<std::int64_t>(added_native_global_addresses));
    if (!constant_address_candidates.empty() && global_address_offsets.size() < maximum_global_symbol_ranges) {
        // Only address constants that fall in mapped program memory can denote a global. One indexed range
        // query returns at most 512 memory regions, then binary search filters this function's candidate values.
        const core::AddressSpaceId ram_space{"ram"};
        const core::AddressRange candidate_extent{
            core::Address{ram_space, constant_address_candidates.front()},
            core::Address{ram_space, constant_address_candidates.back()}};
        auto mapped_regions = project_query_provider.memory_regions_in_range(candidate_extent, 512U);
        if (mapped_regions) {
            const auto is_mapped_address = [&](std::uint64_t offset) {
                auto region = std::ranges::upper_bound(*mapped_regions, offset, {}, [](const auto& candidate) {
                    return candidate.range.start.offset;
                });
                if (region == mapped_regions->begin())
                    return false;
                --region;
                return region->range.contains(core::Address{ram_space, offset});
            };
            const auto remaining_symbol_ranges = maximum_global_symbol_ranges - global_address_offsets.size();
            std::set<std::uint64_t> selected_offsets(global_address_offsets.begin(), global_address_offsets.end());
            std::size_t added_constant_ranges{};
            for (const auto offset : constant_address_candidates) {
                if (!is_mapped_address(offset) || !selected_offsets.emplace(offset).second)
                    continue;
                global_address_offsets.push_back(offset);
                if (++added_constant_ranges >= remaining_symbol_ranges)
                    break;
            }
        }
    }
    std::ranges::sort(global_address_offsets);
    global_address_offsets.erase(std::unique(global_address_offsets.begin(), global_address_offsets.end()),
                                 global_address_offsets.end());
    std::vector<core::Address> global_addresses;
    global_addresses.reserve(global_address_offsets.size());
    const core::AddressSpaceId ram_space{"ram"};
    for (const auto offset : global_address_offsets)
        global_addresses.emplace_back(ram_space, offset);
    const auto global_address_candidate_count =
        static_cast<std::int64_t>(std::min<std::size_t>(result->varnode_provenance.size(),
                                                        static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())));
    std::vector<std::uint64_t>{}.swap(global_address_offsets);
    global_context_span.attribute("recode.source.function.varnode_provenance_count", global_address_candidate_count);
    global_context_span.attribute(
        "recode.source.function.global_address_index_elapsed_us",
        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                              global_address_index_started)
            .count());
    const auto global_lookup_started = std::chrono::steady_clock::now();
    // P-Code often references a member or array element inside a typed global. Resolve the object that covers each
    // referenced address, then load the owning symbol at the object's start. Exact-address-only lookup loses the
    // canonical global identity for these interior references and leaves generated functions without its header.
    auto selected_data_objects = project_query_provider.data_objects_covering_addresses(global_addresses);
    if (!selected_data_objects) {
        global_context_span.fail(selected_data_objects.error(), "load_function_data_objects");
        throw RpcError{-32001,
                       "Unable to read function global data objects: " + selected_data_objects.error().message};
    }
    std::map<std::pair<std::string, std::uint64_t>, std::size_t> data_objects_by_reference_address;
    std::vector<std::size_t> data_object_order(selected_data_objects->size());
    std::iota(data_object_order.begin(), data_object_order.end(), 0U);
    std::ranges::sort(data_object_order, [&](std::size_t left, std::size_t right) {
        const auto& left_object = (*selected_data_objects)[left];
        const auto& right_object = (*selected_data_objects)[right];
        return std::tie(left_object.range.start.space, left_object.range.start.offset,
                        left_object.range.end.offset, left_object.id) <
               std::tie(right_object.range.start.space, right_object.range.start.offset,
                        right_object.range.end.offset, right_object.id);
    });
    const auto prefer_larger_object_index = [&](std::size_t left, std::size_t right) {
        const auto& left_object = (*selected_data_objects)[left];
        const auto& right_object = (*selected_data_objects)[right];
        const auto left_size = left_object.range.end.offset - left_object.range.start.offset;
        const auto right_size = right_object.range.end.offset - right_object.range.start.offset;
        if (left_size != right_size)
            return left_size > right_size;
        return left_object.id > right_object.id;
    };
    std::priority_queue<std::size_t, std::vector<std::size_t>, decltype(prefer_larger_object_index)> active_objects{
        prefer_larger_object_index};
    std::size_t next_object{};
    for (const auto& address : global_addresses) {
        while (next_object < data_object_order.size()) {
            const auto index = data_object_order[next_object];
            const auto& object = (*selected_data_objects)[index];
            if (object.range.start.space != address.space || object.range.start.offset > address.offset)
                break;
            active_objects.push(index);
            ++next_object;
        }
        while (!active_objects.empty() &&
               (*selected_data_objects)[active_objects.top()].range.end.offset < address.offset)
            active_objects.pop();
        if (!active_objects.empty())
            data_objects_by_reference_address.try_emplace({address.space.name(), address.offset},
                                                           active_objects.top());
    }
    std::vector<core::Address> global_symbol_addresses = global_addresses;
    global_symbol_addresses.reserve(global_addresses.size() + selected_data_objects->size());
    for (const auto& data_object : *selected_data_objects)
        global_symbol_addresses.push_back(data_object.range.start);
    std::ranges::sort(global_symbol_addresses);
    global_symbol_addresses.erase(std::unique(global_symbol_addresses.begin(), global_symbol_addresses.end()),
                                  global_symbol_addresses.end());
    std::vector<core::AddressRange> global_address_ranges;
    global_address_ranges.reserve(global_symbol_addresses.size());
    for (const auto& address : global_symbol_addresses)
        global_address_ranges.push_back(core::AddressRange{address, address});
    std::vector<core::Symbol> function_global_symbols;
    for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
        auto selected_symbols = project_query_provider.symbols_of_kind_in_address_ranges(kind,
                                                                                         global_address_ranges);
        if (!selected_symbols) {
            global_context_span.fail(selected_symbols.error(), "load_function_global_symbols");
            throw RpcError{-32001, "Unable to read function global symbols: " + selected_symbols.error().message};
        }
        for (auto& symbol : *selected_symbols)
            function_global_symbols.push_back(std::move(symbol));
    }
    std::vector<core::Address> native_source_label_addresses;
    native_source_label_addresses.reserve(native_global_references.size());
    std::set<std::uint64_t> native_source_label_offsets;
    for (const auto& [unused_name, address] : native_global_references) {
        static_cast<void>(unused_name);
        if (!native_source_label_offsets.emplace(address).second)
            continue;
        native_source_label_addresses.emplace_back(ram_space, address);
    }
    std::size_t generated_global_label_symbol_count{};
    if (!native_source_label_addresses.empty()) {
        // Address-label globals can exist only in durable generated-source artifacts. The indexed SQLite symbol
        // query below does not contain those artifact-only descriptors, so ask the normal identity resolver to
        // recover this bounded address set through its reverse-dependency/artifact path.
        std::vector<std::string> generated_global_ids;
        generated_global_ids.reserve(native_source_label_offsets.size());
        for (const auto offset : native_source_label_offsets) {
            std::ostringstream identity;
            identity << "global.ram.0x" << std::uppercase << std::hex << offset;
            generated_global_ids.push_back(identity.str());
        }
        std::map<std::string, core::GeneratedGlobalSymbol, std::less<>> generated_global_candidates;
        std::size_t retained_global_snapshot_hits{};
        if (const auto retained_globals = context_.source_state.repository.generated_global_symbols()) {
            for (const auto& id : generated_global_ids)
                if (const auto found = retained_globals->symbols.find(id); found != retained_globals->symbols.end()) {
                    generated_global_candidates.try_emplace(found->first, found->second);
                    ++retained_global_snapshot_hits;
                }
        }
        std::vector<std::string> cached_global_ids;
        cached_global_ids.reserve(generated_global_ids.size() - generated_global_candidates.size());
        for (const auto& id : generated_global_ids)
            if (!generated_global_candidates.contains(id))
                cached_global_ids.push_back(id);
        const auto cached_globals = context_.source_state.repository.find_cached_global_symbols(cached_global_ids);
        for (const auto& [id, global] : cached_globals)
            generated_global_candidates.try_emplace(id, global);
        std::vector<std::string> durable_fallback_ids;
        durable_fallback_ids.reserve(cached_global_ids.size() - cached_globals.size());
        for (const auto& id : cached_global_ids)
            if (!generated_global_candidates.contains(id))
                durable_fallback_ids.push_back(id);
        if (!durable_fallback_ids.empty()) {
            auto durable_globals = project_global_symbols_by_identity(query, durable_fallback_ids);
            for (auto& [id, global] : durable_globals)
                generated_global_candidates.try_emplace(id, std::move(global));
        }
        global_context_span.attribute("recode.source.function.address_label_snapshot_hit_count",
                                      static_cast<std::int64_t>(retained_global_snapshot_hits));
        global_context_span.attribute("recode.source.function.address_label_lru_hit_count",
                                      static_cast<std::int64_t>(cached_globals.size()));
        global_context_span.attribute("recode.source.function.address_label_durable_fallback_count",
                                      static_cast<std::int64_t>(durable_fallback_ids.size()));
        std::set<std::string, std::less<>> selected_symbol_ids;
        for (const auto& symbol : function_global_symbols)
            if (!symbol.id.value().empty())
                selected_symbol_ids.emplace(symbol.id.value());
        for (const auto& [unused_id, global] : generated_global_candidates) {
            static_cast<void>(unused_id);
            if (global.space != "ram" || global.id.empty() ||
                !native_source_label_offsets.contains(global.address) ||
                !selected_symbol_ids.emplace(global.id).second)
                continue;
            core::Symbol symbol;
            symbol.id = core::EntityId{global.id};
            symbol.address = core::Address{core::AddressSpaceId{global.space}, global.address};
            symbol.name = global.name;
            symbol.namespace_name = global.namespace_name;
            symbol.kind = core::SymbolKind::data;
            symbol.primary = true;
            symbol.data_type = global.type_id.empty() ? std::nullopt
                                                      : std::optional{core::DataTypeId{global.type_id}};
            symbol.namespace_id = global.namespace_id;
            function_global_symbols.push_back(std::move(symbol));
            ++generated_global_label_symbol_count;
        }
    }
    global_context_span.attribute("recode.source.function.address_label_generated_symbol_count",
                                  static_cast<std::int64_t>(generated_global_label_symbol_count));
    std::map<std::pair<std::string, std::uint64_t>, std::vector<std::size_t>> symbols_by_address;
    for (std::size_t index{}; index < function_global_symbols.size(); ++index) {
        const auto& symbol = function_global_symbols[index];
        if (symbol.address)
            symbols_by_address[{symbol.address->space.name(), symbol.address->offset}].push_back(index);
    }
    global_context_span.attribute("recode.source.function.global_address_count",
                                  static_cast<std::int64_t>(global_addresses.size()));
    global_context_span.attribute("recode.source.function.global_data_object_count",
                                  static_cast<std::int64_t>(selected_data_objects->size()));
    global_context_span.attribute("recode.source.function.global_symbol_count",
                                  static_cast<std::int64_t>(function_global_symbols.size()));
    global_context_span.attribute("recode.source.function.global_lookup_elapsed_us",
                                  std::chrono::duration_cast<std::chrono::microseconds>(
                                      std::chrono::steady_clock::now() - global_lookup_started)
                                      .count());
    global_context_span.result("function_scoped_global_context_loaded");
    global_context_span.end();
    // Native decompilation already carries the exact revision-pinned function instructions. Reuse that bounded
    // snapshot for source-map neighbor facts instead of reading and deserializing the same body chunks again.
    std::vector<core::Instruction> source_map_owned_instructions;
    std::span<const core::Instruction> source_map_instructions;
    {
        telemetry::Span source_map_span{"source.function.instruction_snapshot", telemetry::current_operation_id(),
                                        telemetry::SpanKind::internal, "source"};
        if (build_mode == source::GeneratedFunctionArtifactBuildMode::source_text) {
            source_map_span.attribute("recode.source.function.instructions_required", false);
            source_map_span.attribute("recode.source.function.instruction_count", std::int64_t{0});
            source_map_span.result("not_required_for_source_text");
            source_map_span.end();
        } else {
        const bool reused_decompiler_snapshot = result != nullptr && !result->raw_instructions.empty();
        const bool reused_report_snapshot = !reused_decompiler_snapshot &&
                                            !supplied_function_instructions.empty();
        const bool reused_instruction_provenance =
            !reused_decompiler_snapshot && !reused_report_snapshot && result != nullptr &&
            !result->instruction_provenance.empty();
        if (reused_decompiler_snapshot) {
            source_map_instructions = result->raw_instructions;
        } else if (reused_report_snapshot) {
            source_map_instructions = supplied_function_instructions;
        } else if (!reused_instruction_provenance) {
            source_map_owned_instructions = project_query_provider.instructions_in(function.body);
            source_map_instructions = source_map_owned_instructions;
        }
        source_map_span.attribute("recode.source.function.instruction_count",
                                  static_cast<std::int64_t>(source_map_instructions.size()));
        source_map_span.attribute("recode.source.function.instructions_reused_from_decompiler",
                                  reused_decompiler_snapshot);
        source_map_span.attribute("recode.source.function.instructions_reused_from_report",
                                  reused_report_snapshot);
        source_map_span.attribute("recode.source.function.instructions_reused_from_provenance",
                                  reused_instruction_provenance);
        source_map_span.attribute("recode.source.function.instruction_provenance_count",
                                  static_cast<std::int64_t>(result != nullptr
                                                                ? result->instruction_provenance.size()
                                                                : 0U));
        source_map_span.result(reused_instruction_provenance
                                   ? "listing_snapshot_skipped_provenance_available"
                                   : "function_instruction_snapshot_ready");
        source_map_span.end();
        }
    }
    std::vector<core::Address> pcode_call_targets;
    std::vector<core::Address> pcode_call_sites;
    std::vector<core::Address> pcode_indirect_call_sites;
    bool pcode_callsite_provenance_complete{};
    constexpr std::size_t maximum_pcode_call_targets{32'768U};
    std::set<core::Address> unique_pcode_call_targets;
    std::set<core::Address> unique_pcode_call_sites;
    std::set<core::Address> unique_pcode_indirect_call_sites;
    if (result->pcode_provenance.empty() && durable_envelope) {
        // Source-text restoration deliberately skips the full debugger graph. Retain just the bounded, already
        // persisted call-target and callsite addresses so source dependencies and import resolution can use the
        // decompiler's exact evidence without reopening the caller's full listing body.
        for (const auto& target : durable_pcode_call_targets(*durable_envelope)) {
            if (unique_pcode_call_targets.size() >= maximum_pcode_call_targets)
                break;
            unique_pcode_call_targets.emplace(target);
        }
        if (const auto call_sites = durable_pcode_call_sites(*durable_envelope)) {
            unique_pcode_call_sites.insert(call_sites->first.begin(), call_sites->first.end());
            unique_pcode_indirect_call_sites.insert(call_sites->second.begin(), call_sites->second.end());
            pcode_callsite_provenance_complete = true;
        }
    } else {
        pcode_callsite_provenance_complete = !result->pcode_provenance.empty();
        for (const auto& operation : result->pcode_provenance) {
            const bool indirect = operation.opcode == "CALLIND" || operation.opcode == "callind";
            const bool is_call = indirect || operation.opcode == "CALL" || operation.opcode == "call";
            if (!is_call)
                continue;
            if (operation.address_space.empty()) {
                pcode_callsite_provenance_complete = false;
            } else {
                const core::Address callsite{core::AddressSpaceId{operation.address_space}, operation.address};
                unique_pcode_call_sites.emplace(callsite);
                if (indirect)
                    unique_pcode_indirect_call_sites.emplace(callsite);
            }
            if (operation.call_target_address && operation.call_target_space &&
                unique_pcode_call_targets.size() < maximum_pcode_call_targets)
                unique_pcode_call_targets.emplace(
                    core::Address{core::AddressSpaceId{*operation.call_target_space},
                                  *operation.call_target_address});
        }
    }
    pcode_call_targets.assign(unique_pcode_call_targets.begin(), unique_pcode_call_targets.end());
    pcode_call_sites.assign(unique_pcode_call_sites.begin(), unique_pcode_call_sites.end());
    pcode_indirect_call_sites.assign(unique_pcode_indirect_call_sites.begin(),
                                     unique_pcode_indirect_call_sites.end());
    // Keep the artifact builder's mutable name maps local to this function. A bounded prefix snapshot is enough
    // for local-name fallback; the shared maps are merged below under their mutex so parallel source tasks do not
    // mutate std::map internals concurrently.
    std::map<std::string, std::string> generated_global_symbol_names;
    std::map<std::string, std::string> generated_parameter_symbol_names;
    std::map<std::string, std::string> generated_local_symbol_names;
    const auto local_symbol_prefix = function.key.entity.value() + ".local.";
    {
        std::scoped_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
        auto local_symbol = context_.source_state.local_symbol_names.lower_bound(local_symbol_prefix);
        while (local_symbol != context_.source_state.local_symbol_names.end() &&
               local_symbol->first.starts_with(local_symbol_prefix)) {
            generated_local_symbol_names.emplace(local_symbol->first, local_symbol->second);
            ++local_symbol;
        }
    }
    const auto& function_materializer = *context_.materialization_service;
    const auto function_source_text_context = generated_source_text_context(query, {}, false);
    std::size_t global_file_path_lookup_count{};
    std::int64_t global_file_path_lookup_elapsed_us{};
    source::GeneratedFunctionArtifactBuildTimings function_artifact_timings;
    const source::GeneratedFunctionArtifactBuildContext context{
        .materialization_service = std::addressof(function_materializer),
        .data_types = std::span<const core::DataTypeDescriptor>{metadata->data_types},
        .target_pointer_size = target_pointer_size(),
        .namespace_path_mappings = function_source_text_context.namespace_path_mappings,
        .data_objects = std::span<const core::DataObject>{*selected_data_objects},
        .symbols = std::span<const core::Symbol>{function_global_symbols},
        .find_data_type = find_function_type,
        .expression_type_ids_by_spelling = [project_query_provider](std::string_view text) {
            // Batch exact qualified names through the projection; declarations may retain native type spellings
            // instead of stable IDs. Keep this optional evidence bounded and local to the function's build.
            const auto spellings = source::GeneratedSourceTextBuilder::qualified_source_identifiers(text, 128U);
            std::vector<core::contracts::ProjectModelDataTypeNameOwnerCandidate> candidates;
            candidates.reserve(spellings.size());
            for (const auto& spelling : spellings) {
                const auto separator = spelling.rfind("::");
                if (separator != std::string::npos)
                    candidates.push_back({spelling.substr(separator + 2U), spelling.substr(0U, separator)});
            }
            std::map<std::string, std::string, std::less<>> ids;
            if (!candidates.empty()) {
                const auto owners = project_query_provider.data_type_name_owners_checked(candidates);
                if (owners) {
                    for (const auto& owner : *owners)
                        ids.try_emplace(owner.namespace_name + "::" + owner.name, owner.type_id);
                }
            }
            return ids;
        },
        .find_typed_global_symbol = [find_function_type, &function_global_symbols, &symbols_by_address,
                                     &data_objects_by_reference_address, &selected_data_objects](
                                        std::string_view space, std::uint64_t offset) -> const core::Symbol* {
            auto indexed_address = symbols_by_address.find({std::string{space}, offset});
            if (indexed_address == symbols_by_address.end()) {
                const auto object_address = data_objects_by_reference_address.find({std::string{space}, offset});
                if (object_address != data_objects_by_reference_address.end()) {
                    const auto& object = (*selected_data_objects)[object_address->second];
                    indexed_address = symbols_by_address.find(
                        {object.range.start.space.name(), object.range.start.offset});
                }
            }
            if (indexed_address == symbols_by_address.end())
                return nullptr;
            const core::Symbol* selected{};
            std::uint32_t selected_size = std::numeric_limits<std::uint32_t>::max();
            for (const auto symbol_index : indexed_address->second) {
                const auto& symbol = function_global_symbols[symbol_index];
                if (symbol.kind != core::SymbolKind::data || !symbol.data_type)
                    continue;
                const auto* type = find_function_type(symbol.data_type->value());
                if (type == nullptr)
                    continue;
                const auto size = type->size;
                if (size == 0U)
                    continue;
                const bool more_specific = selected == nullptr || size < selected_size;
                const bool stronger_alias = selected != nullptr && size == selected_size &&
                                            std::tie(symbol.primary, symbol.source_priority) >
                                                std::tie(selected->primary, selected->source_priority);
                const bool stable_tie_break =
                    selected != nullptr && size == selected_size &&
                    std::tie(symbol.primary, symbol.source_priority) ==
                        std::tie(selected->primary, selected->source_priority) &&
                    std::tie(symbol.name, symbol.id) < std::tie(selected->name, selected->id);
                if (more_specific || stronger_alias || stable_tie_break) {
                    selected = std::addressof(symbol);
                    selected_size = size;
                }
            }
            return selected;
        },
        .find_data_object = [&selected_data_objects, &data_objects_by_reference_address](
                                std::string_view space, std::uint64_t offset) -> const core::DataObject* {
            const auto found = data_objects_by_reference_address.find({std::string{space}, offset});
            return found == data_objects_by_reference_address.end()
                       ? nullptr
                       : std::addressof((*selected_data_objects)[found->second]);
        },
        .read_readonly_global_bytes = [query, project_query_provider,
                                       facade = context_.project_state.facade](std::uint64_t address,
                                                                              std::uint32_t size)
            -> std::optional<core::Bytes> {
            if (!query || !facade || size == 0U || size > 64U ||
                address > std::numeric_limits<std::uint64_t>::max() - (size - 1U))
                return std::nullopt;
            const core::Address start{core::AddressSpaceId{"ram"}, address};
            const core::Address end{start.space, address + size - 1U};
            const auto regions = project_query_provider.memory_regions_in_range(core::AddressRange{start, end}, 2U);
            // Never invent bytes for ambiguous storage, uninitialized ranges, or writable memory.
            if (!regions || regions->size() != 1U)
                return std::nullopt;
            const auto& region = regions->front();
            if (!region.range.contains(start) || !region.range.contains(end) || !region.initialized ||
                !region.permissions.readable || region.permissions.writable || region.permissions.executable)
                return std::nullopt;
            auto bytes = facade->read_project_memory(start, size);
            return bytes && bytes->size() == size ? std::optional{std::move(*bytes)} : std::nullopt;
        },
        .find_named_global_symbol = [&function_global_symbols, &symbols_by_address](
                                        std::string_view space, std::uint64_t offset) -> const core::Symbol* {
            const auto found = symbols_by_address.find({std::string{space}, offset});
            if (found == symbols_by_address.end())
                return nullptr;
            const core::Symbol* selected{};
            for (const auto symbol_index : found->second) {
                const auto& symbol = function_global_symbols[symbol_index];
                if (symbol.name.empty() ||
                    (symbol.kind != core::SymbolKind::data && symbol.kind != core::SymbolKind::label))
                    continue;
                const auto is_better = [&] {
                    if (selected == nullptr)
                        return true;
                    const bool candidate_is_data = symbol.kind == core::SymbolKind::data;
                    const bool selected_is_data = selected->kind == core::SymbolKind::data;
                    if (candidate_is_data != selected_is_data)
                        return candidate_is_data;
                    if (symbol.primary != selected->primary)
                        return symbol.primary;
                    if (symbol.source_priority != selected->source_priority)
                        return symbol.source_priority > selected->source_priority;
                    return std::tie(symbol.name, symbol.id) < std::tie(selected->name, selected->id);
                };
                if (is_better())
                    selected = std::addressof(symbol);
            }
            return selected;
        },
        .function_instructions = source_map_instructions,
        .variable_renames = context_.source_state.variable_renames,
        .global_renames = context_.source_state.global_renames,
        .function_renames = context_.source_state.function_renames,
        .global_type_overrides = context_.source_state.global_type_overrides,
        .local_type_overrides = context_.source_state.local_type_overrides,
        .local_variable_type_bindings = context_.source_state.local_variable_type_bindings,
        .global_symbol_names = generated_global_symbol_names,
        .parameter_symbol_names = generated_parameter_symbol_names,
        .local_symbol_names = generated_local_symbol_names,
        .signature_for_source =
            [this, query, metadata, &artifact_span](const auto& target, std::string_view source_text,
                                    bool has_hidden_return_parameter)
                -> std::optional<core::SourceMaterializationFunctionSignatureRecovery> {
                std::string declaration_name;
                bool c_linkage{};
                const bool has_authoritative_snapshot =
                    target.signature && (target.signature->source == "user" || target.signature->source == "pdb" ||
                                         target.signature->source == "imported");
                artifact_span.attribute(
                    "recode.source.function.signature_selection",
                    has_authoritative_snapshot ? "authoritative_snapshot"
                    : target.signature    ? "native_with_snapshot_metadata"
                                          : "native_decompiler");
                // Recover ABI from the original decompiler input only when the snapshot is absent or weak. User,
                // PDB, and imported prototypes remain authoritative for emitted source and retain their comments.
                // Mapping requests consume this typed result; they never parse generated C++.
                auto signature = function_signature_for_source(target, source_text, query, metadata.get(), false,
                                                               has_hidden_return_parameter, &declaration_name,
                                                               &c_linkage);
                artifact_span.attribute("recode.source.function.signature_available", signature.has_value());
                if (!signature)
                    return std::nullopt;
                return core::SourceMaterializationFunctionSignatureRecovery{
                    std::move(*signature), 0U, std::move(declaration_name), c_linkage};
            },
        .imported_function_calls = [query, &function_source_text_context, &find_function_type,
                                    queried_import_names = std::set<std::string, std::less<>>{},
                                    imported_candidates_by_name =
                                        std::map<std::string, std::vector<core::FunctionSnapshot>, std::less<>>{}](
                                       const core::FunctionSnapshot& function, std::string_view source_text,
                                       std::span<const core::FunctionSnapshot> called_functions) mutable {
            const auto imported_names = imported_names_in_source(source_text);
            if (imported_names.empty())
                return std::vector<core::SourceMaterializationImportedFunctionCall>{};

            telemetry::Span import_resolution_span{"source.function.import_name_resolution",
                                                    telemetry::current_operation_id(),
                                                    telemetry::SpanKind::internal, "source"};
            import_resolution_span.attribute("recode.function.id", function.key.entity.value());
            import_resolution_span.attribute("recode.import.source_call_count",
                                             static_cast<std::int64_t>(imported_names.size()));
            import_resolution_span.attribute("recode.import.address_candidate_count",
                                             static_cast<std::int64_t>(called_functions.size()));
            constexpr std::size_t maximum_import_name_attribute_bytes{1024U};
            const auto summarize_import_names = [&](const auto& names) {
                std::string result;
                for (const auto& [name, unused_iat] : names) {
                    static_cast<void>(unused_iat);
                    const auto separator_size = result.empty() ? 0U : 1U;
                    if (name.size() > maximum_import_name_attribute_bytes -
                                          std::min(maximum_import_name_attribute_bytes,
                                                   result.size() + separator_size))
                        break;
                    if (!result.empty())
                        result.push_back(',');
                    result.append(name);
                }
                return result;
            };
            import_resolution_span.attribute("recode.import.requested_names", summarize_import_names(imported_names));
            std::vector<std::pair<std::string, bool>> requested_iat_names;
            requested_iat_names.reserve(imported_names.size());
            for (const auto& imported_name : imported_names)
                if (imported_name.second)
                    requested_iat_names.push_back(imported_name);
            import_resolution_span.attribute("recode.import.iat_name_count",
                                             static_cast<std::int64_t>(requested_iat_names.size()));
            import_resolution_span.attribute("recode.import.iat_names", summarize_import_names(requested_iat_names));

            // Prefer callees resolved from exact call-target addresses. Decompiled C can also print a named IAT
            // call after the import table has lost its callsite edge; in that case resolve only this function's
            // bounded set of exact spellings through the indexed project-name query. The query caps results at 512
            // and does not walk unrelated functions.
            std::vector<std::string> unresolved_names;
            for (const auto& [name, unused_iat] : imported_names) {
                static_cast<void>(unused_iat);
                const bool has_address_candidate = std::ranges::any_of(called_functions, [&](const auto& candidate) {
                    return candidate.external && candidate.name == name;
                });
                if (!has_address_candidate && !queried_import_names.contains(name))
                    unresolved_names.push_back(name);
            }
            if (!unresolved_names.empty() && query) {
                const auto candidates = query->function_snapshots_by_name(unresolved_names);
                if (!candidates) {
                    import_resolution_span.fail(candidates.error(), "lookup_imported_function_names");
                    throw RpcError{-32001, "Unable to resolve imported function names from the project index: " +
                                               candidates.error().message};
                }
                for (const auto& name : unresolved_names)
                    queried_import_names.emplace(name);
                for (auto& candidate : *candidates)
                    if (candidate.external)
                        imported_candidates_by_name[candidate.name].push_back(std::move(candidate));
            }
            std::size_t unique_name_candidate_count{};
            for (const auto& [name, candidates] : imported_candidates_by_name) {
                static_cast<void>(name);
                unique_name_candidate_count += candidates.size();
            }
            import_resolution_span.attribute("recode.import.name_lookup_count",
                                             static_cast<std::int64_t>(unresolved_names.size()));
            import_resolution_span.attribute("recode.import.name_candidate_count",
                                             static_cast<std::int64_t>(unique_name_candidate_count));

            std::vector<core::SourceMaterializationImportedFunctionCall> bindings;
            bindings.reserve(imported_names.size());
            for (const auto& [name, is_iat] : imported_names) {
                const core::FunctionSnapshot* match{};
                bool ambiguous{};
                static_cast<void>(is_iat);
                std::string_view matched_identity;
                const auto consider_candidate = [&](const core::FunctionSnapshot& candidate) {
                    if (!candidate.external || candidate.name != name)
                        return;
                    const auto& identity = candidate.key.entity.value();
                    if (!matched_identity.empty() && matched_identity != identity) {
                        ambiguous = true;
                        return;
                    }
                    if (matched_identity.empty()) {
                        matched_identity = identity;
                        match = std::addressof(candidate);
                    }
                };
                for (const auto& candidate : called_functions)
                    consider_candidate(candidate);
                if (!ambiguous)
                    if (const auto found = imported_candidates_by_name.find(name);
                        found != imported_candidates_by_name.end())
                        for (const auto& candidate : found->second) {
                            consider_candidate(candidate);
                            if (ambiguous)
                                break;
                        }
                if (match == nullptr || ambiguous)
                    continue;
                const auto header = GeneratedSourceRepository::imported_library_header_relative_path(*match);
                const auto function_name = TypeRendering::source_function_identifier(match->name);
                const auto qualified_name = TypeRendering::source_qualified_function_name(
                    match->name, match->namespace_name, function_source_text_context.source_namespace_name);
                const auto separator = qualified_name.rfind("::");
                const auto function_namespace = separator == std::string::npos
                                                    ? std::string{}
                                                    : qualified_name.substr(0U, separator);
                if (header.empty() || function_name != match->name || function_namespace.empty())
                    continue;
                const auto library_end = match->namespace_name.find("::");
                const auto library_name = match->namespace_name.substr(0U, library_end);
                std::vector<std::string> parameter_type_spellings;
                std::vector<bool> typed_object_pointer_parameters;
                std::vector<bool> pointer_parameters;
                std::vector<std::string> pointer_pointee_type_spellings;
                std::vector<bool> void_pointer_parameters;
                std::vector<std::string> integral_union_member_names;
                bool pointer_return{};
                std::string return_pointer_type;
                if (match->signature) {
                    const auto resolve_aliases = [&](std::string_view id) -> const core::DataTypeDescriptor* {
                        for (std::size_t depth{}; depth < 16U && !id.empty(); ++depth) {
                            const auto* type = find_function_type(id);
                            if (type == nullptr || type->kind != core::DataTypeKind::typedef_type)
                                return type;
                            id = type->element_type;
                        }
                        return nullptr;
                    };
                    const auto* resolved_return_type = resolve_aliases(match->signature->return_type.value());
                    pointer_return = resolved_return_type != nullptr &&
                                     resolved_return_type->kind == core::DataTypeKind::pointer;
                    if (pointer_return)
                        return_pointer_type = source::GeneratedSourceTextBuilder::render_signature_type_declaration(
                            match->signature->return_type.value(), {}, function_source_text_context);
                    parameter_type_spellings.reserve(match->signature->parameters.size());
                    typed_object_pointer_parameters.reserve(match->signature->parameters.size());
                    pointer_parameters.reserve(match->signature->parameters.size());
                    pointer_pointee_type_spellings.reserve(match->signature->parameters.size());
                    void_pointer_parameters.reserve(match->signature->parameters.size());
                    integral_union_member_names.reserve(match->signature->parameters.size());
                    for (const auto& parameter : match->signature->parameters) {
                        parameter_type_spellings.push_back(
                            source::GeneratedSourceTextBuilder::render_signature_type_declaration(
                                parameter.type.value(), {}, function_source_text_context));
                        const auto* type = resolve_aliases(parameter.type.value());
                        const auto* pointee = type != nullptr && type->kind == core::DataTypeKind::pointer
                                                  ? resolve_aliases(type->element_type)
                                                  : nullptr;
                        typed_object_pointer_parameters.push_back(
                            pointee != nullptr && pointee->kind != core::DataTypeKind::void_type &&
                            pointee->kind != core::DataTypeKind::function_definition);
                        const bool is_pointer = type != nullptr && type->kind == core::DataTypeKind::pointer;
                        pointer_parameters.push_back(is_pointer);
                        pointer_pointee_type_spellings.push_back(
                            is_pointer && !type->element_type.empty()
                                ? source::GeneratedSourceTextBuilder::render_signature_type_declaration(
                                      type->element_type, {}, function_source_text_context)
                                : std::string{});
                        void_pointer_parameters.push_back(
                            pointee != nullptr && pointee->kind == core::DataTypeKind::void_type);
                        std::string integral_union_member;
                        bool ambiguous_integral_member{};
                        if (type != nullptr && type->kind == core::DataTypeKind::union_type && type->size != 0U) {
                            for (const auto& field : type->fields) {
                                if (field.offset != 0U)
                                    continue;
                                const auto* field_type = resolve_aliases(field.type_id);
                                if (field_type == nullptr || field_type->size != type->size ||
                                    (field_type->kind != core::DataTypeKind::boolean &&
                                     field_type->kind != core::DataTypeKind::signed_integer &&
                                     field_type->kind != core::DataTypeKind::unsigned_integer &&
                                     field_type->kind != core::DataTypeKind::enumeration))
                                    continue;
                                const auto member = TypeRendering::source_identifier(field.name);
                                if (member.empty())
                                    continue;
                                if (integral_union_member.empty())
                                    integral_union_member = member;
                                else if (integral_union_member != member) {
                                    ambiguous_integral_member = true;
                                    break;
                                }
                            }
                        }
                        integral_union_member_names.push_back(
                            ambiguous_integral_member ? std::string{} : std::move(integral_union_member));
                    }
                }
                bindings.push_back({name, function_namespace + "::" + function_name, library_name,
                                    header.generic_string(), std::move(parameter_type_spellings),
                                    std::move(typed_object_pointer_parameters), std::move(pointer_parameters),
                                    std::move(pointer_pointee_type_spellings), std::move(void_pointer_parameters),
                                    pointer_return, std::move(integral_union_member_names), false,
                                    std::move(return_pointer_type),
                                    match->signature ? match->signature->return_type.value() : std::string{}});
            }
            std::vector<std::pair<std::string, bool>> unresolved_import_names;
            unresolved_import_names.reserve(imported_names.size());
            std::vector<std::pair<std::string, bool>> unresolved_iat_names;
            unresolved_iat_names.reserve(requested_iat_names.size());
            for (const auto& requested : imported_names)
                if (std::ranges::none_of(bindings, [&](const auto& binding) {
                        return binding.imported_symbol_name == requested.first;
                    }))
                    unresolved_import_names.push_back(requested);
            for (const auto& requested : requested_iat_names)
                if (std::ranges::none_of(bindings, [&](const auto& binding) {
                        return binding.imported_symbol_name == requested.first;
                    }))
                    unresolved_iat_names.push_back(requested);
            import_resolution_span.attribute("recode.import.unresolved_name_count",
                                             static_cast<std::int64_t>(unresolved_import_names.size()));
            import_resolution_span.attribute("recode.import.unresolved_names",
                                             summarize_import_names(unresolved_import_names));
            import_resolution_span.attribute("recode.import.unresolved_iat_name_count",
                                             static_cast<std::int64_t>(unresolved_iat_names.size()));
            import_resolution_span.attribute("recode.import.unresolved_iat_names",
                                             summarize_import_names(unresolved_iat_names));
            if (!bindings.empty() || !imported_names.empty()) {
                import_resolution_span.attribute("recode.import.binding_count",
                                                 static_cast<std::int64_t>(bindings.size()));
                import_resolution_span.result(bindings.size() == imported_names.size()
                                                  ? "all_imports_bound"
                                                  : "some_imports_unresolved");
                telemetry::log(
                    bindings.size() == imported_names.size() ? telemetry::Severity::debug
                                                              : telemetry::Severity::warning,
                    "source", "Resolved imported calls in generated function source",
                               std::array{telemetry::Field{"recode.import.source_call_count",
                                                            static_cast<std::int64_t>(imported_names.size())},
                               telemetry::Field{"recode.import.address_candidate_count",
                                                static_cast<std::int64_t>(called_functions.size())},
                               telemetry::Field{"recode.import.binding_count",
                                                static_cast<std::int64_t>(bindings.size())}});
            }
            import_resolution_span.end();
            return bindings;
        },
        .render_function_declaration =
            [this, query](const auto& target, std::string_view source_text, const auto& signature,
                          bool has_hidden_return_parameter) {
                return source::GeneratedSourceTextBuilder::render_function_declaration(
                    target, source_text, signature, generated_source_text_context(query, {}, false),
                    has_hidden_return_parameter);
            },
        .type_name =
            [find_function_type](std::string_view type_id) {
                const auto resolver =
                    [find_function_type](std::string_view requested_id) -> std::optional<core::DataTypeDescriptor> {
                    const auto* descriptor = find_function_type(requested_id);
                    return descriptor == nullptr ? std::nullopt
                                                 : std::optional<core::DataTypeDescriptor>{*descriptor};
                };
                return TypeRendering::display_name(type_id, resolver);
            },
        .source_parameter_type = [&function_source_text_context](std::string_view id) {
            return source::GeneratedSourceTextBuilder::render_signature_type_declaration(
                id, {}, function_source_text_context, true);
        },
        .type_source_path = find_function_type_source_path,
        .source_namespace_name = function_source_text_context.source_namespace_name,
        .global_file_path = [this, query, &global_file_path_lookup_count,
                             &global_file_path_lookup_elapsed_us](const GeneratedGlobalSymbol& global) {
            const auto started = std::chrono::steady_clock::now();
            auto path = generated_global_file_path(query, global);
            ++global_file_path_lookup_count;
            global_file_path_lookup_elapsed_us += std::chrono::duration_cast<std::chrono::microseconds>(
                                                      std::chrono::steady_clock::now() - started)
                                                      .count();
            return path;
        },
        .register_name = [this](std::string_view space, std::uint64_t offset, std::uint32_t size) {
            // A missing project context can only occur while a stale artifact is being assembled; leave the
            // optional name absent so the client can retain the raw storage coordinates for diagnostics.
            if (!context_.project_state.facade)
                return std::string{};
            return context_.project_state.facade->register_name(space, offset, size);
        },
        .called_functions = [this, query, source_map_instructions, pcode_call_targets, pcode_call_sites,
                             pcode_indirect_call_sites, pcode_callsite_provenance_complete, &artifact_span](const auto& target) {
            auto callees = called_functions(target, source_map_instructions, query, pcode_call_targets,
                                             pcode_call_sites, pcode_indirect_call_sites,
                                             pcode_callsite_provenance_complete);
            // The index may have only an address/name or an old provisional ABI. Use the exact durable
            // prototype that header generation also consumes; never enqueue native work from this path.
            constexpr std::size_t maximum_durable_callee_recoveries{64U};
            std::size_t recovery_count{};
            for (auto& callee : callees) {
                if (callee.external || recovery_count >= maximum_durable_callee_recoveries)
                    continue;
                if (callee.signature) {
                    const auto& signature = *callee.signature;
                    if (signature.source == "user" || signature.source == "pdb" ||
                        signature.source == "imported")
                        continue;
                }
                ++recovery_count;
                // Preserve the weak snapshot when reconstructing the emitted signature: the source
                // declaration renderer merges archived parameter types with the native declaration.
                if (auto signature = recoverable_function_signature(callee, query, false, false, 0U, false, true))
                    callee.signature = std::move(signature);
            }
            artifact_span.attribute("recode.source.function.durable_callee_prototype_lookups",
                                    static_cast<std::int64_t>(recovery_count));
            return callees;
        },
        .function_source_relative_path =
            [this, query](const auto& target, std::string_view extension) {
                const auto role = extension == ".h" ? core::GeneratedSourceEntityRole::declaration
                                                    : core::GeneratedSourceEntityRole::definition;
                return assigned_function_source_relative_path(query, target, role);
            },
        .function_source_relative_paths = [this, query](std::span<const core::FunctionSnapshot> targets) {
            return assigned_function_source_relative_paths(query, targets);
        },
        .function_type_header_paths =
            [this, query, metadata, find_function_type_source_path](const auto& target,
                                                                    std::string_view source_text,
                                                                    const auto& signature) {
                const auto header = generated_function_header(target, source_text, signature, query, metadata);
                std::vector<std::string> paths;
                std::set<std::string, std::less<>> unique_paths;
                std::string_view remaining_lines{header};
                while (true) {
                    const auto line_end = remaining_lines.find('\n');
                    auto line = remaining_lines.substr(0U, line_end);
                    if (!line.empty() && line.back() == '\r')
                        line.remove_suffix(1U);
                    const auto first = line.find_first_not_of(" \t");
                    if (first != std::string_view::npos &&
                        std::string_view{line}.substr(first).starts_with("#include \"")) {
                        const auto path_start = line.find('"', first);
                        const auto path_end = path_start == std::string_view::npos
                                                  ? std::string_view::npos
                                                  : line.find('"', path_start + 1U);
                        if (path_start != std::string_view::npos && path_end != std::string_view::npos &&
                            path_end > path_start + 1U) {
                            auto path = std::string{line.substr(path_start + 1U, path_end - path_start - 1U)};
                            if (unique_paths.emplace(path).second)
                                paths.push_back(std::move(path));
                        }
                    }
                    if (line_end == std::string_view::npos)
                        break;
                    remaining_lines.remove_prefix(line_end + 1U);
                }
                // A function's own declaration header cannot declare types used only by its local variables.
                // Pull the owning generated header for each distinct local type into the implementation unit.
                for (const auto& variable : target.variables) {
                    if (variable.type.empty())
                        continue;
                    const auto path = find_function_type_source_path(variable.type.value());
                    if (path && unique_paths.emplace(*path).second)
                        paths.push_back(*path);
                }
                return paths;
            },
        .function_source_name =
            [](const auto& target) { return GeneratedSourceRepository::function_source_name(target); },
        .source_qualified_function_name = [&function_source_text_context](const auto& target) {
            return TypeRendering::source_qualified_function_name(
                target.name, target.namespace_name, function_source_text_context.source_namespace_name);
        },
        .append_declaration_entries =
            [this, query, &function_source_text_context](auto& entries, const auto& target,
                                                         const auto& signature, std::string_view source_text,
                                                         std::size_t search_start) {
                const auto relative_path = assigned_function_source_relative_path(
                    query, target, core::GeneratedSourceEntityRole::definition);
                append_function_declaration_source_map_entries(entries, target, signature, source_text,
                                                               search_start, query, relative_path.generic_string(),
                                                               nullptr, true, true, &function_source_text_context);
            },
        .timings = std::addressof(function_artifact_timings)};
    auto build_function = function;
    if (!build_function.namespace_id.empty()) {
        // The backend's startup function inventory may retain an older display path after a namespace rename.
        // Source presentation uses the pinned current namespace catalog by identity so the generated function
        // declaration cannot mix that cached spelling with types resolved from this current query.
        const std::array namespace_identity{build_function.namespace_id};
        const auto current_names = project_query_provider.namespace_paths_by_identity_checked(namespace_identity);
        if (!current_names)
            throw RpcError{-32001,
                           "Unable to resolve the current function namespace: " + current_names.error().message};
        const auto current_name = std::ranges::find(*current_names, build_function.namespace_id,
                                                    &core::NamespacePathMapping::namespace_id);
        if (current_name == current_names->end())
            throw RpcError{-32001, "The function namespace identity is missing from the current project catalog"};
        build_function.namespace_name = current_name->current_path;
    }
    if (!build_function.signature && !context_.source_state.local_type_signature_overrides.contains(function_id))
        build_function.signature = durable_inferred_signature;
    telemetry::Span artifact_build_span{"source.function.artifact_build", telemetry::current_operation_id(),
                                        telemetry::SpanKind::internal, "source"};
    artifact_build_span.attribute("recode.source.function.artifact_build_mode",
                                  build_mode == source::GeneratedFunctionArtifactBuildMode::source_text
                                      ? "source_text"
                                      : "complete");
    artifact_build_span.attribute("recode.function.id", build_function.key.entity.value());
    artifact_build_span.attribute("recode.function.entry_address", core::format_address(build_function.key.entry));
    auto artifact = source::GeneratedFunctionArtifactBuilder::build(build_function, *result, context, build_mode);
    artifact_build_span.attribute("recode.source.function.artifact_source_bytes",
                                  static_cast<std::int64_t>(artifact.source.size()));
    artifact_build_span.attribute("recode.source.function.global_file_path_lookup_count",
                                  static_cast<std::int64_t>(global_file_path_lookup_count));
    artifact_build_span.attribute("recode.source.function.global_file_path_lookup_elapsed_us",
                                  global_file_path_lookup_elapsed_us);
    artifact_build_span.attribute("recode.source.function.global_symbol_count",
                                  static_cast<std::int64_t>(artifact.globals.size()));
    artifact_build_span.attribute("recode.source.function.global_header_lookup_count",
                                  static_cast<std::int64_t>(global_file_path_lookup_count));
    const auto artifact_builder_elapsed_us =
        function_artifact_timings.setup_elapsed_us + function_artifact_timings.varnode_reconciliation_elapsed_us +
        function_artifact_timings.recovered_variable_reconciliation_elapsed_us +
        function_artifact_timings.initial_source_rewrite_elapsed_us +
        function_artifact_timings.global_markup_resolution_elapsed_us +
        function_artifact_timings.source_composition_elapsed_us;
    if (artifact_builder_elapsed_us >= 10'000) {
        artifact_build_span.attribute("recode.source.function.builder.total_elapsed_us",
                                      artifact_builder_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.setup_elapsed_us",
                                      function_artifact_timings.setup_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.varnode_reconciliation_elapsed_us",
                                      function_artifact_timings.varnode_reconciliation_elapsed_us);
        artifact_build_span.attribute(
            "recode.source.function.builder.recovered_variable_reconciliation_elapsed_us",
            function_artifact_timings.recovered_variable_reconciliation_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.initial_source_rewrite_elapsed_us",
                                      function_artifact_timings.initial_source_rewrite_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.global_markup_resolution_elapsed_us",
                                      function_artifact_timings.global_markup_resolution_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.source_composition_elapsed_us",
                                      function_artifact_timings.source_composition_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.final_source_edits_elapsed_us",
                                      function_artifact_timings.final_source_edits_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.called_functions_lookup_elapsed_us",
                                      function_artifact_timings.called_functions_lookup_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.function_include_resolution_elapsed_us",
                                      function_artifact_timings.function_include_resolution_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.function_namespace_resolution_elapsed_us",
                                      function_artifact_timings.function_namespace_resolution_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.current_function_header_path_elapsed_us",
                                      function_artifact_timings.current_function_header_path_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.function_type_header_paths_elapsed_us",
                                      function_artifact_timings.function_type_header_paths_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.callee_header_owner_lookup_elapsed_us",
                                      function_artifact_timings.callee_header_owner_lookup_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.callee_dependency_assembly_elapsed_us",
                                      function_artifact_timings.callee_dependency_assembly_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.callee_dependency_sort_elapsed_us",
                                      function_artifact_timings.callee_dependency_sort_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.global_include_resolution_elapsed_us",
                                      function_artifact_timings.global_include_resolution_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.compose_function_source_elapsed_us",
                                      function_artifact_timings.compose_function_source_elapsed_us);
        artifact_build_span.attribute("recode.source.function.builder.post_composition_adjustments_elapsed_us",
                                      function_artifact_timings.post_composition_adjustments_elapsed_us);
    }
    artifact_build_span.result("function_artifact_built");
    artifact_build_span.end();
    {
        std::scoped_lock symbol_names_lock{context_.source_state.symbol_names_mutex};
        for (const auto& [symbol_id, symbol_name] : generated_global_symbol_names)
            context_.source_state.global_symbol_names.try_emplace(symbol_id, symbol_name);
        for (const auto& [symbol_id, symbol_name] : generated_parameter_symbol_names)
            context_.source_state.parameter_symbol_names.try_emplace(symbol_id, symbol_name);
        for (const auto& [symbol_id, symbol_name] : generated_local_symbol_names)
            context_.source_state.local_symbol_names.try_emplace(symbol_id, symbol_name);
    }
    artifact_span.attribute("recode.source.function.type_cache_entries",
                            static_cast<std::int64_t>(function_type_cache->descriptors.size()));
    artifact_span.attribute("recode.source.function.type_cache_estimated_bytes",
                            static_cast<std::int64_t>(function_type_cache->estimated_bytes));
    artifact_span.attribute("recode.source.function.type_cache_budget_exceeded",
                            function_type_cache->budget_exceeded);
    artifact_span.attribute(
        "recode.source.function.artifact_build_mode",
        build_mode == source::GeneratedFunctionArtifactBuildMode::source_text ? "source_text" : "complete");
    if (build_mode == source::GeneratedFunctionArtifactBuildMode::source_text) {
        artifact_span.attribute("recode.source.function.artifact_path", "source_text_build");
        artifact_span.attribute("recode.source.function.artifact_source_bytes",
                                static_cast<std::int64_t>(artifact.source.size()));
        artifact_span.result("source_text_artifact_built");
        return context_.source_state.repository.get_or_create_artifact(cache_key, [&] { return std::move(artifact); });
    }
    if (!has_process_local_overlays) {
        // Presentation caching is opportunistic: source generation remains available if the sidecar is read-only,
        // while a successful update makes later clean-session source/High-Pcode reads independent of native work.
        const auto durable = context_.project_state.facade->durable_artifact(function.key.entity.value());
        if (durable && durable->has_value()) {
            const auto cached_presentation = context_.project_state.facade->cache_presentation_artifact(
                function.key.entity.value(), durable->value().input_fingerprint, artifact.to_json().stringify());
            if (!cached_presentation)
                telemetry::log(
                    telemetry::Severity::warning, "source",
                    "Generated function presentation could not be cached durably",
                    std::array{telemetry::Field{"recode.function.id", function.key.entity.value()},
                               telemetry::Field{"recode.error.code", std::string{"presentation_cache_failed"}}});
        }
    }
    artifact_span.attribute("recode.source.function.artifact_path", "complete_build");
    artifact_span.attribute("recode.source.function.artifact_source_bytes",
                            static_cast<std::int64_t>(artifact.source.size()));
    artifact_span.result("complete_artifact_built");
    return context_.source_state.repository.get_or_create_artifact(cache_key, [&] { return std::move(artifact); });
}

[[nodiscard]] std::optional<core::FunctionSignature>
BackendSourceRpcService::recovered_parameter_signature(const JsonValue::Array& source_entries, std::string_view function_id) {
    const auto prefix = std::string{function_id} + ".parameter.";
    std::map<std::size_t, core::FunctionParameter> recovered;
    for (const auto& candidate : source_entries) {
        if (!candidate.is_object())
            continue;
        const auto* entity_type = candidate.find("entityType");
        const auto* entity_id = candidate.find("entityId");
        const auto* name = candidate.find("name");
        const auto* edit_target = candidate.find("editTarget");
        if (entity_type == nullptr || !entity_type->is_string() || entity_type->string() != "parameter" ||
            entity_id == nullptr || !entity_id->is_string() || !entity_id->string().starts_with(prefix) ||
            name == nullptr || !name->is_string() || name->string().empty() ||
            (edit_target != nullptr && edit_target->is_string() && !edit_target->string().empty()))
            continue;
        const auto ordinal_text = std::string_view{entity_id->string()}.substr(prefix.size());
        std::size_t ordinal{};
        const auto [ordinal_end, ordinal_error] =
            std::from_chars(ordinal_text.data(), ordinal_text.data() + ordinal_text.size(), ordinal);
        if (ordinal_error != std::errc{} || ordinal_end != ordinal_text.data() + ordinal_text.size() ||
            ordinal > std::numeric_limits<std::uint32_t>::max())
            continue;
        std::string type_id;
        if (const auto* type = candidate.find("typeId"); type != nullptr && type->is_string())
            type_id = type->string();
        auto parameter_id = entity_id->string();
        recovered.try_emplace(ordinal, core::FunctionParameter{.name = name->string(),
                                                               .type = core::DataTypeId{type_id},
                                                               .ordinal = static_cast<std::uint32_t>(ordinal),
                                                               .id = std::move(parameter_id)});
    }
    if (recovered.empty())
        return std::nullopt;
    core::FunctionSignature signature;
    signature.parameters.reserve(recovered.size());
    for (auto& [ordinal, parameter] : recovered) {
        static_cast<void>(ordinal);
        signature.parameters.push_back(std::move(parameter));
    }
    return signature;
}

[[nodiscard]] std::vector<std::filesystem::path>
BackendSourceRpcService::assigned_function_source_relative_paths(const std::shared_ptr<const core::contracts::IProjectQuery>& query, std::span<const core::FunctionSnapshot> functions) const {
    std::vector<std::filesystem::path> paths(functions.size());
    const auto default_path = [&](const core::FunctionSnapshot& function) {
        return source::GeneratedSourceRepository::function_source_relative_path(
            function, ".h", context_.query_state.project_function_count);
    };
    if (!query) {
        std::ranges::transform(functions, paths.begin(), default_path);
        return paths;
    }
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_query_provider{query};

    constexpr std::size_t maximum_functions_per_batch =
        core::contracts::maximum_generated_source_member_owner_batch_size / 2U;
    static_assert(maximum_functions_per_batch > 0U);
    for (std::size_t offset{}; offset < functions.size(); offset += maximum_functions_per_batch) {
        const auto count = std::min(maximum_functions_per_batch, functions.size() - offset);
        const auto batch = functions.subspan(offset, count);
        std::vector<core::GeneratedSourceFileMember> members;
        members.reserve(count * 2U);
        for (const auto& function : batch) {
            members.push_back({core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                               core::GeneratedSourceEntityRole::declaration});
            members.push_back({core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                               core::GeneratedSourceEntityRole::definition});
        }
        std::ranges::sort(members);
        members.erase(std::unique(members.begin(), members.end()), members.end());
        const auto resolved = project_query_provider.generated_source_member_owners(members);
        if (!resolved)
            throw RpcError{-32001, "Unable to resolve callee source owners: " + resolved.error().message};
        std::map<core::GeneratedSourceFileMember, const core::contracts::GeneratedSourceMemberOwner*>
            owners_by_member;
        for (const auto& owner : *resolved)
            owners_by_member.emplace(owner.member, std::addressof(owner));

        for (std::size_t index{}; index < batch.size(); ++index) {
            const auto& function = batch[index];
            const core::GeneratedSourceFileMember declaration{
                core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                core::GeneratedSourceEntityRole::declaration};
            const core::GeneratedSourceFileMember definition{
                core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                core::GeneratedSourceEntityRole::definition};
            const auto declaration_owner = owners_by_member.find(declaration);
            if (declaration_owner != owners_by_member.end()) {
                paths[offset + index] = std::filesystem::path{declaration_owner->second->relative_path};
                continue;
            }
            if (owners_by_member.contains(definition))
                paths[offset + index].clear();
            else
                paths[offset + index] = default_path(function);
        }
    }
    return paths;
}

[[nodiscard]] std::filesystem::path
BackendSourceRpcService::assigned_function_source_relative_path(const std::shared_ptr<const core::contracts::IProjectQuery>& query, const core::FunctionSnapshot& function, core::GeneratedSourceEntityRole role) const {
    const auto extension = role == core::GeneratedSourceEntityRole::declaration ? ".h" : ".cpp";
    const auto default_path = source::GeneratedSourceRepository::function_source_relative_path(
        function, extension, context_.query_state.project_function_count);
    if (query) {
        recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_query_provider{
            query};
        const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::function,
                                                     function.key.entity.value(), role};
        const auto owner =
            project_query_provider.generated_source_file_for_member(member.entity_kind, member.entity_id,
                                                                     member.role);
        if (!owner)
            throw RpcError{-32001, "Unable to resolve assigned function source path: " + owner.error().message};
        if (owner->has_value())
            return std::filesystem::path{owner->value().relative_path};
        if (role == core::GeneratedSourceEntityRole::declaration) {
            const core::GeneratedSourceFileMember definition_member{core::GeneratedSourceEntityKind::function,
                                                                    function.key.entity.value(),
                                                                    core::GeneratedSourceEntityRole::definition};
            const auto definition_owner = project_query_provider.generated_source_file_for_member(
                definition_member.entity_kind, definition_member.entity_id, definition_member.role);
            if (!definition_owner)
                throw RpcError{-32001, "Unable to resolve assigned function definition path: " +
                                           definition_owner.error().message};
            if (definition_owner->has_value())
                return {};
        }
    }
    return default_path;
}

[[nodiscard]] std::vector<core::GeneratedSourceFile>
BackendSourceRpcService::ensure_function_file_layouts(const core::FunctionSnapshot& function, const std::filesystem::path& source_relative, const std::filesystem::path& header_relative) const {
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before assigning function files."};
    const auto query = context_.project_state.facade->query();
    if (!query)
        throw RpcError{-32001, "Unable to query function source ownership."};
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_query_provider{
        query, context_.project_state.facade};
    const recode::runtime::source_materialization::ProjectGeneratedArtifactProvider artifact_provider{
        context_.project_state.descriptor.rootPath};
    const auto expected_revision = project_query_provider.current_revision();
    const std::array members{
        core::GeneratedSourceFileMember{core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                                        core::GeneratedSourceEntityRole::definition},
        core::GeneratedSourceFileMember{core::GeneratedSourceEntityKind::function, function.key.entity.value(),
                                        core::GeneratedSourceEntityRole::declaration}};
    const std::array paths{source_relative.generic_string(), header_relative.generic_string()};
    std::vector<core::GeneratedSourceFile> changed;
    for (std::size_t index{}; index < members.size(); ++index) {
        if (index == 1U && header_relative.empty())
            continue;
        const auto owner = project_query_provider.generated_source_file_for_member(
            members[index].entity_kind, members[index].entity_id, members[index].role);
        if (!owner)
            throw RpcError{-32001, "Unable to resolve function file membership: " + owner.error().message};
        if (owner->has_value())
            continue;
        const auto by_path = project_query_provider.generated_source_file_by_path(paths[index]);
        if (!by_path)
            throw RpcError{-32001, "Unable to resolve function file path: " + by_path.error().message};
        core::GeneratedSourceFile file;
        if (by_path->has_value()) {
            file = by_path->value();
            const auto compatible_kind =
                index == 0U ? core::GeneratedSourceFileKind::implementation : core::GeneratedSourceFileKind::header;
            if (file.kind != compatible_kind)
                throw RpcError{-32602, "Function source path is owned by a file with an incompatible role."};
            if (std::ranges::find(file.members, members[index]) == file.members.end())
                file.members.push_back(members[index]);
        } else {
            const auto unmanaged_target = artifact_provider.regular_file_exists(paths[index]);
            if (!unmanaged_target) {
                const auto code = unmanaged_target.error().code == core::DiagnosticCode::invalid_argument ? -32602 : -32001;
                throw RpcError{code, "Unable to inspect the default generated function path: " +
                                        unmanaged_target.error().message};
            }
            if (*unmanaged_target)
                throw RpcError{-32602, "The default generated function path already contains an unmanaged file: " +
                                           paths[index]};
            file.id = "generated-source:" + paths[index];
            file.relative_path = paths[index];
            file.kind =
                index == 0U ? core::GeneratedSourceFileKind::implementation : core::GeneratedSourceFileKind::header;
            file.members.push_back(members[index]);
        }
        if (const auto invalid = core::validate_generated_source_file(file))
            throw RpcError{-32602, *invalid};
        changed.push_back(std::move(file));
    }
    if (!changed.empty()) {
        const auto committed = context_.project_state.facade->mutate_generated_source_files(
            std::move(changed), {}, expected_revision);
        if (!committed)
            throw RpcError{-32001, "Unable to persist function file ownership: " + committed.error().message};
        if (committed->value > expected_revision.value)
            context_.source_state.generated_function_layout_revision.fetch_add(
                committed->value - expected_revision.value, std::memory_order_release);
    }
    const auto updated_query = context_.project_state.facade->query();
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider updated_query_provider{
        updated_query, context_.project_state.facade};
    std::vector<core::GeneratedSourceFile> result;
    result.reserve(2U);
    for (std::size_t index{}; index < members.size(); ++index) {
        if (index == 1U && header_relative.empty())
            continue;
        const auto& member = members[index];
        const auto owner = updated_query_provider.generated_source_file_for_member(
            member.entity_kind, member.entity_id, member.role);
        if (!owner)
            throw RpcError{-32001, "Unable to reload function file ownership: " + owner.error().message};
        if (!owner->has_value())
            throw RpcError{-32001, "Function file ownership was not persisted."};
        result.push_back(owner->value());
    }
    return result;
}

void BackendSourceRpcService::publish_grouped_function_implementation_file(const core::GeneratedSourceFile& file, std::optional<core::GeneratedSourceFileMember> replacement_member, std::string_view replacement_text, const std::map<std::string, source::GeneratedArtifactHandle, std::less<>>* replacement_sources, bool queue_missing_function_artifacts, const std::unordered_set<std::string>* superseded_function_header_paths) const {
    telemetry::Span prepare_span{"source.function.implementation.prepare", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "source"};
    prepare_span.attribute("recode.source.file.member_count", static_cast<std::int64_t>(file.members.size()));
    if (file.kind != core::GeneratedSourceFileKind::implementation)
        throw RpcError{-32602, "Grouped function definitions require a generated .cpp file."};
    std::vector<std::string> function_ids;
    function_ids.reserve(file.members.size());
    core::GeneratedSourceFile function_file = file;
    std::erase_if(function_file.members, [&](const auto& member) {
        if (member.entity_kind == core::GeneratedSourceEntityKind::function &&
            member.role == core::GeneratedSourceEntityRole::definition) {
            function_ids.push_back(member.entity_id);
            return false;
        }
        if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
            member.role == core::GeneratedSourceEntityRole::definition)
            return true;
        throw RpcError{-32602, "Implementation files support function and global definition members."};
    });
    if (function_ids.empty())
        throw RpcError{-32602, "Grouped implementation publication requires at least one function member."};
    if (!context_.project_state.facade)
        throw RpcError{-32001, "A project must be open before publishing a generated implementation."};
    const auto live_query = context_.project_state.facade->query();
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if (!query)
        throw RpcError{-32001, "Unable to pin the generated implementation's project query."};
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_query_provider{
        query, context_.project_state.facade};

    core::SourceMaterializationInput input;
    input.project_id = context_.project_state.descriptor.id;
    input.project_revision = recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider{query}.current_revision().value;
    input.target_pointer_size = target_pointer_size();
    input.target_wchar_size = target_wchar_size();
    input.builtin_user_operation_names = context_.project_state.facade->user_operation_names();
    const auto overlay_revision = source_version();
    input.file_generation = std::max<std::uint64_t>(1U, overlay_revision);
    input.overlay_revision = overlay_revision;
    input.file = function_file;
    input.source_identity = {file.id};
    input.include_paired_header = false; // Prepared artifacts already contain the exact per-function headers.
    input.include_source_map = true; // Persist the physical-file map at generation time; RPC must not realign it later.
    input.functions.reserve(function_ids.size());
    constexpr auto batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
    telemetry::Span function_snapshot_span{"source.function.implementation.function_snapshot_read",
                                           telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                           "source"};
    for (std::size_t offset{}; offset < function_ids.size(); offset += batch_size) {
        const auto count = std::min(batch_size, function_ids.size() - offset);
        const auto selected = project_query_provider.function_snapshots_by_identity(
            std::span<const std::string>{function_ids}.subspan(offset, count));
        if (!selected)
            throw RpcError{-32001, "Unable to read functions owned by the generated implementation: " +
                                       selected.error().message};
        input.functions.insert(input.functions.end(), selected->begin(), selected->end());
    }
    function_snapshot_span.attribute("recode.source.file.function_count",
                                     static_cast<std::int64_t>(input.functions.size()));
    function_snapshot_span.result("function_snapshots_loaded");
    function_snapshot_span.end();
    telemetry::Span function_dependency_span{"source.function.implementation.function_dependencies",
                                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                             "source"};
    function_dependency_span.attribute("recode.source.file.function_count",
                                       static_cast<std::int64_t>(input.function_dependencies.size()));
    function_dependency_span.result("function_dependencies_loaded");
    function_dependency_span.end();
    if (input.functions.size() != function_ids.size())
        throw RpcError{-32001, "A function assigned to the generated implementation no longer exists."};
    constexpr std::size_t maximum_implementation_global_roots{16384U};
    std::vector<std::string> global_dependency_ids;
    std::unordered_set<std::string> global_dependency_ids_seen;
    for (const auto& snapshot : input.function_dependencies)
        for (const auto& dependency : snapshot.dependencies) {
            if (dependency.entity_kind != core::SourceDependencyEntityKind::global_symbol ||
                dependency.entity_id.empty() || !global_dependency_ids_seen.emplace(dependency.entity_id).second)
                continue;
            if (global_dependency_ids.size() >= maximum_implementation_global_roots)
                throw RpcError{-32001, "Implementation global dependencies exceed the 16,384-symbol source budget."};
            global_dependency_ids.push_back(dependency.entity_id);
        }
    constexpr auto global_lookup_batch_size =
        core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
    for (std::size_t offset{}; offset < global_dependency_ids.size(); offset += global_lookup_batch_size) {
        const auto count = std::min(global_lookup_batch_size, global_dependency_ids.size() - offset);
        auto resolved = project_global_symbols_by_identity(
            query, std::span<const std::string>{global_dependency_ids}.subspan(offset, count));
        apply_global_symbol_overlays(resolved);
        for (auto& [id, global] : resolved) {
            static_cast<void>(id);
            input.globals.push_back(std::move(global));
        }
    }
    const auto function_source_text_context = generated_source_text_context(query, {}, false);
    const auto resolved_function_namespace = [&function_source_text_context](
                                                 const core::FunctionSnapshot& function) {
        const auto qualified_name = TypeRendering::source_qualified_function_name(
            function.name, function.namespace_name, function_source_text_context.source_namespace_name);
        const auto separator = qualified_name.rfind("::");
        return separator == std::string::npos ? std::string{} : qualified_name.substr(0U, separator);
    };

    std::vector<core::GeneratedSourceFileMember> declaration_members;
    declaration_members.reserve(function_ids.size());
    for (const auto& function_id : function_ids)
        declaration_members.push_back(
            {core::GeneratedSourceEntityKind::function, function_id, core::GeneratedSourceEntityRole::declaration});
    std::unordered_map<std::string, std::string> current_header_paths_by_id;
    constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
    for (std::size_t offset{}; offset < declaration_members.size(); offset += owner_batch_size) {
        const auto count = std::min(owner_batch_size, declaration_members.size() - offset);
        const auto owners = project_query_provider.generated_source_member_owners(
            std::span<const core::GeneratedSourceFileMember>{declaration_members}.subspan(offset, count));
        if (!owners)
            throw RpcError{-32001, "Unable to resolve current function declaration headers for the generated "
                                   "implementation: " +
                                       owners.error().message};
        for (const auto& owner : *owners) {
            if (owner.file_id.empty() || owner.relative_path.empty())
                throw RpcError{-32001, "A function declaration owner has no stable generated-header identity."};
            const auto [path, inserted] = current_header_paths_by_id.emplace(owner.file_id, owner.relative_path);
            if (!inserted && path->second != owner.relative_path)
                throw RpcError{-32001, "A generated-header identity resolves to conflicting paths."};
        }
    }
    std::unordered_set<std::string> added_header_ids;
    added_header_ids.reserve(current_header_paths_by_id.size());
    input.dependency_files.reserve(current_header_paths_by_id.size());
    std::set<std::string, std::less<>> dependency_header_paths;
    for (const auto& [file_id, relative_path] : current_header_paths_by_id) {
        if (!added_header_ids.emplace(file_id).second)
            continue;
        core::GeneratedSourceFile dependency;
        dependency.id = file_id;
        dependency.relative_path = relative_path;
        dependency.kind = core::GeneratedSourceFileKind::header;
        dependency_header_paths.emplace(std::filesystem::path{relative_path}.generic_string());
        input.dependency_files.push_back(std::move(dependency));
    }

    std::unordered_map<std::string, const core::FunctionSnapshot*> functions_by_id;
    functions_by_id.reserve(input.functions.size());
    for (const auto& function : input.functions)
        functions_by_id.emplace(function.key.entity.value(), std::addressof(function));
    input.function_artifacts.reserve(file.members.size());
    constexpr std::size_t maximum_implementation_type_roots{8192U};
    std::vector<std::string> native_callee_function_ids;
    native_callee_function_ids.reserve(
        std::min(file.members.size(), maximum_implementation_type_roots));
    std::unordered_set<std::string> native_callee_function_ids_seen;
    const auto collect_native_callee_functions = [&](const auto& callees) {
        for (const auto& callee : callees) {
            if (callee.function_id.empty() || functions_by_id.contains(callee.function_id) ||
                !native_callee_function_ids_seen.emplace(callee.function_id).second)
                continue;
            if (native_callee_function_ids.size() >= maximum_implementation_type_roots)
                throw RpcError{-32001, "Native direct callees exceed the 8,192-function source budget."};
            native_callee_function_ids.push_back(callee.function_id);
        }
    };
    std::vector<std::string> native_local_type_ids;
    std::vector<std::string> native_local_type_spellings;
    native_local_type_ids.reserve(std::min(file.members.size(), maximum_implementation_type_roots));
    native_local_type_spellings.reserve(std::min(file.members.size(), maximum_implementation_type_roots));
    std::unordered_set<std::string> native_local_type_ids_seen;
    std::unordered_set<std::string> native_local_type_spellings_seen;
    const auto collect_local_type_roots = [&](const JsonValue::Array& local_types) {
        for (const auto& local : local_types) {
            if (!local.is_object())
                continue;
            const auto* type_id = local.find("typeId");
            if (type_id != nullptr && type_id->is_string() && !type_id->string().empty() &&
                native_local_type_ids_seen.emplace(type_id->string()).second) {
                if (native_local_type_ids.size() >= maximum_implementation_type_roots)
                    throw RpcError{-32001, "Native local types exceed the 8,192-type source budget."};
                native_local_type_ids.push_back(type_id->string());
            }
            const auto* display_type = local.find("displayType");
            if (display_type == nullptr || !display_type->is_string() || display_type->string().empty())
                display_type = type_id;
            if (display_type == nullptr || !display_type->is_string() || display_type->string().empty() ||
                !native_local_type_spellings_seen.emplace(display_type->string()).second)
                continue;
            if (native_local_type_spellings.size() >= maximum_implementation_type_roots)
                throw RpcError{-32001, "Native local type names exceed the 8,192-name source budget."};
            native_local_type_spellings.push_back(display_type->string());
        }
    };
    const auto collect_native_local_types = [&](const source::GeneratedFunctionArtifact& artifact) {
        collect_local_type_roots(artifact.source_local_types);
        // Older durable presentations retain the expanded debugger-local list but predate compact source roots.
        collect_local_type_roots(artifact.high_pcode_local_variables);
        for (auto& spelling : recode::services::source_materialization::SourceTextRewriter::
                 collect_simple_c_style_cast_type_spellings(
                 artifact.source, 72U * 1024U * 1024U)) {
            if (!native_local_type_spellings_seen.emplace(spelling).second)
                continue;
            if (native_local_type_spellings.size() >= maximum_implementation_type_roots)
                throw RpcError{-32001, "Native cast type names exceed the 8,192-name source budget."};
            native_local_type_spellings.push_back(std::move(spelling));
        }
    };
    // When declarations or a structure move to shared files, an immutable native artifact may retain includes for
    // their former owners. The current declaration owner is already included for this implementation, so suppress
    // those stale paths while retaining headers for external callees and types.
    const auto omit_intra_file_callee_includes = [&](std::string_view source_text, const auto& callees,
                                                     const core::FunctionSnapshot& function) {
        std::unordered_set<std::string> omitted_paths;
        // A moved function's immutable artifact still names the standalone header that owned its declaration
        // before grouping. The shared implementation already includes its paired group header, so keeping this
        // self-header can pull in another obsolete declaration owner through that stale file.
        const auto own_header_name = GeneratedSourceRepository::function_source_name(function) + ".h";
        if (superseded_function_header_paths != nullptr)
            omitted_paths.insert(superseded_function_header_paths->begin(),
                                 superseded_function_header_paths->end());
        for (const auto& callee : callees)
            if (functions_by_id.contains(callee.function_id) && !callee.header_path.empty())
                omitted_paths.emplace(std::filesystem::path{callee.header_path}.generic_string());
        if (omitted_paths.empty())
            return std::string{source_text};

        std::string filtered;
        filtered.reserve(source_text.size());
        for (std::size_t line_begin{}; line_begin < source_text.size();) {
            const auto newline = source_text.find('\n', line_begin);
            const auto line_end = newline == std::string_view::npos ? source_text.size() : newline;
            const auto line = source_text.substr(line_begin, line_end - line_begin);
            const auto first = line.find_first_not_of(" \t\r");
            bool omit_line{};
            if (first != std::string_view::npos && line.substr(first).starts_with("#include")) {
                const auto directive = line.substr(first);
                const auto quote_begin = directive.find('"');
                const auto quote_end = quote_begin == std::string_view::npos
                                           ? std::string_view::npos
                                           : directive.find('"', quote_begin + 1U);
                if (quote_begin != std::string_view::npos && quote_end != std::string_view::npos) {
                    const auto include_path = std::filesystem::path{
                        directive.substr(quote_begin + 1U, quote_end - quote_begin - 1U)}.generic_string();
                    omit_line = omitted_paths.contains(include_path) ||
                                (include_path.starts_with("functions/") &&
                                 std::filesystem::path{include_path}.filename() == own_header_name);
                }
            }
            if (!omit_line) {
                filtered.append(line);
                if (newline != std::string_view::npos)
                    filtered.push_back('\n');
            }
            line_begin = newline == std::string_view::npos ? source_text.size() : newline + 1U;
        }
        return filtered;
    };
    telemetry::Span function_artifact_span{"source.function.implementation.function_artifacts",
                                           telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                           "source"};
    function_artifact_span.attribute("recode.source.function.artifact_build_mode", "source_text");
    std::size_t function_artifact_source_bytes{};
    std::map<std::string, core::GeneratedGlobalSymbol, std::less<>> implementation_globals_by_id;
    const auto collect_implementation_globals = [&](const source::GeneratedFunctionArtifact& artifact) {
        for (const auto& global : artifact.globals) {
            if (global.id.empty())
                continue;
            const auto [existing, inserted] = implementation_globals_by_id.emplace(global.id, global);
            if (implementation_globals_by_id.size() > maximum_implementation_type_roots)
                throw RpcError{-32001, "Implementation global roots exceed the 8,192-global source budget."};
            if (!inserted && (existing->second.name != global.name || existing->second.type_id != global.type_id ||
                              existing->second.space != global.space || existing->second.address != global.address ||
                              existing->second.size != global.size ||
                              existing->second.namespace_name != global.namespace_name))
                throw RpcError{-32001, "Generated function artifacts disagree about a referenced global symbol."};
        }
    };
    const auto append_function_artifact = [&](std::string_view function_id,
                                              const source::GeneratedFunctionArtifact& artifact,
                                              std::string source_text,
                                              const core::FunctionSnapshot& function) {
        core::SourceMaterializationFunctionArtifact selected;
        selected.function_id = function_id;
        selected.source = std::move(source_text);
        selected.signature = artifact.signature;
        selected.c_linkage = artifact.c_linkage;
        auto emitted_name = function.name;
        if (const auto rename = context_.source_state.function_renames.find(std::string{function_id});
            rename != context_.source_state.function_renames.end())
            emitted_name = rename->second.second;
        emitted_name = context_.materialization_service->source_function_identifier(emitted_name);
        selected.emitted_qualified_name = TypeRendering::source_qualified_function_name(
            emitted_name, resolved_function_namespace(function));
        selected.imported_function_calls = artifact.imported_function_calls;
        for (const auto& binding : selected.imported_function_calls)
            if (!binding.library_header_path.empty())
                selected.imported_library_header_paths.push_back(binding.library_header_path);
        std::ranges::sort(selected.imported_library_header_paths);
        selected.imported_library_header_paths.erase(
            std::unique(selected.imported_library_header_paths.begin(),
                        selected.imported_library_header_paths.end()),
            selected.imported_library_header_paths.end());
        selected.resolved_namespace = resolved_function_namespace(function);
        selected.has_hidden_return_parameter = artifact.has_hidden_return_parameter;
        function_artifact_source_bytes += artifact.source.size();
        collect_implementation_globals(artifact);
        input.function_artifacts.push_back(std::move(selected));
    };
    // Global definitions share an implementation file with functions, but only function members are
    // backed by FunctionSnapshot records. Iterate the filtered function-only view here; the original
    // file membership is still needed later when the materializer emits global definitions.
    for (const auto& member : function_file.members) {
        const auto function = functions_by_id.find(member.entity_id);
        if (function == functions_by_id.end())
            throw RpcError{-32001, "A function assigned to the generated implementation could not be loaded."};
        if (replacement_sources != nullptr) {
            if (const auto prepared = replacement_sources->find(member.entity_id);
                prepared != replacement_sources->end()) {
                if (!prepared->second)
                    throw RpcError{-32001,
                                   "A prepared function artifact is unavailable for implementation output."};
                const auto& artifact = *prepared->second;
                collect_native_local_types(artifact);
                collect_native_callee_functions(artifact.callee_dependencies);
                append_function_artifact(
                    member.entity_id, artifact,
                    omit_intra_file_callee_includes(artifact.source, artifact.callee_dependencies,
                                                    *function->second),
                    *function->second);
                continue;
            }
        }
        if (replacement_member && *replacement_member == member && !replacement_text.empty()) {
            input.function_artifacts.push_back(
                {member.entity_id, std::string{replacement_text}, function->second->signature,
                 {}, {},
                 resolved_function_namespace(*function->second)});
            continue;
        }
        const auto artifact = generated_function_artifact(*function->second, nullptr, nullptr, query, nullptr,
                                                          queue_missing_function_artifacts, false,
                                                          source::GeneratedFunctionArtifactBuildMode::source_text,
                                                          {}, queue_missing_function_artifacts);
        if (!artifact || artifact->source.empty())
            throw MissingGeneratedFunctionArtifact{member.entity_id, "implementation"};
        collect_native_local_types(*artifact);
        collect_native_callee_functions(artifact->callee_dependencies);
        append_function_artifact(
            member.entity_id, *artifact,
            omit_intra_file_callee_includes(artifact->source, artifact->callee_dependencies, *function->second),
            *function->second);
        for (const auto& callee : artifact->callee_dependencies) {
            if (functions_by_id.contains(callee.function_id) || callee.header_path.empty())
                continue;
            const std::filesystem::path callee_header{callee.header_path};
            if (callee_header.is_absolute() || callee_header.has_root_name() || callee_header.has_root_directory() ||
                callee_header.extension() != ".h" ||
                std::ranges::any_of(callee_header, [](const auto& component) {
                    return component == "." || component == "..";
                }))
                throw RpcError{-32001, "A function source artifact contains an invalid callee header path."};
            const auto relative_path = callee_header.lexically_normal().generic_string();
            if (!dependency_header_paths.emplace(relative_path).second)
                continue;
            core::GeneratedSourceFile dependency;
            dependency.id = "generated-source:" + relative_path;
            dependency.relative_path = relative_path;
            dependency.kind = core::GeneratedSourceFileKind::header;
            input.dependency_files.push_back(std::move(dependency));
        }
    }
    function_artifact_span.attribute("recode.source.file.artifact_count",
                                     static_cast<std::int64_t>(input.function_artifacts.size()));
    function_artifact_span.attribute("recode.source.file.artifact_source_bytes",
                                     static_cast<std::int64_t>(function_artifact_source_bytes));
    function_artifact_span.result("source_text_artifacts_loaded");
    function_artifact_span.end();

    // Implementation artifacts can introduce local-variable types that do not appear in a function prototype.
    // Load those direct roots and their bounded type closure so the renderer can normalize native type spellings
    // and include the owning generated headers. This remains file-local and uses indexed identity lookups.
    std::vector<std::string> pending_type_ids;
    std::unordered_set<std::string> owner_type_ids;
    std::size_t local_type_override_count{};
    const auto enqueue_type = [&](std::string_view type_id) {
        if (type_id.empty() || !owner_type_ids.emplace(type_id).second)
            return;
        if (owner_type_ids.size() > maximum_implementation_type_roots)
            throw RpcError{-32001, "Implementation type roots exceed the 8,192-type source budget."};
        pending_type_ids.emplace_back(type_id);
    };
    for (const auto& function : input.functions) {
        if (function.signature) {
            enqueue_type(function.signature->return_type.value());
            for (const auto& parameter : function.signature->parameters)
                enqueue_type(parameter.type.value());
        }
        for (const auto& variable : function.variables)
            enqueue_type(variable.type.value());
    }
    input.globals.reserve(implementation_globals_by_id.size());
    for (const auto& [global_id, global] : implementation_globals_by_id) {
        static_cast<void>(global_id);
        input.globals.push_back(global);
        enqueue_type(global.type_id);
    }
    {
        std::shared_lock local_type_lock{context_.source_state.symbol_names_mutex};
        for (const auto& function : input.functions) {
            const auto local_prefix = function.key.entity.value() + ".local.";
            auto override = context_.source_state.local_type_overrides.lower_bound(local_prefix);
            while (override != context_.source_state.local_type_overrides.end() &&
                   override->first.starts_with(local_prefix)) {
                enqueue_type(override->second);
                ++local_type_override_count;
                ++override;
            }
            auto binding = context_.source_state.local_variable_type_bindings.lower_bound(local_prefix);
            while (binding != context_.source_state.local_variable_type_bindings.end() &&
                   binding->first.starts_with(local_prefix)) {
                enqueue_type(binding->second.type.value());
                ++binding;
            }
        }
    }
    for (const auto& artifact : input.function_artifacts) {
        if (!artifact.signature)
            continue;
        enqueue_type(artifact.signature->return_type.value());
        for (const auto& parameter : artifact.signature->parameters)
            enqueue_type(parameter.type.value());
    }
    // Native C bodies can retain a cast spelling from a direct callee's C signature, while its generated header
    // uses a collision-resolved C++ alias (for example `__crt_locale_pointers` versus `__crt_locale_pointers_`).
    // Include just the already-recorded direct callees' signature types in the bounded renderer closure so the
    // existing token-aware source rewrite can adapt that cast to the same spelling as the declaration.
    constexpr auto callee_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
    for (std::size_t offset{}; offset < native_callee_function_ids.size(); offset += callee_batch_size) {
        const auto count = std::min(callee_batch_size, native_callee_function_ids.size() - offset);
        const auto selected = project_query_provider.function_snapshots_by_identity(
            std::span<const std::string>{native_callee_function_ids}.subspan(offset, count));
        if (!selected)
            throw RpcError{-32001, "Unable to load direct callee signatures for implementation type rendering: " +
                                       selected.error().message};
        // Process one identity batch at a time; do not retain whole callee snapshots just to carry their ABI roots.
        for (const auto& callee : *selected) {
            if (!callee.signature)
                continue;
            enqueue_type(callee.signature->return_type.value());
            for (const auto& parameter : callee.signature->parameters)
                enqueue_type(parameter.type.value());
        }
    }
    for (const auto& type_id : native_local_type_ids)
        enqueue_type(type_id);
    const auto type_name_candidates = native_type_name_candidates(native_local_type_spellings,
                                                                   input.function_artifacts);
    if (!type_name_candidates.empty()) {
        const auto type_owners = project_query_provider.data_type_name_owners_checked(type_name_candidates);
        if (!type_owners)
            throw RpcError{-32001, "Unable to resolve native implementation types: " + type_owners.error().message};
        for (const auto& owner : *type_owners)
            enqueue_type(owner.type_id);
    }
    if (!pending_type_ids.empty()) {
        telemetry::Span type_dependency_span{"source.function.implementation.type_dependency_prefetch",
                                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                             "source"};
        std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> type_cache;
        type_cache.reserve(std::min<std::size_t>(50'000U, pending_type_ids.size() * 2U));
        std::size_t batch_count{};
        std::size_t requested_count{};
        std::size_t result_count{};
        std::size_t fallback_lookup_count{};
        prefetch_type_descriptor_closure(query, owner_type_ids, std::move(pending_type_ids), type_cache,
                                         type_dependency_span, batch_count, requested_count, result_count,
                                         fallback_lookup_count);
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
        auto type_files = source_files_for_type_dependencies(query, emitted_type_ids);
        if (!type_files)
            throw RpcError{-32001, "Unable to resolve implementation type headers: " + type_files.error().message};
        input.generated_source_files = std::move(*type_files);
        // Type headers were generated from the complete project-wide dependency graph. The small closure used
        // here can produce a different cycle-breaking cut, so recomputing omissions from this subset is not
        // sufficient to describe byte-backed fields already present in those headers. Reuse the published plan,
        // restricted to the headers in this function's bounded type closure.
        if (const auto metadata = cached_source_project_metadata(query)) {
            std::unordered_set<std::string> selected_type_paths;
            selected_type_paths.reserve(input.generated_source_files.size());
            for (const auto& type_file : input.generated_source_files)
                selected_type_paths.emplace(std::filesystem::path{type_file.relative_path}.generic_string());
            for (const auto& [owner_path, omitted_paths] : metadata->omitted_header_dependencies) {
                const auto normalized_owner = std::filesystem::path{owner_path}.generic_string();
                if (!selected_type_paths.contains(normalized_owner))
                    continue;
                for (const auto& omitted_path : omitted_paths) {
                    const auto normalized_omitted = std::filesystem::path{omitted_path}.generic_string();
                    if (selected_type_paths.contains(normalized_omitted))
                        input.omitted_header_dependencies[normalized_owner].emplace(normalized_omitted);
                }
            }
        }
        for (const auto& type_file : input.generated_source_files) {
            if (type_file.kind != core::GeneratedSourceFileKind::header)
                throw RpcError{-32001, "An implementation type dependency resolved to a non-header file."};
            const auto path = std::filesystem::path{type_file.relative_path}.generic_string();
            if (path.empty() || !dependency_header_paths.emplace(path).second)
                continue;
            input.dependency_files.push_back(type_file);
        }
        const auto primitive = project_query_provider.generated_source_file("generated-source:types/builtins.h");
        if (!primitive)
            throw RpcError{-32001, "Unable to resolve the implementation primitive header: " +
                                       primitive.error().message};
        if (primitive->has_value() && std::ranges::none_of(input.generated_source_files, [&](const auto& current) {
                return current.id == primitive->value().id;
            }))
            input.generated_source_files.push_back(std::move(**primitive));
        type_dependency_span.attribute("recode.source.type_dependency.root_count",
                                       static_cast<std::int64_t>(owner_type_ids.size()));
        type_dependency_span.attribute("recode.source.type_dependency.local_type_override_count",
                                       static_cast<std::int64_t>(local_type_override_count));
        type_dependency_span.attribute("recode.source.type_dependency.native_local_type_name_count",
                                       static_cast<std::int64_t>(type_name_candidates.size()));
        type_dependency_span.attribute("recode.source.type_dependency.descriptor_count",
                                       static_cast<std::int64_t>(input.types.size()));
        type_dependency_span.attribute("recode.source.type_dependency.file_count",
                                       static_cast<std::int64_t>(input.generated_source_files.size()));
        type_dependency_span.attribute("recode.source.type_dependency.batch_count",
                                       static_cast<std::int64_t>(batch_count));
        type_dependency_span.attribute("recode.source.type_dependency.requested_count",
                                       static_cast<std::int64_t>(requested_count));
        type_dependency_span.attribute("recode.source.type_dependency.result_count",
                                       static_cast<std::int64_t>(result_count));
        type_dependency_span.attribute("recode.source.type_dependency.fallback_lookup_count",
                                       static_cast<std::int64_t>(fallback_lookup_count));
        type_dependency_span.result("bounded_implementation_type_closure_loaded");
        type_dependency_span.end();
    }

    std::set<std::string, std::less<>> referenced_function_headers;
    for (const auto& artifact : input.function_artifacts) {
        std::string_view remaining_lines{artifact.source};
        while (true) {
            const auto line_end = remaining_lines.find('\n');
            auto line = remaining_lines.substr(0U, line_end);
            if (!line.empty() && line.back() == '\r')
                line.remove_suffix(1U);
            const auto first = line.find_first_not_of(" \t");
            if (first != std::string_view::npos &&
                std::string_view{line}.substr(first).starts_with("#include")) {
                const auto include = line.substr(first);
                const auto quote_start = include.find('"');
                const auto quote_end = quote_start == std::string_view::npos ? std::string_view::npos
                                                                             : include.find('"', quote_start + 1U);
                if (quote_start != std::string_view::npos && quote_end != std::string_view::npos) {
                    auto path = std::filesystem::path{
                                    include.substr(quote_start + 1U, quote_end - quote_start - 1U)}
                                    .generic_string();
                    if (path.starts_with("functions/") && path.ends_with(".h"))
                        referenced_function_headers.emplace(std::move(path));
                }
            }
            if (line_end == std::string_view::npos)
                break;
            remaining_lines.remove_prefix(line_end + 1U);
        }
    }
    std::unordered_set<std::string> known_function_header_paths;
    known_function_header_paths.reserve(input.dependency_files.size());
    for (const auto& dependency : input.dependency_files)
        known_function_header_paths.emplace(std::filesystem::path{dependency.relative_path}.generic_string());
    std::vector<std::string> unresolved_header_paths;
    unresolved_header_paths.reserve(referenced_function_headers.size());
    for (const auto& path : referenced_function_headers)
        if (!known_function_header_paths.contains(path))
            unresolved_header_paths.push_back(path);
    constexpr auto include_batch_size = core::contracts::maximum_generated_source_file_path_lookup_count;
    for (std::size_t offset{}; offset < unresolved_header_paths.size(); offset += include_batch_size) {
        const auto count = std::min(include_batch_size, unresolved_header_paths.size() - offset);
        const auto summaries = project_query_provider.generated_source_file_summaries_by_path(
            std::span<const std::string>{unresolved_header_paths}.subspan(offset, count));
        if (!summaries)
            throw RpcError{-32001, "Unable to resolve function include identities for the generated "
                                   "implementation: " +
                                       summaries.error().message};
        for (const auto& summary : *summaries) {
            if (summary.kind != core::GeneratedSourceFileKind::header)
                throw RpcError{-32001, "A generated function include resolved to a non-header file."};
            if (!added_header_ids.emplace(summary.id).second)
                continue;
            core::GeneratedSourceFile dependency;
            dependency.id = summary.id;
            dependency.relative_path = summary.relative_path;
            dependency.kind = summary.kind;
            input.dependency_files.push_back(std::move(dependency));
        }
    }

    prepare_span.attribute("recode.source.file.function_count", static_cast<std::int64_t>(input.functions.size()));
    prepare_span.attribute("recode.source.file.artifact_count",
                           static_cast<std::int64_t>(input.function_artifacts.size()));
    prepare_span.attribute("recode.source.file.dependency_file_count",
                           static_cast<std::int64_t>(input.dependency_files.size()));
    prepare_span.result("inputs_ready");
    prepare_span.end();
    const auto& materializer = *context_.materialization_service;
    telemetry::Span materialize_span{"source.function.implementation.materialize",
                                     telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
    materialize_span.attribute("recode.source.file.function_count",
                               static_cast<std::int64_t>(input.functions.size()));
    if (!input.functions.empty() && input.functions.front().signature) {
        std::string parameter_type_ids;
        for (const auto& parameter : input.functions.front().signature->parameters) {
            if (!parameter_type_ids.empty())
                parameter_type_ids.push_back(',');
            parameter_type_ids.append(parameter.type.value());
            if (parameter_type_ids.size() >= 4096U)
                break;
        }
        materialize_span.attribute("recode.source.file.snapshot_parameter_type_ids", parameter_type_ids);
    }
    if (!input.function_artifacts.empty() && input.function_artifacts.front().signature) {
        std::string parameter_type_ids;
        for (const auto& parameter : input.function_artifacts.front().signature->parameters) {
            if (!parameter_type_ids.empty())
                parameter_type_ids.push_back(',');
            parameter_type_ids.append(parameter.type.value());
            if (parameter_type_ids.size() >= 4096U)
                break;
        }
        materialize_span.attribute("recode.source.file.artifact_parameter_type_ids", parameter_type_ids);
    }
    if (!context_.project_state.facade)
        throw RpcError{-32001, "The active project runtime is unavailable for implementation input capture."};
    const auto input_provider = context_.project_state.facade->source_materialization_input_provider(query);
    const auto output = materializer.materialize(input, input_provider, {});
    std::size_t materialized_field_map_entries{};
    if (output)
        for (const auto& materialized_file : output->files) {
            materialize_span.attribute("recode.source.file.materialized_map_entry_count",
                                       static_cast<std::int64_t>(materialized_file.source_map.size()));
            materialized_field_map_entries += static_cast<std::size_t>(std::ranges::count_if(
                materialized_file.source_map, [](const auto& entry) {
                    return entry.entity_kind == core::SourceMaterializationEntityKind::field;
                }));
        }
    materialize_span.attribute("recode.source.file.materialized_field_map_entry_count",
                               static_cast<std::int64_t>(materialized_field_map_entries));
    materialize_span.result(output ? "materialized" : "failed");
    materialize_span.end();
    if (!output)
        throw RpcError{-32001, "Unable to materialize the generated implementation: " + output.error().message};
    if (output->readiness == core::SourceMaterializationReadiness::native_refresh_required)
        throw RpcError{-32001, "A function assigned to the generated implementation needs native refresh."};
    if (output->files.size() != 1U)
        throw RpcError{-32001, "Source materialization did not return exactly one implementation file."};
    auto materialized = output->files.front();
    const bool has_global_definitions = std::ranges::any_of(file.members, [](const auto& member) {
        return member.entity_kind == core::GeneratedSourceEntityKind::global &&
               member.role == core::GeneratedSourceEntityRole::definition;
    });
    if (has_global_definitions) {
        auto global_output = materialize_global_definition_file_layout(file);
        telemetry::Span composition_span{"source.materializer.implementation_composition",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        composition_span.attribute("recode.source.file.relative_path", file.relative_path);
        composition_span.attribute("recode.source.file.function_bytes",
                                   static_cast<std::int64_t>(materialized.content.size()));
        composition_span.attribute("recode.source.file.global_bytes",
                                   static_cast<std::int64_t>(global_output.content.size()));
        composition_span.attribute("recode.source.file.function_map_entries",
                                   static_cast<std::int64_t>(materialized.source_map.size()));
        composition_span.attribute("recode.source.file.global_map_entries",
                                   static_cast<std::int64_t>(global_output.source_map.size()));
        core::SourceMaterializationImplementationCompositionRequest composition_request{
            .function_output = std::move(materialized), .global_output = std::move(global_output)};
        const auto composed = context_.materialization_service->compose_implementation_with_global_definitions(
            std::move(composition_request), {});
        if (!composed) {
            composition_span.fail(composed.error(), "implementation_composition_failed");
            throw RpcError{-32001, "Unable to compose function and global implementation output: " +
                                       composed.error().message};
        }
        materialized = std::move(*composed);
        composition_span.attribute("recode.source.file.composed_bytes",
                                   static_cast<std::int64_t>(materialized.content.size()));
        composition_span.attribute("recode.source.file.composed_map_entries",
                                   static_cast<std::int64_t>(materialized.source_map.size()));
        composition_span.result("function_and_global_outputs_composed");
    }
    publish_materialized_source_file(materialized);
}

void BackendSourceRpcService::publish_function_file_layout(const core::GeneratedSourceFile& file, std::optional<core::GeneratedSourceFileMember> replacement_member, std::string_view replacement_text, const std::map<std::string, source::GeneratedArtifactHandle, std::less<>>*
                                      replacement_sources, bool queue_missing_function_artifacts, const std::unordered_set<std::string>* superseded_function_header_paths) const {
    if (file.kind != core::GeneratedSourceFileKind::header &&
        file.kind != core::GeneratedSourceFileKind::implementation)
        throw RpcError{-32602, "Function members require a generated .h or .cpp file."};
    auto& stripes = source_file_publication_stripes();
    std::scoped_lock path_publication_lock{
        stripes[std::hash<std::string_view>{}(file.relative_path) % stripes.size()]};
    if (file.kind == core::GeneratedSourceFileKind::header &&
        (file.group_by_namespace || std::ranges::any_of(file.members, [](const auto& member) {
             return member.entity_kind != core::GeneratedSourceEntityKind::function;
         }))) {
        static_cast<void>(publish_generated_source_header_file_layout(file, replacement_member, replacement_text,
                                                                      queue_missing_function_artifacts));
        mark_function_file_members_materialized(file);
        return;
    }
    const bool single_function_replacement =
        file.kind == core::GeneratedSourceFileKind::implementation && !file.group_by_namespace &&
        file.members.size() == 1U && replacement_member && *replacement_member == file.members.front() &&
        !replacement_text.empty() && replacement_sources == nullptr;
    const bool has_function_members = std::ranges::any_of(file.members, [](const auto& member) {
        return member.entity_kind == core::GeneratedSourceEntityKind::function &&
               member.role == core::GeneratedSourceEntityRole::definition;
    });
    const bool has_global_definition_members = std::ranges::any_of(file.members, [](const auto& member) {
        return member.entity_kind == core::GeneratedSourceEntityKind::global &&
               member.role == core::GeneratedSourceEntityRole::definition;
    });
    if (file.kind == core::GeneratedSourceFileKind::implementation && !has_function_members &&
        has_global_definition_members) {
        const auto materialized = materialize_global_definition_file_layout(file);
        if (materialized.content.empty())
            throw RpcError{-32001, "Generated global definition layout produced no source."};
        publish_materialized_source_file(materialized);
        mark_function_file_members_materialized(file);
        // This is the durable publication point for a standalone globals .cpp. Queue a section refresh only after
        // its source overlay is on disk; the SQLite project revision may be unchanged during first materialization.
        std::uint64_t overlay_revision{14695981039346656037ULL};
        const auto mix_text = [&overlay_revision](std::string_view value) {
            for (const unsigned char byte : value) {
                overlay_revision ^= byte;
                overlay_revision *= 1099511628211ULL;
            }
            overlay_revision ^= 0xFFU;
            overlay_revision *= 1099511628211ULL;
        };
        mix_text(file.relative_path);
        mix_text(std::to_string(file.revision));
        for (const auto& member : file.members)
            if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                member.role == core::GeneratedSourceEntityRole::definition)
                mix_text(member.entity_id);
        if (context_.project_state.facade) {
            const auto queued = context_.project_state.facade->enqueue_masm_data_section_generation(overlay_revision);
            if (!queued)
                telemetry::log_diagnostic(telemetry::Severity::warning, "source",
                                          "queue_masm_data_sections_after_global_definition", queued.error());
        }
        return;
    }
    if (file.kind == core::GeneratedSourceFileKind::implementation && !single_function_replacement) {
        publish_grouped_function_implementation_file(file, replacement_member, replacement_text,
                                                     replacement_sources, queue_missing_function_artifacts,
                                                     superseded_function_header_paths);
        mark_function_file_members_materialized(file);
        return;
    }
    for (const auto& member : file.members)
        if (member.entity_kind != core::GeneratedSourceEntityKind::function ||
            member.role != (file.kind == core::GeneratedSourceFileKind::header
                                ? core::GeneratedSourceEntityRole::declaration
                                : core::GeneratedSourceEntityRole::definition))
            throw RpcError{-32602, "Function files currently require role-compatible function members."};

    const recode::runtime::source_materialization::ProjectGeneratedArtifactProvider artifact_provider{
        context_.project_state.descriptor.rootPath};
    constexpr std::uintmax_t maximum_existing_function_file_bytes{64U * 1024U * 1024U};
    const auto existing = artifact_provider.read_bounded(file.relative_path, maximum_existing_function_file_bytes);
    if (!existing)
        throw RpcError{-32001, "Unable to read the existing generated function file: " + existing.error().message};
    std::string current;
    if (existing->has_value())
        current = std::move(existing->value());

    std::map<std::string, std::string, std::less<>> replacement_blocks;
    if (replacement_member) {
        if (replacement_text.empty())
            throw RpcError{-32602, "A generated function block cannot be empty."};
        replacement_blocks.insert_or_assign(replacement_member->entity_id, std::string{replacement_text});
    }
    if (replacement_sources != nullptr)
        for (const auto& [function_id, artifact] : *replacement_sources) {
            if (!artifact || artifact->source.empty())
                throw RpcError{-32602, "A generated function block cannot be empty."};
            if (std::ranges::any_of(file.members,
                                    [&](const auto& member) { return member.entity_id == function_id; }))
                replacement_blocks.insert_or_assign(function_id, artifact->source);
        }

    std::vector<core::GeneratedSourceFileMember> ordered = file.members;
    // A one-member file has no ordering decision to make. Avoid two redundant metadata-query/snapshot round trips
    // per function (.h and .cpp) during queued materialization; automatic sorting is only needed for co-located
    // members.
    if (file.order_mode == core::GeneratedSourceOrderMode::automatic && ordered.size() > 1U) {
        std::vector<std::string> ids;
        ids.reserve(ordered.size());
        for (const auto& member : ordered)
            ids.push_back(member.entity_id);
        std::map<std::string, std::string> names;
        constexpr std::size_t metadata_batch_size{500U};
        const auto live_query = context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
        const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
        recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_query_provider{
            query, context_.project_state.facade};
        for (std::size_t offset{}; query && offset < ids.size(); offset += metadata_batch_size) {
            const auto count = std::min(metadata_batch_size, ids.size() - offset);
            const auto page = project_query_provider.function_metadata_by_identity(
                std::span<const std::string>{ids}.subspan(offset, count));
            if (!page)
                throw RpcError{-32001, "Unable to sort generated function members: " + page.error().message};
            for (const auto& item : *page)
                names.emplace(item.identity.value(), item.name);
        }
        std::ranges::stable_sort(ordered, [&](const auto& left, const auto& right) {
            const auto left_name = names.find(left.entity_id);
            const auto right_name = names.find(right.entity_id);
            const auto left_key =
                left_name == names.end() ? std::string_view{left.entity_id} : std::string_view{left_name->second};
            const auto right_key = right_name == names.end() ? std::string_view{right.entity_id}
                                                             : std::string_view{right_name->second};
            return std::tie(left_key, left.entity_id) < std::tie(right_key, right.entity_id);
        });
    }
    telemetry::Span block_composition_span{"source.function.file.block_composition",
                                           telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                           "source"};
    block_composition_span.attribute("recode.source.file.member_count",
                                     static_cast<std::int64_t>(ordered.size()));
    block_composition_span.attribute("recode.source.file.existing_bytes",
                                     static_cast<std::int64_t>(current.size()));
    block_composition_span.attribute("recode.source.file.replacement_count",
                                     static_cast<std::int64_t>(replacement_blocks.size()));
    const auto composed = context_.materialization_service->compose_function_file_blocks(
        file, current, ordered, replacement_blocks);
    if (!composed) {
        block_composition_span.fail(composed.error(), "function_file_composition_failed");
        throw RpcError{-32001, "Unable to compose generated function file: " + composed.error().message};
    }
    block_composition_span.attribute("recode.source.file.composed_bytes",
                                     static_cast<std::int64_t>(composed->size()));
    block_composition_span.result("function_file_composed");
    publish_raw_source_file(file, *composed);
    mark_function_file_members_materialized(file);
}

void BackendSourceRpcService::mark_function_file_members_materialized(const core::GeneratedSourceFile& file) const {
    for (const auto& member : file.members)
        if (member.entity_kind == core::GeneratedSourceEntityKind::function)
            context_.source_state.materialized_function_ids.insert(member.entity_id);
}

[[nodiscard]] std::string
BackendSourceRpcService::generated_function_header(const core::FunctionSnapshot& function, std::string_view source, const std::optional<core::FunctionSignature>& signature, std::shared_ptr<const core::contracts::IProjectQuery> project_query, std::shared_ptr<const SourceProjectMetadata> metadata) const {
    if (!metadata) {
        if (!project_query && context_.project_state.facade)
            project_query = context_.project_state.facade->query();
        auto render_context = generated_source_text_context(project_query, {}, false, false);
        const auto query = project_query ? project_query->pinned_snapshot() : nullptr;
        if (query) {
            recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_query_provider{
                query, context_.project_state.facade};
            const auto primitive = project_query_provider.generated_source_file("generated-source:types/builtins.h");
            if (!primitive)
                throw RpcError{-32001,
                               "Unable to resolve the generated primitive header: " + primitive.error().message};
            if (primitive->has_value())
                render_context.generated_source_files.push_back(std::move(**primitive));
        }
        return source::GeneratedSourceTextBuilder::render_function_header(function, source, signature,
                                                                          render_context);
    }
    return source::GeneratedSourceTextBuilder::render_function_header(
        function, source, signature, generated_source_text_context(std::move(project_query), std::move(metadata)));
}

} // namespace recode::runtime::rpc::service
