// Module purpose: This module validates generated-source edits and commits accepted semantic changes through the
// project facade, preventing the generated view from becoming a second source of truth.
export module recode.runtime.rpc.service.source.mutations;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.source_materialization.providers;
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
using recode::runtime::source_materialization::ProjectSourceMaterializationQueryProvider;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::protocol::required_string;

namespace mutation_detail {

[[nodiscard]] bool same_signature(const core::FunctionSignature& left,
                                  const core::FunctionSignature& right) {
    const auto same_parameter = [](const core::FunctionParameter& first, const core::FunctionParameter& second) {
        return first.name == second.name && first.type == second.type && first.storage == second.storage &&
               first.ordinal == second.ordinal && first.indirect == second.indirect &&
               first.comment == second.comment && first.id == second.id;
    };
    return left.parameters.size() == right.parameters.size() &&
           std::ranges::equal(left.parameters, right.parameters, same_parameter) && left.comment == right.comment &&
           left.return_type == right.return_type && left.return_storage == right.return_storage &&
           left.calling_convention.name == right.calling_convention.name &&
           left.calling_convention.compiler_spec_id == right.calling_convention.compiler_spec_id &&
           left.variadic == right.variadic && left.no_return == right.no_return &&
           left.inline_hint == right.inline_hint && left.this_call == right.this_call && left.source == right.source;
}

[[nodiscard]] bool same_optional_signature(const std::optional<core::FunctionSignature>& left,
                                           const std::optional<core::FunctionSignature>& right) {
    if (left.has_value() != right.has_value())
        return false;
    return !left || same_signature(*left, *right);
}

} // namespace mutation_detail

/// Durable identity and current name for one project-backed global symbol.
struct ProjectGlobalSymbol final {
    std::string identity;
    std::string name;
};

