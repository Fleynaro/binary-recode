// Module purpose: This module resolves generated-source cursors and static addresses to canonical symbols for
// navigation.
export module recode.runtime.rpc.service.source.resolution;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_source_repository;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;

/// Supplies canonical query snapshots and generated-source callbacks for cursor and instruction resolution.
/// Borrowed collections remain stable under BackendService's shared request/state read lock; cache writes use their
/// repository-local synchronization.
struct SourceResolutionContext final {
    /// Read-only project query used to inspect the current model.
    std::shared_ptr<const core::contracts::IProjectQuery> query;
    /// Runtime-provider lookup for indexed functions containing one address.
    std::function<core::Result<std::vector<core::FunctionSnapshot>>(core::Address)> function_candidates_containing;
    /// Runtime-provider lookup for a function's indexed generated-source owner.
    std::function<core::Result<std::optional<core::GeneratedSourceFile>>(
        core::GeneratedSourceEntityKind, std::string_view, core::GeneratedSourceEntityRole)>
        generated_source_file_for_member;
    /// Runtime-provider lookup for one typed descriptor used to enrich a selected cursor result.
    std::function<std::optional<core::DataTypeDescriptor>(std::string_view)> data_type_by_identity;
    /// Runtime-provider lookup for the selected function whose source document is being resolved.
    std::function<core::Result<std::optional<core::FunctionSnapshot>>(std::string_view)>
        function_by_identity;
    /// Lookup into the already-retained type metadata snapshot; null means use the selected query as a fallback.
    std::function<const core::DataTypeDescriptor*(std::string_view)> find_type;
    /// Projected function records owned or indexed by this value.
    const std::vector<core::FunctionSnapshot>& functions;
    /// Root directory that contains the project files and generated sources.
    std::string project_root;
    /// Whole-project function count used by the count-aware default path fallback.
    std::size_t function_layout_count{};
    /// Callback that parses a client address spelling into the core address type.
    std::function<core::Address(std::string_view)> parse_address;
    /// Callback that formats a core address for RPC output.
    std::function<std::string(const core::Address&)> address_string;
    /// Callback that retrieves generated source and mappings for a function.
    std::function<GeneratedArtifactHandle(const core::FunctionSnapshot&)> generated_function_artifact;
    /// Callback that returns source mappings for a generated function.
    std::function<JsonValue(const JsonValue&, std::optional<std::pair<std::uint32_t, std::uint32_t>>)> source_map;
    /// Callback that maps a data-type category to its wire spelling.
    std::function<std::string(core::DataTypeKind)> type_wire_kind;
};

/// Resolves source cursors and instruction addresses using canonical snapshots and generated-source maps.
class SourceResolutionService final {
public:
    /// Creates a resolver whose borrowed state is protected by the caller's request/state read lock.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    explicit SourceResolutionService(SourceResolutionContext context) : context_(std::move(context)) {}

