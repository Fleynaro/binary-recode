// Module purpose: This module validates generated-source edits and commits accepted semantic changes through the
// project facade, preventing the generated view from becoming a second source of truth.
export module recode.runtime.rpc.service.source.mutations;

import recode.core;
import recode.runtime.api.project;
import recode.observability.telemetry;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.protocol.parameters;
import recode.runtime.rpc.service.source.artifact_change_set;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_source_repository;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;
namespace api = recode::runtime::api;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::protocol::required_string;

/// Supplies the project, overlay state, and lock-scoped callbacks needed to apply one source edit.
/// References and callbacks remain valid only for the synchronous, serialized mutation call.
struct SourceMutationContext final {
    /// Public API facade through which project operations are invoked.
    std::shared_ptr<api::ProjectFacade> facade;
    /// Root of the generated project workspace used to find already-published function source during rename.
    std::filesystem::path project_root;
    /// Text representing the project ID in this source mutation context.
    std::string project_id;
    /// Projected function records owned or indexed by this value.
    std::vector<core::FunctionSnapshot>& functions;
    /// Name overrides applied to variables in generated function sources.
    std::map<std::string, std::pair<std::string, std::string>>& variable_renames;
    /// User-selected global names indexed by stable symbol identity.
    std::map<std::string, std::pair<std::string, std::string>>& global_renames;
    /// User-selected function names indexed by stable function identity.
    std::map<std::string, std::pair<std::string, std::string>>& function_renames;
    /// Resolved global symbol names indexed by stable symbol identity.
    std::map<std::string, std::string>& global_symbol_names;
    /// Stable symbol names assigned to function parameters.
    std::map<std::string, std::string>& parameter_symbol_names;
    /// Stable symbol names assigned to function locals.
    std::map<std::string, std::string>& local_symbol_names;
    /// User-selected source types indexed by stable symbol identity.
    std::map<std::string, std::string>& global_type_overrides;
    /// User-selected source types indexed by stable function-scoped local identity.
    std::map<std::string, std::string>& local_type_overrides;
    /// Local type overrides paired with the mapped storage required by native type-lock analysis.
    std::map<std::string, core::VariableDescription>& local_variable_type_bindings;
    /// Inferred function prototypes captured before local type locks can affect native return recovery.
    std::map<std::string, core::FunctionSignature>& local_type_signature_overrides;
    /// Revision from which the generated source was produced.
    std::uint64_t& source_revision;
    /// Generated-source repository that owns artifact caching and lookup.
    GeneratedSourceRepository& repository;
    /// Stable identities whose generated function files were already published to the project tree.
    std::set<std::string>& materialized_function_ids;
    /// Callback that refreshes one canonical function snapshot after a scoped persisted source edit.
    std::function<void(std::string_view)> refresh_function_snapshot;
    /// Callback that publishes the current shared global header after one process-local global type overlay changes.
    std::function<JsonValue(std::string_view)> publish_global_header;
    /// Callback that invalidates cached generated artifacts for a function identity.
    std::function<void(std::string_view)> invalidate_function_source_artifacts;
    /// Callback that immediately decompiles and publishes one changed function's current source.
    std::function<JsonValue(std::string_view)> materialize_function_source;
    /// Callback that retrieves a pinned generated source and mapping handle for a function.
    std::function<GeneratedArtifactHandle(const core::FunctionSnapshot&)> generated_function_artifact;
    /// Callback that resolves the signature used to render a function declaration.
    std::function<std::optional<core::FunctionSignature>(const core::FunctionSnapshot&, std::string_view)>
        function_signature_for_source;
    /// Callback that builds the RPC result for a data-type mutation.
    std::function<JsonValue(std::string, std::uint64_t, std::string)> build_type_mutation_result;
    /// Callback that returns the supported width of an integer bit-field type.
    std::function<std::optional<std::uint64_t>(std::string_view, std::set<std::string>&)> integer_bitfield_type_width;
    /// Callback that returns the current generated-source version.
    std::function<std::uint64_t()> source_version;
    /// Callback that returns the current generated-source tree.
    std::function<JsonValue()> source_tree;
    /// Callback that builds a stable cache key for a function source artifact.
    std::function<std::string(const core::FunctionSnapshot&)> source_artifact_cache_key;
    /// Callback that finds an identifier within a bounded source range.
    std::function<std::optional<std::size_t>(std::string_view, std::string_view, std::size_t)> find_identifier;
};