/// Supplies the project, overlay state, and lock-scoped callbacks needed to apply one source edit.
/// References and callbacks remain valid only for the synchronous, serialized mutation call.
struct SourceMutationContext final {
    /// Public API facade through which project operations are invoked.
    std::shared_ptr<api::ProjectFacade> facade;
    /// Resolves an editor/artifact ID to an address-backed project global and its current durable name.
    std::function<std::optional<ProjectGlobalSymbol>(std::string_view)> resolve_project_global;
    /// Function identity whose indexed paths were copied before a source mutation was committed.
    std::string source_owner_function_id;
    /// Copied indexed implementation path; a missing value uses the stable default layout.
    std::optional<std::string> source_owner_definition_path;
    /// Copied indexed declaration path; a missing value uses the stable default layout.
    std::optional<std::string> source_owner_declaration_path;
    /// Text representing the project ID in this source mutation context.
    std::string project_id;
    /// Projected function records owned or indexed by this value.
    std::vector<core::FunctionSnapshot>& functions;
    /// Name overrides applied to variables in generated function sources.
    std::map<std::string, std::pair<std::string, std::string>>& variable_renames;
    /// Names mirrored from a committed global rename for immediate generated-header publication.
    std::map<std::string, std::pair<std::string, std::string>>& global_renames;
    /// User-selected function names indexed by stable function identity.
    std::map<std::string, std::pair<std::string, std::string>>& function_renames;
    /// Resolved global symbol names indexed by stable symbol identity.
    std::map<std::string, std::string>& global_symbol_names;
    /// Stable symbol names assigned to function parameters.
    std::map<std::string, std::string>& parameter_symbol_names;
    /// Stable symbol names assigned to function locals.
    std::map<std::string, std::string>& local_symbol_names;
    /// Coordinates bounded name-map lookups and writes with concurrent source-artifact builders.
    std::shared_mutex& symbol_names_mutex;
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
    /// Callback that refreshes one canonical function snapshot after a scoped persisted source edit.
    std::function<void(std::string_view)> refresh_function_snapshot;
    /// Callback that queues the current shared global header after one global presentation edit.
    std::function<JsonValue(std::string_view)> publish_global_header;
    /// Callback that invalidates cached generated artifacts for a function identity.
    std::function<void(std::string_view)> invalidate_function_source_artifacts;
    /// Callback that retrieves a pinned generated source and mapping handle for a function.
    std::function<GeneratedArtifactHandle(const core::FunctionSnapshot&)> generated_function_artifact;
    /// Callback that builds the RPC result for a data-type mutation.
    std::function<JsonValue(std::string, std::uint64_t, std::string)> build_type_mutation_result;
    /// Callback that returns the supported width of an integer bit-field type.
    std::function<std::optional<std::uint64_t>(std::string_view, std::set<std::string>&)> integer_bitfield_type_width;
    /// Callback that returns the current generated-source version.
    std::function<std::uint64_t()> source_version;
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
    /// Canonical global renames and data edits commit through `ProjectFacade`; overlays only publish committed state.
    /// @param params JSON object for the source mutation request.
    /// @param operation Mutation kind selected by the RPC endpoint.
    /// @param context Lock-scoped project and presentation state plus backend lifecycle callbacks.
    [[nodiscard]] static JsonValue apply(const JsonValue& params, std::string_view operation,
                                         const SourceMutationContext& context) {

        const auto id =
            operation == "refresh" ? required_string(params, "entityId") : required_string(params, "symbolId");
        /// Commits the edited descriptor; physical file membership is independently owned by GeneratedSourceFile.
        const auto upsert_type = [&](core::DataTypeDescriptor type) {
            return context.facade->upsert_data_type(std::move(type));
        };
        const auto load_function_snapshot = [&](std::string_view function_id) {
            if (!context.facade)
                throw RpcError{-32001, "No project is open"};
            const auto query = context.facade->query();
            if (!query)
                throw RpcError{-32001, "The project query is unavailable while resolving a function identity"};
            const auto projected = ProjectSourceMaterializationQueryProvider{query}.function_by_identity(function_id);
            if (!projected)
                throw RpcError{-32001, "Function identity lookup failed: " + projected.error().message};
            if (!projected->has_value())
                throw RpcError{-32602, "Unknown function: " + std::string{function_id}};
            return std::move(projected->value());
        };
        /// Commits a signature edit against a fresh project revision, retrying conflicts caused by unrelated
        /// background source-file publication only while the selected function's canonical signature is unchanged.
        const auto commit_function_signature = [&](const core::FunctionSnapshot& original_function,
                                                   core::FunctionSignature signature,
                                                   std::string command_prefix) {
            constexpr std::size_t maximum_revision_retries{32U};
            const auto retry_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{1};
            for (std::size_t attempt = 0U;; ++attempt) {
                auto live_query = context.facade->query();
                auto query = live_query ? live_query->pinned_snapshot() : nullptr;
                if (!query)
                    throw RpcError{-32001, "Function signature assignment lost its project snapshot"};
                const auto current_function = ProjectSourceMaterializationQueryProvider{query}.function_by_identity(original_function.key.entity.value());
                if (!current_function || !current_function->has_value())
                    throw RpcError{-32001, "Function changed before its signature could be committed"};
                if (!mutation_detail::same_optional_signature(current_function->value().signature,
                                                               original_function.signature))
                    throw RpcError{-32001, "Function signature changed before this source edit could be committed"};
                const auto expected_revision = ProjectSourceMaterializationQueryProvider{query}.current_revision();
                query.reset();

                const core::contracts::CommandRequest request{
                    core::CommandId{command_prefix + "-" + std::to_string(attempt)},
                    core::ProjectId{context.project_id},
                    core::CorrelationId{command_prefix + "-correlation"},
                    std::nullopt,
                    expected_revision,
                    core::contracts::AssignFunctionSignature{original_function.key, signature}};
                const auto committed = context.facade->execute(request);
                if (committed) {
                    if (committed->status != core::contracts::CommandStatus::completed)
                        throw RpcError{-32001, "Function signature assignment did not complete"};
                    return *committed;
                }
                const auto& error = committed.error();
                if (error.code != core::DiagnosticCode::conflict ||
                    error.message.find("Project revision changed before commit") == std::string::npos ||
                    attempt >= maximum_revision_retries || std::chrono::steady_clock::now() >= retry_deadline)
                    throw RpcError{-32602, error.message};
                std::this_thread::sleep_for(std::chrono::milliseconds{5});
            }
        };
        if (operation == "type") {
            const auto* requested_target = params.find("newTypeId");
            const auto target =
                requested_target == nullptr ? required_string(params, "typeId") : required_string(params, "newTypeId");
            const auto target_kind =
                params.find("targetKind") == nullptr ? std::string{} : params.at("targetKind").string();
            const auto owner_type_id =
                params.find("ownerTypeId") == nullptr ? std::string{} : params.at("ownerTypeId").string();
            if (!context.facade || !ProjectSourceMaterializationQueryProvider{context.facade->query()}.data_type(target))
                throw RpcError{-32602, "Unknown assigned data type: " + target};
            if (target_kind == "global") {
                auto global_identity = id;
                bool known_global{};
                {
                    std::shared_lock symbol_names_lock{context.symbol_names_mutex};
                    known_global = context.global_symbol_names.contains(id);
                }
                if (!known_global && context.resolve_project_global) {
                    const auto project_global = context.resolve_project_global(id);
                    if (project_global) {
                        global_identity = project_global->identity;
                        std::unique_lock symbol_names_lock{context.symbol_names_mutex};
                        context.global_symbol_names.try_emplace(global_identity, project_global->name);
                        known_global = true;
                    }
                }
                if (!known_global)
                    throw RpcError{-32602, "Unknown global variable: " + id};
                const auto type = ProjectSourceMaterializationQueryProvider{context.facade->query()}.data_type(target);
                if (!type || type->kind == core::DataTypeKind::void_type || type->kind == core::DataTypeKind::unknown ||
                    type->kind == core::DataTypeKind::function_definition)
                    throw RpcError{-32602, "A global variable requires a concrete object data type"};
                context.global_type_overrides[global_identity] = target;
                ++context.source_revision;
                // Queue one service-planned refresh with the declaration owner and only indexed users of the
                // global; the durable file task applies the session type overlay to the current generation.
                auto result = context.publish_global_header(global_identity);
                return result;
            }
            if (target_kind == "return-type") {
                auto function = load_function_snapshot(owner_type_id);
                const auto artifact = context.generated_function_artifact(function);
                if (!artifact || !artifact->signature)
                    throw RpcError{-32602, "Function return type has no recoverable signature: " + owner_type_id};
                // A cached native artifact can predate a parameter-type edit. Preserve the current indexed
                // signature and use the artifact only when analysis has no canonical signature yet.
                auto signature = function.signature ? *function.signature : *artifact->signature;
                signature.return_type = core::DataTypeId{target};
                const auto committed = commit_function_signature(
                    function, std::move(signature),
                    "rpc-set-return-type-" + id + "-" + std::to_string(context.source_version()));
                context.refresh_function_snapshot(owner_type_id);
                context.invalidate_function_source_artifacts(owner_type_id);
                ++context.source_revision;
                const auto revision = committed.committed_revision.value_or(core::Revision{context.source_version()});
                return type_mutation_result(context, id, revision.value, owner_type_id);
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
                auto function = load_function_snapshot(function_id);
                std::optional<core::FunctionSignature> recovered_signature = function.signature;
                if (!recovered_signature) {
                    const auto artifact = context.generated_function_artifact(function);
                    if (!artifact || artifact->source.empty())
                        throw RpcError{-32602, "Function parameter has no recoverable signature: " + id};
                    recovered_signature = artifact->signature;
                    if (!recovered_signature)
                        throw RpcError{-32602, "Function parameter signature could not be recovered: " + id};
                }
                if (index >= recovered_signature->parameters.size())
                    throw RpcError{-32602, "Function parameter ordinal is outside the recovered signature: " + id};
                auto signature = *recovered_signature;
                signature.parameters[index].type = core::DataTypeId{target};
                const auto committed = commit_function_signature(
                    function, std::move(signature),
                    "rpc-set-parameter-type-" + id + "-" + std::to_string(context.source_version()));
                context.refresh_function_snapshot(function_id);
                context.invalidate_function_source_artifacts(function_id);
                ++context.source_revision;
                const auto revision = committed.committed_revision.value_or(core::Revision{context.source_version()});
                return type_mutation_result(context, id, revision.value, function_id);
            }
            if (target_kind == "local") {
                // Local edits remain session-scoped; type bindings also carry mapped storage and first-use scope into
                // native analysis so the selected type affects expression recovery, not just the declaration text.
                telemetry::Span span{"source.local_symbol.type", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
                span.attribute("recode.symbol.kind", std::string{"local"});
                const auto separator = id.find(".local.");
                bool known_local{};
                {
                    std::shared_lock symbol_names_lock{context.symbol_names_mutex};
                    known_local = context.local_symbol_names.contains(id);
                }
                if (separator == std::string::npos || !known_local)
                    throw RpcError{-32602, "Unknown generated local variable: " + id};
                if (!owner_type_id.empty() && owner_type_id != id.substr(0, separator))
                    throw RpcError{-32602, "Local variable owner does not match its function scope: " + id};
                const auto type = ProjectSourceMaterializationQueryProvider{context.facade->query()}.data_type(target);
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
                            {
                                std::shared_lock symbol_names_lock{context.symbol_names_mutex};
                                binding.name = context.local_symbol_names.at(id);
                            }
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
                {
                    std::shared_lock symbol_names_lock{context.symbol_names_mutex};
                    native_binding->name = context.local_symbol_names.at(id);
                }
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
                // The durable mutation hook has queued this function's source output; return its two invalidated
                // paths now so the editor can refresh after the worker publishes the new text.
                auto result = type_mutation_result(context, id, context.source_version(), target);
                span.result("applied");
                telemetry::log(telemetry::Severity::info, "source", "Local variable type override applied",
                               std::array{telemetry::Field{"recode.symbol.kind", std::string{"local"}}});
                return result;
            }
            const auto type_owner_identity = !owner_type_id.empty()
                                                 ? std::string_view{owner_type_id}
                                                 : target_kind == "typedef" ? std::string_view{id}
                                                                             : std::string_view{};
            if (!type_owner_identity.empty()) {
                auto candidate = ProjectSourceMaterializationQueryProvider{context.facade->query()}.data_type(type_owner_identity);
                if (candidate) {
                    auto type = std::move(*candidate);
                    if (target_kind == "typedef") {
                        if (type.kind != core::DataTypeKind::typedef_type)
                            throw RpcError{-32602, "Typedef target assignment requires a typedef owner: " + type.id};
                        type.element_type = target;
                        const auto owner_id = type.id;
                        const auto revision = upsert_type(std::move(type));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        return type_mutation_result(context, id, revision->value, owner_id);
                    }
                    if (target_kind == "return-type") {
                        if (!type.function_signature)
                            throw RpcError{-32602, "The selected type has no function signature: " + type.id};
                        type.function_signature->return_type = target;
                        const auto owner_id = type.id;
                        const auto revision = upsert_type(std::move(type));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        return type_mutation_result(context, id, revision->value, owner_id);
                    }
                    const auto field =
                        std::ranges::find_if(type.fields, [&](const auto& candidate) { return candidate.id == id; });
                    if (field != type.fields.end()) {
                        field->type_id = target;
                        const auto owner_id = type.id;
                        const auto revision = upsert_type(std::move(type));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        return type_mutation_result(context, id, revision->value, owner_id);
                    }
                    if (type.function_signature) {
                        const auto parameter = std::ranges::find_if(
                            type.function_signature->parameters,
                            [&](const auto& candidate) { return candidate.id == id; });
                        if (parameter != type.function_signature->parameters.end()) {
                            parameter->type_id = target;
                            const auto owner_id = type.id;
                            const auto revision = upsert_type(std::move(type));
                            if (!revision)
                                throw RpcError{-32001, revision.error().message};
                            return type_mutation_result(context, id, revision->value, owner_id);
                        }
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
            const auto owner_type_identity =
                params.find("ownerTypeId") == nullptr ? std::string{} : params.at("ownerTypeId").string();
            if (owner_type_identity.empty())
                throw RpcError{-32602, "Bit-field width edit requires ownerTypeId from source/resolveSymbol"};
            auto type = ProjectSourceMaterializationQueryProvider{context.facade->query()}.data_type(owner_type_identity);
            if (!type)
                throw RpcError{-32602, "Unknown bit-field owner type: " + owner_type_identity};
            const auto field = std::ranges::find_if(type->fields, [&](const auto& candidate) { return candidate.id == id; });
            if (field != type->fields.end()) {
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
                if (const auto validation = core::validate_data_type_layout(*type); validation)
                    throw RpcError{-32602, *validation};
                const auto owner_id = type->id;
                const auto revision = upsert_type(std::move(*type));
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
            const auto owner_type_identity =
                params.find("ownerTypeId") == nullptr ? std::string{} : params.at("ownerTypeId").string();
            if (owner_type_identity.empty())
                throw RpcError{-32602, "Enum value edit requires ownerTypeId from source/resolveSymbol"};
            auto type = ProjectSourceMaterializationQueryProvider{context.facade->query()}.data_type(owner_type_identity);
            if (!type)
                throw RpcError{-32602, "Unknown enum owner type: " + owner_type_identity};
            const auto enum_value = std::ranges::find_if(
                type->enum_values, [&](const auto& candidate) { return candidate.id == id; });
            if (enum_value != type->enum_values.end()) {
                if (std::ranges::any_of(type->enum_values, [&](const auto& candidate) {
                        return candidate.id != id && candidate.value == value;
                    }))
                    throw RpcError{-32602, "An enum value with that number already exists"};
                enum_value->value = value;
                const auto owner_id = type->id;
                const auto revision = upsert_type(std::move(*type));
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
            auto live_query = context.facade->query();
            if (!live_query)
                throw RpcError{-32001, "No project is open"};
            auto symbol = ProjectSourceMaterializationQueryProvider{live_query}.symbol_by_identity(id);
            if (symbol && symbol->address &&
                (symbol->kind == core::SymbolKind::data || symbol->kind == core::SymbolKind::label)) {
                auto assign_comment = [&](const core::Symbol& current, core::Revision expected_revision) {
                    core::contracts::CommandRequest request{
                        core::CommandId{"rpc-set-symbol-comment-" + id + "-" +
                                        std::to_string(context.source_version())},
                        core::ProjectId{context.project_id},
                        core::CorrelationId{"rpc-set-symbol-comment-correlation-" + id},
                        std::nullopt,
                        expected_revision,
                        core::contracts::AssignSymbolComment{current.id, comment}};
                    return context.facade->execute(request);
                };
                auto current = std::move(symbol);
                auto committed = assign_comment(*current, ProjectSourceMaterializationQueryProvider{live_query}.current_revision());
                constexpr std::size_t maximum_revision_conflict_retries = 40U;
                std::size_t revision_conflict_retries{};
                while (!committed && revision_conflict_retries < maximum_revision_conflict_retries &&
                       committed.error().message.find("Project revision changed before commit") != std::string::npos) {
                    ++revision_conflict_retries;
                    std::this_thread::sleep_for(std::chrono::milliseconds{25});
                    live_query = context.facade->query();
                    const auto pinned_query = live_query ? live_query->pinned_snapshot() : nullptr;
                    if (!pinned_query)
                        throw RpcError{-32001, "The project query is unavailable while retrying the global comment"};
                    current = ProjectSourceMaterializationQueryProvider{pinned_query}.symbol_by_identity(id);
                    if (!current)
                        throw RpcError{-32001, "Global comment target disappeared during the update: " + id};
                    committed = assign_comment(*current, ProjectSourceMaterializationQueryProvider{pinned_query}.current_revision());
                }
                if (!committed)
                    throw RpcError{-32001, committed.error().message};
                if (committed->status != core::contracts::CommandStatus::completed)
                    throw RpcError{-32001, "Global symbol comment assignment did not complete"};
                ++context.source_revision;
                const auto revision = committed->committed_revision.value_or(core::Revision{context.source_version()});
                return type_mutation_result(context, id, revision.value);
            }
            const auto type_owner_identity =
                requested_owner.empty() ? std::string_view{id} : std::string_view{requested_owner};
            if (auto candidate = ProjectSourceMaterializationQueryProvider{live_query}.data_type(type_owner_identity)) {
                auto type = std::move(*candidate);
                if (type.id == id) {
                    type.comment = comment;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(context, id, revision->value, owner_id);
                }
                const auto field =
                    std::ranges::find_if(type.fields, [&](const auto& value) { return value.id == id; });
                if (field != type.fields.end()) {
                    field->comment = comment;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(context, id, revision->value, owner_id);
                }
                const auto enum_value = std::ranges::find_if(
                    type.enum_values, [&](const auto& value) { return value.id == id; });
                if (enum_value != type.enum_values.end()) {
                    enum_value->comment = comment;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(context, id, revision->value, owner_id);
                }
                if (type.function_signature) {
                    const auto parameter = std::ranges::find_if(
                        type.function_signature->parameters, [&](const auto& value) { return value.id == id; });
                    if (parameter != type.function_signature->parameters.end()) {
                        parameter->comment = comment;
                        const auto owner_id = type.id;
                        const auto revision = upsert_type(std::move(type));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        return type_mutation_result(context, id, revision->value, owner_id);
                    }
                }
            }
            const auto parameter_separator = id.find(".parameter.");
            const auto function_id = parameter_separator == std::string::npos
                                         ? id
                                         : id.substr(0U, parameter_separator);
            auto function = load_function_snapshot(function_id);
            const auto parameter_prefix = function_id + ".parameter.";
            const bool is_function_comment = id == function_id;
            const bool is_parameter_comment = id.starts_with(parameter_prefix);
            if (!is_function_comment && !is_parameter_comment)
                throw RpcError{-32602, "Unknown comment target: " + id};
            {
                std::optional<std::size_t> parameter_ordinal;
                if (is_parameter_comment) {
                    const auto ordinal_text = std::string_view{id}.substr(parameter_prefix.size());
                    std::size_t ordinal{};
                    const auto [end, error] =
                        std::from_chars(ordinal_text.data(), ordinal_text.data() + ordinal_text.size(), ordinal);
                    if (error != std::errc{} || end != ordinal_text.data() + ordinal_text.size())
                        throw RpcError{-32602, "Function parameter symbol ID has an invalid ordinal: " + id};
                    parameter_ordinal = ordinal;
                }
                const auto recover_signature = [&](const core::FunctionSnapshot& candidate) {
                    auto signature = candidate.signature;
                    if (!signature) {
                        const auto artifact = context.generated_function_artifact(candidate);
                        if (artifact)
                            signature = artifact->signature;
                    }
                    return signature;
                };
                const auto apply_comment = [&](core::FunctionSignature& signature) {
                    if (is_function_comment) {
                        signature.comment = comment;
                        return;
                    }
                    if (*parameter_ordinal >= signature.parameters.size())
                        throw RpcError{-32602, "Function parameter ordinal is outside the recovered signature: " + id};
                    signature.parameters[*parameter_ordinal].comment = comment;
                };

                auto signature = recover_signature(function);
                if (!signature)
                    throw RpcError{-32602, "Function comment target has no recoverable signature: " + id};
                apply_comment(*signature);
                const auto initial_query = context.facade->query();
                if (!initial_query)
                    throw RpcError{-32001, "No project is open"};
                core::contracts::CommandRequest request{
                    core::CommandId{"rpc-set-function-comment-" + id + "-" + std::to_string(context.source_version())},
                    core::ProjectId{context.project_id},
                    core::CorrelationId{"rpc-set-function-comment-correlation-" + id},
                    std::nullopt,
                    ProjectSourceMaterializationQueryProvider{initial_query}.current_revision(),
                    core::contracts::AssignFunctionSignature{function.key, std::move(*signature)}};
                auto committed = context.facade->execute(request);
                constexpr std::size_t maximum_revision_conflict_retries = 40U;
                std::size_t revision_conflict_retries{};
                while (!committed && revision_conflict_retries < maximum_revision_conflict_retries &&
                       committed.error().message.find("Project revision changed before commit") != std::string::npos) {
                    ++revision_conflict_retries;
                    telemetry::log(
                        telemetry::Severity::debug, "rpc",
                        "Retrying function comment assignment after a concurrent project revision change",
                        std::array{telemetry::Field{"recode.rpc.method", std::string{"source/setComment"}},
                                   telemetry::Field{"recode.rpc.revision_conflict_retry",
                                                    static_cast<std::int64_t>(revision_conflict_retries)}});
                    std::this_thread::sleep_for(std::chrono::milliseconds{25});
                    const auto live_query = context.facade->query();
                    const auto pinned_query = live_query ? live_query->pinned_snapshot() : nullptr;
                    if (!pinned_query)
                        throw RpcError{-32001, "The project query is unavailable while retrying the function comment"};
                    auto projected = ProjectSourceMaterializationQueryProvider{pinned_query}.function_by_identity(function_id);
                    if (!projected)
                        throw RpcError{-32001, "Function comment target could not be refreshed: " +
                                                   projected.error().message};
                    if (!projected->has_value())
                        throw RpcError{-32001, "Function comment target disappeared during the update: " + function_id};
                    auto current_function = std::move(projected->value());
                    auto current_signature = recover_signature(current_function);
                    if (!current_signature)
                        throw RpcError{-32602, "Function comment target has no recoverable signature: " + id};
                    apply_comment(*current_signature);
                    request.expected_revision = ProjectSourceMaterializationQueryProvider{pinned_query}.current_revision();
                    request.payload = core::contracts::AssignFunctionSignature{
                        current_function.key, std::move(*current_signature)};
                    committed = context.facade->execute(request);
                }
                if (!committed)
                    throw RpcError{-32001, committed.error().message};
                if (committed->status != core::contracts::CommandStatus::completed)
                    throw RpcError{-32001, "Function comment assignment did not complete"};
                // Function and parameter comments change one prototype snapshot only.
                context.refresh_function_snapshot(function_id);
                context.invalidate_function_source_artifacts(function_id);
                ++context.source_revision;
                const auto revision = committed->committed_revision.value_or(core::Revision{context.source_version()});
                return type_mutation_result(context, id, revision.value, function_id);
            }
            throw RpcError{-32602, "Unknown comment target: " + id};
        }
        if (operation == "rename") {
            telemetry::Span span{"source.symbol.rename", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "source"};
            span.attribute("recode.symbol.id", id);
            const auto name = required_string(params, "newName");
            if (name.empty() || name.size() > 4096U)
                throw RpcError{-32602, "newName must contain 1 to 4096 bytes"};
            const bool name_is_cpp_identifier = std::regex_match(name, std::regex("[A-Za-z_][A-Za-z0-9_]*"));
            const auto split_qualified_name = [](std::string_view qualified_name)
                -> std::optional<std::pair<std::string, std::string>> {
                const auto separator = qualified_name.rfind("::");
                const auto namespace_name = separator == std::string_view::npos
                                                ? std::string_view{}
                                                : qualified_name.substr(0U, separator);
                const auto leaf_name = separator == std::string_view::npos
                                           ? qualified_name
                                           : qualified_name.substr(separator + 2U);
                static const std::regex valid_namespace{"[A-Za-z_][A-Za-z0-9_]*(::[A-Za-z_][A-Za-z0-9_]*)*"};
                if ((separator == 0U) || leaf_name.empty() ||
                    (!namespace_name.empty() &&
                     !std::regex_match(namespace_name.begin(), namespace_name.end(), valid_namespace)))
                    return std::nullopt;
                return std::pair{std::string{leaf_name}, std::string{namespace_name}};
            };
            bool found_symbol = false;
            std::shared_ptr<const core::contracts::IProjectQuery> query;
            if (context.facade) {
                query = context.facade->query();
                if (!query)
                    throw RpcError{-32001, "The project query is unavailable while renaming a symbol"};
            }
            if (query) {
                if (auto type = ProjectSourceMaterializationQueryProvider{query}.data_type(id)) {
                    span.attribute("recode.symbol.kind", std::string{"type"});
                    const auto qualified_name = split_qualified_name(name);
                    if (!qualified_name)
                        throw RpcError{-32602, "Type name must be a valid C++ qualified name"};
                    const auto& [leaf_name, namespace_name] = *qualified_name;
                    const auto canonical_name = core::events::source_data_type_identifier(leaf_name, type->kind);
                    const auto same_name = ProjectSourceMaterializationQueryProvider{query}.data_type_by_name(namespace_name, canonical_name);
                    if (!same_name)
                        throw RpcError{-32001, "Unable to check the type name before rename: " +
                                                   same_name.error().message};
                    if (*same_name && (*same_name)->id != type->id)
                        throw RpcError{-32602, "A data type with that name already exists"};
                    const auto canonical_name_before_commit = type->name;
                    const bool namespace_changed = type->namespace_name != namespace_name;
                    span.attribute("recode.symbol.namespace_changed", namespace_changed);
                    if (namespace_changed) {
                        type->namespace_name = namespace_name;
                        // Namespace IDs are ownership identities; clear the old one so commit resolves the new path.
                        type->namespace_id = {};
                    }
                    type->source_name = leaf_name;
                    type->name = canonical_name;
                    const auto revision = upsert_type(std::move(*type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    auto result = type_mutation_result(context, id, revision->value, id);
                    result.object().emplace("renamedTo", canonical_name);
                    result.object().emplace("canonicalNameBeforeCommit", canonical_name_before_commit);
                    span.result("renamed");
                    return result;
                }
            }
            std::optional<std::string> known_global_name;
            {
                std::shared_lock symbol_names_lock{context.symbol_names_mutex};
                if (const auto known = context.global_symbol_names.find(id);
                    known != context.global_symbol_names.end())
                    known_global_name = known->second;
            }
            const auto resolved_project_global =
                context.resolve_project_global ? context.resolve_project_global(id) : std::nullopt;
            if (!known_global_name && resolved_project_global)
                known_global_name = resolved_project_global->name;
            if (known_global_name) {
                span.attribute("recode.symbol.kind", std::string{"global"});
                if (!context.facade)
                    throw RpcError{-32001, "No project is open"};
                const auto project_query = context.facade->query();
                if (!project_query)
                    throw RpcError{-32001, "Global rename requires a current project query"};
                const auto qualified_name = split_qualified_name(name);
                if (!qualified_name)
                    throw RpcError{-32602, "Global name must be a valid C++ qualified name"};
                const core::contracts::CommandRequest request{
                    core::CommandId{"rpc-rename-global-" + id + "-" + std::to_string(context.source_version())},
                    core::ProjectId{context.project_id},
                    core::CorrelationId{"rpc-rename-global-correlation-" + id},
                    std::nullopt,
                    ProjectSourceMaterializationQueryProvider{project_query}.current_revision(),
                    core::contracts::RenameSymbol{
                        core::EntityId{resolved_project_global ? resolved_project_global->identity : id},
                        qualified_name->first,
                        qualified_name->second}};
                const auto committed = context.facade->execute(request);
                if (!committed) {
                    const auto code = committed.error().code == core::DiagnosticCode::invalid_argument ? -32602 : -32001;
                    throw RpcError{code, committed.error().message};
                }
                if (committed->status != core::contracts::CommandStatus::completed)
                    throw RpcError{-32001, "Global symbol rename did not complete"};
                auto persisted_name = name;
                if (committed->result)
                    if (const auto selected_name = std::get_if<std::string>(&*committed->result))
                        persisted_name = *selected_name;
                const auto current = context.global_renames.find(id);
                context.global_renames[id] = {
                    current == context.global_renames.end() ? *known_global_name : current->second.first,
                    persisted_name};
                {
                    std::unique_lock symbol_names_lock{context.symbol_names_mutex};
                    context.global_symbol_names.insert_or_assign(id, persisted_name);
                }
                found_symbol = true;
                ++context.source_revision;
                // One service-planned refresh queues the declaration file and indexed users together. Runtime
                // invalidates only those users before their durable source tasks reuse cached presentation artifacts.
                auto result = context.publish_global_header(id);
                span.result("renamed");
                return result;
            }
            // Function renames are common interactive edits. Resolve their stable IDs first so they never enter the
            // exhaustive type-child fallback below, which is reserved for legacy field/enum/embedded-parameter IDs.
            if (operation == "rename" && query && id.find(".parameter.") == std::string::npos &&
                id.find(".local.") == std::string::npos) {
                const auto projected = ProjectSourceMaterializationQueryProvider{query}.function_by_identity(id);
                if (!projected)
                    throw RpcError{-32001, "Function rename target could not be resolved: " + projected.error().message};
                if (projected->has_value()) {
                    const auto& function = projected->value();
                    const auto qualified_name = split_qualified_name(name);
                    if (!qualified_name)
                        throw RpcError{-32602, "Generated function name must be a valid C++ qualified name"};
                    auto function_namespace = qualified_name->second;
                    if (function_namespace.empty()) {
                        function_namespace = function.namespace_name;
                        if (!function.namespace_id.empty()) {
                            const auto namespace_path = ProjectSourceMaterializationQueryProvider{query}.namespace_path_by_identity_checked(function.namespace_id);
                            if (!namespace_path)
                                throw RpcError{-32001, "Unable to resolve the function namespace before rename: " +
                                                           namespace_path.error().message};
                            if (!*namespace_path)
                                throw RpcError{-32001,
                                               "The function namespace is missing from the current project catalog"};
                            function_namespace = **namespace_path;
                        }
                    }
                    const core::contracts::CommandRequest request{
                        core::CommandId{"rpc-rename-" + id + "-" + std::to_string(context.source_version())},
                        core::ProjectId{context.project_id},
                        core::CorrelationId{"rpc-rename-correlation-" + id},
                        std::nullopt,
                        ProjectSourceMaterializationQueryProvider{query}.current_revision(),
                        core::contracts::RenameFunction{function.key, qualified_name->first, "user",
                                                        function_namespace}};
                    const auto committed = context.facade->execute(request);
                    if (!committed)
                        throw RpcError{-32602, committed.error().message};
                    if (committed->status != core::contracts::CommandStatus::completed)
                        throw RpcError{-32001, "Function rename did not complete"};
                    context.function_renames.erase(id);
                    context.refresh_function_snapshot(id);
                    ++context.source_revision;
                    found_symbol = true;
                }
            }
            if (!found_symbol && query) {
                const auto owner_type_identity =
                    params.find("ownerTypeId") == nullptr ? std::string{} : params.at("ownerTypeId").string();
                if (!owner_type_identity.empty()) {
                    auto candidate = ProjectSourceMaterializationQueryProvider{query}.data_type(owner_type_identity);
                    if (!candidate)
                        throw RpcError{-32602, "Unknown type-member owner: " + owner_type_identity};
                    auto type = std::move(*candidate);
                    const auto field =
                        std::ranges::find_if(type.fields, [&](const auto& candidate) { return candidate.id == id; });
                    if (field != type.fields.end()) {
                        if (!name_is_cpp_identifier)
                            throw RpcError{-32602, "newName must be a valid C++ identifier for a type field"};
                        if (std::ranges::any_of(type.fields, [&](const auto& candidate) {
                                return candidate.id != id && candidate.name == name;
                            }))
                            throw RpcError{-32602, "A field with that name already exists in the type"};
                        field->name = name;
                        const auto owner_type_id = type.id;
                        const auto revision = context.facade->upsert_data_type(std::move(type));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        return type_mutation_result(context, id, revision->value, owner_type_id);
                    }
                    const auto enum_value = std::ranges::find_if(
                        type.enum_values, [&](const auto& candidate) { return candidate.id == id; });
                    if (enum_value != type.enum_values.end()) {
                        if (!name_is_cpp_identifier)
                            throw RpcError{-32602, "newName must be a valid C++ identifier for an enum value"};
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
                            if (!name_is_cpp_identifier)
                                throw RpcError{-32602, "newName must be a valid C++ identifier for a signature parameter"};
                            if (std::ranges::any_of(type.function_signature->parameters, [&](const auto& candidate) {
                                    return candidate.id != id && candidate.name == name;
                                }))
                                throw RpcError{-32602, "A function-signature parameter with that name already exists"};
                            parameter->name = name;
                            const auto owner_type_id = type.id;
                            const auto revision = upsert_type(std::move(type));
                            if (!revision)
                                throw RpcError{-32001, revision.error().message};
                            return type_mutation_result(context, id, revision->value, owner_type_id);
                        }
                    }
                }
            }
            std::optional<std::string> known_parameter_name;
            {
                std::shared_lock symbol_names_lock{context.symbol_names_mutex};
                if (const auto known = context.parameter_symbol_names.find(id);
                    known != context.parameter_symbol_names.end()) {
                    const auto separator = id.rfind(".parameter.");
                    const auto scope = separator == std::string::npos ? id : id.substr(0, separator);
                    const auto prefix = scope + ".parameter.";
                    auto candidate = context.parameter_symbol_names.lower_bound(prefix);
                    for (; candidate != context.parameter_symbol_names.end() && candidate->first.starts_with(prefix);
                         ++candidate) {
                        if (candidate->first != id && candidate->second == name)
                            throw RpcError{-32602, "A parameter with that name already exists in the function"};
                    }
                    known_parameter_name = known->second;
                }
            }
            if (known_parameter_name) {
                if (!name_is_cpp_identifier)
                    throw RpcError{-32602, "newName must be a valid C++ identifier for a parameter"};
                const auto owner_function_id = persist_parameter_name(context, id, name);
                // The complete signature now carries the selected spelling, so a text-only rename overlay is stale.
                context.variable_renames.erase(id);
                {
                    std::unique_lock symbol_names_lock{context.symbol_names_mutex};
                    context.parameter_symbol_names.insert_or_assign(id, name);
                }
                found_symbol = true;
                ++context.source_revision;
                context.refresh_function_snapshot(owner_function_id);
                context.invalidate_function_source_artifacts(owner_function_id);
            }
            bool known_local{};
            {
                std::shared_lock symbol_names_lock{context.symbol_names_mutex};
                if (context.local_symbol_names.contains(id)) {
                    known_local = true;
                    const auto separator = id.find(".local.");
                    if (separator != std::string::npos) {
                        const auto function_id = id.substr(0, separator);
                        const auto local_prefix = function_id + ".local.";
                        auto local = context.local_symbol_names.lower_bound(local_prefix);
                        for (; local != context.local_symbol_names.end() && local->first.starts_with(local_prefix);
                             ++local) {
                            if (local->first != id && local->second == name)
                                throw RpcError{-32602, "A variable with that name already exists in the function"};
                        }
                        const auto parameter_prefix = function_id + ".parameter.";
                        auto parameter = context.parameter_symbol_names.lower_bound(parameter_prefix);
                        for (; parameter != context.parameter_symbol_names.end() &&
                               parameter->first.starts_with(parameter_prefix);
                             ++parameter) {
                            if (parameter->second == name)
                                throw RpcError{-32602, "A variable with that name already exists in the function"};
                        }
                    }
                }
            }
            if (known_local) {
                if (!name_is_cpp_identifier)
                    throw RpcError{-32602, "newName must be a valid C++ identifier for a local variable"};
                telemetry::Span span{"source.local_symbol.rename", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "source"};
                span.attribute("recode.symbol.kind", std::string{"local"});
                const auto separator = id.find(".local.");
                if (separator == std::string::npos)
                    throw RpcError{-32602, "Local variable symbol ID is malformed: " + id};
                const auto function_id = id.substr(0, separator);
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
                {
                    std::unique_lock symbol_names_lock{context.symbol_names_mutex};
                    context.local_symbol_names.insert_or_assign(id, name);
                }
                found_symbol = true;
                ++context.source_revision;
                context.refresh_function_snapshot(function_id);
                context.invalidate_function_source_artifacts(function_id);
                span.result("applied");
                telemetry::log(telemetry::Severity::info, "source", "Local variable renamed",
                               std::array{telemetry::Field{"recode.symbol.kind", std::string{"local"}}});
            }
            if (!found_symbol) {
                if (!context.facade)
                    throw RpcError{-32001, "No project is open"};
                const auto qualified_name = split_qualified_name(name);
                if (!qualified_name)
                    throw RpcError{-32602, "Generated symbol name must be a valid C++ qualified name"};
                const auto parameter_separator = id.find(".parameter.");
                const auto local_separator = id.find(".local.");
                const auto owner_separator = parameter_separator != std::string::npos ? parameter_separator : local_separator;
                const auto function_id = owner_separator == std::string::npos ? id : id.substr(0U, owner_separator);
                const auto query = context.facade->query();
                if (!query)
                    throw RpcError{-32001, "Generated symbol rename requires a current project query"};
                // Resolve one function by its indexed identity; parameter/local work is limited to that owner.
                const auto projected = ProjectSourceMaterializationQueryProvider{query}.function_by_identity(function_id);
                if (!projected)
                    throw RpcError{-32001, "Generated symbol rename target could not be refreshed: " +
                                               projected.error().message};
                if (projected->has_value()) {
                    const auto& function = projected->value();
                    if (function.key.entity.value() == id) {
                        span.attribute("recode.symbol.kind", std::string{"function"});
                        const auto& [leaf_name, requested_namespace] = *qualified_name;
                        auto function_namespace = requested_namespace;
                        if (function_namespace.empty()) {
                            // A simple F2 rename keeps the current namespace; a qualified name chooses its destination.
                            function_namespace = function.namespace_name;
                            if (!function.namespace_id.empty()) {
                                // This is one exact namespace-identity index lookup.
                                const auto namespace_path = ProjectSourceMaterializationQueryProvider{query}.namespace_path_by_identity_checked(function.namespace_id);
                                if (!namespace_path)
                                    throw RpcError{-32001, "Unable to resolve the function namespace before rename: " +
                                                               namespace_path.error().message};
                                if (!*namespace_path)
                                    throw RpcError{-32001, "The function namespace is missing from the current project catalog"};
                                function_namespace = **namespace_path;
                            }
                        }
                        const core::contracts::CommandRequest request{
                            core::CommandId{"rpc-rename-" + id + "-" + std::to_string(context.source_version())},
                            core::ProjectId{context.project_id},
                            core::CorrelationId{"rpc-rename-correlation-" + id},
                            std::nullopt,
                            ProjectSourceMaterializationQueryProvider{query}.current_revision(),
                            core::contracts::RenameFunction{function.key, leaf_name, "user", function_namespace}};
                        const auto committed = context.facade->execute(request);
                        if (!committed)
                            throw RpcError{-32602, committed.error().message};
                        if (committed->status != core::contracts::CommandStatus::completed)
                            throw RpcError{-32001, "Function rename did not complete"};
                        context.function_renames.erase(id);
                        context.refresh_function_snapshot(id);
                        ++context.source_revision;
                        found_symbol = true;
                    }
                    if (!found_symbol) {
                        for (const auto& variable : function.variables) {
                            if (variable.id.value() != id)
                                continue;
                            if (!name_is_cpp_identifier)
                                throw RpcError{-32602, "newName must be a valid C++ identifier for a local variable"};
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
                            break;
                        }
                        if (!found_symbol && function.signature) {
                            for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
                                const auto parameter_id =
                                    function.key.entity.value() + ".parameter." + std::to_string(index);
                                if (parameter_id != id)
                                    continue;
                                if (!name_is_cpp_identifier)
                                    throw RpcError{-32602, "newName must be a valid C++ identifier for a parameter"};
                                const auto duplicate =
                                    std::ranges::any_of(function.signature->parameters,
                                                        [&](const auto& candidate) { return candidate.name == name; });
                                if (duplicate)
                                    throw RpcError{-32602, "A parameter with that name already exists in the function"};
                                const auto owner_function_id = persist_parameter_name(context, id, name);
                                // Parameter spelling now lives in the committed signature rather than an overlay.
                                context.variable_renames.erase(id);
                                {
                                    std::unique_lock symbol_names_lock{context.symbol_names_mutex};
                                    context.parameter_symbol_names.insert_or_assign(id, name);
                                }
                                found_symbol = true;
                                ++context.source_revision;
                                context.refresh_function_snapshot(owner_function_id);
                                context.invalidate_function_source_artifacts(owner_function_id);
                                break;
                            }
                        }
                    }
                }
            }
            if (!found_symbol)
                throw RpcError{-32602, "Unknown generated symbol: " + id};
            span.result("renamed");
        }
        const auto parameter_separator = id.find(".parameter.");
        const auto local_separator = id.find(".local.");
        const auto owner_separator = parameter_separator != std::string::npos ? parameter_separator : local_separator;
        const auto owner_id = owner_separator == std::string::npos ? std::string{} : id.substr(0, owner_separator);
        const bool scoped_variable_rename = operation == "rename" && owner_separator != std::string::npos;

        if (scoped_variable_rename && telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
            const auto query = context.facade ? context.facade->query() : nullptr;
            const auto owner = [&]() -> std::optional<core::FunctionSnapshot> {
                if (!query)
                    return std::nullopt;
                const auto selected = ProjectSourceMaterializationQueryProvider{query}.function_by_identity(owner_id);
                if (!selected || !selected->has_value())
                    return std::nullopt;
                return **selected;
            }();
            if (owner) {
                const auto& function = *owner;
                const auto artifact = context.repository.find_artifact(context.source_artifact_cache_key(function));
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
                                       std::array{telemetry::Field{"recode.function.id", function.key.entity.value()},
                                                  telemetry::Field{"recode.symbol.id", id},
                                                  telemetry::Field{"recode.error.code",
                                                                   std::string{"rename_overlay_unavailable"}}});
                    }
                    telemetry::log(
                        telemetry::Severity::trace, "decompiler", message,
                        std::array{
                            telemetry::Field{"recode.function.id", function.key.entity.value()},
                            telemetry::Field{"recode.function.name", function.name},
                            telemetry::Field{"recode.function.address",
                                             static_cast<std::int64_t>(function.key.entry.offset)},
                            telemetry::Field{"recode.source.path",
                                             function_source_relative_path(
                                                 context, function,
                                                 core::GeneratedSourceEntityRole::definition).generic_string()},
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
                                   std::array{telemetry::Field{"recode.function.id", function.key.entity.value()},
                                              telemetry::Field{"recode.symbol.id", id},
                                              telemetry::Field{"recode.error.code",
                                                               std::string{"final_source_artifact_unavailable"}}});
                }
            }
        }

        if (scoped_variable_rename) {
            const auto query = context.facade ? context.facade->query() : nullptr;
            if (!query)
                throw RpcError{-32001, "The renamed function variable's owner query is unavailable"};
            const auto owner_result = ProjectSourceMaterializationQueryProvider{query}.function_by_identity(owner_id);
            if (!owner_result)
                throw RpcError{-32001, "The renamed function variable's owner could not be refreshed: " +
                                           owner_result.error().message};
            if (!owner_result->has_value())
                throw RpcError{-32001, "The renamed function variable's owner is not present in the project snapshot"};
            const auto& owner = owner_result->value();

            // Parameter and local edits invalidate one generated pair; their persisted event already queued the owner.
            telemetry::Span span{"source.function_mutation.response", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "source"};
            span.attribute("recode.source.mutation.response_scope", "single_function");
            span.attribute("recode.source.mutation.response_file_count", std::int64_t{2});
            ArtifactChangeSet changes;
            changes.invalidated_files = {
                function_source_relative_path(context, owner,
                                              core::GeneratedSourceEntityRole::definition).generic_string(),
                function_source_relative_path(context, owner,
                                              core::GeneratedSourceEntityRole::declaration).generic_string()};
            changes.source_version = context.source_version();
            auto result = changes.to_json().object();
            result.emplace("entityId", id);
            span.result("targeted_files");
            return JsonValue{std::move(result)};
        }

        ArtifactChangeSet changes;
        const auto query = context.facade ? context.facade->query() : nullptr;
        const auto owner = [&]() -> std::optional<core::FunctionSnapshot> {
            if (!query)
                return std::nullopt;
            const auto selected = ProjectSourceMaterializationQueryProvider{query}.function_by_identity(id);
            if (!selected || !selected->has_value())
                return std::nullopt;
            return **selected;
        }();
        if (owner) {
            const auto& function = *owner;
            changes.invalidated_files = {
                function_source_relative_path(context, function,
                                              core::GeneratedSourceEntityRole::definition).generic_string(),
                function_source_relative_path(context, function,
                                              core::GeneratedSourceEntityRole::declaration).generic_string()};
        }
        changes.source_version = context.source_version();
        auto result = changes.to_json().object();
        result.emplace("entityId", id);
        return JsonValue{std::move(result)};
    }

private:
    /// Resolves the indexed owner for one function role before using the count-aware default path fallback.
    [[nodiscard]] static std::filesystem::path function_source_relative_path(
        const SourceMutationContext& context, const core::FunctionSnapshot& function,
        core::GeneratedSourceEntityRole role) {
        const auto extension = role == core::GeneratedSourceEntityRole::declaration ? ".h" : ".cpp";
        // The owner paths are copied before the command so no SQLite read transaction stays open across the write.
        // This avoids both the post-commit projection revision race and shared-cache write blocking in SQLite RAM mode.
        if (context.source_owner_function_id == function.key.entity.value()) {
            const auto& indexed_path = role == core::GeneratedSourceEntityRole::declaration
                                           ? context.source_owner_declaration_path
                                           : context.source_owner_definition_path;
            if (indexed_path)
                return std::filesystem::path{*indexed_path};
        }
        return GeneratedSourceRepository::function_source_relative_path(function, extension,
                                                                         context.functions.size());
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
        constexpr std::size_t maximum_revision_retries{32U};
        const auto retry_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{1};
        for (std::size_t attempt{};; ++attempt) {
            auto live_query = context.facade->query();
            auto query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (!query)
                throw RpcError{-32001, "Local variable assignment lost its project snapshot"};
            const auto current_function = ProjectSourceMaterializationQueryProvider{query}.function_by_identity(
                function.key.entity.value());
            if (!current_function || !current_function->has_value())
                throw RpcError{-32001, "Local variable owner disappeared before its edit could be committed"};

            // Rebase the selected edit on the latest owner snapshot so a concurrent unrelated project commit does
            // not make this replacement command stale or discard another committed variable on the same function.
            std::vector<core::VariableDescription> variables;
            for (const auto& existing : current_function->value().variables)
                if (existing.committed && existing.id != variable.id)
                    variables.push_back(existing);
            variables.push_back(variable);
            const auto revision = ProjectSourceMaterializationQueryProvider{query}.current_revision();
            query.reset();

            const core::contracts::CommandRequest request{
                core::CommandId{"rpc-source-variable-" + std::string{action} + "-" + variable.id.value() + "-" +
                                std::to_string(context.source_version()) + "-" + std::to_string(attempt)},
                core::ProjectId{context.project_id},
                core::CorrelationId{"rpc-source-variable-correlation-" + variable.id.value()},
                std::nullopt,
                revision,
                core::contracts::AssignFunctionVariables{function.key, std::move(variables)}};
            const auto committed = context.facade->execute(request);
            if (committed) {
                if (committed->status != core::contracts::CommandStatus::completed)
                    throw RpcError{-32001, "The committed local-variable edit did not complete"};
                if (attempt != 0U)
                    telemetry::log(
                        telemetry::Severity::debug, "rpc",
                        "Retried local variable assignment after a concurrent project revision change",
                        std::array{telemetry::Field{"recode.source.variable.action", std::string{action}},
                                   telemetry::Field{"recode.rpc.revision_conflict_retry",
                                                    static_cast<std::int64_t>(attempt)}});
                return;
            }
            const auto& error = committed.error();
            if (error.code != core::DiagnosticCode::conflict ||
                error.message.find("Project revision changed before commit") == std::string::npos ||
                attempt >= maximum_revision_retries || std::chrono::steady_clock::now() >= retry_deadline)
                throw RpcError{-32602, error.message};
            std::this_thread::sleep_for(std::chrono::milliseconds{5});
        }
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
        const auto original_function = *function;
        auto signature = function->signature;
        if (!signature) {
            const auto artifact = context.generated_function_artifact(*function);
            if (artifact) {
                signature = artifact->signature;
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
        constexpr std::size_t maximum_revision_retries{32U};
        const auto retry_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{1};
        for (std::size_t attempt{};; ++attempt) {
            auto live_query = context.facade->query();
            auto query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (!query)
                throw RpcError{-32001, "Parameter rename lost its project snapshot"};
            const auto current_function = ProjectSourceMaterializationQueryProvider{query}.function_by_identity(function_id);
            if (!current_function || !current_function->has_value())
                throw RpcError{-32001, "Parameter rename target disappeared before commit: " + function_id};
            if (!mutation_detail::same_optional_signature(current_function->value().signature,
                                                           original_function.signature))
                throw RpcError{-32001, "Function signature changed before this parameter rename could be committed"};
            const auto revision = ProjectSourceMaterializationQueryProvider{query}.current_revision();
            query.reset();
            const core::contracts::CommandRequest request{
                core::CommandId{"rpc-source-parameter-rename-" + std::string{parameter_id} + "-" +
                                std::to_string(context.source_version()) + "-" + std::to_string(attempt)},
                core::ProjectId{context.project_id},
                core::CorrelationId{"rpc-source-parameter-rename-correlation-" + std::string{parameter_id}},
                std::nullopt,
                revision,
                core::contracts::AssignFunctionSignature{original_function.key, *signature}};
            const auto committed = context.facade->execute(request);
            if (committed) {
                if (committed->status != core::contracts::CommandStatus::completed)
                    throw RpcError{-32001, "The committed parameter rename did not complete"};
                break;
            }
            const auto& error = committed.error();
            if (error.code != core::DiagnosticCode::conflict ||
                error.message.find("Project revision changed before commit") == std::string::npos ||
                attempt >= maximum_revision_retries || std::chrono::steady_clock::now() >= retry_deadline)
                throw RpcError{-32602, error.message};
            std::this_thread::sleep_for(std::chrono::milliseconds{5});
        }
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
