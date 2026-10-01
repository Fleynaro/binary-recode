export module recode.runtime.rpc.backend_service;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.runtime.telemetry;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.listing_row;
import recode.runtime.rpc.service.listing;
import recode.runtime.rpc.service.functions;
import recode.runtime.rpc.service.types;
import recode.runtime.rpc.service.analysis;
import recode.runtime.rpc.service.project;
import recode.runtime.rpc.service.source.type_rendering;
import recode.runtime.rpc.service.source.artifact_change_set;
import recode.runtime.rpc.service.source.generated_global_symbol;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.mapping;
import recode.runtime.rpc.service.source.tree;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.high_pcode_simplifier;
import analyzer;
import std;

export namespace recode::runtime::rpc {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace api = recode::runtime::api;
namespace project = recode::runtime::project;
namespace telemetry = recode::runtime::telemetry;
namespace source = recode::runtime::rpc::service::source;
using recode::runtime::rpc::service::AnalysisRpcService;
using recode::runtime::rpc::service::FunctionRpcContext;
using recode::runtime::rpc::service::FunctionRpcService;
using recode::runtime::rpc::service::listing_row_address;
using recode::runtime::rpc::service::ListingRow;
using recode::runtime::rpc::service::ListingRpcContext;
using recode::runtime::rpc::service::ListingRpcService;
using recode::runtime::rpc::service::ProjectRpcContext;
using recode::runtime::rpc::service::ProjectRpcService;
using recode::runtime::rpc::service::ProjectStatusSnapshot;
using recode::runtime::rpc::service::TypeRpcContext;
using recode::runtime::rpc::service::TypeRpcService;
using recode::runtime::rpc::service::WorkspaceSnapshot;
using recode::runtime::rpc::service::source::ArtifactChangeSet;
using recode::runtime::rpc::service::source::GeneratedFunctionArtifact;
using recode::runtime::rpc::service::source::GeneratedGlobalSymbol;
using recode::runtime::rpc::service::source::GeneratedSourceRepository;
using recode::runtime::rpc::service::source::TypeRendering;

/// Adapts the native project facade and canonical projection to the frontend
/// RPC DTOs. Presentation indexes and marker state stay process-local, while
/// analytical rows always originate from the native query view. Separate
/// lifecycle, canonical-query, listing-presentation, and source-presentation
/// state bundles make those ownership boundaries explicit; the request mutex
/// serializes access to every bundle and the debugger registry.
class BackendService final {
public:
    /// Starts one process-wide runtime core and selects parent-managed or private-worker debugger ownership.
    explicit BackendService(DebuggerSessionHosting debugger_hosting = DebuggerSessionHosting::managed_workers)
        : runtime_(std::make_shared<project::RuntimeCore>()), debug_sessions_(debugger_hosting) {}

    /// Closes the active project before the runtime worker pool is destroyed.
    ~BackendService() {
        debug_sessions_.shutdown();
        close_project();
    }

    /// Routes asynchronous core debug events to the shared stdio notification transport.
    void set_debug_event_publisher(DebugSessionRegistry::EventPublisher publisher) {
        debug_sessions_.set_event_publisher(std::move(publisher));
    }

    /// Stops all core debugger threads while the RPC notification transport is still alive.
    void shutdown_debugger() noexcept {
        debug_sessions_.shutdown();
    }

    /// Dispatches one validated method under the lock that protects all service state and returns its JSON result.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        std::unique_lock lock{mutex_, std::defer_lock};
        {
            telemetry::Span lock_wait_span{"rpc.backend.lock_wait", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "rpc"};
            lock_wait_span.attribute("rpc.method", method.substr(0, 128U));
            const auto wait_started = std::chrono::steady_clock::now();
            try {
                lock.lock();
            } catch (...) {
                lock_wait_span.fail("Backend RPC dispatch lock could not be acquired");
                throw;
            }
            const auto waited = std::chrono::steady_clock::now() - wait_started;
            lock_wait_span.attribute(
                "recode.backend.dispatch.lock_wait_ms",
                static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(waited).count()));
            lock_wait_span.result("acquired");
        }
        if (method.starts_with("debug/")) {
            auto result = debug_sessions_.handle(method, params);
            if (method == "debug/launch" || method == "debug/attach") {
                const auto session_id = result.at("session").at("sessionId").string();
                sync_listing_breakpoints_for_session(session_id);
            }
            return result;
        }
        if (method == "workspace/load")
            return ProjectRpcService::workspace_load(project_rpc_context().current_workspace());
        if (method == "workspace/initialize")
            return ProjectRpcService::workspace_initialize(params, project_rpc_context());
        if (method == "project/status")
            return ProjectRpcService::status(project_rpc_context().current_project());
        if (method == "project/create")
            return ProjectRpcService::create(params, project_rpc_context());
        if (method == "project/close")
            return ProjectRpcService::close(project_rpc_context());
        if (method == "analysis/catalog")
            return AnalysisRpcService::catalog();
        if (method == "analysis/start")
            return analysis_start(params);
        if (method == "function/get")
            return function_rpc_service().function_get(params);
        if (method == "function/prototype/search")
            return function_rpc_service().function_prototype_search(params);
        if (method == "function/prototype/set")
            return function_rpc_service().function_prototype_set(params);
        if (method == "function/resolveAddress")
            return function_rpc_service().function_resolve_address(params);
        if (method == "cfg/get")
            return function_rpc_service().cfg_get(params);
        if (method == "highPcode/get")
            return function_rpc_service().high_pcode_get(params);
        if (method == "instructions/get")
            return function_rpc_service().instructions_get(params);
        if (method == "decompiler/get")
            return function_rpc_service().decompiler_get(params);
        if (method == "instruction/delete")
            return function_rpc_service().instruction_delete(params);
        if (method == "listing/info")
            return listing_rpc_service().listing_info(params);
        if (method == "listing/range")
            return listing_rpc_service().listing_range(params);
        if (method == "listing/resolvePosition")
            return listing_rpc_service().listing_resolve_position(params);
        if (method == "listing/edges")
            return listing_rpc_service().listing_edges(params);
        if (method == "listing/bookmarks")
            return listing_rpc_service().listing_bookmarks();
        if (method == "listing/bookmark/create")
            return listing_rpc_service().bookmark_create(params);
        if (method == "listing/bookmark/update")
            return listing_rpc_service().bookmark_update(params);
        if (method == "listing/bookmark/delete")
            return listing_rpc_service().bookmark_delete(params);
        if (method == "listing/breakpoints")
            return listing_rpc_service().listing_breakpoints();
        if (method == "listing/breakpoint/set")
            return listing_rpc_service().breakpoint_set(params);
        if (method == "listing/settings/get")
            return listing_rpc_service().settings_get();
        if (method == "listing/settings/set")
            return listing_rpc_service().settings_set(params);
        if (method == "source/tree")
            return source_tree();
        if (method == "source/map")
            return source_map(params);
        if (method == "source/resolveAddress")
            return source_resolve_address(params);
        if (method == "source/resolveSymbol")
            return source_resolve_symbol(params);
        if (method == "source/renameSymbol")
            return source_mutation(params, "rename");
        if (method == "source/setSymbolType")
            return source_mutation(params, "type");
        if (method == "source/setEnumValue")
            return source_mutation(params, "value");
        if (method == "source/setBitFieldSize")
            return source_mutation(params, "bit-size");
        if (method == "source/setComment")
            return source_mutation(params, "comment");
        if (method == "source/refreshEntity")
            return source_mutation(params, "refresh");
        if (method == "types/get")
            return type_rpc_service().types_get();
        if (method == "type/get")
            return type_rpc_service().type_get(params);
        if (method == "type/create")
            return type_rpc_service().type_create(params);
        if (method == "type/update")
            return type_rpc_service().type_update(params);
        if (method == "type/delete")
            return type_rpc_service().type_delete(params);
        if (method == "type/file/list")
            return type_rpc_service().type_file_list(params);
        if (method == "type/file/create")
            return type_rpc_service().type_file_create(params);
        if (method == "type/file/update")
            return type_rpc_service().type_file_update(params);
        if (method == "type/file/delete")
            return type_rpc_service().type_file_delete(params);
        if (method == "type/impact")
            return type_rpc_service().type_impact(params);
        if (method == "search/global")
            return search_global(params);
        if (method == "search/delete")
            return search_delete(params);
        if (method == "function/dependencies")
            return function_rpc_service().function_dependencies(params);
        if (method == "symbol/references")
            return symbol_references(params);
        throw RpcError{-32601, "Unknown method: " + std::string(method)};
    }