/// Applies source-backed symbol edits while preserving canonical commit and overlay ordering.
/// The RPC service serializes calls and supplies state references plus lifecycle callbacks in `context`.
class SourceMutationCoordinator final {
public:
    /// Validates and applies one generated-source edit, then returns its change-set DTO.
    /// Canonical data edits commit through `ProjectFacade`; source-only renames update process-local overlays.
    /// @param params JSON object for the source mutation request.
    /// @param operation Mutation kind selected by the RPC endpoint.
    /// @param context Lock-scoped project and presentation state plus backend lifecycle callbacks.
    [[nodiscard]] static JsonValue apply(const JsonValue& params, std::string_view operation,
                                         const SourceMutationContext& context) {

        const auto id =
            operation == "refresh" ? required_string(params, "entityId") : required_string(params, "symbolId");
        /// Commits a changed type together with the file binding that owns its canonical ID.
        const auto upsert_type_with_binding = [&](core::DataTypeDescriptor type) {
            std::optional<core::DataTypeFileBinding> binding;
            for (const auto& candidate : context.facade->query()->data_type_files()) {
                if (std::ranges::find(candidate.type_ids, type.id) != candidate.type_ids.end()) {
                    binding = candidate;
                    break;
                }
            }
            return context.facade->upsert_data_type_with_file(std::move(type), std::move(binding));
        };
        if (operation == "type") {
            const auto* requested_target = params.find("newTypeId");
            const auto target =
                requested_target == nullptr ? required_string(params, "typeId") : required_string(params, "newTypeId");
            const auto target_kind =
                params.find("targetKind") == nullptr ? std::string{} : params.at("targetKind").string();
            const auto owner_type_id =
                params.find("ownerTypeId") == nullptr ? std::string{} : params.at("ownerTypeId").string();
            if (!context.facade || !context.facade->query()->data_type(target))
                throw RpcError{-32602, "Unknown assigned data type: " + target};
            if (target_kind == "global") {
                if (!context.global_symbol_names.contains(id))
                    throw RpcError{-32602, "Unknown global variable: " + id};
                const auto type = context.facade->query()->data_type(target);
                if (!type || type->kind == core::DataTypeKind::void_type || type->kind == core::DataTypeKind::unknown ||
                    type->kind == core::DataTypeKind::function_definition)
                    throw RpcError{-32602, "A global variable requires a concrete object data type"};
                context.global_type_overrides[id] = target;
                ++context.source_revision;
                // A global type overlay changes one declaration and its source-map type, not every function that
                // happens to use the selected primitive. Publish only the shared header and avoid a project-wide tree.
                return context.publish_global_header(id);
            }
            if (target_kind == "return-type") {
                for (const auto& function : context.functions) {
                    if (function.key.entity.value() != owner_type_id)
                        continue;
                    const auto artifact = context.generated_function_artifact(function);
                    if (!artifact || !artifact->signature)
                        throw RpcError{-32602, "Function return type has no recoverable signature: " + owner_type_id};
                    auto signature = *artifact->signature;
                    signature.return_type = core::DataTypeId{target};
                    const core::contracts::CommandRequest request{
                        core::CommandId{"rpc-set-return-type-" + id + "-" + std::to_string(context.source_version())},
                        core::ProjectId{context.project_id},
                        core::CorrelationId{"rpc-set-return-type-correlation-" + id},
                        std::nullopt,
                        context.facade->query()->current_revision(),
                        core::contracts::AssignFunctionSignature{function.key, std::move(signature)}};
                    const auto committed = context.facade->execute(request);
                    if (!committed)
                        throw RpcError{-32602, committed.error().message};
                    if (committed->status != core::contracts::CommandStatus::completed)
                        throw RpcError{-32001, "Function return type assignment did not complete"};
                    // Return-type edits change one function's declaration, so update only its canonical snapshot.
                    context.refresh_function_snapshot(owner_type_id);
                    context.invalidate_function_source_artifacts(owner_type_id);
                    ++context.source_revision;
                    // Publish the new prototype immediately so an existing editor document cannot keep the old header.
                    static_cast<void>(context.materialize_function_source(owner_type_id));
                    const auto revision =
                        committed->committed_revision.value_or(core::Revision{context.source_version()});
                    return type_mutation_result(context, id, revision.value, owner_type_id);
                }
            }
            if (target_kind == "parameter") {
                const auto separator = id.find(".parameter.");
                if (separator == std::string::npos)
                    throw RpcError{-32602, "Parameter symbol ID is malformed: " + id};
                const auto function_id = id.substr(0, separator);
                const auto index_text = id.substr(separator + std::string_view{".parameter."}.size());
                std::size_t index{};
                try {
                    index = std::stoull(index_text);
                } catch (const std::exception&) {
                    throw RpcError{-32602, "Parameter symbol ID has an invalid ordinal: " + id};
                }
                for (const auto& function : context.functions) {
                    if (function.key.entity.value() != function_id)
                        continue;
                    std::optional<core::FunctionSignature> recovered_signature = function.signature;
                    if (!recovered_signature) {
                        const auto artifact = context.generated_function_artifact(function);
                        if (!artifact || artifact->source.empty())
                            throw RpcError{-32602, "Function parameter has no recoverable signature: " + id};
                        recovered_signature = context.function_signature_for_source(function, artifact->source);
                        if (!recovered_signature)
                            throw RpcError{-32602, "Function parameter signature could not be recovered: " + id};
                    }
                    if (index >= recovered_signature->parameters.size())
                        throw RpcError{-32602, "Function parameter ordinal is outside the recovered signature: " + id};
                    auto signature = *recovered_signature;
                    signature.parameters[index].type = core::DataTypeId{target};
                    const core::contracts::CommandRequest request{
                        core::CommandId{"rpc-set-parameter-type-" + id + "-" +
                                        std::to_string(context.source_version())},
                        core::ProjectId{context.project_id},
                        core::CorrelationId{"rpc-set-parameter-type-correlation-" + id},
                        std::nullopt,
                        context.facade->query()->current_revision(),
                        core::contracts::AssignFunctionSignature{function.key, std::move(signature)}};
                    const auto committed = context.facade->execute(request);
                    if (!committed)
                        throw RpcError{-32602, committed.error().message};
                    if (committed->status != core::contracts::CommandStatus::completed)
                        throw RpcError{-32001, "Function parameter type assignment did not complete"};
                    // The committed signature belongs to this function alone; refresh only its projected snapshot.
                    context.refresh_function_snapshot(function_id);
                    context.invalidate_function_source_artifacts(function_id);
                    ++context.source_revision;
                    // A persisted parameter type must reach existing generated files when whole-project generation is
                    // disabled by the runtime's automatic-generation limit.
                    static_cast<void>(context.materialize_function_source(function_id));
                    const auto revision =
                        committed->committed_revision.value_or(core::Revision{context.source_version()});
                    return type_mutation_result(context, id, revision.value, function_id);
                }
                throw RpcError{-32602, "Unknown function parameter: " + id};
            }
            if (target_kind == "local") {
                // Local edits remain session-scoped; type bindings also carry mapped storage and first-use scope into
                // native analysis so the selected type affects expression recovery, not just the declaration text.
                telemetry::Span span{"source.local_symbol.type", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
                span.attribute("recode.symbol.kind", std::string{"local"});
                const auto separator = id.find(".local.");
                if (separator == std::string::npos || !context.local_symbol_names.contains(id))
                    throw RpcError{-32602, "Unknown generated local variable: " + id};
                if (!owner_type_id.empty() && owner_type_id != id.substr(0, separator))
                    throw RpcError{-32602, "Local variable owner does not match its function scope: " + id};
                const auto type = context.facade->query()->data_type(target);
                if (!type || type->kind == core::DataTypeKind::void_type ||
                    type->kind == core::DataTypeKind::unknown || type->kind == core::DataTypeKind::function_definition)
                    throw RpcError{-32602, "A local variable requires a concrete object data type"};
                const auto function_id = id.substr(0, separator);
                const auto function = std::ranges::find_if(context.functions, [&](const auto& candidate) {
                    return candidate.key.entity.value() == function_id;
                });
                if (function == context.functions.end())
                    throw RpcError{-32602, "Local variable owner function is unavailable: " + function_id};
                if (!function->signature && !context.local_type_signature_overrides.contains(function_id)) {
                    // Preserve the currently displayed ABI before a local storage type can widen native return
                    // inference; the same prototype then drives casts and remains stable through source rebuilds.
                    const auto baseline = context.generated_function_artifact(*function);
                    if (baseline && baseline->signature)
                        context.local_type_signature_overrides.emplace(function_id, *baseline->signature);
                }
                const auto existing_binding = context.local_variable_type_bindings.find(id);
                std::optional<core::VariableDescription> native_binding;
                if (existing_binding != context.local_variable_type_bindings.end())
                    native_binding = existing_binding->second;
                if (!native_binding) {
                    const auto artifact = context.generated_function_artifact(*function);
                    if (!artifact)
                        throw RpcError{-32001, "Generated function artifact was evicted before the local edit could pin it"};
                    if (const auto recovered = artifact->local_symbol_bindings.find(id);
                        recovered != artifact->local_symbol_bindings.end())
                        native_binding = recovered->second;
                    const JsonValue* storage_value = nullptr;
                    if (!native_binding) {
                        // Most locals have a selectable High-Pcode value; declaration-only arrays use captured scope storage.
                        for (const auto& value : artifact->high_pcode_values) {
                            if (value.find("symbolId") == nullptr || value.at("symbolId").string() != id)
                                continue;
                            const auto& space = value.at("space").string();
                            const JsonValue* first_use_value = value.find("firstUseAddress");
                            const bool mapped_unique_with_scope =
                                space == "unique" && id.find(".mapped.") != std::string::npos &&
                                first_use_value != nullptr && first_use_value->is_string() &&
                                !first_use_value->string().empty();
                            // A mapped unique-space HighSymbol is recoverable only with its mapped ID and first-use scope;
                            // dynamic-only temporaries have neither native storage identity nor this stable mapping.
                            if (space == "stack") {
                                storage_value = &value;
                                break;
                            }
                            if (space == "unique" && !mapped_unique_with_scope)
                                continue;
                            if (space != "const" && space != "ram" && storage_value == nullptr)
                                storage_value = &value;
                        }
                    }
                    if (!native_binding && storage_value != nullptr) {
                        try {
                            const std::string& offset_text = storage_value->at("offset").string();
                            std::size_t parsed_characters{};
                            const auto offset = std::stoull(offset_text, &parsed_characters, 0);
                            const auto source_size = storage_value->at("size").integer();
                            if (parsed_characters != offset_text.size() || source_size <= 0 ||
                                type->size > std::numeric_limits<std::uint32_t>::max())
                                throw std::invalid_argument("mapped local storage metadata is not representable");
                            core::VariableDescription binding;
                            binding.id = core::EntityId{id};
                            binding.name = context.local_symbol_names.at(id);
                            binding.type = core::DataTypeId{target};
                            binding.storage.pieces.emplace_back(
                                storage_value->at("space").string(), offset,
                                static_cast<std::uint32_t>(std::max<std::uint64_t>(
                                    static_cast<std::uint64_t>(source_size), type->size)));
                            if (const JsonValue* first_use_value = storage_value->find("firstUseAddress");
                                first_use_value != nullptr && first_use_value->is_string()) {
                                const std::string& first_use_text = first_use_value->string();
                                std::size_t first_use_characters{};
                                const auto first_use = std::stoull(first_use_text, &first_use_characters, 0);
                                if (first_use_characters != first_use_text.size())
                                    throw std::invalid_argument("mapped local first-use address is malformed");
                                binding.first_use_address = first_use;
                            }
                            binding.source = "generated-source-local-type";
                            binding.isolated = true;
                            native_binding = std::move(binding);
                        } catch (const std::exception&) {
                            throw RpcError{-32602, "The selected local variable storage could not be mapped for " + id};
                        }
                    }
                }
                if (!native_binding || native_binding->storage.pieces.size() != 1U)
                    throw RpcError{-32602,
                                   "The selected local variable has no mapped storage for native type recovery: " + id};
                native_binding->id = core::EntityId{id};
                native_binding->name = context.local_symbol_names.at(id);
                native_binding->type = core::DataTypeId{target};
                // Mark recovered bindings as user overlays too, so the runtime provider does not mistake them for
                // native facts and omit the selected type during the next decompilation pass.
                native_binding->source = "generated-source-local-type";
                // The selected source type is a user constraint, so native recovery must lock this HighSymbol instead
                // of treating its type as a replaceable recommendation inferred from the original pointer use.
                native_binding->isolated = true;
                if (type->size > std::numeric_limits<std::uint32_t>::max())
                    throw RpcError{-32602, "The selected local type is too large for native storage mapping: " + target};
                native_binding->storage.pieces.front().size =
                    static_cast<std::uint32_t>(std::max<std::uint64_t>(
                        native_binding->storage.pieces.front().size, type->size));
                native_binding->name_state = core::FactState::present;
                native_binding->type_state = core::FactState::present;
                native_binding->storage_state = core::FactState::present;
                native_binding->committed = true;
                // The event snapshot is authoritative across project restarts; the runtime maps only accelerate the
                // immediate source refresh and keep native storage scope available to this decompilation session.
                persist_function_variable(context, *function, *native_binding, "type");
                context.local_type_overrides[id] = target;
                context.local_variable_type_bindings[id] = std::move(*native_binding);
                span.attribute("recode.local_type.signature_preserved",
                               context.local_type_signature_overrides.contains(function_id));
                ++context.source_revision;
                context.refresh_function_snapshot(function_id);
                context.invalidate_function_source_artifacts(function_id);
                auto result = type_mutation_result(context, id, context.source_version(), target);
                // A background source pass can leave the open function marked unmaterialized; publish this one
                // interactive edit before acknowledging it so the editor never keeps showing the pre-edit C text.
                const auto materialized = context.materialize_function_source(function_id);
                const auto& materialized_paths = materialized.at("changedFiles").array();
                auto& changed_paths = result.object().at("changedFiles").array();
                for (const auto& path : materialized_paths)
                    if (std::ranges::none_of(changed_paths, [&](const auto& existing) {
                            return existing.string() == path.string();
                        }))
                        changed_paths.emplace_back(path);
                auto& invalidated_paths = result.object().at("invalidatedFiles").array();
                std::erase_if(invalidated_paths, [&](const auto& invalidated) {
                    return std::ranges::any_of(materialized_paths, [&](const auto& published) {
                        return invalidated.string() == published.string();
                    });
                });
                result.object().insert_or_assign("sourceVersion", materialized.at("sourceVersion"));
                span.attribute("recode.local_type.materialized_file_count",
                               static_cast<std::int64_t>(materialized_paths.size()));
                span.result("applied");
                telemetry::log(telemetry::Severity::info, "source", "Local variable type override applied",
                               std::array{telemetry::Field{"recode.symbol.kind", std::string{"local"}}});
                return result;
            }
            for (auto type : context.facade->query()->data_types()) {
                if (target_kind == "typedef" && type.id == (owner_type_id.empty() ? id : owner_type_id)) {
                    if (type.kind != core::DataTypeKind::typedef_type)
                        throw RpcError{-32602, "Typedef target assignment requires a typedef owner: " + type.id};
                    type.element_type = target;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type_with_binding(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(context, id, revision->value, owner_id);
                }
                if (target_kind == "return-type" && type.id == owner_type_id && type.function_signature) {
                    type.function_signature->return_type = target;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type_with_binding(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(context, id, revision->value, owner_id);
                }
                if (target_kind == "return-type")
                    continue;
                const auto field =
                    std::ranges::find_if(type.fields, [&](const auto& candidate) { return candidate.id == id; });
                if (field != type.fields.end()) {
                    field->type_id = target;
                    const auto owner_type_id = type.id;
                    const auto revision = upsert_type_with_binding(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(context, id, revision->value, owner_type_id);
                }
                if (type.function_signature) {
                    const auto parameter = std::ranges::find_if(
                        type.function_signature->parameters, [&](const auto& candidate) { return candidate.id == id; });
                    if (parameter != type.function_signature->parameters.end()) {
                        parameter->type_id = target;
                        const auto owner_type_id = type.id;
                        const auto revision = upsert_type_with_binding(std::move(type));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        return type_mutation_result(context, id, revision->value, owner_type_id);
                    }
                }
            }
            throw RpcError{-32602, "Unknown type field: " + id};
        }
        if (operation == "bit-size") {
            const auto* requested_width = params.find("bitSize");
            if (requested_width == nullptr || !std::holds_alternative<std::int64_t>(requested_width->storage()))
                throw RpcError{-32602, "Bit-field size must be a positive integer"};
            const auto width = requested_width->integer();
            if (width <= 0 || width > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "Bit-field size must be a positive unsigned 32-bit integer"};
            if (!context.facade)
                throw RpcError{-32001, "No project is open"};
            for (auto type : context.facade->query()->data_types()) {
                const auto field =
                    std::ranges::find_if(type.fields, [&](const auto& candidate) { return candidate.id == id; });
                if (field == type.fields.end())
                    continue;
                if (field->bit_size == 0)
                    throw RpcError{-32602, "The selected field is not a bit-field: " + id};
                std::set<std::string> active_type_ids;
                const auto storage_width = context.integer_bitfield_type_width(field->type_id, active_type_ids);
                if (!storage_width)
                    throw RpcError{-32602,
                                   "Bit-field type must be an integer, boolean, enumeration, or integer typedef"};
                const auto storage_length_bits = static_cast<std::uint64_t>(field->length) * 8U;
                if (static_cast<std::uint64_t>(width) > *storage_width ||
                    static_cast<std::uint64_t>(field->bit_offset) + static_cast<std::uint64_t>(width) >
                        storage_length_bits)
                    throw RpcError{-32602, "Bit-field size exceeds its integer storage range"};
                field->bit_size = static_cast<std::uint32_t>(width);
                // Validate neighboring storage and bit ranges before committing the edited layout.
                if (const auto validation = core::validate_data_type_layout(type); validation)
                    throw RpcError{-32602, *validation};
                const auto owner_id = type.id;
                const auto revision = upsert_type_with_binding(std::move(type));
                if (!revision)
                    throw RpcError{-32602, revision.error().message};
                return type_mutation_result(context, id, revision->value, owner_id);
            }
            throw RpcError{-32602, "Unknown bit-field field: " + id};
        }
        if (operation == "value") {
            const auto text = required_string(params, "value");
            std::int64_t value{};
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (error != std::errc{} || end != text.data() + text.size())
                throw RpcError{-32602, "Enum value must be a signed 64-bit integer"};
            if (!context.facade)
                throw RpcError{-32001, "No project is open"};
            for (auto type : context.facade->query()->data_types()) {
                const auto enum_value =
                    std::ranges::find_if(type.enum_values, [&](const auto& candidate) { return candidate.id == id; });
                if (enum_value == type.enum_values.end())
                    continue;
                if (std::ranges::any_of(type.enum_values, [&](const auto& candidate) {
                        return candidate.id != id && candidate.value == value;
                    }))
                    throw RpcError{-32602, "An enum value with that number already exists"};
                enum_value->value = value;
                const auto owner_id = type.id;
                const auto revision = upsert_type_with_binding(std::move(type));
                if (!revision)
                    throw RpcError{-32001, revision.error().message};
                return type_mutation_result(context, id, revision->value, owner_id);
            }
            throw RpcError{-32602, "Unknown enum value: " + id};
        }
        if (operation == "comment") {
            const auto comment = required_string(params, "comment");
            if (!context.facade)
                throw RpcError{-32001, "No project is open"};
            const auto requested_owner =
                params.find("ownerTypeId") == nullptr ? std::string{} : params.at("ownerTypeId").string();
            for (auto type : context.facade->query()->data_types()) {
                if (type.id == id && (requested_owner.empty() || requested_owner == type.id)) {
                    type.comment = comment;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type_with_binding(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(context, id, revision->value, owner_id);
                }
                const auto field =
                    std::ranges::find_if(type.fields, [&](const auto& candidate) { return candidate.id == id; });
                if (field != type.fields.end()) {
                    field->comment = comment;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type_with_binding(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(context, id, revision->value, owner_id);
                }
                const auto enum_value =
                    std::ranges::find_if(type.enum_values, [&](const auto& candidate) { return candidate.id == id; });
                if (enum_value != type.enum_values.end()) {
                    enum_value->comment = comment;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type_with_binding(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(context, id, revision->value, owner_id);
                }
                if (type.function_signature) {
                    const auto parameter = std::ranges::find_if(
                        type.function_signature->parameters, [&](const auto& candidate) { return candidate.id == id; });
                    if (parameter != type.function_signature->parameters.end()) {
                        parameter->comment = comment;
                        const auto owner_id = type.id;
                        const auto revision = upsert_type_with_binding(std::move(type));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        return type_mutation_result(context, id, revision->value, owner_id);
                    }
                }
            }
            for (const auto& function : context.functions) {
                const auto function_id = function.key.entity.value();
                const auto parameter_prefix = function_id + ".parameter.";
                const bool is_function_comment = id == function_id;
                const bool is_parameter_comment = id.starts_with(parameter_prefix);
                if (!is_function_comment && !is_parameter_comment)
                    continue;
                auto signature = function.signature;
                if (!signature) {
                    const auto artifact = context.generated_function_artifact(function);
                    if (artifact && !artifact->source.empty())
                        signature = context.function_signature_for_source(function, artifact->source);
                }
                if (!signature)
                    throw RpcError{-32602, "Function comment target has no recoverable signature: " + id};
                if (is_function_comment) {
                    signature->comment = comment;
                } else {
                    const auto ordinal_text = std::string_view{id}.substr(parameter_prefix.size());
                    std::size_t ordinal{};
                    const auto [end, error] =
                        std::from_chars(ordinal_text.data(), ordinal_text.data() + ordinal_text.size(), ordinal);
                    if (error != std::errc{} || end != ordinal_text.data() + ordinal_text.size())
                        throw RpcError{-32602, "Function parameter symbol ID has an invalid ordinal: " + id};
                    if (ordinal >= signature->parameters.size())
                        throw RpcError{-32602, "Function parameter ordinal is outside the recovered signature: " + id};
                    signature->parameters[ordinal].comment = comment;
                }
                const core::contracts::CommandRequest request{
                    core::CommandId{"rpc-set-function-comment-" + id + "-" + std::to_string(context.source_version())},
                    core::ProjectId{context.project_id},
                    core::CorrelationId{"rpc-set-function-comment-correlation-" + id},
                    std::nullopt,
                    context.facade->query()->current_revision(),
                    core::contracts::AssignFunctionSignature{function.key, std::move(*signature)}};
                const auto committed = context.facade->execute(request);
                if (!committed)
                    throw RpcError{-32602, committed.error().message};
                if (committed->status != core::contracts::CommandStatus::completed)
                    throw RpcError{-32001, "Function comment assignment did not complete"};
                // Function and parameter comments change one prototype snapshot only.
                context.refresh_function_snapshot(function_id);
                context.invalidate_function_source_artifacts(function_id);
                ++context.source_revision;
                const auto revision = committed->committed_revision.value_or(core::Revision{context.source_version()});
                // Parameter comments alter the owner's generated declaration only, so publish that file pair directly.
                static_cast<void>(context.materialize_function_source(function_id));
                return type_mutation_result(context, id, revision.value, function_id);
            }
            throw RpcError{-32602, "Unknown comment target: " + id};
        }
        if (operation == "rename") {
            const auto name = required_string(params, "newName");
            if (!std::regex_match(name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
                throw RpcError{-32602, "newName must be a valid C++ identifier"};
            bool found_symbol = false;
            if (context.facade) {
                for (auto type : context.facade->query()->data_types()) {
                    if (type.id == id) {
                        if (std::ranges::any_of(context.facade->query()->data_types(), [&](const auto& candidate) {
                                return candidate.id != id && candidate.name == name;
                            }))
                            throw RpcError{-32602, "A data type with that name already exists"};
                        type.name = name;
                        const auto canonical_name = type.name;
                        std::optional<core::DataTypeFileBinding> binding;
                        for (const auto& candidate : context.facade->query()->data_type_files()) {
                            if (std::ranges::find(candidate.type_ids, type.id) != candidate.type_ids.end()) {
                                binding = candidate;
                                break;
                            }
                        }
                        const auto revision =
                            context.facade->upsert_data_type_with_file(std::move(type), std::move(binding));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        auto result = type_mutation_result(context, id, revision->value, id);
                        result.object().emplace("renamedTo", name);
                        result.object().emplace("canonicalNameBeforeCommit", canonical_name);
                        return result;
                    }
                    const auto field =
                        std::ranges::find_if(type.fields, [&](const auto& candidate) { return candidate.id == id; });
                    if (field != type.fields.end()) {
                        if (std::ranges::any_of(type.fields, [&](const auto& candidate) {
                                return candidate.id != id && candidate.name == name;
                            }))
                            throw RpcError{-32602, "A field with that name already exists in the type"};
                        const auto old_field_name = field->name;
                        // Existing generated files may outlive their cached artifacts, so use the published source to
                        // identify exactly which openable function outputs need to be rewritten after this field edit.
                        const auto materialized_users =
                            materialized_functions_referencing_identifier(context, old_field_name);
                        field->name = name;
                        const auto owner_type_id = type.id;
                        const auto revision = context.facade->upsert_data_type(std::move(type));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        auto result = type_mutation_result(context, id, revision->value, owner_type_id);
                        for (const auto& function_id : materialized_users)
                            merge_materialized_function_files(
                                result, context.materialize_function_source(function_id));
                        return result;
                    }
                    const auto enum_value = std::ranges::find_if(
                        type.enum_values, [&](const auto& candidate) { return candidate.id == id; });
                    if (enum_value != type.enum_values.end()) {
                        if (std::ranges::any_of(type.enum_values, [&](const auto& candidate) {
                                return candidate.id != id && candidate.name == name;
                            }))
                            throw RpcError{-32602, "An enum value with that name already exists in the type"};
                        enum_value->name = name;
                        const auto owner_type_id = type.id;
                        const auto revision = context.facade->upsert_data_type(std::move(type));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        return type_mutation_result(context, id, revision->value, owner_type_id);
                    }
                    if (type.function_signature) {
                        const auto parameter =
                            std::ranges::find_if(type.function_signature->parameters,
                                                 [&](const auto& candidate) { return candidate.id == id; });
                        if (parameter != type.function_signature->parameters.end()) {
                            if (std::ranges::any_of(type.function_signature->parameters, [&](const auto& candidate) {
                                    return candidate.id != id && candidate.name == name;
                                }))
                                throw RpcError{-32602, "A function-signature parameter with that name already exists"};
                            parameter->name = name;
                            const auto owner_type_id = type.id;
                            const auto revision = upsert_type_with_binding(std::move(type));
                            if (!revision)
                                throw RpcError{-32001, revision.error().message};
                            return type_mutation_result(context, id, revision->value, owner_type_id);
                        }
                    }
                }
            }
            if (const auto known = context.parameter_symbol_names.find(id);
                known != context.parameter_symbol_names.end()) {
                const auto separator = id.rfind(".parameter.");
                const auto scope = separator == std::string::npos ? id : id.substr(0, separator);
                const auto duplicate = std::ranges::any_of(context.parameter_symbol_names, [&](const auto& candidate) {
                    return candidate.first.starts_with(scope + ".parameter.") && candidate.first != id &&
                           candidate.second == name;
                });
                if (duplicate)
                    throw RpcError{-32602, "A parameter with that name already exists in the function"};
                const auto owner_function_id = persist_parameter_name(context, id, name);
                // The complete signature now carries the selected spelling, so a text-only rename overlay is stale.
                context.variable_renames.erase(id);
                context.parameter_symbol_names[id] = name;
                found_symbol = true;
                ++context.source_revision;
                context.refresh_function_snapshot(owner_function_id);
                context.invalidate_function_source_artifacts(owner_function_id);
                // Publish the edited function synchronously so a disabled whole-project generation pass cannot leave
                // the open generated-source document showing its previous parameter spelling.
                static_cast<void>(context.materialize_function_source(owner_function_id));
            }
            if (const auto known = context.local_symbol_names.find(id); known != context.local_symbol_names.end()) {
                telemetry::Span span{"source.local_symbol.rename", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
                span.attribute("recode.symbol.kind", std::string{"local"});
                const auto separator = id.find(".local.");
                if (separator == std::string::npos)
                    throw RpcError{-32602, "Local variable symbol ID is malformed: " + id};
                const auto function_id = id.substr(0, separator);
                // C++ locals and parameters share one function namespace, so reject collisions before replacing text.
                const auto duplicate = std::ranges::any_of(context.local_symbol_names, [&](const auto& candidate) {
                    return candidate.first.starts_with(function_id + ".local.") && candidate.first != id &&
                           candidate.second == name;
                });
                const auto duplicate_parameter = std::ranges::any_of(
                    context.parameter_symbol_names, [&](const auto& candidate) {
                        return candidate.first.starts_with(function_id + ".parameter.") && candidate.second == name;
                    });
                if (duplicate || duplicate_parameter)
                    throw RpcError{-32602, "A variable with that name already exists in the function"};
                const auto owner = std::ranges::find_if(context.functions, [&](const auto& function) {
                    return function.key.entity.value() == function_id;
                });
                if (owner == context.functions.end())
                    throw RpcError{-32602, "Local variable owner function is unavailable: " + function_id};
                core::VariableDescription committed_variable;
                committed_variable.id = core::EntityId{id};
                committed_variable.name = name;
                committed_variable.name_state = core::FactState::present;
                committed_variable.committed = true;
                committed_variable.source = "user";
                if (const auto existing = std::ranges::find_if(owner->variables, [&](const auto& variable) {
                        return variable.id.value() == id;
                    }); existing != owner->variables.end())
                    committed_variable = *existing;
                committed_variable.id = core::EntityId{id};
                committed_variable.name = name;
                committed_variable.name_state = core::FactState::present;
                committed_variable.committed = true;
                if (const auto binding = context.local_variable_type_bindings.find(id);
                    binding != context.local_variable_type_bindings.end()) {
                    if (committed_variable.type.value().empty()) {
                        committed_variable.type = binding->second.type;
                        committed_variable.type_state = binding->second.type_state;
                    }
                    if (committed_variable.storage.pieces.empty()) {
                        committed_variable.storage = binding->second.storage;
                        committed_variable.storage_state = binding->second.storage_state;
                    }
                    committed_variable.source = binding->second.source;
                    committed_variable.isolated = binding->second.isolated;
                    committed_variable.first_use_address = binding->second.first_use_address;
                }
                // The committed variable snapshot now carries this spelling and its stable identity.
                persist_function_variable(context, *owner, std::move(committed_variable), "rename");
                context.variable_renames.erase(id);
                context.local_symbol_names[id] = name;
                found_symbol = true;
                ++context.source_revision;
                context.refresh_function_snapshot(function_id);
                context.invalidate_function_source_artifacts(function_id);
                // A single interactive rename must refresh its function even when automatic project generation is
                // disabled; otherwise the tree may report a deferred artifact while the editor keeps stale text.
                static_cast<void>(context.materialize_function_source(function_id));
                span.result("applied");
                telemetry::log(telemetry::Severity::info, "source", "Local variable renamed",
                               std::array{telemetry::Field{"recode.symbol.kind", std::string{"local"}}});
            }
            if (const auto known = context.global_symbol_names.find(id); known != context.global_symbol_names.end()) {
                const auto duplicate = std::ranges::any_of(context.global_symbol_names, [&](const auto& candidate) {
                    const auto current = context.global_renames.find(candidate.first);
                    const auto& current_name =
                        current == context.global_renames.end() ? candidate.second : current->second.second;
                    return candidate.first != id && current_name == name;
                });
                if (duplicate)
                    throw RpcError{-32602, "A global variable with that name already exists"};
                const auto current = context.global_renames.find(id);
                const auto old_name = current == context.global_renames.end() ? known->second : current->second.second;
                std::vector<std::pair<std::string, bool>> affected_functions;
                for (const auto& function : context.functions) {
                    const auto function_id = function.key.entity.value();
                    // The in-memory materialized set can be cleared by a model refresh even though the generated
                    // editor file remains on disk, so rename propagation uses the physical output as its authority.
                    const auto source_path = context.project_root / "recode" /
                                             GeneratedSourceRepository::function_source_relative_path(function, ".cpp");
                    std::error_code source_error;
                    const bool was_materialized = std::filesystem::is_regular_file(source_path, source_error);
                    const auto artifact = context.repository.find_artifact(context.source_artifact_cache_key(function));
                    const bool artifact_references_global =
                        artifact && std::ranges::any_of(artifact->globals, [&](const auto& global) {
                            return global.id == id;
                        });
                    bool published_source_references_global = false;
                    if (was_materialized) {
                        const auto source_path = context.project_root / "recode" /
                                                 GeneratedSourceRepository::function_source_relative_path(function, ".cpp");
                        std::ifstream source_file(source_path, std::ios::binary);
                        if (source_file) {
                            const std::string source_text((std::istreambuf_iterator<char>(source_file)),
                                                          std::istreambuf_iterator<char>());
                            published_source_references_global =
                                context.find_identifier(source_text, old_name, 0U).has_value();
                        }
                    }
                    if (artifact_references_global || published_source_references_global)
                        affected_functions.emplace_back(function_id, was_materialized);
                }
                context.global_renames[id] = {
                    current == context.global_renames.end() ? known->second : current->second.first, name};
                found_symbol = true;
                ++context.source_revision;
                // A global rename is session-local and does not change canonical function or Listing snapshots.
                for (const auto& [function_id, was_materialized] : affected_functions) {
                    context.invalidate_function_source_artifacts(function_id);
                    if (was_materialized) {
                        static_cast<void>(context.materialize_function_source(function_id));
                    }
                }
            }
            if (!found_symbol) {
                for (const auto& function : context.functions) {
                    if (function.key.entity.value() == id) {
                        found_symbol = true;
                        if (!context.facade)
                            throw RpcError{-32001, "No project is open"};
                        const core::contracts::CommandRequest request{
                            core::CommandId{"rpc-rename-" + id + "-" + std::to_string(context.source_version())},
                            core::ProjectId{context.project_id},
                            core::CorrelationId{"rpc-rename-correlation-" + id},
                            std::nullopt,
                            context.facade->query()->current_revision(),
                            core::contracts::RenameFunction{function.key, name, "user"}};
                        const auto committed = context.facade->execute(request);
                        if (!committed)
                            throw RpcError{-32602, committed.error().message};
                        if (committed->status != core::contracts::CommandStatus::completed)
                            throw RpcError{-32001, "Function rename did not complete"};
                        context.function_renames.erase(id);
                        context.refresh_function_snapshot(id);
                        ++context.source_revision;
                        break;
                    }
                    for (const auto& variable : function.variables) {
                        if (variable.id.value() != id)
                            continue;
                        const auto duplicate = std::ranges::any_of(function.variables, [&](const auto& candidate) {
                            return candidate.id.value() != id && candidate.name == name;
                        });
                        if (duplicate)
                            throw RpcError{-32602, "A variable with that name already exists in the function"};
                        auto committed_variable = variable;
                        committed_variable.name = name;
                        committed_variable.name_state = core::FactState::present;
                        committed_variable.committed = true;
                        const auto owner_function_id = function.key.entity.value();
                        // Persist the explicit selection before clearing the process-local text overlay.
                        persist_function_variable(context, function, std::move(committed_variable), "rename");
                        context.variable_renames.erase(id);
                        found_symbol = true;
                        ++context.source_revision;
                        context.refresh_function_snapshot(owner_function_id);
                        context.invalidate_function_source_artifacts(owner_function_id);
                        // This fallback handles variables absent from the pre-indexed symbol map; keep its published
                        // source behavior identical to the normal stable-ID local rename path above.
                        static_cast<void>(context.materialize_function_source(owner_function_id));
                        break;
                    }
                    if (function.signature) {
                        for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
                            const auto parameter_id =
                                function.key.entity.value() + ".parameter." + std::to_string(index);
                            if (parameter_id != id)
                                continue;
                            const auto duplicate =
                                std::ranges::any_of(function.signature->parameters,
                                                    [&](const auto& candidate) { return candidate.name == name; });
                            if (duplicate)
                                throw RpcError{-32602, "A parameter with that name already exists in the function"};
                            const auto owner_function_id = persist_parameter_name(context, id, name);
                            // Parameter spelling now lives in the committed signature rather than an overlay.
                            context.variable_renames.erase(id);
                            context.parameter_symbol_names[id] = name;
                            found_symbol = true;
                            ++context.source_revision;
                            context.refresh_function_snapshot(owner_function_id);
                            context.invalidate_function_source_artifacts(owner_function_id);
                            // The canonical signature has changed, so publish its one function immediately instead
                            // of depending on whole-project background generation to rewrite the open source file.
                            static_cast<void>(context.materialize_function_source(owner_function_id));
                            break;
                        }
                    }
                }
            }
            if (!found_symbol)
                throw RpcError{-32602, "Unknown generated symbol: " + id};
        }
        std::vector<std::string> changed;
        const auto parameter_separator = id.find(".parameter.");
        const auto local_separator = id.find(".local.");
        const auto owner_separator = parameter_separator != std::string::npos ? parameter_separator : local_separator;
        const auto owner_id = owner_separator == std::string::npos ? std::string{} : id.substr(0, owner_separator);
        const bool scoped_variable_rename = operation == "rename" && owner_separator != std::string::npos;

        if (scoped_variable_rename && telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
            const auto owner = std::ranges::find(context.functions, owner_id,
                                                 [](const auto& function) { return function.key.entity.value(); });
            if (owner != context.functions.end()) {
                const auto artifact = context.repository.find_artifact(context.source_artifact_cache_key(*owner));
                if (artifact) {
                    // This opt-in snapshot captures the final artifact after process-local rename overlays.
                    const auto& source = artifact->source;
                    constexpr std::size_t snapshot_limit = 64U * 1024U;
                    const auto captured_size = std::min(source.size(), snapshot_limit);
                    std::string message{"Generated C source after symbol mutation\n"};
                    message.append(source.substr(0, captured_size));
                    const bool truncated = captured_size != source.size();
                    if (truncated) {
                        message.append("\n...[truncated ");
                        message.append(std::to_string(source.size() - captured_size));
                        message.append(" trailing bytes]");
                    }
                    const auto rename = context.variable_renames.find(id);
                    const auto old_name =
                        rename == context.variable_renames.end() ? std::string{} : rename->second.first;
                    const auto new_name =
                        rename == context.variable_renames.end() ? std::string{} : rename->second.second;
                    if (rename == context.variable_renames.end()) {
                        telemetry::log(telemetry::Severity::warning, "decompiler",
                                       "Final generated source has no matching rename overlay",
                                       std::array{telemetry::Field{"recode.function.id", owner->key.entity.value()},
                                                  telemetry::Field{"recode.symbol.id", id},
                                                  telemetry::Field{"recode.error.code",
                                                                   std::string{"rename_overlay_unavailable"}}});
                    }
                    telemetry::log(
                        telemetry::Severity::trace, "decompiler", message,
                        std::array{
                            telemetry::Field{"recode.function.id", owner->key.entity.value()},
                            telemetry::Field{"recode.function.name", owner->name},
                            telemetry::Field{"recode.function.address",
                                             static_cast<std::int64_t>(owner->key.entry.offset)},
                            telemetry::Field{"recode.source.path",
                                             GeneratedSourceRepository::function_source_relative_path(*owner, ".cpp")
                                                 .generic_string()},
                            telemetry::Field{"recode.symbol.id", id},
                            telemetry::Field{"recode.symbol.old_name", old_name},
                            telemetry::Field{"recode.symbol.new_name", new_name},
                            telemetry::Field{"recode.source.version",
                                             static_cast<std::int64_t>(context.source_version())},
                            telemetry::Field{"recode.source.snapshot_bytes", static_cast<std::int64_t>(source.size())},
                            telemetry::Field{"recode.source.snapshot_truncated", truncated},
                            telemetry::Field{"recode.source.new_name_present",
                                             context.find_identifier(source, new_name, 0).has_value()}});
                } else {
                    telemetry::log(telemetry::Severity::warning, "decompiler",
                                   "Final generated source artifact was unavailable after symbol mutation",
                                   std::array{telemetry::Field{"recode.function.id", owner->key.entity.value()},
                                              telemetry::Field{"recode.symbol.id", id},
                                              telemetry::Field{"recode.error.code",
                                                               std::string{"final_source_artifact_unavailable"}}});
                }
            }
        }

        if (scoped_variable_rename) {
            const auto owner = std::ranges::find(context.functions, owner_id,
                                                 [](const auto& function) { return function.key.entity.value(); });
            if (owner == context.functions.end())
                throw RpcError{-32001, "The renamed function variable's owner is not present in the project snapshot"};

            // Parameter and local names only affect their owning generated function; avoid source_tree(), which can
            // synchronously regenerate every missing function when the configured automatic-generation limit allows.
            telemetry::Span span{"source.function_mutation.response", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "source"};
            span.attribute("recode.source.mutation.response_scope", "single_function");
            span.attribute("recode.source.mutation.response_file_count", std::int64_t{2});
            ArtifactChangeSet changes;
            changes.changed_files = {
                GeneratedSourceRepository::function_source_relative_path(*owner, ".cpp").generic_string(),
                GeneratedSourceRepository::function_source_relative_path(*owner, ".h").generic_string()};
            changes.source_version = context.source_version();
            auto result = changes.to_json().object();
            result.emplace("entityId", id);
            span.result("targeted_files");
            return JsonValue{std::move(result)};
        }

        const auto tree = context.source_tree();
        for (const auto& file : tree.at("files").array())
            if (file.at("entityId").string() == id || file.at("entityId").string() == owner_id ||
                (operation == "rename" && file.at("kind").string().starts_with("function-")) ||
                (operation == "rename" && file.at("kind").string() == "global-header" &&
                 context.global_symbol_names.contains(id)))
                changed.push_back(file.at("relativePath").string());

        ArtifactChangeSet changes;
        changes.changed_files = std::move(changed);
        for (const auto& path : tree.at("removedFiles").array())
            changes.removed_files.push_back(path.string());
        changes.invalidated_files = changes.removed_files;
        changes.source_version = static_cast<std::uint64_t>(tree.at("sourceVersion").integer());
        auto result = changes.to_json().object();
        result.emplace("entityId", id);
        return JsonValue{std::move(result)};
    }

private:
    /// Finds published function sources that contain one exact identifier token before a symbol or field rename.
    /// @param context Lock-scoped project state containing the project root, file inventory, and token matcher.
    /// @param identifier Existing source spelling whose generated occurrences must be refreshed.
    /// @return Stable function IDs for materialized files that contain the identifier.
    [[nodiscard]] static std::vector<std::string>
    materialized_functions_referencing_identifier(const SourceMutationContext& context, std::string_view identifier) {
        std::vector<std::string> function_ids;
        for (const auto& function : context.functions) {
            const auto function_id = function.key.entity.value();
            const auto source_path = context.project_root / "recode" /
                                     GeneratedSourceRepository::function_source_relative_path(function, ".cpp");
            std::ifstream source_file(source_path, std::ios::binary);
            if (!source_file)
                continue;
            const std::string source_text((std::istreambuf_iterator<char>(source_file)),
                                          std::istreambuf_iterator<char>());
            if (context.find_identifier(source_text, identifier, 0U))
                function_ids.push_back(function_id);
        }
        return function_ids;
    }

    /// Merges one function materialization's file publication into a semantic mutation response.
    /// @param result Type mutation response whose changed/invalidated file lists should reflect the latest writes.
    /// @param materialized Result returned after writing one function source and header.
    static void merge_materialized_function_files(JsonValue& result, const JsonValue& materialized) {
        const auto& materialized_paths = materialized.at("changedFiles").array();
        auto& changed_paths = result.object().at("changedFiles").array();
        for (const auto& path : materialized_paths)
            if (std::ranges::none_of(changed_paths, [&](const auto& existing) {
                    return existing.string() == path.string();
                }))
                changed_paths.emplace_back(path);
        auto& invalidated_paths = result.object().at("invalidatedFiles").array();
        std::erase_if(invalidated_paths, [&](const auto& invalidated) {
            return std::ranges::any_of(materialized_paths, [&](const auto& published) {
                return invalidated.string() == published.string();
            });
        });
        result.object().insert_or_assign("sourceVersion", materialized.at("sourceVersion"));
    }

    /// Commits one selected local-variable description while retaining only previously committed peers.
    /// @param context Synchronous mutation context with the open project facade and canonical revision query.
    /// @param function Owner function whose current committed variable set is the replacement base.
    /// @param variable User-approved name, type, storage, and liveness facts to persist under its stable identity.
    /// @param action Bounded edit category used to scope command and correlation identities.
    /// @return Nothing; throws an RPC diagnostic when the canonical command cannot complete.
    static void persist_function_variable(const SourceMutationContext& context,
                                          const core::FunctionSnapshot& function,
                                          core::VariableDescription variable, std::string_view action) {
        if (!context.facade)
            throw RpcError{-32001, "No project is open"};
        if (variable.id.value().empty())
            throw RpcError{-32602, "A committed variable requires a stable identity"};
        variable.committed = true;
        std::vector<core::VariableDescription> variables;
        for (const auto& existing : function.variables)
            if (existing.committed && existing.id != variable.id)
                variables.push_back(existing);
        variables.push_back(std::move(variable));
        const auto& selected = variables.back();
        const auto revision = context.facade->query()->current_revision();
        const core::contracts::CommandRequest request{
            core::CommandId{"rpc-source-variable-" + std::string{action} + "-" + selected.id.value() + "-" +
                            std::to_string(context.source_version())},
            core::ProjectId{context.project_id},
            core::CorrelationId{"rpc-source-variable-correlation-" + selected.id.value()},
            std::nullopt,
            revision,
            core::contracts::AssignFunctionVariables{function.key, std::move(variables)}};
        const auto committed = context.facade->execute(request);
        if (!committed)
            throw RpcError{-32602, committed.error().message};
        if (committed->status != core::contracts::CommandStatus::completed)
            throw RpcError{-32001, "The committed local-variable edit did not complete"};
    }

    /// Renames one signature parameter by stable function-scoped ordinal and commits the complete resulting ABI.
    /// @param context Synchronous mutation context with project commands and current generated artifacts.
    /// @param parameter_id Stable identity in the form `<function-id>.parameter.<ordinal>`.
    /// @param name New user-selected parameter spelling to persist.
    /// @return Owning function identity used to invalidate only its generated source artifacts.
    /// @throws RpcError If the function, signature, ordinal, or project command is unavailable or invalid.
    [[nodiscard]] static std::string persist_parameter_name(const SourceMutationContext& context,
                                                            std::string_view parameter_id,
                                                            std::string_view name) {
        const auto separator = parameter_id.rfind(".parameter.");
        if (separator == std::string_view::npos)
            throw RpcError{-32602, "Function parameter symbol ID is malformed: " + std::string{parameter_id}};
        const auto function_id = std::string{parameter_id.substr(0U, separator)};
        const auto ordinal_text = parameter_id.substr(separator + std::string_view{".parameter."}.size());
        std::size_t ordinal{};
        const auto [end, error] = std::from_chars(ordinal_text.data(), ordinal_text.data() + ordinal_text.size(), ordinal);
        if (ordinal_text.empty() || error != std::errc{} || end != ordinal_text.data() + ordinal_text.size())
            throw RpcError{-32602, "Function parameter symbol ID has an invalid ordinal: " + std::string{parameter_id}};
        const auto function = std::ranges::find_if(context.functions, [&](const auto& candidate) {
            return candidate.key.entity.value() == function_id;
        });
        if (function == context.functions.end())
            throw RpcError{-32602, "Parameter owner function is unavailable: " + function_id};
        if (!context.facade)
            throw RpcError{-32001, "No project is open"};
        auto signature = function->signature;
        if (!signature) {
            const auto artifact = context.generated_function_artifact(*function);
            if (artifact) {
                signature = artifact->signature;
                if (!signature && context.function_signature_for_source)
                    signature = context.function_signature_for_source(*function, artifact->source);
            }
        }
        if (!signature || ordinal >= signature->parameters.size())
            throw RpcError{-32602, "Function parameter has no complete recoverable signature: " +
                                       std::string{parameter_id}};
        for (std::size_t index{}; index < signature->parameters.size(); ++index)
            if (index != ordinal && signature->parameters[index].name == name)
                throw RpcError{-32602, "A parameter with that name already exists in the function"};
        signature->parameters[ordinal].name = name;
        signature->source = "user";
        const auto revision = context.facade->query()->current_revision();
        const core::contracts::CommandRequest request{
            core::CommandId{"rpc-source-parameter-rename-" + std::string{parameter_id} + "-" +
                            std::to_string(context.source_version())},
            core::ProjectId{context.project_id},
            core::CorrelationId{"rpc-source-parameter-rename-correlation-" + std::string{parameter_id}},
            std::nullopt,
            revision,
            core::contracts::AssignFunctionSignature{function->key, std::move(*signature)}};
        const auto committed = context.facade->execute(request);
        if (!committed)
            throw RpcError{-32602, committed.error().message};
        if (committed->status != core::contracts::CommandStatus::completed)
            throw RpcError{-32001, "The committed parameter rename did not complete"};
        return function_id;
    }

    /// Delegates mutation response mapping to the type endpoint's shared impact formatter.
    /// @param context Request-scoped callback owner used for the existing type DTO mapping.
    /// @param entity_id Stable type or source-symbol identity returned to the editor.
    /// @param revision Canonical revision associated with the mutation.
    /// @param affected_type_id Optional type owner whose generated files also need impact reporting.
    /// @return The same type-mutation response shape used by the type RPC endpoints.
    [[nodiscard]] static JsonValue type_mutation_result(const SourceMutationContext& context, std::string entity_id,
                                                        std::uint64_t revision, std::string affected_type_id = {}) {
        return context.build_type_mutation_result(std::move(entity_id), revision, std::move(affected_type_id));
    }
};

} // namespace recode::runtime::rpc::service::source
