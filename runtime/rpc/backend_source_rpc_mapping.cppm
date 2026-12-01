module recode.runtime.rpc.service.backend_source_rpc;

import std;
import recode.runtime.source_materialization.providers;

namespace recode::runtime::rpc::service {

[[nodiscard]] std::optional<std::pair<std::uint32_t, std::string>>
BackendSourceRpcService::read_bounded_generated_function_member(std::string_view path, std::string_view function_id, std::uintmax_t maximum_bytes, std::size_t maximum_lines) {
    std::optional<std::pair<std::uint32_t, std::string>> result;
    const auto scanned = recode::runtime::source_materialization::GeneratedSourceFileReader::scan_bounded(
        std::filesystem::path{path}, maximum_bytes, [&](std::istream& input) {
            auto member = GeneratedSourceLayoutScanner::read_function_member(input, function_id, maximum_bytes,
                                                                              maximum_lines);
            if (member)
                result.emplace(member->line_offset, std::move(member->source));
        });
    if (!scanned || !*scanned)
        return std::nullopt;
    return result;
}

[[nodiscard]] std::uint32_t BackendSourceRpcService::function_file_member_line_offset(std::string_view path, std::string_view function_id) {
    constexpr std::uintmax_t maximum_document_bytes{64U * 1024U * 1024U};
    constexpr std::size_t maximum_document_lines{64U * 1024U * 1024U};
    std::uint32_t result{};
    const auto scanned = recode::runtime::source_materialization::GeneratedSourceFileReader::scan_bounded(
        std::filesystem::path{path}, maximum_document_bytes, [&](std::istream& input) {
            result = GeneratedSourceLayoutScanner::function_member_line_offset(
                input, function_id, maximum_document_bytes, maximum_document_lines);
        });
    if (!scanned || !*scanned)
        return 0U;
    return result;
}

[[nodiscard]] std::optional<std::string> BackendSourceRpcService::read_bounded_generated_source(std::string_view path, std::uintmax_t maximum_bytes) {
    const auto contents = recode::runtime::source_materialization::GeneratedSourceFileReader::read_bounded(
        std::filesystem::path{path}, maximum_bytes);
    if (!contents || !contents->has_value())
        return std::nullopt;
    return std::move(**contents);
}

[[nodiscard]] std::uint32_t BackendSourceRpcService::function_file_source_line_offset(std::string_view path, std::string_view function_id, std::string_view source, std::string_view emitted_function_name) {
    constexpr std::uintmax_t maximum_document_bytes{64U * 1024U * 1024U};
    constexpr std::size_t maximum_document_lines{64U * 1024U * 1024U};
    std::uint32_t result{};
    const auto scanned = recode::runtime::source_materialization::GeneratedSourceFileReader::scan_bounded(
        std::filesystem::path{path}, maximum_document_bytes, [&](std::istream& input) {
            result = GeneratedSourceLayoutScanner::function_source_line_offset(
                input, function_id, source, emitted_function_name, maximum_document_bytes, maximum_document_lines);
        });
    if (!scanned || !*scanned)
        return 0U;
    return result;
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

[[nodiscard]] JsonValue persisted_source_map_entry_json(
    const core::SourceMapEntry& entry, std::optional<core::DataTypeKind> owner_type_kind = std::nullopt) {
    std::string entity_type;
    switch (entry.entity_kind) {
    case core::SourceMaterializationEntityKind::function:
        entity_type = "function";
        break;
    case core::SourceMaterializationEntityKind::function_parameter:
        entity_type = "parameter";
        break;
    case core::SourceMaterializationEntityKind::data_type:
        entity_type = "type";
        break;
    case core::SourceMaterializationEntityKind::global:
        entity_type = "global";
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
    case core::SourceMaterializationEntityKind::local:
        entity_type = "local";
        break;
    case core::SourceMaterializationEntityKind::name_space:
        entity_type = "namespace";
        break;
    }
    JsonValue::Object mapped{{"range", object({{"startLine", static_cast<std::int64_t>(entry.start_line)},
                                                {"startCharacter", static_cast<std::int64_t>(entry.start_column)},
                                                {"endLine", static_cast<std::int64_t>(entry.end_line)},
                                                {"endCharacter", static_cast<std::int64_t>(entry.end_column)}})},
                             {"entityType", std::move(entity_type)},
                             {"entityId", entry.entity_id}, {"name", entry.name}};
    if (!entry.referenced_type_id.empty())
        mapped.emplace("typeId", entry.referenced_type_id);
    if (owner_type_kind)
        mapped.emplace("typeKind", BackendSourceRpcService::type_wire_kind(*owner_type_kind));
    if (!entry.owner_id.empty()) {
        mapped.emplace("parentTypeId", entry.owner_id);
        mapped.emplace("ownerTypeId", entry.owner_id);
    } else if (entry.entity_kind == core::SourceMaterializationEntityKind::data_type) {
        mapped.emplace("ownerTypeId", entry.entity_id);
    }
    if (!entry.related_entity_id.empty())
        mapped.emplace("fieldId", entry.related_entity_id);
    if (entry.entity_kind == core::SourceMaterializationEntityKind::field)
        mapped.insert_or_assign("fieldId", entry.entity_id);
    if (!entry.edit_target.empty())
        mapped.emplace("editTarget", entry.edit_target);
    if (!entry.namespace_path.empty())
        mapped.emplace("namespacePath", entry.namespace_path);
    if (!entry.namespace_id.empty())
        mapped.emplace("namespaceId", entry.namespace_id.value());
    if (entry.numeric_value && entry.edit_target == "value")
        mapped.emplace("value", std::to_string(*entry.numeric_value));
    if (entry.numeric_value && entry.edit_target == "bit-size")
        mapped.emplace("bitSize", *entry.numeric_value);
    if (!entry.comment_value.empty() || entry.edit_target == "comment")
        mapped.emplace("comment", entry.comment_value);
    return JsonValue{std::move(mapped)};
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
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider live_provider{live_query};
    std::string current_path = function.namespace_name;
    if (live_query && !function.namespace_id.empty()) {
        const auto path = live_provider.namespace_path_by_identity_checked(function.namespace_id);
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
            recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider pinned_provider{
                pinned_query};
            const auto selected_file = pinned_provider.generated_source_file_by_path(*relative_path);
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
        .namespace_id_by_current_path = [live_query, live_provider](std::string_view path)
                -> std::optional<core::NamespaceId> {
                if (!live_query)
                    return std::nullopt;
                const auto id = live_provider.namespace_id_by_current_path_checked(path);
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
    JsonValue::Array high_pcode_source_nodes;
    std::string source_for_line_map;
    const bool is_header = std::filesystem::path(path).extension() == ".h";
    if (!artifact)
        throw RpcError{-32001, "Generated function artifact could not be pinned for source-map generation"};
    const auto live_query = context_.project_state.facade ? context_.project_state.facade->query() : nullptr;
    const auto query = live_query ? live_query->pinned_snapshot() : nullptr;
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_query_provider{
        query, context_.project_state.facade};
    const auto source_text_context = generated_source_text_context(query, {}, false, false);
    if (is_header) {
        // Resolve one typed ABI input before either rendering the header or mapping it. This ensures the mapper never
        // associates a newer opaque analysis signature with bytes emitted from a captured artifact signature.
        auto signature = artifact->signature ? artifact->signature : function.signature;
        auto signature_source = artifact->signature ? "function_artifact"
                                : function.signature    ? "function_snapshot"
                                                        : "recovered_artifact_entries";
        if (!signature)
            signature = recovered_parameter_signature(artifact->entries, function.key.entity.value());
        if (!signature)
            signature_source = "unavailable";
        const auto header = generated_function_header(function, artifact->source, signature);
        source_for_line_map = header;
        telemetry::Span signature_span{"source.map.function_signature_selection",
                                       telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        signature_span.attribute("recode.function.id", function.key.entity.value());
        signature_span.attribute("recode.source.map.signature_source", signature_source);
        signature_span.attribute("recode.source.map.artifact_signature_present", artifact->signature.has_value());
        signature_span.attribute("recode.source.map.snapshot_signature_present", function.signature.has_value());
        signature_span.attribute("recode.source.map.parameter_count",
                                 static_cast<std::int64_t>(signature ? signature->parameters.size() : 0U));
        signature_span.result(signature ? "selected" : "unavailable");
        const auto comments = signature ? function_comment_text(*signature) : std::string{};
        const auto comments_offset = comments.empty() ? std::string::npos : header.find(comments);
        const auto declaration_search_start =
            comments_offset == std::string::npos ? 0U : comments_offset + comments.size();
        const auto header_path = std::filesystem::path{path}.generic_string();
        append_function_declaration_source_map_entries(
            entries, function, signature, header, declaration_search_start, query, header_path,
            signature ? std::addressof(*signature) : nullptr, true, true,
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
        auto signature = function.signature ? function.signature : artifact->signature;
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
                    if (const auto type = project_query_provider.load_type_descriptor(override->second))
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
        if (include_high_pcode_source_nodes)
            high_pcode_source_nodes = artifact->high_pcode_source_nodes;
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
                auto layout = project_query_provider.generated_source_file_by_path(*relative_path);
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
    const auto source_map_signature = function.signature ? function.signature : artifact->signature;
    const auto emitted_function_name = TypeRendering::source_function_declaration_name(
        function.name, function.namespace_name, source_map_signature && source_map_signature->this_call);
    if (grouped_member) {
        const auto signature = function.signature ? function.signature : artifact->signature;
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
                remap_source_map_ranges(high_pcode_source_nodes, *line_map, member_source->first);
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
            remap_source_map_ranges(high_pcode_source_nodes, *line_map, line_offset);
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
            remap_source_map_ranges(high_pcode_source_nodes, *line_map, 0U);
        } else {
            // Keep navigation available when an oversized or concurrently replaced file cannot be aligned under
            // the source-map byte/line budget; the definition-based line offset remains the bounded fallback.
            const auto line_offset = function_file_source_line_offset(path, function.key.entity.value(),
                                                                      source_for_line_map, emitted_function_name);
            shift_source_map_ranges(entries, line_offset);
            shift_source_map_ranges(mappings, line_offset);
            shift_source_map_ranges(coverage_mappings, line_offset);
            shift_source_map_ranges(high_pcode_source_nodes, line_offset);
        }
        alignment_span.attribute("recode.function.id", function.key.entity.value());
        alignment_span.attribute("recode.source.map.published_bytes",
                                 static_cast<std::int64_t>(published_source ? published_source->size() : 0U));
        alignment_span.attribute("recode.source.map.artifact_bytes",
                                 static_cast<std::int64_t>(source_for_line_map.size()));
        alignment_span.result(line_map ? "document_aligned" : "line_offset_fallback");
        alignment_span.end();
    }

    // The materialization service persists field ranges from the final implementation bytes. Merge the indexed
    // owner-filtered subset into the rich artifact map, which still supplies instruction and P-Code mappings.
    if (!is_header && query && context_.project_state.facade) {
        telemetry::Span persisted_field_map_span{"source.map.function.persisted_field_map",
                                                  telemetry::current_operation_id(),
                                                  telemetry::SpanKind::internal, "source"};
        std::optional<core::GeneratedSourceFile> owned_layout;
        const auto relative_path = GeneratedSourceRepository::generated_source_relative_path(
            std::string{path}, context_.project_state.descriptor.rootPath);
        const core::GeneratedSourceFile* map_layout = indexed_file_layout;
        if (map_layout == nullptr || !relative_path || map_layout->relative_path != *relative_path) {
            if (relative_path) {
                auto selected = project_query_provider.generated_source_file_by_path(*relative_path);
                if (!selected)
                    throw RpcError{-32001, "Unable to resolve persisted function-map file: " +
                                               selected.error().message};
                if (selected->has_value()) {
                    owned_layout = std::move(**selected);
                    map_layout = std::addressof(*owned_layout);
                }
            }
        }
        persisted_field_map_span.attribute("recode.source.map.persisted_file_layout_found",
                                           map_layout != nullptr);
        if (map_layout != nullptr && map_layout->kind == core::GeneratedSourceFileKind::implementation) {
            persisted_field_map_span.attribute("recode.source.map.persisted_file_id", map_layout->id);
            const auto owner_entries = context_.materialization_service->source_map_entries_for_owner(
                *context_.project_state.facade, core::SourceFileIdentity{map_layout->id},
                core::SourceMaterializationEntityKind::field, function.key.entity.value(),
                core::contracts::maximum_source_materialization_owner_map_entries);
            if (!owner_entries)
                throw RpcError{-32001, "Unable to read persisted function field map: " + owner_entries.error().message};
            std::size_t mapped_field_entries{};
            std::size_t persisted_field_entries{};
            if (owner_entries->has_value()) {
                const auto& selection = **owner_entries;
                persisted_field_map_span.attribute("recode.source.map.persisted_page_count",
                                                    static_cast<std::int64_t>(selection.page_count));
                persisted_field_map_span.attribute("recode.source.map.persisted_total_entry_count",
                                                    static_cast<std::int64_t>(selection.total_file_entries));
                if (selection.snapshot.relative_path == map_layout->relative_path) {
                    persisted_field_map_span.attribute("recode.source.map.persisted_file_generation",
                                                        static_cast<std::int64_t>(selection.snapshot.file_generation));
                    persisted_field_entries = selection.snapshot.entries.size();
                    using FieldRangeKey = std::tuple<std::string, std::int64_t, std::int64_t, std::int64_t,
                                                     std::int64_t>;
                    std::set<FieldRangeKey> known_field_ranges;
                    for (const auto& existing : entries) {
                        if (!existing.is_object())
                            continue;
                        const auto* kind = existing.find("entityType");
                        const auto* id = existing.find("entityId");
                        const auto* range = existing.find("range");
                        if (kind == nullptr || !kind->is_string() || kind->string() != "field" ||
                            id == nullptr || !id->is_string() || range == nullptr || !range->is_object())
                            continue;
                        const std::array keys{"startLine", "startCharacter", "endLine", "endCharacter"};
                        std::array<std::int64_t, 4U> coordinates{};
                        bool valid_range = true;
                        for (std::size_t index{}; index < keys.size(); ++index) {
                            const auto* coordinate = range->find(keys[index]);
                            if (coordinate == nullptr || !coordinate->is_integer()) {
                                valid_range = false;
                                break;
                            }
                            coordinates[index] = coordinate->integer();
                        }
                        if (valid_range)
                            known_field_ranges.emplace(id->string(), coordinates[0], coordinates[1], coordinates[2],
                                                       coordinates[3]);
                    }
                    for (const auto& entry : selection.snapshot.entries) {
                        const FieldRangeKey key{entry.entity_id, static_cast<std::int64_t>(entry.start_line),
                                                static_cast<std::int64_t>(entry.start_column),
                                                static_cast<std::int64_t>(entry.end_line),
                                                static_cast<std::int64_t>(entry.end_column)};
                        if (known_field_ranges.insert(key).second) {
                            entries.push_back(persisted_source_map_entry_json(entry));
                            ++mapped_field_entries;
                        }
                    }
                    persisted_field_map_span.result("indexed_owner_entries_read");
                } else {
                    persisted_field_map_span.result("generated_file_path_changed");
                }
            } else {
                persisted_field_map_span.result("no_current_owner_map");
            }
            persisted_field_map_span.attribute("recode.source.map.persisted_field_entry_count",
                                               static_cast<std::int64_t>(persisted_field_entries));
            persisted_field_map_span.attribute("recode.source.map.merged_field_entry_count",
                                               static_cast<std::int64_t>(mapped_field_entries));
        } else {
            persisted_field_map_span.attribute("recode.source.map.persisted_field_entry_count", std::int64_t{0});
            persisted_field_map_span.attribute("recode.source.map.merged_field_entry_count", std::int64_t{0});
            persisted_field_map_span.result("implementation_layout_unavailable");
        }
        persisted_field_map_span.end();
    }

    JsonValue::Object response{{"documentPath", std::string{path}},
                               {"sourceVersion", static_cast<std::int64_t>(source_version())},
                               {"entries", std::move(entries)},
                               {"instructionMappings", std::move(mappings)},
                               {"instructionCoverageMappings", std::move(coverage_mappings)}};
    if (include_high_pcode_source_nodes && std::filesystem::path(path).extension() == ".cpp")
        response.emplace("highPcodeSourceNodes", std::move(high_pcode_source_nodes));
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
    const auto* high_pcode_selection_range_value = params.find("highPcodeSelectionRange");
    std::optional<std::array<std::uint32_t, 4U>> high_pcode_selection_range;
    if (high_pcode_selection_range_value != nullptr) {
        if (!high_pcode_selection_range_value->is_object())
            throw RpcError{-32602, "highPcodeSelectionRange must be a source range object"};
        const auto read_coordinate = [&](std::string_view key) -> std::uint32_t {
            const auto* value = high_pcode_selection_range_value->find(key);
            if (value == nullptr || !value->is_integer() || value->integer() < 0 ||
                static_cast<std::uint64_t>(value->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "highPcodeSelectionRange coordinates must be nonnegative 32-bit integers"};
            return static_cast<std::uint32_t>(value->integer());
        };
        std::array<std::uint32_t, 4U> range{read_coordinate("startLine"), read_coordinate("startCharacter"),
                                           read_coordinate("endLine"), read_coordinate("endCharacter")};
        if (std::tie(range[2], range[3]) < std::tie(range[0], range[1]))
            throw RpcError{-32602, "highPcodeSelectionRange end must not precede its start"};
        high_pcode_selection_range = range;
    }
    const auto* include_global_entries_value = params.find("includeGlobalEntries");
    if (include_global_entries_value != nullptr && !include_global_entries_value->is_boolean())
        throw RpcError{-32602, "includeGlobalEntries must be boolean"};
    bool include_global_entries =
        include_global_entries_value == nullptr || include_global_entries_value->boolean();
    const auto* mapping_lines_value = params.find("mappingLines");
    std::vector<std::uint32_t> mapping_lines;
    if (mapping_lines_value != nullptr) {
        if (!mapping_lines_value->is_array() || mapping_lines_value->array().empty() ||
            mapping_lines_value->array().size() >
                core::contracts::maximum_source_materialization_mapping_line_filter_size)
            throw RpcError{-32602, "mappingLines must contain 1 to 128 zero-based source lines"};
        std::unordered_set<std::uint32_t> unique_mapping_lines;
        unique_mapping_lines.reserve(mapping_lines_value->array().size());
        mapping_lines.reserve(mapping_lines_value->array().size());
        for (const auto& value : mapping_lines_value->array()) {
            if (!value.is_integer() || value.integer() < 0 ||
                static_cast<std::uint64_t>(value.integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "mappingLines items must be nonnegative 32-bit source lines"};
            const auto line = static_cast<std::uint32_t>(value.integer());
            if (!unique_mapping_lines.insert(line).second)
                throw RpcError{-32602, "mappingLines must contain unique source lines"};
            mapping_lines.push_back(line);
        }
    }
    const auto* entry_page_limit_value = params.find("entryLimit");
    const auto* entry_after_ordinal_value = params.find("entryAfterOrdinal");
    std::optional<std::size_t> entry_page_limit;
    if (entry_page_limit_value != nullptr) {
        if (!entry_page_limit_value->is_integer() || entry_page_limit_value->integer() < 1 ||
            static_cast<std::uint64_t>(entry_page_limit_value->integer()) >
                core::contracts::maximum_source_materialization_map_page_size)
            throw RpcError{-32602, "entryLimit must be an integer from 1 to 256"};
        entry_page_limit = static_cast<std::size_t>(entry_page_limit_value->integer());
    }
    std::optional<std::uint64_t> entry_after_ordinal;
    if (entry_after_ordinal_value != nullptr) {
        if (!entry_after_ordinal_value->is_string() || entry_after_ordinal_value->string().empty())
            throw RpcError{-32602, "entryAfterOrdinal must be a nonempty decimal string"};
        const auto& text = entry_after_ordinal_value->string();
        std::uint64_t parsed{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
        if (error != std::errc{} || end != text.data() + text.size())
            throw RpcError{-32602, "entryAfterOrdinal must be a nonnegative decimal integer"};
        entry_after_ordinal = parsed;
    }
    const auto* entry_entity_filter_value = params.find("entryEntityFilter");
    std::vector<core::SourceMaterializationSourceMapEntity> entry_entity_filter;
    if (entry_entity_filter_value != nullptr) {
        if (!entry_entity_filter_value->is_array() || entry_entity_filter_value->array().empty() ||
            entry_entity_filter_value->array().size() >
                core::contracts::maximum_source_materialization_map_filter_size)
            throw RpcError{-32602, "Source-map entity filters must contain 1 to 128 typed identities"};
        entry_entity_filter.reserve(entry_entity_filter_value->array().size());
        for (const auto& value : entry_entity_filter_value->array()) {
            if (!value.is_object())
                throw RpcError{-32602, "Source-map entity filters require typed entity objects"};
            const auto* type = value.find("entityType");
            const auto* id = value.find("entityId");
            if (type == nullptr || !type->is_string() || id == nullptr || !id->is_string() || id->string().empty() ||
                id->string().size() > 4096U)
                throw RpcError{-32602, "Source-map entity filters require entityType and nonempty entityId"};
            std::optional<core::SourceMaterializationEntityKind> kind;
            if (type->string() == "function")
                kind = core::SourceMaterializationEntityKind::function;
            else if (type->string() == "parameter")
                kind = core::SourceMaterializationEntityKind::function_parameter;
            else if (type->string() == "type")
                kind = core::SourceMaterializationEntityKind::data_type;
            else if (type->string() == "global")
                kind = core::SourceMaterializationEntityKind::global;
            else if (type->string() == "field")
                kind = core::SourceMaterializationEntityKind::field;
            else if (type->string() == "enum-value")
                kind = core::SourceMaterializationEntityKind::enum_value;
            else if (type->string() == "type-parameter")
                kind = core::SourceMaterializationEntityKind::type_parameter;
            else if (type->string() == "local")
                kind = core::SourceMaterializationEntityKind::local;
            else if (type->string() == "namespace")
                kind = core::SourceMaterializationEntityKind::name_space;
            if (!kind)
                throw RpcError{-32602, "Source-map entity filter contains an unsupported entityType"};
            entry_entity_filter.push_back({*kind, id->string()});
        }
    }
    if (entry_after_ordinal && !entry_page_limit)
        throw RpcError{-32602, "entryAfterOrdinal requires entryLimit"};
    if (entry_entity_filter_value != nullptr && !entry_page_limit)
        throw RpcError{-32602, "entryEntityFilter requires entryLimit"};
    if (entry_page_limit && (params.find("functionId") != nullptr || params.find("functionIds") != nullptr ||
                             params.find("globalId") != nullptr || !include_global_entries ||
                             !mapping_lines.empty() ||
                             (include_high_pcode_source_nodes != nullptr &&
                              include_high_pcode_source_nodes->boolean())))
        throw RpcError{-32602,
                       "Persisted source-map entry pages cannot be combined with entity filters, line filters, or High P-Code maps"};
    const auto* selected_function_id = params.find("functionId");
    const auto* function_entry_addresses_only_value = params.find("functionEntryAddressesOnly");
    if (function_entry_addresses_only_value != nullptr && !function_entry_addresses_only_value->is_boolean())
        throw RpcError{-32602, "functionEntryAddressesOnly must be boolean"};
    const bool function_entry_addresses_only =
        function_entry_addresses_only_value != nullptr && function_entry_addresses_only_value->boolean();
    if (selected_function_id != nullptr &&
        (!selected_function_id->is_string() || selected_function_id->string().empty() ||
         selected_function_id->string().size() > 512U))
        throw RpcError{-32602, "functionId must be a nonempty stable function identity"};
    const auto* function_source_map_entries_only_value = params.find("functionSourceMapEntriesOnly");
    if (function_source_map_entries_only_value != nullptr && !function_source_map_entries_only_value->is_boolean())
        throw RpcError{-32602, "functionSourceMapEntriesOnly must be boolean"};
    const bool function_source_map_entries_only =
        function_source_map_entries_only_value != nullptr && function_source_map_entries_only_value->boolean();
    const auto* function_map_kind_value = params.find("functionMapKind");
    const auto* function_map_limit_value = params.find("functionMapLimit");
    const auto* function_map_after_value = params.find("functionMapAfterOrdinal");
    std::optional<core::SourceMaterializationFunctionMapKind> function_map_kind;
    if (function_map_kind_value != nullptr) {
        if (!function_map_kind_value->is_string())
            throw RpcError{-32602, "functionMapKind must be instruction, coverage, or highPcode"};
        if (function_map_kind_value->string() == "instruction")
            function_map_kind = core::SourceMaterializationFunctionMapKind::instruction;
        else if (function_map_kind_value->string() == "coverage")
            function_map_kind = core::SourceMaterializationFunctionMapKind::instruction_coverage;
        else if (function_map_kind_value->string() == "highPcode")
            function_map_kind = core::SourceMaterializationFunctionMapKind::high_pcode;
        else
            throw RpcError{-32602, "functionMapKind must be instruction, coverage, or highPcode"};
    }
    std::optional<std::size_t> function_map_limit;
    if (function_map_limit_value != nullptr) {
        if (!function_map_limit_value->is_integer() || function_map_limit_value->integer() < 1 ||
            static_cast<std::uint64_t>(function_map_limit_value->integer()) >
                core::contracts::maximum_source_materialization_map_page_size)
            throw RpcError{-32602, "functionMapLimit must be an integer from 1 to 256"};
        function_map_limit = static_cast<std::size_t>(function_map_limit_value->integer());
    }
    std::optional<std::uint64_t> function_map_after_ordinal;
    if (function_map_after_value != nullptr) {
        if (!function_map_after_value->is_string() || function_map_after_value->string().empty())
            throw RpcError{-32602, "functionMapAfterOrdinal must be a nonempty decimal string"};
        const auto& text = function_map_after_value->string();
        std::uint64_t parsed{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
        if (error != std::errc{} || end != text.data() + text.size())
            throw RpcError{-32602, "functionMapAfterOrdinal must be a nonnegative decimal integer"};
        function_map_after_ordinal = parsed;
    }
    if ((function_map_kind.has_value() != function_map_limit.has_value()) ||
        (function_map_after_ordinal && !function_map_kind))
        throw RpcError{-32602, "functionMapKind and functionMapLimit are required together"};
    if (function_map_kind &&
        (selected_function_id == nullptr || params.find("functionIds") != nullptr ||
         params.find("globalId") != nullptr || entry_page_limit || !mapping_lines.empty() ||
         function_source_map_entries_only ||
         (include_high_pcode_source_nodes != nullptr && include_high_pcode_source_nodes->boolean()) ||
         high_pcode_selection_range || cursor_position || function_entry_addresses_only))
        throw RpcError{-32602,
                       "Function-map pages require one selected function without other source-map filters"};
    if (function_source_map_entries_only &&
        (selected_function_id == nullptr || params.find("functionIds") != nullptr ||
         params.find("globalId") != nullptr || entry_page_limit || !mapping_lines.empty() ||
         function_map_kind || high_pcode_selection_range || cursor_position || function_entry_addresses_only ||
         (include_high_pcode_source_nodes != nullptr && include_high_pcode_source_nodes->boolean()) ||
         std::filesystem::path{path}.extension() != ".cpp"))
        throw RpcError{-32602,
                       "functionSourceMapEntriesOnly requires one selected implementation function without other filters"};
    if (high_pcode_selection_range &&
        (include_high_pcode_source_nodes == nullptr || !include_high_pcode_source_nodes->boolean() ||
         selected_function_id == nullptr || params.find("functionIds") != nullptr ||
         params.find("globalId") != nullptr || entry_page_limit.has_value() || !mapping_lines.empty() ||
         std::filesystem::path{path}.extension() != ".cpp"))
        throw RpcError{-32602,
                       "highPcodeSelectionRange requires one generated function .cpp map with High P-Code nodes"};
    if (high_pcode_selection_range)
        include_global_entries = false;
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
    if (selected_global_id != nullptr && !mapping_lines.empty())
        throw RpcError{-32602, "mappingLines cannot be combined with a selected global identity"};
    const auto* selected_global_line = params.find("globalLine");
    const auto* selected_global_declaration_text = params.find("globalDeclarationText");
    if (function_entry_addresses_only &&
        (selected_function_ids.empty() || selected_function_id != nullptr || selected_global_id != nullptr ||
         entry_page_limit.has_value() || !mapping_lines.empty() || high_pcode_selection_range.has_value() ||
         (include_high_pcode_source_nodes != nullptr && include_high_pcode_source_nodes->boolean()) ||
         selected_global_line != nullptr || cursor_position.has_value()))
        throw RpcError{-32602,
                       "functionEntryAddressesOnly requires a selected functionIds batch without other map filters"};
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
    recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider project_query_provider{
        query, context_.project_state.facade};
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
    if (function_map_kind && function_map_limit) {
        if (!query || !context_.project_state.facade || !selected_generated_file_path)
            throw RpcError{-32602, "Function-map pages require an indexed generated implementation file"};
        const std::array selected_member{core::GeneratedSourceFileMember{
            core::GeneratedSourceEntityKind::function, selected_function_id->string(),
            core::GeneratedSourceEntityRole::definition}};
        const auto owners = project_query_provider.generated_source_member_owners(selected_member);
        if (!owners)
            throw RpcError{-32001, "Unable to resolve the selected function's indexed source owner: " +
                                       owners.error().message};
        if (owners->size() != 1U || owners->front().relative_path != *selected_generated_file_path ||
            std::filesystem::path{owners->front().relative_path}.extension() != ".cpp")
            throw RpcError{-32602, "Function-map pages require the selected function's indexed implementation file"};
        const std::array selected_path{*selected_generated_file_path};
        const auto file_summaries = project_query_provider.generated_source_file_summaries_by_path(selected_path);
        if (!file_summaries || file_summaries->size() != 1U ||
            file_summaries->front().relative_path != *selected_generated_file_path ||
            file_summaries->front().kind != core::GeneratedSourceFileKind::implementation)
            throw RpcError{-32001, "Unable to resolve the selected function's implementation-file summary"};
        core::GeneratedSourceFile indexed_file_layout;
        indexed_file_layout.id = file_summaries->front().id;
        indexed_file_layout.relative_path = file_summaries->front().relative_path;
        indexed_file_layout.kind = file_summaries->front().kind;
        indexed_file_layout.group_by_namespace = file_summaries->front().group_by_namespace;
        const auto selected_function = project_query_provider.function_by_identity(selected_function_id->string());
        if (!selected_function)
            throw RpcError{-32001, "Unable to load the selected function snapshot: " +
                                       selected_function.error().message};
        if (!selected_function->has_value())
            throw RpcError{-32602, "The selected function identity is not present in the project"};
        telemetry::Span page_span{"source.map.function_artifact_page", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "source"};
        page_span.attribute("recode.source.file.id", owners->front().file_id);
        page_span.attribute("recode.function.id", selected_function_id->string());
        page_span.attribute("recode.source.map.page.limit", static_cast<std::int64_t>(*function_map_limit));
        const auto page = context_.materialization_service->source_function_map_page(
            *context_.project_state.facade, selected_function_id->string(), *function_map_kind,
            function_map_after_ordinal, *function_map_limit);
        if (!page)
            throw RpcError{-32001, "Unable to read the function source-map page: " + page.error().message};
        if (!page->has_value())
            throw RpcError{-32004, "The selected function has no current source-map artifact"};
        JsonValue::Array entries;
        entries.reserve(page->value().entries_json.size());
        try {
            for (const auto& serialized : page->value().entries_json) {
                auto entry = JsonValue::parse(serialized);
                if (!entry.is_object())
                    throw std::runtime_error("Function source-map rows must be JSON objects");
                entries.push_back(std::move(entry));
            }
        } catch (const std::exception& error) {
            throw RpcError{-32001, "The persisted function source-map page is malformed: " +
                                       std::string{error.what()}};
        }
        const auto source_artifact = generated_function_artifact(
            selected_function->value(), nullptr, nullptr, query, nullptr, true, false,
            source::GeneratedFunctionArtifactBuildMode::source_text);
        if (!source_artifact)
            throw RpcError{-32001, "Unable to resolve source text for the selected function-map page"};
        constexpr std::uintmax_t maximum_document_bytes{16U * 1024U * 1024U};
        constexpr std::size_t maximum_document_lines{250000U};
        const auto& materializer = *context_.materialization_service;
        if (indexed_file_layout.group_by_namespace) {
            bool remapped{};
            if (const auto member = read_bounded_generated_function_member(
                    path, selected_function_id->string(), maximum_document_bytes, maximum_document_lines)) {
                const auto line_map = materializer.map_document_source_lines(
                    source_artifact->source, member->second, maximum_document_bytes, maximum_document_lines);
                if (line_map) {
                    remap_source_map_ranges(entries, *line_map, member->first);
                    remapped = true;
                }
            }
            if (!remapped) {
                const auto signature = selected_function->value().signature
                                           ? selected_function->value().signature
                                           : source_artifact->signature;
                const bool member_function = signature && signature->this_call;
                const auto qualified = TypeRendering::source_qualified_function_name(
                    selected_function->value().name, selected_function->value().namespace_name);
                const auto separator = qualified.rfind("::");
                const auto name_space =
                    !member_function && separator != std::string::npos ? qualified.substr(0U, separator)
                                                                        : std::string{};
                const auto line_offset = function_file_member_line_offset(path, selected_function_id->string());
                const auto line_map = materializer.map_composed_member_source_lines(
                    core::SourceMaterializationComposedMemberLineMapRequest{
                        .source = source_artifact->source,
                        .header = false,
                        .strip_namespace = indexed_file_layout.group_by_namespace,
                        .name_space = name_space,
                    });
                if (!line_map)
                    throw RpcError{-32001, "Unable to align the selected function source-map page: " +
                                               line_map.error().message};
                remap_source_map_ranges(entries, *line_map, line_offset);
            }
        } else {
            const auto published_source = read_bounded_generated_source(path, maximum_document_bytes);
            const auto line_map = published_source
                                      ? materializer.map_document_source_lines(
                                            source_artifact->source, *published_source, maximum_document_bytes,
                                            maximum_document_lines)
                                      : core::Result<std::vector<std::uint32_t>>{std::unexpected(core::Error{
                                            core::DiagnosticCode::invalid_argument,
                                            "Published generated source is unavailable", {}})};
            if (line_map) {
                remap_source_map_ranges(entries, *line_map, 0U);
            } else {
                const auto signature = selected_function->value().signature
                                           ? selected_function->value().signature
                                           : source_artifact->signature;
                const auto emitted_name = TypeRendering::source_function_declaration_name(
                    selected_function->value().name, selected_function->value().namespace_name,
                    signature && signature->this_call);
                const auto line_offset = function_file_source_line_offset(
                    path, selected_function_id->string(), source_artifact->source, emitted_name);
                shift_source_map_ranges(entries, line_offset);
            }
        }
        const auto kind_name = *function_map_kind == core::SourceMaterializationFunctionMapKind::instruction
                                   ? std::string{"instruction"}
                               : *function_map_kind == core::SourceMaterializationFunctionMapKind::instruction_coverage
                                   ? std::string{"coverage"}
                                   : std::string{"highPcode"};
        JsonValue::Object page_metadata{{"mapKind", kind_name},
                                        {"inputFingerprint", page->value().input_fingerprint},
                                        {"sourceTaskRunId", std::to_string(page->value().source_task_run_id)},
                                        {"totalEntries", std::to_string(page->value().total_entries)}};
        if (page->value().next_cursor)
            page_metadata.emplace("nextCursor", std::to_string(*page->value().next_cursor));
        JsonValue::Object response{{"documentPath", path},
                                   {"sourceVersion", static_cast<std::int64_t>(source_version())},
                                   {"entries", JsonValue::Array{}},
                                   {"instructionMappings", JsonValue::Array{}},
                                   {"instructionCoverageMappings", JsonValue::Array{}},
                                   {"functionMapPage", std::move(page_metadata)}};
        if (*function_map_kind == core::SourceMaterializationFunctionMapKind::instruction)
            response.insert_or_assign("instructionMappings", std::move(entries));
        else if (*function_map_kind == core::SourceMaterializationFunctionMapKind::instruction_coverage)
            response.insert_or_assign("instructionCoverageMappings", std::move(entries));
        else
            response.emplace("highPcodeSourceNodes", std::move(entries));
        page_span.attribute("recode.source.map.page.total_entries",
                            static_cast<std::int64_t>(page->value().total_entries));
        page_span.attribute("recode.source.map.page.returned_entries",
                            static_cast<std::int64_t>(page->value().entries_json.size()));
        page_span.attribute("recode.source.map.page.source_task_run_id",
                            static_cast<std::int64_t>(page->value().source_task_run_id));
        page_span.result(page->value().next_cursor ? "page_has_more" : "page_complete");
        return JsonValue{std::move(response)};
    }
    const bool indexed_bounded_implementation_mapping =
        query && selected_generated_file_path && std::filesystem::path{path}.extension() == ".cpp" &&
        selected_function_ids.empty() && selected_global_id == nullptr &&
        ((function_source_map_entries_only && selected_function_id != nullptr) ||
         (!mapping_lines.empty() && selected_function_id == nullptr));
    std::optional<core::GeneratedSourceFile> selected_generated_layout;
    if (query && selected_generated_file_path) {
        if (indexed_bounded_implementation_mapping) {
            const std::array selected_path{*selected_generated_file_path};
            const auto file_summaries = project_query_provider.generated_source_file_summaries_by_path(selected_path);
            if (!file_summaries)
                throw RpcError{-32001, "Unable to resolve the selected generated source-file summary: " +
                                           file_summaries.error().message};
            if (!file_summaries->empty()) {
                const auto& summary = file_summaries->front();
                if (summary.relative_path != *selected_generated_file_path ||
                    summary.kind != core::GeneratedSourceFileKind::implementation)
                    throw RpcError{-32602, "The selected path is not an indexed generated implementation."};
                selected_generated_layout.emplace();
                selected_generated_layout->id = summary.id;
                selected_generated_layout->relative_path = summary.relative_path;
                selected_generated_layout->kind = summary.kind;
                selected_generated_layout->group_by_namespace = summary.group_by_namespace;
            }
        } else {
            // Full member hydration is reserved for source-map modes that need the complete layout.
            auto selected_file = project_query_provider.generated_source_file_by_path(*selected_generated_file_path);
            if (!selected_file)
                throw RpcError{-32001, "Unable to resolve the selected generated source file: " +
                                           selected_file.error().message};
            if (*selected_file) {
                if ((**selected_file).relative_path != *selected_generated_file_path)
                    throw RpcError{-32602, "The selected generated path does not match its indexed file."};
                selected_generated_layout = std::move(**selected_file);
            }
        }
        if (selected_generated_layout && !function_source_map_entries_only) {
            const auto target = std::filesystem::path{context_.project_state.descriptor.rootPath} / "recode" /
                                *selected_generated_file_path;
            constexpr std::uintmax_t maximum_selected_source_bytes{16U * 1024U * 1024U};
            const auto materialized_source =
                recode::runtime::source_materialization::GeneratedSourceFileReader::inspect_bounded(
                    target, maximum_selected_source_bytes);
            if (!materialized_source)
                throw RpcError{-32001, "Unable to inspect the selected generated source file: " +
                                           materialized_source.error().message};
            if (!materialized_source->has_value() && selected_generated_layout) {
                // A deferred source/tree inventory may omit a valid indexed file. Publish only the selected file.
                static_cast<void>(publish_generated_source_file(selected_generated_layout->id));
                span.attribute("recode.source.map.file_materialized_on_demand", true);
            }
        }
    }
    if (entry_page_limit) {
        if (!query || !selected_generated_layout || !context_.project_state.facade)
            throw RpcError{-32602, "Paged source maps require an indexed generated source file in an open project"};
        telemetry::Span page_span{"source.map.persisted_entry_page", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "source"};
        page_span.attribute("recode.source.file.id", selected_generated_layout->id);
        page_span.attribute("recode.source.map.page.limit", static_cast<std::int64_t>(*entry_page_limit));
        page_span.attribute("recode.source.map.page.filter_count",
                            static_cast<std::int64_t>(entry_entity_filter.size()));
        if (entry_after_ordinal)
            page_span.attribute("recode.source.map.page.after_ordinal",
                                std::to_string(*entry_after_ordinal));
        const auto page = context_.materialization_service->source_map_page(
            *context_.project_state.facade, core::SourceFileIdentity{selected_generated_layout->id},
            entry_entity_filter, entry_after_ordinal, *entry_page_limit);
        if (!page)
            throw RpcError{-32001, "Unable to read the persisted source-map page: " + page.error().message};
        if (!page->has_value())
            throw RpcError{-32004, "The selected generated file has no current persisted source map"};
        JsonValue::Array entries;
        entries.reserve(page->value().entries.size());
        std::vector<std::string> owner_type_ids;
        owner_type_ids.reserve(page->value().entries.size());
        for (const auto& entry : page->value().entries) {
            const auto owner_id = entry.owner_id.empty() &&
                                          entry.entity_kind == core::SourceMaterializationEntityKind::data_type
                                      ? std::string_view{entry.entity_id}
                                      : std::string_view{entry.owner_id};
            if (!owner_id.empty() && std::ranges::find(owner_type_ids, owner_id) == owner_type_ids.end())
                owner_type_ids.emplace_back(owner_id);
        }
        std::unordered_map<std::string, core::DataTypeKind> owner_type_kinds;
        if (!owner_type_ids.empty()) {
            const auto owner_types = project_query_provider.data_types_by_identity_checked(owner_type_ids);
            if (!owner_types)
                throw RpcError{-32001, "Unable to resolve source-map owner type metadata: " +
                                           owner_types.error().message};
            owner_type_kinds.reserve(owner_types->size());
            for (const auto& type : *owner_types)
                owner_type_kinds.insert_or_assign(type.id, type.kind);
        }
        for (const auto& entry : page->value().entries) {
            const auto owner_id = entry.owner_id.empty() &&
                                          entry.entity_kind == core::SourceMaterializationEntityKind::data_type
                                      ? std::string_view{entry.entity_id}
                                      : std::string_view{entry.owner_id};
            const auto owner_type_kind = owner_type_kinds.find(std::string{owner_id});
            entries.push_back(persisted_source_map_entry_json(
                entry, owner_type_kind == owner_type_kinds.end()
                           ? std::nullopt
                           : std::optional<core::DataTypeKind>{owner_type_kind->second}));
        }
        JsonValue::Object page_metadata{{"fileGeneration", std::to_string(page->value().file_generation)},
                                        {"projectRevision", std::to_string(page->value().project_revision)},
                                        {"contentDigest", page->value().content_digest}};
        if (page->value().next_cursor)
            page_metadata.emplace("nextCursor", std::to_string(*page->value().next_cursor));
        page_span.attribute("recode.source.map.page.returned_entries",
                            static_cast<std::int64_t>(page->value().entries.size()));
        page_span.result(page->value().next_cursor ? "page_has_more" : "page_complete");
        JsonValue::Object response{{"documentPath", path},
                                   {"sourceVersion", static_cast<std::int64_t>(source_version())},
                                   {"entries", std::move(entries)},
                                   {"instructionMappings", JsonValue::Array{}},
                                   {"instructionCoverageMappings", JsonValue::Array{}},
                                   {"mapPage", std::move(page_metadata)}};
        span.attribute("recode.source.map.entry_count",
                       static_cast<std::int64_t>(page->value().entries.size()));
        span.result("persisted_entry_page");
        return JsonValue{std::move(response)};
    }
    if (cursor_position && query && selected_generated_layout && selected_global_id == nullptr &&
        include_global_entries &&
        (include_high_pcode_source_nodes == nullptr || !include_high_pcode_source_nodes->boolean()) &&
        context_.project_state.facade) {
        telemetry::Span persisted_map_span{"source.map.persisted_generation_lookup",
                                           telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        persisted_map_span.attribute("recode.source.file.id", selected_generated_layout->id);
        const auto cursor = context_.materialization_service->source_map_cursor(
            *context_.project_state.facade, core::SourceFileIdentity{selected_generated_layout->id},
            cursor_position->first, cursor_position->second);
        if (!cursor)
            throw RpcError{-32001, "Unable to resolve the current generated source map cursor: " +
                                       cursor.error().message};
        if (cursor->has_value() && cursor->value().file_generation != 0U &&
            cursor->value().relative_path == selected_generated_layout->relative_path) {
            if (cursor->value().entry &&
                cursor->value().entry->entity_kind == core::SourceMaterializationEntityKind::function &&
                selected_function_id == nullptr &&
                (std::filesystem::path{path}.extension() == ".cpp" ||
                 std::filesystem::path{path}.extension() == ".h")) {
                // A persisted function-body range only identifies the owning artifact. Resolve the same cursor
                // against that one function's rich artifact map so parameter/type/local tokens are not shadowed
                // by the broad function range and the lookup remains independent of other file members.
                auto selected_params = params.object();
                selected_params.insert_or_assign("functionId", cursor->value().entry->entity_id);
                persisted_map_span.result("function_owner_selected_for_rich_cursor_map");
                return source_map(JsonValue{std::move(selected_params)}, query, search_request_id, cursor_position);
            }
            if (cursor->value().entry && selected_function_id == nullptr) {
                JsonValue::Array entries;
                const auto& entry = *cursor->value().entry;
                const auto owner_id = entry.owner_id.empty() &&
                                              entry.entity_kind == core::SourceMaterializationEntityKind::data_type
                                          ? std::string_view{entry.entity_id}
                                          : std::string_view{entry.owner_id};
                const auto owner_type = owner_id.empty()
                                            ? std::optional<core::DataTypeDescriptor>{}
                                            : project_query_provider.load_type_descriptor(owner_id);
                entries.push_back(persisted_source_map_entry_json(
                    entry, owner_type ? std::optional<core::DataTypeKind>{owner_type->kind} : std::nullopt));
                JsonValue::Object response{{"documentPath", path},
                                           {"sourceVersion", static_cast<std::int64_t>(source_version())},
                                           {"entries", std::move(entries)},
                                           {"instructionMappings", JsonValue::Array{}},
                                           {"instructionCoverageMappings", JsonValue::Array{}}};
                persisted_map_span.result("current_generation_cursor_hit");
                span.attribute("recode.source.map.entry_count", std::int64_t{1});
                span.attribute("recode.source.map.file_generation",
                               static_cast<std::int64_t>(cursor->value().file_generation));
                span.result("mapped_from_persisted_generation");
                return JsonValue{std::move(response)};
            }
        }
        persisted_map_span.result(cursor->has_value() ? "cursor_miss" : "no_persisted_map");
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
            constexpr std::uintmax_t maximum_global_header_bytes{16U * 1024U * 1024U};
            const auto contents = recode::runtime::source_materialization::GeneratedSourceFileReader::read_bounded(
                global_path, maximum_global_header_bytes);
            if (!contents)
                throw RpcError{-32001, "Unable to read the generated global header: " + contents.error().message};
            if (!contents->has_value())
                return std::nullopt;
            std::string_view source{**contents};
            std::size_t cursor{};
            std::uint64_t line_number{};
            const auto next_line = [&source, &cursor](std::string_view& line) {
                if (cursor >= source.size())
                    return false;
                const auto end = source.find('\n', cursor);
                line = source.substr(cursor, end == std::string_view::npos ? std::string_view::npos : end - cursor);
                cursor = end == std::string_view::npos ? source.size() : end + 1U;
                if (!line.empty() && line.back() == '\r')
                    line.remove_suffix(1U);
                return true;
            };
            std::string_view line;
            while (next_line(line)) {
                if (line == marker) {
                    // The marker can be followed by generated namespace wrappers before the inline definition.
                    // Stay within this one marker block and skip only those wrappers; the work is bounded by the
                    // selected symbol's namespace depth and never scans the surrounding project inventory.
                    while (next_line(line)) {
                        ++line_number;
                        if (line == "// </recode-global>")
                            break;
                        if (line.starts_with("namespace ") || line.starts_with("} // namespace "))
                            continue;
                        const auto name_token = find_global_name_token(line);
                        if (name_token && line_number <= std::numeric_limits<std::uint32_t>::max())
                            return std::pair{static_cast<std::uint32_t>(line_number), std::string{line}};
                        // A generated declaration occupies one line. Do not allow a malformed marker to match
                        // an unrelated later global declaration.
                        break;
                    }
                    break;
                }
                ++line_number;
            }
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
        const auto outer_type = project_query_provider.load_type_descriptor(effective_type_id);
        const auto outer_kind = outer_type ? outer_type->kind : core::DataTypeKind::unknown;
        auto concrete_type_id = effective_type_id;
        auto concrete_type = outer_type;
        std::set<std::string> visited_type_ids;
        while (concrete_type &&
               (concrete_type->kind == core::DataTypeKind::pointer ||
                concrete_type->kind == core::DataTypeKind::array) &&
               visited_type_ids.insert(concrete_type_id).second) {
            concrete_type_id = concrete_type->element_type;
            concrete_type = project_query_provider.load_type_descriptor(concrete_type_id);
            if (!concrete_type && TypeRendering::is_ghidra_null_type_identity(concrete_type_id)) {
                concrete_type_id = "type.void";
                concrete_type = project_query_provider.load_type_descriptor(concrete_type_id);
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
        const auto membership = project_query_provider.generated_source_file_for_member(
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
    std::span<const core::FunctionSnapshot> source_map_functions;
    bool functions_match_document{};
    if (query && selected_function_id != nullptr) {
        const auto snapshot = query->pinned_snapshot();
        if (!snapshot)
            throw RpcError{-32001, "Unable to pin the project query for selected function mapping."};
        recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider snapshot_provider{
            snapshot};
        const auto function = snapshot_provider.function_by_identity(selected_function_id->string());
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
        const auto file = project_query_provider.generated_source_file_by_path(*relative_path);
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
        const auto functions = project_query_provider.function_snapshots_by_identity(selected_function_ids);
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
    } else if (query && selected_generated_layout &&
               (std::filesystem::path{path}.extension() == ".h" ||
                std::filesystem::path{path}.extension() == ".cpp")) {
        const auto role = std::filesystem::path{path}.extension() == ".h"
                              ? core::GeneratedSourceEntityRole::declaration
                              : core::GeneratedSourceEntityRole::definition;
        std::size_t function_query_batch_count{};
        if (role == core::GeneratedSourceEntityRole::definition && !mapping_lines.empty()) {
            telemetry::Span owner_span{"source.map.persisted_line_owner_selection",
                                       telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
            owner_span.attribute("recode.source.file.id", selected_generated_layout->id);
            owner_span.attribute("recode.source.map.requested_line_count",
                                 static_cast<std::int64_t>(mapping_lines.size()));
            if (!context_.project_state.facade)
                throw RpcError{-32001, "The project runtime is unavailable for indexed source-map lookup."};
            const auto line_owners = context_.materialization_service->source_map_function_owners_for_lines(
                *context_.project_state.facade, core::SourceFileIdentity{selected_generated_layout->id},
                mapping_lines, 128U);
            if (!line_owners) {
                owner_span.fail(line_owners.error(), "indexed_line_owner_lookup_failed");
                throw RpcError{-32001, "Unable to resolve source-map line owners in the selected generated file: " +
                                           line_owners.error().message};
            }
            if (!line_owners->has_value()) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "The generated implementation has no current persisted source map; refresh the selected file");
                owner_span.fail(error, "current_source_map_missing");
                throw RpcError{-32004, error.message};
            }
            std::vector<std::string> selected_ids = std::move(**line_owners);
            std::vector<core::GeneratedSourceFileMember> selected_members;
            selected_members.reserve(selected_ids.size());
            for (const auto& function_id : selected_ids)
                selected_members.push_back(
                    {core::GeneratedSourceEntityKind::function, function_id, role});
            if (!selected_members.empty()) {
                const auto indexed_owners = project_query_provider.generated_source_member_owners(selected_members);
                if (!indexed_owners) {
                    owner_span.fail(indexed_owners.error(), "owner_membership_query_failed");
                    throw RpcError{-32001, "Unable to verify generated source line-owner membership: " +
                                               indexed_owners.error().message};
                }
                std::unordered_set<std::string> unverified_ids{selected_ids.begin(), selected_ids.end()};
                for (const auto& owner : *indexed_owners) {
                    if (owner.file_id != selected_generated_layout->id ||
                        !unverified_ids.erase(owner.member.entity_id)) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "A generated source line owner does not match indexed file membership");
                        owner_span.fail(error, "owner_membership_mismatch");
                        throw RpcError{-32001, "A generated source line owner does not match indexed file membership"};
                    }
                }
                if (!unverified_ids.empty()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "A generated source line owner is absent from indexed file membership");
                    owner_span.fail(error, "owner_membership_missing");
                    throw RpcError{-32001, "A generated source line owner is absent from the indexed file membership"};
                }
            }
            for (std::size_t offset{}; offset < selected_ids.size();
                 offset += core::contracts::maximum_function_snapshot_identity_batch_size) {
                const auto count = std::min(core::contracts::maximum_function_snapshot_identity_batch_size,
                                            selected_ids.size() - offset);
                const auto batch = std::span<const std::string>{selected_ids}.subspan(offset, count);
                const auto functions = project_query_provider.function_snapshots_by_identity(batch);
                if (!functions) {
                    owner_span.fail(functions.error(), "function_snapshot_query_failed");
                    throw RpcError{-32001, "Unable to load source-map line owners: " + functions.error().message};
                }
                if (functions->size() != count) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::conflict,
                        "A generated source line owner is no longer present in the project");
                    owner_span.fail(error, "function_snapshot_missing");
                    throw RpcError{-32001, "A generated source line owner is no longer present in the project"};
                }
                selected_functions.insert(selected_functions.end(), functions->begin(), functions->end());
                ++function_query_batch_count;
            }
            owner_span.attribute("recode.source.map.selected_function_count",
                                 static_cast<std::int64_t>(selected_functions.size()));
            owner_span.attribute("recode.source.map.function_query_batch_count",
                                 static_cast<std::int64_t>(function_query_batch_count));
            owner_span.result("selected_persisted_source_map_body_ranges");
        } else {
            auto selection = project_query_provider.load_source_map_functions(*selected_generated_layout, role);
            if (!selection)
                throw RpcError{-32001, "Unable to load generated file source-map functions: " +
                                           selection.error().message};
            function_query_batch_count = selection->function_batch_count;
            selected_functions = std::move(selection->functions);
        }
        source_map_functions = std::span<const core::FunctionSnapshot>{selected_functions};
        functions_match_document = true;
        span.attribute("recode.source.map.function_lookup",
                       !mapping_lines.empty() && role == core::GeneratedSourceEntityRole::definition
                           ? "generated_file_line_owner_identity_batches"
                           : "generated_file_member_identity_batches");
        span.attribute("recode.source.map.function_batch_size",
                       static_cast<std::int64_t>(selected_functions.size()));
        span.attribute("recode.source.map.function_query_batch_count",
                       static_cast<std::int64_t>(function_query_batch_count));
    }
    if (function_entry_addresses_only) {
        JsonValue::Array addresses;
        addresses.reserve(selected_functions.size());
        for (const auto& function : selected_functions)
            addresses.push_back(object({{"functionId", function.key.entity.value()},
                                        {"address", context_.address_string(function.key.entry)}}));
        span.attribute("recode.source.map.function_entry_address_count",
                       static_cast<std::int64_t>(addresses.size()));
        span.result("function_entry_addresses_only");
        return JsonValue{object({{"documentPath", path},
                                {"sourceVersion", static_cast<std::int64_t>(source_version())},
                                {"entries", JsonValue::Array{}},
                                {"instructionMappings", JsonValue::Array{}},
                                {"instructionCoverageMappings", JsonValue::Array{}},
                                {"functionEntryAddresses", std::move(addresses)}})};
    }
    auto type_lookup_cache =
        std::make_shared<std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>>();
    if (query && std::filesystem::path{path}.extension() == ".h" && !selected_generated_layout) {
        const auto relative_path = GeneratedSourceRepository::generated_source_relative_path(
            path, context_.project_state.descriptor.rootPath);
        if (relative_path) {
            const auto layout = project_query_provider.generated_source_file_by_path(*relative_path);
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
    std::unordered_map<core::NamespaceId, std::string, core::NamespaceIdentityHash> current_path_by_namespace_id;
    if (query && !selected_namespace_ids.empty()) {
        const auto selected_paths = project_query_provider.namespace_paths_by_identity_checked(selected_namespace_ids);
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
        const auto resolved = project_query_provider.namespace_ids_by_current_paths_checked(requested_paths);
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
    std::vector<const core::DataTypeDescriptor*> source_map_type_closure;
    source_map_type_closure.reserve(type_lookup_cache->size());
    for (const auto& [type_id, descriptor] : *type_lookup_cache) {
        static_cast<void>(type_id);
        if (descriptor)
            source_map_type_closure.push_back(std::addressof(*descriptor));
    }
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
        .instruction_mapping_lines = mapping_lines,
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
        .type_dependency_closure = source_map_type_closure,
        .render_type_declarations =
            [this, query, project_query_provider,
             selected_layout = selected_generated_layout ? std::addressof(*selected_generated_layout) : nullptr](
                const auto&, std::string_view relative_path) {
                const core::GeneratedSourceFile* generic_layout{};
                std::optional<core::GeneratedSourceFile> loaded_layout;
                if (selected_layout != nullptr && selected_layout->relative_path == relative_path) {
                    generic_layout = selected_layout;
                } else {
                    const auto layout_result = project_query_provider.generated_source_file_by_path(relative_path);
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
                constexpr std::uintmax_t maximum_type_map_source_bytes{16U * 1024U * 1024U};
                const auto current_source =
                    recode::runtime::source_materialization::GeneratedSourceFileReader::read_bounded(
                        target, maximum_type_map_source_bytes);
                if (!current_source)
                    throw RpcError{-32001, "Unable to read the current generated source header: " +
                                               current_source.error().message};
                if (current_source->has_value())
                    return std::move(**current_source);
                return generated_source_header_content(relative_path, query, generic_layout);
            },
        .global_entries =
            [this, query, project_query_provider, include_global_entries, selected_generated_file_path,
             selected_layout = selected_generated_layout ? std::addressof(*selected_generated_layout) : nullptr](
                std::string_view path) {
                if (!include_global_entries)
                    return JsonValue::Array{};
                std::optional<core::GeneratedSourceFile> synthetic_definition_layout;
                const core::GeneratedSourceFile* layout_pointer = selected_layout;
                auto normalized_path = std::string{path};
                std::ranges::replace(normalized_path, '\\', '/');
                if (layout_pointer == nullptr && query != nullptr && selected_generated_file_path &&
                    std::filesystem::path{*selected_generated_file_path}.extension() == ".cpp") {
                    auto declaration_path = std::filesystem::path{*selected_generated_file_path};
                    declaration_path.replace_extension(".h");
                    if (core::generated_global_definition_relative_path(declaration_path.generic_string()).generic_string() ==
                        *selected_generated_file_path) {
                        const auto declaration = project_query_provider.generated_source_file_by_path(
                            declaration_path.generic_string());
                        if (!declaration)
                            throw RpcError{-32001, "Unable to resolve a global definition's declaration layout: " +
                                                       declaration.error().message};
                        if (declaration->has_value() &&
                            declaration->value().kind == core::GeneratedSourceFileKind::header) {
                            synthetic_definition_layout.emplace();
                            synthetic_definition_layout->id = core::generated_source_file_identity(
                                *selected_generated_file_path).id;
                            synthetic_definition_layout->relative_path = *selected_generated_file_path;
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
                    constexpr std::uintmax_t maximum_global_source_bytes{16U * 1024U * 1024U};
                    const auto current_source =
                        recode::runtime::source_materialization::GeneratedSourceFileReader::read_bounded(
                            target, maximum_global_source_bytes);
                    if (!current_source)
                        throw RpcError{-32001, "Unable to read the generated global implementation: " +
                                                   current_source.error().message};
                    if (current_source->has_value())
                        source_override = std::move(**current_source);
                }
                return generated_global_source_entries(file_symbols, query, metadata, std::addressof(layout),
                                                       source_override);
            },
        .function_entries =
            [this, query, cursor_position,
             indexed_file_layout = selected_generated_layout ? std::addressof(*selected_generated_layout) : nullptr,
             include_namespace_entries = selected_function_id != nullptr,
             skip_instruction_mappings = high_pcode_selection_range.has_value() || function_source_map_entries_only,
             function_source_map_entries_only](
                const auto& function, std::string_view document_path, bool include_pcode) {
                telemetry::Span function_map_span{"source.map.function_entry_build",
                                                   telemetry::current_operation_id(),
                                                   telemetry::SpanKind::internal, "source"};
                function_map_span.attribute("recode.function.id", function.key.entity.value());
                if (function_source_map_entries_only || (cursor_position && !include_pcode)) {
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
                        if (function_source_map_entries_only) {
                            function_map_span.result("source_entries_mapped_without_semantic_arrays");
                            return mapped;
                        }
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
                                const bool contains_cursor = static_cast<std::int64_t>(line) >= start_line &&
                                    static_cast<std::int64_t>(line) <= end_line &&
                                    (static_cast<std::int64_t>(line) != start_line ||
                                     static_cast<std::int64_t>(character) >= start_character) &&
                                    (static_cast<std::int64_t>(line) != end_line ||
                                     static_cast<std::int64_t>(character) < end_character);
                                if (!contains_cursor)
                                    return false;
                                const auto* entity_type = entry.find("entityType");
                                const auto* edit_target = entry.find("editTarget");
                                if (entity_type == nullptr || !entity_type->is_string() ||
                                    entity_type->string() != "function" || edit_target == nullptr ||
                                    !edit_target->is_string() || edit_target->string() != "prototype")
                                    return true;
                                // The source-text-only declaration map also contains a broad prototype range that
                                // spans the function body. It must not shadow more specific parameter and return
                                // type ranges from the complete persisted artifact map. Keep the fast path only for
                                // the narrow identifier token itself.
                                const auto* name = entry.find("name");
                                return name != nullptr && name->is_string() && start_line == end_line &&
                                       start_character <= end_character &&
                                       static_cast<std::uint64_t>(end_character - start_character) ==
                                           name->string().size();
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
                                                             !cursor_position.has_value() &&
                                                                 !skip_instruction_mappings);
                function_map_span.result("function_entries_mapped");
                return mapped;
            }};
    auto response = source::SourceMappingService::map(
        path, include_high_pcode_source_nodes != nullptr && include_high_pcode_source_nodes->boolean(), context);
    if (!mapping_lines.empty()) {
        span.attribute("recode.source.map.mapping_line_filter_count",
                       static_cast<std::int64_t>(mapping_lines.size()));
        span.attribute("recode.source.map.filtered_instruction_mapping_count",
                       static_cast<std::int64_t>(response.at("instructionMappings").array().size()));
        span.attribute("recode.source.map.filtered_coverage_mapping_count",
                       static_cast<std::int64_t>(response.at("instructionCoverageMappings").array().size()));
    }
    if (high_pcode_selection_range) {
        auto* source_nodes_value = response.find("highPcodeSourceNodes");
        if (source_nodes_value == nullptr || !source_nodes_value->is_array())
            throw RpcError{-32001, "The selected function did not produce High P-Code source mappings"};
        auto& source_nodes = source_nodes_value->array();
        auto* source_entries_value = response.find("entries");
        if (source_entries_value == nullptr || !source_entries_value->is_array())
            throw RpcError{-32001, "The selected function did not produce source entity mappings"};
        auto& source_entries = source_entries_value->array();
        const auto select_ranges = [&](JsonValue::Array& values) {
            if (values.size() > core::contracts::maximum_source_materialization_selection_candidates)
                throw RpcError{-32602, "The selected function produced too many source-map candidates"};
            std::vector<core::SourceMaterializationRangeCandidate> candidates;
            candidates.reserve(values.size());
            const auto read_coordinate = [](const JsonValue& range, std::string_view key)
                -> std::optional<std::uint32_t> {
                const auto* value = range.find(key);
                if (value == nullptr || !value->is_integer() || value->integer() < 0 ||
                    static_cast<std::uint64_t>(value->integer()) > std::numeric_limits<std::uint32_t>::max())
                    return std::nullopt;
                return static_cast<std::uint32_t>(value->integer());
            };
            for (const auto& value : values) {
                core::SourceMaterializationRangeCandidate candidate;
                if (value.is_object()) {
                    const auto* range = value.find("range");
                    if (range != nullptr && range->is_object()) {
                        const auto start_line = read_coordinate(*range, "startLine");
                        const auto start_column = read_coordinate(*range, "startCharacter");
                        const auto end_line = read_coordinate(*range, "endLine");
                        const auto end_column = read_coordinate(*range, "endCharacter");
                        if (start_line && start_column && end_line && end_column)
                            candidate.range = {*start_line, *start_column, *end_line, *end_column};
                        else
                            candidate.range = {1U, 0U, 0U, 0U}; // Invalid ranges are ignored by the pure selector.
                    } else {
                        candidate.range = {1U, 0U, 0U, 0U};
                    }
                    const auto* selectable = value.find("selectable");
                    candidate.selectable = selectable != nullptr && selectable->is_boolean() && selectable->boolean();
                } else {
                    candidate.range = {1U, 0U, 0U, 0U};
                }
                candidates.push_back(candidate);
            }
            const auto [start_line, start_character, end_line, end_character] = *high_pcode_selection_range;
            const auto selected = context_.materialization_service->select_source_map_ranges(
                candidates,
                core::SourceMaterializationSelectionRange{start_line, start_character, end_line, end_character},
                core::contracts::maximum_source_materialization_selection_results);
            if (!selected)
                throw RpcError{-32001, "Unable to select source-map ranges: " + selected.error().message};
            JsonValue::Array narrowed;
            narrowed.reserve(selected->candidate_indexes.size());
            for (const auto index : selected->candidate_indexes)
                narrowed.push_back(std::move(values[index]));
            values = std::move(narrowed);
            return std::tuple{candidates.size(), selected->matching_count, values.size(), selected->truncated};
        };
        const auto [captured_count, matched_node_count, returned_node_count, nodes_truncated] =
            select_ranges(source_nodes);
        const auto [captured_entry_count, matched_entry_count, returned_entry_count, entries_truncated] =
            select_ranges(source_entries);
        if (auto* mappings = response.find("instructionMappings"); mappings != nullptr && mappings->is_array())
            mappings->array().clear();
        if (auto* coverage = response.find("instructionCoverageMappings");
            coverage != nullptr && coverage->is_array())
            coverage->array().clear();
        span.attribute("recode.source.map.high_pcode_selection.captured_node_count",
                       static_cast<std::int64_t>(captured_count));
        span.attribute("recode.source.map.high_pcode_selection.returned_node_count",
                       static_cast<std::int64_t>(returned_node_count));
        span.attribute("recode.source.map.high_pcode_selection.returned_entry_count",
                       static_cast<std::int64_t>(returned_entry_count));
        span.attribute("recode.source.map.high_pcode_selection.captured_entry_count",
                       static_cast<std::int64_t>(captured_entry_count));
        span.attribute("recode.source.map.high_pcode_selection.matched_node_count",
                       static_cast<std::int64_t>(matched_node_count));
        span.attribute("recode.source.map.high_pcode_selection.matched_entry_count",
                       static_cast<std::int64_t>(matched_entry_count));
        span.attribute("recode.source.map.high_pcode_selection.nodes_truncated", nodes_truncated);
        span.attribute("recode.source.map.high_pcode_selection.entries_truncated", entries_truncated);
    }
    span.attribute("recode.source.map.entry_count",
                   static_cast<std::int64_t>(response.at("entries").array().size()));
    span.result("mapped");
    return response;
}

} // namespace recode::runtime::rpc::service