    /// Resolves one static instruction address through semantic mappings, then debugger-only coverage as a fallback.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return Generated document and source range, or JSON null when no exact mapping exists.
    /// @throws RpcError when no project is open or a generated artifact cannot be loaded.
    [[nodiscard]] JsonValue source_resolve_address(const JsonValue& params) const {
        if (!context_.query)
            throw RpcError{-32001, "Open the matching ReCode project before resolving an instruction to source"};
        const auto address = context_.parse_address(required_string(params, "address"));
        const auto serialized_address = context_.address_string(address);
        const auto resolve_function = [&](const core::FunctionSnapshot& function) -> std::optional<JsonValue> {
            const auto artifact = context_.generated_function_artifact(function);
            if (!artifact)
                throw RpcError{-32001, "Generated function artifact could not be pinned for address resolution"};

            // Source-map rendering applies the owning file's namespace and member-order line transform. Resolve the
            // current assignment first so navigation continues to follow custom function files after a move.
            const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::function,
                                                         function.key.entity.value(),
                                                         core::GeneratedSourceEntityRole::definition};
            if (!context_.generated_source_file_for_member)
                throw RpcError{-32001, "Generated source ownership provider is unavailable"};
            const auto owner = context_.generated_source_file_for_member(
                member.entity_kind, member.entity_id, member.role);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve the function's generated source file: " +
                                           owner.error().message};
            const auto relative_path = owner->has_value()
                                           ? std::filesystem::path{owner->value().relative_path}
                                           : GeneratedSourceRepository::function_source_relative_path(
                                                 function, ".cpp", context_.function_layout_count);
            const auto path = (std::filesystem::path(context_.project_root) / "recode" / relative_path)
                                  .lexically_normal()
                                  .generic_string();
            const auto source_map = context_.source_map(
                object({{"documentPath", path}, {"functionId", function.key.entity.value()}}), std::nullopt);
            const JsonValue* best_range = nullptr;
            std::int64_t best_line_span = std::numeric_limits<std::int64_t>::max();
            for (const auto& mapping : source_map.at("instructionMappings").array()) {
                const auto& addresses = mapping.at("addresses").array();
                if (!std::ranges::any_of(addresses, [&](const auto& candidate) {
                        return candidate.is_string() && candidate.string() == serialized_address;
                    }))
                    continue;
                const auto& range = mapping.at("range");
                const auto line_span = range.at("endLine").integer() - range.at("startLine").integer();
                if (best_range == nullptr || line_span < best_line_span) {
                    best_range = &range;
                    best_line_span = line_span;
                }
            }
            if (best_range == nullptr) {
                for (const auto& mapping : source_map.at("instructionCoverageMappings").array()) {
                    if (mapping.at("address").string() == serialized_address) {
                        best_range = &mapping.at("range");
                        break;
                    }
                }
            }
            if (best_range == nullptr)
                return std::nullopt;
            const auto& range = *best_range;
            return object({{"documentPath", path},
                           {"functionId", function.key.entity.value()},
                           {"address", serialized_address},
                           {"range", range},
                           {"line", range.at("startLine")}});
        };

        const auto candidates = context_.function_candidates_containing
                                    ? context_.function_candidates_containing(address)
                                    : core::Result<std::vector<core::FunctionSnapshot>>{std::unexpected(
                                          core::Error::make(core::DiagnosticCode::unsupported,
                                                            "Indexed function containment provider is unavailable"))};
        if (candidates) {
            // Overlapping recovered body ranges can contain bytes owned by a different function. The exact
            // instruction-start index is stronger ownership evidence than range containment, so prefer those
            // candidates before generating artifacts or source maps for broader overlapping ranges.
            for (const bool prefer_exact_instruction_start : {true, false}) {
                for (const auto& function : *candidates) {
                    const bool owns_instruction =
                        std::ranges::find(function.instruction_starts, address.offset) !=
                        function.instruction_starts.end();
                    if (owns_instruction != prefer_exact_instruction_start)
                        continue;
                    if (auto resolved = resolve_function(function))
                        return std::move(*resolved);
                }
            }
        } else if (candidates.error().code == core::DiagnosticCode::unsupported) {
            // Non-SQLite providers retain the compatibility scan until they provide indexed containment lookup.
            for (const auto& function : context_.functions) {
                if (!function.body.contains(address))
                    continue;
                if (auto resolved = resolve_function(function))
                    return std::move(*resolved);
            }
        } else {
            throw RpcError{-32001, "Could not identify functions for address resolution: " + candidates.error().message};
        }
        return JsonValue{};
    }

    /// Resolves a cursor to a generated function symbol when possible.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue source_resolve_symbol(const JsonValue& params) const {
        if (!params.find("documentPath") || !params.find("line") || !params.find("character"))
            throw RpcError{-32602, "Source symbol resolution requires documentPath, line, and character"};
        const auto path = required_string(params, "documentPath");
        if (!params.at("line").is_number() || !params.at("character").is_number())
            throw RpcError{-32602, "Source line and character must be numbers"};
        const auto line = params.at("line").integer();
        const auto character = params.at("character").integer();
        if (line < 0 || character < 0)
            throw RpcError{-32602, "Source line and character must be non-negative"};
        std::string normalized_path = path;
        std::ranges::replace(normalized_path, '\\', '/');
        std::string selected_function_id;
        if (const auto* selected_function = params.find("functionId"); selected_function != nullptr) {
            if (!selected_function->is_string() || selected_function->string().empty() ||
                selected_function->string().size() > 512U)
                throw RpcError{-32602, "functionId must be a nonempty stable function identity"};
            selected_function_id = selected_function->string();
        }
        std::string selected_global_id;
        const auto* selected_global = params.find("globalId");
        if (selected_global != nullptr) {
            if (!selected_global->is_string() || selected_global->string().empty() ||
                selected_global->string().size() > 512U)
                throw RpcError{-32602, "globalId must be a nonempty stable global identity"};
            selected_global_id = selected_global->string();
        }
        bool known_document = false;
        if (!selected_global_id.empty() && std::filesystem::path{normalized_path}.extension() == ".h") {
            known_document = true;
            // A nearby generated marker limits the map to one declaration instead of rebuilding every global range.
            // The selected-identity path also supports shared generated headers; source/map validates that the global's
            // indexed file owner matches this exact .h path before returning a declaration range.
            JsonValue::Object source_map_params{{"documentPath", path}};
            if (!selected_global_id.empty()) {
                source_map_params.emplace("globalId", selected_global_id);
                source_map_params.emplace("globalLine", line);
                if (const auto* declaration = params.find("globalDeclarationText"); declaration != nullptr) {
                    if (!declaration->is_string() || declaration->string().size() > 16384U ||
                        declaration->string().find_first_of("\r\n") != std::string::npos)
                        throw RpcError{-32602, "globalDeclarationText must be one bounded source line"};
                    source_map_params.emplace("globalDeclarationText", declaration->string());
                }
            }
            const auto mappings = context_.source_map(JsonValue{std::move(source_map_params)}, std::nullopt);
            for (const auto& entry : mappings.at("entries").array()) {
                const auto& range = entry.at("range");
                const auto start_line = range.at("startLine").integer();
                const auto start_character = range.at("startCharacter").integer();
                const auto end_line = range.at("endLine").integer();
                const auto end_character = range.at("endCharacter").integer();
                if (line < start_line || line > end_line || (line == start_line && character < start_character) ||
                    (line == end_line && character >= end_character))
                    continue;
                auto result = entry.object();
                result.emplace("documentPath", path);
                return JsonValue{std::move(result)};
            }
        }
        const auto extension = std::filesystem::path{normalized_path}.extension();
        const auto relative_path = GeneratedSourceRepository::generated_source_relative_path(
            normalized_path, context_.project_root);
        std::optional<JsonValue> selected_function_cursor_map;
        if (context_.query && relative_path && (extension == ".h" || extension == ".cpp")) {
            // Resolve every materialized C++ path through the same indexed physical-file record, independent of
            // whether it contains types, functions, globals, or a mixture.
            if (static_cast<std::uint64_t>(line) > std::numeric_limits<std::uint32_t>::max() ||
                static_cast<std::uint64_t>(character) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "Source cursor exceeds the supported 32-bit coordinate range"};
            JsonValue::Object source_map_params{{"documentPath", path},
                                                {"generatedFileRelativePath", *relative_path}};
            if (!selected_function_id.empty())
                source_map_params.emplace("functionId", selected_function_id);
            auto source_map = context_.source_map(
                JsonValue{std::move(source_map_params)},
                std::pair{static_cast<std::uint32_t>(line), static_cast<std::uint32_t>(character)});
            // The later selected-function fallback targets this same indexed document and function. Keep its map
            // instead of rebuilding the complete function map when the cursor does not land on a mapped entry.
            if (!selected_function_id.empty())
                selected_function_cursor_map = std::move(source_map);
            const auto& cursor_source_map = selected_function_cursor_map ? *selected_function_cursor_map : source_map;
            const auto& entries = cursor_source_map.at("entries").array();
            if (!entries.empty()) {
                known_document = true;
                // Resolve against the same source-map ranges used by editor navigation and generated-file mapping.
                // Re-rendering a header here can drift from bytes already materialized on disk after an incremental
                // update, which previously made a cursor on one field resolve to a neighboring field.
                const JsonValue* best_entry = nullptr;
                std::int64_t best_line_span = std::numeric_limits<std::int64_t>::max();
                std::int64_t best_character_span = std::numeric_limits<std::int64_t>::max();
                bool best_has_edit_target = false;
                for (const auto& entry : entries) {
                    const auto* range = entry.find("range");
                    if (range == nullptr)
                        continue;
                    const auto start_line = range->at("startLine").integer();
                    const auto end_line = range->at("endLine").integer();
                    const auto start_character = range->at("startCharacter").integer();
                    const auto end_character = range->at("endCharacter").integer();
                    const bool after_start = line > start_line ||
                                             (line == start_line && character >= start_character);
                    const bool before_end = line < end_line || (line == end_line && character < end_character);
                    if (!after_start || !before_end)
                        continue;

                    const auto line_span = end_line - start_line;
                    const auto character_span = line_span == 0
                                                    ? end_character - start_character
                                                    : std::numeric_limits<std::int64_t>::max();
                    const bool has_edit_target = entry.find("editTarget") != nullptr;
                    if (best_entry == nullptr || line_span < best_line_span ||
                        (line_span == best_line_span && character_span < best_character_span) ||
                        (line_span == best_line_span && character_span == best_character_span &&
                         has_edit_target && !best_has_edit_target)) {
                        best_entry = std::addressof(entry);
                        best_line_span = line_span;
                        best_character_span = character_span;
                        best_has_edit_target = has_edit_target;
                    }
                }
                if (best_entry != nullptr) {
                    auto result = best_entry->object();
                    result.emplace("documentPath", path);
                    const auto edit_target = best_entry->find("editTarget");
                    const auto owner_id = best_entry->find("ownerTypeId");
                    if (edit_target != nullptr && edit_target->is_string() &&
                        edit_target->string() == "type" && owner_id != nullptr && owner_id->is_string()) {
                        std::optional<core::DataTypeDescriptor> owner_fallback;
                        const auto* owner = context_.find_type(owner_id->string());
                        if (owner == nullptr) {
                            const auto lookup = context_.data_type_by_identity
                                                    ? context_.data_type_by_identity(owner_id->string())
                                                    : std::optional<core::DataTypeDescriptor>{};
                            if (lookup) {
                                owner_fallback = *lookup;
                                owner = std::addressof(*owner_fallback);
                            }
                        }

                        const auto* related = best_entry->find("fieldId");
                        if (owner != nullptr && related != nullptr && related->is_string()) {
                            const auto field = std::ranges::find(owner->fields, related->string(),
                                                                 &core::DataTypeField::id);
                            if (field != owner->fields.end()) {
                                result["entityType"] = "field";
                                result["entityId"] = field->id;
                                result["name"] = field->name;
                            } else if (owner->function_signature) {
                                const auto parameter = std::ranges::find(
                                    owner->function_signature->parameters, related->string(),
                                    &core::DataTypeParameter::id);
                                if (parameter != owner->function_signature->parameters.end()) {
                                    result["entityType"] = "type-parameter";
                                    result["entityId"] = parameter->id;
                                    result["name"] = parameter->name;
                                }
                            }
                        } else if (owner != nullptr) {
                            // A typedef's mapped target token edits the alias relationship, so the owning typedef is
                            // the resolved entity while typeId continues to identify the referenced target.
                            result["entityType"] = "type";
                            result["entityId"] = owner->id;
                            result["name"] = owner->name;
                            result["typeKind"] = context_.type_wire_kind(owner->kind);
                        }
                    }
                    return JsonValue{std::move(result)};
                }

                // A mixed file may contain a function alongside other mapped entities; continue to the explicitly
                // selected member when its own source range did not match this cursor.
                if (selected_function_id.empty())
                    return JsonValue{};
            }

            known_document = true;
            if (selected_function_id.empty())
                return JsonValue{};
        }
        std::optional<core::FunctionSnapshot> selected_function;
        if (!selected_function_id.empty()) {
            if (!context_.query)
                throw RpcError{-32001, "Open the matching ReCode project before resolving a function source symbol"};
            if (!context_.function_by_identity)
                throw RpcError{-32001, "Selected function provider is unavailable"};
            const auto function_result = context_.function_by_identity(selected_function_id);
            if (!function_result)
                throw RpcError{-32001, "Unable to resolve the selected function identity: " +
                                           function_result.error().message};
            if (!function_result->has_value())
                throw RpcError{-32602, "Unknown generated function identity: " + selected_function_id};
            selected_function = std::move(**function_result);
            const auto extension = std::filesystem::path{normalized_path}.extension().string();
            if (extension != ".cpp" && extension != ".h")
                throw RpcError{-32602, "functionId is only valid for generated C++ source documents"};
            const auto role = extension == ".h" ? core::GeneratedSourceEntityRole::declaration
                                                  : core::GeneratedSourceEntityRole::definition;
            const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::function,
                                                         selected_function_id, role};
            if (!context_.generated_source_file_for_member)
                throw RpcError{-32001, "Generated source ownership provider is unavailable"};
            const auto owner = context_.generated_source_file_for_member(
                member.entity_kind, member.entity_id, member.role);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve the selected function's generated-file owner: " +
                                           owner.error().message};
            std::string requested_relative_path = normalized_path;
            if (std::filesystem::path{normalized_path}.is_absolute()) {
                const auto generated_root = (std::filesystem::path{context_.project_root} / "recode").lexically_normal();
                const auto relative = std::filesystem::path{normalized_path}.lexically_normal().lexically_relative(
                    generated_root);
                if (relative.empty() || relative.is_absolute() ||
                    (relative.begin() != relative.end() && *relative.begin() == ".."))
                    throw RpcError{-32602, "documentPath is outside the selected project's generated-source root"};
                requested_relative_path = relative.generic_string();
            } else if (requested_relative_path.starts_with("recode/")) {
                requested_relative_path.erase(0U, std::string_view{"recode/"}.size());
            }
            const auto expected_relative_path = owner->has_value()
                                                    ? owner->value().relative_path
                                                    : GeneratedSourceRepository::function_source_relative_path(
                                                          *selected_function, extension,
                                                          context_.function_layout_count).generic_string();
            if (requested_relative_path != expected_relative_path)
                throw RpcError{-32602, "The selected function does not belong to the requested generated source file"};
        }

        // Type and global headers never need the project function inventory scanned for a path match. An explicit
        // functionId uses one indexed identity lookup and one reverse-owner lookup, which also supports shared files.
        const auto functions_to_match = selected_function
                                            ? std::span<const core::FunctionSnapshot>{std::addressof(*selected_function), 1U}
                                            : GeneratedSourceRepository::is_function_document_path_shape(
                                                  normalized_path, context_.project_root)
                                                  ? std::span<const core::FunctionSnapshot>{context_.functions}
                                                  : std::span<const core::FunctionSnapshot>{};
        for (const auto& function : functions_to_match) {
            if (!selected_function &&
                !GeneratedSourceRepository::is_function_document_path(
                    path, function, ".cpp", context_.function_layout_count) &&
                !GeneratedSourceRepository::is_function_document_path(
                    path, function, ".h", context_.function_layout_count))
                continue;
            known_document = true;
            JsonValue::Object map_request{{"documentPath", path}};
            if (selected_function)
                map_request.emplace("functionId", selected_function_id);
            auto mapped = selected_function_cursor_map
                              ? std::move(*selected_function_cursor_map)
                              : context_.source_map(JsonValue{std::move(map_request)}, std::nullopt);
            const JsonValue* best_entry = nullptr;
            std::int64_t best_line_span = std::numeric_limits<std::int64_t>::max();
            std::int64_t best_character_span = std::numeric_limits<std::int64_t>::max();
            bool best_is_fallback = true;
            for (const auto& entry : mapped.at("entries").array()) {
                const auto& range = entry.at("range");
                const auto start_line = range.at("startLine").integer();
                const auto end_line = range.at("endLine").integer();
                const auto start_character = range.at("startCharacter").integer();
                const auto end_character = range.at("endCharacter").integer();
                const bool after_start = line > start_line || (line == start_line && character >= start_character);
                const bool before_end = line < end_line || (line == end_line && character < end_character);
                if (!after_start || !before_end)
                    continue;

                // Broad prototype ranges overlap parameter names and must not hide their precise identities.
                const auto line_span = end_line - start_line;
                const auto character_span =
                    line_span == 0 ? end_character - start_character : std::numeric_limits<std::int64_t>::max();
                const bool is_fallback =
                    entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "prototype";
                if (best_entry == nullptr || line_span < best_line_span ||
                    (line_span == best_line_span && character_span < best_character_span) ||
                    (line_span == best_line_span && character_span == best_character_span && best_is_fallback &&
                     !is_fallback)) {
                    best_entry = &entry;
                    best_line_span = line_span;
                    best_character_span = character_span;
                    best_is_fallback = is_fallback;
                }
            }
            if (best_entry != nullptr) {
                auto result = best_entry->object();
                result.emplace("documentPath", path);
                return JsonValue(std::move(result));
            }
        }
        if (!known_document)
            throw RpcError{-32602, "Unknown source document: " + path};
        return JsonValue{};
    }

private:
    /// Address, type, and source-map callbacks used to resolve generated source.
    SourceResolutionContext context_;

    /// Reads a required non-empty string member and preserves invalid-parameter diagnostics.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string required_string(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_string() || member->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return member->string();
    }
};

} // namespace recode::runtime::rpc::service::source