private:
    static constexpr std::size_t instruction_pcode_cache_limit = 4096U;

    /// Converts a required JSON string member to a validated value.
    [[nodiscard]] static std::string required_string(const JsonValue& object, std::string_view key) {
        const auto* value = object.find(key);
        if (value == nullptr || !value->is_string() || value->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return value->string();
    }

    /// Returns a required object member and rejects non-object parameter bags.
    [[nodiscard]] static const JsonValue& required_object(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_object())
            throw RpcError{-32602, "Missing or invalid object parameter: " + std::string(key)};
        return *member;
    }

    /// Converts a user-supplied filesystem path to an absolute normalized wire path.
    [[nodiscard]] static std::string absolute_path(std::string value, std::string_view key) {
        std::error_code error;
        const auto normalized = std::filesystem::absolute(std::filesystem::path(std::move(value)), error);
        if (error)
            throw RpcError{-32602, "Unable to normalize " + std::string(key) + ": " + error.message()};
        return normalized.lexically_normal().generic_string();
    }

    /// Formats a canonical address string accepted by the TypeScript client.
    [[nodiscard]] static std::string address_string(const core::Address& address) {
        std::ostringstream output;
        output << "0x" << std::hex << std::uppercase << address.offset;
        return output.str();
    }

    /// Formats a provenance offset using the same canonical wire spelling as
    /// projected instruction addresses.
    [[nodiscard]] static std::string address_string(std::uint64_t offset) {
        std::ostringstream output;
        output << "0x" << std::hex << std::uppercase << offset;
        return output.str();
    }

    /// Builds a stable rename identity for one address-backed global variable.
    [[nodiscard]] static std::string global_symbol_id(std::string_view space, std::uint64_t offset) {
        return "global." + std::string(space) + "." + address_string(offset);
    }

    /// Reads the latest durable entity timestamp, using zero for legacy or non-projected entities.
    [[nodiscard]] std::uint64_t entity_last_modified(std::string_view id) const {
        if (!project_state_.facade)
            return 0;
        return project_state_.facade->query()->last_modified_at(id).value_or(0);
    }

    /// Returns the directly called projected functions in deterministic source
    /// order.  Native flow targets are used instead of display names so calls
    /// to renamed functions still include the correct stable header.
    [[nodiscard]] std::vector<const core::FunctionSnapshot*>
    called_functions(const core::FunctionSnapshot& function) const {
        const auto function_index = query_state_.function_index_by_entry.find(function.key.entry);
        if (function_index == query_state_.function_index_by_entry.end())
            return {};
        std::set<std::size_t> callee_indices;
        for (const auto instruction_index : query_state_.function_instruction_indices[function_index->second]) {
            const auto& instruction = query_state_.instructions[instruction_index];
            const auto is_call = instruction.flow.kind == core::FlowKind::call ||
                                 instruction.flow.kind == core::FlowKind::conditional_call ||
                                 instruction.flow.kind == core::FlowKind::indirect_call ||
                                 instruction.flow.kind == core::FlowKind::branch ||
                                 instruction.flow.kind == core::FlowKind::conditional_branch;
            if (!is_call || !instruction.flow.target)
                continue;
            const auto callee = query_state_.function_index_by_entry.find(*instruction.flow.target);
            if (callee != query_state_.function_index_by_entry.end() &&
                query_state_.functions[callee->second].key.entity != function.key.entity)
                callee_indices.insert(callee->second);
        }
        std::vector<const core::FunctionSnapshot*> result;
        result.reserve(callee_indices.size());
        for (const auto index : callee_indices)
            result.push_back(&query_state_.functions[index]);
        std::ranges::sort(result, [](const auto* left, const auto* right) {
            return GeneratedSourceRepository::function_source_name(*left) <
                   GeneratedSourceRepository::function_source_name(*right);
        });
        return result;
    }

    /// Parses a hexadecimal or decimal frontend address into the RAM space.
    [[nodiscard]] static core::Address parse_address(std::string_view value) {
        auto text = std::string(value);
        const auto separator = text.find(":0x");
        if (separator != std::string::npos)
            text = text.substr(separator + 1U);
        std::uint64_t result{};
        const int base = text.starts_with("0x") || text.starts_with("0X") ? 16 : 10;
        const auto begin = text.data() + (base == 16 ? 2 : 0);
        const auto [end, error] = std::from_chars(begin, text.data() + text.size(), result, base);
        if (error != std::errc{} || end != text.data() + text.size())
            throw RpcError{-32602, "Invalid address: " + std::string(value)};
        return core::Address{core::AddressSpaceId{"ram"}, result};
    }

    /// Serializes raw bytes as lowercase hexadecimal for instruction DTOs.
    [[nodiscard]] static std::string bytes_string(std::span<const std::uint8_t> bytes) {
        std::string result;
        constexpr std::string_view digits = "0123456789ABCDEF";
        result.reserve(bytes.empty() ? 0U : bytes.size() * 3U - 1U);
        for (std::size_t index = 0; index < bytes.size(); ++index) {
            if (index != 0)
                result.push_back(' ');
            const auto byte = bytes[index];
            result.push_back(digits[byte >> 4U]);
            result.push_back(digits[byte & 0x0fU]);
        }
        return result;
    }

    /// Returns the decoded operand text, falling back to the native assembly
    /// string when the decoder has not populated operand records separately.
    [[nodiscard]] static std::string instruction_operands(const core::Instruction& instruction) {
        std::string operands;
        for (const auto& operand : instruction.operands) {
            if (operand.text.empty())
                continue;
            if (!operands.empty())
                operands += ", ";
            operands += operand.text;
        }
        if (!operands.empty() || instruction.assembly.empty())
            return operands;
        const auto assembly_start = instruction.assembly.find_first_not_of(" \t");
        if (assembly_start == std::string::npos)
            return {};
        const auto assembly = instruction.assembly.substr(assembly_start);
        const auto separator = assembly.find_first_of(" \t");
        if (separator != std::string::npos && assembly.substr(0, separator).size() == instruction.mnemonic.size() &&
            std::ranges::equal(
                assembly.substr(0, separator), instruction.mnemonic,
                [](unsigned char left, unsigned char right) { return std::toupper(left) == std::toupper(right); }))
            return assembly.substr(assembly.find_first_not_of(" \t", separator));
        return assembly;
    }

    /// Returns the largest inclusive range endpoint in a function body.
    [[nodiscard]] static core::Address function_end(const core::FunctionSnapshot& function) {
        if (function.body.ranges().empty())
            return function.key.entry;
        return function.body.ranges().back().end;
    }

    /// Returns the active image identifier, or the stable empty-workspace ID.
    [[nodiscard]] const std::string& image_id() const noexcept {
        return query_state_.image_id;
    }

    /// Converts one native function snapshot into a frontend summary.
    [[nodiscard]] JsonValue function_summary(const core::FunctionSnapshot& function) const {
        return object({
            {"id", function.key.entity.value()},
            {"name", function.name.empty() ? function.key.entity.value() : function.name},
            {"entry", address_string(function.key.entry)},
            {"end", address_string(function_end(function))},
            {"imageId", query_state_.image_id},
            {"callingConvention", function.signature ? function.signature->calling_convention.name : "unknown"},
            {"parameterCount",
             static_cast<std::int64_t>(function.signature ? function.signature->parameters.size() : 0U)},
            {"blockCount", static_cast<std::int64_t>(function.blocks.size())},
        });
    }

    /// Converts one native function into metadata used by source, listing, and prototype editing views.
    /// @param function Canonical function snapshot to describe.
    /// @return JSON metadata whose parameter names include active process-local rename overlays.
    [[nodiscard]] JsonValue function_metadata(const core::FunctionSnapshot& function) const {
        auto result = function_summary(function).object();
        auto signature = function.signature;
        if (!signature && project_state_.facade) {
            const auto decompiled = project_state_.facade->decompile(function.key).get();
            if (decompiled && !decompiled->c_source.empty())
                signature = function_signature_for_source(function, decompiled->c_source);
        }
        // Keep metadata reads consistent with source and source-map views for process-local parameter renames.
        if (signature)
            for (std::size_t index = 0; index < signature->parameters.size(); ++index) {
                const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                if (const auto rename = source_state_.variable_renames.find(parameter_id);
                    rename != source_state_.variable_renames.end())
                    signature->parameters[index].name = rename->second.second;
            }
        result.emplace("signature", signature ? function_signature_text(function.name, *signature) : function.name);
        result.emplace("returnType", signature ? type_name_for_id(signature->return_type.value()) : "unknown");
        result.emplace("namespace", function.namespace_name);
        JsonValue::Array parameters;
        if (signature) {
            result["callingConvention"] = signature->calling_convention.name;
            result["parameterCount"] = static_cast<std::int64_t>(signature->parameters.size());
            for (std::size_t index = 0; index < signature->parameters.size(); ++index) {
                const auto& parameter = signature->parameters[index];
                parameters.push_back(
                    object({{"id", function.key.entity.value() + ".parameter." + std::to_string(index)},
                            {"name", parameter.name},
                            {"typeId", parameter.type.value()},
                            {"displayType", type_name_for_id(parameter.type.value())}}));
            }
            result.emplace("prototype", function_prototype_value(*signature));
        }
        result.emplace("parameters", std::move(parameters));
        JsonValue::Array locals;
        for (const auto& variable : function.variables)
            locals.push_back(object({{"id", variable.id.value()},
                                     {"name", variable.name},
                                     {"typeId", variable.type.value()},
                                     {"displayType", type_name_for_id(variable.type.value())}}));
        result.emplace("locals", std::move(locals));
        return JsonValue{std::move(result)};
    }

    /// Converts the canonical core signature into the shared type/function editor payload.
    [[nodiscard]] JsonValue function_prototype_value(const core::FunctionSignature& signature) const {
        JsonValue::Array parameters;
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            const auto& parameter = signature.parameters[index];
            const auto parameter_id = parameter.id.empty() ? "parameter." + std::to_string(index) : parameter.id;
            auto value = object({{"id", parameter_id},
                                 {"name", parameter.name},
                                 {"typeId", parameter.type.value()},
                                 {"displayType", type_name_for_id(parameter.type.value())},
                                 {"ordinal", static_cast<std::int64_t>(parameter.ordinal)},
                                 {"comment", parameter.comment}});
            if (parameter.storage.size() == 1) {
                const auto& storage = parameter.storage.front();
                const auto space = std::string(storage.space.name());
                const auto kind = space == "register" ? "register"
                                  : space == "stack"  ? "stack"
                                  : space == "ram"    ? "memory"
                                                      : "";
                if (kind[0] != '\0') {
                    const auto token = pcode_storage_token(storage);
                    value.object().emplace("storage", object({{"name", token}, {"kind", kind}, {"value", token}}));
                }
            }
            parameters.push_back(std::move(value));
        }
        return object(
            {{"returnTypeId", signature.return_type.value()},
             {"returnTypeName", type_name_for_id(signature.return_type.value())},
             {"parameters", std::move(parameters)},
             {"comment", signature.comment},
             {"callingConvention",
              signature.calling_convention.name.empty() ? std::string{"unknown"} : signature.calling_convention.name},
             {"compilerSpecId", signature.calling_convention.compiler_spec_id},
             {"varargs", signature.variadic},
             {"noReturn", signature.no_return},
             {"inline", signature.inline_hint},
             {"thisCall", signature.this_call}});
    }

    /// Produces a stable declaration string for listing metadata from the canonical signature.
    [[nodiscard]] std::string function_signature_text(std::string_view name,
                                                      const core::FunctionSignature& signature) const {
        std::string text = source_type_spelling_for_id(signature.return_type.value()) + " " + std::string{name} + "(";
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            if (index != 0)
                text += ", ";
            const auto& parameter = signature.parameters[index];
            text += source_type_spelling_for_id(parameter.type.value()) + " " + parameter.name;
        }
        if (signature.variadic) {
            if (!signature.parameters.empty())
                text += ", ";
            text += "...";
        }
        if (signature.parameters.empty() && !signature.variadic)
            text += "void";
        text += ")";
        return text;
    }

    /// Converts one persisted native p-code operation into its interactive listing DTO.
    [[nodiscard]] JsonValue pcode_operation(const core::PcodeOp& operation, std::string_view address,
                                            std::size_t sequence_index) const {
        JsonValue::Array varnodes;
        std::set<std::string> seen_tokens;
        std::map<std::tuple<std::string, std::uint64_t, std::uint32_t>, std::string> token_cache;
        const auto token_for = [this, &token_cache](const core::StorageLocation& location) -> const std::string& {
            const auto key = std::tuple{std::string(location.space.name()), location.offset, location.size};
            const auto [entry, inserted] = token_cache.try_emplace(key);
            if (inserted)
                entry->second = pcode_storage_token(location);
            return entry->second;
        };
        const bool memory_operation =
            operation.memory_space.has_value() && operation.inputs.size() >= 2 &&
            (operation.opcode == core::PcodeOpcode::load || operation.opcode == core::PcodeOpcode::store);
        const auto first_visible_input = memory_operation ? std::size_t{1} : std::size_t{0};
        const auto append_varnode = [&](const core::StorageLocation& location) {
            const auto& token = token_for(location);
            if (!seen_tokens.insert(token).second)
                return;
            const auto space = std::string(location.space.name());
            const auto kind = space == "register" ? "register"
                              : space == "unique" ? "unique"
                              : space == "const"  ? "constant"
                              : space == "ram"    ? "memory"
                              : space == "stack"  ? "stack"
                                                  : "other";
            varnodes.push_back(object({{"token", token},
                                       {"kind", kind},
                                       {"space", space},
                                       {"offset", address_string(location.offset)},
                                       {"size", static_cast<std::int64_t>(location.size)}}));
        };
        if (operation.output)
            append_varnode(*operation.output);
        for (std::size_t index = first_visible_input; index < operation.inputs.size(); ++index)
            append_varnode(operation.inputs[index]);

        std::string text;
        if (operation.output)
            text = token_for(*operation.output) + " = ";
        const bool indirect_call = operation.opcode == core::PcodeOpcode::call_ind && !operation.inputs.empty();
        text += indirect_call ? "CALL" : std::string(core::pcode_opcode_name(operation.opcode));
        if (indirect_call) {
            const auto& target = operation.inputs.front();
            const auto target_space = std::string(target.space.name());
            text += target_space == "const" || target_space == "ram" ? " *[ram]" : " *";
            text += token_for(target);
            for (std::size_t index = 1; index < operation.inputs.size(); ++index) {
                text += ", ";
                text += token_for(operation.inputs[index]);
            }
        } else if (memory_operation) {
            text += " ";
            text += operation.memory_space->name();
            text += "[";
            text += token_for(operation.inputs[1]);
            text += "]";
            for (std::size_t index = 2; index < operation.inputs.size(); ++index) {
                text += ", ";
                text += token_for(operation.inputs[index]);
            }
        } else {
            for (const auto& input : operation.inputs) {
                text += " ";
                text += token_for(input);
            }
        }
        return object({
            {"id", "pcode." + std::string(address) + "." + std::to_string(sequence_index)},
            {"text", std::move(text)},
            {"registers", JsonValue::Array{}},
            {"varnodes", std::move(varnodes)},
        });
    }

    /// Formats a storage location with Ghidra-style register, temporary, constant, and memory symbols.
    [[nodiscard]] std::string pcode_storage_token(const core::StorageLocation& location) const {
        const auto space = std::string(location.space.name());
        const auto hexadecimal_offset = std::format("0x{:x}", location.offset);
        if (space == "register") {
            if (project_state_.facade) {
                const auto name = project_state_.facade->register_name(space, location.offset, location.size);
                if (!name.empty())
                    return name;
            }
            return std::format("register[{}:{}]", hexadecimal_offset, location.size);
        }
        if (space == "unique")
            return std::format("$U{:x}:{}", location.offset, location.size);
        if (space == "const") {
            const auto value = location.offset <= 9 ? std::to_string(location.offset) : hexadecimal_offset;
            return std::format("{}:{}", value, location.size);
        }
        if (space == "ram")
            return std::format("ram[{}]:{}", hexadecimal_offset, location.size);
        return std::format("{}[{}]:{}", space, hexadecimal_offset, location.size);
    }

    /// Returns the default processor context shared with the project's x86 decode path.
    [[nodiscard]] core::ProcessorContext instruction_processor_context() const {
        if (project_state_.descriptor.architecture.find("64") != std::string::npos ||
            project_state_.descriptor.architecture.find("x64") != std::string::npos)
            return core::ProcessorContext{{{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}}};
        return core::ProcessorContext{{{"addrsize", 1}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 0}}};
    }

    /// Returns one instruction's stored or lazily decoded p-code from the bounded FIFO project cache.
    [[nodiscard]] JsonValue::Array instruction_pcode(const core::Instruction& instruction) const {
        const auto key = address_string(instruction.key.address);
        if (const auto cached = query_state_.instruction_pcode_cache.find(key);
            cached != query_state_.instruction_pcode_cache.end())
            return cached->second;

        JsonValue::Array result;
        const auto append_operations = [&](const auto& operations) {
            for (std::size_t index = 0; index < operations.size(); ++index)
                result.push_back(pcode_operation(operations[index], key, index));
        };
        if (!instruction.pcode.operations.empty()) {
            append_operations(instruction.pcode.operations);
        } else if (project_state_.facade && !instruction.bytes.empty()) {
            const core::contracts::DecodeRequest request{instruction.key.address, instruction.bytes,
                                                         instruction_processor_context()};
            const auto decoded = project_state_.facade->decode_instruction(request);
            if (decoded) {
                append_operations(decoded->pcode);
            } else {
                telemetry::log(
                    telemetry::Severity::warning, "listing", "Instruction p-code could not be decoded",
                    std::array{telemetry::Field{"recode.error.code", std::string{"instruction_decode_failed"}}});
            }
        }

        if (query_state_.instruction_pcode_cache.size() >= instruction_pcode_cache_limit) {
            query_state_.instruction_pcode_cache.erase(query_state_.instruction_pcode_cache_order.front());
            query_state_.instruction_pcode_cache_order.pop_front();
        }
        query_state_.instruction_pcode_cache_order.push_back(key);
        query_state_.instruction_pcode_cache.emplace(key, result);
        return result;
    }

    /// Returns the stable JSON identity for one native SSA Varnode snapshot.
    [[nodiscard]] static std::string high_pcode_value_id(std::uint32_t create_index) {
        return "vn." + std::to_string(create_index);
    }

    /// Returns the stable JSON identity for one native SSA operation snapshot.
    [[nodiscard]] static std::string high_pcode_operation_id(std::uint64_t sequence) {
        return "op." + std::to_string(sequence);
    }

    /// Maps native operation names to the closed category vocabulary used by the
    /// frontend filters and visual styling.
    [[nodiscard]] static std::string high_pcode_operation_category(std::string_view opcode) {
        if (opcode == "MULTIEQUAL")
            return "merge";
        if (opcode == "CALL" || opcode == "CALLIND" || opcode == "CALLOTHER")
            return "call";
        if (opcode == "BRANCH" || opcode == "CBRANCH" || opcode == "BRANCHIND" || opcode == "RETURN")
            return "branch";
        if (opcode == "LOAD" || opcode == "STORE")
            return "memory";
        if (opcode.starts_with("INT_") || opcode.starts_with("FLOAT_"))
            return "arithmetic";
        if (opcode.starts_with("BOOL_") || opcode == "INT_EQUAL" || opcode == "INT_NOTEQUAL")
            return "comparison";
        if (opcode == "COPY" || opcode == "CAST" || opcode == "SUBPIECE" || opcode == "PIECE" || opcode == "ZEXT" ||
            opcode == "SEXT")
            return "cast";
        return "other";
    }

    /// Converts a native storage snapshot into a semantic High P-Code value kind.
    [[nodiscard]] static std::string high_pcode_value_kind(const core::DecompilationVarnodeProvenance& varnode) {
        if (varnode.space == "const")
            return "constant";
        if (varnode.space == "stack")
            return "stack";
        if (varnode.space == "register")
            return varnode.defining_op ? "register" : (varnode.high_variable_name.empty() ? "register" : "parameter");
        if (varnode.space == "ram")
            return varnode.defining_op ? "memory" : (varnode.high_variable_name.empty() ? "memory" : "parameter");
        if (varnode.space == "unique")
            return "temporary";
        return "unknown";
    }

    /// Produces a readable SSA value label while retaining storage provenance.
    [[nodiscard]] static std::string high_pcode_value_label(const core::DecompilationVarnodeProvenance& varnode) {
        if (varnode.space == "const")
            return address_string(varnode.offset);
        if (!varnode.high_variable_name.empty()) {
            if (varnode.defining_op)
                return varnode.high_variable_name + "_" + std::to_string(varnode.create_index);
            return varnode.high_variable_name;
        }
        if (varnode.space == "register") {
            static constexpr std::array<std::pair<std::uint64_t, std::string_view>, 8> names{{{0x00, "RAX"},
                                                                                              {0x08, "RCX"},
                                                                                              {0x10, "RDX"},
                                                                                              {0x18, "RBX"},
                                                                                              {0x20, "RSP"},
                                                                                              {0x28, "RBP"},
                                                                                              {0x30, "RSI"},
                                                                                              {0x38, "RDI"}}};
            if (const auto register_name =
                    std::ranges::find_if(names, [&](const auto& entry) { return entry.first == varnode.offset; });
                register_name != names.end())
                return std::string(register_name->second);
            return "reg_0x" + address_string(varnode.offset).substr(2);
        }
        if (varnode.space == "stack")
            return "stack_" + address_string(varnode.offset);
        if (varnode.space == "ram")
            return "mem[" + address_string(varnode.offset) + "]";
        if (varnode.space == "unique")
            return "tmp_" + std::to_string(varnode.create_index);
        return varnode.space + ":" + address_string(varnode.offset);
    }

    /// Converts one instruction snapshot into the shared instruction DTO.
    [[nodiscard]] JsonValue instruction_value(const core::Instruction& instruction,
                                              const core::FunctionSnapshot* owner = nullptr) const {
        auto pcode = instruction_pcode(instruction);
        const core::BasicBlock* owning_block = nullptr;
        if (owner != nullptr)
            for (const auto& block : owner->blocks) {
                const bool lists_instruction =
                    std::ranges::find(block.instruction_starts, instruction.key.address.offset) !=
                    block.instruction_starts.end();
                const bool covers_instruction = block.ranges.contains(instruction.key.address);
                if (lists_instruction || covers_instruction) {
                    owning_block = &block;
                    break;
                }
            }
        return object({
            {"address", address_string(instruction.key.address)},
            {"bytes", bytes_string(instruction.bytes.view())},
            {"mnemonic", instruction.mnemonic},
            {"operands", instruction_operands(instruction)},
            {"blockId", owning_block == nullptr ? "block.unknown" : owning_block->id.value()},
            {"isBlockEntry", owning_block != nullptr &&
                                 (!owning_block->instruction_starts.empty()
                                      ? owning_block->instruction_starts.front() == instruction.key.address.offset
                                      : !owning_block->ranges.empty() &&
                                            owning_block->ranges.ranges().front().start == instruction.key.address)},
            {"isDeleted", false},
            {"pcode", std::move(pcode)},
        });
    }

    /// Converts one native function into a listing function metadata object.
    [[nodiscard]] JsonValue listing_function(const core::FunctionSnapshot& function) const {
        return object({
            {"functionId", function.key.entity.value()},
            {"name", function.name},
            {"signature",
             function.signature ? function_signature_text(function.name, *function.signature) : function.name},
            {"callingConvention", function.signature ? function.signature->calling_convention.name : "unknown"},
            {"returnType", function.signature ? type_name_for_id(function.signature->return_type.value()) : "unknown"},
            {"xrefs", JsonValue::Array{}},
            {"parameters", JsonValue::Array{}},
            {"locals", JsonValue::Array{}},
        });
    }

    /// Refreshes indexed views from the canonical projection and optionally preserves unaffected source artifacts.
    /// @param preserve_source_artifacts Keeps cached generated source for entities outside a scoped overlay mutation.
    void refresh_model(bool preserve_source_artifacts = false) {
        query_state_.instructions.clear();
        query_state_.function_index_by_entry.clear();
        query_state_.instruction_index_by_address.clear();
        query_state_.function_instruction_indices.clear();
        query_state_.instruction_pcode_cache.clear();
        query_state_.instruction_pcode_cache_order.clear();
        query_state_.functions.clear();
        query_state_.symbols.clear();
        query_state_.listing_rows.clear();
        query_state_.instruction_positions.clear();
        if (!project_state_.facade)
            return;
        const auto query = project_state_.facade->query();
        if (!query)
            return;
        query_state_.functions = query->functions();
        for (auto& function : query_state_.functions) {
            if (const auto rename = source_state_.function_renames.find(function.key.entity.value());
                rename != source_state_.function_renames.end())
                function.name = rename->second.second;
            if (function.signature)
                for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
                    const auto id = function.key.entity.value() + ".parameter." + std::to_string(index);
                    if (const auto rename = source_state_.variable_renames.find(id);
                        rename != source_state_.variable_renames.end())
                        function.signature->parameters[index].name = rename->second.second;
                }
            for (auto& variable : function.variables)
                if (const auto rename = source_state_.variable_renames.find(variable.id.value());
                    rename != source_state_.variable_renames.end())
                    variable.name = rename->second.second;
        }
        query_state_.instructions = query->instructions();
        query_state_.symbols = query->symbols();
        std::ranges::sort(query_state_.functions,
                          [](const auto& left, const auto& right) { return left.key.entry < right.key.entry; });
        std::ranges::sort(query_state_.instructions,
                          [](const auto& left, const auto& right) { return left.key.address < right.key.address; });
        // Older persisted function events did not contain CFG fields, so recover their views from canonical flow facts.
        for (auto& function : query_state_.functions)
            if (function.blocks.empty())
                function.blocks = core::build_basic_blocks(function, query_state_.instructions);
        query_state_.function_instruction_indices.resize(query_state_.functions.size());
        for (std::size_t function_index = 0; function_index < query_state_.functions.size(); ++function_index) {
            const auto& function = query_state_.functions[function_index];
            query_state_.function_index_by_entry.emplace(function.key.entry, function_index);
            auto& owned_instructions = query_state_.function_instruction_indices[function_index];
            for (const auto& range : function.body.ranges()) {
                auto instruction = std::ranges::lower_bound(query_state_.instructions, range.start, {},
                                                            [](const auto& value) { return value.key.address; });
                while (instruction != query_state_.instructions.end() &&
                       instruction->key.address.space == range.start.space &&
                       instruction->key.address.offset <= range.end.offset) {
                    owned_instructions.push_back(
                        static_cast<std::size_t>(instruction - query_state_.instructions.begin()));
                    ++instruction;
                }
            }
        }
        for (std::size_t index = 0; index < query_state_.instructions.size(); ++index)
            query_state_.instruction_index_by_address.try_emplace(query_state_.instructions[index].key.address, index);
        if (!preserve_source_artifacts)
            source_state_.repository.clear_artifacts();
        source_state_.repository.clear_generated_global_symbols();
        std::size_t next_function = 0;
        for (std::size_t instruction_index = 0; instruction_index < query_state_.instructions.size();
             ++instruction_index) {
            const auto& instruction = query_state_.instructions[instruction_index];
            while (next_function < query_state_.functions.size() &&
                   query_state_.functions[next_function].key.entry.offset <= instruction.key.address.offset) {
                query_state_.listing_rows.push_back(ListingRow{true, instruction_index, next_function});
                ++next_function;
            }
            query_state_.listing_rows.push_back(ListingRow{false, instruction_index, 0});
        }
        while (next_function < query_state_.functions.size()) {
            query_state_.listing_rows.push_back(ListingRow{true, query_state_.instructions.size(), next_function});
            ++next_function;
        }
        for (std::size_t symbol_index = 0; symbol_index < query_state_.symbols.size(); ++symbol_index) {
            const auto& symbol = query_state_.symbols[symbol_index];
            if (!symbol.address)
                continue;
            const auto covered = std::ranges::any_of(query_state_.instructions, [&](const auto& instruction) {
                const auto start = instruction.key.address.offset;
                const auto end = start + std::max<std::uint64_t>(instruction.length, 1U);
                return instruction.key.address.space == symbol.address->space && symbol.address->offset >= start &&
                       symbol.address->offset < end;
            });
            if (!covered)
                query_state_.listing_rows.push_back(
                    ListingRow{false, query_state_.instructions.size(), 0, true, symbol_index});
        }
        // The frontend scrolls by this logical stream, so every row must share one address order.
        // Headers remain immediately before their entry instruction at equal addresses.
        std::ranges::stable_sort(query_state_.listing_rows, [&](const auto& left, const auto& right) {
            const auto left_address =
                listing_row_address(left, query_state_.functions, query_state_.instructions, query_state_.symbols);
            const auto right_address =
                listing_row_address(right, query_state_.functions, query_state_.instructions, query_state_.symbols);
            if (left_address != right_address)
                return left_address < right_address;
            if (left.function_header != right.function_header)
                return left.function_header;
            return left.data_row < right.data_row;
        });
        query_state_.instruction_positions.assign(query_state_.instructions.size(), query_state_.listing_rows.size());
        for (std::size_t position = 0; position < query_state_.listing_rows.size(); ++position) {
            const auto& row = query_state_.listing_rows[position];
            if (!row.function_header && !row.data_row &&
                row.instruction_index < query_state_.instruction_positions.size())
                query_state_.instruction_positions[row.instruction_index] = position;
        }
        if (!query_state_.instructions.empty()) {
            query_state_.image_id = "image." + project_state_.descriptor.id;
            listing_state_.listing_version = query->current_revision().value;
        }
    }

    /// Evicts generated source for one function after a parameter or local name overlay changes.
    /// @param function_id Stable ID of the function whose source artifact must be regenerated.
    void invalidate_function_source_artifacts(std::string_view function_id) {
        source_state_.repository.invalidate_function(function_id);
    }

    /// Writes the user-visible project descriptor after successful PE loading.
    void write_descriptor() {
        std::error_code error;
        std::filesystem::create_directories(std::filesystem::path(project_state_.descriptor.rootPath) / ".recode",
                                            error);
        if (error)
            throw RpcError{-32001, "Unable to create project metadata directory: " + error.message()};
        std::ofstream output(std::filesystem::path(project_state_.descriptor.rootPath) / ".recode" / "project.json",
                             std::ios::binary | std::ios::trunc);
        if (!output)
            throw RpcError{-32001, "Unable to write .recode/project.json"};
        output << object({
                             {"id", project_state_.descriptor.id},
                             {"name", project_state_.descriptor.name},
                             {"rootPath", project_state_.descriptor.rootPath},
                             {"binaryPath", project_state_.descriptor.binaryPath},
                             {"architecture", project_state_.descriptor.architecture},
                             {"compiler", project_state_.descriptor.compiler},
                             {"analysisComplete", project_state_.analyzed},
                         })
                      .stringify();
    }

    /// Removes backend-owned generated files and records cleanup failures for the closing RPC.
    void remove_generated_root(std::string_view root_path) noexcept {
        if (const auto failure = GeneratedSourceRepository::remove_generated_root(root_path))
            project_state_.cleanup_error = *failure;
    }

    /// Closes the active facade and clears every project-scoped process-local value.
    void close_project() noexcept {
        const auto previous_root = project_state_.descriptor.rootPath;
        clear_listing_breakpoints_from_debug_sessions();
        if (project_state_.facade)
            project_state_.facade->close();
        remove_generated_root(previous_root);
        project_state_.facade.reset();
        query_state_.functions.clear();
        query_state_.instructions.clear();
        query_state_.function_index_by_entry.clear();
        query_state_.instruction_index_by_address.clear();
        query_state_.function_instruction_indices.clear();
        query_state_.instruction_pcode_cache.clear();
        query_state_.instruction_pcode_cache_order.clear();
        query_state_.symbols.clear();
        query_state_.listing_rows.clear();
        query_state_.instruction_positions.clear();
        listing_state_.bookmarks.clear();
        listing_state_.breakpoints.clear();
        listing_state_.marker_sequence = 0;
        source_state_.repository.clear_artifacts();
        source_state_.function_renames.clear();
        source_state_.variable_renames.clear();
        source_state_.global_renames.clear();
        source_state_.global_type_overrides.clear();
        source_state_.global_symbol_names.clear();
        source_state_.repository.clear_generated_global_symbols();
        source_state_.parameter_symbol_names.clear();
        source_state_.source_revision = 0;
        listing_state_.listing_version = 0;
        project_state_.descriptor = {};
        query_state_.preferred_image_base = 0;
        query_state_.image_id = "no-image";
        project_state_.analyzed = false;
    }

    /// Opens and loads a descriptor through the native runtime facade.
    void open_descriptor(JsonValue descriptor) {
        Descriptor next;
        next.id = required_string(descriptor, "id");
        next.name = required_string(descriptor, "name");
        next.rootPath = absolute_path(required_string(descriptor, "rootPath"), "rootPath");
        next.binaryPath = absolute_path(required_string(descriptor, "binaryPath"), "binaryPath");
        next.architecture = required_string(descriptor, "architecture");
        next.compiler = required_string(descriptor, "compiler");
        if (const auto* complete = descriptor.find("analysisComplete"); complete != nullptr) {
            if (!complete->is_boolean())
                throw RpcError{-32602, "analysisComplete must be boolean"};
            next.analysisComplete = complete->boolean();
        }
        if (!std::filesystem::is_regular_file(next.binaryPath))
            throw RpcError{-32001, "Binary does not exist: " + next.binaryPath};
        close_project();
        if (!project_state_.cleanup_error.empty()) {
            const auto failure = std::exchange(project_state_.cleanup_error, {});
            throw RpcError{-32001, failure};
        }
        project_state_.descriptor = next;
        core::BinaryArtifact artifact;
        artifact.id = core::ArtifactId{project_state_.descriptor.id + ".binary"};
        artifact.display_name = project_state_.descriptor.name;
        artifact.format = "PE";
        artifact.locator = project_state_.descriptor.binaryPath;
        artifact.byte_size = std::filesystem::file_size(project_state_.descriptor.binaryPath);
        artifact.architecture_hint = project_state_.descriptor.architecture;
        artifact.primary = true;
        project::ProjectConfig config;
        config.id = core::ProjectId{project_state_.descriptor.id};
        config.directory = std::filesystem::path(project_state_.descriptor.rootPath) / ".recode" / "runtime";
        config.primary_artifact = std::move(artifact);
        config.load_options.strict = true;
        config.load_options.parse_directories = true;
        config.promote_legacy_analysis = true;
        auto opened = api::ProjectFacade::open(runtime_, std::move(config));
        if (!opened)
            throw RpcError{-32001, "Unable to open native project: " + opened.error().message};
        project_state_.facade = std::move(*opened);
        const auto loaded = project_state_.facade->load();
        if (!loaded) {
            project_state_.facade->close();
            project_state_.facade.reset();
            throw RpcError{-32001, "Unable to load PE image: " + loaded.error().message};
        }
        query_state_.preferred_image_base = loaded->preferred_image_base;
        project_state_.analyzed = false;
        ensure_builtin_type_projection();
        refresh_model();
        write_descriptor();
        if (project_state_.descriptor.analysisComplete)
            run_native_analysis();
    }

    /// Seeds demo and analyzer-fixture types for empty projects, including the packet-control bitfield example, and
    /// migrates missing native primitive aliases in existing projects. All types and file bindings are persisted as
    /// ordinary projection events.
    void ensure_builtin_type_projection() {
        if (!project_state_.facade)
            return;
        const auto existing_types = project_state_.facade->query()->data_types();
        const bool seed_default_types = existing_types.empty();
        const auto make_type = [](std::string id, std::string name, core::DataTypeKind kind, std::uint32_t size,
                                  std::string file_id) {
            core::DataTypeDescriptor type;
            type.id = std::move(id);
            type.name = std::move(name);
            type.kind = kind;
            type.size = size;
            type.alignment = size == 0 ? 1 : std::min<std::uint32_t>(size, 8);
            type.file_id = std::move(file_id);
            return type;
        };
        /// Creates one ordinary field descriptor with stable identity and source-layout metadata.
        const auto make_field = [](std::string id, std::string name, std::string type_id, std::uint32_t offset,
                                   std::uint32_t length, std::uint32_t ordinal, std::string comment) {
            return core::DataTypeField{std::move(id), std::move(name),   std::move(type_id), offset, length, 0, 0,
                                       ordinal,       std::move(comment)};
        };
        std::vector<core::DataTypeDescriptor> types;
        /// Adds a native integer alias with its signedness retained by generated headers.
        const auto add_integer = [&](std::string id, std::string name, core::DataTypeKind kind, std::uint32_t size) {
            auto type = make_type(std::move(id), std::move(name), kind, size, "type-file.primitives");
            type.signed_value = kind == core::DataTypeKind::signed_integer;
            types.push_back(std::move(type));
        };
        add_integer("type.int1", "int1", core::DataTypeKind::signed_integer, 1);
        add_integer("type.uint1", "uint1", core::DataTypeKind::unsigned_integer, 1);
        add_integer("type.int2", "int2", core::DataTypeKind::signed_integer, 2);
        add_integer("type.uint2", "uint2", core::DataTypeKind::unsigned_integer, 2);
        add_integer("type.int4", "int4", core::DataTypeKind::signed_integer, 4);
        add_integer("type.uint4", "uint4", core::DataTypeKind::unsigned_integer, 4);
        add_integer("type.int8", "int8", core::DataTypeKind::signed_integer, 8);
        add_integer("type.uint8", "uint8", core::DataTypeKind::unsigned_integer, 8);
        types.push_back(
            make_type("type.uint32", "uint32_t", core::DataTypeKind::unsigned_integer, 4, "type-file.primitives"));
        types.push_back(
            make_type("type.uint64", "uint64_t", core::DataTypeKind::unsigned_integer, 8, "type-file.primitives"));
        /// Adds width-preserving placeholders for native decompiler parameters whose signedness is unknown.
        const auto add_unknown_width_type = [&](std::string_view name, std::uint32_t size) {
            types.push_back(make_type("type." + std::string{name}, std::string{name}, core::DataTypeKind::unknown, size,
                                      "type-file.primitives"));
        };
        add_unknown_width_type("undefined", 1);
        add_unknown_width_type("undefined1", 1);
        add_unknown_width_type("undefined2", 2);
        add_unknown_width_type("undefined4", 4);
        add_unknown_width_type("undefined8", 8);
        types.push_back(make_type("type.void", "void_t", core::DataTypeKind::void_type, 0, "type-file.primitives"));
        auto player_kind =
            make_type("type.player_kind", "PlayerKind", core::DataTypeKind::enumeration, 4, "type-file.player");
        player_kind.enum_values = {{"type.player_kind.enum.local", "Local", 0, 0, "Local player"},
                                   {"type.player_kind.enum.remote", "Remote", 1, 1, "Remote player"}};
        types.push_back(std::move(player_kind));
        auto player = make_type("type.player", "Player", core::DataTypeKind::structure, 16, "type-file.player");
        player.fields = {{"type.player.field.id", "id", "type.uint32", 0, 4, 0, 0, 0, "Stable player ID"},
                         {"type.player.field.kind", "kind", "type.player_kind", 4, 4, 0, 0, 1, "Player category"},
                         {"type.player.field.health", "health", "type.uint64", 8, 8, 0, 0, 2, "Health points"}};
        types.push_back(std::move(player));
        auto player_id =
            make_type("type.player_id", "PlayerId", core::DataTypeKind::typedef_type, 4, "type-file.player");
        player_id.element_type = "type.uint32";
        types.push_back(std::move(player_id));
        auto callback = make_type("type.player_callback", "PlayerCallback", core::DataTypeKind::function_definition, 8,
                                  "type-file.player");
        callback.function_signature = core::DataTypeFunctionSignature{
            "type.void", {{"type.player_callback.parameter.player", "player", "type.player_id", 0, "", ""}},
            "cdecl",     false,
            false,       false,
            false,       ""};
        types.push_back(std::move(callback));
        /// Creates the fixture header's owner before its structures are appended below.
        const std::string integration_file_id = "type-file.test_analyzers_integration";
        /// Adds a complete fixture structure while preserving the MSVC x64 allocation size and alignment.
        const auto add_integration_structure = [&](std::string id, std::string name, std::uint32_t size,
                                                   std::uint32_t alignment, std::vector<core::DataTypeField> fields,
                                                   std::string comment) {
            auto type =
                make_type(std::move(id), std::move(name), core::DataTypeKind::structure, size, integration_file_id);
            type.alignment = alignment;
            type.fields = std::move(fields);
            type.comment = std::move(comment);
            types.push_back(std::move(type));
        };
        /// Adds a named pointer descriptor so fixture pointer parameters can be selected in the prototype editor.
        const auto add_integration_pointer = [&](std::string id, std::string name, std::string target_type_id) {
            auto type = make_type(std::move(id), std::move(name), core::DataTypeKind::pointer, 8, integration_file_id);
            type.element_type = std::move(target_type_id);
            types.push_back(std::move(type));
        };

        // These data-only views flatten the fixture's C++ inheritance while preserving the exact field offsets.
        // Function bodies and virtual methods remain binary behavior rather than members in the generated headers.
        add_integration_structure(
            "type.integration.engine_config", "EngineConfig", 32, 8,
            {make_field("type.integration.engine_config.world_id", "world_id", "type.uint4", 0, 4, 0,
                        "Stable world identifier"),
             make_field("type.integration.engine_config.display_name", "display_name", "type.integration.char_pointer",
                        8, 8, 1, "Pointer to the display name bytes"),
             make_field("type.integration.engine_config.difficulty_levels", "difficulty_levels",
                        "type.integration.int_pointer", 16, 8, 2, "Pointer to signed difficulty values"),
             make_field("type.integration.engine_config.difficulty_count", "difficulty_count", "type.uint4", 24, 4, 3,
                        "Number of difficulty values")},
            "MSVC x64 layout of the analyzer integration fixture's EngineConfig.");
        add_integration_structure("type.integration.calculator", "Calculator", 1, 1, {},
                                  "Empty instance layout of demangle_fixture::Calculator; its methods add no storage.");
        add_integration_structure(
            "type.integration.entity", "Entity", 24, 8,
            {make_field("type.integration.entity.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                        "Pointer to the virtual method table"),
             make_field("type.integration.entity.id", "id", "type.int4", 8, 4, 1, "Stable entity identifier"),
             make_field("type.integration.entity.name", "name", "type.integration.char_pointer", 16, 8, 2,
                        "Pointer to the entity name bytes")},
            "MSVC x64 layout of engine::Entity, including its virtual method table pointer.");
        add_integration_structure(
            "type.integration.vehicle", "Vehicle", 32, 8,
            {make_field("type.integration.vehicle.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                        "Inherited pointer to the virtual method table"),
             make_field("type.integration.vehicle.id", "id", "type.int4", 8, 4, 1, "Inherited entity identifier"),
             make_field("type.integration.vehicle.name", "name", "type.integration.char_pointer", 16, 8, 2,
                        "Inherited pointer to the entity name bytes"),
             make_field("type.integration.vehicle.fuel", "fuel", "type.int4", 24, 4, 3, "Remaining fuel")},
            "Flattened MSVC x64 layout of engine::Vehicle with engine::Entity fields at their inherited offsets.");
        add_integration_structure(
            "type.integration.ped", "Ped", 32, 8,
            {make_field("type.integration.ped.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                        "Inherited pointer to the virtual method table"),
             make_field("type.integration.ped.id", "id", "type.int4", 8, 4, 1, "Inherited entity identifier"),
             make_field("type.integration.ped.name", "name", "type.integration.char_pointer", 16, 8, 2,
                        "Inherited pointer to the entity name bytes"),
             make_field("type.integration.ped.health", "health", "type.int4", 24, 4, 3, "Current health")},
            "Flattened MSVC x64 layout of engine::Ped with engine::Entity fields at their inherited offsets.");
        add_integration_structure(
            "type.integration.player", "EnginePlayer", 32, 8,
            {make_field("type.integration.player.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                        "Inherited pointer to the virtual method table"),
             make_field("type.integration.player.id", "id", "type.int4", 8, 4, 1, "Inherited entity identifier"),
             make_field("type.integration.player.name", "name", "type.integration.char_pointer", 16, 8, 2,
                        "Inherited pointer to the entity name bytes"),
             make_field("type.integration.player.health", "health", "type.int4", 24, 4, 3, "Inherited health"),
             make_field("type.integration.player.selected_weapon", "selected_weapon", "type.uint4", 28, 4, 4,
                        "Selected weapon handle")},
            "Flattened MSVC x64 layout of engine::Player; EnginePlayer avoids colliding with the sample Player type.");
        add_integration_structure(
            "type.integration.asset", "Asset", 16, 8,
            {make_field("type.integration.asset.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                        "Pointer to the virtual method table"),
             make_field("type.integration.asset.id", "id", "type.uint4", 8, 4, 1, "Resource identifier")},
            "MSVC x64 layout of engine::Asset, including its virtual method table pointer.");
        add_integration_structure(
            "type.integration.texture_asset", "TextureAsset", 24, 8,
            {make_field("type.integration.texture_asset.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                        "Inherited pointer to the virtual method table"),
             make_field("type.integration.texture_asset.id", "id", "type.uint4", 8, 4, 1,
                        "Inherited resource identifier"),
             make_field("type.integration.texture_asset.width", "width", "type.uint4", 16, 4, 2,
                        "Texture width in pixels"),
             make_field("type.integration.texture_asset.height", "height", "type.uint4", 20, 4, 3,
                        "Texture height in pixels")},
            "Flattened MSVC x64 layout of engine::TextureAsset with engine::Asset fields at their inherited offsets.");
        add_integration_structure(
            "type.integration.script_asset", "ScriptAsset", 24, 8,
            {make_field("type.integration.script_asset.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                        "Inherited pointer to the virtual method table"),
             make_field("type.integration.script_asset.id", "id", "type.uint4", 8, 4, 1,
                        "Inherited resource identifier"),
             make_field("type.integration.script_asset.bytes", "bytes", "type.uint4", 16, 4, 2, "Script byte count")},
            "Flattened MSVC x64 layout of engine::ScriptAsset with engine::Asset fields at their inherited offsets.");

        /// Mirrors the compiled integration fixture so a fresh real-ready project can exercise bitfield assignment.
        auto packet_control_flags = make_type("type.packet_control_flags", "PacketControlFlags",
                                              core::DataTypeKind::structure, 4, integration_file_id);
        packet_control_flags.fields = {
            {"type.packet_control_flags.field.enabled", "enabled", "type.uint4", 0, 4, 0, 1, 0, "Control enabled"},
            {"type.packet_control_flags.field.mode", "mode", "type.uint4", 0, 4, 1, 3, 1, "Packet mode"},
            {"type.packet_control_flags.field.retry_count", "retry_count", "type.uint4", 0, 4, 4, 4, 2, "Retry count"},
            {"type.packet_control_flags.field.payload_class", "payload_class", "type.uint4", 0, 4, 8, 8, 3,
             "Payload class"},
        };
        types.push_back(std::move(packet_control_flags));

        add_integration_pointer("type.integration.char_pointer", "CharPointer", "type.int1");
        add_integration_pointer("type.integration.int_pointer", "IntPointer", "type.int4");
        add_integration_pointer("type.integration.vtable_pointer", "VTablePointer", "type.void");
        add_integration_pointer("type.integration.entity_pointer", "EntityPointer", "type.integration.entity");
        add_integration_pointer("type.integration.vehicle_pointer", "VehiclePointer", "type.integration.vehicle");
        add_integration_pointer("type.integration.ped_pointer", "PedPointer", "type.integration.ped");
        add_integration_pointer("type.integration.player_pointer", "EnginePlayerPointer", "type.integration.player");
        add_integration_pointer("type.integration.asset_pointer", "AssetPointer", "type.integration.asset");
        add_integration_pointer("type.integration.texture_asset_pointer", "TextureAssetPointer",
                                "type.integration.texture_asset");
        add_integration_pointer("type.integration.script_asset_pointer", "ScriptAssetPointer",
                                "type.integration.script_asset");
        for (const auto& type : types) {
            if (!seed_default_types && type.file_id != "type-file.primitives")
                continue;
            if (std::ranges::any_of(existing_types, [&](const auto& existing) { return existing.id == type.id; }))
                continue;
            const auto result = project_state_.facade->upsert_data_type(type);
            if (!result)
                throw RpcError{-32001, "Unable to seed native data type: " + result.error().message};
        }
        if (!seed_default_types) {
            auto type_files = project_state_.facade->query()->data_type_files();
            auto primitive_file =
                std::ranges::find_if(type_files, [](const auto& file) { return file.id == "type-file.primitives"; });
            const bool create_binding = primitive_file == type_files.end();
            core::DataTypeFileBinding binding =
                create_binding ? core::DataTypeFileBinding{"type-file.primitives", "types/primitives.h", {}, true}
                               : *primitive_file;
            const auto migrated_types = project_state_.facade->query()->data_types();
            // Keep persisted header membership/order and append only newly seeded primitive aliases.
            for (const auto& type : migrated_types) {
                if (type.file_id == binding.id &&
                    std::ranges::find(binding.type_ids, type.id) == binding.type_ids.end())
                    binding.type_ids.push_back(type.id);
            }
            if (create_binding || binding.type_ids != primitive_file->type_ids) {
                const auto result = project_state_.facade->upsert_data_type_file(binding);
                if (!result)
                    throw RpcError{-32001, "Unable to migrate primitive type file: " + result.error().message};
            }
            return;
        }
        const auto primitives = project_state_.facade->upsert_data_type_file(core::DataTypeFileBinding{
            "type-file.primitives",
            "types/primitives.h",
            {"type.int1", "type.uint1", "type.int2", "type.uint2", "type.int4", "type.uint4", "type.int8", "type.uint8",
             "type.uint32", "type.uint64", "type.undefined", "type.undefined1", "type.undefined2", "type.undefined4",
             "type.undefined8", "type.void"},
            true});
        if (!primitives)
            throw RpcError{-32001, "Unable to seed primitive type file: " + primitives.error().message};
        const auto player_file = project_state_.facade->upsert_data_type_file(
            core::DataTypeFileBinding{"type-file.player",
                                      "types/player.h",
                                      {"type.player_kind", "type.player", "type.player_id", "type.player_callback"},
                                      true});
        if (!player_file)
            throw RpcError{-32001, "Unable to seed player type file: " + player_file.error().message};
        std::vector<std::string> integration_type_ids;
        for (const auto& type : types)
            if (type.file_id == "type-file.test_analyzers_integration")
                integration_type_ids.push_back(type.id);
        const auto integration_file = project_state_.facade->upsert_data_type_file(
            core::DataTypeFileBinding{"type-file.test_analyzers_integration", "types/test_analyzers_integration.h",
                                      std::move(integration_type_ids), true});
        if (!integration_file)
            throw RpcError{-32001,
                           "Unable to seed analyzer integration type file: " + integration_file.error().message};
    }

    /// Builds the narrow lifecycle adapter used by project and workspace endpoints.
    /// The caller holds the backend request mutex for every callback invocation.
    [[nodiscard]] ProjectRpcContext project_rpc_context() {
        return ProjectRpcContext{
            .project_open = static_cast<bool>(project_state_.facade),
            .current_project =
                [this] {
                    const auto& descriptor = project_state_.descriptor;
                    return ProjectStatusSnapshot{static_cast<bool>(project_state_.facade),
                                                 project_state_.analyzed,
                                                 descriptor.id,
                                                 descriptor.name,
                                                 descriptor.rootPath,
                                                 descriptor.binaryPath,
                                                 descriptor.architecture,
                                                 descriptor.compiler};
                },
            .current_workspace =
                [this] {
                    JsonValue::Array functions;
                    for (const auto& function : query_state_.functions)
                        functions.push_back(function_summary(function));
                    return WorkspaceSnapshot{
                        .project =
                            ProjectStatusSnapshot{
                                static_cast<bool>(project_state_.facade), project_state_.analyzed,
                                project_state_.descriptor.id, project_state_.descriptor.name,
                                project_state_.descriptor.rootPath, project_state_.descriptor.binaryPath,
                                project_state_.descriptor.architecture, project_state_.descriptor.compiler},
                        .image_id = query_state_.image_id,
                        .image_name = project_state_.descriptor.name,
                        .architecture = project_state_.descriptor.architecture,
                        .image_base = first_address(),
                        .preferred_image_base = address_string(query_state_.preferred_image_base),
                        .image_end = last_address(),
                        .functions = std::move(functions),
                    };
                },
            .open_project = [this](const JsonValue& descriptor) { open_descriptor(descriptor); },
            .close_project = [this] { close_project(); },
            .take_cleanup_error = [this] { return std::exchange(project_state_.cleanup_error, {}); },
            .source_tree = [this] { return source_tree(); },
        };
    }

    /// Runs the established full profile for a project reopened as analyzed.
    void run_native_analysis() {
        run_native_analysis_impl(std::nullopt);
    }

    /// Runs the user-selected native analyzer profile and commits its projection.
    void run_native_analysis(legacy::AnalysisOptions options) {
        run_native_analysis_impl(std::move(options));
    }

    /// Retries native analysis once after a stale revision, preserving the requested profile.
    void run_native_analysis_impl(std::optional<legacy::AnalysisOptions> options) {
        if (!project_state_.facade)
            throw RpcError{-32001, "No project is open"};
        auto analyzed = options ? project_state_.facade->analyze(*options) : project_state_.facade->analyze();
        if (!analyzed && analyzed.error().message.find("revision changed") != std::string::npos)
            analyzed = options ? project_state_.facade->analyze(*options) : project_state_.facade->analyze();
        if (!analyzed)
            throw RpcError{-32001, "Native analysis failed: " + analyzed.error().message};
        project_state_.analyzed = true;
        refresh_model();
        write_descriptor();
    }

    /// Executes selected native analyzers and returns their lifecycle events.
    [[nodiscard]] JsonValue analysis_start(const JsonValue& params) {
        return AnalysisRpcService::start(
            params, static_cast<bool>(project_state_.facade), listing_state_.listing_version,
            [this](legacy::AnalysisOptions options) { run_native_analysis(std::move(options)); });
    }
    /// Finds a function by its stable projected ID.
    [[nodiscard]] const core::FunctionSnapshot& find_function(std::string_view id) const {
        const auto iterator = std::ranges::find(query_state_.functions, id,
                                                [](const auto& function) { return function.key.entity.value(); });
        if (iterator == query_state_.functions.end())
            throw RpcError{-32602, "Unknown function: " + std::string(id)};
        return *iterator;
    }

    /// Builds the function endpoint collaborator with canonical snapshots and narrow mutation callbacks.
    [[nodiscard]] FunctionRpcService function_rpc_service() {
        return FunctionRpcService{FunctionRpcContext{
            .functions = query_state_.functions,
            .instructions = query_state_.instructions,
            .instruction_index_by_address = query_state_.instruction_index_by_address,
            .image_id = query_state_.image_id,
            .listing_version = listing_state_.listing_version,
            .facade = project_state_.facade,
            .find_function = [this](std::string_view id) -> const core::FunctionSnapshot& { return find_function(id); },
            .function_summary = [this](const core::FunctionSnapshot& function) { return function_summary(function); },
            .function_metadata = [this](const core::FunctionSnapshot& function) { return function_metadata(function); },
            .instruction_dto = [this](const core::Instruction& instruction) { return instruction_dto(instruction); },
            .parse_address = [](std::string_view address) { return parse_address(address); },
            .address_string = [](const core::Address& address) { return address_string(address); },
            .project_id = project_state_.descriptor.id,
            .variable_renames = source_state_.variable_renames,
            .parameter_symbol_names = source_state_.parameter_symbol_names,
            .source_revision = source_state_.source_revision,
            .generated_source =
                [this](const core::FunctionSnapshot& function, bool& cache_hit) {
                    return generated_function_artifact(function, nullptr, &cache_hit).source;
                },
            .source_version = [this] { return source_version(); },
            .high_pcode_artifact = [this](const core::FunctionSnapshot& function) -> const GeneratedFunctionArtifact& {
                return generated_function_artifact(function);
            },
            .recover_signature =
                [this](const core::FunctionSnapshot& function, std::string_view source) {
                    return function_signature_for_source(function, source);
                },
            .refresh_model = [this] { refresh_model(); },
            .type_mutation_result =
                [this](std::string id, std::uint64_t revision, std::string affected_type_id) {
                    return type_mutation_result(std::move(id), revision, std::move(affected_type_id));
                }}};
    }

    /// Converts a native instruction to an instruction DTO with an owner.
    [[nodiscard]] JsonValue instruction_dto(const core::Instruction& instruction) const {
        const auto* owner = static_cast<const core::FunctionSnapshot*>(nullptr);
        for (const auto& function : query_state_.functions)
            if (function.body.contains(instruction.key.address)) {
                owner = &function;
                break;
            }
        return instruction_value(instruction, owner);
    }

    /// Builds listing endpoints from canonical snapshots, process-local state, and bounded callbacks.
    [[nodiscard]] ListingRpcService listing_rpc_service() {
        return ListingRpcService{ListingRpcContext{
            query_state_.functions, query_state_.instructions, query_state_.symbols, query_state_.listing_rows,
            query_state_.instruction_positions, query_state_.image_id, listing_state_.listing_version,
            listing_state_.bookmarks, listing_state_.breakpoints, listing_state_.settings,
            listing_state_.marker_sequence, listing_state_.service_timestamp,
            [this](const JsonValue& params) { validate_image(params); },
            [](std::string_view value) { return parse_address(value); },
            [](const core::Address& value) { return address_string(value); },
            [this](const core::FunctionSnapshot& function) { return listing_function(function); },
            [this](const core::Instruction& instruction, const core::FunctionSnapshot* owner) {
                return instruction_value(instruction, owner);
            },
            [this](std::string_view address, bool enabled, std::optional<std::string_view> session, bool one_shot) {
                synchronize_listing_address(address, enabled, session, one_shot);
            }}};
    }

    /// Installs or removes one persisted static listing breakpoint in every matching live process session.
    void synchronize_listing_address(std::string_view static_address, bool enabled,
                                     std::optional<std::string_view> only_session = std::nullopt,
                                     bool one_shot = false) noexcept {
        if (query_state_.preferred_image_base == 0U || project_state_.descriptor.binaryPath.empty())
            return;
        JsonValue sessions;
        try {
            sessions = debug_sessions_.handle("debug/sessions", object({}));
        } catch (...) {
            return;
        }
        const auto normalized_project =
            lower(std::filesystem::path(project_state_.descriptor.binaryPath).lexically_normal().generic_string());
        const std::filesystem::path project_path{project_state_.descriptor.binaryPath};
        const auto project_filename = lower(project_path.filename().generic_string());
        const auto project_module_name = lower(project_path.stem().generic_string());
        core::Address static_target;
        try {
            static_target = parse_address(static_address);
        } catch (...) {
            return;
        }
        std::optional<JsonValue> host_processes;
        for (const auto& session : sessions.array()) {
            const auto session_id = session.at("sessionId").string();
            if (only_session && session_id != *only_session)
                continue;
            if (session.at("kind").string() != "live")
                continue;
            JsonValue::Array runtime_addresses;
            try {
                const auto modules =
                    debug_sessions_.handle("debug/session/modules", object({{"sessionId", session_id}}));
                if (enabled) {
                    const JsonValue* matching_module = nullptr;
                    for (const auto& module : modules.array()) {
                        const auto module_path =
                            std::filesystem::path(module.at("path").string()).lexically_normal().generic_string();
                        if (lower(module_path) == normalized_project) {
                            matching_module = &module;
                            break;
                        }
                    }
                    if (matching_module == nullptr) {
                        if (!host_processes)
                            host_processes = debug_sessions_.handle("debug/processes", object({}));
                        const auto state =
                            debug_sessions_.handle("debug/session/state", object({{"sessionId", session_id}}));
                        const auto* process_state = state.find("process");
                        const auto* process_id = process_state == nullptr ? nullptr : process_state->find("id");
                        const auto process = process_id == nullptr || !process_id->is_string()
                                                 ? host_processes->array().end()
                                                 : std::ranges::find_if(host_processes->array(), [&](const auto& item) {
                                                       return item.at("id").string() == process_id->string();
                                                   });
                        if (process != host_processes->array().end()) {
                            const auto normalized_process = lower(std::filesystem::path(process->at("image").string())
                                                                      .lexically_normal()
                                                                      .generic_string());
                            if (normalized_process == normalized_project) {
                                /// A basename-only DbgEng module is trusted only after the session PID resolves to the
                                /// exact analyzed executable path; this avoids cross-mapping another same-named image.
                                for (const auto& module : modules.array()) {
                                    const std::filesystem::path module_path{module.at("path").string()};
                                    if (module_path.has_parent_path() ||
                                        lower(module_path.filename().generic_string()) != project_filename ||
                                        lower(module.at("name").string()) != project_module_name)
                                        continue;
                                    matching_module = &module;
                                    break;
                                }
                            }
                        }
                    }
                    if (matching_module != nullptr && static_target.offset >= query_state_.preferred_image_base) {
                        const auto module_base = parse_address(matching_module->at("base").string());
                        const auto module_size = static_cast<std::uint64_t>(matching_module->at("size").integer());
                        const auto rva = static_target.offset - query_state_.preferred_image_base;
                        if (rva < module_size && rva <= std::numeric_limits<std::uint64_t>::max() - module_base.offset)
                            runtime_addresses.emplace_back(address_string(module_base.offset + rva));
                    }
                }
                static_cast<void>(debug_sessions_.handle(
                    "debug/session/breakpoints/set",
                    object({{"sessionId", session_id},
                            {"groupId", "listing:" + std::string{static_address}},
                            {"breakpoints", [&] {
                                 JsonValue::Array desired;
                                 for (const auto& runtime_address : runtime_addresses)
                                     desired.push_back(object({{"address", runtime_address}, {"oneShot", one_shot}}));
                                 return desired;
                             }()}})));
            } catch (const std::exception& error) {
                telemetry::log(telemetry::Severity::warning, "debugger", "Listing breakpoint synchronization failed",
                               std::array{telemetry::Field{"recode.debugger.session", session_id},
                                          telemetry::Field{"recode.error.type", std::string{error.what()}}});
            } catch (...) {
                telemetry::log(telemetry::Severity::warning, "debugger", "Listing breakpoint synchronization failed",
                               std::array{telemetry::Field{"recode.debugger.session", session_id}});
            }
        }
    }

    /// Replays all persisted listing breakpoints after a matching live session starts.
    void sync_listing_breakpoints_for_session(std::string_view session_id) noexcept {
        for (const auto& breakpoint : listing_state_.breakpoints)
            synchronize_listing_address(breakpoint.at("address").string(), true, session_id,
                                        breakpoint.find("oneShot") != nullptr && breakpoint.at("oneShot").boolean());
    }

    /// Removes persisted listing-owned engine breakpoints before the analyzed project mapping is cleared.
    void clear_listing_breakpoints_from_debug_sessions() noexcept {
        for (const auto& breakpoint : listing_state_.breakpoints)
            synchronize_listing_address(breakpoint.at("address").string(), false);
    }

    /// Adapts canonical query values and backend renderers to the generated source-tree publisher.
    [[nodiscard]] JsonValue source_tree() {
        if (!project_state_.facade)
            return object({{"rootRelativePath", "recode"},
                           {"rootPath", ""},
                           {"sourceVersion", std::int64_t{0}},
                           {"removedFiles", JsonValue::Array{}},
                           {"files", JsonValue::Array{}}});

        const auto query = project_state_.facade->query();
        const auto types = query->data_types();
        const auto bindings = query->data_type_files();
        std::vector<source::SourceTreeTypeFile> type_files;
        type_files.reserve(bindings.size());
        for (const auto& binding : bindings) {
            std::vector<core::DataTypeDescriptor> bound_types;
            for (const auto& type_id : binding.type_ids) {
                const auto iterator = std::ranges::find(types, type_id, [](const auto& type) { return type.id; });
                if (iterator != types.end() && iterator->kind != core::DataTypeKind::pointer &&
                    iterator->kind != core::DataTypeKind::array)
                    bound_types.push_back(*iterator);
            }
            type_files.push_back(source::SourceTreeTypeFile{binding, std::move(bound_types)});
        }

        std::vector<const core::FunctionSnapshot*> pending_functions;
        std::vector<core::FunctionKey> pending_keys;
        pending_functions.reserve(query_state_.functions.size());
        pending_keys.reserve(query_state_.functions.size());
        for (const auto& function : query_state_.functions) {
            if (source_state_.repository.contains_artifact(source_artifact_cache_key(function)))
                continue;
            pending_functions.push_back(&function);
            pending_keys.push_back(function.key);
        }

        const source::SourceTreeContext context{
            .project_root = std::filesystem::path(project_state_.descriptor.rootPath),
            .source_version = source_version(),
            .type_files = std::span<const source::SourceTreeTypeFile>{type_files},
            .functions = std::span<const core::FunctionSnapshot>{query_state_.functions},
            .render_type_file =
                [this](const auto& bound_types, std::string_view relative_path) {
                    return generated_type_file(bound_types, relative_path);
                },
            .prepare_function_artifacts =
                [this, &pending_functions, &pending_keys] {
                    if (pending_keys.empty())
                        return;
                    const auto completed = project_state_.facade->decompile_batch(
                        pending_keys,
                        [this, &pending_functions](std::size_t offset, std::span<const core::Decompilation> results) {
                            if (offset > pending_functions.size() || results.size() > pending_functions.size() - offset)
                                return core::Result<void>{
                                    std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                                      "Decompiler returned a malformed batch range"))};
                            for (std::size_t index = 0; index < results.size(); ++index)
                                static_cast<void>(
                                    generated_function_artifact(*pending_functions[offset + index], &results[index]));
                            return core::Result<void>{};
                        });
                    if (!completed)
                        throw RpcError{-32001, "Batch decompilation failed: " + completed.error().message};
                },
            .function_artifact = [this](const auto& function) -> const GeneratedFunctionArtifact& {
                return generated_function_artifact(function);
            },
            .render_function_header =
                [this](const auto& function, const auto& artifact) {
                    return generated_function_header(function, artifact.source, artifact.signature);
                },
            .prepare_global_source =
                [this] {
                    auto symbols = collect_generated_global_symbols();
                    source_state_.repository.set_generated_global_symbols(symbols);
                    return generated_global_file(symbols);
                }};
        return source::GeneratedSourceTreeService::publish(context);
    }
    /// Resolves function signature and decompiled declaration names to root-relative generated header dependencies.
    [[nodiscard]] std::vector<std::string> function_type_header_includes(const core::FunctionSnapshot& function,
                                                                         std::string_view source) const {
        if (!project_state_.facade)
            return {};

        std::set<std::string> referenced_types;
        if (function.signature) {
            referenced_types.insert(function.signature->return_type.value());
            for (const auto& parameter : function.signature->parameters)
                referenced_types.insert(parameter.type.value());
        }
        for (const auto& variable : function.variables)
            referenced_types.insert(variable.type.value());

        const auto bindings = project_state_.facade->query()->data_type_files();
        std::set<std::string> include_paths;
        const auto source_declaration = source.substr(0, source.find('{'));
        /// Matches a primitive alias as a complete C++ identifier, not as part of a longer name.
        const auto contains_identifier = [](std::string_view text, std::string_view identifier) {
            if (identifier.empty())
                return false;
            /// Recognizes the character class used by C++ identifiers for exact token-boundary checks.
            const auto is_identifier_character = [](char character) {
                const auto value = static_cast<unsigned char>(character);
                return std::isalnum(value) != 0 || character == '_';
            };
            auto offset = text.find(identifier);
            while (offset != std::string_view::npos) {
                const auto end = offset + identifier.size();
                const bool left_boundary = offset == 0 || !is_identifier_character(text[offset - 1U]);
                const bool right_boundary = end == text.size() || !is_identifier_character(text[end]);
                if (left_boundary && right_boundary)
                    return true;
                offset = text.find(identifier, end);
            }
            return false;
        };
        for (const auto& referenced_id : referenced_types) {
            std::set<std::string> visited;
            auto type_id = referenced_id;
            std::optional<core::DataTypeDescriptor> type;
            // Pointer and array wrapper descriptors have no emitted header; resolve them to the declaration they use.
            while (!type_id.empty() && visited.insert(type_id).second) {
                type = project_state_.facade->query()->data_type(type_id);
                if (!type || (type->kind != core::DataTypeKind::pointer && type->kind != core::DataTypeKind::array))
                    break;
                type_id = type->element_type;
            }
            if (!type || type->kind == core::DataTypeKind::void_type || type->kind == core::DataTypeKind::pointer ||
                type->kind == core::DataTypeKind::array)
                continue;

            for (const auto& binding : bindings) {
                if (std::ranges::find(binding.type_ids, type->id) == binding.type_ids.end())
                    continue;
                include_paths.insert(std::filesystem::path(binding.relative_path).generic_string());
                break;
            }
        }

        for (const auto& binding : bindings) {
            if (binding.id != "type-file.primitives")
                continue;
            const bool used_in_declaration = std::ranges::any_of(binding.type_ids, [&](const auto& type_id) {
                const auto type = project_state_.facade->query()->data_type(type_id);
                return type && contains_identifier(source_declaration, type->name);
            });
            if (used_in_declaration)
                include_paths.insert(std::filesystem::path(binding.relative_path).generic_string());
        }

        return {include_paths.begin(), include_paths.end()};
    }

    /// Renders all types bound to one readonly header in stable binding order.
    [[nodiscard]] std::string generated_type_file(const std::vector<core::DataTypeDescriptor>& types,
                                                  std::string_view relative_path) const {
        const auto comment = [](std::string value) {
            for (auto& character : value)
                if (character == '\r' || character == '\n')
                    character = ' ';
            return value;
        };
        std::set<std::string> dependencies;
        const std::function<void(std::string_view)> add_dependency = [&](std::string_view id) {
            const auto type = project_state_.facade ? project_state_.facade->query()->data_type(id) : std::nullopt;
            if (!type)
                return;
            if (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) {
                add_dependency(type->element_type);
                return;
            }
            dependencies.insert(type->id);
        };
        for (const auto& type : types) {
            if (!type.element_type.empty())
                add_dependency(type.element_type);
            for (const auto& field : type.fields)
                add_dependency(field.type_id);
            if (type.function_signature) {
                add_dependency(type.function_signature->return_type);
                for (const auto& parameter : type.function_signature->parameters)
                    add_dependency(parameter.type_id);
            }
        }
        std::string result =
            "// Generated by ReCode C++23 type projection.\n#pragma once\n\n#include <cstddef>\n#include <cstdint>\n";
        for (const auto& binding : project_state_.facade->query()->data_type_files()) {
            if (binding.relative_path == relative_path)
                continue;
            const bool referenced =
                std::ranges::any_of(binding.type_ids, [&](const auto& id) { return dependencies.contains(id); });
            if (!referenced)
                continue;
            result += "\n#include \"" + std::filesystem::path(binding.relative_path).generic_string() + "\"";
        }
        result += "\n\n";
        for (const auto& type : types) {
            if (type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::array)
                continue;
            if (!type.comment.empty())
                result += "// " + comment(type.comment) + "\n";
            result += "// <recode-type id=\"" + type.id + "\">\n";
            switch (type.kind) {
                case core::DataTypeKind::structure:
                case core::DataTypeKind::union_type: {
                    const bool is_structure = type.kind == core::DataTypeKind::structure;
                    result += "#pragma pack(push, 1)\n";
                    result += is_structure ? "struct " : "union ";
                    if (type.alignment != 0)
                        result += "alignas(" + std::to_string(type.alignment) + ") ";
                    result += type.name + " {\n";
                    std::vector<const core::DataTypeField*> ordered_fields;
                    ordered_fields.reserve(type.fields.size());
                    for (const auto& field : type.fields)
                        ordered_fields.push_back(&field);
                    std::ranges::stable_sort(ordered_fields, [](const auto* left, const auto* right) {
                        return left->offset < right->offset ||
                               (left->offset == right->offset && left->ordinal < right->ordinal);
                    });
                    // Synthetic byte arrays fill exact gaps without entering the persisted type descriptor.
                    std::set<std::string> occupied_names;
                    for (const auto* field : ordered_fields)
                        occupied_names.insert(field->name);
                    std::size_t padding_index = 0;
                    const auto next_padding_name = [&]() {
                        std::string name;
                        do {
                            name = "recode_padding_" + std::to_string(padding_index++);
                        } while (occupied_names.contains(name));
                        occupied_names.insert(name);
                        return name;
                    };
                    const auto emit_padding = [&](std::uint64_t length, std::string_view reason) {
                        if (length == 0)
                            return;
                        const auto name = next_padding_name();
                        result += "    std::uint8_t " + name + "[" + std::to_string(length) + "]; // " +
                                  std::string{reason} + " (synthetic)\n";
                    };
                    std::uint64_t cursor = 0;
                    std::size_t index = 0;
                    while (index < ordered_fields.size()) {
                        const auto* field = ordered_fields[index];
                        if (is_structure && field->offset > cursor) {
                            emit_padding(static_cast<std::uint64_t>(field->offset) - cursor, "layout gap");
                            cursor = field->offset;
                        }
                        if (is_structure && field->bit_size != 0) {
                            const auto storage_offset = field->offset;
                            const auto storage_length = field->length;
                            const auto storage_type = field->type_id;
                            std::vector<const core::DataTypeField*> storage_fields;
                            do {
                                storage_fields.push_back(ordered_fields[index]);
                                ++index;
                            } while (index < ordered_fields.size() && ordered_fields[index]->bit_size != 0 &&
                                     ordered_fields[index]->offset == storage_offset &&
                                     ordered_fields[index]->length == storage_length &&
                                     ordered_fields[index]->type_id == storage_type);
                            std::ranges::stable_sort(storage_fields, [](const auto* left, const auto* right) {
                                return left->bit_offset < right->bit_offset ||
                                       (left->bit_offset == right->bit_offset && left->ordinal < right->ordinal);
                            });
                            std::uint64_t bit_cursor = 0;
                            for (const auto* bit_field : storage_fields) {
                                const auto referenced = project_state_.facade->query()->data_type(bit_field->type_id);
                                const auto field_type =
                                    referenced ? source_type_spelling_for_id(bit_field->type_id) : std::string{"void"};
                                if (bit_field->bit_offset > bit_cursor)
                                    result +=
                                        "    " + field_type + " : " +
                                        std::to_string(static_cast<std::uint64_t>(bit_field->bit_offset) - bit_cursor) +
                                        "; // synthetic bit padding\n";
                                result += "    " + field_type + " " + bit_field->name + " : " +
                                          std::to_string(bit_field->bit_size) + "; // offset " +
                                          std::to_string(bit_field->offset) + " | bit offset " +
                                          std::to_string(bit_field->bit_offset) + " | " +
                                          (bit_field->comment.empty() ? "No comment" : comment(bit_field->comment)) +
                                          "\n";
                                bit_cursor = static_cast<std::uint64_t>(bit_field->bit_offset) + bit_field->bit_size;
                            }
                            cursor = std::max(cursor, static_cast<std::uint64_t>(storage_offset) + storage_length);
                            continue;
                        }
                        const auto referenced = project_state_.facade->query()->data_type(field->type_id);
                        const auto field_declaration = referenced
                                                           ? source_type_declaration_for_id(field->type_id, field->name)
                                                           : "void " + field->name;
                        result += "    " + field_declaration + "; // offset " + std::to_string(field->offset) + " | " +
                                  (field->comment.empty() ? "No comment" : comment(field->comment)) + "\n";
                        if (is_structure)
                            cursor = std::max(cursor, static_cast<std::uint64_t>(field->offset) + field->length);
                        ++index;
                    }
                    if (is_structure && type.size > cursor)
                        emit_padding(static_cast<std::uint64_t>(type.size) - cursor, "trailing layout gap");
                    if (!is_structure) {
                        std::uint64_t largest_member = 0;
                        for (const auto* field : ordered_fields)
                            largest_member = std::max<std::uint64_t>(largest_member, field->length);
                        if (type.size > largest_member)
                            // Union members overlap at byte zero, so a backing byte-array member must span the
                            // complete declared extent rather than only the difference from the largest field.
                            emit_padding(type.size, "union storage extent");
                    }
                    result += "};\n#pragma pack(pop)\n";
                    if (type.size != 0)
                        result += "static_assert(sizeof(" + type.name + ") == " + std::to_string(type.size) +
                                  ", \"ReCode type size mismatch: " + type.name + "\");\n";
                    if (type.alignment != 0)
                        result += "static_assert(alignof(" + type.name + ") == " + std::to_string(type.alignment) +
                                  ", \"ReCode type alignment mismatch: " + type.name + "\");\n";
                    for (const auto& field : type.fields)
                        if (field.bit_size == 0)
                            result += "static_assert(offsetof(" + type.name + ", " + field.name +
                                      ") == " + std::to_string(field.offset) +
                                      ", \"ReCode field offset mismatch: " + field.name + "\");\n";
                    break;
                }
                case core::DataTypeKind::enumeration: {
                    const auto signed_type = type.signed_value ? "int" : "uint";
                    const auto width = type.size * 8U;
                    result += "enum class " + type.name + " : std::" + signed_type + std::to_string(width) + "_t {\n";
                    for (const auto& value : type.enum_values)
                        result += "    " + value.name + " = " + std::to_string(value.value) + "," + " // " +
                                  (value.comment.empty() ? "No comment" : comment(value.comment)) + "\n";
                    result += "};\n";
                    if (type.size != 0)
                        result += "static_assert(sizeof(" + type.name + ") == " + std::to_string(type.size) +
                                  ", \"ReCode enum size mismatch: " + type.name + "\");\n";
                    if (type.alignment != 0)
                        result += "static_assert(alignof(" + type.name + ") == " + std::to_string(type.alignment) +
                                  ", \"ReCode enum alignment mismatch: " + type.name + "\");\n";
                    break;
                }
                case core::DataTypeKind::typedef_type:
                    result += "using " + type.name + " = " + source_type_spelling_for_id(type.element_type) + ";\n";
                    break;
                case core::DataTypeKind::function_definition:
                    if (!type.function_signature) {
                        result += "using " + type.name + " = void(*)();\n";
                        break;
                    }
                    for (const auto& parameter : type.function_signature->parameters)
                        result += "// Parameter " + parameter.name + ": " +
                                  (parameter.comment.empty() ? "No comment" : comment(parameter.comment)) + "\n";
                    result += "using " + type.name + " = " +
                              source_type_spelling_for_id(type.function_signature->return_type) + "(*) (";
                    for (std::size_t index = 0; index < type.function_signature->parameters.size(); ++index) {
                        if (index != 0)
                            result += ", ";
                        const auto& parameter = type.function_signature->parameters[index];
                        result += source_type_spelling_for_id(parameter.type_id) + " " + parameter.name;
                    }
                    if (type.function_signature->variadic) {
                        if (!type.function_signature->parameters.empty())
                            result += ", ";
                        result += "...";
                    }
                    result += ");\n";
                    break;
                default:
                    if (type.kind == core::DataTypeKind::void_type)
                        result += "using " + type.name + " = void;\n";
                    else if (type.kind == core::DataTypeKind::boolean)
                        result += "using " + type.name + " = bool;\n";
                    else if (type.kind == core::DataTypeKind::floating_point)
                        result += "using " + type.name + " = float;\n";
                    else {
                        const auto width = std::min<std::uint32_t>(64, std::max<std::uint32_t>(8, type.size * 8));
                        const auto integer_type = type.kind == core::DataTypeKind::signed_integer ? "int" : "uint";
                        result += "using " + type.name + " = std::" + integer_type + std::to_string(width) + "_t;\n";
                    }
                    break;
            }
            result += "// </recode-type>\n\n";
        }
        return result;
    }

    /// Renders all discovered globals and imports the generated headers for their canonical types.
    [[nodiscard]] std::string generated_global_file(const std::map<std::string, GeneratedGlobalSymbol>& symbols) const {
        std::string result = "// Generated by ReCode C++23 global projection.\n#pragma once\n";
        std::set<std::string> dependencies;
        const auto type_files = project_state_.facade ? project_state_.facade->query()->data_type_files()
                                                      : std::vector<core::DataTypeFileBinding>{};
        const auto primitive_file =
            std::ranges::find(type_files, "type-file.primitives", &core::DataTypeFileBinding::id);
        const bool has_primitive_file = primitive_file != type_files.end();
        if (has_primitive_file)
            dependencies.insert(std::filesystem::path(primitive_file->relative_path).generic_string());
        else
            result += "\n#include <cstdint>\n";
        /// Recursively collects emitted type headers while avoiding cycles in malformed type graphs.
        const std::function<void(std::string_view, std::set<std::string>&)> add_dependency =
            [&](std::string_view type_id, std::set<std::string>& visited) {
                if (!project_state_.facade || !visited.insert(std::string{type_id}).second)
                    return;
                const auto type = project_state_.facade->query()->data_type(type_id);
                if (!type)
                    return;
                if (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) {
                    add_dependency(type->element_type, visited);
                    return;
                }
                for (const auto& binding : type_files)
                    if (std::ranges::find(binding.type_ids, type->id) != binding.type_ids.end()) {
                        dependencies.insert(std::filesystem::path(binding.relative_path).generic_string());
                        break;
                    }
                if (!type->element_type.empty())
                    add_dependency(type->element_type, visited);
                if (type->function_signature) {
                    add_dependency(type->function_signature->return_type, visited);
                    for (const auto& parameter : type->function_signature->parameters)
                        add_dependency(parameter.type_id, visited);
                }
                for (const auto& field : type->fields)
                    add_dependency(field.type_id, visited);
            };
        for (const auto& [unused, symbol] : symbols) {
            static_cast<void>(unused);
            if (!symbol.type_id.empty()) {
                std::set<std::string> visited;
                add_dependency(symbol.type_id, visited);
            }
        }
        for (const auto& include_path : dependencies)
            result += "#include \"" + include_path + "\"\n";
        if (!dependencies.empty())
            result.push_back('\n');

        std::vector<const GeneratedGlobalSymbol*> ordered_symbols;
        ordered_symbols.reserve(symbols.size());
        for (const auto& [unused, symbol] : symbols) {
            static_cast<void>(unused);
            ordered_symbols.push_back(&symbol);
        }
        /// Orders declarations by address so output is stable regardless of function discovery order.
        std::ranges::sort(ordered_symbols, [](const auto* left, const auto* right) {
            return std::tie(left->space, left->address, left->name) <
                   std::tie(right->space, right->address, right->name);
        });
        for (const auto* symbol : ordered_symbols) {
            result += "// <recode-global id=\"" + symbol->id + "\">\nextern ";
            const auto type =
                symbol->type_id.empty() ? std::nullopt : project_state_.facade->query()->data_type(symbol->type_id);
            if (type && type->kind == core::DataTypeKind::array) {
                result += source_type_spelling_for_id(type->element_type) + " " + symbol->name + "[" +
                          std::to_string(type->element_count) + "]";
            } else if (type && type->kind != core::DataTypeKind::void_type &&
                       type->kind != core::DataTypeKind::unknown) {
                result += source_type_spelling_for_id(symbol->type_id) + " " + symbol->name;
            } else if (symbol->size == 1 || symbol->size == 2 || symbol->size == 4 || symbol->size == 8) {
                const auto width = symbol->size * 8U;
                result += has_primitive_file ? "uint" + std::to_string(symbol->size) + " " + symbol->name
                                             : "std::uint" + std::to_string(width) + "_t " + symbol->name;
            } else {
                const auto byte_type = has_primitive_file ? "uint1 " : "std::uint8_t ";
                result += byte_type + symbol->name + "[" + std::to_string(std::max(1U, symbol->size)) + "]";
            }
            result += ";\n// </recode-global>\n\n";
        }
        return result;
    }

    /// Maps the storage width of an untyped global to its generated unsigned primitive type.
    [[nodiscard]] static std::string primitive_global_type_id(std::uint32_t size) {
        switch (size) {
            case 1:
                return "type.uint1";
            case 2:
                return "type.uint2";
            case 4:
                return "type.uint4";
            case 8:
                return "type.uint8";
            default:
                return {};
        }
    }

    /// Maps each global name and declared type separately while preserving the global's editable type range.
    [[nodiscard]] JsonValue::Array
    generated_global_source_entries(const std::map<std::string, GeneratedGlobalSymbol>& symbols) const {
        JsonValue::Array entries;
        const auto source = generated_global_file(symbols);
        std::vector<std::string> lines;
        std::size_t line_start = 0;
        while (line_start <= source.size()) {
            const auto line_end = source.find('\n', line_start);
            lines.push_back(
                source.substr(line_start, line_end == std::string::npos ? std::string::npos : line_end - line_start));
            if (line_end == std::string::npos)
                break;
            line_start = line_end + 1U;
        }
        for (const auto& [id, symbol] : symbols) {
            const auto marker = "// <recode-global id=\"" + id + "\">";
            // The marker immediately precedes the editable declaration in generated_global_file.
            const auto marker_line =
                std::ranges::find_if(lines, [&](const auto& candidate) { return candidate == marker; });
            if (marker_line == lines.end())
                continue;
            const auto declaration_index = static_cast<std::size_t>(std::distance(lines.begin(), marker_line)) + 1U;
            if (declaration_index >= lines.size())
                continue;
            const auto declaration = std::string_view{lines[declaration_index]};
            const auto name_position = find_identifier(declaration, symbol.name);
            if (!name_position)
                continue;
            const auto line = static_cast<std::uint32_t>(declaration_index);
            entries.push_back(
                object({{"range", source_range(line, static_cast<std::uint32_t>(*name_position), line,
                                               static_cast<std::uint32_t>(*name_position + symbol.name.size()))},
                        {"entityType", "global"},
                        {"entityId", id},
                        {"name", symbol.name},
                        {"editTarget", "name"}}));

            auto type_id = symbol.type_id.empty() ? primitive_global_type_id(symbol.size) : symbol.type_id;
            if (type_id.empty())
                type_id = "type.uint1";
            auto type = project_state_.facade ? project_state_.facade->query()->data_type(type_id) : std::nullopt;
            if (!type)
                continue;
            const auto outer_type_kind = type->kind;
            std::set<std::string> visited;
            while ((type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) &&
                   visited.insert(type->id).second) {
                type = project_state_.facade->query()->data_type(type->element_type);
                if (!type)
                    break;
            }
            if (!type)
                continue;
            const auto type_position = find_identifier(declaration.substr(0, *name_position), type->name);
            if (!type_position)
                continue;
            entries.push_back(
                object({{"range", source_range(line, static_cast<std::uint32_t>(*type_position), line,
                                               static_cast<std::uint32_t>(*type_position + type->name.size()))},
                        {"entityType", "global"},
                        {"entityId", id},
                        {"name", symbol.name},
                        {"typeId", type_id},
                        {"typeKind", type_wire_kind(outer_type_kind)},
                        {"editTarget", "type"}}));
            // Keep the referenced type identity separate from the global's editable type token for navigation.
            entries.push_back(
                object({{"range", source_range(line, static_cast<std::uint32_t>(*type_position), line,
                                               static_cast<std::uint32_t>(*type_position + type->name.size()))},
                        {"entityType", "type"},
                        {"entityId", type->id},
                        {"name", type->name},
                        {"typeId", type_id}}));
        }
        return entries;
    }

    /// Collects stable global declarations and applies process-local type overlays and width defaults.
    [[nodiscard]] std::map<std::string, GeneratedGlobalSymbol> collect_generated_global_symbols() const {
        std::map<std::string, GeneratedGlobalSymbol> symbols;
        for (const auto& function : query_state_.functions) {
            const auto& artifact = generated_function_artifact(function);
            for (const auto& source_symbol : artifact.globals) {
                auto symbol = source_symbol;
                if (const auto type = source_state_.global_type_overrides.find(symbol.id);
                    type != source_state_.global_type_overrides.end())
                    symbol.type_id = type->second;
                else if (symbol.type_id.empty())
                    symbol.type_id = primitive_global_type_id(symbol.size);
                const auto [existing, inserted] = symbols.try_emplace(symbol.id, std::move(symbol));
                if (!inserted) {
                    if (const auto type = source_state_.global_type_overrides.find(source_symbol.id);
                        type != source_state_.global_type_overrides.end())
                        existing->second.type_id = type->second;
                    else if (!source_symbol.type_id.empty())
                        existing->second.type_id = source_symbol.type_id;
                }
            }
        }
        return symbols;
    }

    /// Converts a half-open source range into the wire representation shared by
    /// the extension host and WebView.
    [[nodiscard]] static JsonValue source_range(std::uint32_t start_line, std::uint32_t start_character,
                                                std::uint32_t end_line, std::uint32_t end_character) {
        return object({{"startLine", static_cast<std::int64_t>(start_line)},
                       {"startCharacter", static_cast<std::int64_t>(start_character)},
                       {"endLine", static_cast<std::int64_t>(end_line)},
                       {"endCharacter", static_cast<std::int64_t>(end_character)}});
    }

    /// Renders editable function and parameter documentation as stable single-line C++ comments.
    [[nodiscard]] static std::string function_comment_text(const core::FunctionSignature& signature) {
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

    /// Adds exact comment-line source-map targets for function and parameter comment editing.
    void append_function_comment_entries(JsonValue::Array& entries, const core::FunctionSnapshot& function,
                                         const core::FunctionSignature& signature, std::string_view source) const {
        /// Adds one exact generated comment range with the identity used by source/setComment.
        const auto append = [&](std::string line, std::string_view entity_type, std::string_view entity_id,
                                std::string_view name, std::string_view comment, std::size_t& search_start) {
            for (auto& character : line)
                if (character == '\r' || character == '\n')
                    character = ' ';
            const auto offset = source.find(line, search_start);
            if (offset == std::string_view::npos)
                return;
            search_start = offset + line.size();
            const auto [start_line, start_character] = source_position(source, offset);
            const auto [end_line, end_character] = source_position(source, offset + line.size());
            entries.push_back(object({{"range", source_range(start_line, start_character, end_line, end_character)},
                                      {"entityType", std::string{entity_type}},
                                      {"entityId", std::string{entity_id}},
                                      {"name", std::string{name}},
                                      {"editTarget", "comment"},
                                      {"comment", std::string{comment}}}));
        };
        std::size_t search_start = 0;
        if (!signature.comment.empty())
            append("// Function comment: " + signature.comment, "function", function.key.entity.value(), function.name,
                   signature.comment, search_start);
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            const auto& parameter = signature.parameters[index];
            if (parameter.comment.empty())
                continue;
            const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
            append("// Parameter comment (" + parameter.name + "): " + parameter.comment, "parameter", parameter_id,
                   parameter.name, parameter.comment, search_start);
        }
    }

    /// Replaces identifier tokens without changing strings or longer names.
    [[nodiscard]] static std::string replace_identifier(std::string source, std::string_view old_name,
                                                        std::string_view new_name) {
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

    /// Returns the canonical-revision cache key; process-local overlays explicitly invalidate their affected artifacts.
    [[nodiscard]] std::string source_artifact_cache_key(const core::FunctionSnapshot& function) const {
        const auto revision =
            project_state_.facade ? project_state_.facade->query()->current_revision().value : std::uint64_t{};
        return function.key.entity.value() + ":" + std::to_string(revision);
    }

    /// Creates a generated C artifact from the native decompiler and maps
    /// Clang markup tokens back to their originating machine addresses. The
    /// token relation follows Ghidra's `Ghidra/Features/Decompiler/src/decompile/cpp/prettyprint.cc`
    /// `EmitMarkup::tagOp` and `EmitMarkup::beginStatement` contract.
    /// Returns a cached artifact whose reference remains valid until the source cache is cleared.
    /// @param cache_hit Optionally receives whether this lookup returned an existing artifact.
    [[nodiscard]] const GeneratedFunctionArtifact&
    generated_function_artifact(const core::FunctionSnapshot& function,
                                const core::Decompilation* supplied_decompilation = nullptr,
                                bool* cache_hit = nullptr) const {
        if (cache_hit != nullptr)
            *cache_hit = false;
        const auto cache_key = source_artifact_cache_key(function);
        if (const auto* cached = source_state_.repository.find_artifact(cache_key); cached != nullptr) {
            if (cache_hit != nullptr)
                *cache_hit = true;
            return *cached;
        }
        if (!project_state_.facade)
            throw RpcError{-32001, "No project is open"};
        const core::Decompilation* result = supplied_decompilation;
        std::optional<core::Decompilation> owned_decompilation;
        if (!result) {
            auto task = project_state_.facade->decompile(function.key);
            if (!task.valid())
                throw RpcError{-32001, "Decompiler task could not be queued for " + function.key.entity.value()};
            auto decompiled = task.get();
            if (!decompiled)
                throw RpcError{-32001, "Decompiler failed for " + function.key.entity.value() + ": " +
                                           decompiled.error().message};
            owned_decompilation.emplace(std::move(*decompiled));
            result = &*owned_decompilation;
        }
        GeneratedFunctionArtifact artifact;
        artifact.source = result->c_source;
        artifact.signature = function_signature_for_source(function, result->c_source);
        artifact.high_pcode = result->high_pcode;
        const auto data_objects = project_state_.facade->query()->data_objects();
        std::map<std::uint32_t, std::string> value_labels;
        std::map<std::uint32_t, std::vector<std::string>> value_uses;
        for (const auto& varnode : result->varnode_provenance)
            value_labels.emplace(varnode.create_index, high_pcode_value_label(varnode));
        for (const auto& operation : result->pcode_provenance)
            for (const auto input : operation.input_varnodes)
                value_uses[input].push_back(high_pcode_operation_id(operation.sequence));
        for (const auto& varnode : result->varnode_provenance) {
            JsonValue::Array uses;
            for (const auto& use : value_uses[varnode.create_index])
                uses.emplace_back(use);
            std::optional<std::string> symbol_id;
            std::string symbol_name = varnode.high_variable_name;
            std::optional<std::string> display_type;
            if (!varnode.high_variable_name.empty() && (varnode.space == "ram" || varnode.space == "register" ||
                                                        varnode.space == "stack" || varnode.space == "unique")) {
                const bool global = varnode.space == "ram";
                symbol_id =
                    global ? global_symbol_id(varnode.space, varnode.offset)
                           : function.key.entity.value() +
                                 (varnode.space == "stack" || varnode.space == "unique" ? ".local." : ".parameter.") +
                                 std::to_string(varnode.create_index);
                if (global) {
                    if (const auto rename = source_state_.global_renames.find(*symbol_id);
                        rename != source_state_.global_renames.end())
                        symbol_name = rename->second.second;
                } else {
                    // One source rename applies to every SSA varnode sharing the HighVariable's old identifier.
                    for (const auto& [renamed_id, rename] : source_state_.variable_renames)
                        if (renamed_id.starts_with(function.key.entity.value() + ".") &&
                            rename.first == varnode.high_variable_name) {
                            symbol_name = rename.second;
                            break;
                        }
                }

                std::string type_id;
                if (global) {
                    const core::Address address{core::AddressSpaceId{varnode.space}, varnode.offset};
                    const auto data_object = std::ranges::find_if(
                        data_objects, [&](const auto& candidate) { return candidate.range.start == address; });
                    if (data_object != data_objects.end())
                        type_id = data_object->type.value();
                    if (const auto type = source_state_.global_type_overrides.find(*symbol_id);
                        type != source_state_.global_type_overrides.end())
                        type_id = type->second;
                    if (type_id.empty())
                        type_id = primitive_global_type_id(varnode.size);
                } else {
                    const auto variable = std::ranges::find_if(function.variables, [&](const auto& candidate) {
                        return candidate.name == varnode.high_variable_name || candidate.name == symbol_name;
                    });
                    if (variable != function.variables.end()) {
                        type_id = variable->type.value();
                    } else if (function.signature) {
                        const auto parameter =
                            std::ranges::find_if(function.signature->parameters, [&](const auto& candidate) {
                                return candidate.name == varnode.high_variable_name || candidate.name == symbol_name;
                            });
                        if (parameter != function.signature->parameters.end())
                            type_id = parameter->type.value();
                    }
                }
                if (!type_id.empty())
                    display_type = type_name_for_id(type_id);
            }
            auto value = object({
                                    {"id", high_pcode_value_id(varnode.create_index)},
                                    {"label", value_labels.at(varnode.create_index)},
                                    {"kind", high_pcode_value_kind(varnode)},
                                    {"space", varnode.space},
                                    {"offset", address_string(varnode.offset)},
                                    {"size", static_cast<std::int64_t>(varnode.size)},
                                    {"uses", std::move(uses)},
                                })
                             .object();
            if (!varnode.high_variable_name.empty())
                value.emplace("highVariable", varnode.high_variable_name);
            if (symbol_id) {
                // Keep the native storage provenance tied to the exact source symbol token so DAP can
                // map image RAM, register, and stack locations without treating C names as registers.
                value.emplace("symbolId", *symbol_id);
                value.emplace("symbolName", symbol_name);
                if (display_type)
                    value.emplace("displayType", *display_type);
            }
            if (varnode.defining_op)
                value.emplace("definingOperationId", high_pcode_operation_id(*varnode.defining_op));
            artifact.high_pcode_values.emplace_back(JsonValue{std::move(value)});
        }
        for (const auto& operation : result->pcode_provenance) {
            JsonValue::Array inputs;
            std::string display = operation.opcode;
            if (!operation.input_varnodes.empty())
                display += " ";
            for (std::size_t index = 0; index < operation.input_varnodes.size(); ++index) {
                if (index != 0)
                    display += ", ";
                const auto label = value_labels.find(operation.input_varnodes[index]);
                display +=
                    label == value_labels.end() ? high_pcode_value_id(operation.input_varnodes[index]) : label->second;
                inputs.emplace_back(high_pcode_value_id(operation.input_varnodes[index]));
            }
            if (operation.output_varnode) {
                const auto label = value_labels.find(*operation.output_varnode);
                display += " -> ";
                display += label == value_labels.end() ? high_pcode_value_id(*operation.output_varnode) : label->second;
            }
            JsonValue::Array clang_nodes;
            for (const auto node : operation.clang_node_ids)
                clang_nodes.emplace_back(static_cast<std::int64_t>(node));
            artifact.high_pcode_operations.push_back(object({
                {"id", high_pcode_operation_id(operation.sequence)},
                {"opcode", operation.opcode},
                {"opcodeValue", static_cast<std::int64_t>(operation.opcode_value)},
                {"address", address_string(operation.address)},
                {"addressSpace", operation.address_space},
                {"category", high_pcode_operation_category(operation.opcode)},
                {"inputs", std::move(inputs)},
                {"output",
                 operation.output_varnode ? JsonValue{high_pcode_value_id(*operation.output_varnode)} : JsonValue{}},
                {"display", std::move(display)},
                {"clangNodeIds", std::move(clang_nodes)},
            }));
        }
        for (const auto& instruction : result->instruction_provenance) {
            JsonValue::Array operations;
            for (const auto sequence : instruction.pcode_operations)
                operations.emplace_back(high_pcode_operation_id(sequence));
            artifact.high_pcode_instructions.push_back(object({
                {"address", address_string(instruction.address)},
                {"length", static_cast<std::int64_t>(instruction.length)},
                {"operations", std::move(operations)},
            }));
        }
        if (artifact.source.empty())
            throw RpcError{-32001, "Decompiler returned empty C source for " + function.key.entity.value()};
        for (const auto& [variable_id, rename] : source_state_.variable_renames)
            if (variable_id.starts_with(function.key.entity.value() + "."))
                artifact.source = replace_identifier(std::move(artifact.source), rename.first, rename.second);
        for (const auto& [global_id, rename] : source_state_.global_renames) {
            static_cast<void>(global_id);
            artifact.source = replace_identifier(std::move(artifact.source), rename.first, rename.second);
        }
        if (const auto rename = source_state_.function_renames.find(function.key.entity.value());
            rename != source_state_.function_renames.end())
            artifact.source =
                replace_identifier(std::move(artifact.source), rename->second.first, rename->second.second);

        std::map<std::string, GeneratedGlobalSymbol> globals;
        for (const auto& node : result->markup_nodes) {
            if (!node.varnode_ref)
                continue;
            const auto varnode = std::ranges::find_if(result->varnode_provenance, [&](const auto& candidate) {
                return candidate.create_index == *node.varnode_ref;
            });
            if (varnode == result->varnode_provenance.end() || varnode->space != "ram" ||
                varnode->high_variable_name.empty())
                continue;
            const auto id = global_symbol_id(varnode->space, varnode->offset);
            const auto rename = source_state_.global_renames.find(id);
            const auto name =
                rename == source_state_.global_renames.end() ? varnode->high_variable_name : rename->second.second;
            std::string type_id;
            const core::Address address{core::AddressSpaceId{varnode->space}, varnode->offset};
            // Only an object's first byte has its declared object type; interior addresses need width fallback.
            const auto data_object = std::ranges::find_if(
                data_objects, [&](const auto& candidate) { return candidate.range.start == address; });
            if (data_object != data_objects.end())
                type_id = data_object->type.value();
            globals.try_emplace(id, GeneratedGlobalSymbol{id, name, std::move(type_id), varnode->space, varnode->offset,
                                                          varnode->size});
        }
        for (auto& [unused, global] : globals) {
            static_cast<void>(unused);
            artifact.globals.push_back(std::move(global));
        }

        // The own declaration header carries the function's type dependencies.
        // Add only directly called function headers to avoid duplicate type includes.
        const auto callees = called_functions(function);
        const auto own_header =
            GeneratedSourceRepository::function_source_relative_path(function, ".h").generic_string();
        std::string includes = "#include \"" + own_header + "\"\n";
        std::set<std::string> included_headers{own_header};
        for (const auto* callee : callees) {
            const auto callee_header = GeneratedSourceRepository::function_source_relative_path(*callee, ".h");
            const auto include_path = callee_header.generic_string();
            if (included_headers.insert(include_path).second)
                includes += "#include \"" + include_path + "\"\n";
        }
        if (!artifact.globals.empty() && included_headers.insert("globals/default.h").second)
            includes += "#include \"globals/default.h\"\n";
        includes.push_back('\n');
        // Markup belongs to the C body; header paths can repeat callee identifiers.
        const auto source_body_offset = includes.size();
        artifact.source = includes + artifact.source;
        auto function_declaration_search_start = source_body_offset;
        if (artifact.signature) {
            const auto comments = function_comment_text(*artifact.signature);
            if (!comments.empty()) {
                const auto name_offset = artifact.source.find(function.name, source_body_offset);
                if (name_offset != std::string::npos) {
                    const auto line_start = artifact.source.rfind('\n', name_offset);
                    const auto insertion = line_start == std::string::npos ? source_body_offset : line_start + 1U;
                    artifact.source.insert(insertion, comments);
                    function_declaration_search_start = insertion + comments.size();
                }
            }
        }

        std::vector<std::size_t> line_starts{0};
        for (std::size_t index = 0; index < artifact.source.size(); ++index)
            if (artifact.source[index] == '\n')
                line_starts.push_back(index + 1);
        const auto position = [&line_starts](std::size_t offset) {
            const auto iterator = std::upper_bound(line_starts.begin(), line_starts.end(), offset);
            const auto line = static_cast<std::uint32_t>(std::distance(line_starts.begin(), iterator) - 1);
            return std::pair{line, static_cast<std::uint32_t>(offset - line_starts[line])};
        };
        const auto range_for = [&position](std::size_t start, std::size_t end) {
            const auto [start_line, start_character] = position(start);
            const auto [end_line, end_character] = position(end);
            return source_range(start_line, start_character, end_line, end_character);
        };
        std::map<std::string, std::pair<std::size_t, std::size_t>> token_ranges;
        std::map<std::uint64_t, std::pair<std::size_t, std::size_t>> node_ranges;
        std::map<std::uint64_t, std::pair<std::size_t, std::size_t>> source_anchor_ranges;
        std::size_t search_cursor = function_declaration_search_start;
        std::size_t statement_search_cursor = function_declaration_search_start;
        for (const auto& node : result->markup_nodes) {
            if (node.content.empty())
                continue;
            auto effective_content = node.content;
            for (const auto& [variable_id, rename] : source_state_.variable_renames)
                if (variable_id.starts_with(function.key.entity.value() + "."))
                    effective_content = replace_identifier(std::move(effective_content), rename.first, rename.second);
            for (const auto& [global_id, rename] : source_state_.global_renames) {
                static_cast<void>(global_id);
                effective_content = replace_identifier(std::move(effective_content), rename.first, rename.second);
            }
            if (const auto rename = source_state_.function_renames.find(function.key.entity.value());
                rename != source_state_.function_renames.end())
                effective_content =
                    replace_identifier(std::move(effective_content), rename->second.first, rename->second.second);

            // Keep a separate source range for each native Clang statement. Debug-only instruction coverage uses
            // this range, while semantic instruction mappings below continue to use their original token origins.
            if (node.statement_id) {
                auto statement_start = artifact.source.find(effective_content, statement_search_cursor);
                if (statement_start == std::string::npos)
                    statement_start = artifact.source.find(effective_content, function_declaration_search_start);
                if (statement_start != std::string::npos) {
                    const auto statement_end = statement_start + effective_content.size();
                    statement_search_cursor = statement_end;
                    auto [range, inserted] =
                        source_anchor_ranges.try_emplace(*node.statement_id, std::pair{statement_start, statement_end});
                    if (!inserted) {
                        range->second.first = std::min(range->second.first, statement_start);
                        range->second.second = std::max(range->second.second, statement_end);
                    }
                }
            }
            if (node.originating_addresses.empty())
                continue;
            auto start = artifact.source.find(effective_content, search_cursor);
            if (start == std::string::npos)
                start = artifact.source.find(effective_content, function_declaration_search_start);
            if (start == std::string::npos)
                continue;
            const auto end = start + effective_content.size();
            search_cursor = end;
            node_ranges[node.id] = {start, end};
            for (const auto address : node.originating_addresses) {
                auto& range = token_ranges[address_string(address)];
                if (range.second == 0 || start < range.first)
                    range.first = start;
                range.second = std::max(range.second, end);
            }
        }
        // Emit selectable tokens and statement anchors so the editor can resolve both variable tokens
        // and multi-token expressions without duplicating the entire markup tree in source maps.
        for (const auto& node : result->markup_nodes) {
            if (!node.selectable && !node.varnode_ref && !node.primary_operation_ref && node.element != "statement")
                continue;
            const auto range = node_ranges.find(node.id);
            if (range == node_ranges.end())
                continue;
            JsonValue::Array operation_ids;
            if (!node.primary_operation_ref && !node.varnode_ref)
                for (const auto sequence : node.operation_refs)
                    operation_ids.emplace_back(high_pcode_operation_id(sequence));
            JsonValue::Object mapping{{"id", static_cast<std::int64_t>(node.id)},
                                      {"element", node.element},
                                      {"range", range_for(range->second.first, range->second.second)},
                                      {"selectable", node.selectable},
                                      {"operationIds", std::move(operation_ids)}};
            if (node.parent_id)
                mapping.emplace("parentId", static_cast<std::int64_t>(*node.parent_id));
            if (node.primary_operation_ref)
                mapping.emplace("primaryOperationId", high_pcode_operation_id(*node.primary_operation_ref));
            if (node.varnode_ref)
                mapping.emplace("valueId", high_pcode_value_id(*node.varnode_ref));
            artifact.high_pcode_source_nodes.emplace_back(std::move(mapping));
        }
        const auto function_markup =
            std::ranges::find_if(result->markup_nodes, [](const auto& node) { return node.element == "function"; });
        if (function_markup != result->markup_nodes.end()) {
            auto declaration_end = artifact.source.find('\n', function_declaration_search_start);
            if (declaration_end == std::string::npos)
                declaration_end = artifact.source.size();
            if (declaration_end > function_declaration_search_start)
                source_anchor_ranges.try_emplace(function_markup->id,
                                                 std::pair{function_declaration_search_start, declaration_end});
        }
        std::set<std::string> mapped_addresses;
        std::set<std::string> mapped_source_addresses;
        for (const auto& provenance : result->instruction_provenance) {
            const auto address = address_string(provenance.address);
            mapped_addresses.insert(address);
            const auto token = token_ranges.find(address);
            if (token == token_ranges.end())
                continue;
            JsonValue::Array addresses{JsonValue{address}};
            mapped_source_addresses.insert(address);
            // ReCode's Clang branch token is attached to the conditional jump,
            // while x86 emits the comparison immediately before it. Carry that
            // neighboring CMP/TEST address into the same source range so a C
            // condition selects the instruction users actually expect.
            const auto current_instruction = query_state_.instruction_index_by_address.find(
                core::Address{function.key.entry.space, provenance.address});
            const auto is_branch = current_instruction != query_state_.instruction_index_by_address.end() &&
                                   (query_state_.instructions[current_instruction->second].mnemonic.starts_with("J") ||
                                    query_state_.instructions[current_instruction->second].mnemonic.starts_with("B"));
            if (is_branch) {
                const auto function_index = query_state_.function_index_by_entry.find(function.key.entry);
                std::optional<std::size_t> previous;
                if (function_index != query_state_.function_index_by_entry.end())
                    for (const auto instruction_index :
                         query_state_.function_instruction_indices[function_index->second]) {
                        const auto& candidate = query_state_.instructions[instruction_index];
                        if (candidate.key.address.offset < provenance.address &&
                            (candidate.mnemonic == "CMP" || candidate.mnemonic == "TEST" ||
                             candidate.mnemonic == "TST") &&
                            (!previous ||
                             candidate.key.address.offset > query_state_.instructions[*previous].key.address.offset))
                            previous = instruction_index;
                    }
                if (previous) {
                    const auto previous_address = address_string(query_state_.instructions[*previous].key.address);
                    if (!std::ranges::any_of(addresses,
                                             [&](const auto& value) { return value.string() == previous_address; }))
                        addresses.emplace_back(previous_address);
                    mapped_source_addresses.insert(previous_address);
                }
            }
            artifact.instruction_mappings.push_back(object({
                {"range", range_for(token->second.first, token->second.second)},
                {"functionId", function.key.entity.value()},
                {"addresses", std::move(addresses)},
            }));
        }
        for (const auto& mapping : result->debug_instruction_mappings) {
            const auto source_anchor = source_anchor_ranges.find(mapping.source_anchor_id);
            if (source_anchor == source_anchor_ranges.end())
                continue;
            const auto address = address_string(mapping.address);
            const auto range = range_for(source_anchor->second.first, source_anchor->second.second);
            if (mapping.kind == core::DecompilationDebugMappingKind::coverage) {
                if (!mapped_source_addresses.contains(address))
                    artifact.instruction_coverage_mappings.push_back(
                        object({{"range", range}, {"functionId", function.key.entity.value()}, {"address", address}}));
                continue;
            }
            if (mapped_source_addresses.insert(address).second) {
                artifact.instruction_mappings.push_back(object({{"range", range},
                                                                {"functionId", function.key.entity.value()},
                                                                {"addresses", JsonValue::Array{address}}}));
            }
        }
        if (artifact.instruction_mappings.empty() && !mapped_addresses.empty() &&
            result->debug_instruction_mappings.empty()) {
            const auto last_line = static_cast<std::uint32_t>(line_starts.size() - 1);
            artifact.instruction_mappings.push_back(object({
                {"range", source_range(0, 0, last_line + 1, 0)},
                {"functionId", function.key.entity.value()},
                {"addresses",
                 [&mapped_addresses] {
                     JsonValue::Array values;
                     for (const auto& address : mapped_addresses)
                         values.emplace_back(address);
                     return values;
                 }()},
            }));
        }
        const auto function_name_offset = artifact.source.find(function.name, function_declaration_search_start);
        if (artifact.signature)
            append_function_comment_entries(artifact.entries, function, *artifact.signature, artifact.source);
        append_function_prototype_name_entry(artifact.entries, function, artifact.source,
                                             function_declaration_search_start);
        append_function_signature_type_entries(artifact.entries, function, artifact.source, artifact.signature,
                                               function_declaration_search_start, true);
        // Keep precise parameter/type mappings first; the function declaration is the fallback edit target.
        append_function_prototype_range_entry(artifact.entries, function, artifact.source,
                                              function_declaration_search_start);
        // Preserve call-site identity in the same source-map entries used by
        // the mock backend.  The decompiler's `funcname` nodes carry the
        // rendered token and the originating call address, while the projected
        // callee supplies the stable entity ID needed by F12 navigation.
        for (const auto& node : result->markup_nodes) {
            if (node.element != "funcname")
                continue;
            const auto range = node_ranges.find(node.id);
            if (range == node_ranges.end())
                continue;
            const auto callee = std::ranges::find_if(callees, [&](const auto* candidate) {
                return node.content == GeneratedSourceRepository::function_source_name(*candidate) ||
                       node.content == candidate->name;
            });
            if (callee == callees.end())
                continue;
            artifact.entries.push_back(object({{"range", range_for(range->second.first, range->second.second)},
                                               {"entityType", "function"},
                                               {"entityId", (*callee)->key.entity.value()},
                                               {"name", node.content}}));
        }
        // Some decompiler providers omit `funcname` markup for a direct call
        // even though the generated source and include graph identify it.
        // Recover those call entries from the rendered body so F12 remains
        // deterministic for every address-derived FUN_* token.
        const auto body_start = artifact.source.find('{', function_name_offset);
        const auto is_identifier_character = [](char value) {
            return std::isalnum(static_cast<unsigned char>(value)) || value == '_';
        };
        const auto has_function_entry = [&](std::size_t start, std::size_t end, std::string_view entity_id) {
            return std::ranges::any_of(artifact.entries, [&](const auto& entry) {
                return entry.at("entityType").string() == "function" && entry.at("entityId").string() == entity_id &&
                       entry.at("range").at("startLine").integer() == position(start).first &&
                       entry.at("range").at("startCharacter").integer() == position(start).second &&
                       entry.at("range").at("endLine").integer() == position(end).first &&
                       entry.at("range").at("endCharacter").integer() == position(end).second;
            });
        };
        if (body_start != std::string::npos) {
            for (const auto* callee : callees) {
                const std::array<std::string, 2> candidate_names{
                    GeneratedSourceRepository::function_source_name(*callee), callee->name};
                for (const auto& candidate_name : candidate_names) {
                    if (candidate_name.empty())
                        continue;
                    std::size_t search = body_start;
                    while ((search = artifact.source.find(candidate_name, search)) != std::string::npos) {
                        const auto end = search + candidate_name.size();
                        const bool bounded =
                            (search == 0 || !is_identifier_character(artifact.source[search - 1])) &&
                            (end == artifact.source.size() || !is_identifier_character(artifact.source[end]));
                        if (bounded && !has_function_entry(search, end, callee->key.entity.value()))
                            artifact.entries.push_back(object({
                                {"range", range_for(search, end)},
                                {"entityType", "function"},
                                {"entityId", callee->key.entity.value()},
                                {"name", candidate_name},
                            }));
                        search = end;
                    }
                }
            }
        }

        // Maps decompiler field tokens in function bodies to their stable type-field IDs so
        // native context actions can rename or retype `object->field` occurrences directly.
        const auto type_descriptors = project_state_.facade ? project_state_.facade->query()->data_types()
                                                            : std::vector<core::DataTypeDescriptor>{};
        const auto find_field_in_type = [&](std::string root_type_id, std::string_view field_name,
                                            std::optional<std::int64_t> field_offset)
            -> std::optional<std::tuple<std::string, std::string, std::string, std::string>> {
            std::set<std::string> visited;
            while (!root_type_id.empty() && visited.insert(root_type_id).second) {
                const auto type = std::ranges::find_if(
                    type_descriptors, [&](const auto& candidate) { return candidate.id == root_type_id; });
                if (type == type_descriptors.end())
                    return std::nullopt;
                if (type->kind == core::DataTypeKind::structure || type->kind == core::DataTypeKind::union_type) {
                    const auto field = std::ranges::find_if(type->fields, [&](const auto& candidate) {
                        return candidate.name == field_name &&
                               (!field_offset || candidate.offset == static_cast<std::uint32_t>(*field_offset));
                    });
                    if (field != type->fields.end())
                        return std::tuple{type->id, field->id, field->name, field->type_id};
                    return std::nullopt;
                }
                if (type->kind != core::DataTypeKind::pointer && type->kind != core::DataTypeKind::array &&
                    type->kind != core::DataTypeKind::typedef_type)
                    return std::nullopt;
                root_type_id = type->element_type;
            }
            return std::nullopt;
        };
        const auto node_by_id = [&] {
            std::map<std::uint64_t, const core::DecompilationMarkupNode*> result_nodes;
            for (const auto& node : result->markup_nodes)
                result_nodes.emplace(node.id, &node);
            return result_nodes;
        }();
        const auto variable_type_for_node =
            [&](const core::DecompilationMarkupNode& field_node) -> std::optional<std::string> {
            const core::DecompilationMarkupNode* current = &field_node;
            while (current != nullptr) {
                if (current->varnode_ref) {
                    const auto provenance =
                        std::ranges::find_if(result->varnode_provenance, [&](const auto& candidate) {
                            return candidate.create_index == *current->varnode_ref;
                        });
                    if (provenance != result->varnode_provenance.end()) {
                        if (function.signature) {
                            const auto parameter =
                                std::ranges::find_if(function.signature->parameters, [&](const auto& candidate) {
                                    return candidate.name == provenance->high_variable_name;
                                });
                            if (parameter != function.signature->parameters.end())
                                return parameter->type.value();
                        }
                        const auto variable = std::ranges::find_if(function.variables, [&](const auto& candidate) {
                            return candidate.name == provenance->high_variable_name;
                        });
                        if (variable != function.variables.end())
                            return variable->type.value();
                    }
                }
                if (!current->parent_id)
                    break;
                const auto parent = node_by_id.find(*current->parent_id);
                if (parent == node_by_id.end())
                    break;
                current = parent->second;
            }
            return std::nullopt;
        };
        for (const auto& node : result->markup_nodes) {
            if (node.element != "field" || node.content.empty())
                continue;
            const auto range = node_ranges.find(node.id);
            if (range == node_ranges.end())
                continue;
            auto field = variable_type_for_node(node).and_then(
                [&](const auto& type_id) { return find_field_in_type(type_id, node.content, node.field_offset); });
            if (!field) {
                for (const auto& type : type_descriptors) {
                    if (type.kind != core::DataTypeKind::structure && type.kind != core::DataTypeKind::union_type)
                        continue;
                    field = find_field_in_type(type.id, node.content, node.field_offset);
                    if (field)
                        break;
                }
            }
            if (!field)
                continue;
            const auto& [owner_type_id, field_id, field_name, field_type_id] = *field;
            artifact.entries.push_back(object({{"range", range_for(range->second.first, range->second.second)},
                                               {"entityType", "field"},
                                               {"entityId", field_id},
                                               {"name", field_name},
                                               {"typeId", field_type_id},
                                               {"parentTypeId", owner_type_id},
                                               {"ownerTypeId", owner_type_id},
                                               {"fieldId", field_id}}));
        }
        const auto parameter_open = function_name_offset == std::string::npos
                                        ? std::string::npos
                                        : artifact.source.find('(', function_name_offset + function.name.size());
        const auto parameter_close =
            parameter_open == std::string::npos ? std::string::npos : artifact.source.find(')', parameter_open);
        if (parameter_open != std::string::npos && parameter_close != std::string::npos) {
            // Native decompilation can print a reliable C declaration while
            // the projected FunctionSignature is still empty. Recover the
            // final identifier in each declaration parameter so F2 resolves
            // the parameter instead of falling back to the function entity.
            const auto declaration = artifact.source.substr(parameter_open + 1, parameter_close - parameter_open - 1);
            const std::regex identifier_before_separator("([A-Za-z_][A-Za-z0-9_]*)\\s*(?:,|$)");
            std::size_t ordinal = 0;
            for (std::sregex_iterator iterator(declaration.begin(), declaration.end(), identifier_before_separator),
                 end;
                 iterator != end; ++iterator, ++ordinal) {
                const auto parameter_name = (*iterator)[1].str();
                const auto effective_name = [&] {
                    const auto id = function.key.entity.value() + ".parameter." + std::to_string(ordinal);
                    if (const auto rename = source_state_.variable_renames.find(id);
                        rename != source_state_.variable_renames.end())
                        return rename->second.second;
                    return parameter_name;
                }();
                const auto name_offset = artifact.source.find(effective_name, parameter_open + 1);
                if (name_offset == std::string::npos || name_offset >= parameter_close)
                    continue;
                const auto id = function.key.entity.value() + ".parameter." + std::to_string(ordinal);
                source_state_.parameter_symbol_names[id] = effective_name;
                artifact.entries.push_back(object({
                    {"range", range_for(name_offset, name_offset + effective_name.size())},
                    {"entityType", "parameter"},
                    {"entityId", id},
                    {"name", effective_name},
                }));
            }
        }
        for (const auto& variable : function.variables) {
            std::size_t variable_cursor = 0;
            while ((variable_cursor = artifact.source.find(variable.name, variable_cursor)) != std::string::npos) {
                const auto end = variable_cursor + variable.name.size();
                const auto left = variable_cursor == 0 ? '\0' : artifact.source[variable_cursor - 1];
                const auto right = end == artifact.source.size() ? '\0' : artifact.source[end];
                const auto identifier_character = [](char character) {
                    return std::isalnum(static_cast<unsigned char>(character)) || character == '_';
                };
                if ((left == '\0' || !identifier_character(left)) && (right == '\0' || !identifier_character(right))) {
                    const auto is_parameter =
                        function.signature &&
                        std::ranges::any_of(function.signature->parameters,
                                            [&](const auto& parameter) { return parameter.name == variable.name; });
                    artifact.entries.push_back(object({
                        {"range", range_for(variable_cursor, end)},
                        {"entityType", is_parameter ? "parameter" : "local"},
                        {"entityId", variable.id.value()},
                        {"name", variable.name},
                    }));
                }
                variable_cursor = end;
            }
        }
        if (function.signature) {
            for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
                const auto& parameter = function.signature->parameters[index];
                std::size_t parameter_cursor = 0;
                const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                while ((parameter_cursor = artifact.source.find(parameter.name, parameter_cursor)) !=
                       std::string::npos) {
                    const auto end = parameter_cursor + parameter.name.size();
                    artifact.entries.push_back(object({
                        {"range", range_for(parameter_cursor, end)},
                        {"entityType", "parameter"},
                        {"entityId", parameter_id},
                        {"name", parameter.name},
                    }));
                    parameter_cursor = end;
                }
            }
        }
        for (const auto& node : result->markup_nodes) {
            if (!node.varnode_ref)
                continue;
            const auto varnode = std::ranges::find_if(result->varnode_provenance, [&](const auto& candidate) {
                return candidate.create_index == *node.varnode_ref;
            });
            if (varnode == result->varnode_provenance.end() || varnode->high_variable_name.empty())
                continue;
            const bool global = varnode->space == "ram";
            std::optional<std::size_t> parameter_ordinal;
            if (!global && artifact.signature) {
                for (std::size_t index = 0; index < artifact.signature->parameters.size(); ++index) {
                    const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                    const auto rename = source_state_.variable_renames.find(parameter_id);
                    const auto& parameter_name = artifact.signature->parameters[index].name;
                    const auto effective_name =
                        rename == source_state_.variable_renames.end() ? parameter_name : rename->second.second;
                    if (varnode->high_variable_name == parameter_name ||
                        varnode->high_variable_name == effective_name) {
                        parameter_ordinal = index;
                        break;
                    }
                }
            }
            const bool parameter = parameter_ordinal.has_value();
            const auto symbol_id = global ? global_symbol_id(varnode->space, varnode->offset)
                                          : function.key.entity.value() + (parameter ? ".parameter." : ".local.") +
                                                std::to_string(parameter ? *parameter_ordinal : varnode->create_index);
            const auto global_rename =
                global ? source_state_.global_renames.find(symbol_id) : source_state_.global_renames.end();
            const auto variable_rename =
                global ? source_state_.variable_renames.end() : source_state_.variable_renames.find(symbol_id);
            const auto symbol_name =
                global ? (global_rename == source_state_.global_renames.end() ? varnode->high_variable_name
                                                                              : global_rename->second.second)
                       : (variable_rename == source_state_.variable_renames.end() ? varnode->high_variable_name
                                                                                  : variable_rename->second.second);
            if (global)
                source_state_.global_symbol_names.try_emplace(symbol_id, varnode->high_variable_name);
            else
                source_state_.parameter_symbol_names[symbol_id] = symbol_name;
            const auto range = node_ranges.find(node.id);
            if (range == node_ranges.end())
                continue;
            artifact.entries.push_back(object({
                {"range", range_for(range->second.first, range->second.second)},
                {"entityType", global      ? "global"
                               : parameter ? "parameter"
                                           : "local"},
                {"entityId", symbol_id},
                {"name", symbol_name},
            }));
        }
        return source_state_.repository.get_or_create_artifact(cache_key, [&] { return std::move(artifact); });
    }

    /// Adds exact declaration-token source-map entries so generated C++ parameter names resolve to stable IDs.
    /// @param entries Source-map entries to extend; this method appends one entry for each mapped parameter name.
    /// @param function Function that owns the parameter identities.
    /// @param source Generated declaration text used to calculate the token ranges.
    /// @param signature Signature whose parameter order and types define stable ordinal IDs.
    void append_function_parameter_name_entries(JsonValue::Array& entries, const core::FunctionSnapshot& function,
                                                std::string_view source,
                                                const std::optional<core::FunctionSignature>& signature) const {
        if (!signature || signature->parameters.empty())
            return;
        const auto name_offset = source.find(function.name);
        if (name_offset == std::string_view::npos)
            return;
        const auto open = source.find('(', name_offset + function.name.size());
        const auto close = open == std::string_view::npos ? std::string_view::npos : source.find(')', open + 1U);
        if (open == std::string_view::npos || close == std::string_view::npos)
            return;

        auto segment_start = open + 1U;
        for (std::size_t index = 0; index < signature->parameters.size(); ++index) {
            const auto comma = source.find(',', segment_start);
            const auto segment_end = comma == std::string_view::npos || comma > close ? close : comma;
            const auto segment = source.substr(segment_start, segment_end - segment_start);
            const auto& parameter = signature->parameters[index];
            const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
            const auto rename = source_state_.variable_renames.find(parameter_id);
            const auto& effective_name =
                rename == source_state_.variable_renames.end() ? parameter.name : rename->second.second;
            if (const auto name_position = find_identifier(segment, effective_name)) {
                const auto [start_line, start_character] = source_position(source, segment_start + *name_position);
                const auto [end_line, end_character] =
                    source_position(source, segment_start + *name_position + effective_name.size());
                entries.push_back(object({{"range", source_range(start_line, start_character, end_line, end_character)},
                                          {"entityType", "parameter"},
                                          {"entityId", parameter_id},
                                          {"name", effective_name},
                                          {"typeId", parameter.type.value()},
                                          {"ownerTypeId", function.key.entity.value()}}));
            }
            segment_start = segment_end + 1U;
        }
    }

    /// Produces the matching readonly function declaration header.
    [[nodiscard]] std::string generated_function_header(const core::FunctionSnapshot& function, std::string_view source,
                                                        const std::optional<core::FunctionSignature>& signature) const {
        const auto type_includes = function_type_header_includes(function, source);
        std::string header = "#pragma once\n\n";
        for (const auto& include_path : type_includes)
            header += "#include \"" + include_path + "\"\n";
        if (!type_includes.empty())
            header.push_back('\n');

        const auto open_brace = source.find('{');
        if (open_brace != std::string::npos) {
            auto line_end = open_brace;
            while (line_end != 0) {
                const auto line_start = source.rfind('\n', line_end - 1U);
                const auto content_start = line_start == std::string::npos ? 0U : line_start + 1U;
                auto declaration = std::string(source.substr(content_start, line_end - content_start));
                while (!declaration.empty() && std::isspace(static_cast<unsigned char>(declaration.front())))
                    declaration.erase(declaration.begin());
                while (!declaration.empty() && std::isspace(static_cast<unsigned char>(declaration.back())))
                    declaration.pop_back();
                if (!declaration.empty())
                    return header + (signature ? function_comment_text(*signature) : std::string{}) + declaration +
                           ";\n";
                if (line_start == std::string::npos)
                    break;
                line_end = line_start;
            }
        }
        return header + (signature ? function_comment_text(*signature) : std::string{}) + "void " + function.name +
               "();\n";
    }

    /// Creates a source-map DTO for a known function document without searching every function path.
    [[nodiscard]] JsonValue generated_function_source_map(const core::FunctionSnapshot& function, std::string_view path,
                                                          bool include_high_pcode_source_nodes = false) const {
        JsonValue::Array entries;
        JsonValue::Array mappings;
        JsonValue::Array coverage_mappings;
        const auto& artifact = generated_function_artifact(function);
        if (std::filesystem::path(path).extension() == ".h") {
            const auto header = generated_function_header(function, artifact.source, artifact.signature);
            const auto comments = artifact.signature ? function_comment_text(*artifact.signature) : std::string{};
            const auto comments_offset = comments.empty() ? std::string::npos : header.find(comments);
            const auto declaration_search_start =
                comments_offset == std::string::npos ? 0U : comments_offset + comments.size();
            if (artifact.signature) {
                append_function_comment_entries(entries, function, *artifact.signature, header);
            }
            append_function_prototype_name_entry(entries, function, header, declaration_search_start);
            append_function_signature_type_entries(entries, function, header, artifact.signature,
                                                   declaration_search_start, true);
            append_function_prototype_range_entry(entries, function, header, declaration_search_start);
        } else {
            entries = artifact.entries;
            // Refresh the declaration parameter ranges from the signature snapshot as a stable F2 fallback.
            append_function_parameter_name_entries(entries, function, artifact.source,
                                                   artifact.signature ? artifact.signature : function.signature);
            mappings = artifact.instruction_mappings;
            coverage_mappings = artifact.instruction_coverage_mappings;
        }
        JsonValue::Object response{{"documentPath", std::string{path}},
                                   {"sourceVersion", static_cast<std::int64_t>(source_version())},
                                   {"entries", std::move(entries)},
                                   {"instructionMappings", std::move(mappings)},
                                   {"instructionCoverageMappings", std::move(coverage_mappings)}};
        if (include_high_pcode_source_nodes && std::filesystem::path(path).extension() == ".cpp")
            response.emplace("highPcodeSourceNodes", artifact.high_pcode_source_nodes);
        return JsonValue{std::move(response)};
    }

    /// Builds one source-map response through the source-mapping service while borrowing canonical project snapshots.
    [[nodiscard]] JsonValue source_map(const JsonValue& params) const {
        const auto path = required_string(params, "documentPath");
        const auto* include_high_pcode_source_nodes = params.find("includeHighPcodeSourceNodes");
        if (include_high_pcode_source_nodes != nullptr && !include_high_pcode_source_nodes->is_boolean())
            throw RpcError{-32602, "includeHighPcodeSourceNodes must be boolean"};

        const auto query = project_state_.facade ? project_state_.facade->query() : nullptr;
        const auto data_type_files = query ? query->data_type_files() : std::vector<core::DataTypeFileBinding>{};
        const source::SourceMappingContext context{
            .project_root = project_state_.descriptor.rootPath,
            .source_version = source_version(),
            .project_open = query != nullptr,
            .data_type_files = std::span<const core::DataTypeFileBinding>{data_type_files},
            .functions = std::span<const core::FunctionSnapshot>{query_state_.functions},
            .find_type =
                [query](std::string_view type_id) {
                    return query ? query->data_type(type_id) : std::optional<core::DataTypeDescriptor>{};
                },
            .render_type_file =
                [this](const auto& types, std::string_view relative_path) {
                    return generated_type_file(types, relative_path);
                },
            .global_entries =
                [this] {
                    if (source_state_.repository.generated_global_symbols().empty())
                        source_state_.repository.set_generated_global_symbols(collect_generated_global_symbols());
                    return generated_global_source_entries(source_state_.repository.generated_global_symbols());
                },
            .function_entries =
                [this](const auto& function, std::string_view document_path, bool include_pcode) {
                    return generated_function_source_map(function, document_path, include_pcode);
                }};
        return source::SourceMappingService::map(
            path, include_high_pcode_source_nodes != nullptr && include_high_pcode_source_nodes->boolean(), context);
    }
    /// Resolves one static instruction address through semantic mappings, then debugger-only coverage as a fallback.
    [[nodiscard]] JsonValue source_resolve_address(const JsonValue& params) const {
        if (!project_state_.facade)
            throw RpcError{-32001, "Open the matching ReCode project before resolving an instruction to source"};
        const auto address = parse_address(required_string(params, "address"));
        const auto instruction = query_state_.instruction_index_by_address.find(address);
        if (instruction == query_state_.instruction_index_by_address.end())
            return JsonValue{};
        const auto serialized_address = address_string(address);
        for (std::size_t function_index = 0; function_index < query_state_.function_instruction_indices.size();
             ++function_index) {
            const auto& instruction_indices = query_state_.function_instruction_indices[function_index];
            if (std::ranges::find(instruction_indices, instruction->second) == instruction_indices.end())
                continue;
            const auto& function = query_state_.functions[function_index];
            const auto& artifact = generated_function_artifact(function);
            const JsonValue* best_range = nullptr;
            std::int64_t best_line_span = std::numeric_limits<std::int64_t>::max();
            for (const auto& mapping : artifact.instruction_mappings) {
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
                for (const auto& mapping : artifact.instruction_coverage_mappings) {
                    if (mapping.at("address").string() == serialized_address) {
                        best_range = &mapping.at("range");
                        break;
                    }
                }
            }
            if (best_range == nullptr)
                return JsonValue{};
            const auto path = (std::filesystem::path(project_state_.descriptor.rootPath) / "recode" /
                               GeneratedSourceRepository::function_source_relative_path(function, ".cpp"))
                                  .lexically_normal()
                                  .generic_string();
            const auto& range = *best_range;
            return object({{"documentPath", path},
                           {"functionId", function.key.entity.value()},
                           {"address", serialized_address},
                           {"range", range},
                           {"line", range.at("startLine")}});
        }
        return JsonValue{};
    }

    /// Resolves a cursor to a generated function symbol when possible.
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
        bool known_document = false;
        if (GeneratedSourceRepository::is_global_header_path(normalized_path, project_state_.descriptor.rootPath)) {
            known_document = true;
            // Reuse the editor source-map ranges so cursor resolution and F2/context selection stay aligned.
            const auto mappings = source_map(object({{"documentPath", path}}));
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
        if (project_state_.facade) {
            for (const auto& file : project_state_.facade->query()->data_type_files()) {
                std::string normalized_relative_path = file.relative_path;
                std::ranges::replace(normalized_relative_path, '\\', '/');
                const auto absolute_file_path =
                    (std::filesystem::path(project_state_.descriptor.rootPath) / "recode" / file.relative_path)
                        .generic_string();
                if (normalized_path != normalized_relative_path && normalized_path != absolute_file_path)
                    continue;
                known_document = true;
                const auto source = generated_type_file(
                    [&] {
                        std::vector<core::DataTypeDescriptor> bound_types;
                        for (const auto& type_id : file.type_ids) {
                            if (const auto type = project_state_.facade->query()->data_type(type_id))
                                bound_types.push_back(*type);
                        }
                        return bound_types;
                    }(),
                    file.relative_path);
                std::vector<std::string> lines;
                std::size_t line_start = 0;
                while (line_start <= source.size()) {
                    const auto line_end = source.find('\n', line_start);
                    lines.push_back(source.substr(line_start, line_end == std::string::npos ? std::string::npos
                                                                                            : line_end - line_start));
                    if (line_end == std::string::npos)
                        break;
                    line_start = line_end + 1;
                }
                for (const auto& type_id : file.type_ids) {
                    const auto type = project_state_.facade->query()->data_type(type_id);
                    if (!type)
                        continue;
                    const auto marker = "// <recode-type id=\"" + type->id + "\">";
                    const auto marker_iterator = std::ranges::find_if(
                        lines, [&](const auto& candidate) { return candidate.find(marker) != std::string::npos; });
                    if (marker_iterator == lines.end())
                        continue;
                    const auto marker_line = static_cast<std::int64_t>(std::distance(lines.begin(), marker_iterator));
                    const auto next_marker =
                        std::ranges::find_if(lines.begin() + marker_line + 1, lines.end(), [](const auto& candidate) {
                            return candidate.find("// <recode-type id=\"") != std::string::npos;
                        });
                    const auto section_end = next_marker == lines.end()
                                                 ? static_cast<std::int64_t>(lines.size())
                                                 : static_cast<std::int64_t>(std::distance(lines.begin(), next_marker));
                    const auto make_symbol = [&](std::string_view entity_type, std::string_view entity_id,
                                                 std::string_view symbol_name, std::string_view edit_target,
                                                 std::int64_t start_line, std::size_t start_character,
                                                 std::size_t end_character, std::string_view type_id = {},
                                                 std::string_view value = {}, std::string_view comment_text = {},
                                                 std::optional<std::uint32_t> bit_size = std::nullopt) -> JsonValue {
                        if (line != start_line || character < static_cast<std::int64_t>(start_character) ||
                            character >= static_cast<std::int64_t>(end_character))
                            return JsonValue{};
                        auto result =
                            object({{"documentPath", path},
                                    {"entityType", std::string{entity_type}},
                                    {"entityId", std::string{entity_id}},
                                    {"name", std::string{symbol_name}},
                                    {"editTarget", std::string{edit_target}},
                                    {"typeKind", type_wire_kind(type->kind)},
                                    {"parentTypeId", type->id},
                                    {"ownerTypeId", type->id},
                                    {"range", object({{"startLine", start_line},
                                                      {"startCharacter", static_cast<std::int64_t>(start_character)},
                                                      {"endLine", start_line},
                                                      {"endCharacter", static_cast<std::int64_t>(end_character)}})}})
                                .object();
                        if (!type_id.empty())
                            result.emplace("typeId", std::string{type_id});
                        if (!value.empty())
                            result.emplace("value", std::string{value});
                        if (bit_size.has_value())
                            result.emplace("bitSize", static_cast<std::int64_t>(*bit_size));
                        if (!comment_text.empty())
                            result.emplace("comment", std::string{comment_text});
                        if (entity_type == "field" || entity_type == "type-parameter")
                            result.emplace("fieldId", std::string{entity_id});
                        return JsonValue{std::move(result)};
                    };
                    if (!type->comment.empty() && line == marker_line - 1)
                        return make_symbol("type", type->id, type->name, "comment", line, 0,
                                           lines[marker_line - 1].size(), {}, {}, type->comment);
                    const auto declaration_line = marker_line + 1;
                    const auto declaration_name = find_identifier(lines[declaration_line], type->name);
                    if (declaration_name)
                        if (auto result = make_symbol("type", type->id, type->name, "name", declaration_line,
                                                      *declaration_name, *declaration_name + type->name.size());
                            !result.is_null())
                            return result;
                    if (type->kind == core::DataTypeKind::typedef_type) {
                        const auto target_name = source_type_spelling_for_id(type->element_type);
                        const auto target_position =
                            find_identifier(lines[declaration_line], target_name,
                                            declaration_name ? *declaration_name + type->name.size() : 0U);
                        if (target_position)
                            if (auto result = make_symbol("type", type->id, type->name, "type", declaration_line,
                                                          *target_position, *target_position + target_name.size(),
                                                          type->element_type, {}, type->comment);
                                !result.is_null())
                                return result;
                    }
                    for (const auto& field : type->fields) {
                        for (std::int64_t candidate_line = marker_line + 1; candidate_line < section_end;
                             ++candidate_line) {
                            const auto referenced = project_state_.facade->query()->data_type(field.type_id);
                            const auto field_type_name =
                                referenced ? source_type_spelling_for_id(field.type_id) : field.type_id;
                            const auto type_position = find_identifier(lines[candidate_line], field_type_name);
                            const auto name_position =
                                find_identifier(lines[candidate_line], field.name,
                                                type_position ? *type_position + field_type_name.size() : 0U);
                            if (!name_position)
                                continue;
                            const auto comment_position = lines[candidate_line].find("//");
                            if (comment_position != std::string::npos)
                                if (auto result =
                                        make_symbol("field", field.id, field.name, "comment", candidate_line,
                                                    comment_position + 3, lines[candidate_line].size(), field.type_id,
                                                    {}, field.comment.empty() ? "No comment" : field.comment);
                                    !result.is_null())
                                    return result;
                            if (auto result =
                                    make_symbol("field", field.id, field.name, "name", candidate_line, *name_position,
                                                *name_position + field.name.size(), field.type_id, {}, field.comment);
                                !result.is_null())
                                return result;
                            if (type_position)
                                if (auto result = make_symbol("field", field.id, field.name, "type", candidate_line,
                                                              *type_position, *type_position + field_type_name.size(),
                                                              field.type_id, {}, field.comment);
                                    !result.is_null())
                                    return result;
                            // Resolve only the displayed decimal width; names, punctuation, and comments keep their own
                            // actions.
                            if (field.bit_size != 0) {
                                const auto colon = lines[candidate_line].find(':', *name_position + field.name.size());
                                if (colon != std::string::npos) {
                                    const auto literal_start =
                                        lines[candidate_line].find_first_not_of(" \t", colon + 1);
                                    if (literal_start != std::string::npos) {
                                        const auto literal_end =
                                            lines[candidate_line].find_first_not_of("0123456789", literal_start);
                                        const auto literal = lines[candidate_line].substr(
                                            literal_start, literal_end == std::string::npos
                                                               ? std::string::npos
                                                               : literal_end - literal_start);
                                        if (literal == std::to_string(field.bit_size))
                                            if (auto result = make_symbol("field", field.id, field.name, "bit-size",
                                                                          candidate_line, literal_start,
                                                                          literal_start + literal.size(), field.type_id,
                                                                          {}, field.comment, field.bit_size);
                                                !result.is_null())
                                                return result;
                                    }
                                }
                            }
                            break;
                        }
                    }
                    for (const auto& value : type->enum_values) {
                        for (std::int64_t candidate_line = marker_line + 1; candidate_line < section_end;
                             ++candidate_line) {
                            const auto name_position = find_identifier(lines[candidate_line], value.name);
                            if (!name_position)
                                continue;
                            const auto comment_position = lines[candidate_line].find("//");
                            if (comment_position != std::string::npos)
                                if (auto result =
                                        make_symbol("enum-value", value.id, value.name, "comment", candidate_line,
                                                    comment_position + 3, lines[candidate_line].size(), type->id,
                                                    std::to_string(value.value),
                                                    value.comment.empty() ? "No comment" : value.comment);
                                    !result.is_null())
                                    return result;
                            if (auto result = make_symbol("enum-value", value.id, value.name, "name", candidate_line,
                                                          *name_position, *name_position + value.name.size(), type->id,
                                                          std::to_string(value.value), value.comment);
                                !result.is_null())
                                return result;
                            const auto equals = lines[candidate_line].find('=', *name_position + value.name.size());
                            if (equals != std::string::npos) {
                                const auto literal_start = lines[candidate_line].find_first_not_of(" \t", equals + 1);
                                const auto literal_end = lines[candidate_line].find_first_of(", ", literal_start);
                                if (literal_start != std::string::npos)
                                    if (auto result = make_symbol(
                                            "enum-value", value.id, value.name, "value", candidate_line, literal_start,
                                            literal_end == std::string::npos ? comment_position : literal_end, type->id,
                                            std::to_string(value.value), value.comment);
                                        !result.is_null())
                                        return result;
                            }
                            break;
                        }
                    }
                    if (type->function_signature) {
                        std::string signature_line =
                            "using " + type->name + " = " +
                            source_type_spelling_for_id(type->function_signature->return_type) + "(*) (";
                        const auto signature_line_number =
                            marker_line + 1 + static_cast<std::int64_t>(type->function_signature->parameters.size());
                        const auto& signature_source = lines[signature_line_number];
                        const auto return_prefix = signature_source.find(" = ") + 3;
                        const auto return_end = signature_source.find("(*)", return_prefix);
                        if (return_prefix < signature_source.size() && return_end != std::string::npos)
                            if (auto result = make_symbol("type", type->id, type->name, "type", signature_line_number,
                                                          return_prefix, return_end,
                                                          type->function_signature->return_type, {}, type->comment);
                                !result.is_null())
                                return result;
                        for (std::size_t parameter_index = 0;
                             parameter_index < type->function_signature->parameters.size(); ++parameter_index) {
                            const auto& parameter = type->function_signature->parameters[parameter_index];
                            const auto comment_line = marker_line + 1 + static_cast<std::int64_t>(parameter_index);
                            if (auto result =
                                    make_symbol("type-parameter", parameter.id, parameter.name, "comment", comment_line,
                                                0, lines[comment_line].size(), parameter.type_id, {},
                                                parameter.comment.empty() ? "No comment" : parameter.comment);
                                !result.is_null())
                                return result;
                            if (signature_line.back() != '(')
                                signature_line += ", ";
                            const auto start_character = signature_line.size();
                            signature_line += source_type_spelling_for_id(parameter.type_id) + " " + parameter.name;
                            const auto name_position = find_identifier(signature_line, parameter.name, start_character);
                            if (name_position)
                                if (auto result = make_symbol("type-parameter", parameter.id, parameter.name, "name",
                                                              signature_line_number, *name_position,
                                                              *name_position + parameter.name.size(), parameter.type_id,
                                                              {}, parameter.comment);
                                    !result.is_null())
                                    return result;
                            const auto parameter_type_name = source_type_spelling_for_id(parameter.type_id);
                            if (auto result = make_symbol("type-parameter", parameter.id, parameter.name, "type",
                                                          signature_line_number, start_character,
                                                          start_character + parameter_type_name.size(),
                                                          parameter.type_id, {}, parameter.comment);
                                !result.is_null())
                                return result;
                        }
                    }
                }
            }
        }
        for (const auto& function : query_state_.functions) {
            if (!GeneratedSourceRepository::is_function_document_path(path, function, ".cpp") &&
                !GeneratedSourceRepository::is_function_document_path(path, function, ".h"))
                continue;
            known_document = true;
            const auto mapped = source_map(object({{"documentPath", path}}));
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

    /// Recovers the mutable function signature from generated C when analysis has not projected one yet.
    [[nodiscard]] std::optional<core::FunctionSignature>
    function_signature_for_source(const core::FunctionSnapshot& function, std::string_view source) const {
        if (function.signature)
            return function.signature;
        if (!project_state_.facade || source.empty())
            return std::nullopt;

        const auto open = source.find('(');
        const auto name_offset =
            open == std::string_view::npos ? std::string_view::npos : source.rfind(function.name, open);
        if (name_offset == std::string_view::npos)
            return std::nullopt;
        const auto line_start = source.rfind('\n', name_offset);
        auto return_type =
            std::string(source.substr(line_start == std::string_view::npos ? 0U : line_start + 1U,
                                      name_offset - (line_start == std::string_view::npos ? 0U : line_start + 1U)));
        const auto trim = [](std::string& text) {
            const auto first = text.find_first_not_of(" \t\r\n");
            if (first == std::string::npos) {
                text.clear();
                return;
            }
            const auto last = text.find_last_not_of(" \t\r\n");
            text = text.substr(first, last - first + 1U);
        };
        trim(return_type);
        const auto normalize = [](std::string_view spelling) {
            std::string normalized;
            for (const auto character : spelling)
                if (!std::isspace(static_cast<unsigned char>(character)))
                    normalized.push_back(character);
            return normalized;
        };
        std::map<std::string, core::DataTypeId> type_ids_by_spelling;
        for (const auto& candidate : project_state_.facade->query()->data_types())
            type_ids_by_spelling.try_emplace(normalize(source_type_spelling_for_id(candidate.id)),
                                             core::DataTypeId{candidate.id});
        const auto resolve_type = [&](std::string_view spelling) -> std::optional<core::DataTypeId> {
            const auto resolved = type_ids_by_spelling.find(normalize(spelling));
            return resolved == type_ids_by_spelling.end() ? std::nullopt
                                                          : std::optional<core::DataTypeId>{resolved->second};
        };
        const auto resolve_return_type = [&](std::string spelling) -> std::optional<core::DataTypeId> {
            while (!spelling.empty()) {
                if (const auto type_id = resolve_type(spelling))
                    return *type_id;
                if (spelling == "void")
                    return core::DataTypeId{"type.void"};
                const auto separator = spelling.find_last_of(" \t");
                if (separator == std::string::npos)
                    break;
                spelling.resize(separator);
                trim(spelling);
            }
            return std::nullopt;
        };
        const auto return_type_id = resolve_return_type(return_type);
        if (!return_type_id)
            return std::nullopt;
        const auto close = source.find(')', open + 1U);
        if (open == std::string_view::npos || close == std::string_view::npos)
            return std::nullopt;

        core::FunctionSignature signature;
        signature.return_type = *return_type_id;
        auto cursor = open + 1U;
        std::uint32_t ordinal = 0;
        while (cursor < close) {
            const auto comma = source.find(',', cursor);
            const auto segment_end = comma == std::string_view::npos || comma > close ? close : comma;
            std::string parameter(source.substr(cursor, segment_end - cursor));
            trim(parameter);
            if (!parameter.empty() && parameter != "void") {
                const auto separator = parameter.find_last_of(" \t");
                const auto parameter_name = separator == std::string::npos ? "param_" + std::to_string(ordinal + 1U)
                                                                           : parameter.substr(separator + 1U);
                auto parameter_type = separator == std::string::npos ? parameter : parameter.substr(0, separator);
                trim(parameter_type);
                const auto parameter_type_id = resolve_type(parameter_type);
                if (!parameter_type_id)
                    return std::nullopt;
                signature.parameters.push_back(
                    core::FunctionParameter{parameter_name, *parameter_type_id, {}, ordinal, false});
                ++ordinal;
            }
            if (segment_end == close)
                break;
            cursor = segment_end + 1U;
        }
        return signature;
    }

    /// Adds the exact function-name token as a prototype-edit target without claiming adjacent tokens.
    void append_function_prototype_name_entry(JsonValue::Array& entries, const core::FunctionSnapshot& function,
                                              std::string_view source, std::size_t search_start = 0U) const {
        const auto name_offset = source.find(function.name, search_start);
        if (name_offset == std::string_view::npos)
            return;
        const auto [start_line, start_character] = source_position(source, name_offset);
        const auto [end_line, end_character] = source_position(source, name_offset + function.name.size());
        entries.push_back(object({{"range", source_range(start_line, start_character, end_line, end_character)},
                                  {"entityType", "function"},
                                  {"entityId", function.key.entity.value()},
                                  {"name", function.name},
                                  {"editTarget", "prototype"}}));
    }

    /// Adds a fallback prototype target over the declaration after exact parameter/type ranges are recorded.
    void append_function_prototype_range_entry(JsonValue::Array& entries, const core::FunctionSnapshot& function,
                                               std::string_view source, std::size_t search_start = 0U) const {
        const auto name_offset = source.find(function.name, search_start);
        if (name_offset == std::string_view::npos)
            return;
        const auto line_start = source.rfind('\n', name_offset);
        const auto declaration_start = line_start == std::string_view::npos ? 0U : line_start + 1U;
        const auto open = source.find('(', name_offset + function.name.size());
        const auto close = open == std::string_view::npos ? std::string_view::npos : source.find(')', open + 1U);
        const auto declaration_end =
            close == std::string_view::npos ? std::string_view::npos : source.find_first_of(";{", close + 1U);
        if (declaration_end == std::string_view::npos || declaration_start >= declaration_end)
            return;
        const auto [start_line, start_character] = source_position(source, declaration_start);
        const auto [end_line, end_character] = source_position(source, declaration_end);
        entries.push_back(object({{"range", source_range(start_line, start_character, end_line, end_character)},
                                  {"entityType", "function"},
                                  {"entityId", function.key.entity.value()},
                                  {"name", function.name},
                                  {"editTarget", "prototype"}}));
    }

    /// Converts a byte offset in generated ASCII source to a zero-based line/character pair.
    [[nodiscard]] static std::pair<std::uint32_t, std::uint32_t> source_position(std::string_view source,
                                                                                 std::size_t offset) {
        const auto bounded_offset = std::min(offset, source.size());
        const auto line_start = source.rfind('\n', bounded_offset);
        const auto line = static_cast<std::uint32_t>(std::count(source.begin(), source.begin() + bounded_offset, '\n'));
        const auto character = bounded_offset - (line_start == std::string_view::npos ? 0U : line_start + 1U);
        return {line, static_cast<std::uint32_t>(character)};
    }

    /// Maps generated function return and parameter types, optionally including declaration parameter names.
    /// search_start skips leading implementation includes, while include_parameter_names is used for standalone
    /// headers and function implementations.
    void append_function_signature_type_entries(JsonValue::Array& entries, const core::FunctionSnapshot& function,
                                                std::string_view source,
                                                const std::optional<core::FunctionSignature>& signature,
                                                std::size_t search_start = 0U,
                                                bool include_parameter_names = false) const {
        if (!project_state_.facade || !signature)
            return;
        const auto function_id = function.key.entity.value();
        const auto name_offset = source.find(function.name, search_start);
        if (name_offset == std::string_view::npos)
            return;
        const auto open = source.find('(', name_offset + function.name.size());
        const auto close = open == std::string_view::npos ? std::string_view::npos : source.find(')', open + 1U);
        if (open == std::string_view::npos || close == std::string_view::npos)
            return;

        std::vector<std::size_t> line_starts{0U};
        for (std::size_t offset = 0; offset < source.size(); ++offset)
            if (source[offset] == '\n')
                line_starts.push_back(offset + 1U);
        const auto position = [&line_starts](std::size_t offset) {
            const auto iterator = std::upper_bound(line_starts.begin(), line_starts.end(), offset);
            const auto line = static_cast<std::uint32_t>(std::distance(line_starts.begin(), iterator) - 1);
            return std::pair{line, static_cast<std::uint32_t>(offset - line_starts[line])};
        };
        const auto range_for = [&](std::size_t start, std::size_t end) {
            const auto [start_line, start_character] = position(start);
            const auto [end_line, end_character] = position(end);
            return source_range(start_line, start_character, end_line, end_character);
        };
        const auto type_token = [&](std::string_view type_id) -> std::optional<std::string> {
            if (type_id == "type.void")
                return "void";
            std::set<std::string> visited;
            auto type = project_state_.facade->query()->data_type(type_id);
            while (type && (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) &&
                   visited.insert(type->id).second)
                type = project_state_.facade->query()->data_type(type->element_type);
            if (!type)
                return std::nullopt;
            return type->name;
        };
        const auto make_entry = [&](std::size_t start, std::size_t end, std::string_view type_id,
                                    std::string_view owner_id, std::string_view parameter_id = {},
                                    std::string_view symbol_name = {}) {
            const auto token = type_token(type_id);
            if (!token)
                return;
            auto entry = object({{"range", range_for(start, end)},
                                 {"entityType", "type"},
                                 {"entityId", std::string{type_id}},
                                 {"name", symbol_name.empty() ? *token : std::string{symbol_name}},
                                 {"typeId", std::string{type_id}},
                                 {"ownerTypeId", std::string{owner_id}},
                                 {"editTarget", "type"}})
                             .object();
            if (!parameter_id.empty())
                entry.emplace("fieldId", std::string{parameter_id});
            entries.emplace_back(JsonValue{std::move(entry)});
        };

        const auto declaration_start = source.rfind('\n', name_offset);
        const auto return_start = declaration_start == std::string_view::npos ? 0U : declaration_start + 1U;
        const auto return_type = type_token(signature->return_type.value());
        if (return_type) {
            const auto declaration_prefix = source.substr(return_start, name_offset - return_start);
            if (const auto token_start = find_identifier(declaration_prefix, *return_type))
                make_entry(return_start + *token_start, return_start + *token_start + return_type->size(),
                           signature->return_type.value(), function_id, {}, *return_type);
        }

        auto segment_start = open + 1U;
        for (std::size_t index = 0; index < signature->parameters.size(); ++index) {
            const auto& parameter = signature->parameters[index];
            const auto comma = source.find(',', segment_start);
            const auto segment_end = comma == std::string_view::npos || comma > close ? close : comma;
            const auto segment = source.substr(segment_start, segment_end - segment_start);
            const auto name_position = find_identifier(segment, parameter.name);
            const auto token = type_token(parameter.type.value());
            const auto parameter_id = function_id + ".parameter." + std::to_string(index);
            if (include_parameter_names && name_position) {
                entries.push_back(object({{"range", range_for(segment_start + *name_position,
                                                              segment_start + *name_position + parameter.name.size())},
                                          {"entityType", "parameter"},
                                          {"entityId", parameter_id},
                                          {"name", parameter.name},
                                          {"typeId", parameter.type.value()},
                                          {"ownerTypeId", function_id}}));
            }
            if (name_position && token) {
                if (const auto type_position = find_identifier(segment.substr(0, *name_position), *token)) {
                    make_entry(segment_start + *type_position, segment_start + *type_position + token->size(),
                               parameter.type.value(), function_id, parameter_id, parameter.name);
                }
            }
            segment_start = segment_end + 1U;
        }
    }

    /// Returns a mutation response for supported generated-source operations.
    [[nodiscard]] JsonValue source_mutation(const JsonValue& params, std::string_view operation) {
        const auto id =
            operation == "refresh" ? required_string(params, "entityId") : required_string(params, "symbolId");
        const auto upsert_type_with_binding = [&](core::DataTypeDescriptor type) {
            std::optional<core::DataTypeFileBinding> binding;
            for (const auto& candidate : project_state_.facade->query()->data_type_files()) {
                if (std::ranges::find(candidate.type_ids, type.id) != candidate.type_ids.end()) {
                    binding = candidate;
                    break;
                }
            }
            return project_state_.facade->upsert_data_type_with_file(std::move(type), std::move(binding));
        };
        if (operation == "type") {
            const auto* requested_target = params.find("newTypeId");
            const auto target =
                requested_target == nullptr ? required_string(params, "typeId") : required_string(params, "newTypeId");
            const auto target_kind =
                params.find("targetKind") == nullptr ? std::string{} : params.at("targetKind").string();
            const auto owner_type_id =
                params.find("ownerTypeId") == nullptr ? std::string{} : params.at("ownerTypeId").string();
            if (!project_state_.facade || !project_state_.facade->query()->data_type(target))
                throw RpcError{-32602, "Unknown assigned data type: " + target};
            if (target_kind == "global") {
                if (!source_state_.global_symbol_names.contains(id))
                    throw RpcError{-32602, "Unknown global variable: " + id};
                const auto type = project_state_.facade->query()->data_type(target);
                if (!type || type->kind == core::DataTypeKind::void_type || type->kind == core::DataTypeKind::unknown ||
                    type->kind == core::DataTypeKind::function_definition)
                    throw RpcError{-32602, "A global variable requires a concrete object data type"};
                source_state_.global_type_overrides[id] = target;
                ++source_state_.source_revision;
                refresh_model();
                auto result = type_mutation_result(id, source_version(), target);
                // Keep notifications unique if the assigned type file is already in the impact set.
                const auto append_global_header = [&](std::string_view key) {
                    auto& paths = result.object().at(std::string{key}).array();
                    if (std::ranges::none_of(paths,
                                             [](const auto& path) { return path.string() == "globals/default.h"; }))
                        paths.emplace_back("globals/default.h");
                };
                append_global_header("changedFiles");
                append_global_header("invalidatedFiles");
                return result;
            }
            if (target_kind == "return-type") {
                for (const auto& function : query_state_.functions) {
                    if (function.key.entity.value() != owner_type_id)
                        continue;
                    const auto& artifact = generated_function_artifact(function);
                    if (!artifact.signature)
                        throw RpcError{-32602, "Function return type has no recoverable signature: " + owner_type_id};
                    auto signature = *artifact.signature;
                    signature.return_type = core::DataTypeId{target};
                    const core::contracts::CommandRequest request{
                        core::CommandId{"rpc-set-return-type-" + id + "-" + std::to_string(source_version())},
                        core::ProjectId{project_state_.descriptor.id},
                        core::CorrelationId{"rpc-set-return-type-correlation-" + id},
                        std::nullopt,
                        project_state_.facade->query()->current_revision(),
                        core::contracts::ExecutionMode::inline_mode,
                        core::contracts::WorkPriority::interactive,
                        core::contracts::AssignFunctionSignature{function.key, std::move(signature)}};
                    const auto committed = project_state_.facade->execute(request);
                    if (!committed)
                        throw RpcError{-32602, committed.error().message};
                    if (committed->status != core::contracts::CommandStatus::completed)
                        throw RpcError{-32001, "Function return type assignment did not complete"};
                    refresh_model();
                    ++source_state_.source_revision;
                    const auto revision = committed->committed_revision.value_or(core::Revision{source_version()});
                    return type_mutation_result(id, revision.value, owner_type_id);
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
                for (const auto& function : query_state_.functions) {
                    if (function.key.entity.value() != function_id)
                        continue;
                    std::optional<core::FunctionSignature> recovered_signature = function.signature;
                    if (!recovered_signature) {
                        const auto decompiled = project_state_.facade->decompile(function.key).get();
                        if (!decompiled || decompiled->c_source.empty())
                            throw RpcError{-32602, "Function parameter has no recoverable signature: " + id};
                        recovered_signature = function_signature_for_source(function, decompiled->c_source);
                        if (!recovered_signature)
                            throw RpcError{-32602, "Function parameter signature could not be recovered: " + id};
                    }
                    if (index >= recovered_signature->parameters.size())
                        throw RpcError{-32602, "Function parameter ordinal is outside the recovered signature: " + id};
                    auto signature = *recovered_signature;
                    signature.parameters[index].type = core::DataTypeId{target};
                    const core::contracts::CommandRequest request{
                        core::CommandId{"rpc-set-parameter-type-" + id + "-" + std::to_string(source_version())},
                        core::ProjectId{project_state_.descriptor.id},
                        core::CorrelationId{"rpc-set-parameter-type-correlation-" + id},
                        std::nullopt,
                        project_state_.facade->query()->current_revision(),
                        core::contracts::ExecutionMode::inline_mode,
                        core::contracts::WorkPriority::interactive,
                        core::contracts::AssignFunctionSignature{function.key, std::move(signature)}};
                    const auto committed = project_state_.facade->execute(request);
                    if (!committed)
                        throw RpcError{-32602, committed.error().message};
                    if (committed->status != core::contracts::CommandStatus::completed)
                        throw RpcError{-32001, "Function parameter type assignment did not complete"};
                    refresh_model();
                    ++source_state_.source_revision;
                    const auto revision = committed->committed_revision.value_or(core::Revision{source_version()});
                    return type_mutation_result(id, revision.value, function_id);
                }
                throw RpcError{-32602, "Unknown function parameter: " + id};
            }
            for (auto type : project_state_.facade->query()->data_types()) {
                if (target_kind == "typedef" && type.id == (owner_type_id.empty() ? id : owner_type_id)) {
                    if (type.kind != core::DataTypeKind::typedef_type)
                        throw RpcError{-32602, "Typedef target assignment requires a typedef owner: " + type.id};
                    type.element_type = target;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type_with_binding(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(id, revision->value, owner_id);
                }
                if (target_kind == "return-type" && type.id == owner_type_id && type.function_signature) {
                    type.function_signature->return_type = target;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type_with_binding(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(id, revision->value, owner_id);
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
                    return type_mutation_result(id, revision->value, owner_type_id);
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
                        return type_mutation_result(id, revision->value, owner_type_id);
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
            if (!project_state_.facade)
                throw RpcError{-32001, "No project is open"};
            for (auto type : project_state_.facade->query()->data_types()) {
                const auto field =
                    std::ranges::find_if(type.fields, [&](const auto& candidate) { return candidate.id == id; });
                if (field == type.fields.end())
                    continue;
                if (field->bit_size == 0)
                    throw RpcError{-32602, "The selected field is not a bit-field: " + id};
                std::set<std::string> active_type_ids;
                const auto storage_width =
                    type_rpc_service().integer_bitfield_type_width(field->type_id, active_type_ids);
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
                return type_mutation_result(id, revision->value, owner_id);
            }
            throw RpcError{-32602, "Unknown bit-field field: " + id};
        }
        if (operation == "value") {
            const auto text = required_string(params, "value");
            std::int64_t value{};
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (error != std::errc{} || end != text.data() + text.size())
                throw RpcError{-32602, "Enum value must be a signed 64-bit integer"};
            if (!project_state_.facade)
                throw RpcError{-32001, "No project is open"};
            for (auto type : project_state_.facade->query()->data_types()) {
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
                return type_mutation_result(id, revision->value, owner_id);
            }
            throw RpcError{-32602, "Unknown enum value: " + id};
        }
        if (operation == "comment") {
            const auto comment = required_string(params, "comment");
            if (!project_state_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto requested_owner =
                params.find("ownerTypeId") == nullptr ? std::string{} : params.at("ownerTypeId").string();
            for (auto type : project_state_.facade->query()->data_types()) {
                if (type.id == id && (requested_owner.empty() || requested_owner == type.id)) {
                    type.comment = comment;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type_with_binding(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(id, revision->value, owner_id);
                }
                const auto field =
                    std::ranges::find_if(type.fields, [&](const auto& candidate) { return candidate.id == id; });
                if (field != type.fields.end()) {
                    field->comment = comment;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type_with_binding(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(id, revision->value, owner_id);
                }
                const auto enum_value =
                    std::ranges::find_if(type.enum_values, [&](const auto& candidate) { return candidate.id == id; });
                if (enum_value != type.enum_values.end()) {
                    enum_value->comment = comment;
                    const auto owner_id = type.id;
                    const auto revision = upsert_type_with_binding(std::move(type));
                    if (!revision)
                        throw RpcError{-32001, revision.error().message};
                    return type_mutation_result(id, revision->value, owner_id);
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
                        return type_mutation_result(id, revision->value, owner_id);
                    }
                }
            }
            for (const auto& function : query_state_.functions) {
                const auto function_id = function.key.entity.value();
                const auto parameter_prefix = function_id + ".parameter.";
                const bool is_function_comment = id == function_id;
                const bool is_parameter_comment = id.starts_with(parameter_prefix);
                if (!is_function_comment && !is_parameter_comment)
                    continue;
                auto signature = function.signature;
                if (!signature) {
                    const auto decompiled = project_state_.facade->decompile(function.key).get();
                    if (decompiled && !decompiled->c_source.empty())
                        signature = function_signature_for_source(function, decompiled->c_source);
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
                    core::CommandId{"rpc-set-function-comment-" + id + "-" + std::to_string(source_version())},
                    core::ProjectId{project_state_.descriptor.id},
                    core::CorrelationId{"rpc-set-function-comment-correlation-" + id},
                    std::nullopt,
                    project_state_.facade->query()->current_revision(),
                    core::contracts::ExecutionMode::inline_mode,
                    core::contracts::WorkPriority::interactive,
                    core::contracts::AssignFunctionSignature{function.key, std::move(*signature)}};
                const auto committed = project_state_.facade->execute(request);
                if (!committed)
                    throw RpcError{-32602, committed.error().message};
                if (committed->status != core::contracts::CommandStatus::completed)
                    throw RpcError{-32001, "Function comment assignment did not complete"};
                refresh_model();
                ++source_state_.source_revision;
                const auto revision = committed->committed_revision.value_or(core::Revision{source_version()});
                return type_mutation_result(id, revision.value, function_id);
            }
            throw RpcError{-32602, "Unknown comment target: " + id};
        }
        if (operation == "rename") {
            const auto name = required_string(params, "newName");
            if (!std::regex_match(name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
                throw RpcError{-32602, "newName must be a valid C++ identifier"};
            bool found_symbol = false;
            if (project_state_.facade) {
                for (auto type : project_state_.facade->query()->data_types()) {
                    if (type.id == id) {
                        if (std::ranges::any_of(
                                project_state_.facade->query()->data_types(),
                                [&](const auto& candidate) { return candidate.id != id && candidate.name == name; }))
                            throw RpcError{-32602, "A data type with that name already exists"};
                        type.name = name;
                        const auto canonical_name = type.name;
                        std::optional<core::DataTypeFileBinding> binding;
                        for (const auto& candidate : project_state_.facade->query()->data_type_files()) {
                            if (std::ranges::find(candidate.type_ids, type.id) != candidate.type_ids.end()) {
                                binding = candidate;
                                break;
                            }
                        }
                        const auto revision =
                            project_state_.facade->upsert_data_type_with_file(std::move(type), std::move(binding));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        auto result = type_mutation_result(id, revision->value, id);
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
                        field->name = name;
                        const auto owner_type_id = type.id;
                        const auto revision = project_state_.facade->upsert_data_type(std::move(type));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        return type_mutation_result(id, revision->value, owner_type_id);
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
                        const auto revision = project_state_.facade->upsert_data_type(std::move(type));
                        if (!revision)
                            throw RpcError{-32001, revision.error().message};
                        return type_mutation_result(id, revision->value, owner_type_id);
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
                            return type_mutation_result(id, revision->value, owner_type_id);
                        }
                    }
                }
            }
            if (const auto known = source_state_.parameter_symbol_names.find(id);
                known != source_state_.parameter_symbol_names.end()) {
                const auto separator = id.rfind(".parameter.");
                const auto scope = separator == std::string::npos ? id : id.substr(0, separator);
                const auto duplicate =
                    std::ranges::any_of(source_state_.parameter_symbol_names, [&](const auto& candidate) {
                        return candidate.first.starts_with(scope + ".parameter.") && candidate.first != id &&
                               candidate.second == name;
                    });
                if (duplicate)
                    throw RpcError{-32602, "A parameter with that name already exists in the function"};
                auto original_name = known->second;
                if (const auto existing = source_state_.variable_renames.find(id);
                    existing != source_state_.variable_renames.end())
                    original_name = existing->second.first;
                source_state_.variable_renames[id] = {std::move(original_name), name};
                source_state_.parameter_symbol_names[id] = name;
                found_symbol = true;
                ++source_state_.source_revision;
                refresh_model(true);
                invalidate_function_source_artifacts(scope);
            }
            if (const auto known = source_state_.global_symbol_names.find(id);
                known != source_state_.global_symbol_names.end()) {
                const auto duplicate =
                    std::ranges::any_of(source_state_.global_symbol_names, [&](const auto& candidate) {
                        const auto current = source_state_.global_renames.find(candidate.first);
                        const auto& current_name =
                            current == source_state_.global_renames.end() ? candidate.second : current->second.second;
                        return candidate.first != id && current_name == name;
                    });
                if (duplicate)
                    throw RpcError{-32602, "A global variable with that name already exists"};
                const auto current = source_state_.global_renames.find(id);
                source_state_.global_renames[id] = {
                    current == source_state_.global_renames.end() ? known->second : current->second.first, name};
                found_symbol = true;
                ++source_state_.source_revision;
                refresh_model();
            }
            if (!found_symbol) {
                for (const auto& function : query_state_.functions) {
                    if (function.key.entity.value() == id) {
                        found_symbol = true;
                        if (!project_state_.facade)
                            throw RpcError{-32001, "No project is open"};
                        const core::contracts::CommandRequest request{
                            core::CommandId{"rpc-rename-" + id + "-" + std::to_string(source_version())},
                            core::ProjectId{project_state_.descriptor.id},
                            core::CorrelationId{"rpc-rename-correlation-" + id},
                            std::nullopt,
                            project_state_.facade->query()->current_revision(),
                            core::contracts::ExecutionMode::inline_mode,
                            core::contracts::WorkPriority::interactive,
                            core::contracts::RenameFunction{function.key, name, "user"}};
                        const auto committed = project_state_.facade->execute(request);
                        if (!committed)
                            throw RpcError{-32602, committed.error().message};
                        if (committed->status != core::contracts::CommandStatus::completed)
                            throw RpcError{-32001, "Function rename did not complete"};
                        source_state_.function_renames.erase(id);
                        refresh_model();
                        ++source_state_.source_revision;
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
                        auto original_name = variable.name;
                        if (const auto existing = source_state_.variable_renames.find(id);
                            existing != source_state_.variable_renames.end())
                            original_name = existing->second.first;
                        source_state_.variable_renames[id] = {std::move(original_name), name};
                        const auto owner_function_id = function.key.entity.value();
                        found_symbol = true;
                        ++source_state_.source_revision;
                        refresh_model(true);
                        invalidate_function_source_artifacts(owner_function_id);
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
                            auto original_name = function.signature->parameters[index].name;
                            if (const auto existing = source_state_.variable_renames.find(id);
                                existing != source_state_.variable_renames.end())
                                original_name = existing->second.first;
                            source_state_.variable_renames[id] = {std::move(original_name), name};
                            const auto owner_function_id = function.key.entity.value();
                            found_symbol = true;
                            ++source_state_.source_revision;
                            refresh_model(true);
                            invalidate_function_source_artifacts(owner_function_id);
                            break;
                        }
                    }
                }
            }
            if (!found_symbol)
                throw RpcError{-32602, "Unknown generated symbol: " + id};
        }
        const auto tree = source_tree();
        std::vector<std::string> changed;
        const auto parameter_separator = id.find(".parameter.");
        const auto local_separator = id.find(".local.");
        const auto owner_separator = parameter_separator != std::string::npos ? parameter_separator : local_separator;
        const auto owner_id = owner_separator == std::string::npos ? std::string{} : id.substr(0, owner_separator);
        const bool scoped_variable_rename = operation == "rename" && owner_separator != std::string::npos;
        for (const auto& file : tree.at("files").array())
            if (file.at("entityId").string() == id || file.at("entityId").string() == owner_id ||
                (operation == "rename" && !scoped_variable_rename &&
                 file.at("kind").string().starts_with("function-")) ||
                (operation == "rename" && file.at("kind").string() == "global-header" &&
                 source_state_.global_symbol_names.contains(id)))
                changed.push_back(file.at("relativePath").string());

        if (scoped_variable_rename && telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
            const auto owner = std::ranges::find(query_state_.functions, owner_id,
                                                 [](const auto& function) { return function.key.entity.value(); });
            if (owner != query_state_.functions.end()) {
                const auto* artifact = source_state_.repository.find_artifact(source_artifact_cache_key(*owner));
                if (artifact != nullptr) {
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
                    const auto rename = source_state_.variable_renames.find(id);
                    const auto old_name =
                        rename == source_state_.variable_renames.end() ? std::string{} : rename->second.first;
                    const auto new_name =
                        rename == source_state_.variable_renames.end() ? std::string{} : rename->second.second;
                    if (rename == source_state_.variable_renames.end()) {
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
                            telemetry::Field{"recode.source.version", tree.at("sourceVersion").integer()},
                            telemetry::Field{"recode.source.snapshot_bytes", static_cast<std::int64_t>(source.size())},
                            telemetry::Field{"recode.source.snapshot_truncated", truncated},
                            telemetry::Field{"recode.source.new_name_present",
                                             find_identifier(source, new_name).has_value()}});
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

    /// Converts a canonical type kind to the frontend wire spelling.
    [[nodiscard]] static std::string type_wire_kind(core::DataTypeKind kind) {
        return TypeRendering::wire_kind(kind);
    }

    /// Finds one complete identifier token without matching a substring inside another identifier.
    [[nodiscard]] static std::optional<std::size_t> find_identifier(std::string_view line, std::string_view token,
                                                                    std::size_t start = 0) {
        return TypeRendering::find_identifier(line, token, start);
    }

    /// Resolves a stable data-type ID to the unparenthesized spelling emitted in generated source.
    [[nodiscard]] std::string source_type_spelling_for_id(std::string_view id) const {
        const auto resolver = [this](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
            return project_state_.facade ? project_state_.facade->query()->data_type(type_id) : std::nullopt;
        };
        return TypeRendering::source_spelling(id, resolver);
    }

    /// Produces a valid C++ declarator for arrays and pointers while preserving the caller's stable source name.
    /// @param id Stable ID of the data type being declared.
    /// @param declarator Name or abstract declarator to place in the generated declaration.
    /// @return A C++ declaration such as `uint32_t values[4]` or `uint32_t (*pointer)[4]`.
    [[nodiscard]] std::string source_type_declaration_for_id(std::string_view id, std::string declarator) const {
        const auto resolver = [this](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
            return project_state_.facade ? project_state_.facade->query()->data_type(type_id) : std::nullopt;
        };
        return TypeRendering::source_declaration(id, std::move(declarator), resolver);
    }

    /// Resolves a stable data-type ID to the complete C++ spelling used by DTOs.
    [[nodiscard]] std::string type_name_for_id(std::string_view id) const {
        const auto resolver = [this](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
            return project_state_.facade ? project_state_.facade->query()->data_type(type_id) : std::nullopt;
        };
        return TypeRendering::display_name(id, resolver);
    }

    /// Converts a canonical generated-file binding to its complete wire DTO.
    /// Builds the type service with the current project and narrow rendering/source-tree callbacks.
    [[nodiscard]] TypeRpcService type_rpc_service() {
        return TypeRpcService{TypeRpcContext{
            project_state_.facade, project_state_.descriptor.rootPath, listing_state_.marker_sequence,
            [this](std::string_view id) { return type_name_for_id(id); },
            [this](std::string_view id) { return entity_last_modified(id); }, [this] { return source_tree(); }}};
    }

    /// Shapes source-mutation responses through the type service's shared impact and DTO mapping.
    [[nodiscard]] JsonValue type_mutation_result(std::string entity_id, std::uint64_t revision,
                                                 std::string affected_type_id = {}) {
        return type_rpc_service().type_mutation_result(std::move(entity_id), revision, std::move(affected_type_id));
    }

    [[nodiscard]] JsonValue search_global(const JsonValue& params) {
        const auto* query_value = params.find("query");
        if (query_value == nullptr || !query_value->is_string())
            throw RpcError{-32602, "Missing or invalid parameter: query"};
        const auto raw_query = query_value->string();
        const auto filter = required_string(params, "filter");
        const auto request_id = required_string(params, "requestId");
        static constexpr std::array<std::string_view, 7> filters{"all",     "functions", "types",      "fields",
                                                                 "strings", "bookmarks", "breakpoints"};
        if (std::ranges::find(filters, filter) == filters.end())
            throw RpcError{-32602, "Unsupported search filter: " + filter};
        const auto first_query_character = raw_query.find_first_not_of(" \t\r\n");
        const auto query = first_query_character == std::string::npos
                               ? std::string{}
                               : raw_query.substr(first_query_character,
                                                  raw_query.find_last_not_of(" \t\r\n") - first_query_character + 1U);
        const auto lowered_query = lower(query);
        const auto* category_filter_value = params.find("categoryFilter");
        if (category_filter_value != nullptr && !category_filter_value->is_string())
            throw RpcError{-32602, "Invalid categoryFilter"};
        const auto category_filter =
            category_filter_value == nullptr ? std::string{"all"} : category_filter_value->string();
        const auto* page_category_value = params.find("pageCategory");
        if (page_category_value != nullptr &&
            (!page_category_value->is_string() || page_category_value->string().empty()))
            throw RpcError{-32602, "Invalid pageCategory"};
        const auto page_category = page_category_value == nullptr ? std::string{} : page_category_value->string();
        const auto is_function_category = [](std::string_view value) {
            return value == "export" || value == "import" || value == "internal";
        };
        const auto is_type_category = [](std::string_view value) {
            return value == "primitive" || value == "struct" || value == "union" || value == "enum" ||
                   value == "typedef" || value == "pointer" || value == "array" || value == "function-signature" ||
                   value == "field";
        };
        const auto valid_group = [&](std::string_view value) {
            if (filter == "all")
                return value == "functions" || value == "types" || value == "fields" || value == "strings" ||
                       value == "bookmarks" || value == "breakpoints";
            if (filter == "functions")
                return is_function_category(value);
            if (filter == "types")
                return is_type_category(value);
            if (filter == "fields")
                return value == "fields";
            return value == filter;
        };
        const auto valid_category_filter =
            category_filter == "all" || ((filter == "functions" && is_function_category(category_filter)) ||
                                         (filter == "types" && is_type_category(category_filter)));
        if (!valid_category_filter)
            throw RpcError{-32602, "Unsupported categoryFilter: " + category_filter};
        if (!page_category.empty() && !valid_group(page_category))
            throw RpcError{-32602, "Unsupported pageCategory: " + page_category};

        constexpr std::int64_t initial_page_size = 5;
        constexpr std::int64_t maximum_page_size = 30;
        auto page_size = page_category.empty() ? initial_page_size : maximum_page_size;
        if (const auto* limit = params.find("limit"); limit != nullptr) {
            if (!limit->is_number() || limit->integer() <= 0 || limit->integer() > maximum_page_size)
                throw RpcError{-32602, "Search page limit must be between 1 and 30"};
            page_size = limit->integer();
        }
        std::optional<std::int64_t> cursor_timestamp;
        std::string cursor_id;
        if (const auto* cursor = params.find("cursor"); cursor != nullptr) {
            if (!cursor->is_object())
                throw RpcError{-32602, "Invalid search cursor"};
            const auto* timestamp = cursor->find("lastModified");
            const auto* id = cursor->find("id");
            if (timestamp == nullptr || !timestamp->is_number() || timestamp->integer() < 0 || id == nullptr ||
                !id->is_string() || id->string().empty() || page_category.empty())
                throw RpcError{-32602, "Invalid search cursor"};
            cursor_timestamp = timestamp->integer();
            cursor_id = id->string();
        }

        /// Keeps only one bounded, ordered page candidate instead of retaining every matching entity.
        struct SearchCandidate {
            JsonValue result;
            std::string bucket;
            std::string source_path;
            std::string source_kind;
        };
        const auto candidate_precedes = [](const SearchCandidate& left, const SearchCandidate& right) {
            const auto left_time = left.result.at("lastModified").integer();
            const auto right_time = right.result.at("lastModified").integer();
            if (left_time != right_time)
                return left_time > right_time;
            return left.result.at("id").string() < right.result.at("id").string();
        };
        std::map<std::string, std::vector<SearchCandidate>> pages;
        std::map<std::string, std::int64_t> category_counts;
        const auto query_view = project_state_.facade ? project_state_.facade->query()
                                                      : std::shared_ptr<const core::contracts::IProjectQuery>{};
        const auto entity_last_modified = [&query_view](std::string_view id) {
            return query_view ? query_view->last_modified_at(id).value_or(0) : std::uint64_t{};
        };
        const auto add_result = [&](JsonValue result, std::string source_path = {}, std::string source_kind = {}) {
            const auto& kind = result.at("kind").string();
            const auto bucket = (filter == "functions" || filter == "types") ? result.at("category").string() : kind;
            ++category_counts[bucket];
            if ((!page_category.empty() && page_category != bucket) ||
                (category_filter != "all" && category_filter != bucket))
                return;
            if (cursor_timestamp.has_value()) {
                const auto timestamp = result.at("lastModified").integer();
                const auto& id = result.at("id").string();
                if (timestamp > *cursor_timestamp || (timestamp == *cursor_timestamp && id <= cursor_id))
                    return;
            }
            SearchCandidate candidate{std::move(result), bucket, std::move(source_path), std::move(source_kind)};
            auto& page = pages[bucket];
            const auto position = std::ranges::lower_bound(page, candidate, candidate_precedes);
            if (position == page.end() && page.size() >= static_cast<std::size_t>(page_size))
                return;
            page.insert(position, std::move(candidate));
            if (page.size() > static_cast<std::size_t>(page_size))
                page.pop_back();
        };
        const auto query_matches = [&lowered_query](std::string_view value) {
            return lowered_query.empty() || lower(std::string{value}).find(lowered_query) != std::string::npos;
        };
        JsonValue::Array results;
        const auto source_target = [&](std::string_view relative_path, std::int64_t line, std::int64_t column) {
            return object({{"kind", "source"},
                           {"file", (std::filesystem::path(project_state_.descriptor.rootPath) / "recode" /
                                     std::filesystem::path(relative_path))
                                        .generic_string()},
                           {"line", line},
                           {"column", column}});
        };
        const auto source_navigation = [&](std::string_view relative_path, std::string_view entity_id,
                                           std::string_view entity_type) {
            const auto absolute_path =
                (std::filesystem::path(project_state_.descriptor.rootPath) / "recode" / relative_path).generic_string();
            auto navigation = source_target(relative_path, std::int64_t{0}, std::int64_t{0});
            const auto mapping = source_map(object({{"documentPath", absolute_path}}));
            for (const auto& entry : mapping.at("entries").array()) {
                if (entry.at("entityId").string() != entity_id || entry.at("entityType").string() != entity_type)
                    continue;
                navigation.object()["line"] = entry.at("range").at("startLine");
                navigation.object()["column"] = entry.at("range").at("startCharacter");
                break;
            }
            return navigation;
        };
        for (const auto& function : query_state_.functions) {
            const auto name = function.name.empty() ? function.key.entity.value() : function.name;
            if ((filter == "all" || filter == "functions") && query_matches(name))
                add_result(object(
                    {{"id", function.key.entity.value()},
                     {"kind", "functions"},
                     {"entityKind", "functions"},
                     {"category", "internal"},
                     {"name", name},
                     {"detail", "native function"},
                     {"lastModified", static_cast<std::int64_t>(entity_last_modified(function.key.entity.value()))},
                     {"navigation", object({{"kind", "listing"},
                                            {"imageId", query_state_.image_id},
                                            {"address", address_string(function.key.entry)}})}}));
        }
        if (query_view) {
            for (const auto& symbol : query_view->symbols()) {
                if (filter != "all" && filter != "functions")
                    continue;
                if (!query_matches(symbol.name))
                    continue;
                const auto address = symbol.address.value_or(core::Address{core::AddressSpaceId{"ram"}, 0});
                const auto imported = symbol.id.value().starts_with("import-");
                add_result(object({{"id", symbol.id.value()},
                                   {"kind", "functions"},
                                   {"entityKind", "functions"},
                                   {"category", imported ? "import" : "export"},
                                   {"name", symbol.name},
                                   {"detail", imported ? "external symbol" : "exported symbol"},
                                   {"lastModified", static_cast<std::int64_t>(entity_last_modified(symbol.id.value()))},
                                   {"navigation", object({{"kind", "listing"},
                                                          {"imageId", query_state_.image_id},
                                                          {"address", address_string(address)}})}}));
            }
            if (filter == "all" || filter == "strings") {
                for (const auto& symbol : query_view->symbols()) {
                    if (symbol.kind != core::SymbolKind::data || !symbol.address)
                        continue;
                    if (!query_matches(symbol.name))
                        continue;
                    add_result(
                        object({{"id", symbol.id.value()},
                                {"kind", "strings"},
                                {"entityKind", "strings"},
                                {"name", symbol.name},
                                {"detail", "native data string"},
                                {"lastModified", static_cast<std::int64_t>(entity_last_modified(symbol.id.value()))},
                                {"navigation", object({{"kind", "listing"},
                                                       {"imageId", query_state_.image_id},
                                                       {"address", address_string(*symbol.address)}})}}));
                }
            }
            if (filter == "all" || filter == "bookmarks") {
                for (const auto& bookmark : listing_state_.bookmarks) {
                    if (!lowered_query.empty() &&
                        !query_matches(bookmark.at("id").string() + " " + bookmark.at("comment").string() + " " +
                                       bookmark.at("address").string()))
                        continue;
                    add_result(object({{"id", bookmark.at("id")},
                                       {"kind", "bookmarks"},
                                       {"entityKind", "bookmarks"},
                                       {"name", bookmark.at("id")},
                                       {"detail", bookmark.at("address")},
                                       {"comment", bookmark.at("comment")},
                                       {"lastModified", bookmark.at("lastModified")},
                                       {"navigation", object({{"kind", "listing"},
                                                              {"imageId", query_state_.image_id},
                                                              {"address", bookmark.at("address")}})}}));
                }
            }
            if (filter == "all" || filter == "breakpoints") {
                for (const auto& breakpoint : listing_state_.breakpoints) {
                    if (!lowered_query.empty() &&
                        !query_matches(breakpoint.at("name").string() + " " + breakpoint.at("id").string() + " " +
                                       breakpoint.at("entryId").string() + " " + breakpoint.at("address").string()))
                        continue;
                    add_result(object({{"id", breakpoint.at("id")},
                                       {"kind", "breakpoints"},
                                       {"entityKind", "breakpoints"},
                                       {"name", breakpoint.at("name")},
                                       {"detail", breakpoint.at("address")},
                                       {"lastModified", breakpoint.at("lastModified")},
                                       {"navigation", object({{"kind", "listing"},
                                                              {"imageId", query_state_.image_id},
                                                              {"address", breakpoint.at("address")}})}}));
                }
                // Live memory watchpoints are session-owned rather than PE-owned, so enumerate them on demand.
                try {
                    const auto sessions = debug_sessions_.handle("debug/sessions", object({}));
                    for (const auto& session : sessions.array()) {
                        if (session.at("kind").string() != "live")
                            continue;
                        const auto session_id = session.at("sessionId").string();
                        const auto watchpoints =
                            debug_sessions_.handle("debug/session/watchpoints", object({{"sessionId", session_id}}));
                        for (const auto& watchpoint : watchpoints.array()) {
                            const auto id =
                                "watchpoint." + session_id + "." + std::to_string(watchpoint.at("id").integer());
                            const auto name = watchpoint.at("name").string();
                            const auto address = watchpoint.at("address").string();
                            const auto detail = watchpoint.at("access").string() + " " +
                                                std::to_string(watchpoint.at("size").integer()) + " byte(s) at " +
                                                address;
                            if (!lowered_query.empty() &&
                                !query_matches(name + " " + id + " " + address + " " + detail))
                                continue;
                            add_result(object({{"id", id},
                                               {"kind", "breakpoints"},
                                               {"entityKind", "breakpoints"},
                                               {"name", name},
                                               {"detail", detail},
                                               {"lastModified", std::int64_t{0}},
                                               {"navigation", object({{"kind", "listing"},
                                                                      {"imageId", query_state_.image_id},
                                                                      {"address", address}})}}));
                        }
                    }
                } catch (const std::exception& error) {
                    telemetry::log(telemetry::Severity::warning, "search",
                                   "Live watchpoints could not be included in global search",
                                   std::array{telemetry::Field{"recode.error.type", std::string{error.what()}}});
                }
            }
        }
        if (query_view) {
            const auto type_category = [](core::DataTypeKind kind) -> std::string_view {
                switch (kind) {
                    case core::DataTypeKind::pointer:
                        return "pointer";
                    case core::DataTypeKind::array:
                        return "array";
                    case core::DataTypeKind::structure:
                        return "struct";
                    case core::DataTypeKind::union_type:
                        return "union";
                    case core::DataTypeKind::enumeration:
                        return "enum";
                    case core::DataTypeKind::typedef_type:
                        return "typedef";
                    case core::DataTypeKind::function_definition:
                        return "function-signature";
                    default:
                        return "primitive";
                }
            };
            std::unordered_map<std::string, std::string> type_file_paths;
            for (const auto& binding : query_view->data_type_files())
                for (const auto& type_id : binding.type_ids)
                    type_file_paths[type_id] = binding.relative_path;
            const auto type_file = [&](const core::DataTypeDescriptor& type) -> std::string {
                if (const auto binding = type_file_paths.find(type.id); binding != type_file_paths.end())
                    return binding->second;
                return "types/" + type.name + ".h";
            };
            const auto append_type = [&](const core::DataTypeDescriptor& type) {
                const auto relative_path = type_file(type);
                const auto detail = relative_path + " | " + std::to_string(type.size) + " B | " +
                                    std::to_string(type.fields.size()) + " fields";
                if (!lowered_query.empty() &&
                    !query_matches(type.id + " " + type.name + " " + relative_path + " " + detail + " " + type.comment))
                    return;
                add_result(object({{"id", type.id},
                                   {"kind", "types"},
                                   {"entityKind", "types"},
                                   {"category", std::string(type_category(type.kind))},
                                   {"name", type.name},
                                   {"detail", detail},
                                   {"comment", type.comment.empty() ? "No comment" : type.comment},
                                   {"lastModified", static_cast<std::int64_t>(entity_last_modified(type.id))}}),
                           relative_path, "type");
            };
            const auto append_field = [&](const core::DataTypeDescriptor& parent, const core::DataTypeField& field) {
                const auto relative_path = type_file(parent);
                const auto detail = parent.name + "." + field.name + " : " + type_name_for_id(field.type_id);
                if (!lowered_query.empty() && !query_matches(field.id + " " + field.name + " " + detail + " " +
                                                             field.comment + " " + parent.name + " " + relative_path))
                    return;
                add_result(object({{"id", field.id},
                                   {"kind", "fields"},
                                   {"entityKind", "fields"},
                                   {"category", "field"},
                                   {"name", field.name},
                                   {"detail", detail},
                                   {"comment", field.comment.empty() ? "No comment" : field.comment},
                                   {"parentName", parent.name},
                                   {"lastModified", static_cast<std::int64_t>(entity_last_modified(parent.id))}}),
                           relative_path, "field");
            };
            for (const auto& type : query_view->data_types()) {
                if (filter == "all" || filter == "types")
                    append_type(type);
                if (filter == "all" || filter == "types" || filter == "fields")
                    for (const auto& field : type.fields)
                        append_field(type, field);
            }
        }
        for (auto& [bucket, page] : pages) {
            static_cast<void>(bucket);
            for (auto& candidate : page) {
                if (!candidate.source_kind.empty())
                    candidate.result.object()["navigation"] = source_navigation(
                        candidate.source_path, candidate.result.at("id").string(), candidate.source_kind);
                results.emplace_back(std::move(candidate.result));
            }
        }
        std::ranges::stable_sort(results, [](const auto& left, const auto& right) {
            const auto left_time = left.at("lastModified").integer();
            const auto right_time = right.at("lastModified").integer();
            if (left_time != right_time)
                return left_time > right_time;
            return left.at("id").string() < right.at("id").string();
        });
        auto serialized_category_counts = object({});
        std::int64_t total_count{};
        if (category_filter == "all") {
            for (const auto& [category, count] : category_counts) {
                serialized_category_counts.object()[category] = count;
                total_count += count;
            }
        } else {
            for (const auto& [category, count] : category_counts)
                serialized_category_counts.object()[category] = count;
            if (const auto count = category_counts.find(category_filter); count != category_counts.end())
                total_count = count->second;
        }
        return object({{"requestId", request_id},
                       {"results", std::move(results)},
                       {"isComplete", true},
                       {"totalCount", total_count},
                       {"categoryCounts", std::move(serialized_category_counts)}});
    }

    /// Rejects deletion of immutable native analysis facts.
    [[nodiscard]] JsonValue search_delete(const JsonValue& params) {
        const auto id = required_string(params, "id");
        const auto kind = required_string(params, "kind");
        if (kind == "bookmarks") {
            const auto iterator = std::ranges::find(listing_state_.bookmarks, id,
                                                    [](const auto& bookmark) { return bookmark.at("id").string(); });
            if (iterator == listing_state_.bookmarks.end())
                throw RpcError{-32602, "Unknown bookmark"};
            listing_state_.bookmarks.erase(iterator);
            return object({{"deletedId", id}});
        }
        if (kind == "breakpoints") {
            const auto iterator = std::ranges::find(
                listing_state_.breakpoints, id, [](const auto& breakpoint) { return breakpoint.at("id").string(); });
            if (iterator == listing_state_.breakpoints.end()) {
                constexpr std::string_view prefix{"watchpoint."};
                const auto separator = id.rfind('.');
                if (!id.starts_with(prefix) || separator == std::string::npos || separator <= prefix.size())
                    throw RpcError{-32602, "Unknown breakpoint"};
                const auto session_id = id.substr(prefix.size(), separator - prefix.size());
                std::uint64_t watchpoint_id{};
                const auto id_text = std::string_view{id}.substr(separator + 1U);
                const auto [end, error] =
                    std::from_chars(id_text.data(), id_text.data() + id_text.size(), watchpoint_id);
                if (error != std::errc{} || end != id_text.data() + id_text.size())
                    throw RpcError{-32602, "Unknown breakpoint"};
                static_cast<void>(debug_sessions_.handle(
                    "debug/session/watchpoint/remove",
                    object({{"sessionId", session_id}, {"watchpointId", static_cast<std::int64_t>(watchpoint_id)}})));
                return object({{"deletedId", id}});
            }
            const auto address = iterator->at("address").string();
            listing_state_.breakpoints.erase(iterator);
            synchronize_listing_address(address, false);
            return object({{"deletedId", id}});
        }
        throw RpcError{-32001, "Native analysis entities cannot be deleted through this runtime"};
    }

    /// Returns exact generated source ranges for one stable entity and marks declaration locations.
    [[nodiscard]] JsonValue symbol_references(const JsonValue& params) const {
        const auto symbol_id = required_string(params, "symbolId");
        if (!project_state_.facade)
            throw RpcError{-32001, "No project is open"};
        // Stable IDs may belong to canonical type children or generated locals, not only indexed code symbols.
        auto known_symbol = std::ranges::any_of(project_state_.facade->query()->symbols(),
                                                [&](const auto& symbol) { return symbol.id.value() == symbol_id; });
        const auto data_types = project_state_.facade->query()->data_types();
        for (const auto& type : data_types) {
            known_symbol =
                known_symbol || type.id == symbol_id ||
                std::ranges::any_of(type.fields, [&](const auto& field) { return field.id == symbol_id; }) ||
                std::ranges::any_of(type.enum_values, [&](const auto& value) { return value.id == symbol_id; });
            if (type.function_signature)
                for (const auto& parameter : type.function_signature->parameters)
                    known_symbol = known_symbol || parameter.id == symbol_id;
        }
        for (const auto& function : query_state_.functions) {
            known_symbol = known_symbol || function.key.entity.value() == symbol_id ||
                           std::ranges::any_of(function.variables,
                                               [&](const auto& variable) { return variable.id.value() == symbol_id; });
            if (function.signature)
                for (std::size_t index = 0; index < function.signature->parameters.size(); ++index)
                    known_symbol = known_symbol ||
                                   function.key.entity.value() + ".parameter." + std::to_string(index) == symbol_id;
        }
        // Address-derived globals are discovered from decompiler markup, not the canonical symbol index.
        if (!known_symbol && source_state_.repository.generated_global_symbols().empty())
            source_state_.repository.set_generated_global_symbols(collect_generated_global_symbols());
        known_symbol = known_symbol || source_state_.global_symbol_names.contains(symbol_id) ||
                       source_state_.repository.generated_global_symbols().contains(symbol_id);
        if (!known_symbol)
            throw RpcError{-32602, "Unknown symbol"};

        const auto root = std::filesystem::path(project_state_.descriptor.rootPath) / "recode";
        std::map<std::string, std::set<std::string>> type_declarations;
        for (const auto& file : project_state_.facade->query()->data_type_files()) {
            const auto path = (root / file.relative_path).generic_string();
            auto& declarations = type_declarations[path];
            for (const auto& type_id : file.type_ids) {
                declarations.insert(type_id);
                const auto type = project_state_.facade->query()->data_type(type_id);
                if (!type)
                    continue;
                for (const auto& field : type->fields)
                    declarations.insert(field.id);
                for (const auto& value : type->enum_values)
                    declarations.insert(value.id);
                if (type->function_signature)
                    for (const auto& parameter : type->function_signature->parameters)
                        declarations.insert(parameter.id);
            }
        }
        JsonValue::Array references;
        std::set<std::tuple<std::string, std::int64_t, std::int64_t, std::int64_t, std::int64_t>> seen_ranges;
        // Processes one map at a time so references do not duplicate every function's complete source map in memory.
        const auto append_document_references = [&](std::string_view document_path, std::string_view kind,
                                                    const JsonValue::Array& entries) {
            std::optional<std::tuple<std::int64_t, std::int64_t, std::int64_t, std::int64_t>>
                first_variable_declaration;
            // Generated C++ declares locals and parameters before their uses, so the earliest exact mapped token is
            // the declaration when no dedicated edit-target marker exists.
            for (const auto& entry : entries) {
                const auto entity_type = entry.at("entityType").string();
                if (entry.at("entityId").string() != symbol_id ||
                    (entity_type != "local" && entity_type != "parameter"))
                    continue;
                const auto& range = entry.at("range");
                const auto candidate = std::tuple{range.at("startLine").integer(), range.at("startCharacter").integer(),
                                                  range.at("endLine").integer(), range.at("endCharacter").integer()};
                if (!first_variable_declaration || candidate < *first_variable_declaration)
                    first_variable_declaration = candidate;
            }
            for (const auto& entry : entries) {
                const auto entity_type = entry.at("entityType").string();
                const auto entity_id = entry.at("entityId").string();
                const auto* edit_target = entry.find("editTarget");
                bool matches_entity = entity_id == symbol_id;
                bool matches_referenced_type = false;
                auto reference_entity_type = entity_type;
                auto reference_name = entry.at("name").string();
                const bool type_token = entity_type == "type" || (kind == "global-header" && edit_target != nullptr &&
                                                                  edit_target->string() == "type");
                if (type_token && (edit_target == nullptr || edit_target->string() == "type")) {
                    const auto* mapped_type_id = entry.find("typeId");
                    const auto referenced_type_id =
                        edit_target != nullptr && mapped_type_id != nullptr ? mapped_type_id->string() : entity_id;
                    auto referenced_type = project_state_.facade->query()->data_type(referenced_type_id);
                    std::set<std::string> visited_type_ids;
                    while (referenced_type &&
                           (referenced_type->kind == core::DataTypeKind::pointer ||
                            referenced_type->kind == core::DataTypeKind::array) &&
                           visited_type_ids.insert(referenced_type->id).second)
                        referenced_type = project_state_.facade->query()->data_type(referenced_type->element_type);
                    if (referenced_type && referenced_type->id == symbol_id) {
                        matches_referenced_type = true;
                        reference_entity_type = "type";
                        reference_name = referenced_type->name;
                    }
                }
                // A global's declared type shares its stable global ID but is not a reference to the variable.
                if (kind == "global-header" && entity_type == "global" && matches_entity && edit_target != nullptr &&
                    edit_target->string() == "type")
                    matches_entity = false;
                if (!matches_entity && !matches_referenced_type)
                    continue;
                const auto& range = entry.at("range");
                // Function source maps contain both the exact function name and a larger fallback edit range.
                if (edit_target != nullptr && edit_target->string() == "prototype" &&
                    (range.at("startLine").integer() != range.at("endLine").integer() ||
                     range.at("endCharacter").integer() - range.at("startCharacter").integer() !=
                         static_cast<std::int64_t>(reference_name.size())))
                    continue;
                const bool is_declaration =
                    (edit_target != nullptr && edit_target->string() == "prototype") ||
                    (kind == "function-header" && entity_type == "parameter") ||
                    (kind == "global-header" && edit_target != nullptr && edit_target->string() == "name") ||
                    (kind == "type-header" && edit_target == nullptr &&
                     type_declarations[std::string{document_path}].contains(symbol_id)) ||
                    ((entity_type == "local" || entity_type == "parameter") && first_variable_declaration &&
                     *first_variable_declaration ==
                         std::tuple{range.at("startLine").integer(), range.at("startCharacter").integer(),
                                    range.at("endLine").integer(), range.at("endCharacter").integer()});
                const auto path = std::string{document_path};
                const auto key = std::tuple{path, range.at("startLine").integer(), range.at("startCharacter").integer(),
                                            range.at("endLine").integer(), range.at("endCharacter").integer()};
                if (!seen_ranges.insert(key).second)
                    continue;
                references.push_back(object({{"documentPath", path},
                                             {"range", range},
                                             {"entityType", reference_entity_type},
                                             {"entityId", symbol_id},
                                             {"name", reference_name},
                                             {"isDeclaration", is_declaration}}));
            }
        };

        const auto global_path = (root / "globals" / "default.h").generic_string();
        const auto global_map = source_map(object({{"documentPath", global_path}}));
        append_document_references(global_path, "global-header", global_map.at("entries").array());
        for (const auto& file : project_state_.facade->query()->data_type_files()) {
            const auto path = (root / file.relative_path).generic_string();
            const auto map = source_map(object({{"documentPath", path}}));
            append_document_references(path, "type-header", map.at("entries").array());
        }
        for (const auto& function : query_state_.functions) {
            const auto source_path =
                (root / GeneratedSourceRepository::function_source_relative_path(function, ".cpp")).generic_string();
            const auto header_path =
                (root / GeneratedSourceRepository::function_source_relative_path(function, ".h")).generic_string();
            // Direct artifact maps avoid rescanning the complete function index for each source document.
            const auto& artifact = generated_function_artifact(function);
            append_document_references(source_path, "function-source", artifact.entries);
            const auto header_map = generated_function_source_map(function, header_path);
            append_document_references(header_path, "function-header", header_map.at("entries").array());
        }
        return references;
    }

    /// Validates an image ID parameter against the loaded image.
    void validate_image(const JsonValue& params) const {
        if (required_string(params, "imageId") != query_state_.image_id)
            throw RpcError{-32602, "Unknown image ID"};
    }

    /// Lowercases ASCII search text deterministically.
    [[nodiscard]] static std::string lower(std::string value) {
        std::ranges::transform(value, value.begin(),
                               [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        return value;
    }

    /// Returns the first projected instruction address or zero for an empty image.
    [[nodiscard]] std::string first_address() const {
        return query_state_.listing_rows.empty()
                   ? "0x0"
                   : address_string(listing_row_address(query_state_.listing_rows.front(), query_state_.functions,
                                                        query_state_.instructions, query_state_.symbols));
    }

    /// Returns the last projected instruction address or zero for an empty image.
    [[nodiscard]] std::string last_address() const {
        return query_state_.listing_rows.empty()
                   ? "0x0"
                   : address_string(listing_row_address(query_state_.listing_rows.back(), query_state_.functions,
                                                        query_state_.instructions, query_state_.symbols));
    }

    /// Returns the revision visible to generated-source consumers, including
    /// process-local variable renames that have no canonical event yet.
    [[nodiscard]] std::uint64_t source_version() const {
        const auto canonical =
            project_state_.facade ? project_state_.facade->query()->current_revision().value : std::uint64_t{};
        return std::max(canonical, source_state_.source_revision);
    }

    /// Stores the frontend project identity while the runtime facade owns project resources.
    struct Descriptor final {
        std::string id;
        std::string name;
        std::string rootPath;
        std::string binaryPath;
        std::string architecture;
        std::string compiler;
        bool analysisComplete{};
    };

    /// Groups project lifecycle values that are replaced or cleared together after open and close transitions.
    struct ProjectLifecycleState final {
        std::shared_ptr<api::ProjectFacade> facade;
        Descriptor descriptor;
        std::string cleanup_error;
        bool analyzed{};
    };

    /// Keeps canonical query snapshots and their address indexes coherent under the backend request lock.
    struct QueryIndexState final {
        std::vector<core::FunctionSnapshot> functions;
        std::vector<core::Instruction> instructions;
        std::vector<core::Symbol> symbols;
        std::vector<ListingRow> listing_rows;
        std::vector<std::size_t> instruction_positions;
        std::map<core::Address, std::size_t> function_index_by_entry;
        std::map<core::Address, std::size_t> instruction_index_by_address;
        std::vector<std::vector<std::size_t>> function_instruction_indices;
        std::string image_id{"no-image"};
        std::uint64_t preferred_image_base{};
        mutable std::map<std::string, JsonValue::Array> instruction_pcode_cache;
        mutable std::deque<std::string> instruction_pcode_cache_order;
    };

    /// Owns UI-facing listing markers, settings, and stable service timestamps independently of canonical facts.
    struct ListingPresentationState final {
        JsonValue::Array bookmarks;
        JsonValue::Array breakpoints;
        JsonValue settings{ListingRpcService::default_settings()};
        std::uint64_t listing_version{};
        std::uint64_t marker_sequence{};
        std::uint64_t service_timestamp{};
    };

    /// Owns process-local naming overlays and generated source artifacts layered over canonical project data.
    struct SourcePresentationState final {
        GeneratedSourceRepository repository;
        std::map<std::string, std::pair<std::string, std::string>> function_renames;
        std::map<std::string, std::pair<std::string, std::string>> variable_renames;
        std::map<std::string, std::pair<std::string, std::string>> global_renames;
        std::map<std::string, std::string> global_type_overrides;
        mutable std::map<std::string, std::string> global_symbol_names;
        mutable std::map<std::string, std::string> parameter_symbol_names;
        std::uint64_t source_revision{};
    };

    std::shared_ptr<project::RuntimeCore> runtime_;
    DebugSessionRegistry debug_sessions_;
    ProjectLifecycleState project_state_;
    QueryIndexState query_state_;
    ListingPresentationState listing_state_;
    SourcePresentationState source_state_;
    mutable std::mutex mutex_;
};

} // namespace recode::runtime::rpc
