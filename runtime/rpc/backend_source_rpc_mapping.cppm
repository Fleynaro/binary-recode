module recode.runtime.rpc.service.backend_source_rpc;

import std;

namespace recode::runtime::rpc::service {

[[nodiscard]] std::optional<std::pair<std::uint32_t, std::string>>
BackendSourceRpcService::read_bounded_generated_function_member(std::string_view path, std::string_view function_id, std::uintmax_t maximum_bytes, std::size_t maximum_lines) {
    std::error_code size_error;
    const auto file_size = std::filesystem::file_size(std::filesystem::path{path}, size_error);
    if (size_error || file_size > maximum_bytes || file_size > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    std::ifstream input{std::filesystem::path{path}, std::ios::binary};
    if (!input)
        return std::nullopt;
    auto member = GeneratedSourceLayoutScanner::read_function_member(input, function_id, maximum_bytes,
                                                                      maximum_lines);
    if (!member)
        return std::nullopt;
    return std::pair{member->line_offset, std::move(member->source)};
}

[[nodiscard]] std::uint32_t BackendSourceRpcService::function_file_member_line_offset(std::string_view path, std::string_view function_id) {
    constexpr std::uintmax_t maximum_document_bytes{64U * 1024U * 1024U};
    constexpr std::size_t maximum_document_lines{64U * 1024U * 1024U};
    std::ifstream input{std::filesystem::path{path}, std::ios::binary};
    if (!input)
        return 0U;
    return GeneratedSourceLayoutScanner::function_member_line_offset(
        input, function_id, maximum_document_bytes, maximum_document_lines);
}

[[nodiscard]] std::optional<std::string> BackendSourceRpcService::read_bounded_generated_source(std::string_view path, std::uintmax_t maximum_bytes) {
    std::error_code size_error;
    const auto file_size = std::filesystem::file_size(std::filesystem::path{path}, size_error);
    if (size_error || file_size > maximum_bytes || file_size > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    std::ifstream input{std::filesystem::path{path}, std::ios::binary};
    if (!input)
        return std::nullopt;
    std::string contents(static_cast<std::size_t>(file_size), '\0');
    input.read(contents.data(), static_cast<std::streamsize>(contents.size()));
    if (input.gcount() != static_cast<std::streamsize>(contents.size()))
        return std::nullopt;
    return contents;
}

[[nodiscard]] std::uint32_t BackendSourceRpcService::function_file_source_line_offset(std::string_view path, std::string_view function_id, std::string_view source, std::string_view emitted_function_name) {
    constexpr std::uintmax_t maximum_document_bytes{64U * 1024U * 1024U};
    constexpr std::size_t maximum_document_lines{64U * 1024U * 1024U};
    std::ifstream input{std::filesystem::path{path}, std::ios::binary};
    if (!input)
        return 0U;
    return GeneratedSourceLayoutScanner::function_source_line_offset(
        input, function_id, source, emitted_function_name, maximum_document_bytes, maximum_document_lines);
}

void BackendSourceRpcService::shift_source_map_ranges(JsonValue::Array& values, std::uint32_t line_offset) {
    if (line_offset == 0U)
        return;
    for (auto& value : values) {
        if (!value.is_object())
            continue;
        auto* range = value.find("range");
        if (range == nullptr || !range->is_object())
            continue;
        for (const auto key : {std::string_view{"startLine"}, std::string_view{"endLine"}}) {
            auto* line = range->find(key);
            if (line == nullptr || !line->is_number() || line->integer() < 0)
                continue;
            const auto number = static_cast<std::uint64_t>(line->integer());
            if (number <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) - line_offset)
                *line = static_cast<std::int64_t>(number + line_offset);
        }
    }
}

void BackendSourceRpcService::remap_source_map_ranges(JsonValue::Array& values, std::span<const std::uint32_t> line_map, std::uint32_t line_offset) {
    for (auto& value : values) {
        if (!value.is_object())
            continue;
        auto* range = value.find("range");
        if (range == nullptr || !range->is_object())
            continue;
        for (const auto key : {std::string_view{"startLine"}, std::string_view{"endLine"}}) {
            auto* line = range->find(key);
            if (line == nullptr || !line->is_number() || line->integer() < 0 ||
                static_cast<std::uint64_t>(line->integer()) >= line_map.size())
                continue;
            const auto mapped =
                static_cast<std::uint64_t>(line_map[static_cast<std::size_t>(line->integer())]) + line_offset;
            if (mapped <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                *line = static_cast<std::int64_t>(mapped);
        }
    }
}

[[nodiscard]] JsonValue BackendSourceRpcService::generated_function_source_map(
    const core::FunctionSnapshot& function, std::string_view path, bool include_high_pcode_source_nodes,
    bool include_namespace_entries, const core::GeneratedSourceFile* indexed_file_layout,
    bool include_instruction_mappings) const {
    if (function.external) {
        // Imported declarations have no native body to decompile. Their stable FunctionSnapshot signature is
        // sufficient to map the inline stub in the generated library header and must not enqueue fake source work.
        auto declaration_artifact = std::make_shared<source::GeneratedFunctionArtifact>();
        declaration_artifact->signature = function.signature;
        auto response = generated_function_source_map(
            function, path, source::GeneratedArtifactHandle{std::move(declaration_artifact)},
            include_high_pcode_source_nodes, indexed_file_layout, include_instruction_mappings);
        if (include_namespace_entries && std::filesystem::path{path}.extension() == ".h")
            append_grouped_function_namespace_source_map_entries(response, function, path);
        return response;
    }
    auto response = generated_function_source_map(function, path, generated_function_artifact(function),
                                                  include_high_pcode_source_nodes, indexed_file_layout,
                                                  include_instruction_mappings);
    if (include_namespace_entries && std::filesystem::path{path}.extension() == ".h")
        append_grouped_function_namespace_source_map_entries(response, function, path);
    return response;
}

void BackendSourceRpcService::append_grouped_function_namespace_source_map_entries(JsonValue& response, const core::FunctionSnapshot& function, std::string_view path) const {
    if (function.namespace_name.empty() || !response.is_object())
        return;
    auto* response_entries = response.find("entries");
    if (response_entries == nullptr || !response_entries->is_array())
        return;

    constexpr std::uintmax_t maximum_document_bytes = 16U * 1024U * 1024U;
    constexpr std::size_t maximum_document_lines = 250000U;
    const auto source = read_bounded_generated_source(path, maximum_document_bytes);
    if (!source)
        return;
    const auto line_count = source->empty() ? 0U : 1U + static_cast<std::size_t>(std::ranges::count(*source, '\n'));
    if (line_count > maximum_document_lines)
        return;

    const auto live_query = context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
    std::string current_path = function.namespace_name;
    if (live_query && !function.namespace_id.empty()) {
        const auto path = live_query->namespace_path_by_id_checked(function.namespace_id);
        if (!path)
            throw RpcError{-32001, "Unable to resolve namespace source-map identity: " + path.error().message};
        if (path->has_value())
            current_path = **path;
    }
    if (current_path.empty())
        return;
    const auto source_text_context = generated_source_text_context(live_query, {}, false, false);
    const auto emitted_path = source_text_context.source_namespace_name
                                  ? source_text_context.source_namespace_name(function.namespace_name)
                                  : source::TypeRendering::source_namespace_name(current_path);
    if (emitted_path.empty())
        return;

    auto relative_path = GeneratedSourceRepository::generated_source_relative_path(
        std::string{path}, context_.project_state.descriptor.rootPath);
    if (!relative_path)
        return;

    auto file_id = function.key.entity.value() + ".source-map";
    if (live_query) {
        const auto pinned_query = live_query->pinned_snapshot();
        if (pinned_query) {
            const auto selected_file = pinned_query->generated_source_file_by_path(*relative_path);
            if (!selected_file)
                throw RpcError{-32001, "Unable to resolve grouped namespace-map file identity: " +
                                           selected_file.error().message};
            if (selected_file->has_value())
                file_id = selected_file->value().id;
        }
    }
    const core::SourceMaterializationNamespaceMapRequest request{
        .source = *source,
        .current_namespace_path = current_path,
        .emitted_namespace_path = emitted_path,
        .context = core::SourceMaterializationSourceMapContext{
            .file_id = std::move(file_id),
            .relative_path = *relative_path,
            .file_generation = source_version(),
            .namespace_id_by_current_path = [live_query](std::string_view path)
                -> std::optional<core::NamespaceId> {
                if (!live_query)
                    return std::nullopt;
                const auto id = live_query->namespace_id_by_current_path_checked(path);
                if (!id)
                    throw RpcError{-32001, "Unable to resolve namespace source-map path: " + id.error().message};
                return *id;
            },
        },
    };
    const auto mapped = context_.materialization_service->map_namespace_declarations(request);
    if (!mapped)
        throw RpcError{-32001, "Grouped namespace source mapping failed: " + mapped.error().message};
    for (const auto& entry : *mapped)
        response_entries->array().emplace_back(object({
            {"range", source_range(entry.start_line, entry.start_column, entry.end_line, entry.end_column)},
            {"entityType", "namespace"},
            {"entityId", entry.entity_id},
            {"namespaceId", entry.namespace_id.value()},
            {"name", entry.name},
            {"editTarget", entry.edit_target},
            {"namespacePath", entry.namespace_path},
        }));
}

[[nodiscard]] JsonValue BackendSourceRpcService::generated_function_source_map(
    const core::FunctionSnapshot& function, std::string_view path, GeneratedArtifactHandle artifact,
    bool include_high_pcode_source_nodes, const core::GeneratedSourceFile* indexed_file_layout,
    bool include_instruction_mappings) const {
    JsonValue::Array entries;
    JsonValue::Array mappings;
    JsonValue::Array coverage_mappings;
    std::string source_for_line_map;
    const bool is_header = std::filesystem::path(path).extension() == ".h";
    if (!artifact)
        throw RpcError{-32001, "Generated function artifact could not be pinned for source-map generation"};
    const auto live_query = context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    const auto source_text_context = generated_source_text_context(query, {}, false, false);
    if (is_header) {
        const auto header = generated_function_header(function, artifact->source, artifact->signature);
        source_for_line_map = header;
        // Use the canonical ABI that generated the declaration before trying to reconstruct it from C++ text.
        // Re-parsing a collision-safe source alias such as `engine::Ped_*` can produce a transient type ID that
        // has no SQLite descriptor, leaving the declaration's type token without an editable source-map entry.
        auto signature = artifact->signature ? artifact->signature : function.signature;
        if (!signature)
            signature = function_signature_for_source(function, artifact->source, {}, nullptr, true);
        if (!signature)
            signature = recovered_parameter_signature(artifact->entries, function.key.entity.value());
        const auto comments = artifact->signature ? function_comment_text(*artifact->signature) : std::string{};
        const auto comments_offset = comments.empty() ? std::string::npos : header.find(comments);
        const auto declaration_search_start =
            comments_offset == std::string::npos ? 0U : comments_offset + comments.size();
        const auto header_path = std::filesystem::path{path}.generic_string();
        append_function_declaration_source_map_entries(
            entries, function, signature, header, declaration_search_start, query, header_path,
            artifact->signature ? std::addressof(*artifact->signature) : nullptr, true, true,
            &source_text_context, indexed_file_layout);
    } else {
        source_for_line_map = artifact->source;
        entries = artifact->entries;
        const bool has_declaration_map = std::ranges::any_of(entries, [&](const auto& entry) {
            if (!entry.is_object())
                return false;
            const auto* entity_id = entry.find("entityId");
            const auto* edit_target = entry.find("editTarget");
            return entity_id != nullptr && entity_id->is_string() &&
                   entity_id->string() == function.key.entity.value() && edit_target != nullptr &&
                   edit_target->is_string() && edit_target->string() == "prototype";
        });
        telemetry::Span signature_span{"source.map.function_signature_recovery", telemetry::current_operation_id(),
                                        telemetry::SpanKind::internal, "source"};
        auto signature = function_signature_for_source(function, artifact->source, {}, nullptr, true);
        signature_span.attribute("recode.function.id", function.key.entity.value());
        signature_span.attribute("recode.source.map.artifact_source_bytes",
                                 static_cast<std::int64_t>(artifact->source.size()));
        signature_span.result("signature_checked");
        signature_span.end();
        if (!signature)
            signature = artifact->signature ? artifact->signature : function.signature;
        if (!signature)
            signature = recovered_parameter_signature(entries, function.key.entity.value());
        if (!has_declaration_map || signature) {
            telemetry::Span declaration_span{"source.map.function_declaration_entries",
                                               telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                               "source"};
            append_function_declaration_source_map_entries(
                entries, function, signature, artifact->source, 0U, query,
                std::filesystem::path{path}.generic_string(),
                artifact->signature ? std::addressof(*artifact->signature) : nullptr, !has_declaration_map,
                !has_declaration_map, &source_text_context, indexed_file_layout);
            declaration_span.attribute("recode.function.id", function.key.entity.value());
            declaration_span.attribute("recode.source.map.entry_count",
                                       static_cast<std::int64_t>(entries.size()));
            declaration_span.result("declaration_entries_mapped");
            declaration_span.end();
        }
        // Global type selections are session overlays, so patch their source-map DTOs without rebuilding a
        // potentially expensive function artifact just to move a type range to the selected canonical type.
        if (!context_.source_state.global_type_overrides.empty()) {
            const auto live_query =
                context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
            const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
            for (auto& entry : entries) {
                if (!entry.is_object())
                    continue;
                const auto* entity_type = entry.find("entityType");
                const auto* entity_id = entry.find("entityId");
                if (entity_type == nullptr || !entity_type->is_string() || entity_type->string() != "global" ||
                    entity_id == nullptr || !entity_id->is_string())
                    continue;
                const auto override = context_.source_state.global_type_overrides.find(entity_id->string());
                if (override == context_.source_state.global_type_overrides.end())
                    continue;
                entry.object().insert_or_assign("typeId", override->second);
                if (query) {
                    if (const auto type = query->data_type(override->second))
                        entry.object().insert_or_assign("typeKind", type_wire_kind(type->kind));
                }
            }
        }
        // New artifacts already carry typed service-produced declaration maps. Older in-memory artifact
        // variants are repaired above before the editor-facing ranges are shifted into the physical file.
        if (include_instruction_mappings) {
            mappings = artifact->instruction_mappings;
            coverage_mappings = artifact->instruction_coverage_mappings;
        } else {
            // Cursor-to-symbol resolution consumes only entity ranges. Copying the instruction and coverage
            // mapping arrays here duplicates potentially large JSON trees that the resolver immediately discards.
            telemetry::Span mapping_transfer_span{"source.map.instruction_mapping_transfer",
                                                   telemetry::current_operation_id(),
                                                   telemetry::SpanKind::internal, "source"};
            mapping_transfer_span.attribute("recode.function.id", function.key.entity.value());
            mapping_transfer_span.attribute("recode.source.map.instruction_mapping_count",
                                            static_cast<std::int64_t>(artifact->instruction_mappings.size()));
            mapping_transfer_span.attribute("recode.source.map.instruction_coverage_mapping_count",
                                            static_cast<std::int64_t>(artifact->instruction_coverage_mappings.size()));
            mapping_transfer_span.result("skipped_for_cursor_resolution");
        }
    }
    bool grouped_member{};
    bool strip_member_namespace{};
    telemetry::Span layout_span{"source.map.function_layout_lookup", telemetry::current_operation_id(),
                                telemetry::SpanKind::internal, "source"};
    if (query) {
        const auto relative_path = GeneratedSourceRepository::generated_source_relative_path(
            std::string{path}, context_.project_state.descriptor.rootPath);
        if (relative_path) {
            const core::GeneratedSourceFile* file =
                indexed_file_layout != nullptr && indexed_file_layout->relative_path == *relative_path
                    ? indexed_file_layout
                    : nullptr;
            std::optional<core::GeneratedSourceFile> loaded_layout;
            if (file == nullptr) {
                auto layout = query->generated_source_file_by_path(*relative_path);
                if (!layout)
                    throw RpcError{-32001, "Unable to resolve generated source-file layout: " +
                                               layout.error().message};
                loaded_layout = std::move(*layout);
                if (loaded_layout)
                    file = std::addressof(*loaded_layout);
            }
            if (file != nullptr) {
                grouped_member =
                    file->kind == core::GeneratedSourceFileKind::implementation
                        ? file->group_by_namespace
                        : file->group_by_namespace || std::ranges::any_of(file->members, [](const auto& member) {
                              return member.entity_kind != core::GeneratedSourceEntityKind::function;
                          });
                strip_member_namespace = file->group_by_namespace;
            }
        }
    }
    layout_span.attribute("recode.function.id", function.key.entity.value());
    layout_span.result("layout_checked");
    layout_span.end();
    const auto source_map_signature = artifact->signature ? artifact->signature : function.signature;
    const auto emitted_function_name = TypeRendering::source_function_declaration_name(
        function.name, function.namespace_name, source_map_signature && source_map_signature->this_call);
    if (grouped_member) {
        const auto signature = artifact->signature ? artifact->signature : function.signature;
        const bool member_function = signature && signature->this_call;
        const auto qualified =
            TypeRendering::source_qualified_function_name(function.name, function.namespace_name);
        const auto separator = qualified.rfind("::");
        const auto name_space =
            !member_function && separator != std::string::npos ? qualified.substr(0U, separator) : std::string{};
        constexpr std::uintmax_t maximum_document_bytes = 16U * 1024U * 1024U;
        constexpr std::size_t maximum_document_lines = 250000U;
        bool member_remapped{};
        if (const auto member_source = read_bounded_generated_function_member(
                path, function.key.entity.value(), maximum_document_bytes, maximum_document_lines)) {
            const auto line_map = context_.materialization_service->map_document_source_lines(
                source_for_line_map, member_source->second, static_cast<std::size_t>(maximum_document_bytes),
                maximum_document_lines);
            if (line_map) {
                remap_source_map_ranges(entries, *line_map, member_source->first);
                remap_source_map_ranges(mappings, *line_map, member_source->first);
                remap_source_map_ranges(coverage_mappings, *line_map, member_source->first);
                member_remapped = true;
            }
        }
        if (!member_remapped) {
            // Keep older unmarked or oversized files navigable using the renderer's bounded composition map.
            const auto line_offset = function_file_member_line_offset(path, function.key.entity.value());
            const auto line_map = context_.materialization_service->map_composed_member_source_lines(
                core::SourceMaterializationComposedMemberLineMapRequest{
                    .source = source_for_line_map,
                    .header = is_header,
                    .strip_namespace = strip_member_namespace,
                    .name_space = name_space,
                });
            if (!line_map)
                throw RpcError{-32001, "Unable to map composed source member lines: " + line_map.error().message};
            remap_source_map_ranges(entries, *line_map, line_offset);
            remap_source_map_ranges(mappings, *line_map, line_offset);
            remap_source_map_ranges(coverage_mappings, *line_map, line_offset);
        }
    } else {
        telemetry::Span alignment_span{"source.map.function_line_alignment", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "source"};
        constexpr std::uintmax_t maximum_document_bytes = 16U * 1024U * 1024U;
        constexpr std::size_t maximum_document_lines = 250000U;
        const auto published_source = read_bounded_generated_source(path, maximum_document_bytes);
        const auto& materializer = *context_.materialization_service;
        const auto line_map =
            published_source
                ? materializer.map_document_source_lines(source_for_line_map, *published_source,
                                                         maximum_document_bytes, maximum_document_lines)
                : core::Result<std::vector<std::uint32_t>>{std::unexpected(core::Error{
                      core::DiagnosticCode::invalid_argument, "Published generated source is unavailable", {}})};
        if (line_map) {
            remap_source_map_ranges(entries, *line_map, 0U);
            remap_source_map_ranges(mappings, *line_map, 0U);
            remap_source_map_ranges(coverage_mappings, *line_map, 0U);
        } else {
            // Keep navigation available when an oversized or concurrently replaced file cannot be aligned under
            // the source-map byte/line budget; the definition-based line offset remains the bounded fallback.
            const auto line_offset = function_file_source_line_offset(path, function.key.entity.value(),
                                                                      source_for_line_map, emitted_function_name);
            shift_source_map_ranges(entries, line_offset);
            shift_source_map_ranges(mappings, line_offset);
            shift_source_map_ranges(coverage_mappings, line_offset);
        }
        alignment_span.attribute("recode.function.id", function.key.entity.value());
        alignment_span.attribute("recode.source.map.published_bytes",
                                 static_cast<std::int64_t>(published_source ? published_source->size() : 0U));
        alignment_span.attribute("recode.source.map.artifact_bytes",
                                 static_cast<std::int64_t>(source_for_line_map.size()));
        alignment_span.result(line_map ? "document_aligned" : "line_offset_fallback");
        alignment_span.end();
    }
    JsonValue::Object response{{"documentPath", std::string{path}},
                               {"sourceVersion", static_cast<std::int64_t>(source_version())},
                               {"entries", std::move(entries)},
                               {"instructionMappings", std::move(mappings)},
                               {"instructionCoverageMappings", std::move(coverage_mappings)}};
    if (include_high_pcode_source_nodes && std::filesystem::path(path).extension() == ".cpp")
        response.emplace("highPcodeSourceNodes", artifact->high_pcode_source_nodes);
    return JsonValue{std::move(response)};
}

[[nodiscard]] JsonValue
BackendSourceRpcService::source_map(const JsonValue& params, std::shared_ptr<const core::contracts::IProjectQuery> pinned_query, std::string_view search_request_id, std::optional<std::pair<std::uint32_t, std::uint32_t>> cursor_position) const {
    telemetry::Span span{"rpc.source.map", telemetry::current_operation_id(), telemetry::SpanKind::server, "rpc"};
    span.attribute("rpc.method", "source/map");
    if (!search_request_id.empty())
        span.attribute("recode.search.request_id", search_request_id);
    const auto path = required_string(params, "documentPath");
    const auto* generated_file_path_value = params.find("generatedFileRelativePath");
    if (generated_file_path_value != nullptr &&
        (!generated_file_path_value->is_string() || generated_file_path_value->string().empty() ||
         generated_file_path_value->string().size() > 4096U))
        throw RpcError{-32602, "generatedFileRelativePath must be a nonempty project-relative path"};
    const auto* include_high_pcode_source_nodes = params.find("includeHighPcodeSourceNodes");
    if (include_high_pcode_source_nodes != nullptr && !include_high_pcode_source_nodes->is_boolean())
        throw RpcError{-32602, "includeHighPcodeSourceNodes must be boolean"};
    const auto* include_global_entries_value = params.find("includeGlobalEntries");
    if (include_global_entries_value != nullptr && !include_global_entries_value->is_boolean())
        throw RpcError{-32602, "includeGlobalEntries must be boolean"};
    const bool include_global_entries =
        include_global_entries_value == nullptr || include_global_entries_value->boolean();
    const auto* selected_function_id = params.find("functionId");
    if (selected_function_id != nullptr &&
        (!selected_function_id->is_string() || selected_function_id->string().empty() ||
         selected_function_id->string().size() > 512U))
        throw RpcError{-32602, "functionId must be a nonempty stable function identity"};
    const auto* selected_function_ids_value = params.find("functionIds");
    std::vector<std::string> selected_function_ids;
    if (selected_function_ids_value != nullptr) {
        if (selected_function_id != nullptr || !selected_function_ids_value->is_array() ||
            selected_function_ids_value->array().empty() ||
            selected_function_ids_value->array().size() >
                core::contracts::maximum_function_snapshot_identity_batch_size)
            throw RpcError{-32602, "functionIds must contain 1 to 64 identities and cannot accompany functionId"};
        std::unordered_set<std::string> unique_function_ids;
        unique_function_ids.reserve(selected_function_ids_value->array().size());
        for (const auto& value : selected_function_ids_value->array()) {
            if (!value.is_string() || value.string().empty() || value.string().size() > 512U ||
                !unique_function_ids.insert(value.string()).second)
                throw RpcError{-32602, "functionIds must contain unique, nonempty function identities"};
            selected_function_ids.push_back(value.string());
        }
    }
    const auto* selected_global_id = params.find("globalId");
    if (selected_global_id != nullptr &&
        (!selected_global_id->is_string() || selected_global_id->string().empty() ||
         selected_global_id->string().size() > 512U))
        throw RpcError{-32602, "globalId must be a nonempty stable symbol identity"};
    const auto* selected_global_line = params.find("globalLine");
    const auto* selected_global_declaration_text = params.find("globalDeclarationText");
    if ((selected_global_line == nullptr) != (selected_global_declaration_text == nullptr))
        throw RpcError{-32602, "globalLine and globalDeclarationText must be supplied together"};
    std::optional<std::pair<std::uint32_t, std::string>> selected_global_declaration;
    if (selected_global_line != nullptr) {
        if (selected_global_id == nullptr || !selected_global_line->is_number() ||
            !selected_global_declaration_text->is_string())
            throw RpcError{-32602, "global declaration hints require globalId, a line number, and source text"};
        const auto zero_based_line = selected_global_line->integer();
        const auto& declaration_text = selected_global_declaration_text->string();
        if (zero_based_line < 0 ||
            static_cast<std::uint64_t>(zero_based_line) >= std::numeric_limits<std::uint32_t>::max() ||
            declaration_text.size() > 16384U || declaration_text.find_first_of("\r\n") != std::string::npos)
            throw RpcError{-32602, "Selected global declaration hint is outside its bounded range"};
        selected_global_declaration.emplace(static_cast<std::uint32_t>(zero_based_line), declaration_text);
    }

    const auto live_query = pinned_query                    ? std::move(pinned_query)
                            : context_.project_state.facade ? context_.project_state.facade->query()
                                                            : nullptr;
    // A source-map request makes a single revision-pinned view available to every nested lookup and renderer.
    // Re-pinning at each helper would reopen SQLite snapshots for one bounded document request.
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    if ((selected_global_id != nullptr || selected_function_id != nullptr || !selected_function_ids.empty()) &&
        !query)
        throw RpcError{-32001, "A project must be open to map selected generated entities."};
    const auto selected_generated_file_path = generated_file_path_value != nullptr
                                                  ? GeneratedSourceRepository::generated_source_relative_path(
                                                        generated_file_path_value->string(),
                                                        context_.project_state.descriptor.rootPath)
                                                  : GeneratedSourceRepository::generated_source_relative_path(
                                                        path, context_.project_state.descriptor.rootPath);
    const auto lookup_mode = !query                                      ? "no_project_query"
                             : generated_file_path_value != nullptr        ? "explicit_generated_file"
                             : selected_generated_file_path.has_value() ? "derived_generated_file"
                                                                        : "external_document";
    span.attribute("recode.rpc.source.map.lookup_mode", lookup_mode);
    std::optional<core::GeneratedSourceFile> selected_generated_layout;
    if (query && selected_generated_file_path) {
        // Resolve only the selected physical file and its complete member list through the path index.
        auto selected_file = query->generated_source_file_by_path(*selected_generated_file_path);
        if (!selected_file)
            throw RpcError{-32001, "Unable to resolve the selected generated source file: " +
                                       selected_file.error().message};
        if (*selected_file) {
            if ((**selected_file).relative_path != *selected_generated_file_path)
                throw RpcError{-32602, "The selected generated path does not match its indexed file."};
            selected_generated_layout = std::move(**selected_file);
            const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                *selected_generated_file_path;
            std::error_code file_error;
            const bool materialized = std::filesystem::is_regular_file(target, file_error);
            // On Windows, filesystem status helpers report a missing path through `ec` instead of returning
            // `false` with a clear code; a selected deferred header is expected to be absent in this branch.
            if (file_error == std::errc::no_such_file_or_directory)
                file_error.clear();
            if (file_error)
                throw RpcError{-32001,
                               "Unable to inspect the selected generated source file: " + file_error.message()};
            if (!materialized && selected_generated_layout) {
                // A deferred source/tree inventory may omit a valid indexed file. Publish only the selected file.
                static_cast<void>(publish_generated_source_file(selected_generated_layout->id));
                span.attribute("recode.source.map.file_materialized_on_demand", true);
            }
        }
    }
    if (query && selected_global_id != nullptr) {
        if (std::filesystem::path(path).extension() != ".h")
            throw RpcError{-32602, "globalId is only valid for a generated header."};
        const auto requested_global_id = selected_global_id->string();
        const auto declaration_id = canonical_global_symbol_id(query, requested_global_id);
        auto symbol = known_generated_global_symbol(query, declaration_id);
        if (!symbol)
            symbol = known_generated_global_symbol(query, requested_global_id);
        if (!symbol)
            throw RpcError{-32602, "Unknown generated global symbol identity: " + requested_global_id};
        auto effective_name = symbol->name;
        if (const auto rename = context_.source_state.global_renames.find(requested_global_id);
            rename != context_.source_state.global_renames.end() &&
            global_name_override_matches(symbol->name, rename->second))
            effective_name = rename->second.second;
        else if (const auto rename = context_.source_state.global_renames.find(declaration_id);
                 rename != context_.source_state.global_renames.end() &&
                 global_name_override_matches(symbol->name, rename->second))
            effective_name = rename->second.second;
        auto effective_type_id = symbol->type_id;
        if (const auto type_override = context_.source_state.global_type_overrides.find(requested_global_id);
            type_override != context_.source_state.global_type_overrides.end())
            effective_type_id = type_override->second;
        else if (const auto type_override = context_.source_state.global_type_overrides.find(declaration_id);
                 type_override != context_.source_state.global_type_overrides.end())
            effective_type_id = type_override->second;
        if (effective_type_id.empty())
            effective_type_id = GlobalSymbolPolicy::primitive_type_id(symbol->size);
        if (effective_type_id.empty())
            effective_type_id = "type.uint1";

        // Global declarations use a collision-free C++ spelling that includes the stable project identity.
        // Search and Listing keep the original display name, so resolve the emitted token from the same helper
        // used by the header renderer instead of searching for the unmodified symbol name.
        const auto qualified_emitted_name =
            TypeRendering::source_global_qualified_name(effective_name, symbol->namespace_name, symbol->id);
        const auto emitted_name_separator = qualified_emitted_name.rfind("::");
        const auto emitted_name = emitted_name_separator == std::string::npos
                                      ? qualified_emitted_name
                                      : qualified_emitted_name.substr(emitted_name_separator + 2U);
        const auto find_global_name_token =
            [&](std::string_view line) -> std::optional<std::pair<std::size_t, std::string_view>> {
            if (const auto position = find_identifier(line, emitted_name))
                return std::pair{*position, std::string_view{emitted_name}};
            // Preserve navigation for imported headers that already contain the original C++ spelling. Newly
            // rendered headers use the stable unique token above; both spellings map to the same symbol ID.
            if (const auto position = find_identifier(line, effective_name))
                return std::pair{*position, std::string_view{effective_name}};
            return std::nullopt;
        };

        std::string declaration_member_id;
        const auto global_owner =
            generated_global_file_owner(query, requested_global_id, declaration_id, declaration_member_id);
        if (!global_owner)
            throw RpcError{-32602,
                           "The selected global has no generated-file assignment: " + selected_global_id->string()};
        auto normalized_document_path = path;
        std::ranges::replace(normalized_document_path, '\\', '/');
        const auto expected_global_suffix = "/" + global_owner->relative_path;
        if (normalized_document_path != global_owner->relative_path &&
            !normalized_document_path.ends_with(expected_global_suffix))
            throw RpcError{-32602, "The selected global does not belong to the requested generated header."};
        const auto global_path = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                 global_owner->relative_path;
        const auto marker_id = declaration_member_id;
        const auto marker = "// <recode-global id=\"" + marker_id + "\">";
        const auto find_declaration = [&]() -> std::optional<std::pair<std::uint32_t, std::string>> {
            std::ifstream input{global_path, std::ios::binary};
            if (!input)
                return std::nullopt;
            std::uint64_t line_number{};
            std::string line;
            while (std::getline(input, line)) {
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                if (line == marker) {
                    // The marker can be followed by generated namespace wrappers before the inline definition.
                    // Stay within this one marker block and skip only those wrappers; the work is bounded by the
                    // selected symbol's namespace depth and never scans the surrounding project inventory.
                    while (std::getline(input, line)) {
                        ++line_number;
                        if (!line.empty() && line.back() == '\r')
                            line.pop_back();
                        if (line == "// </recode-global>")
                            break;
                        if (line.starts_with("namespace ") || line.starts_with("} // namespace "))
                            continue;
                        const auto name_token = find_global_name_token(line);
                        if (name_token && line_number <= std::numeric_limits<std::uint32_t>::max())
                            return std::pair{static_cast<std::uint32_t>(line_number), std::move(line)};
                        // A generated declaration occupies one line. Do not allow a malformed marker to match
                        // an unrelated later global declaration.
                        break;
                    }
                    break;
                }
                ++line_number;
            }
            if (input.bad())
                throw RpcError{-32001,
                               "Unable to read the generated global header for selected declaration mapping."};
            return std::nullopt;
        };
        auto declaration = selected_global_declaration;
        bool used_cursor_line_hint = declaration.has_value();
        if (declaration && !find_global_name_token(declaration->second)) {
            // The editor can hold an older declaration after a rename/type rewrite. Fall back to the stable
            // marker only for this stale-line case; the normal cursor path remains independent of header size.
            declaration.reset();
            used_cursor_line_hint = false;
            span.attribute("recode.rpc.source.map.global_line_hint_stale", true);
        }
        // Compatibility callers without a cursor hint still resolve by the stable marker. Interactive F12
        // supplies the open editor's line, avoiding a scan through every preceding global declaration.
        if (!declaration)
            declaration = find_declaration();
        if (!declaration) {
            // The global search can select a canonical symbol before an untyped declaration has been added to
            // the shared header. Publish only that identity, then resolve its marker in the generated file.
            static_cast<void>(publish_global_source_file(selected_global_id->string()));
            declaration = find_declaration();
            span.attribute("recode.rpc.source.map.global_header_materialized_on_demand", true);
        }
        if (!declaration)
            throw RpcError{-32001, "The selected global declaration is absent from the generated global header."};
        const auto name_token = find_global_name_token(declaration->second);
        if (!name_token)
            throw RpcError{-32001, "The selected global name is absent from its generated declaration."};
        const auto [name_position, source_name] = *name_token;
        JsonValue::Array selected_entries;
        selected_entries.push_back(
            object({{"range",
                     source_range(declaration->first, static_cast<std::uint32_t>(name_position), declaration->first,
                                  static_cast<std::uint32_t>(name_position + source_name.size()))},
                    {"entityType", "global"},
                    {"entityId", declaration_id},
                    {"name", effective_name},
                    {"editTarget", "name"}}));

        // Resolve only this declaration's type chain and header membership so F12 stays bounded by the selected
        // global rather than mapping every global or searching every generated type header.
        const auto outer_type = query->data_type(effective_type_id);
        const auto outer_kind = outer_type ? outer_type->kind : core::DataTypeKind::unknown;
        auto concrete_type_id = effective_type_id;
        auto concrete_type = outer_type;
        std::set<std::string> visited_type_ids;
        while (concrete_type &&
               (concrete_type->kind == core::DataTypeKind::pointer ||
                concrete_type->kind == core::DataTypeKind::array) &&
               visited_type_ids.insert(concrete_type_id).second) {
            concrete_type_id = concrete_type->element_type;
            concrete_type = query->data_type(concrete_type_id);
            if (!concrete_type && TypeRendering::is_ghidra_null_type_identity(concrete_type_id)) {
                concrete_type_id = "type.void";
                concrete_type = query->data_type(concrete_type_id);
            }
        }
        if (concrete_type) {
            const auto type_token = TypeRendering::source_name(*concrete_type);
            const auto type_position =
                find_identifier(std::string_view{declaration->second}.substr(0U, name_position), type_token);
            if (type_position) {
                const auto qualified_type_start =
                    TypeRendering::qualified_source_name_start(declaration->second, *type_position);
                const auto qualified_type_end = *type_position + type_token.size();
                std::string definition_type_path;
                const auto membership = query->generated_source_file_for_member(
                    core::GeneratedSourceEntityKind::data_type, concrete_type->id,
                    core::GeneratedSourceEntityRole::declaration);
                if (!membership)
                    throw RpcError{-32001, "Unable to resolve generated type source ownership: " +
                                               membership.error().message};
                if (membership->has_value())
                    definition_type_path = membership->value().relative_path;
                auto type_edit =
                    object({{"range", source_range(declaration->first,
                                                   static_cast<std::uint32_t>(qualified_type_start),
                                                   declaration->first,
                                                   static_cast<std::uint32_t>(qualified_type_end))},
                            {"entityType", "global"},
                            {"entityId", declaration_id},
                            {"name", effective_name},
                            {"typeId", effective_type_id},
                            {"typeKind", type_wire_kind(outer_kind)},
                            {"editTarget", "type"},
                            {"definitionTypeId", concrete_type->id}});
                if (!definition_type_path.empty())
                    type_edit.object().emplace("definitionTypePath", definition_type_path);
                selected_entries.push_back(std::move(type_edit));

                auto type_reference =
                    object({{"range", source_range(declaration->first,
                                                   static_cast<std::uint32_t>(qualified_type_start),
                                                   declaration->first,
                                                   static_cast<std::uint32_t>(qualified_type_end))},
                            {"entityType", "type"},
                            {"entityId", concrete_type->id},
                            {"name", type_token},
                            {"typeId", effective_type_id},
                            {"definitionTypeId", concrete_type->id}});
                if (!definition_type_path.empty())
                    type_reference.object().emplace("definitionTypePath", definition_type_path);
                selected_entries.push_back(std::move(type_reference));
            }
        }
        span.attribute("recode.rpc.source.map.global_lookup", "indexed_identity_and_declaration_range");
        span.attribute("recode.rpc.source.map.global_declaration_lookup",
                       used_cursor_line_hint ? "cursor_line_hint" : "stable_marker_scan");
        span.attribute("recode.rpc.source.map.entry_count", static_cast<std::int64_t>(selected_entries.size()));
        span.result("mapped_selected_global");
        return object({{"documentPath", path},
                       {"sourceVersion", static_cast<std::int64_t>(source_version())},
                       {"entries", std::move(selected_entries)},
                       {"instructionMappings", JsonValue::Array{}}});
    }
    std::vector<core::FunctionSnapshot> selected_functions;
    std::span<const core::FunctionSnapshot> source_map_functions{context_.query_state.functions};
    bool functions_match_document{};
    if (query && selected_function_id != nullptr) {
        const auto snapshot = query->pinned_snapshot();
        if (!snapshot)
            throw RpcError{-32001, "Unable to pin the project query for selected function mapping."};
        const auto function = snapshot->function_by_identity(selected_function_id->string());
        if (!function)
            throw RpcError{-32001,
                           "Unable to resolve selected function for source mapping: " + function.error().message};
        if (!function->has_value())
            throw RpcError{-32602, "Unknown function identity for source mapping."};
        const auto extension = std::filesystem::path(path).extension().string();
        const auto role = extension == ".h" ? core::GeneratedSourceEntityRole::declaration
                                            : core::GeneratedSourceEntityRole::definition;
        const auto expected_relative =
            assigned_function_source_relative_path(snapshot, function->value(), role).generic_string();
        auto normalized_path = path;
        std::ranges::replace(normalized_path, '\\', '/');
        const auto expected_suffix = "/" + expected_relative;
        if (normalized_path != expected_relative && !normalized_path.ends_with(expected_suffix))
            throw RpcError{-32602, "Selected function identity does not own the requested source document."};
        selected_functions.push_back(std::move(function->value()));
        source_map_functions = std::span<const core::FunctionSnapshot>{selected_functions};
        functions_match_document = true;
        span.attribute("recode.source.map.function_lookup", "indexed_identity");
    } else if (query && !selected_function_ids.empty()) {
        const auto extension = std::filesystem::path(path).extension().string();
        if (extension != ".h" && extension != ".cpp")
            throw RpcError{-32602, "functionIds are only valid for generated .h or .cpp files."};
        const auto relative_path = GeneratedSourceRepository::generated_source_relative_path(
            path, context_.project_state.descriptor.rootPath);
        if (!relative_path)
            throw RpcError{-32602, "The requested function source path is outside the generated source root."};
        const auto file = query->generated_source_file_by_path(*relative_path);
        if (!file)
            throw RpcError{-32001,
                           "Unable to resolve the selected generated function file: " + file.error().message};
        if (!file->has_value())
            throw RpcError{-32602, "The requested generated file has no indexed function members."};
        const auto role = extension == ".h" ? core::GeneratedSourceEntityRole::declaration
                                            : core::GeneratedSourceEntityRole::definition;
        for (const auto& function_id : selected_function_ids) {
            const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::function, function_id,
                                                         role};
            if (std::ranges::find(file->value().members, member) == file->value().members.end())
                throw RpcError{-32602, "A selected function does not own the requested generated file."};
        }
        const auto functions = query->function_snapshots_by_identity(selected_function_ids);
        if (!functions)
            throw RpcError{-32001, "Unable to resolve selected generated functions: " + functions.error().message};
        if (functions->size() != selected_function_ids.size())
            throw RpcError{-32602, "One or more selected function identities are no longer present."};
        selected_functions = std::move(*functions);
        source_map_functions = std::span<const core::FunctionSnapshot>{selected_functions};
        functions_match_document = true;
        span.attribute("recode.source.map.function_lookup", "indexed_identity_batch");
        span.attribute("recode.source.map.function_batch_size",
                       static_cast<std::int64_t>(selected_function_ids.size()));
    }
    auto type_lookup_cache =
        std::make_shared<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>();
    if (query && std::filesystem::path{path}.extension() == ".h" && !selected_generated_layout) {
        const auto relative_path = GeneratedSourceRepository::generated_source_relative_path(
            path, context_.project_state.descriptor.rootPath);
        if (relative_path) {
            const auto layout = query->generated_source_file_by_path(*relative_path);
            if (!layout)
                throw RpcError{-32001,
                               "Unable to resolve generated source-file membership: " + layout.error().message};
            selected_generated_layout = std::move(*layout);
        }
    }
    std::size_t type_descriptor_batch_count{};
    std::size_t type_descriptor_requested_count{};
    std::size_t type_descriptor_result_count{};
    std::size_t type_descriptor_fallback_lookup_count{};
    std::span<const core::GeneratedSourceFile> selected_source_files;
    if (selected_generated_layout && query) {
        const auto has_type_declarations = std::ranges::any_of(
            selected_generated_layout->members, [](const auto& member) {
                return member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                       member.role == core::GeneratedSourceEntityRole::declaration;
            });
        if (has_type_declarations)
            selected_source_files = std::span<const core::GeneratedSourceFile>{
                std::addressof(*selected_generated_layout), 1U};
    }
    if (query && !selected_source_files.empty()) {
        telemetry::Span prefetch_span{"source.map.type_descriptor_prefetch", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "source"};
        const auto& selected_file = selected_source_files.front();
        std::unordered_set<std::string> owner_type_ids;
        std::vector<std::string> pending_type_ids;
        for (const auto& member : selected_file.members)
            if (member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                member.role == core::GeneratedSourceEntityRole::declaration) {
                owner_type_ids.emplace(member.entity_id);
                pending_type_ids.push_back(member.entity_id);
            }
        prefetch_type_descriptor_closure(query, owner_type_ids, std::move(pending_type_ids), *type_lookup_cache,
                                         prefetch_span, type_descriptor_batch_count,
                                         type_descriptor_requested_count, type_descriptor_result_count,
                                         type_descriptor_fallback_lookup_count);
        prefetch_span.attribute("recode.source.map.type_descriptor.owner_count",
                                static_cast<std::int64_t>(owner_type_ids.size()));
        prefetch_span.attribute("recode.source.map.type_descriptor.requested_count",
                                static_cast<std::int64_t>(type_descriptor_requested_count));
        prefetch_span.attribute("recode.source.map.type_descriptor.result_count",
                                static_cast<std::int64_t>(type_descriptor_result_count));
        prefetch_span.attribute("recode.source.map.type_descriptor.batch_count",
                                static_cast<std::int64_t>(type_descriptor_batch_count));
        prefetch_span.attribute("recode.source.map.type_descriptor.fallback_lookup_count",
                                static_cast<std::int64_t>(type_descriptor_fallback_lookup_count));
        prefetch_span.result("selected_header_type_descriptors_loaded");
    }
    span.attribute(
        "recode.rpc.source.map.type_descriptor.owner_count",
        static_cast<std::int64_t>(selected_source_files.empty()
                                      ? 0U
                                      : std::ranges::count_if(selected_source_files.front().members,
                                                              [](const auto& member) {
                                                                  return member.entity_kind ==
                                                                             core::GeneratedSourceEntityKind::data_type &&
                                                                         member.role == core::GeneratedSourceEntityRole::declaration;
                                                              })));
    span.attribute("recode.rpc.source.map.type_descriptor.requested_count",
                   static_cast<std::int64_t>(type_descriptor_requested_count));
    span.attribute("recode.rpc.source.map.type_descriptor.batch_count",
                   static_cast<std::int64_t>(type_descriptor_batch_count));
    span.attribute("recode.rpc.source.map.type_descriptor.fallback_lookup_count",
                   static_cast<std::int64_t>(type_descriptor_fallback_lookup_count));
    auto namespace_mapping_index =
        namespace_path_mapping_index(query);
    if (!namespace_mapping_index)
        throw RpcError{-32001, "Unable to load namespace rename mappings: " + namespace_mapping_index.error().message};
    const auto namespace_index = *namespace_mapping_index;
    std::vector<core::NamespaceId> selected_namespace_ids;
    selected_namespace_ids.reserve(type_lookup_cache->size() + selected_functions.size());
    for (auto& [type_id, descriptor] : *type_lookup_cache) {
        static_cast<void>(type_id);
        if (descriptor && !descriptor->namespace_id.empty())
            selected_namespace_ids.push_back(descriptor->namespace_id);
    }
    for (auto& function : selected_functions)
        if (!function.namespace_id.empty())
            selected_namespace_ids.push_back(function.namespace_id);
    std::unordered_map<core::NamespaceId, std::string> current_path_by_namespace_id;
    if (query && !selected_namespace_ids.empty()) {
        const auto selected_paths = query->namespace_paths_by_identity_checked(selected_namespace_ids);
        if (!selected_paths)
            throw RpcError{-32001, "Unable to resolve selected namespace IDs: " + selected_paths.error().message};
        current_path_by_namespace_id.reserve(selected_paths->size());
        for (const auto& mapping : *selected_paths)
            current_path_by_namespace_id.insert_or_assign(mapping.namespace_id, mapping.current_path);
        for (auto& [type_id, descriptor] : *type_lookup_cache) {
            static_cast<void>(type_id);
            if (!descriptor)
                continue;
            if (const auto path = current_path_by_namespace_id.find(descriptor->namespace_id);
                path != current_path_by_namespace_id.end())
                descriptor->namespace_name = path->second;
        }
        for (auto& function : selected_functions)
            if (const auto path = current_path_by_namespace_id.find(function.namespace_id);
                path != current_path_by_namespace_id.end())
                function.namespace_name = path->second;
    }
    std::set<std::string, std::less<>> namespace_prefix_paths;
    const auto append_namespace_prefixes = [&namespace_prefix_paths](std::string_view path) {
        for (const auto& prefix : core::namespace_path_prefixes(path))
            namespace_prefix_paths.emplace(prefix);
    };
    for (const auto& [namespace_id, path] : current_path_by_namespace_id) {
        static_cast<void>(namespace_id);
        append_namespace_prefixes(path);
    }
    std::shared_ptr<const std::unordered_map<std::string, core::NamespaceId>> namespace_id_by_path;
    if (query && !namespace_prefix_paths.empty()) {
        const std::vector<std::string> requested_paths{namespace_prefix_paths.begin(), namespace_prefix_paths.end()};
        const auto resolved = query->namespace_ids_by_current_paths_checked(requested_paths);
        if (!resolved)
            throw RpcError{-32001, "Unable to resolve namespace source-map identities: " +
                                       resolved.error().message};
        auto index = std::make_shared<std::unordered_map<std::string, core::NamespaceId>>();
        index->reserve(resolved->size());
        for (const auto& mapping : *resolved)
            index->insert_or_assign(mapping.current_path, mapping.namespace_id);
        namespace_id_by_path = std::move(index);
    }
    const auto source_type_metadata = cached_source_project_metadata(query);
    const auto source_type_context = generated_source_text_context(query, source_type_metadata, false, false);
    const source::SourceMappingContext context{
        .project_root = context_.project_state.descriptor.rootPath,
        .source_version = source_version(),
        .materialization_service = context_.materialization_service.get(),
        .project_open = query != nullptr,
        .generated_source_files = std::span<const core::GeneratedSourceFile>{selected_source_files},
        .functions = source_map_functions,
        .function_layout_count = context_.query_state.project_function_count,
        .functions_match_document = functions_match_document,
        .cursor_position = cursor_position,
        .source_type_name = source_type_context.source_type_name,
        .current_namespace_path = [namespace_index](std::string_view namespace_path) {
            return core::current_namespace_path(*namespace_index, namespace_path);
        },
        .source_namespace_name = source_type_context.source_namespace_name,
        .namespace_id_by_current_path = [namespace_id_by_path](std::string_view namespace_path)
            -> std::optional<core::NamespaceId> {
            if (!namespace_id_by_path)
                return std::nullopt;
            const auto found = namespace_id_by_path->find(std::string{namespace_path});
            return found == namespace_id_by_path->end() ? std::nullopt
                                                        : std::optional<core::NamespaceId>{found->second};
        },
        .find_type =
            [query, type_lookup_cache](std::string_view type_id) {
                const std::string key{type_id};
                if (const auto cached = type_lookup_cache->find(key); cached != type_lookup_cache->end())
                    return cached->second;
                auto type = query ? query->data_type(type_id) : std::optional<core::DataTypeDescriptor>{};
                return type_lookup_cache->emplace(key, std::move(type)).first->second;
            },
        .render_type_declarations =
            [this, query,
             selected_layout = selected_generated_layout ? std::addressof(*selected_generated_layout) : nullptr](
                const auto&, std::string_view relative_path) {
                const core::GeneratedSourceFile* generic_layout{};
                std::optional<core::GeneratedSourceFile> loaded_layout;
                if (selected_layout != nullptr && selected_layout->relative_path == relative_path) {
                    generic_layout = selected_layout;
                } else {
                    const auto layout_result = query->generated_source_file_by_path(relative_path);
                    if (!layout_result)
                        throw RpcError{-32001, "Unable to resolve source-map file layout: " +
                                                   layout_result.error().message};
                    loaded_layout = std::move(*layout_result);
                    if (loaded_layout)
                        generic_layout = std::addressof(*loaded_layout);
                }
                const std::filesystem::path selected_relative_path{relative_path};
                if (selected_relative_path.is_absolute() || selected_relative_path.has_root_name() ||
                    std::ranges::any_of(selected_relative_path,
                                        [](const auto& component) { return component == ".."; }))
                    throw RpcError{-32001, "Generated source-map path is not a safe project-relative path"};
                const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                    selected_relative_path;
                std::error_code source_status_error;
                const bool source_exists = std::filesystem::exists(target, source_status_error);
                if (source_status_error)
                        throw RpcError{-32001, "Unable to inspect the current generated source header: " +
                                               source_status_error.message()};
                if (source_exists) {
                    std::error_code file_size_error;
                    const auto file_size = std::filesystem::file_size(target, file_size_error);
                    if (file_size_error)
                        throw RpcError{-32001, "Unable to size the current generated source header: " +
                                                   file_size_error.message()};
                    constexpr std::uintmax_t maximum_type_map_source_bytes = 16U * 1024U * 1024U;
                    if (file_size > maximum_type_map_source_bytes)
                        throw RpcError{-32001, "Current generated source header exceeds the 16 MiB source-map limit"};
                    std::ifstream input{target, std::ios::binary};
                    if (!input)
                        throw RpcError{-32001, "Unable to open the current generated source header for mapping"};
                    std::string current_source(static_cast<std::size_t>(file_size), '\0');
                    if (file_size != 0U) {
                        input.read(current_source.data(), static_cast<std::streamsize>(file_size));
                        if (input.gcount() != static_cast<std::streamsize>(file_size))
                            throw RpcError{-32001, "Current generated source header changed while being mapped"};
                    }
                    return current_source;
                }
                return generated_source_header_content(relative_path, query, generic_layout);
            },
        .global_entries =
            [this, query, include_global_entries,
             selected_layout = selected_generated_layout ? std::addressof(*selected_generated_layout) : nullptr](
                std::string_view path) {
                if (!include_global_entries)
                    return JsonValue::Array{};
                std::optional<core::GeneratedSourceFile> synthetic_definition_layout;
                const core::GeneratedSourceFile* layout_pointer = selected_layout;
                auto normalized_path = std::string{path};
                std::ranges::replace(normalized_path, '\\', '/');
                if (layout_pointer == nullptr && query != nullptr) {
                    constexpr std::string_view definition_root{"globals/definitions/"};
                    const auto definition_position = normalized_path.rfind(definition_root);
                    if (definition_position != std::string::npos) {
                        auto definition_relative = normalized_path.substr(definition_position);
                        auto declaration_relative = std::string{"globals/"} +
                            std::filesystem::path{definition_relative}.lexically_relative(definition_root).generic_string();
                        std::filesystem::path declaration_path{declaration_relative};
                        declaration_path.replace_extension(".h");
                        const auto declaration = query->generated_source_file_by_path(declaration_path.generic_string());
                        if (!declaration)
                            throw RpcError{-32001, "Unable to resolve a global definition's declaration layout: " +
                                                       declaration.error().message};
                        if (declaration->has_value() &&
                            declaration->value().kind == core::GeneratedSourceFileKind::header) {
                            synthetic_definition_layout.emplace();
                            synthetic_definition_layout->id = core::generated_global_definition_source_identity(
                                declaration->value().id).id;
                            synthetic_definition_layout->relative_path = std::move(definition_relative);
                            synthetic_definition_layout->kind = core::GeneratedSourceFileKind::implementation;
                            for (const auto& member : declaration->value().members)
                                if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                                    member.role == core::GeneratedSourceEntityRole::declaration)
                                    synthetic_definition_layout->members.push_back(
                                        {member.entity_kind, member.entity_id,
                                         core::GeneratedSourceEntityRole::definition});
                            layout_pointer = std::addressof(*synthetic_definition_layout);
                        }
                    }
                }
                if (layout_pointer == nullptr || layout_pointer->relative_path.empty())
                    return JsonValue::Array{};
                const auto& layout = *layout_pointer;
                const auto expected_path = layout.relative_path;
                if (normalized_path != expected_path && !normalized_path.ends_with("/" + expected_path))
                    return JsonValue::Array{};
                std::map<std::string, GeneratedGlobalSymbol> file_symbols;
                const auto retained_symbols = context_.source_state.repository.generated_global_symbols();
                std::vector<std::string> file_global_ids;
                for (const auto& member : layout.members) {
                    if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                        member.role != (layout.kind == core::GeneratedSourceFileKind::header
                                            ? core::GeneratedSourceEntityRole::declaration
                                            : core::GeneratedSourceEntityRole::definition))
                        continue;
                    file_global_ids.push_back(member.entity_id);
                }
                constexpr auto global_descriptor_batch_size =
                    core::contracts::maximum_project_model_symbol_descriptor_lookup_count;
                std::map<std::string, GeneratedGlobalSymbol, std::less<>> current_project_symbols;
                if (query)
                    for (std::size_t offset{}; offset < file_global_ids.size();
                         offset += global_descriptor_batch_size) {
                        const auto count = std::min(global_descriptor_batch_size, file_global_ids.size() - offset);
                        const auto current = project_global_symbols_by_identity(
                            query, std::span<const std::string>{file_global_ids}.subspan(offset, count));
                        current_project_symbols.insert(current.begin(), current.end());
                    }
                for (const auto& global_id : file_global_ids) {
                    std::optional<GeneratedGlobalSymbol> symbol;
                    if (const auto current = current_project_symbols.find(global_id);
                        current != current_project_symbols.end())
                        symbol = current->second;
                    if (retained_symbols) {
                        if (const auto retained = retained_symbols->symbols.find(global_id);
                            retained != retained_symbols->symbols.end()) {
                            if (!symbol)
                                symbol = retained->second;
                            else {
                                if (symbol->type_id.empty())
                                    symbol->type_id = retained->second.type_id;
                                if (symbol->size == 0U)
                                    symbol->size = retained->second.size;
                            }
                        }
                    }
                    if (symbol)
                        file_symbols.emplace(global_id, std::move(*symbol));
                }
                if (file_symbols.empty())
                    return JsonValue::Array{};
                apply_global_symbol_overlays(file_symbols);
                const auto snapshot = query ? query->pinned_snapshot() : nullptr;
                const auto metadata = snapshot ? cached_source_project_metadata(snapshot) : nullptr;
                std::string source_override;
                if (layout.kind == core::GeneratedSourceFileKind::implementation ||
                    std::ranges::any_of(layout.members, [](const auto& member) {
                        return member.entity_kind != core::GeneratedSourceEntityKind::global;
                    })) {
                    const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} /
                                        "recode" / std::filesystem::path{layout.relative_path};
                    std::ifstream input{target, std::ios::binary};
                    if (input)
                        source_override.assign(std::istreambuf_iterator<char>{input},
                                               std::istreambuf_iterator<char>{});
                }
                return generated_global_source_entries(file_symbols, query, metadata, std::addressof(layout),
                                                       source_override);
            },
        .function_entries =
            [this, query, cursor_position,
             indexed_file_layout = selected_generated_layout ? std::addressof(*selected_generated_layout) : nullptr,
             include_namespace_entries = selected_function_id != nullptr](
                const auto& function, std::string_view document_path, bool include_pcode) {
                telemetry::Span function_map_span{"source.map.function_entry_build",
                                                   telemetry::current_operation_id(),
                                                   telemetry::SpanKind::internal, "source"};
                function_map_span.attribute("recode.function.id", function.key.entity.value());
                if (cursor_position && !include_pcode) {
                    // Cursor resolution consumes symbol ranges only. Use the persisted source-text presentation and
                    // declaration mapper first so opening/F2 on a prototype does not rebuild a complete native
                    // artifact and its instruction-navigation graph on the RPC thread.
                    const auto artifact = generated_function_artifact(
                        function, nullptr, nullptr, query, nullptr, true, false,
                        source::GeneratedFunctionArtifactBuildMode::source_text);
                    if (artifact) {
                        auto mapped = generated_function_source_map(function, document_path, artifact, false,
                                                                    indexed_file_layout, false);
                        if (include_namespace_entries && std::filesystem::path{document_path}.extension() == ".h")
                            append_grouped_function_namespace_source_map_entries(mapped, function, document_path);
                        const auto* entries = mapped.find("entries");
                        const auto [line, character] = *cursor_position;
                        const bool cursor_has_symbol = entries != nullptr && entries->is_array() &&
                            std::ranges::any_of(entries->array(), [&](const auto& entry) {
                                const auto* range = entry.find("range");
                                if (range == nullptr || !range->is_object())
                                    return false;
                                const auto start_line = range->at("startLine").integer();
                                const auto end_line = range->at("endLine").integer();
                                const auto start_character = range->at("startCharacter").integer();
                                const auto end_character = range->at("endCharacter").integer();
                                return static_cast<std::int64_t>(line) >= start_line &&
                                       static_cast<std::int64_t>(line) <= end_line &&
                                       (static_cast<std::int64_t>(line) != start_line ||
                                        static_cast<std::int64_t>(character) >= start_character) &&
                                       (static_cast<std::int64_t>(line) != end_line ||
                                        static_cast<std::int64_t>(character) < end_character);
                            });
                        if (cursor_has_symbol) {
                            function_map_span.result("cursor_symbol_mapped_from_source_text");
                            return mapped;
                        }
                        function_map_span.attribute("recode.source.map.cursor_source_text_fallback", true);
                    }
                }
                auto mapped = generated_function_source_map(function, document_path, include_pcode,
                                                             include_namespace_entries, indexed_file_layout,
                                                             !cursor_position.has_value());
                function_map_span.result("function_entries_mapped");
                return mapped;
            }};
    auto response = source::SourceMappingService::map(
        path, include_high_pcode_source_nodes != nullptr && include_high_pcode_source_nodes->boolean(), context);
    span.attribute("recode.source.map.entry_count",
                   static_cast<std::int64_t>(response.at("entries").array().size()));
    span.result("mapped");
    return response;
}

} // namespace recode::runtime::rpc::service
