export module recode.runtime.rpc.backend_service;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.runtime.telemetry;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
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

/// Adapts the native project facade and canonical projection to the frontend
/// RPC DTOs. Presentation indexes and marker state stay process-local, while
/// analytical rows always originate from the native query view.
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

    /// Dispatches one validated method and returns its JSON result.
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
            return workspace_load();
        if (method == "workspace/initialize")
            return workspace_initialize(params);
        if (method == "project/status")
            return project_status();
        if (method == "project/create")
            return project_create(params);
        if (method == "project/close")
            return project_close();
        if (method == "analysis/catalog")
            return analysis_catalog();
        if (method == "analysis/start")
            return analysis_start(params);
        if (method == "function/get")
            return function_get(params);
        if (method == "function/prototype/search")
            return function_prototype_search(params);
        if (method == "function/prototype/set")
            return function_prototype_set(params);
        if (method == "function/resolveAddress")
            return function_resolve_address(params);
        if (method == "cfg/get")
            return cfg_get(params);
        if (method == "highPcode/get")
            return high_pcode_get(params);
        if (method == "instructions/get")
            return instructions_get(params);
        if (method == "decompiler/get")
            return decompiler_get(params);
        if (method == "instruction/delete")
            return instruction_delete(params);
        if (method == "listing/info")
            return listing_info(params);
        if (method == "listing/range")
            return listing_range(params);
        if (method == "listing/resolvePosition")
            return listing_resolve_position(params);
        if (method == "listing/edges")
            return listing_edges(params);
        if (method == "listing/bookmarks")
            return listing_bookmarks();
        if (method == "listing/bookmark/create")
            return bookmark_create(params);
        if (method == "listing/bookmark/update")
            return bookmark_update(params);
        if (method == "listing/bookmark/delete")
            return bookmark_delete(params);
        if (method == "listing/breakpoints")
            return listing_breakpoints();
        if (method == "listing/breakpoint/set")
            return breakpoint_set(params);
        if (method == "listing/settings/get")
            return settings_get();
        if (method == "listing/settings/set")
            return settings_set(params);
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
            return types_get();
        if (method == "type/get")
            return type_get(params);
        if (method == "type/create")
            return type_create(params);
        if (method == "type/update")
            return type_update(params);
        if (method == "type/delete")
            return type_delete(params);
        if (method == "type/file/list")
            return type_file_list(params);
        if (method == "type/file/create")
            return type_file_create(params);
        if (method == "type/file/update")
            return type_file_update(params);
        if (method == "type/file/delete")
            return type_file_delete(params);
        if (method == "type/impact")
            return type_impact(params);
        if (method == "search/global")
            return search_global(params);
        if (method == "search/delete")
            return search_delete(params);
        if (method == "function/dependencies")
            return function_dependencies(params);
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

    /// Returns the current UTC Unix timestamp in milliseconds for service-owned entities.
    [[nodiscard]] std::uint64_t current_time_millis() {
        const auto wall_clock = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
                .count());
        service_timestamp_ = std::max(wall_clock, service_timestamp_ + 1U);
        return service_timestamp_;
    }

    /// Reads the latest durable entity timestamp, using zero for legacy or non-projected entities.
    [[nodiscard]] std::uint64_t entity_last_modified(std::string_view id) const {
        if (!facade_)
            return 0;
        return facade_->query()->last_modified_at(id).value_or(0);
    }

    /// Returns the stable Ghidra-style source basename derived only from the
    /// function entry address.  Display-name changes must never move generated
    /// files, matching the mock backend's `FUN_<address>` convention.
    [[nodiscard]] static std::string function_source_name(const core::FunctionSnapshot& function) {
        const auto address = address_string(function.key.entry);
        return "FUN_" + address.substr(2);
    }

    /// Returns one project-relative generated function path for the requested
    /// extension.  The directory and filename intentionally use the same
    /// address-derived basename as the mock backend.
    [[nodiscard]] static std::filesystem::path function_source_relative_path(const core::FunctionSnapshot& function,
                                                                             std::string_view extension) {
        const auto name = function_source_name(function);
        return std::filesystem::path("functions") / name / (name + std::string(extension));
    }

    /// Tests whether a document path is the generated source/header belonging
    /// to one function, accepting both frontend absolute paths and relative
    /// paths while normalizing Windows separators.
    [[nodiscard]] static bool is_function_document_path(std::string path, const core::FunctionSnapshot& function,
                                                        std::string_view extension) {
        std::ranges::replace(path, '\\', '/');
        const auto expected = function_source_relative_path(function, extension).generic_string();
        return path == expected || path.ends_with("/" + expected);
    }

    /// Returns the directly called projected functions in deterministic source
    /// order.  Native flow targets are used instead of display names so calls
    /// to renamed functions still include the correct stable header.
    [[nodiscard]] std::vector<const core::FunctionSnapshot*>
    called_functions(const core::FunctionSnapshot& function) const {
        const auto function_index = function_index_by_entry_.find(function.key.entry);
        if (function_index == function_index_by_entry_.end())
            return {};
        std::set<std::size_t> callee_indices;
        for (const auto instruction_index : function_instruction_indices_[function_index->second]) {
            const auto& instruction = instructions_[instruction_index];
            const auto is_call = instruction.flow.kind == core::FlowKind::call ||
                                 instruction.flow.kind == core::FlowKind::conditional_call ||
                                 instruction.flow.kind == core::FlowKind::indirect_call ||
                                 instruction.flow.kind == core::FlowKind::branch ||
                                 instruction.flow.kind == core::FlowKind::conditional_branch;
            if (!is_call || !instruction.flow.target)
                continue;
            const auto callee = function_index_by_entry_.find(*instruction.flow.target);
            if (callee != function_index_by_entry_.end() &&
                functions_[callee->second].key.entity != function.key.entity)
                callee_indices.insert(callee->second);
        }
        std::vector<const core::FunctionSnapshot*> result;
        result.reserve(callee_indices.size());
        for (const auto index : callee_indices)
            result.push_back(&functions_[index]);
        std::ranges::sort(result, [](const auto* left, const auto* right) {
            return function_source_name(*left) < function_source_name(*right);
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

    /// Creates an empty listing settings object using the documented defaults.
    [[nodiscard]] static JsonValue default_settings() {
        return object({
            {"showPCode", true},
            {"showAddresses", true},
            {"showHexBytes", true},
            {"showEolComments", true},
            {"showXRefs", true},
            {"showJumpArrows", true},
            {"showFunctionHeaders", true},
            {"showDataTypes", true},
            {"showBreakpoints", true},
            {"showBookmarks", true},
            {"maxPCodeLines", std::int64_t{20}},
            {"columnWidths",
             object({{"address", std::int64_t{128}}, {"bytes", std::int64_t{160}}, {"code", std::int64_t{120}}})},
        });
    }

    /// Returns the active image identifier, or the stable empty-workspace ID.
    [[nodiscard]] const std::string& image_id() const noexcept {
        return image_id_;
    }

    /// Converts one native function snapshot into a frontend summary.
    [[nodiscard]] JsonValue function_summary(const core::FunctionSnapshot& function) const {
        return object({
            {"id", function.key.entity.value()},
            {"name", function.name.empty() ? function.key.entity.value() : function.name},
            {"entry", address_string(function.key.entry)},
            {"end", address_string(function_end(function))},
            {"imageId", image_id_},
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
        if (!signature && facade_) {
            const auto decompiled = facade_->decompile(function.key).get();
            if (decompiled && !decompiled->c_source.empty())
                signature = function_signature_for_source(function, decompiled->c_source);
        }
        // Keep metadata reads consistent with source and source-map views for process-local parameter renames.
        if (signature)
            for (std::size_t index = 0; index < signature->parameters.size(); ++index) {
                const auto parameter_id = function.key.entity.value() + ".parameter." + std::to_string(index);
                if (const auto rename = variable_renames_.find(parameter_id); rename != variable_renames_.end())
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
            if (facade_) {
                const auto name = facade_->register_name(space, location.offset, location.size);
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
        if (descriptor_.architecture.find("64") != std::string::npos ||
            descriptor_.architecture.find("x64") != std::string::npos)
            return core::ProcessorContext{{{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}}};
        return core::ProcessorContext{{{"addrsize", 1}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 0}}};
    }

    /// Returns one instruction's stored or lazily decoded p-code from the bounded FIFO project cache.
    [[nodiscard]] JsonValue::Array instruction_pcode(const core::Instruction& instruction) const {
        const auto key = address_string(instruction.key.address);
        if (const auto cached = instruction_pcode_cache_.find(key); cached != instruction_pcode_cache_.end())
            return cached->second;

        JsonValue::Array result;
        const auto append_operations = [&](const auto& operations) {
            for (std::size_t index = 0; index < operations.size(); ++index)
                result.push_back(pcode_operation(operations[index], key, index));
        };
        if (!instruction.pcode.operations.empty()) {
            append_operations(instruction.pcode.operations);
        } else if (facade_ && !instruction.bytes.empty()) {
            const core::contracts::DecodeRequest request{instruction.key.address, instruction.bytes,
                                                         instruction_processor_context()};
            const auto decoded = facade_->decode_instruction(request);
            if (decoded) {
                append_operations(decoded->pcode);
            } else {
                telemetry::log(
                    telemetry::Severity::warning, "listing", "Instruction p-code could not be decoded",
                    std::array{telemetry::Field{"recode.error.code", std::string{"instruction_decode_failed"}}});
            }
        }

        if (instruction_pcode_cache_.size() >= instruction_pcode_cache_limit) {
            instruction_pcode_cache_.erase(instruction_pcode_cache_order_.front());
            instruction_pcode_cache_order_.pop_front();
        }
        instruction_pcode_cache_order_.push_back(key);
        instruction_pcode_cache_.emplace(key, result);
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
        instructions_.clear();
        function_index_by_entry_.clear();
        instruction_index_by_address_.clear();
        function_instruction_indices_.clear();
        instruction_pcode_cache_.clear();
        instruction_pcode_cache_order_.clear();
        functions_.clear();
        symbols_.clear();
        listing_rows_.clear();
        instruction_positions_.clear();
        if (!facade_)
            return;
        const auto query = facade_->query();
        if (!query)
            return;
        functions_ = query->functions();
        for (auto& function : functions_) {
            if (const auto rename = function_renames_.find(function.key.entity.value());
                rename != function_renames_.end())
                function.name = rename->second.second;
            if (function.signature)
                for (std::size_t index = 0; index < function.signature->parameters.size(); ++index) {
                    const auto id = function.key.entity.value() + ".parameter." + std::to_string(index);
                    if (const auto rename = variable_renames_.find(id); rename != variable_renames_.end())
                        function.signature->parameters[index].name = rename->second.second;
                }
            for (auto& variable : function.variables)
                if (const auto rename = variable_renames_.find(variable.id.value()); rename != variable_renames_.end())
                    variable.name = rename->second.second;
        }
        instructions_ = query->instructions();
        symbols_ = query->symbols();
        std::ranges::sort(functions_,
                          [](const auto& left, const auto& right) { return left.key.entry < right.key.entry; });
        std::ranges::sort(instructions_,
                          [](const auto& left, const auto& right) { return left.key.address < right.key.address; });
        // Older persisted function events did not contain CFG fields, so recover their views from canonical flow facts.
        for (auto& function : functions_)
            if (function.blocks.empty())
                function.blocks = core::build_basic_blocks(function, instructions_);
        function_instruction_indices_.resize(functions_.size());
        for (std::size_t function_index = 0; function_index < functions_.size(); ++function_index) {
            const auto& function = functions_[function_index];
            function_index_by_entry_.emplace(function.key.entry, function_index);
            auto& owned_instructions = function_instruction_indices_[function_index];
            for (const auto& range : function.body.ranges()) {
                auto instruction = std::ranges::lower_bound(instructions_, range.start, {},
                                                            [](const auto& value) { return value.key.address; });
                while (instruction != instructions_.end() && instruction->key.address.space == range.start.space &&
                       instruction->key.address.offset <= range.end.offset) {
                    owned_instructions.push_back(static_cast<std::size_t>(instruction - instructions_.begin()));
                    ++instruction;
                }
            }
        }
        for (std::size_t index = 0; index < instructions_.size(); ++index)
            instruction_index_by_address_.try_emplace(instructions_[index].key.address, index);
        if (!preserve_source_artifacts)
            source_artifacts_.clear();
        generated_global_symbols_.clear();
        std::size_t next_function = 0;
        for (std::size_t instruction_index = 0; instruction_index < instructions_.size(); ++instruction_index) {
            const auto& instruction = instructions_[instruction_index];
            while (next_function < functions_.size() &&
                   functions_[next_function].key.entry.offset <= instruction.key.address.offset) {
                listing_rows_.push_back(ListingRow{true, instruction_index, next_function});
                ++next_function;
            }
            listing_rows_.push_back(ListingRow{false, instruction_index, 0});
        }
        while (next_function < functions_.size()) {
            listing_rows_.push_back(ListingRow{true, instructions_.size(), next_function});
            ++next_function;
        }
        for (std::size_t symbol_index = 0; symbol_index < symbols_.size(); ++symbol_index) {
            const auto& symbol = symbols_[symbol_index];
            if (!symbol.address)
                continue;
            const auto covered = std::ranges::any_of(instructions_, [&](const auto& instruction) {
                const auto start = instruction.key.address.offset;
                const auto end = start + std::max<std::uint64_t>(instruction.length, 1U);
                return instruction.key.address.space == symbol.address->space && symbol.address->offset >= start &&
                       symbol.address->offset < end;
            });
            if (!covered)
                listing_rows_.push_back(ListingRow{false, instructions_.size(), 0, true, symbol_index});
        }
        // The frontend scrolls by this logical stream, so every row must share one address order.
        // Headers remain immediately before their entry instruction at equal addresses.
        std::ranges::stable_sort(listing_rows_, [&](const auto& left, const auto& right) {
            const auto left_address = listing_row_address(left);
            const auto right_address = listing_row_address(right);
            if (left_address != right_address)
                return left_address < right_address;
            if (left.function_header != right.function_header)
                return left.function_header;
            return left.data_row < right.data_row;
        });
        instruction_positions_.assign(instructions_.size(), listing_rows_.size());
        for (std::size_t position = 0; position < listing_rows_.size(); ++position) {
            const auto& row = listing_rows_[position];
            if (!row.function_header && !row.data_row && row.instruction_index < instruction_positions_.size())
                instruction_positions_[row.instruction_index] = position;
        }
        if (!instructions_.empty()) {
            image_id_ = "image." + descriptor_.id;
            listing_version_ = query->current_revision().value;
        }
    }

    /// Evicts generated source for one function after a parameter or local name overlay changes.
    /// @param function_id Stable ID of the function whose source artifact must be regenerated.
    void invalidate_function_source_artifacts(std::string_view function_id) {
        const auto prefix = std::string{function_id} + ":";
        std::erase_if(source_artifacts_, [&](const auto& artifact) { return artifact.first.starts_with(prefix); });
    }

    /// Writes the user-visible project descriptor after successful PE loading.
    void write_descriptor() {
        std::error_code error;
        std::filesystem::create_directories(std::filesystem::path(descriptor_.rootPath) / ".recode", error);
        if (error)
            throw RpcError{-32001, "Unable to create project metadata directory: " + error.message()};
        std::ofstream output(std::filesystem::path(descriptor_.rootPath) / ".recode" / "project.json",
                             std::ios::binary | std::ios::trunc);
        if (!output)
            throw RpcError{-32001, "Unable to write .recode/project.json"};
        output << object({
                             {"id", descriptor_.id},
                             {"name", descriptor_.name},
                             {"rootPath", descriptor_.rootPath},
                             {"binaryPath", descriptor_.binaryPath},
                             {"architecture", descriptor_.architecture},
                             {"compiler", descriptor_.compiler},
                             {"analysisComplete", analyzed_},
                         })
                      .stringify();
    }

    /// Removes backend-owned generated files and records cleanup failures for the closing RPC.
    void remove_generated_root(std::string_view root_path) noexcept {
        if (root_path.empty())
            return;
        std::error_code error;
        const auto root = std::filesystem::path(root_path) / "recode";
        if (!std::filesystem::exists(root, error)) {
            if (error)
                cleanup_error_ = "Unable to inspect generated source root: " + error.message();
            return;
        }
        for (const auto& entry : std::filesystem::recursive_directory_iterator(root, error)) {
            if (error)
                break;
            if (!entry.is_regular_file(error))
                continue;
            make_generated_writable(entry.path(), error);
            if (error)
                break;
        }
        if (!error)
            std::filesystem::remove_all(root, error);
        if (error)
            cleanup_error_ = "Unable to remove generated source root: " + error.message();
    }

    /// Closes the active facade and clears every project-scoped process-local value.
    void close_project() noexcept {
        const auto previous_root = descriptor_.rootPath;
        clear_listing_breakpoints_from_debug_sessions();
        if (facade_)
            facade_->close();
        remove_generated_root(previous_root);
        facade_.reset();
        functions_.clear();
        instructions_.clear();
        function_index_by_entry_.clear();
        instruction_index_by_address_.clear();
        function_instruction_indices_.clear();
        instruction_pcode_cache_.clear();
        instruction_pcode_cache_order_.clear();
        symbols_.clear();
        listing_rows_.clear();
        instruction_positions_.clear();
        bookmarks_.clear();
        breakpoints_.clear();
        marker_sequence_ = 0;
        source_artifacts_.clear();
        function_renames_.clear();
        variable_renames_.clear();
        global_renames_.clear();
        global_type_overrides_.clear();
        global_symbol_names_.clear();
        generated_global_symbols_.clear();
        parameter_symbol_names_.clear();
        source_revision_ = 0;
        listing_version_ = 0;
        descriptor_ = {};
        preferred_image_base_ = 0;
        image_id_ = "no-image";
        analyzed_ = false;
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
        if (!cleanup_error_.empty()) {
            const auto failure = std::exchange(cleanup_error_, {});
            throw RpcError{-32001, failure};
        }
        descriptor_ = next;
        core::BinaryArtifact artifact;
        artifact.id = core::ArtifactId{descriptor_.id + ".binary"};
        artifact.display_name = descriptor_.name;
        artifact.format = "PE";
        artifact.locator = descriptor_.binaryPath;
        artifact.byte_size = std::filesystem::file_size(descriptor_.binaryPath);
        artifact.architecture_hint = descriptor_.architecture;
        artifact.primary = true;
        project::ProjectConfig config;
        config.id = core::ProjectId{descriptor_.id};
        config.directory = std::filesystem::path(descriptor_.rootPath) / ".recode" / "runtime";
        config.primary_artifact = std::move(artifact);
        config.load_options.strict = true;
        config.load_options.parse_directories = true;
        config.promote_legacy_analysis = true;
        auto opened = api::ProjectFacade::open(runtime_, std::move(config));
        if (!opened)
            throw RpcError{-32001, "Unable to open native project: " + opened.error().message};
        facade_ = std::move(*opened);
        const auto loaded = facade_->load();
        if (!loaded) {
            facade_->close();
            facade_.reset();
            throw RpcError{-32001, "Unable to load PE image: " + loaded.error().message};
        }
        preferred_image_base_ = loaded->preferred_image_base;
        analyzed_ = false;
        ensure_builtin_type_projection();
        refresh_model();
        write_descriptor();
        if (descriptor_.analysisComplete)
            run_native_analysis();
    }

    /// Seeds demo and analyzer-fixture types for empty projects, including the packet-control bitfield example, and
    /// migrates missing native primitive aliases in existing projects. All types and file bindings are persisted as
    /// ordinary projection events.
    void ensure_builtin_type_projection() {
        if (!facade_)
            return;
        const auto existing_types = facade_->query()->data_types();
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
            const auto result = facade_->upsert_data_type(type);
            if (!result)
                throw RpcError{-32001, "Unable to seed native data type: " + result.error().message};
        }
        if (!seed_default_types) {
            auto type_files = facade_->query()->data_type_files();
            auto primitive_file =
                std::ranges::find_if(type_files, [](const auto& file) { return file.id == "type-file.primitives"; });
            const bool create_binding = primitive_file == type_files.end();
            core::DataTypeFileBinding binding =
                create_binding ? core::DataTypeFileBinding{"type-file.primitives", "types/primitives.h", {}, true}
                               : *primitive_file;
            const auto migrated_types = facade_->query()->data_types();
            // Keep persisted header membership/order and append only newly seeded primitive aliases.
            for (const auto& type : migrated_types) {
                if (type.file_id == binding.id &&
                    std::ranges::find(binding.type_ids, type.id) == binding.type_ids.end())
                    binding.type_ids.push_back(type.id);
            }
            if (create_binding || binding.type_ids != primitive_file->type_ids) {
                const auto result = facade_->upsert_data_type_file(binding);
                if (!result)
                    throw RpcError{-32001, "Unable to migrate primitive type file: " + result.error().message};
            }
            return;
        }
        const auto primitives = facade_->upsert_data_type_file(core::DataTypeFileBinding{
            "type-file.primitives",
            "types/primitives.h",
            {"type.int1", "type.uint1", "type.int2", "type.uint2", "type.int4", "type.uint4", "type.int8", "type.uint8",
             "type.uint32", "type.uint64", "type.undefined", "type.undefined1", "type.undefined2", "type.undefined4",
             "type.undefined8", "type.void"},
            true});
        if (!primitives)
            throw RpcError{-32001, "Unable to seed primitive type file: " + primitives.error().message};
        const auto player_file = facade_->upsert_data_type_file(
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
        const auto integration_file = facade_->upsert_data_type_file(
            core::DataTypeFileBinding{"type-file.test_analyzers_integration", "types/test_analyzers_integration.h",
                                      std::move(integration_type_ids), true});
        if (!integration_file)
            throw RpcError{-32001,
                           "Unable to seed analyzer integration type file: " + integration_file.error().message};
    }

    /// Returns the project status DTO required by the extension lifecycle.
    [[nodiscard]] JsonValue project_status() const {
        if (!facade_)
            return object({{"state", "closed"}, {"analysisStatus", "not-analyzed"}});
        return object({
            {"state", "open"},
            {"analysisStatus", analyzed_ ? "ready" : "not-analyzed"},
            {"project", object({
                            {"id", descriptor_.id},
                            {"name", descriptor_.name},
                            {"rootPath", descriptor_.rootPath},
                            {"binaryPath", descriptor_.binaryPath},
                            {"architecture", descriptor_.architecture},
                            {"compiler", descriptor_.compiler},
                            {"analysisComplete", analyzed_},
                        })},
        });
    }

    /// Returns the image/functions snapshot before or after project creation.
    [[nodiscard]] JsonValue workspace_load() const {
        JsonValue::Array functions;
        for (const auto& function : functions_)
            functions.push_back(function_summary(function));
        auto result = object({
            {"image", object({
                          {"imageId", image_id_},
                          {"name", descriptor_.name.empty() ? "workspace" : descriptor_.name},
                          {"architecture", descriptor_.architecture.empty() ? "unknown" : descriptor_.architecture},
                          {"imageBase", first_address()},
                          {"preferredImageBase", address_string(preferred_image_base_)},
                          {"imageEnd", last_address()},
                      })},
            {"functions", std::move(functions)},
            {"backendVersion", "recode-cpp23/1.0"},
            {"backendBuildTimestamp", RECODE_BACKEND_BUILD_TIMESTAMP},
            {"project", project_status()},
        });
        return result;
    }

    /// Returns the generated tree after initializing a project workspace.
    [[nodiscard]] JsonValue workspace_initialize(const JsonValue& params) {
        if (const auto* descriptor = params.find("project"); descriptor != nullptr)
            if (!descriptor->is_object())
                throw RpcError{-32602, "project must be an object"};
        if (!facade_ && params.find("project") != nullptr)
            open_descriptor(*params.find("project"));
        return source_tree();
    }

    /// Creates a real project and loads the requested PE image.
    [[nodiscard]] JsonValue project_create(const JsonValue& params) {
        open_descriptor(required_object(params, "project"));
        return project_status();
    }

    /// Closes the current project and returns the closed status.
    [[nodiscard]] JsonValue project_close() {
        close_project();
        if (!cleanup_error_.empty()) {
            const auto failure = std::exchange(cleanup_error_, {});
            throw RpcError{-32001, failure};
        }
        return project_status();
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
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        auto analyzed = options ? facade_->analyze(*options) : facade_->analyze();
        if (!analyzed && analyzed.error().message.find("revision changed") != std::string::npos)
            analyzed = options ? facade_->analyze(*options) : facade_->analyze();
        if (!analyzed)
            throw RpcError{-32001, "Native analysis failed: " + analyzed.error().message};
        analyzed_ = true;
        refresh_model();
        write_descriptor();
    }

    /// Creates one setting descriptor for the analyzer configuration dialog.
    [[nodiscard]] static JsonValue analyzer_setting(std::string id, std::string label, std::string description,
                                                    std::string kind, JsonValue default_value,
                                                    JsonValue::Array options = {}) {
        JsonValue::Object setting{{"id", std::move(id)},
                                  {"label", std::move(label)},
                                  {"description", std::move(description)},
                                  {"kind", std::move(kind)},
                                  {"defaultValue", std::move(default_value)}};
        if (!options.empty())
            setting.emplace("options", std::move(options));
        return JsonValue{std::move(setting)};
    }

    /// Creates one selectable registered analyzer descriptor and its settings.
    [[nodiscard]] static JsonValue analyzer_definition(std::string id, std::string name, std::string description,
                                                       std::string detail, bool default_enabled,
                                                       JsonValue::Array settings = {}) {
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"description", std::move(description)},
                       {"detail", std::move(detail)},
                       {"defaultEnabled", default_enabled},
                       {"settings", std::move(settings)}});
    }

    /// Returns the real built-in analyzer catalog; PE image parsing is a load step.
    [[nodiscard]] JsonValue analysis_catalog() const {
        return JsonValue::Array{
            analyzer_definition("aggressive-instruction-finder", "Aggressive Instruction Finder",
                                "Searches undefined executable memory for likely instruction starts.",
                                "Requires a sufficiently large known function set before searching.", false,
                                {analyzer_setting("minimumFunctions", "Minimum known functions",
                                                  "Begin aggressive discovery only after this many functions exist.",
                                                  "number", std::int64_t{20})}),
            analyzer_definition(
                "apply-data-archives", "Apply Data Archives",
                "Applies selected datatype archives to the loaded program.",
                "Enter archive paths separated by semicolons. This analyzer is opt-in.", false,
                {analyzer_setting("archivePaths", "Data archive paths",
                                  "Filesystem paths to datatype archives, separated by semicolons.", "text", ""),
                 analyzer_setting("applySourceLanguageArchives", "Apply processor archives",
                                  "Include datatype archives associated with the source language.", "checkbox", true)}),
            analyzer_definition(
                "ascii-strings", "ASCII Strings", "Finds and defines printable ASCII strings.",
                "String length, alignment, termination, and overlap policies are configurable.", true,
                {analyzer_setting("minimumLength", "Minimum string length", "Ignore shorter strings.", "number",
                                  std::int64_t{5}),
                 analyzer_setting("alignment", "String alignment", "Required start alignment.", "select", "1",
                                  {"1", "2", "4"}),
                 analyzer_setting("requireNullTermination", "Require null termination",
                                  "Only define strings with a null terminator.", "checkbox", true),
                 analyzer_setting("searchAccessibleMemory", "Search accessible memory",
                                  "Include readable, writable, or executable memory regions.", "checkbox", true),
                 analyzer_setting("allowMiddleReferences", "Allow references into strings",
                                  "Keep strings even when references target their interior.", "checkbox", true),
                 analyzer_setting("allowExistingSubstrings", "Allow existing data overlaps",
                                  "Permit string matches overlapping existing data.", "checkbox", true),
                 analyzer_setting("endAlignment", "String end alignment", "Required alignment for string terminators.",
                                  "number", std::int64_t{4}),
                 analyzer_setting("forceModelReload", "Reload string model",
                                  "Reload the configured string model before scanning.", "checkbox", false),
                 analyzer_setting("modelFile", "String model file", "Path to the string recognition model.", "text",
                                  "StringModel.sng"),
                 analyzer_setting("createOneTime", "Create one-time strings",
                                  "Create accepted strings only once per analysis run.", "checkbox", true)}),
            analyzer_definition(
                "call-convention-id", "Call Convention ID",
                "Identifies explicit calling-convention information in decompiler output.",
                "Only applies conventions emitted by the native decompiler.", false,
                {analyzer_setting("decompilerTimeoutMs", "Decompiler timeout (ms)",
                                  "Maximum time allowed for each decompiler request.", "number", std::int64_t{30000})}),
            analyzer_definition("call-fixup-installer", "Call-Fixup Installer",
                                "Applies known call-fixup behavior to matching external calls.",
                                "Uses the built-in call-fixup rules for the loaded processor.", true),
            analyzer_definition("constant-propagation", "Constant Propagation",
                                "Tracks stable values through instruction and p-code flow.",
                                "Provides value facts used by reference and address-table analyzers.", true),
            analyzer_definition(
                "condense-filler-bytes", "Condense Filler Bytes",
                "Identifies repeated filler bytes following analyzed functions.",
                "Automatically detects the dominant filler byte unless configured otherwise.", true,
                {analyzer_setting("minimumLength", "Minimum filler length", "Ignore shorter undefined filler runs.",
                                  "number", std::int64_t{1}),
                 analyzer_setting("autoDetect", "Detect filler byte automatically",
                                  "Choose the dominant adjacent byte value.", "checkbox", true),
                 analyzer_setting("fillerByte", "Filler byte", "Byte value used when auto-detection is off.", "number",
                                  std::int64_t{0})}),
            analyzer_definition(
                "create-address-tables", "Create Address Tables",
                "Discovers contiguous pointer tables in initialized image memory.",
                "Tables are opt-in because pointer-like data can produce false positives.", false,
                {analyzer_setting("minimumEntries", "Minimum table entries",
                                  "Require this many valid pointers in a table.", "number", std::int64_t{2}),
                 analyzer_setting("alignment", "Pointer alignment", "Required byte alignment for table starts.",
                                  "number", std::int64_t{4}),
                 analyzer_setting("autoLabel", "Label discovered tables",
                                  "Assign generated labels to recognized tables.", "checkbox", false),
                 analyzer_setting("relocationGuide", "Use relocations as guidance",
                                  "Prefer pointer candidates supported by relocations.", "checkbox", true),
                 analyzer_setting("pointerAlignment", "Pointer alignment",
                                  "Required alignment for table pointer values.", "number", std::int64_t{1}),
                 analyzer_setting("minimumPointerAddress", "Minimum pointer address",
                                  "Ignore pointers below this virtual address.", "number", std::int64_t{0x1024}),
                 analyzer_setting("maximumDistance", "Maximum table distance",
                                  "Maximum gap between candidate table entries.", "number", std::int64_t{0xffffff}),
                 analyzer_setting("allowOffcuts", "Allow pointer offcuts",
                                  "Accept pointers into the middle of known objects.", "checkbox", false)}),
            analyzer_definition("data-reference", "Data Reference", "Finds references from code to data objects.",
                                "Uses decoded operands, p-code, and known address facts.", true),
            analyzer_definition(
                "decompiler-parameter-id", "Decompiler Parameter ID",
                "Recovers parameter and return-value information from decompiler output.",
                "This additional decompiler pass is opt-in.", false,
                {analyzer_setting("decompilerTimeoutMs", "Decompiler timeout (ms)",
                                  "Maximum time allowed for each decompiler request.", "number", std::int64_t{30000})}),
            analyzer_definition(
                "decompiler-switch-analysis", "Decompiler Switch Analysis",
                "Recovers switch tables and case edges from decompiler flow.",
                "Switch recovery is opt-in and runs after initial disassembly.", false,
                {analyzer_setting("decompilerTimeoutMs", "Decompiler timeout (ms)",
                                  "Maximum time allowed for each decompiler request.", "number", std::int64_t{30000})}),
            analyzer_definition(
                "demangler-microsoft", "Microsoft Demangler", "Demangles Microsoft C++ symbol names and namespaces.",
                "Applies recognized names and supported function signatures.", true,
                {analyzer_setting("applyFunctionSignatures", "Apply function signatures",
                                  "Apply supported signatures recovered from mangled names.", "checkbox", true),
                 analyzer_setting("applyNamespaces", "Apply namespaces",
                                  "Create namespace hierarchy from qualified names.", "checkbox", true)}),
            analyzer_definition(
                "disassemble-entry-points", "Disassemble Entry Points",
                "Disassembles executable entry points and metadata-provided function starts.",
                "Seeds initial function discovery from PE metadata.", true,
                {analyzer_setting("respectExecuteFlag", "Restrict to executable regions",
                                  "Do not disassemble memory without the PE execute permission.", "checkbox", true),
                 analyzer_setting("maximumInstructions", "Maximum instructions",
                                  "Upper bound on instructions decoded in this analysis run.", "number",
                                  std::int64_t{100000})}),
            analyzer_definition("embedded-media", "Embedded Media",
                                "Finds validated embedded images, audio, and media payloads.",
                                "Only recognized and structurally valid media formats are materialized.", true),
            analyzer_definition("external-entry-references", "External Entry References",
                                "Resolves calls and references to imported or external entry points.",
                                "Uses the PE import table and external symbol model.", true),
            analyzer_definition(
                "function-id", "Function ID", "Matches function signatures against configured Function ID databases.",
                "Uses the available database set and conservative match limits.", true,
                {analyzer_setting("databasePaths", "Function ID database paths",
                                  "Semicolon-separated paths to signature databases.", "text", ""),
                 analyzer_setting("minimumInstructions", "Minimum instructions",
                                  "Skip shorter functions during fingerprinting.", "number", std::int64_t{10}),
                 analyzer_setting("maximumMatches", "Maximum candidate matches",
                                  "Limit ambiguous candidates returned per function.", "number", std::int64_t{3})}),
            analyzer_definition(
                "function-start-search", "Function Start Search",
                "Uses processor pattern files to find additional function boundaries.",
                "Post-analysis searches can be enabled independently.", true,
                {analyzer_setting("afterCode", "Search after code analysis",
                                  "Run a follow-up function-start pass after code is defined.", "checkbox", false),
                 analyzer_setting("afterData", "Search after data analysis",
                                  "Run a follow-up function-start pass after data is defined.", "checkbox", false),
                 analyzer_setting("patternRoot", "Processor pattern directory",
                                  "Optional directory containing function-start pattern files.", "text", "")}),
            analyzer_definition(
                "non-returning-functions", "Non-Returning Functions",
                "Identifies known and call-graph-inferred non-returning functions.",
                "Known-name and call-site discovery can be enabled independently.", true,
                {analyzer_setting("knownFunctions", "Mark known functions", "Use the built-in no-return function list.",
                                  "checkbox", true),
                 analyzer_setting("discoveredFunctions", "Discover from call sites",
                                  "Infer no-return behavior from repeated caller evidence.", "checkbox", true),
                 analyzer_setting("callSiteThreshold", "Minimum caller count",
                                  "Require this many distinct callers for inferred functions.", "number",
                                  std::int64_t{3}),
                 analyzer_setting("noReturnNamesFile", "No-return names file",
                                  "Optional file containing additional no-return function names.", "text", "")}),
            analyzer_definition("pdb-universal", "PDB Universal", "Loads symbols and types from a PDB file.",
                                "Provide a PDB path to enable this optional analyzer.", false,
                                {analyzer_setting("pdbPath", "PDB path", "Path to the PDB file to load.", "text", "")}),
            analyzer_definition("pdb-msdia", "PDB MSDIA", "Loads PDB records through Microsoft's DIA provider.",
                                "Requires a compatible DIA installation and an explicit PDB path.", false,
                                {analyzer_setting("pdbPath", "PDB path", "Path to the PDB file to load.", "text", "")}),
            analyzer_definition("reference", "Reference", "Creates control-flow and operand references.",
                                "Includes direct, indirect, and computed flow targets.", true),
            analyzer_definition("scalar-operand-references", "Scalar Operand References",
                                "Creates references for scalar operands that resolve to image addresses.",
                                "Uses propagated constants to avoid register-relative false positives.", true),
            analyzer_definition(
                "shared-return-calls", "Shared Return Calls",
                "Recognizes shared return sequences and call-return flow overrides.",
                "The default policy limits conversion to contiguous function bodies.", true,
                {analyzer_setting("contiguousOnly", "Require contiguous functions",
                                  "Only apply to functions with contiguous bodies.", "checkbox", true),
                 analyzer_setting("allowConditionalJumps", "Allow conditional jumps",
                                  "Consider conditional shared-return jump patterns.", "checkbox", false)}),
            analyzer_definition(
                "stack", "Stack", "Recovers stack frames, variables, and stack references.",
                "Optional stack parameters are disabled unless requested.", true,
                {analyzer_setting("createParameters", "Create stack parameters",
                                  "Treat positive stack offsets as function parameters.", "checkbox", false)}),
            analyzer_definition("subroutine-references", "Subroutine References",
                                "Follows control-flow calls and creates discovered function bodies.",
                                "Seeds reachable callees during automatic analysis.", true),
            analyzer_definition("variadic-function-signature-override", "Variadic Function Signature Override",
                                "Infers variadic call signatures from format strings.",
                                "Applies overrides only when a supported format string is validated.", false),
            analyzer_definition("windows-pe-x86-propagate-external-parameters", "Windows PE x86 External Parameters",
                                "Propagates parameter information to Windows PE x86 imports.",
                                "Applies only to supported x86 calling conventions and imports.", true),
            analyzer_definition("windows-resource-reference", "Windows Resource Reference",
                                "Connects references to strings and records in the PE resource section.",
                                "Requires a successfully parsed Windows resource directory.", true),
            analyzer_definition("x86-constant-reference", "x86 Constant Reference",
                                "Creates references for constant addresses used by x86 LEA instructions.",
                                "Runs only for x86 and x86-64 images.", true),
        };
    }

    /// Validates the request and maps selected analyzer settings to native options.
    [[nodiscard]] legacy::AnalysisOptions selected_analysis_options(const JsonValue& params) const {
        const auto* ids = params.find("analyzerIds");
        if (ids == nullptr || !ids->is_array() || ids->array().empty())
            throw RpcError{-32602, "analyzerIds must contain at least one analyzer"};
        const auto* all_settings = params.find("settings");
        if (all_settings != nullptr && !all_settings->is_object())
            throw RpcError{-32602, "settings must be an object keyed by analyzer ID"};

        legacy::AnalysisOptions options;
        options.aggressive_instruction_finder = false;
        options.apply_data_archives = false;
        options.ascii_strings = false;
        options.call_convention_id = false;
        options.call_fixup_installer = false;
        options.condense_filler_bytes = false;
        options.constant_propagation = false;
        options.create_address_tables = false;
        options.data_reference = false;
        options.decompiler_parameter_id = false;
        options.decompiler_switch_analysis = false;
        options.demangler_microsoft = false;
        options.disassemble_entry_points = false;
        options.embedded_media = false;
        options.external_entry_references = false;
        options.function_id = false;
        options.function_start_search = false;
        options.function_start_after_code = false;
        options.function_start_after_data = false;
        options.known_non_returning_functions = false;
        options.discovered_non_returning_functions = false;
        options.reference = false;
        options.scalar_operand_references = false;
        options.shared_return_calls = false;
        options.stack = false;
        options.subroutine_references = false;
        options.variadic_function_signature_override = false;
        options.windows_pe_x86_propagate_external_parameters = false;
        options.windows_resource_reference = false;
        options.x86_constant_reference = false;
        options.maximum_disassembly_instructions = 200000U;
        options.maximum_events = 300000U;

        const auto catalog = analysis_catalog().array();
        std::set<std::string> selected_ids;
        for (const auto& item : ids->array()) {
            if (!item.is_string())
                throw RpcError{-32602, "analyzerIds must contain only strings"};
            const auto& id = item.string();
            const auto definition =
                std::ranges::find(catalog, id, [](const JsonValue& entry) { return entry.at("id").string(); });
            if (definition == catalog.end())
                throw RpcError{-32602, "Unsupported analyzer ID: " + id};
            selected_ids.insert(id);
        }

        for (const auto& id : selected_ids) {
            const JsonValue* settings = all_settings == nullptr ? nullptr : all_settings->find(id);
            if (settings != nullptr && !settings->is_object())
                throw RpcError{-32602, "Analyzer settings must be an object: " + id};
            const auto definition =
                std::ranges::find(catalog, id, [](const JsonValue& entry) { return entry.at("id").string(); });
            const auto& schema = definition->at("settings").array();
            if (settings != nullptr) {
                for (const auto& [key, value] : settings->object()) {
                    static_cast<void>(value);
                    if (std::ranges::none_of(schema,
                                             [&](const JsonValue& entry) { return entry.at("id").string() == key; }))
                        throw RpcError{-32602, "Unsupported setting '" + key + "' for analyzer '" + id + "'"};
                }
            }
            const auto value = [&](std::string_view key) -> const JsonValue* {
                return settings == nullptr ? nullptr : settings->find(key);
            };
            const auto boolean = [&](std::string_view key, bool fallback) {
                const auto* setting = value(key);
                if (setting == nullptr)
                    return fallback;
                if (!setting->is_boolean())
                    throw RpcError{-32602, "Analyzer setting must be boolean: " + std::string(key)};
                return setting->boolean();
            };
            const auto number = [&](std::string_view key, std::uint32_t fallback, std::uint32_t maximum = 0xffffffU) {
                const auto* setting = value(key);
                if (setting == nullptr)
                    return fallback;
                if (!setting->is_number() || setting->integer() < 0 ||
                    static_cast<std::uint64_t>(setting->integer()) > maximum)
                    throw RpcError{-32602,
                                   "Analyzer setting must be a bounded non-negative integer: " + std::string(key)};
                return static_cast<std::uint32_t>(setting->integer());
            };
            const auto address = [&](std::string_view key, std::uint64_t fallback) {
                const auto* setting = value(key);
                if (setting == nullptr)
                    return fallback;
                if (!setting->is_number() || setting->integer() < 0)
                    throw RpcError{-32602,
                                   "Analyzer address setting must be a non-negative integer: " + std::string(key)};
                return static_cast<std::uint64_t>(setting->integer());
            };
            const auto text = [&](std::string_view key, std::string fallback = {}) {
                const auto* setting = value(key);
                if (setting == nullptr)
                    return fallback;
                if (!setting->is_string())
                    throw RpcError{-32602, "Analyzer setting must be text: " + std::string(key)};
                return setting->string();
            };
            if (id == "aggressive-instruction-finder") {
                options.aggressive_instruction_finder = true;
                options.aggressive_minimum_functions = std::max(20U, number("minimumFunctions", 20U));
            } else if (id == "apply-data-archives") {
                options.apply_data_archives = true;
                options.apply_source_language_archives = boolean("applySourceLanguageArchives", true);
                std::stringstream paths{text("archivePaths")};
                for (std::string path; std::getline(paths, path, ';');)
                    if (!path.empty())
                        options.data_archive_paths.emplace_back(path);
            } else if (id == "ascii-strings") {
                options.ascii_strings = true;
                options.ascii_minimum_length = std::max(1U, number("minimumLength", 5U));
                const auto alignment = text("alignment");
                if (alignment != "" && alignment != "1" && alignment != "2" && alignment != "4")
                    throw RpcError{-32602, "Unsupported ASCII string alignment"};
                options.ascii_alignment = alignment == "2" ? 2U : alignment == "4" ? 4U : 1U;
                options.ascii_end_alignment = std::max(1U, number("endAlignment", 4U));
                options.ascii_require_null_termination = boolean("requireNullTermination", true);
                options.ascii_search_accessible_memory = boolean("searchAccessibleMemory", true);
                options.ascii_allow_middle_references = boolean("allowMiddleReferences", true);
                options.ascii_allow_existing_substrings = boolean("allowExistingSubstrings", true);
                options.ascii_force_model_reload = boolean("forceModelReload", false);
                options.ascii_model_file = text("modelFile", "StringModel.sng");
                options.ascii_create_one_time = boolean("createOneTime", true);
            } else if (id == "call-convention-id") {
                options.call_convention_id = true;
                options.decompiler_timeout = std::chrono::milliseconds(number("decompilerTimeoutMs", 30000U));
            } else if (id == "call-fixup-installer")
                options.call_fixup_installer = true;
            else if (id == "constant-propagation")
                options.constant_propagation = true;
            else if (id == "condense-filler-bytes") {
                options.condense_filler_bytes = true;
                options.filler_minimum_length = std::max(1U, number("minimumLength", 1U));
                options.filler_auto_detect = boolean("autoDetect", true);
                options.filler_byte = static_cast<std::uint8_t>(number("fillerByte", 0U, 255U));
            } else if (id == "create-address-tables") {
                options.create_address_tables = true;
                options.address_table_minimum_entries = std::max(2U, number("minimumEntries", 2U));
                options.address_table_alignment = std::max(1U, number("alignment", 4U));
                options.address_table_auto_label = boolean("autoLabel", false);
                options.address_table_relocation_guide = boolean("relocationGuide", true);
                options.address_table_pointer_alignment = std::max(1U, number("pointerAlignment", 1U));
                options.address_table_minimum_pointer_address = address("minimumPointerAddress", 0x1024U);
                options.address_table_maximum_distance = std::max(1U, number("maximumDistance", 0xffffffU));
                options.address_table_allow_offcuts = boolean("allowOffcuts", false);
            } else if (id == "data-reference")
                options.data_reference = true;
            else if (id == "decompiler-parameter-id") {
                options.decompiler_parameter_id = true;
                options.decompiler_timeout = std::chrono::milliseconds(number("decompilerTimeoutMs", 30000U));
            } else if (id == "decompiler-switch-analysis") {
                options.decompiler_switch_analysis = true;
                options.decompiler_timeout = std::chrono::milliseconds(number("decompilerTimeoutMs", 30000U));
            } else if (id == "demangler-microsoft") {
                options.demangler_microsoft = true;
                options.demangler_apply_function_signatures = boolean("applyFunctionSignatures", true);
                options.demangler_apply_namespaces = boolean("applyNamespaces", true);
            } else if (id == "disassemble-entry-points") {
                options.disassemble_entry_points = true;
                options.respect_execute_flag = boolean("respectExecuteFlag", true);
                options.maximum_disassembly_instructions = number("maximumInstructions", 100000U, 16000000U);
            } else if (id == "embedded-media")
                options.embedded_media = true;
            else if (id == "external-entry-references")
                options.external_entry_references = true;
            else if (id == "function-id") {
                options.function_id = true;
                options.function_id_minimum_instructions = number("minimumInstructions", 10U);
                options.function_id_maximum_matches = number("maximumMatches", 3U);
                std::stringstream paths{text("databasePaths")};
                for (std::string path; std::getline(paths, path, ';');)
                    if (!path.empty())
                        options.fid_database_paths.emplace_back(path);
            } else if (id == "function-start-search") {
                options.function_start_search = true;
                options.function_start_after_code = boolean("afterCode", false);
                options.function_start_after_data = boolean("afterData", false);
                options.pattern_root = text("patternRoot");
            } else if (id == "non-returning-functions") {
                options.known_non_returning_functions = boolean("knownFunctions", true);
                options.discovered_non_returning_functions = boolean("discoveredFunctions", true);
                options.non_return_threshold = number("callSiteThreshold", 3U);
                options.no_return_names_file = text("noReturnNamesFile");
            } else if (id == "pdb-universal") {
                options.pdb_universal = true;
                options.pdb_path = text("pdbPath");
            } else if (id == "pdb-msdia") {
                options.pdb_msdia = true;
                options.pdb_path = text("pdbPath");
            } else if (id == "reference")
                options.reference = true;
            else if (id == "scalar-operand-references")
                options.scalar_operand_references = true;
            else if (id == "shared-return-calls") {
                options.shared_return_calls = true;
                options.shared_return_assume_contiguous_functions_only = boolean("contiguousOnly", true);
                options.shared_return_allow_conditional_jumps = boolean("allowConditionalJumps", false);
            } else if (id == "stack") {
                options.stack = true;
                options.create_stack_parameters = boolean("createParameters", false);
            } else if (id == "subroutine-references")
                options.subroutine_references = true;
            else if (id == "variadic-function-signature-override")
                options.variadic_function_signature_override = true;
            else if (id == "windows-pe-x86-propagate-external-parameters")
                options.windows_pe_x86_propagate_external_parameters = true;
            else if (id == "windows-resource-reference")
                options.windows_resource_reference = true;
            else if (id == "x86-constant-reference")
                options.x86_constant_reference = true;
        }
        if (selected_ids.contains("pdb-msdia") && selected_ids.contains("pdb-universal")) {
            const auto configured_pdb_path = [&](std::string_view id) {
                const auto* analyzer_settings = all_settings == nullptr ? nullptr : all_settings->find(id);
                const auto* path = analyzer_settings == nullptr ? nullptr : analyzer_settings->find("pdbPath");
                return path == nullptr ? std::string{} : path->string();
            };
            if (configured_pdb_path("pdb-msdia") != configured_pdb_path("pdb-universal"))
                throw RpcError{-32602, "Both PDB analyzers must use the same PDB path"};
        }
        return options;
    }

    /// Executes selected native analyzers and returns their lifecycle events.
    [[nodiscard]] JsonValue analysis_start(const JsonValue& params) {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto* ids = params.find("analyzerIds");
        const auto options = selected_analysis_options(params);
        run_native_analysis(options);
        JsonValue::Array events;
        for (const auto& id : ids->array()) {
            events.push_back(
                object({{"analyzerId", id.string()}, {"phase", "started"}, {"message", "Started analyzer"}}));
            events.push_back(object(
                {{"analyzerId", id.string()}, {"phase", "progress"}, {"message", "Committed analyzer results"}}));
            events.push_back(
                object({{"analyzerId", id.string()}, {"phase", "completed"}, {"message", "Analyzer completed"}}));
        }
        return object({
            {"analysisId", "analysis." + std::to_string(listing_version_)},
            {"status", "completed"},
            {"events", std::move(events)},
        });
    }

    /// Finds a function by its stable projected ID.
    [[nodiscard]] const core::FunctionSnapshot& find_function(std::string_view id) const {
        const auto iterator =
            std::ranges::find(functions_, id, [](const auto& function) { return function.key.entity.value(); });
        if (iterator == functions_.end())
            throw RpcError{-32602, "Unknown function: " + std::string(id)};
        return *iterator;
    }

    /// Returns function metadata for one stable function ID.
    [[nodiscard]] JsonValue function_get(const JsonValue& params) const {
        return function_metadata(find_function(required_string(params, "functionId")));
    }

    /// Searches function prototypes and signature types on the backend, returning only a bounded ranked page.
    [[nodiscard]] JsonValue function_prototype_search(const JsonValue& params) const {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto* query_value = params.find("query");
        if (query_value == nullptr || !query_value->is_string())
            throw RpcError{-32602, "Prototype search query must be a string"};
        auto query = query_value->string();
        const auto first = query.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            query.clear();
        } else {
            query.erase(0, first);
            const auto last = query.find_last_not_of(" \t\r\n");
            query.resize(last + 1U);
        }
        if (!query.empty() && query.size() < 2U)
            return object({{"results", JsonValue::Array{}}, {"hasMore", false}});

        std::size_t limit = 25U;
        if (const auto* requested_limit = params.find("limit"); requested_limit != nullptr) {
            if (!requested_limit->is_number() || requested_limit->integer() <= 0)
                throw RpcError{-32602, "Prototype search limit must be a positive integer"};
            limit = std::min<std::size_t>(static_cast<std::size_t>(requested_limit->integer()), 50U);
        }
        const auto lowercase = [](std::string_view text) {
            std::string value{text};
            std::ranges::transform(value, value.begin(),
                                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            return value;
        };
        const auto folded_query = lowercase(query);
        using SearchKey = std::tuple<int, std::string, std::string>;
        using SearchHit = std::pair<SearchKey, JsonValue>;
        std::vector<SearchHit> hits;
        hits.reserve(limit);
        std::size_t match_count = 0U;
        const auto add_match = [&](std::string_view kind, const std::string& id, const std::string& name,
                                   const std::string& path, const std::string& entry) {
            const auto folded_name = lowercase(name);
            const auto folded_path = lowercase(path);
            const auto folded_id = lowercase(id);
            const auto folded_entry = lowercase(entry);
            if (!folded_query.empty() && folded_name.find(folded_query) == std::string::npos &&
                folded_path.find(folded_query) == std::string::npos &&
                folded_id.find(folded_query) == std::string::npos &&
                folded_entry.find(folded_query) == std::string::npos)
                return;
            const auto rank = folded_query.empty()                                  ? 4
                              : folded_name == folded_query                         ? 0
                              : folded_name.starts_with(folded_query)               ? 1
                              : folded_name.find(folded_query) != std::string::npos ? 2
                                                                                    : 3;
            ++match_count;
            JsonValue::Object item{{"kind", std::string{kind}}, {"id", id}, {"name", name}};
            if (!path.empty())
                item.emplace("path", path);
            if (!entry.empty())
                item.emplace("entry", entry);
            SearchHit candidate{{rank, folded_name, id}, JsonValue{std::move(item)}};
            if (hits.size() < limit) {
                hits.push_back(std::move(candidate));
                return;
            }
            const auto worst = std::ranges::max_element(hits, {}, &SearchHit::first);
            if (candidate.first < worst->first)
                *worst = std::move(candidate);
        };

        for (const auto& function : functions_)
            add_match("function", function.key.entity.value(), function.name, {}, address_string(function.key.entry));
        std::map<std::string, std::string> type_paths;
        for (const auto& file : facade_->query()->data_type_files())
            for (const auto& type_id : file.type_ids)
                type_paths.insert_or_assign(type_id, file.relative_path);
        for (const auto& type : facade_->query()->data_types()) {
            if (!type.function_signature)
                continue;
            const auto path = type_paths.contains(type.id) ? type_paths.at(type.id) : type.path;
            add_match("type", type.id, type.name, path, {});
        }
        std::ranges::sort(hits, {}, &SearchHit::first);
        JsonValue::Array results;
        for (auto& hit : hits)
            results.push_back(std::move(hit.second));
        return object({{"results", std::move(results)}, {"hasMore", match_count > limit}});
    }

    /// Validates and durably replaces an ordinary function prototype through the shared core command.
    [[nodiscard]] JsonValue function_prototype_set(const JsonValue& params) {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto function_id = required_string(params, "functionId");
        const auto& function = find_function(function_id);
        const auto* prototype = params.find("prototype");
        if (prototype == nullptr || !prototype->is_object())
            throw RpcError{-32602, "prototype must be an object"};

        core::FunctionSignature signature;
        const auto return_type = required_string(*prototype, "returnTypeId");
        if (!facade_->query()->data_type(return_type))
            throw RpcError{-32602, "Function prototype references an unknown return type: " + return_type};
        signature.return_type = core::DataTypeId{return_type};
        signature.calling_convention.name = descriptor_string(*prototype, "callingConvention", "unknown");
        if (signature.calling_convention.name.empty())
            throw RpcError{-32602, "Function prototype calling convention cannot be empty"};
        signature.calling_convention.compiler_spec_id = descriptor_string(*prototype, "compilerSpecId");
        const auto flag = [prototype](std::string_view key) {
            const auto* value = prototype->find(key);
            if (value == nullptr)
                return false;
            if (!value->is_boolean())
                throw RpcError{-32602, "Function prototype flag must be boolean: " + std::string(key)};
            return value->boolean();
        };
        signature.variadic = flag("varargs");
        signature.no_return = flag("noReturn");
        signature.inline_hint = flag("inline");
        signature.this_call = flag("thisCall");
        const auto* parameters = prototype->find("parameters");
        if (parameters == nullptr || !parameters->is_array())
            throw RpcError{-32602, "Function prototype parameters must be an array"};
        std::set<std::string> parameter_names;
        std::set<std::string> parameter_ids;
        for (std::size_t index = 0; index < parameters->array().size(); ++index) {
            const auto& value = parameters->array()[index];
            if (!value.is_object())
                throw RpcError{-32602, "Function prototype parameters must be objects"};
            const auto name = required_string(value, "name");
            if (!std::regex_match(name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
                throw RpcError{-32602, "Function prototype parameter name must be a valid C++ identifier"};
            if (!parameter_names.insert(name).second)
                throw RpcError{-32602, "Function prototype parameter names must be unique"};
            const auto id = descriptor_string(value, "id", "parameter." + std::to_string(index));
            if (id.empty() || id.size() > 256 || !std::regex_match(id, std::regex("[A-Za-z_][A-Za-z0-9_.-]*")))
                throw RpcError{-32602, "Function prototype parameter ID must be a stable identifier"};
            if (!parameter_ids.insert(id).second)
                throw RpcError{-32602, "Function prototype parameter IDs must be unique"};
            const auto type_id = required_string(value, "typeId");
            if (!facade_->query()->data_type(type_id))
                throw RpcError{-32602, "Function prototype references an unknown parameter type: " + type_id};
            core::FunctionParameter parameter{name,  core::DataTypeId{type_id},
                                              {},    static_cast<std::uint32_t>(index),
                                              false, descriptor_string(value, "comment")};
            parameter.id = id;
            signature.parameters.push_back(std::move(parameter));
        }
        auto previous_signature = function.signature;
        if (!previous_signature && facade_) {
            const auto decompiled = facade_->decompile(function.key).get();
            if (decompiled && !decompiled->c_source.empty())
                previous_signature = function_signature_for_source(function, decompiled->c_source);
        }
        signature.comment = prototype->find("comment") == nullptr
                                ? (previous_signature ? previous_signature->comment : std::string{})
                                : descriptor_string(*prototype, "comment");
        if (previous_signature && previous_signature->calling_convention.name == signature.calling_convention.name &&
            previous_signature->calling_convention.compiler_spec_id == signature.calling_convention.compiler_spec_id) {
            if (previous_signature->return_type == signature.return_type)
                signature.return_storage = previous_signature->return_storage;
            // Keep ABI assignments for unchanged parameters without carrying stale locations across ABI changes.
            for (auto& parameter : signature.parameters) {
                const auto same_parameter =
                    std::ranges::find_if(previous_signature->parameters, [&](const auto& previous) {
                        return previous.name == parameter.name && previous.type == parameter.type &&
                               previous.ordinal == parameter.ordinal;
                    });
                if (same_parameter != previous_signature->parameters.end()) {
                    parameter.storage = same_parameter->storage;
                    parameter.indirect = same_parameter->indirect;
                    continue;
                }
                const auto same_ordinal =
                    std::ranges::find_if(previous_signature->parameters, [&](const auto& previous) {
                        return previous.ordinal == parameter.ordinal && previous.type == parameter.type;
                    });
                if (same_ordinal != previous_signature->parameters.end()) {
                    parameter.storage = same_ordinal->storage;
                    parameter.indirect = same_ordinal->indirect;
                }
            }
        }
        const core::contracts::CommandRequest request{
            core::CommandId{"rpc-set-function-prototype-" + function_id + "-" + std::to_string(source_version())},
            core::ProjectId{descriptor_.id},
            core::CorrelationId{"rpc-set-function-prototype-correlation-" + function_id},
            std::nullopt,
            facade_->query()->current_revision(),
            core::contracts::ExecutionMode::inline_mode,
            core::contracts::WorkPriority::interactive,
            core::contracts::AssignFunctionSignature{function.key, std::move(signature)}};
        const auto committed = facade_->execute(request);
        if (!committed)
            throw RpcError{-32602, committed.error().message};
        if (committed->status != core::contracts::CommandStatus::completed)
            throw RpcError{-32001, "Function prototype assignment did not complete"};
        // A complete prototype replaces every parameter name, so discard stale process-local parameter overlays.
        const auto parameter_prefix = function_id + ".parameter.";
        std::erase_if(variable_renames_,
                      [&](const auto& rename) { return rename.first.starts_with(parameter_prefix); });
        std::erase_if(parameter_symbol_names_,
                      [&](const auto& parameter) { return parameter.first.starts_with(parameter_prefix); });
        refresh_model();
        ++source_revision_;
        const auto revision = committed->committed_revision.value_or(core::Revision{source_version()});
        return type_mutation_result(function_id, revision.value);
    }

    /// Resolves an address to a containing native function or JSON null.
    [[nodiscard]] JsonValue function_resolve_address(const JsonValue& params) const {
        if (required_string(params, "imageId") != image_id_)
            throw RpcError{-32602, "Unknown image ID"};
        const auto address = parse_address(required_string(params, "address"));
        for (const auto& function : functions_)
            if (function.body.contains(address))
                return function_summary(function);
        return JsonValue{};
    }

    /// Returns a CFG DTO from native basic block ownership and successors.
    [[nodiscard]] JsonValue cfg_get(const JsonValue& params) const {
        const auto& function = find_function(required_string(params, "functionId"));
        JsonValue::Array blocks;
        JsonValue::Array edges;
        const auto entry_block =
            std::ranges::find(function.blocks, core::BasicBlockKind::entry, &core::BasicBlock::kind);
        std::string entry_id = entry_block != function.blocks.end() ? entry_block->id.value()
                               : function.blocks.empty()            ? "block.unknown"
                                                                    : function.blocks.front().id.value();
        for (const auto& block : function.blocks) {
            const auto start = block.ranges.ranges().empty() ? function.key.entry : block.ranges.ranges().front().start;
            const auto end = block.ranges.ranges().empty() ? start : block.ranges.ranges().back().end;
            blocks.push_back(object({{"id", block.id.value()},
                                     {"functionId", function.key.entity.value()},
                                     {"start", address_string(start)},
                                     {"end", address_string(end)},
                                     {"instructionCount", static_cast<std::int64_t>(block.instruction_starts.size())},
                                     {"isEntry", block.id.value() == entry_id}}));
            const core::Instruction* terminal_instruction = nullptr;
            if (!block.instruction_starts.empty()) {
                const auto address = core::Address{function.key.entry.space, block.instruction_starts.back()};
                if (const auto found = instruction_index_by_address_.find(address);
                    found != instruction_index_by_address_.end())
                    terminal_instruction = &instructions_[found->second];
            }
            for (const auto& successor : block.successors) {
                std::string kind = "unconditional";
                std::string label;
                const auto target_block = std::ranges::find(function.blocks, successor, &core::BasicBlock::id);
                if (terminal_instruction != nullptr &&
                    terminal_instruction->flow.kind == core::FlowKind::conditional_branch &&
                    target_block != function.blocks.end() && !target_block->instruction_starts.empty()) {
                    const auto target_start =
                        core::Address{function.key.entry.space, target_block->instruction_starts.front()};
                    if (terminal_instruction->flow.target == target_start) {
                        kind = "conditional-true";
                        label = "taken";
                    } else if (terminal_instruction->flow.has_fallthrough && terminal_instruction->length > 0 &&
                               terminal_instruction->length <= std::numeric_limits<std::uint64_t>::max() -
                                                                   terminal_instruction->key.address.offset &&
                               target_start.offset ==
                                   terminal_instruction->key.address.offset + terminal_instruction->length) {
                        kind = "conditional-false";
                        label = "fallthrough";
                    }
                }
                auto edge = object({{"id", "edge." + block.id.value() + "." + successor.value()},
                                    {"from", block.id.value()},
                                    {"to", successor.value()},
                                    {"kind", std::move(kind)}})
                                .object();
                if (!label.empty())
                    edge.emplace("label", std::move(label));
                edges.emplace_back(std::move(edge));
            }
        }
        return object({{"functionId", function.key.entity.value()},
                       {"entryBlockId", entry_id},
                       {"blocks", std::move(blocks)},
                       {"edges", std::move(edges)},
                       {"version", static_cast<std::int64_t>(listing_version_)}});
    }

    /// Converts a native instruction to an instruction DTO with an owner.
    [[nodiscard]] JsonValue instruction_dto(const core::Instruction& instruction) const {
        const auto* owner = static_cast<const core::FunctionSnapshot*>(nullptr);
        for (const auto& function : functions_)
            if (function.body.contains(instruction.key.address)) {
                owner = &function;
                break;
            }
        return instruction_value(instruction, owner);
    }

    /// Returns a bounded instruction address range.
    [[nodiscard]] JsonValue instructions_get(const JsonValue& params) const {
        if (required_string(params, "imageId") != image_id_)
            throw RpcError{-32602, "Unknown image ID"};
        const auto start = parse_address(required_string(params, "startAddress"));
        const auto end = parse_address(required_string(params, "endAddress"));
        if (start.offset > end.offset)
            throw RpcError{-32602, "startAddress must not exceed endAddress"};
        std::size_t limit = 512U;
        if (const auto* max = params.find("maxInstructions"); max != nullptr) {
            if (!max->is_number() || max->integer() <= 0)
                throw RpcError{-32602, "maxInstructions must be positive"};
            limit = std::min<std::size_t>(static_cast<std::size_t>(max->integer()), 512U);
        }
        JsonValue::Array values;
        for (const auto& instruction : instructions_) {
            if (instruction.key.address.space != start.space || instruction.key.address.offset < start.offset ||
                instruction.key.address.offset > end.offset)
                continue;
            values.push_back(instruction_dto(instruction));
            if (values.size() >= limit)
                break;
        }
        return object({{"imageId", image_id_},
                       {"startAddress", values.empty() ? address_string(start) : values.front().at("address").string()},
                       {"endAddress", values.empty() ? address_string(end) : values.back().at("address").string()},
                       {"instructions", std::move(values)},
                       {"hasMoreBefore", false},
                       {"hasMoreAfter", false},
                       {"version", static_cast<std::int64_t>(listing_version_)}});
    }

    /// Returns generated C for a function and records lookup duration, source revision, and cache outcome.
    [[nodiscard]] JsonValue decompiler_get(const JsonValue& params) const {
        telemetry::Span span{"decompiler.artifact.get", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompiler"};
        bool cache_hit{};
        try {
            const auto function_id = required_string(params, "functionId");
            span.attribute("recode.function.id", function_id);
            if (!facade_)
                throw RpcError{-32001, "No project is open"};
            const auto& function = find_function(function_id);
            span.attribute("recode.function.address", static_cast<std::int64_t>(function.key.entry.offset));

            const auto& artifact = generated_function_artifact(function, nullptr, &cache_hit);
            span.attribute("recode.decompiler.source_artifact.cache_hit", cache_hit);
            span.attribute("recode.decompiler.source_artifact.cache_outcome", cache_hit ? "hit" : "generated");
            span.attribute("recode.source.version", static_cast<std::int64_t>(source_version()));
            const std::string_view cache_outcome = cache_hit ? "cache_hit" : "generated";
            span.result(cache_outcome);
            // One bounded DEBUG record makes cache-only reads visible in focused decompiler Loki queries.
            telemetry::log(
                telemetry::Severity::debug, "decompiler", "Generated function source artifact returned",
                std::array{
                    telemetry::Field{"recode.function.id", function.key.entity.value()},
                    telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.key.entry.offset)},
                    telemetry::Field{"recode.decompiler.source_artifact.cache_hit", cache_hit},
                    telemetry::Field{"recode.decompiler.source_artifact.cache_outcome", std::string{cache_outcome}},
                    telemetry::Field{"recode.source.version", static_cast<std::int64_t>(source_version())},
                    telemetry::Field{"recode.result", std::string{cache_outcome}}});
            return object({{"functionId", function.key.entity.value()},
                           {"language", "c"},
                           {"source", artifact.source},
                           {"version", static_cast<std::int64_t>(source_version())}});
        } catch (...) {
            span.fail("Function source artifact retrieval failed");
            throw;
        }
    }

    /// Rejects unsupported destructive instruction mutation rather than lying
    /// about the native projection after deleting only a presentation row.
    [[nodiscard]] JsonValue instruction_delete(const JsonValue&) const {
        throw RpcError{-32001, "Instruction deletion is not yet supported by the native event model"};
    }

    /// Indexes either a visible function header or a visible native instruction.
    struct ListingRow final {
        bool function_header{};
        std::size_t instruction_index{};
        std::size_t function_index{};
        bool data_row{};
        std::size_t symbol_index{};
    };

    /// Returns the address used to order one canonical listing row.
    [[nodiscard]] core::Address listing_row_address(const ListingRow& row) const {
        if (row.function_header)
            return functions_[row.function_index].key.entry;
        if (row.data_row)
            return *symbols_[row.symbol_index].address;
        return instructions_[row.instruction_index].key.address;
    }

    /// Returns the listing position containing an address, preferring a
    /// selectable instruction when the address is an exact function entry.
    [[nodiscard]] std::optional<std::size_t> listing_position(const core::Address& address) const {
        for (std::size_t position = 0; position < listing_rows_.size(); ++position) {
            const auto& row = listing_rows_[position];
            if (row.function_header)
                continue;
            if (row.data_row) {
                if (row.symbol_index < symbols_.size() && symbols_[row.symbol_index].address == address)
                    return position;
                continue;
            }
            if (row.instruction_index >= instructions_.size())
                continue;
            const auto& instruction = instructions_[row.instruction_index];
            const auto start = instruction.key.address.offset;
            const auto end = start + std::max<std::uint64_t>(instruction.length, 1U);
            if (instruction.key.address.space == address.space && address.offset >= start && address.offset < end)
                return position;
        }
        for (std::size_t position = 0; position < listing_rows_.size(); ++position) {
            const auto& row = listing_rows_[position];
            if (row.function_header && row.function_index < functions_.size() &&
                functions_[row.function_index].key.entry == address)
                return position;
        }
        return std::nullopt;
    }

    /// Converts one indexed listing row into the complete frontend entry DTO.
    [[nodiscard]] JsonValue listing_row_value(const ListingRow& row, std::size_t position) const {
        if (row.function_header) {
            if (row.function_index >= functions_.size())
                throw RpcError{-32001, "Listing function header is out of range"};
            const auto& function = functions_[row.function_index];
            return object({{"id", "header." + function.key.entity.value()},
                           {"position", static_cast<std::int64_t>(position)},
                           {"address", address_string(function.key.entry)},
                           {"byteLength", std::int64_t{0}},
                           {"bytes", ""},
                           {"region", "CODE"},
                           {"xrefs", JsonValue::Array{}},
                           {"kind", "function-header"},
                           {"function", listing_function(function)},
                           {"eolComment", "entry point"}});
        }
        if (row.data_row) {
            if (row.symbol_index >= symbols_.size() || !symbols_[row.symbol_index].address)
                throw RpcError{-32001, "Listing data row is out of range"};
            const auto& symbol = symbols_[row.symbol_index];
            return object({{"id", "data." + symbol.id.value()},
                           {"position", static_cast<std::int64_t>(position)},
                           {"address", address_string(*symbol.address)},
                           {"byteLength", std::int64_t{1}},
                           {"bytes", ""},
                           {"region", "DATA"},
                           {"xrefs", JsonValue::Array{}},
                           {"kind", "data"},
                           {"dataTypeId", "type.external"},
                           {"dataTypeName", "external symbol"},
                           {"dataTypeKind", "pointer"},
                           {"value", symbol.name},
                           {"children", JsonValue::Array{}},
                           {"expandable", false}});
        }
        if (row.instruction_index >= instructions_.size())
            throw RpcError{-32001, "Listing instruction row is out of range"};
        const auto& instruction = instructions_[row.instruction_index];
        const auto* owner = static_cast<const core::FunctionSnapshot*>(nullptr);
        for (const auto& function : functions_)
            if (function.body.contains(instruction.key.address)) {
                owner = &function;
                break;
            }
        auto result = instruction_value(instruction, owner).object();
        result.emplace("id", "entry." + address_string(instruction.key.address));
        result.emplace("position", static_cast<std::int64_t>(position));
        result.emplace("byteLength", static_cast<std::int64_t>(instruction.length));
        result.emplace("region", "CODE");
        result.emplace("xrefs", JsonValue::Array{});
        result.emplace("kind", "instruction");
        result.emplace("functionId", owner ? owner->key.entity.value() : "");
        result.emplace("registers", JsonValue::Array{});
        if (instruction.flow.target) {
            result.emplace("branchTarget", address_string(*instruction.flow.target));
            switch (instruction.flow.kind) {
                case core::FlowKind::conditional_branch:
                    result.emplace("branchKind", "conditional");
                    break;
                case core::FlowKind::call:
                case core::FlowKind::conditional_call:
                case core::FlowKind::indirect_call:
                    result.emplace("branchKind", "call");
                    break;
                default:
                    result.emplace("branchKind", "unconditional");
                    break;
            }
        }
        return JsonValue{std::move(result)};
    }

    /// Returns the logical listing document backed by real instruction rows.
    [[nodiscard]] JsonValue listing_info(const JsonValue& params) const {
        validate_image(params);
        return object({{"imageId", image_id_},
                       {"entryCount", static_cast<std::int64_t>(listing_rows_.size())},
                       {"firstAddress", first_address()},
                       {"lastAddress", last_address()},
                       {"version", static_cast<std::int64_t>(listing_version_)},
                       {"settings", settings_}});
    }

    /// Returns a bounded logical listing range over canonical instructions.
    [[nodiscard]] JsonValue listing_range(const JsonValue& params) const {
        validate_image(params);
        const auto* start = params.find("startPosition");
        const auto* count = params.find("count");
        if (start == nullptr || count == nullptr || !start->is_number() || !count->is_number() ||
            start->integer() < 0 || count->integer() <= 0)
            throw RpcError{-32602, "listing range requires non-negative start and positive count"};
        const auto begin = std::min<std::size_t>(static_cast<std::size_t>(start->integer()), listing_rows_.size());
        const auto end = std::min<std::size_t>(
            begin + std::min<std::size_t>(static_cast<std::size_t>(count->integer()), 512U), listing_rows_.size());
        JsonValue::Array entries;
        for (std::size_t position = begin; position < end; ++position) {
            entries.push_back(listing_row_value(listing_rows_[position], position));
        }
        return object({{"imageId", image_id_},
                       {"startPosition", static_cast<std::int64_t>(begin)},
                       {"endPosition", static_cast<std::int64_t>(end)},
                       {"entries", std::move(entries)},
                       {"version", static_cast<std::int64_t>(listing_version_)}});
    }

    /// Resolves a real instruction address through the sorted listing index.
    [[nodiscard]] JsonValue listing_resolve_position(const JsonValue& params) const {
        validate_image(params);
        const auto address = parse_address(required_string(params, "address"));
        const auto position = listing_position(address);
        if (!position)
            throw RpcError{-32602, "Address does not identify a listing entry"};
        const auto& row = listing_rows_[*position];
        const auto resolved_address = row.function_header ? functions_[row.function_index].key.entry
                                      : row.data_row      ? *symbols_[row.symbol_index].address
                                                          : instructions_[row.instruction_index].key.address;
        return object({{"imageId", image_id_},
                       {"position", static_cast<std::int64_t>(*position)},
                       {"entryId", row.function_header ? "header." + functions_[row.function_index].key.entity.value()
                                   : row.data_row      ? "data." + symbols_[row.symbol_index].id.value()
                                                       : "entry." + address_string(resolved_address)},
                       {"address", address_string(resolved_address)}});
    }

    /// Returns bounded real control-flow edges derived from decoded instruction
    /// targets and fallthrough metadata.
    [[nodiscard]] JsonValue listing_edges(const JsonValue& params) const {
        validate_image(params);
        const auto* start = params.find("startPosition");
        const auto* end = params.find("endPosition");
        if (start == nullptr || end == nullptr || !start->is_number() || !end->is_number())
            throw RpcError{-32602, "listing edges require startPosition and endPosition"};
        const auto range_start = static_cast<std::size_t>(std::max<std::int64_t>(0, start->integer()));
        const auto range_end = std::min<std::size_t>(
            listing_rows_.size(), static_cast<std::size_t>(std::max<std::int64_t>(0, end->integer())));
        JsonValue::Array edges;
        const auto append_edge = [&](std::size_t source_index, const core::Address& target, std::string_view kind,
                                     std::string_view reference_type, std::string_view source_kind,
                                     std::string_view label) {
            const auto source_position = instruction_positions_[source_index];
            const auto target_position = listing_position(target);
            if (!target_position || (source_position < range_start && *target_position < range_start) ||
                (source_position >= range_end && *target_position >= range_end))
                return;
            const auto& source = instructions_[source_index];
            const auto source_id = "entry." + address_string(source.key.address);
            const auto target_row = listing_rows_[*target_position];
            const auto target_address = target_row.function_header ? functions_[target_row.function_index].key.entry
                                        : target_row.data_row ? *symbols_[target_row.symbol_index].address
                                                              : instructions_[target_row.instruction_index].key.address;
            const auto target_id = target_row.function_header
                                       ? "header." + functions_[target_row.function_index].key.entity.value()
                                   : target_row.data_row ? "data." + symbols_[target_row.symbol_index].id.value()
                                                         : "entry." + address_string(target_address);
            edges.push_back(object({{"id", "edge." + source_id + "." + target_id + "." + std::string(reference_type)},
                                    {"sourceId", source_id},
                                    {"targetId", target_id},
                                    {"sourceAddress", address_string(source.key.address)},
                                    {"targetAddress", address_string(target_address)},
                                    {"sourcePosition", static_cast<std::int64_t>(source_position)},
                                    {"targetPosition", static_cast<std::int64_t>(*target_position)},
                                    {"kind", std::string(kind)},
                                    {"referenceType", std::string(reference_type)},
                                    {"sourceInstructionKind", std::string(source_kind)},
                                    {"sourceMnemonic", source.mnemonic},
                                    {"label", std::string(label)}}));
        };
        for (std::size_t index = 0; index < instructions_.size(); ++index) {
            const auto& instruction = instructions_[index];
            if (instruction.flow.target) {
                switch (instruction.flow.kind) {
                    case core::FlowKind::conditional_branch:
                        append_edge(index, *instruction.flow.target, "conditional", "jump", "conditional-branch",
                                    "conditional branch");
                        break;
                    case core::FlowKind::call:
                    case core::FlowKind::conditional_call:
                    case core::FlowKind::indirect_call:
                        append_edge(index, *instruction.flow.target, "call", "call", "call", "call");
                        break;
                    case core::FlowKind::branch:
                    case core::FlowKind::indirect_branch:
                        append_edge(index, *instruction.flow.target, "unconditional", "jump", "unconditional-branch",
                                    "jump");
                        break;
                    case core::FlowKind::none:
                    case core::FlowKind::return_op:
                        break;
                }
            }
        }
        if (edges.size() > 512U)
            edges.resize(512U);
        return object({{"imageId", image_id_},
                       {"edges", std::move(edges)},
                       {"version", static_cast<std::int64_t>(listing_version_)}});
    }

    /// Returns persisted process-local bookmarks.
    [[nodiscard]] JsonValue listing_bookmarks() const {
        return bookmarks_;
    }

    /// Creates a validated process-local bookmark for a real listing row.
    [[nodiscard]] JsonValue bookmark_create(const JsonValue& params) {
        const auto entry = required_string(params, "entryId");
        const auto address = required_string(params, "address");
        validate_entry(entry, address);
        const auto color = required_string(params, "color");
        if (!valid_color(color))
            throw RpcError{-32602, "Invalid bookmark color"};
        const auto comment = required_string(params, "comment");
        const auto id = "bookmark." + std::to_string(++marker_sequence_);
        const auto last_modified = current_time_millis();
        auto bookmark = object({{"id", id},
                                {"entryId", entry},
                                {"address", address},
                                {"color", color},
                                {"comment", comment},
                                {"lastModified", static_cast<std::int64_t>(last_modified)}});
        bookmarks_.push_back(bookmark);
        return bookmark;
    }

    /// Updates one bookmark by stable ID.
    [[nodiscard]] JsonValue bookmark_update(const JsonValue& params) {
        const auto id = required_string(params, "bookmarkId");
        for (auto& bookmark : bookmarks_) {
            if (bookmark.at("id").string() != id)
                continue;
            const auto color = required_string(params, "color");
            if (!valid_color(color))
                throw RpcError{-32602, "Invalid bookmark color"};
            bookmark.object()["color"] = color;
            bookmark.object()["comment"] = required_string(params, "comment");
            bookmark.object()["lastModified"] = static_cast<std::int64_t>(current_time_millis());
            return bookmark;
        }
        throw RpcError{-32602, "Unknown bookmark"};
    }

    /// Deletes one bookmark by stable ID.
    [[nodiscard]] JsonValue bookmark_delete(const JsonValue& params) {
        const auto id = required_string(params, "bookmarkId");
        const auto iterator =
            std::ranges::find(bookmarks_, id, [](const auto& bookmark) { return bookmark.at("id").string(); });
        if (iterator == bookmarks_.end())
            throw RpcError{-32602, "Unknown bookmark"};
        bookmarks_.erase(iterator);
        return object({{"bookmarkId", id}});
    }

    /// Returns persisted process-local breakpoints.
    [[nodiscard]] JsonValue listing_breakpoints() const {
        return breakpoints_;
    }

    /// Creates, updates, or removes one validated breakpoint.
    [[nodiscard]] JsonValue breakpoint_set(const JsonValue& params) {
        const auto entry = required_string(params, "entryId");
        const auto address = required_string(params, "address");
        validate_entry(entry, address);
        const auto enabled = params.find("enabled");
        if (enabled == nullptr || !enabled->is_boolean())
            throw RpcError{-32602, "enabled must be boolean"};
        const auto* requested_name = params.find("name");
        if (requested_name != nullptr && (!requested_name->is_string() || requested_name->string().empty() ||
                                          requested_name->string().size() > 128U))
            throw RpcError{-32602, "name must contain between one and 128 characters"};
        const auto* requested_one_shot = params.find("oneShot");
        if (requested_one_shot != nullptr && !requested_one_shot->is_boolean())
            throw RpcError{-32602, "oneShot must be boolean"};
        const auto iterator = std::ranges::find_if(
            breakpoints_, [&](const auto& breakpoint) { return breakpoint.at("entryId").string() == entry; });
        if (!enabled->boolean()) {
            const auto removed_address = iterator == breakpoints_.end() ? address : iterator->at("address").string();
            if (iterator != breakpoints_.end())
                breakpoints_.erase(iterator);
            synchronize_listing_address(removed_address, false);
            return JsonValue{};
        }
        const auto one_shot = requested_one_shot != nullptr ? requested_one_shot->boolean()
                              : iterator != breakpoints_.end() && iterator->find("oneShot") != nullptr
                                  ? iterator->at("oneShot").boolean()
                                  : false;
        if (iterator != breakpoints_.end()) {
            const auto old_address = iterator->at("address").string();
            iterator->object()["address"] = address;
            if (requested_name != nullptr)
                iterator->object()["name"] = requested_name->string();
            if (iterator->find("name") == nullptr)
                iterator->object()["name"] = "Breakpoint at " + address;
            iterator->object()["oneShot"] = one_shot;
            iterator->object()["lastModified"] = static_cast<std::int64_t>(current_time_millis());
            if (old_address != address)
                synchronize_listing_address(old_address, false);
            synchronize_listing_address(address, true, std::nullopt, one_shot);
            return *iterator;
        }
        const auto name = requested_name == nullptr ? "Breakpoint at " + address : requested_name->string();
        auto breakpoint = object({{"id", "breakpoint." + std::to_string(++marker_sequence_)},
                                  {"entryId", entry},
                                  {"address", address},
                                  {"name", name},
                                  {"oneShot", one_shot},
                                  {"enabled", true},
                                  {"lastModified", static_cast<std::int64_t>(current_time_millis())}});
        breakpoints_.push_back(breakpoint);
        synchronize_listing_address(address, true, std::nullopt, one_shot);
        return breakpoint;
    }

    /// Installs or removes one persisted static listing breakpoint in every matching live process session.
    void synchronize_listing_address(std::string_view static_address, bool enabled,
                                     std::optional<std::string_view> only_session = std::nullopt,
                                     bool one_shot = false) noexcept {
        if (preferred_image_base_ == 0U || descriptor_.binaryPath.empty())
            return;
        JsonValue sessions;
        try {
            sessions = debug_sessions_.handle("debug/sessions", object({}));
        } catch (...) {
            return;
        }
        const auto normalized_project =
            lower(std::filesystem::path(descriptor_.binaryPath).lexically_normal().generic_string());
        const std::filesystem::path project_path{descriptor_.binaryPath};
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
                    if (matching_module != nullptr && static_target.offset >= preferred_image_base_) {
                        const auto module_base = parse_address(matching_module->at("base").string());
                        const auto module_size = static_cast<std::uint64_t>(matching_module->at("size").integer());
                        const auto rva = static_target.offset - preferred_image_base_;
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
        for (const auto& breakpoint : breakpoints_)
            synchronize_listing_address(breakpoint.at("address").string(), true, session_id,
                                        breakpoint.find("oneShot") != nullptr && breakpoint.at("oneShot").boolean());
    }

    /// Removes persisted listing-owned engine breakpoints before the analyzed project mapping is cleared.
    void clear_listing_breakpoints_from_debug_sessions() noexcept {
        for (const auto& breakpoint : breakpoints_)
            synchronize_listing_address(breakpoint.at("address").string(), false);
    }

    /// Returns current normalized listing settings.
    [[nodiscard]] JsonValue settings_get() const {
        return settings_;
    }

    /// Validates and stores normalized listing settings.
    [[nodiscard]] JsonValue settings_set(const JsonValue& params) {
        if (!params.is_object())
            throw RpcError{-32602, "Listing settings must be an object"};
        const auto& defaults = default_settings();
        const auto boolean_keys = {"showPCode",       "showAddresses",  "showHexBytes",        "showEolComments",
                                   "showXRefs",       "showJumpArrows", "showFunctionHeaders", "showDataTypes",
                                   "showBreakpoints", "showBookmarks"};
        auto normalized = defaults.object();
        for (const auto key : boolean_keys) {
            const auto* value = params.find(key);
            if (value == nullptr || !value->is_boolean())
                throw RpcError{-32602, "Listing settings member must be boolean: " + std::string(key)};
            normalized[key] = *value;
        }
        const auto* max_pcode_lines = params.find("maxPCodeLines");
        if (max_pcode_lines == nullptr || !max_pcode_lines->is_number())
            throw RpcError{-32602, "maxPCodeLines must be an integer"};
        normalized["maxPCodeLines"] = std::clamp(max_pcode_lines->integer(), std::int64_t{1}, std::int64_t{1000});
        const auto* column_widths = params.find("columnWidths");
        if (column_widths == nullptr || !column_widths->is_object())
            throw RpcError{-32602, "columnWidths must be an object"};
        auto normalized_widths = defaults.at("columnWidths").object();
        const auto width_limits = std::array<std::tuple<std::string_view, std::int64_t, std::int64_t>, 3>{
            {{"address", 80, 240}, {"bytes", 96, 240}, {"code", 64, 180}}};
        for (const auto& [key, minimum, maximum] : width_limits) {
            const auto* width = column_widths->find(key);
            if (width == nullptr || !width->is_number())
                throw RpcError{-32602, "column width must be an integer: " + std::string(key)};
            normalized_widths[std::string(key)] = std::clamp(width->integer(), minimum, maximum);
        }
        normalized["columnWidths"] = JsonValue{std::move(normalized_widths)};
        settings_ = JsonValue{std::move(normalized)};
        return settings_;
    }

    /// Materializes generated files for current functions and returns metadata.
    [[nodiscard]] JsonValue source_tree() {
        if (!facade_)
            return object({{"rootRelativePath", "recode"},
                           {"rootPath", ""},
                           {"sourceVersion", std::int64_t{0}},
                           {"removedFiles", JsonValue::Array{}},
                           {"files", JsonValue::Array{}}});
        const auto root = std::filesystem::path(descriptor_.rootPath) / "recode";
        std::error_code error;
        std::filesystem::create_directories(root, error);
        if (error)
            throw RpcError{-32001, "Unable to create generated source root: " + error.message()};
        JsonValue::Array files;
        const auto query = facade_->query();
        const auto types = query->data_types();
        const auto type_files = query->data_type_files();
        std::set<std::string> active_type_paths;
        JsonValue::Array removed_files;
        for (const auto& binding : type_files) {
            std::vector<core::DataTypeDescriptor> bound_types;
            for (const auto& type_id : binding.type_ids) {
                const auto iterator = std::ranges::find(types, type_id, [](const auto& type) { return type.id; });
                if (iterator != types.end() && iterator->kind != core::DataTypeKind::pointer &&
                    iterator->kind != core::DataTypeKind::array)
                    bound_types.push_back(*iterator);
            }
            if (bound_types.empty()) {
                const auto source_path = root / binding.relative_path;
                if (std::filesystem::exists(source_path)) {
                    make_generated_writable(source_path, error);
                    if (!error && std::filesystem::remove(source_path, error) && !error)
                        removed_files.emplace_back(binding.relative_path);
                }
                if (error)
                    throw RpcError{-32001, "Unable to remove hidden generated type file: " + error.message()};
                continue;
            }
            active_type_paths.insert(binding.relative_path);
            const auto source_path = root / binding.relative_path;
            write_generated(source_path, generated_type_file(bound_types, binding.relative_path), error);
            JsonValue::Array type_ids;
            for (const auto& type : bound_types)
                type_ids.emplace_back(type.id);
            files.push_back(object({{"relativePath", binding.relative_path},
                                    {"absolutePath", source_path.generic_string()},
                                    {"kind", "type-header"},
                                    {"entityId", binding.id},
                                    {"entityName", std::filesystem::path(binding.relative_path).stem().string()},
                                    {"fileId", binding.id},
                                    {"typeIds", std::move(type_ids)},
                                    {"language", "cpp"}}));
        }
        const auto types_root = root / "types";
        if (std::filesystem::exists(types_root)) {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(types_root, error)) {
                if (error)
                    break;
                if (!entry.is_regular_file(error) || entry.path().extension() != ".h")
                    continue;
                const auto relative = std::filesystem::relative(entry.path(), root, error).generic_string();
                if (error || active_type_paths.contains(relative))
                    continue;
                make_generated_writable(entry.path(), error);
                if (!error && std::filesystem::remove(entry.path(), error) && !error)
                    removed_files.emplace_back(relative);
            }
        }
        std::error_code globals_error;
        const auto globals_root = root / "globals";
        std::filesystem::create_directories(globals_root, globals_error);
        if (globals_error)
            throw RpcError{-32001, "Unable to create generated global source directory: " + globals_error.message()};
        for (const auto& entry : std::filesystem::directory_iterator(globals_root, globals_error)) {
            if (globals_error)
                break;
            if (!entry.is_regular_file(globals_error) || entry.path().extension() != ".h" ||
                entry.path() == globals_root / "default.h")
                continue;
            const auto relative = std::filesystem::relative(entry.path(), root, globals_error).generic_string();
            if (globals_error)
                break;
            make_generated_writable(entry.path(), globals_error);
            if (!globals_error && std::filesystem::remove(entry.path(), globals_error) && !globals_error)
                removed_files.emplace_back(relative);
        }
        if (globals_error)
            throw RpcError{-32001, "Unable to remove stale generated global source: " + globals_error.message()};
        std::vector<const core::FunctionSnapshot*> pending_functions;
        std::vector<core::FunctionKey> pending_keys;
        pending_functions.reserve(functions_.size());
        pending_keys.reserve(functions_.size());
        for (const auto& function : functions_) {
            if (source_artifacts_.contains(source_artifact_cache_key(function)))
                continue;
            pending_functions.push_back(&function);
            pending_keys.push_back(function.key);
        }
        if (!pending_keys.empty()) {
            const auto completed = facade_->decompile_batch(
                pending_keys, [&](std::size_t offset, std::span<const core::Decompilation> results) {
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
        }
        std::vector<std::pair<const core::FunctionSnapshot*, const GeneratedFunctionArtifact*>> artifacts;
        artifacts.reserve(functions_.size());
        for (const auto& function : functions_)
            artifacts.emplace_back(&function, &generated_function_artifact(function));
        auto global_symbols = collect_generated_global_symbols();
        generated_global_symbols_ = global_symbols;
        const auto globals_relative_path = std::filesystem::path{"globals/default.h"};
        const auto globals_source_path = root / globals_relative_path;
        write_generated(globals_source_path, generated_global_file(global_symbols), error);
        files.push_back(object({{"relativePath", globals_relative_path.generic_string()},
                                {"absolutePath", globals_source_path.generic_string()},
                                {"kind", "global-header"},
                                {"entityId", "global-file.default"},
                                {"entityName", "default"},
                                {"language", "cpp"}}));
        std::set<std::string> active_function_paths;
        for (const auto& function : functions_) {
            active_function_paths.insert(function_source_relative_path(function, ".cpp").generic_string());
            active_function_paths.insert(function_source_relative_path(function, ".h").generic_string());
        }
        const auto functions_root = root / "functions";
        if (std::filesystem::exists(functions_root)) {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(functions_root, error)) {
                if (error)
                    break;
                if (!entry.is_regular_file(error) ||
                    (entry.path().extension() != ".cpp" && entry.path().extension() != ".h"))
                    continue;
                const auto relative = std::filesystem::relative(entry.path(), root, error).generic_string();
                if (error || active_function_paths.contains(relative))
                    continue;
                make_generated_writable(entry.path(), error);
                if (!error && std::filesystem::remove(entry.path(), error) && !error)
                    removed_files.emplace_back(relative);
            }
        }
        for (const auto& [function_pointer, artifact_pointer] : artifacts) {
            const auto& function = *function_pointer;
            const auto& artifact = *artifact_pointer;
            const auto relative_source = function_source_relative_path(function, ".cpp");
            const auto relative_header = function_source_relative_path(function, ".h");
            const auto directory = root / relative_source.parent_path();
            std::filesystem::create_directories(directory, error);
            const auto source_path = root / relative_source;
            const auto header_path = root / relative_header;
            write_generated(source_path, artifact.source, error);
            write_generated(header_path, generated_function_header(function, artifact.source, artifact.signature),
                            error);
            files.push_back(object({{"relativePath", relative_source.generic_string()},
                                    {"absolutePath", source_path.generic_string()},
                                    {"kind", "function-source"},
                                    {"entityId", function.key.entity.value()},
                                    {"entityName", function.name},
                                    {"language", "cpp"}}));
            files.push_back(object({{"relativePath", relative_header.generic_string()},
                                    {"absolutePath", header_path.generic_string()},
                                    {"kind", "function-header"},
                                    {"entityId", function.key.entity.value()},
                                    {"entityName", function.name},
                                    {"language", "cpp"}}));
        }
        return object({{"rootRelativePath", "recode"},
                       {"rootPath", root.generic_string()},
                       {"sourceVersion", static_cast<std::int64_t>(source_version())},
                       {"removedFiles", std::move(removed_files)},
                       {"files", std::move(files)}});
    }

    /// Resolves function signature and decompiled declaration names to root-relative generated header dependencies.
    [[nodiscard]] std::vector<std::string> function_type_header_includes(const core::FunctionSnapshot& function,
                                                                         std::string_view source) const {
        if (!facade_)
            return {};

        std::set<std::string> referenced_types;
        if (function.signature) {
            referenced_types.insert(function.signature->return_type.value());
            for (const auto& parameter : function.signature->parameters)
                referenced_types.insert(parameter.type.value());
        }
        for (const auto& variable : function.variables)
            referenced_types.insert(variable.type.value());

        const auto bindings = facade_->query()->data_type_files();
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
                type = facade_->query()->data_type(type_id);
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
                const auto type = facade_->query()->data_type(type_id);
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
            const auto type = facade_ ? facade_->query()->data_type(id) : std::nullopt;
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
        for (const auto& binding : facade_->query()->data_type_files()) {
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
                                const auto referenced = facade_->query()->data_type(bit_field->type_id);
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
                        const auto referenced = facade_->query()->data_type(field->type_id);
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

    /// Writes one generated file atomically enough for extension consumption.
    static void write_generated(const std::filesystem::path& path, std::string_view text, std::error_code& error) {
        const auto temporary = path.string() + ".tmp";
        std::filesystem::create_directories(path.parent_path(), error);
        if (error)
            throw RpcError{-32001, "Unable to create generated source directory: " + error.message()};
        if (std::filesystem::exists(path))
            make_generated_writable(path, error);
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output)
            throw RpcError{-32001, "Unable to write generated source: " + path.string()};
        output << text;
        output.close();
        std::filesystem::rename(temporary, path, error);
        if (error) {
            error.clear();
            std::filesystem::remove(path, error);
            error.clear();
            std::filesystem::rename(temporary, path, error);
        }
        if (error)
            throw RpcError{-32001,
                           "Unable to publish generated source: " + path.string() + " (" + error.message() + ")"};
        make_generated_readonly(path, error);
        if (error)
            throw RpcError{-32001, "Unable to set generated source readonly: " + path.string()};
    }

    /// Adds the owner write permission before replacing a generated file.
    static void make_generated_writable(const std::filesystem::path& path, std::error_code& error) {
        std::filesystem::permissions(path, std::filesystem::perms::owner_write, std::filesystem::perm_options::add,
                                     error);
    }

    /// Restores readonly permissions after publishing a generated file.
    static void make_generated_readonly(const std::filesystem::path& path, std::error_code& error) {
        const auto writable = std::filesystem::perms::owner_write | std::filesystem::perms::group_write |
                              std::filesystem::perms::others_write;
        std::filesystem::permissions(path, writable, std::filesystem::perm_options::remove, error);
    }

    /// Holds a source-tree snapshot of one global identity, its selected name, type, address, and storage size.
    /// The value is owned by its function artifact; `(space, address)` is stable across all referencing functions.
    struct GeneratedGlobalSymbol final {
        std::string id;
        std::string name;
        std::string type_id;
        std::string space;
        std::uint64_t address{};
        std::uint32_t size{};
    };

    /// Renders all discovered globals and imports the generated headers for their canonical types.
    [[nodiscard]] std::string generated_global_file(const std::map<std::string, GeneratedGlobalSymbol>& symbols) const {
        std::string result = "// Generated by ReCode C++23 global projection.\n#pragma once\n";
        std::set<std::string> dependencies;
        const auto type_files =
            facade_ ? facade_->query()->data_type_files() : std::vector<core::DataTypeFileBinding>{};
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
                if (!facade_ || !visited.insert(std::string{type_id}).second)
                    return;
                const auto type = facade_->query()->data_type(type_id);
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
            const auto type = symbol->type_id.empty() ? std::nullopt : facade_->query()->data_type(symbol->type_id);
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
            auto type = facade_ ? facade_->query()->data_type(type_id) : std::nullopt;
            if (!type)
                continue;
            const auto outer_type_kind = type->kind;
            std::set<std::string> visited;
            while ((type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) &&
                   visited.insert(type->id).second) {
                type = facade_->query()->data_type(type->element_type);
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

    /// Matches the canonical global header by its root-relative or absolute generated path.
    [[nodiscard]] bool is_global_header_path(std::string_view path) const {
        std::string normalized{path};
        std::ranges::replace(normalized, '\\', '/');
        const auto relative = std::string_view{"globals/default.h"};
        if (normalized == relative || normalized == "recode/globals/default.h")
            return true;
        auto absolute = (std::filesystem::path(descriptor_.rootPath) / "recode" / relative).generic_string();
        std::ranges::replace(absolute, '\\', '/');
        return normalized == absolute;
    }

    /// Stores the generated C text and the exact ranges used by both navigation
    /// directions. The JSON arrays are cached because source/tree, source/map,
    /// and source/resolveSymbol must observe one immutable publication.
    struct GeneratedFunctionArtifact final {
        std::string source;
        std::string high_pcode;
        std::optional<core::FunctionSignature> signature;
        JsonValue::Array high_pcode_operations;
        JsonValue::Array high_pcode_values;
        JsonValue::Array high_pcode_instructions;
        JsonValue::Array high_pcode_source_nodes;
        std::vector<GeneratedGlobalSymbol> globals;
        JsonValue::Array entries;
        JsonValue::Array instruction_mappings;
        JsonValue::Array instruction_coverage_mappings;
    };

    /// Collects stable global declarations and applies process-local type overlays and width defaults.
    [[nodiscard]] std::map<std::string, GeneratedGlobalSymbol> collect_generated_global_symbols() const {
        std::map<std::string, GeneratedGlobalSymbol> symbols;
        for (const auto& function : functions_) {
            const auto& artifact = generated_function_artifact(function);
            for (const auto& source_symbol : artifact.globals) {
                auto symbol = source_symbol;
                if (const auto type = global_type_overrides_.find(symbol.id); type != global_type_overrides_.end())
                    symbol.type_id = type->second;
                else if (symbol.type_id.empty())
                    symbol.type_id = primitive_global_type_id(symbol.size);
                const auto [existing, inserted] = symbols.try_emplace(symbol.id, std::move(symbol));
                if (!inserted) {
                    if (const auto type = global_type_overrides_.find(source_symbol.id);
                        type != global_type_overrides_.end())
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
        const auto revision = facade_ ? facade_->query()->current_revision().value : std::uint64_t{};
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
        if (const auto cached = source_artifacts_.find(cache_key); cached != source_artifacts_.end()) {
            if (cache_hit != nullptr)
                *cache_hit = true;
            return cached->second;
        }
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const core::Decompilation* result = supplied_decompilation;
        std::optional<core::Decompilation> owned_decompilation;
        if (!result) {
            auto task = facade_->decompile(function.key);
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
        const auto data_objects = facade_->query()->data_objects();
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
                    if (const auto rename = global_renames_.find(*symbol_id); rename != global_renames_.end())
                        symbol_name = rename->second.second;
                } else {
                    // One source rename applies to every SSA varnode sharing the HighVariable's old identifier.
                    for (const auto& [renamed_id, rename] : variable_renames_)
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
                    if (const auto type = global_type_overrides_.find(*symbol_id); type != global_type_overrides_.end())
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
        for (const auto& [variable_id, rename] : variable_renames_)
            if (variable_id.starts_with(function.key.entity.value() + "."))
                artifact.source = replace_identifier(std::move(artifact.source), rename.first, rename.second);
        for (const auto& [global_id, rename] : global_renames_) {
            static_cast<void>(global_id);
            artifact.source = replace_identifier(std::move(artifact.source), rename.first, rename.second);
        }
        if (const auto rename = function_renames_.find(function.key.entity.value()); rename != function_renames_.end())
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
            const auto rename = global_renames_.find(id);
            const auto name = rename == global_renames_.end() ? varnode->high_variable_name : rename->second.second;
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
        const auto own_header = function_source_relative_path(function, ".h").generic_string();
        std::string includes = "#include \"" + own_header + "\"\n";
        std::set<std::string> included_headers{own_header};
        for (const auto* callee : callees) {
            const auto callee_header = function_source_relative_path(*callee, ".h");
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
            for (const auto& [variable_id, rename] : variable_renames_)
                if (variable_id.starts_with(function.key.entity.value() + "."))
                    effective_content = replace_identifier(std::move(effective_content), rename.first, rename.second);
            for (const auto& [global_id, rename] : global_renames_) {
                static_cast<void>(global_id);
                effective_content = replace_identifier(std::move(effective_content), rename.first, rename.second);
            }
            if (const auto rename = function_renames_.find(function.key.entity.value());
                rename != function_renames_.end())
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
            const auto current_instruction =
                instruction_index_by_address_.find(core::Address{function.key.entry.space, provenance.address});
            const auto is_branch = current_instruction != instruction_index_by_address_.end() &&
                                   (instructions_[current_instruction->second].mnemonic.starts_with("J") ||
                                    instructions_[current_instruction->second].mnemonic.starts_with("B"));
            if (is_branch) {
                const auto function_index = function_index_by_entry_.find(function.key.entry);
                std::optional<std::size_t> previous;
                if (function_index != function_index_by_entry_.end())
                    for (const auto instruction_index : function_instruction_indices_[function_index->second]) {
                        const auto& candidate = instructions_[instruction_index];
                        if (candidate.key.address.offset < provenance.address &&
                            (candidate.mnemonic == "CMP" || candidate.mnemonic == "TEST" ||
                             candidate.mnemonic == "TST") &&
                            (!previous || candidate.key.address.offset > instructions_[*previous].key.address.offset))
                            previous = instruction_index;
                    }
                if (previous) {
                    const auto previous_address = address_string(instructions_[*previous].key.address);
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
                return node.content == function_source_name(*candidate) || node.content == candidate->name;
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
                const std::array<std::string, 2> candidate_names{function_source_name(*callee), callee->name};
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
        const auto type_descriptors =
            facade_ ? facade_->query()->data_types() : std::vector<core::DataTypeDescriptor>{};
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
                    if (const auto rename = variable_renames_.find(id); rename != variable_renames_.end())
                        return rename->second.second;
                    return parameter_name;
                }();
                const auto name_offset = artifact.source.find(effective_name, parameter_open + 1);
                if (name_offset == std::string::npos || name_offset >= parameter_close)
                    continue;
                const auto id = function.key.entity.value() + ".parameter." + std::to_string(ordinal);
                parameter_symbol_names_[id] = effective_name;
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
                    const auto rename = variable_renames_.find(parameter_id);
                    const auto& parameter_name = artifact.signature->parameters[index].name;
                    const auto effective_name =
                        rename == variable_renames_.end() ? parameter_name : rename->second.second;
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
            const auto global_rename = global ? global_renames_.find(symbol_id) : global_renames_.end();
            const auto variable_rename = global ? variable_renames_.end() : variable_renames_.find(symbol_id);
            const auto symbol_name =
                global ? (global_rename == global_renames_.end() ? varnode->high_variable_name
                                                                 : global_rename->second.second)
                       : (variable_rename == variable_renames_.end() ? varnode->high_variable_name
                                                                     : variable_rename->second.second);
            if (global)
                global_symbol_names_.try_emplace(symbol_id, varnode->high_variable_name);
            else
                parameter_symbol_names_[symbol_id] = symbol_name;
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
        source_artifacts_.emplace(cache_key, std::move(artifact));
        return source_artifacts_.at(cache_key);
    }

    /// Returns the requested Full SSA or backend-simplified graph with bounded mode and result telemetry.
    [[nodiscard]] JsonValue high_pcode_get(const JsonValue& params) const {
        telemetry::Span span{"high_pcode.graph.get", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "decompiler"};
        try {
            const auto function_id = required_string(params, "functionId");
            const auto* requested_mode = params.find("mode");
            const std::string mode = requested_mode == nullptr     ? "full"
                                     : requested_mode->is_string() ? requested_mode->string()
                                                                   : std::string{};
            if (mode != "full" && mode != "simplified")
                throw RpcError{-32602, "mode must be either full or simplified"};

            const auto& function = find_function(function_id);
            const auto& artifact = generated_function_artifact(function);
            auto graph = object({
                {"functionId", function.key.entity.value()},
                {"version", static_cast<std::int64_t>(source_version())},
                {"text", artifact.high_pcode},
                {"operations", artifact.high_pcode_operations},
                {"values", artifact.high_pcode_values},
                {"instructions", artifact.high_pcode_instructions},
                {"mode", "full"},
            });
            const auto original_operation_count = graph.at("operations").array().size();
            span.attribute("recode.function.id", function_id);
            span.attribute("recode.high_pcode.mode", mode);
            span.attribute("recode.high_pcode.input_operation_count",
                           static_cast<std::int64_t>(original_operation_count));

            if (mode == "simplified") {
                telemetry::Span simplification_span{"high_pcode.graph.simplify", telemetry::current_operation_id(),
                                                    telemetry::SpanKind::internal, "decompiler"};
                try {
                    graph = simplify_high_pcode_graph(graph);
                    const auto simplified_operation_count = graph.at("operations").array().size();
                    const auto edge_only_value_count = graph.at("edgeOnlyValueIds").array().size();
                    simplification_span.attribute("recode.high_pcode.input_operation_count",
                                                  static_cast<std::int64_t>(original_operation_count));
                    simplification_span.attribute("recode.high_pcode.output_operation_count",
                                                  static_cast<std::int64_t>(simplified_operation_count));
                    simplification_span.attribute(
                        "recode.high_pcode.contracted_operation_count",
                        static_cast<std::int64_t>(original_operation_count - simplified_operation_count));
                    simplification_span.attribute("recode.high_pcode.edge_only_value_count",
                                                  static_cast<std::int64_t>(edge_only_value_count));
                    simplification_span.result("completed");
                    telemetry::log(telemetry::Severity::debug, "decompiler", "High P-Code graph simplified",
                                   std::array{telemetry::Field{"recode.function.id", function_id},
                                              telemetry::Field{"recode.high_pcode.input_operation_count",
                                                               static_cast<std::int64_t>(original_operation_count)},
                                              telemetry::Field{"recode.high_pcode.output_operation_count",
                                                               static_cast<std::int64_t>(simplified_operation_count)},
                                              telemetry::Field{"recode.high_pcode.contracted_operation_count",
                                                               static_cast<std::int64_t>(original_operation_count -
                                                                                         simplified_operation_count)},
                                              telemetry::Field{"recode.high_pcode.edge_only_value_count",
                                                               static_cast<std::int64_t>(edge_only_value_count)},
                                              telemetry::Field{"recode.result", std::string{"completed"}}});
                } catch (...) {
                    simplification_span.fail("High P-Code graph simplification failed");
                    throw;
                }
            }

            span.attribute("recode.high_pcode.output_operation_count",
                           static_cast<std::int64_t>(graph.at("operations").array().size()));
            span.result(mode);
            return graph;
        } catch (...) {
            span.fail("High P-Code graph retrieval failed");
            throw;
        }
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
            const auto rename = variable_renames_.find(parameter_id);
            const auto& effective_name = rename == variable_renames_.end() ? parameter.name : rename->second.second;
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

    /// Returns a source map for one generated source, using the direct function map for known function paths.
    [[nodiscard]] JsonValue source_map(const JsonValue& params) const {
        const auto path = required_string(params, "documentPath");
        const auto* include_high_pcode_source_nodes = params.find("includeHighPcodeSourceNodes");
        if (include_high_pcode_source_nodes != nullptr && !include_high_pcode_source_nodes->is_boolean())
            throw RpcError{-32602, "includeHighPcodeSourceNodes must be boolean"};
        JsonValue::Array entries;
        JsonValue::Array mappings;
        if (is_global_header_path(path)) {
            if (generated_global_symbols_.empty())
                generated_global_symbols_ = collect_generated_global_symbols();
            entries = generated_global_source_entries(generated_global_symbols_);
            return object({{"documentPath", path},
                           {"sourceVersion", static_cast<std::int64_t>(source_version())},
                           {"entries", std::move(entries)},
                           {"instructionMappings", std::move(mappings)}});
        }
        if (facade_) {
            for (const auto& file : facade_->query()->data_type_files()) {
                if (path.find(file.relative_path) == std::string::npos)
                    continue;
                std::vector<core::DataTypeDescriptor> bound_types;
                for (const auto& type_id : file.type_ids)
                    if (const auto type = facade_->query()->data_type(type_id))
                        bound_types.push_back(*type);
                const auto source = generated_type_file(bound_types, file.relative_path);
                std::vector<std::string> lines;
                std::size_t source_cursor = 0;
                while (source_cursor <= source.size()) {
                    const auto line_end = source.find('\n', source_cursor);
                    lines.push_back(source.substr(
                        source_cursor, line_end == std::string::npos ? std::string::npos : line_end - source_cursor));
                    if (line_end == std::string::npos)
                        break;
                    source_cursor = line_end + 1U;
                }
                const auto token_range = [&](std::string_view token, std::size_t first_line,
                                             std::size_t last_line) -> std::optional<JsonValue> {
                    for (std::size_t line_index = first_line; line_index < last_line && line_index < lines.size();
                         ++line_index) {
                        const auto character = find_identifier(lines[line_index], token);
                        if (!character)
                            continue;
                        return source_range(static_cast<std::uint32_t>(line_index),
                                            static_cast<std::uint32_t>(*character),
                                            static_cast<std::uint32_t>(line_index),
                                            static_cast<std::uint32_t>(*character + token.size()));
                    }
                    return std::nullopt;
                };
                // Maps named type tokens independently from the field/signature owner so references keep type identity.
                const auto append_type_reference = [&](std::string_view referenced_type_id, std::size_t line_index,
                                                       std::size_t search_start, std::size_t search_end,
                                                       std::string_view child_id) -> std::optional<std::size_t> {
                    auto referenced_type = facade_->query()->data_type(referenced_type_id);
                    std::set<std::string> visited_type_ids;
                    while (referenced_type &&
                           (referenced_type->kind == core::DataTypeKind::pointer ||
                            referenced_type->kind == core::DataTypeKind::array) &&
                           visited_type_ids.insert(referenced_type->id).second)
                        referenced_type = facade_->query()->data_type(referenced_type->element_type);
                    if (!referenced_type || line_index >= lines.size())
                        return std::nullopt;
                    const auto type_position = find_identifier(lines[line_index], referenced_type->name, search_start);
                    if (!type_position || *type_position + referenced_type->name.size() > search_end)
                        return std::nullopt;
                    const auto type_end = *type_position + referenced_type->name.size();
                    entries.push_back(object({{"range", source_range(static_cast<std::uint32_t>(line_index),
                                                                     static_cast<std::uint32_t>(*type_position),
                                                                     static_cast<std::uint32_t>(line_index),
                                                                     static_cast<std::uint32_t>(type_end))},
                                              {"entityType", "type"},
                                              {"entityId", referenced_type->id},
                                              {"name", referenced_type->name},
                                              {"typeId", std::string{referenced_type_id}},
                                              {"editTarget", "type"}}));
                    if (!child_id.empty())
                        entries.back().object().emplace("fieldId", std::string{child_id});
                    return type_end;
                };
                for (const auto& type_id : file.type_ids) {
                    const auto type = facade_->query()->data_type(type_id);
                    if (!type || type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array)
                        continue;
                    const auto marker = "// <recode-type id=\"" + type->id + "\">";
                    const auto marker_iterator = std::ranges::find_if(
                        lines, [&](const auto& candidate) { return candidate.find(marker) != std::string::npos; });
                    if (marker_iterator == lines.end())
                        continue;
                    const auto marker_line = static_cast<std::size_t>(std::distance(lines.begin(), marker_iterator));
                    const auto next_marker =
                        std::ranges::find_if(lines.begin() + marker_line + 1U, lines.end(), [](const auto& candidate) {
                            return candidate.find("// <recode-type id=\"") != std::string::npos;
                        });
                    const auto section_end = next_marker == lines.end()
                                                 ? lines.size()
                                                 : static_cast<std::size_t>(std::distance(lines.begin(), next_marker));
                    const auto type_name_range = token_range(type->name, marker_line + 1U, section_end);
                    if (type_name_range)
                        entries.push_back(object({{"range", *type_name_range},
                                                  {"entityType", "type"},
                                                  {"entityId", type->id},
                                                  {"name", type->name}}));
                    const auto declaration_line = marker_line + 1U;
                    const auto declaration_name = find_identifier(lines[declaration_line], type->name);
                    if (type->kind == core::DataTypeKind::typedef_type && declaration_name)
                        append_type_reference(type->element_type, declaration_line,
                                              *declaration_name + type->name.size(), lines[declaration_line].size(),
                                              {});
                    if (type->kind == core::DataTypeKind::function_definition && type->function_signature &&
                        declaration_name) {
                        auto type_cursor = *declaration_name + type->name.size();
                        const auto return_end =
                            append_type_reference(type->function_signature->return_type, declaration_line, type_cursor,
                                                  lines[declaration_line].size(), {});
                        if (return_end)
                            type_cursor = *return_end;
                        for (const auto& parameter : type->function_signature->parameters) {
                            const auto parameter_name =
                                find_identifier(lines[declaration_line], parameter.name, type_cursor);
                            if (!parameter_name)
                                continue;
                            append_type_reference(parameter.type_id, declaration_line, type_cursor, *parameter_name,
                                                  parameter.id);
                            type_cursor = *parameter_name + parameter.name.size();
                        }
                    }
                    for (const auto& field : type->fields) {
                        const auto field_range = token_range(field.name, marker_line + 1U, section_end);
                        if (field_range)
                            entries.push_back(object({{"range", *field_range},
                                                      {"entityType", "field"},
                                                      {"entityId", field.id},
                                                      {"name", field.name},
                                                      {"typeId", field.type_id},
                                                      {"parentTypeId", type->id},
                                                      {"fieldId", field.id}}));
                        if (!field_range)
                            continue;
                        const auto field_line = static_cast<std::size_t>(field_range->at("startLine").integer());
                        const auto field_position =
                            static_cast<std::size_t>(field_range->at("startCharacter").integer());
                        // Publish a separate exact range for the editable digits, preserving the field's stable
                        // identity.
                        if (field.bit_size != 0 && field_line < lines.size()) {
                            const auto colon = lines[field_line].find(':', field_position + field.name.size());
                            if (colon != std::string::npos) {
                                const auto width_start = lines[field_line].find_first_not_of(" \t", colon + 1U);
                                if (width_start != std::string::npos) {
                                    const auto width_end =
                                        lines[field_line].find_first_not_of("0123456789", width_start);
                                    const auto width_text = lines[field_line].substr(
                                        width_start,
                                        width_end == std::string::npos ? std::string::npos : width_end - width_start);
                                    if (width_text == std::to_string(field.bit_size))
                                        entries.push_back(
                                            object({{"range", source_range(static_cast<std::uint32_t>(field_line),
                                                                           static_cast<std::uint32_t>(width_start),
                                                                           static_cast<std::uint32_t>(field_line),
                                                                           static_cast<std::uint32_t>(
                                                                               width_start + width_text.size()))},
                                                    {"entityType", "field"},
                                                    {"entityId", field.id},
                                                    {"name", field.name},
                                                    {"typeId", field.type_id},
                                                    {"parentTypeId", type->id},
                                                    {"fieldId", field.id},
                                                    {"editTarget", "bit-size"},
                                                    {"bitSize", static_cast<std::int64_t>(field.bit_size)}}));
                                }
                            }
                        }
                        // The related field ID preserves Change Type on this token while references use the type ID.
                        static_cast<void>(
                            append_type_reference(field.type_id, field_line, 0U, field_position, field.id));
                    }
                    for (const auto& value : type->enum_values)
                        if (const auto range = token_range(value.name, marker_line + 1U, section_end))
                            entries.push_back(object({{"range", *range},
                                                      {"entityType", "enum-value"},
                                                      {"entityId", value.id},
                                                      {"name", value.name},
                                                      {"typeId", type->id},
                                                      {"parentTypeId", type->id}}));
                    if (type->function_signature)
                        for (const auto& parameter : type->function_signature->parameters)
                            if (const auto range = token_range(parameter.name, marker_line + 1U, section_end))
                                entries.push_back(object({{"range", *range},
                                                          {"entityType", "type-parameter"},
                                                          {"entityId", parameter.id},
                                                          {"name", parameter.name},
                                                          {"parentTypeId", type->id},
                                                          // fieldId is the existing related-child slot used by
                                                          // native in-place actions.
                                                          {"fieldId", parameter.id}}));
                }
                return object({{"documentPath", path},
                               {"sourceVersion", static_cast<std::int64_t>(source_version())},
                               {"entries", std::move(entries)},
                               {"instructionMappings", std::move(mappings)}});
            }
        }
        for (const auto& function : functions_) {
            const auto extension = std::filesystem::path(path).extension().string();
            if (!is_function_document_path(path, function, extension))
                continue;
            return generated_function_source_map(function, path,
                                                 include_high_pcode_source_nodes != nullptr &&
                                                     include_high_pcode_source_nodes->boolean());
        }
        return object({{"documentPath", path},
                       {"sourceVersion", static_cast<std::int64_t>(source_version())},
                       {"entries", std::move(entries)},
                       {"instructionMappings", std::move(mappings)}});
    }

    /// Resolves one static instruction address through semantic mappings, then debugger-only coverage as a fallback.
    [[nodiscard]] JsonValue source_resolve_address(const JsonValue& params) const {
        if (!facade_)
            throw RpcError{-32001, "Open the matching ReCode project before resolving an instruction to source"};
        const auto address = parse_address(required_string(params, "address"));
        const auto instruction = instruction_index_by_address_.find(address);
        if (instruction == instruction_index_by_address_.end())
            return JsonValue{};
        const auto serialized_address = address_string(address);
        for (std::size_t function_index = 0; function_index < function_instruction_indices_.size(); ++function_index) {
            const auto& instruction_indices = function_instruction_indices_[function_index];
            if (std::ranges::find(instruction_indices, instruction->second) == instruction_indices.end())
                continue;
            const auto& function = functions_[function_index];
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
            const auto path = (std::filesystem::path(descriptor_.rootPath) / "recode" /
                               function_source_relative_path(function, ".cpp"))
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
        if (is_global_header_path(normalized_path)) {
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
        if (facade_) {
            for (const auto& file : facade_->query()->data_type_files()) {
                std::string normalized_relative_path = file.relative_path;
                std::ranges::replace(normalized_relative_path, '\\', '/');
                const auto absolute_file_path =
                    (std::filesystem::path(descriptor_.rootPath) / "recode" / file.relative_path).generic_string();
                if (normalized_path != normalized_relative_path && normalized_path != absolute_file_path)
                    continue;
                known_document = true;
                const auto source = generated_type_file(
                    [&] {
                        std::vector<core::DataTypeDescriptor> bound_types;
                        for (const auto& type_id : file.type_ids) {
                            if (const auto type = facade_->query()->data_type(type_id))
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
                    const auto type = facade_->query()->data_type(type_id);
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
                            const auto referenced = facade_->query()->data_type(field.type_id);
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
        for (const auto& function : functions_) {
            if (!is_function_document_path(path, function, ".cpp") && !is_function_document_path(path, function, ".h"))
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
        if (!facade_ || source.empty())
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
        for (const auto& candidate : facade_->query()->data_types())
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
        if (!facade_ || !signature)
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
            auto type = facade_->query()->data_type(type_id);
            while (type && (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) &&
                   visited.insert(type->id).second)
                type = facade_->query()->data_type(type->element_type);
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
            for (const auto& candidate : facade_->query()->data_type_files()) {
                if (std::ranges::find(candidate.type_ids, type.id) != candidate.type_ids.end()) {
                    binding = candidate;
                    break;
                }
            }
            return facade_->upsert_data_type_with_file(std::move(type), std::move(binding));
        };
        if (operation == "type") {
            const auto* requested_target = params.find("newTypeId");
            const auto target =
                requested_target == nullptr ? required_string(params, "typeId") : required_string(params, "newTypeId");
            const auto target_kind =
                params.find("targetKind") == nullptr ? std::string{} : params.at("targetKind").string();
            const auto owner_type_id =
                params.find("ownerTypeId") == nullptr ? std::string{} : params.at("ownerTypeId").string();
            if (!facade_ || !facade_->query()->data_type(target))
                throw RpcError{-32602, "Unknown assigned data type: " + target};
            if (target_kind == "global") {
                if (!global_symbol_names_.contains(id))
                    throw RpcError{-32602, "Unknown global variable: " + id};
                const auto type = facade_->query()->data_type(target);
                if (!type || type->kind == core::DataTypeKind::void_type || type->kind == core::DataTypeKind::unknown ||
                    type->kind == core::DataTypeKind::function_definition)
                    throw RpcError{-32602, "A global variable requires a concrete object data type"};
                global_type_overrides_[id] = target;
                ++source_revision_;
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
                for (const auto& function : functions_) {
                    if (function.key.entity.value() != owner_type_id)
                        continue;
                    const auto& artifact = generated_function_artifact(function);
                    if (!artifact.signature)
                        throw RpcError{-32602, "Function return type has no recoverable signature: " + owner_type_id};
                    auto signature = *artifact.signature;
                    signature.return_type = core::DataTypeId{target};
                    const core::contracts::CommandRequest request{
                        core::CommandId{"rpc-set-return-type-" + id + "-" + std::to_string(source_version())},
                        core::ProjectId{descriptor_.id},
                        core::CorrelationId{"rpc-set-return-type-correlation-" + id},
                        std::nullopt,
                        facade_->query()->current_revision(),
                        core::contracts::ExecutionMode::inline_mode,
                        core::contracts::WorkPriority::interactive,
                        core::contracts::AssignFunctionSignature{function.key, std::move(signature)}};
                    const auto committed = facade_->execute(request);
                    if (!committed)
                        throw RpcError{-32602, committed.error().message};
                    if (committed->status != core::contracts::CommandStatus::completed)
                        throw RpcError{-32001, "Function return type assignment did not complete"};
                    refresh_model();
                    ++source_revision_;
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
                for (const auto& function : functions_) {
                    if (function.key.entity.value() != function_id)
                        continue;
                    std::optional<core::FunctionSignature> recovered_signature = function.signature;
                    if (!recovered_signature) {
                        const auto decompiled = facade_->decompile(function.key).get();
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
                        core::ProjectId{descriptor_.id},
                        core::CorrelationId{"rpc-set-parameter-type-correlation-" + id},
                        std::nullopt,
                        facade_->query()->current_revision(),
                        core::contracts::ExecutionMode::inline_mode,
                        core::contracts::WorkPriority::interactive,
                        core::contracts::AssignFunctionSignature{function.key, std::move(signature)}};
                    const auto committed = facade_->execute(request);
                    if (!committed)
                        throw RpcError{-32602, committed.error().message};
                    if (committed->status != core::contracts::CommandStatus::completed)
                        throw RpcError{-32001, "Function parameter type assignment did not complete"};
                    refresh_model();
                    ++source_revision_;
                    const auto revision = committed->committed_revision.value_or(core::Revision{source_version()});
                    return type_mutation_result(id, revision.value, function_id);
                }
                throw RpcError{-32602, "Unknown function parameter: " + id};
            }
            for (auto type : facade_->query()->data_types()) {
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
            if (!facade_)
                throw RpcError{-32001, "No project is open"};
            for (auto type : facade_->query()->data_types()) {
                const auto field =
                    std::ranges::find_if(type.fields, [&](const auto& candidate) { return candidate.id == id; });
                if (field == type.fields.end())
                    continue;
                if (field->bit_size == 0)
                    throw RpcError{-32602, "The selected field is not a bit-field: " + id};
                std::set<std::string> active_type_ids;
                const auto storage_width = integer_bitfield_type_width(field->type_id, active_type_ids);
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
            if (!facade_)
                throw RpcError{-32001, "No project is open"};
            for (auto type : facade_->query()->data_types()) {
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
            if (!facade_)
                throw RpcError{-32001, "No project is open"};
            const auto requested_owner =
                params.find("ownerTypeId") == nullptr ? std::string{} : params.at("ownerTypeId").string();
            for (auto type : facade_->query()->data_types()) {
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
            for (const auto& function : functions_) {
                const auto function_id = function.key.entity.value();
                const auto parameter_prefix = function_id + ".parameter.";
                const bool is_function_comment = id == function_id;
                const bool is_parameter_comment = id.starts_with(parameter_prefix);
                if (!is_function_comment && !is_parameter_comment)
                    continue;
                auto signature = function.signature;
                if (!signature) {
                    const auto decompiled = facade_->decompile(function.key).get();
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
                    core::ProjectId{descriptor_.id},
                    core::CorrelationId{"rpc-set-function-comment-correlation-" + id},
                    std::nullopt,
                    facade_->query()->current_revision(),
                    core::contracts::ExecutionMode::inline_mode,
                    core::contracts::WorkPriority::interactive,
                    core::contracts::AssignFunctionSignature{function.key, std::move(*signature)}};
                const auto committed = facade_->execute(request);
                if (!committed)
                    throw RpcError{-32602, committed.error().message};
                if (committed->status != core::contracts::CommandStatus::completed)
                    throw RpcError{-32001, "Function comment assignment did not complete"};
                refresh_model();
                ++source_revision_;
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
            if (facade_) {
                for (auto type : facade_->query()->data_types()) {
                    if (type.id == id) {
                        if (std::ranges::any_of(facade_->query()->data_types(), [&](const auto& candidate) {
                                return candidate.id != id && candidate.name == name;
                            }))
                            throw RpcError{-32602, "A data type with that name already exists"};
                        type.name = name;
                        const auto canonical_name = type.name;
                        std::optional<core::DataTypeFileBinding> binding;
                        for (const auto& candidate : facade_->query()->data_type_files()) {
                            if (std::ranges::find(candidate.type_ids, type.id) != candidate.type_ids.end()) {
                                binding = candidate;
                                break;
                            }
                        }
                        const auto revision = facade_->upsert_data_type_with_file(std::move(type), std::move(binding));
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
                        const auto revision = facade_->upsert_data_type(std::move(type));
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
                        const auto revision = facade_->upsert_data_type(std::move(type));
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
            if (const auto known = parameter_symbol_names_.find(id); known != parameter_symbol_names_.end()) {
                const auto separator = id.rfind(".parameter.");
                const auto scope = separator == std::string::npos ? id : id.substr(0, separator);
                const auto duplicate = std::ranges::any_of(parameter_symbol_names_, [&](const auto& candidate) {
                    return candidate.first.starts_with(scope + ".parameter.") && candidate.first != id &&
                           candidate.second == name;
                });
                if (duplicate)
                    throw RpcError{-32602, "A parameter with that name already exists in the function"};
                auto original_name = known->second;
                if (const auto existing = variable_renames_.find(id); existing != variable_renames_.end())
                    original_name = existing->second.first;
                variable_renames_[id] = {std::move(original_name), name};
                parameter_symbol_names_[id] = name;
                found_symbol = true;
                ++source_revision_;
                refresh_model(true);
                invalidate_function_source_artifacts(scope);
            }
            if (const auto known = global_symbol_names_.find(id); known != global_symbol_names_.end()) {
                const auto duplicate = std::ranges::any_of(global_symbol_names_, [&](const auto& candidate) {
                    const auto current = global_renames_.find(candidate.first);
                    const auto& current_name =
                        current == global_renames_.end() ? candidate.second : current->second.second;
                    return candidate.first != id && current_name == name;
                });
                if (duplicate)
                    throw RpcError{-32602, "A global variable with that name already exists"};
                const auto current = global_renames_.find(id);
                global_renames_[id] = {current == global_renames_.end() ? known->second : current->second.first, name};
                found_symbol = true;
                ++source_revision_;
                refresh_model();
            }
            if (!found_symbol) {
                for (const auto& function : functions_) {
                    if (function.key.entity.value() == id) {
                        found_symbol = true;
                        if (!facade_)
                            throw RpcError{-32001, "No project is open"};
                        const core::contracts::CommandRequest request{
                            core::CommandId{"rpc-rename-" + id + "-" + std::to_string(source_version())},
                            core::ProjectId{descriptor_.id},
                            core::CorrelationId{"rpc-rename-correlation-" + id},
                            std::nullopt,
                            facade_->query()->current_revision(),
                            core::contracts::ExecutionMode::inline_mode,
                            core::contracts::WorkPriority::interactive,
                            core::contracts::RenameFunction{function.key, name, "user"}};
                        const auto committed = facade_->execute(request);
                        if (!committed)
                            throw RpcError{-32602, committed.error().message};
                        if (committed->status != core::contracts::CommandStatus::completed)
                            throw RpcError{-32001, "Function rename did not complete"};
                        function_renames_.erase(id);
                        refresh_model();
                        ++source_revision_;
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
                        if (const auto existing = variable_renames_.find(id); existing != variable_renames_.end())
                            original_name = existing->second.first;
                        variable_renames_[id] = {std::move(original_name), name};
                        const auto owner_function_id = function.key.entity.value();
                        found_symbol = true;
                        ++source_revision_;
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
                            if (const auto existing = variable_renames_.find(id); existing != variable_renames_.end())
                                original_name = existing->second.first;
                            variable_renames_[id] = {std::move(original_name), name};
                            const auto owner_function_id = function.key.entity.value();
                            found_symbol = true;
                            ++source_revision_;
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
        JsonValue::Array changed;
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
                 global_symbol_names_.contains(id)))
                changed.emplace_back(file.at("relativePath"));

        if (scoped_variable_rename && telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
            const auto owner = std::ranges::find(functions_, owner_id,
                                                 [](const auto& function) { return function.key.entity.value(); });
            if (owner != functions_.end()) {
                const auto artifact = source_artifacts_.find(source_artifact_cache_key(*owner));
                if (artifact != source_artifacts_.end()) {
                    // This opt-in snapshot captures the final artifact after process-local rename overlays.
                    const auto& source = artifact->second.source;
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
                    const auto rename = variable_renames_.find(id);
                    const auto old_name = rename == variable_renames_.end() ? std::string{} : rename->second.first;
                    const auto new_name = rename == variable_renames_.end() ? std::string{} : rename->second.second;
                    if (rename == variable_renames_.end()) {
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
                                             function_source_relative_path(*owner, ".cpp").generic_string()},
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
        return object({{"entityId", id},
                       {"changedFiles", std::move(changed)},
                       {"removedFiles", tree.at("removedFiles")},
                       {"invalidatedFiles", tree.at("removedFiles")},
                       {"sourceVersion", tree.at("sourceVersion")}});
    }

    /// Converts a canonical type kind to the frontend wire spelling.
    [[nodiscard]] static std::string type_wire_kind(core::DataTypeKind kind) {
        switch (kind) {
            case core::DataTypeKind::void_type:
                return "primitive";
            case core::DataTypeKind::boolean:
                return "primitive";
            case core::DataTypeKind::signed_integer:
                return "primitive";
            case core::DataTypeKind::unsigned_integer:
                return "primitive";
            case core::DataTypeKind::floating_point:
                return "primitive";
            case core::DataTypeKind::pointer:
                return "pointer";
            case core::DataTypeKind::array:
                return "array";
            case core::DataTypeKind::structure:
                return "struct";
            case core::DataTypeKind::union_type:
                return "union";
            case core::DataTypeKind::typedef_type:
                return "typedef";
            case core::DataTypeKind::enumeration:
                return "enum";
            case core::DataTypeKind::function_definition:
                return "function-signature";
            case core::DataTypeKind::unknown:
                return "unknown";
        }
        return "unknown";
    }

    /// Parses a frontend type kind and rejects unsupported spellings.
    [[nodiscard]] static core::DataTypeKind parse_type_kind(std::string_view value) {
        static const std::map<std::string_view, core::DataTypeKind> kinds{
            {"primitive", core::DataTypeKind::unsigned_integer},
            {"unknown", core::DataTypeKind::unknown},
            {"void", core::DataTypeKind::void_type},
            {"boolean", core::DataTypeKind::boolean},
            {"signed_integer", core::DataTypeKind::signed_integer},
            {"unsigned_integer", core::DataTypeKind::unsigned_integer},
            {"floating_point", core::DataTypeKind::floating_point},
            {"pointer", core::DataTypeKind::pointer},
            {"array", core::DataTypeKind::array},
            {"struct", core::DataTypeKind::structure},
            {"structure", core::DataTypeKind::structure},
            {"union", core::DataTypeKind::union_type},
            {"typedef", core::DataTypeKind::typedef_type},
            {"enum", core::DataTypeKind::enumeration},
            {"enumeration", core::DataTypeKind::enumeration},
            {"function-signature", core::DataTypeKind::function_definition},
            {"function_definition", core::DataTypeKind::function_definition},
        };
        const auto iterator = kinds.find(value);
        if (iterator == kinds.end())
            throw RpcError{-32602, "Unsupported data type kind: " + std::string(value)};
        return iterator->second;
    }

    /// Finds one complete identifier token without matching a substring inside another identifier.
    [[nodiscard]] static std::optional<std::size_t> find_identifier(std::string_view line, std::string_view token,
                                                                    std::size_t start = 0) {
        if (token.empty())
            return std::nullopt;
        const auto is_identifier_character = [](char value) {
            return std::isalnum(static_cast<unsigned char>(value)) || value == '_';
        };
        for (auto position = line.find(token, start); position != std::string_view::npos;
             position = line.find(token, position + 1U)) {
            const bool starts_identifier = position == 0 || !is_identifier_character(line[position - 1U]);
            const auto end = position + token.size();
            const bool ends_identifier = end == line.size() || !is_identifier_character(line[end]);
            if (starts_identifier && ends_identifier)
                return position;
        }
        return std::nullopt;
    }

    /// Resolves a stable data-type ID to the unparenthesized spelling emitted in generated source.
    [[nodiscard]] std::string source_type_spelling_for_id(std::string_view id) const {
        const std::function<std::string(std::string_view, std::set<std::string>&)> spelling =
            [this, &spelling](std::string_view current_id, std::set<std::string>& active) {
                if (!facade_)
                    return std::string{current_id};
                const auto type = facade_->query()->data_type(current_id);
                if (!type)
                    return std::string{current_id};
                if (!active.insert(type->id).second)
                    return type->name;
                if (type->kind == core::DataTypeKind::pointer) {
                    const auto result = spelling(type->element_type, active) + "*";
                    active.erase(type->id);
                    return result;
                }
                if (type->kind == core::DataTypeKind::array) {
                    const auto result =
                        spelling(type->element_type, active) + "[" + std::to_string(type->element_count) + "]";
                    active.erase(type->id);
                    return result;
                }
                const auto result = type->name;
                active.erase(type->id);
                return result;
            };
        std::set<std::string> active;
        return spelling(id, active);
    }

    /// Produces a valid C++ declarator for arrays and pointers while preserving the caller's stable source name.
    /// @param id Stable ID of the data type being declared.
    /// @param declarator Name or abstract declarator to place in the generated declaration.
    /// @return A C++ declaration such as `uint32_t values[4]` or `uint32_t (*pointer)[4]`.
    [[nodiscard]] std::string source_type_declaration_for_id(std::string_view id, std::string declarator) const {
        const std::function<std::string(std::string_view, std::string, std::set<std::string>&)> declare =
            [this, &declare](std::string_view current_id, std::string current_declarator,
                             std::set<std::string>& active) {
                if (!facade_)
                    return std::string{current_id} + " " + current_declarator;
                const auto type = facade_->query()->data_type(current_id);
                if (!type)
                    return std::string{current_id} + " " + current_declarator;
                if (!active.insert(type->id).second)
                    return type->name + " " + current_declarator;

                std::string result;
                if (type->kind == core::DataTypeKind::pointer) {
                    const auto target = facade_->query()->data_type(type->element_type);
                    // Parentheses are required because array binding has higher precedence than pointer binding.
                    current_declarator = target && target->kind == core::DataTypeKind::array
                                             ? "(*" + current_declarator + ")"
                                             : "*" + current_declarator;
                    result = declare(type->element_type, std::move(current_declarator), active);
                } else if (type->kind == core::DataTypeKind::array) {
                    current_declarator += "[" + std::to_string(type->element_count) + "]";
                    result = declare(type->element_type, std::move(current_declarator), active);
                } else {
                    result = type->name + " " + current_declarator;
                }

                active.erase(type->id);
                return result;
            };
        std::set<std::string> active;
        return declare(id, std::move(declarator), active);
    }

    /// Resolves a stable data-type ID to the complete C++ spelling used by DTOs.
    [[nodiscard]] std::string type_name_for_id(std::string_view id) const {
        const std::function<std::pair<std::string, core::DataTypeKind>(std::string_view, std::set<std::string>&)>
            spelling = [this, &spelling](std::string_view current_id,
                                         std::set<std::string>& active) -> std::pair<std::string, core::DataTypeKind> {
            if (!facade_)
                return {std::string{current_id}, core::DataTypeKind::unknown};
            const auto type = facade_->query()->data_type(current_id);
            if (!type)
                return {std::string{current_id}, core::DataTypeKind::unknown};
            if (!active.insert(type->id).second)
                return {type->name, type->kind};
            if (type->kind == core::DataTypeKind::pointer) {
                const auto target = spelling(type->element_type, active);
                const bool points_to_array = target.second == core::DataTypeKind::array;
                const auto result = points_to_array ? "(" + target.first + ")*" : target.first + "*";
                active.erase(type->id);
                return {result, type->kind};
            }
            if (type->kind == core::DataTypeKind::array) {
                const auto element = spelling(type->element_type, active);
                const bool contains_pointer = element.second == core::DataTypeKind::pointer;
                const auto suffix = "[" + std::to_string(type->element_count) + "]";
                const auto result = contains_pointer ? "(" + element.first + ")" + suffix : element.first + suffix;
                active.erase(type->id);
                return {result, type->kind};
            }
            const auto result = std::pair{type->name, type->kind};
            active.erase(type->id);
            return result;
        };
        std::set<std::string> active;
        return spelling(id, active).first;
    }

    /// Converts a canonical generated-file binding to its complete wire DTO.
    [[nodiscard]] JsonValue type_file_value(const core::DataTypeFileBinding& file) const {
        JsonValue::Array ids;
        for (const auto& id : file.type_ids) {
            const auto type = facade_ ? facade_->query()->data_type(id) : std::nullopt;
            if (type && type->kind != core::DataTypeKind::pointer && type->kind != core::DataTypeKind::array)
                ids.emplace_back(id);
        }
        const auto path = std::filesystem::path(file.relative_path);
        return object(
            {{"fileId", file.id},
             {"relativePath", file.relative_path},
             {"absolutePath", (std::filesystem::path(descriptor_.rootPath) / "recode" / path).generic_string()},
             {"headerName", path.filename().string()},
             {"typeIds", std::move(ids)},
             {"readonly", true},
             {"revision", static_cast<std::int64_t>(file.revision)}});
    }

    /// Converts one canonical descriptor into the complete type summary DTO.
    [[nodiscard]] JsonValue type_summary(const core::DataTypeDescriptor& type) const {
        JsonValue::Array fields;
        for (const auto& field : type.fields)
            fields.push_back(
                object({{"id", field.id.empty() ? type.id + ".field." + std::to_string(field.ordinal) : field.id},
                        {"name", field.name},
                        {"typeId", field.type_id},
                        {"typeName", type_name_for_id(field.type_id)},
                        {"offset", static_cast<std::int64_t>(field.offset)}}));
        auto result =
            object({{"id", type.id},
                    {"name", type.name},
                    {"kind", type_wire_kind(type.kind)},
                    {"comment", type.comment},
                    {"fields", std::move(fields)},
                    {"path", type.path},
                    {"fileId", type.file_id},
                    {"size", static_cast<std::int64_t>(type.size)},
                    {"alignment", static_cast<std::int64_t>(type.alignment)},
                    {"fieldCount", static_cast<std::int64_t>(type.fields.size())},
                    {"enumValueCount", static_cast<std::int64_t>(type.enum_values.size())},
                    {"parameterCount", static_cast<std::int64_t>(
                                           type.function_signature ? type.function_signature->parameters.size() : 0)},
                    {"revision", static_cast<std::int64_t>(type.revision)},
                    {"lastModified", static_cast<std::int64_t>(entity_last_modified(type.id))}})
                .object();
        if (!type.element_type.empty()) {
            if (type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::typedef_type)
                result.emplace("targetTypeId", type.element_type);
            else
                result.emplace("elementTypeId", type.element_type);
        }
        if (type.element_count != 0)
            result.emplace("elementCount", static_cast<std::int64_t>(type.element_count));
        return JsonValue{std::move(result)};
    }

    /// Converts one canonical descriptor into the editor detail DTO.
    [[nodiscard]] JsonValue type_detail(const core::DataTypeDescriptor& type) const {
        auto result = type_summary(type).object();
        std::uint64_t computed_size = 0;
        for (const auto& field : type.fields)
            computed_size = std::max(computed_size, static_cast<std::uint64_t>(field.offset) + field.length);
        result.emplace("size", static_cast<std::int64_t>(type.size));
        result.emplace("computedSize", static_cast<std::int64_t>(computed_size));
        result.emplace("alignment", static_cast<std::int64_t>(type.alignment));
        result.emplace("signed", type.signed_value);
        result.emplace("category", type.path);
        result.emplace("elementTypeId", type.element_type.empty() ? JsonValue{} : JsonValue{type.element_type});
        result.emplace("targetTypeId", type.element_type.empty() ? JsonValue{} : JsonValue{type.element_type});
        result.emplace("elementCount", static_cast<std::int64_t>(type.element_count));
        result.emplace("declaration", type.declaration);
        result.emplace("comment", type.comment);
        result.emplace("sourceArchive", type.source_archive ? JsonValue{*type.source_archive} : JsonValue{});
        result.emplace("universalId", JsonValue{});
        result.emplace("sourcePriority", static_cast<std::int64_t>(type.source_priority));
        result.emplace("dependents", JsonValue::Array{});
        JsonValue::Array fields;
        for (const auto& field : type.fields)
            fields.push_back(object({{"id", field.id},
                                     {"name", field.name},
                                     {"typeId", field.type_id},
                                     {"typeName", type_name_for_id(field.type_id)},
                                     {"offset", static_cast<std::int64_t>(field.offset)},
                                     {"length", static_cast<std::int64_t>(field.length)},
                                     {"bitOffset", static_cast<std::int64_t>(field.bit_offset)},
                                     {"bitSize", static_cast<std::int64_t>(field.bit_size)},
                                     {"ordinal", static_cast<std::int64_t>(field.ordinal)},
                                     {"comment", field.comment}}));
        result["fields"] = JsonValue{std::move(fields)};
        JsonValue::Array values;
        for (const auto& value : type.enum_values)
            values.push_back(object({{"id", value.id},
                                     {"name", value.name},
                                     {"value", std::to_string(value.value)},
                                     {"ordinal", static_cast<std::int64_t>(value.ordinal)},
                                     {"comment", value.comment}}));
        result.emplace("enumValues", JsonValue{std::move(values)});
        if (type.function_signature) {
            const auto& signature = *type.function_signature;
            JsonValue::Array parameters;
            for (const auto& parameter : signature.parameters)
                parameters.push_back(object({{"id", parameter.id},
                                             {"name", parameter.name},
                                             {"typeId", parameter.type_id},
                                             {"displayType", type_name_for_id(parameter.type_id)},
                                             {"ordinal", static_cast<std::int64_t>(parameter.ordinal)},
                                             {"comment", parameter.comment}}));
            result.emplace("functionSignature",
                           object({{"returnTypeId", signature.return_type},
                                   {"returnTypeName", type_name_for_id(signature.return_type)},
                                   {"parameters", JsonValue{std::move(parameters)}},
                                   {"callingConvention", signature.calling_convention},
                                   {"varargs", signature.variadic},
                                   {"noReturn", signature.no_return},
                                   {"inline", signature.inline_hint},
                                   {"thisCall", signature.this_call},
                                   {"returnStorage", signature.return_storage.empty()
                                                         ? JsonValue{}
                                                         : JsonValue{object({{"name", signature.return_storage},
                                                                             {"kind", "memory"},
                                                                             {"value", signature.return_storage}})}}}));
        } else {
            result.emplace("functionSignature", JsonValue{});
        }
        result.emplace("fileBinding", JsonValue{});
        for (const auto& file : facade_->query()->data_type_files()) {
            if (file.id != type.file_id)
                continue;
            result["fileBinding"] = type_file_value(file);
            break;
        }
        return JsonValue{std::move(result)};
    }

    /// Returns currently projected type summaries, including native seeded/PDB types.
    [[nodiscard]] JsonValue types_get() const {
        JsonValue::Array result;
        if (!facade_)
            return result;
        for (const auto& type : facade_->query()->data_types())
            result.push_back(type_summary(type));
        return result;
    }

    /// Returns one complete immutable type descriptor.
    [[nodiscard]] JsonValue type_get(const JsonValue& params) const {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "typeId");
        const auto type = facade_->query()->data_type(id);
        if (!type)
            throw RpcError{-32602, "Unknown data type: " + id};
        return type_detail(*type);
    }

    /// Reads an optional optimistic revision from a mutation request.
    [[nodiscard]] static std::optional<core::Revision> expected_revision(const JsonValue& params) {
        const auto* value = params.find("expectedRevision");
        if (value == nullptr)
            return std::nullopt;
        if (!value->is_number() || value->integer() < 0)
            throw RpcError{-32602, "expectedRevision must be a non-negative integer"};
        return core::Revision{static_cast<std::uint64_t>(value->integer())};
    }

    /// Returns a required or default string member from an editable descriptor object.
    [[nodiscard]] static std::string descriptor_string(const JsonValue& value, std::string_view key,
                                                       std::string fallback = {}) {
        const auto* member = value.find(key);
        if (member == nullptr)
            return fallback;
        if (!member->is_string())
            throw RpcError{-32602, "Type field must be a string: " + std::string(key)};
        return member->string();
    }

    /// Validates a generated header path stays inside the backend-owned types tree.
    [[nodiscard]] static std::string validated_type_path(std::string value) {
        const std::filesystem::path candidate(value);
        const auto normalized = candidate.lexically_normal().generic_string();
        if (value.empty() || candidate.is_absolute() || value.find('\\') != std::string::npos ||
            value.find("..") != std::string::npos || normalized != value || !value.starts_with("types/") ||
            !value.ends_with(".h"))
            throw RpcError{-32602, "Type file must be a normalized .h path below types/"};
        return normalized;
    }

    /// Returns the bit width of an integer-backed type, following typedef chains without looping on cycles.
    [[nodiscard]] std::optional<std::uint64_t>
    integer_bitfield_type_width(std::string_view type_id, std::set<std::string>& active_type_ids) const {
        if (!facade_ || !active_type_ids.emplace(type_id).second)
            return std::nullopt;
        const auto type = facade_->query()->data_type(type_id);
        if (!type) {
            active_type_ids.erase(std::string{type_id});
            return std::nullopt;
        }
        if (type->kind == core::DataTypeKind::typedef_type) {
            const auto target_width = integer_bitfield_type_width(type->element_type, active_type_ids);
            active_type_ids.erase(type->id);
            if (!target_width || type->size == 0)
                return std::nullopt;
            return std::min(*target_width, static_cast<std::uint64_t>(type->size) * 8U);
        }
        const bool integer_type =
            type->kind == core::DataTypeKind::boolean || type->kind == core::DataTypeKind::signed_integer ||
            type->kind == core::DataTypeKind::unsigned_integer || type->kind == core::DataTypeKind::enumeration;
        active_type_ids.erase(type->id);
        if (!integer_type || type->size == 0)
            return std::nullopt;
        return static_cast<std::uint64_t>(type->size) * 8U;
    }

    /// Parses a complete wire descriptor into the canonical immutable type value.
    [[nodiscard]] core::DataTypeDescriptor
    parse_type_descriptor(const JsonValue& params, std::optional<core::DataTypeDescriptor> base = std::nullopt) const {
        const JsonValue* source = params.find("type");
        if (source == nullptr)
            source = &params;
        if (!source->is_object())
            throw RpcError{-32602, "type must be an object"};
        core::DataTypeDescriptor type = base.value_or(core::DataTypeDescriptor{});
        if (const auto* id = source->find("id"); id != nullptr) {
            if (!id->is_string())
                throw RpcError{-32602, "type.id must be a string"};
            type.id = id->string();
        }
        const auto name = descriptor_string(*source, "name", type.name);
        if (name.empty() || !std::regex_match(name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
            throw RpcError{-32602, "Type name must be a valid C++ identifier"};
        type.name = name;
        type.path = descriptor_string(*source, "path", type.path);
        if (const auto* kind = source->find("kind"); kind != nullptr) {
            if (!kind->is_string())
                throw RpcError{-32602, "type.kind must be a string"};
            type.kind = parse_type_kind(kind->string());
        }
        if (const auto* size = source->find("size"); size != nullptr) {
            if (!size->is_number() || size->integer() < 0 ||
                static_cast<std::uint64_t>(size->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "type.size must be a non-negative integer"};
            type.size = static_cast<std::uint32_t>(size->integer());
        }
        if (const auto* alignment = source->find("alignment"); alignment != nullptr) {
            if (!alignment->is_number() || alignment->integer() < 0 ||
                static_cast<std::uint64_t>(alignment->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "type.alignment must be a non-negative integer"};
            type.alignment = static_cast<std::uint32_t>(alignment->integer());
        }
        if (const auto* signed_value = source->find("signed"); signed_value != nullptr) {
            if (!signed_value->is_boolean())
                throw RpcError{-32602, "type.signed must be boolean"};
            type.signed_value = signed_value->boolean();
        }
        type.element_type =
            descriptor_string(*source, "elementTypeId", descriptor_string(*source, "targetTypeId", type.element_type));
        if (const auto* count = source->find("elementCount"); count != nullptr) {
            if (!count->is_number() || count->integer() < 0)
                throw RpcError{-32602, "type.elementCount must be non-negative"};
            type.element_count = static_cast<std::uint32_t>(count->integer());
        }
        type.declaration = descriptor_string(*source, "declaration", type.declaration);
        type.comment = descriptor_string(*source, "comment", type.comment);
        type.file_id = descriptor_string(*source, "fileId", type.file_id);
        if (const auto* priority = source->find("sourcePriority"); priority != nullptr) {
            if (!priority->is_number())
                throw RpcError{-32602, "sourcePriority must be numeric"};
            type.source_priority = static_cast<std::int32_t>(priority->integer());
        }
        if (const auto* fields = source->find("fields"); fields != nullptr) {
            if (!fields->is_array())
                throw RpcError{-32602, "type.fields must be an array"};
            type.fields.clear();
            for (std::size_t index = 0; index < fields->array().size(); ++index) {
                const auto& value = fields->array()[index];
                if (!value.is_object())
                    throw RpcError{-32602, "type.fields entries must be objects"};
                const auto field_name = descriptor_string(value, "name");
                if (field_name.empty() || !std::regex_match(field_name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
                    throw RpcError{-32602, "Field name must be a valid C++ identifier"};
                const auto field_type = descriptor_string(value, "typeId");
                if (field_type.empty() || (field_type != type.id && !facade_->query()->data_type(field_type)))
                    throw RpcError{-32602, "Field references an unknown data type"};
                if (field_type == type.id)
                    throw RpcError{-32602, "A data type cannot contain itself by value; use a pointer type"};
                const auto referenced_type = facade_->query()->data_type(field_type);
                if (!referenced_type || referenced_type->size == 0)
                    throw RpcError{-32602, "Field type has no known positive storage size"};
                const auto* offset = value.find("offset");
                if (offset == nullptr || !offset->is_number() || offset->integer() < 0)
                    throw RpcError{-32602, "Field offset must be a non-negative integer"};
                const auto number = [&value](std::string_view key, std::int64_t fallback) {
                    const auto* member = value.find(key);
                    if (member == nullptr)
                        return fallback;
                    if (!member->is_number())
                        throw RpcError{-32602, "Field layout value must be numeric: " + std::string(key)};
                    return member->integer();
                };
                const auto bit_offset = number("bitOffset", 0);
                const auto bit_size = number("bitSize", 0);
                constexpr auto maximum_field_value = std::numeric_limits<std::uint32_t>::max();
                if (bit_offset < 0 || bit_size < 0 || static_cast<std::uint64_t>(bit_offset) > maximum_field_value ||
                    static_cast<std::uint64_t>(bit_size) > maximum_field_value || offset->integer() < 0 ||
                    static_cast<std::uint64_t>(offset->integer()) > maximum_field_value)
                    throw RpcError{-32602, "Bit-field offsets and sizes must be within the unsigned 32-bit range"};
                if (bit_size != 0) {
                    if (type.kind == core::DataTypeKind::union_type)
                        throw RpcError{-32602, "Bit-fields are supported only in structures"};
                    std::set<std::string> active_type_ids;
                    const auto storage_bits = integer_bitfield_type_width(field_type, active_type_ids);
                    if (!storage_bits)
                        throw RpcError{-32602,
                                       "Bit-field type must be an integer, boolean, enumeration, or integer typedef"};
                    if (static_cast<std::uint64_t>(bit_size) > *storage_bits)
                        throw RpcError{-32602, "Bit-field size exceeds the selected integer type"};
                }
                const auto field_id = descriptor_string(value, "id", type.id + ".field." + std::to_string(index));
                const auto derived_length = referenced_type->size;
                type.fields.push_back(core::DataTypeField{
                    field_id, field_name, field_type, static_cast<std::uint32_t>(offset->integer()), derived_length,
                    static_cast<std::uint32_t>(bit_offset), static_cast<std::uint32_t>(bit_size),
                    static_cast<std::uint32_t>(std::max<std::int64_t>(0, number("ordinal", index))),
                    descriptor_string(value, "comment")});
            }
        }
        if (const auto* values = source->find("enumValues"); values != nullptr) {
            if (!values->is_array())
                throw RpcError{-32602, "type.enumValues must be an array"};
            type.enum_values.clear();
            for (std::size_t index = 0; index < values->array().size(); ++index) {
                const auto& value = values->array()[index];
                if (!value.is_object())
                    throw RpcError{-32602, "Enum values must be objects"};
                const auto enum_name = descriptor_string(value, "name");
                const auto* number = value.find("value");
                if (enum_name.empty() || !std::regex_match(enum_name, std::regex("[A-Za-z_][A-Za-z0-9_]*")) ||
                    number == nullptr || (!number->is_string() && !number->is_number()))
                    throw RpcError{-32602, "Enum values require name and signed value"};
                std::int64_t parsed{};
                const auto text = number->is_string() ? number->string() : std::to_string(number->integer());
                const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
                if (error != std::errc{} || end != text.data() + text.size())
                    throw RpcError{-32602, "Enum value is outside signed 64-bit range"};
                const auto ordinal = value.find("ordinal");
                type.enum_values.push_back(core::DataTypeEnumValue{
                    descriptor_string(value, "id", type.id + ".enum." + std::to_string(index)), enum_name, parsed,
                    static_cast<std::uint32_t>(ordinal == nullptr ? index
                                                                  : std::max<std::int64_t>(0, ordinal->integer())),
                    descriptor_string(value, "comment")});
            }
        }
        const auto* signature = source->find("functionSignature");
        if (signature == nullptr)
            signature = source->find("signature");
        if (signature != nullptr && !signature->is_null()) {
            if (!signature->is_object())
                throw RpcError{-32602, "type.signature must be an object"};
            core::DataTypeFunctionSignature value;
            value.return_type =
                descriptor_string(*signature, "returnTypeId", descriptor_string(*signature, "returnType"));
            if (value.return_type.empty() ||
                (value.return_type != type.id && !facade_->query()->data_type(value.return_type)))
                throw RpcError{-32602, "Function signature references an unknown return type"};
            value.calling_convention = descriptor_string(*signature, "callingConvention", "unknown");
            if (const auto* storage = signature->find("returnStorage"); storage != nullptr && !storage->is_null()) {
                if (storage->is_string())
                    value.return_storage = storage->string();
                else if (storage->is_object())
                    value.return_storage = descriptor_string(*storage, "value", descriptor_string(*storage, "name"));
                else
                    throw RpcError{-32602, "returnStorage must be an object or string"};
            }
            const auto boolean = [&signature](std::string_view key) {
                const auto* item = signature->find(key);
                if (item == nullptr)
                    return false;
                if (!item->is_boolean())
                    throw RpcError{-32602, "Signature flag must be boolean: " + std::string(key)};
                return item->boolean();
            };
            value.variadic = boolean("varargs") || boolean("variadic");
            value.no_return = boolean("noReturn");
            value.inline_hint = boolean("inline");
            value.this_call = boolean("thisCall");
            const auto* parameters = signature->find("parameters");
            if (parameters != nullptr) {
                if (!parameters->is_array())
                    throw RpcError{-32602, "signature.parameters must be an array"};
                for (std::size_t index = 0; index < parameters->array().size(); ++index) {
                    const auto& parameter = parameters->array()[index];
                    if (!parameter.is_object())
                        throw RpcError{-32602, "Signature parameters must be objects"};
                    const auto ordinal = parameter.find("ordinal");
                    const auto parameter_name =
                        descriptor_string(parameter, "name", "parameter" + std::to_string(index));
                    if (!std::regex_match(parameter_name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
                        throw RpcError{-32602, "Signature parameter name must be a valid C++ identifier"};
                    const auto parameter_type = descriptor_string(parameter, "typeId");
                    if (parameter_type.empty() ||
                        (parameter_type != type.id && !facade_->query()->data_type(parameter_type)))
                        throw RpcError{-32602, "Signature parameter references an unknown data type"};
                    value.parameters.push_back(core::DataTypeParameter{
                        descriptor_string(parameter, "id", type.id + ".parameter." + std::to_string(index)),
                        parameter_name, parameter_type,
                        static_cast<std::uint32_t>(ordinal == nullptr ? index
                                                                      : std::max<std::int64_t>(0, ordinal->integer())),
                        descriptor_string(parameter, "storage"), descriptor_string(parameter, "comment")});
                }
            }
            type.function_signature = std::move(value);
        }
        if (const auto layout_error = core::validate_data_type_layout(type); layout_error)
            throw RpcError{-32602, *layout_error};
        return type;
    }

    /// Returns all files and source paths affected by one type revision.
    [[nodiscard]] JsonValue type_mutation_result(std::string entity_id, std::uint64_t revision,
                                                 std::string affected_type_id = {}) {
        const auto tree = source_tree();
        JsonValue::Array changed;
        JsonValue::Array invalidated;
        std::set<std::string> affected_paths;
        if (facade_) {
            const auto add_file = [&](std::string_view file_id) {
                for (const auto& file : facade_->query()->data_type_files())
                    if (file.id == file_id)
                        affected_paths.insert(file.relative_path);
            };
            if (!affected_type_id.empty()) {
                if (const auto type = facade_->query()->data_type(affected_type_id)) {
                    add_file(type->file_id);
                    for (const auto& dependent : facade_->query()->data_types()) {
                        if (dependent.id == type->id)
                            continue;
                        const bool references =
                            dependent.element_type == type->id ||
                            std::ranges::any_of(dependent.fields,
                                                [&](const auto& field) { return field.type_id == type->id; }) ||
                            (dependent.function_signature &&
                             (dependent.function_signature->return_type == type->id ||
                              std::ranges::any_of(dependent.function_signature->parameters, [&](const auto& parameter) {
                                  return parameter.type_id == type->id;
                              })));
                        if (references)
                            add_file(dependent.file_id);
                    }
                }
            } else if (const auto type = facade_->query()->data_type(entity_id)) {
                add_file(type->file_id);
                for (const auto& dependent : facade_->query()->data_types()) {
                    if (dependent.id == type->id)
                        continue;
                    const bool references =
                        dependent.element_type == type->id ||
                        std::ranges::any_of(dependent.fields,
                                            [&](const auto& field) { return field.type_id == type->id; }) ||
                        (dependent.function_signature &&
                         (dependent.function_signature->return_type == type->id ||
                          std::ranges::any_of(dependent.function_signature->parameters,
                                              [&](const auto& parameter) { return parameter.type_id == type->id; })));
                    if (references)
                        add_file(dependent.file_id);
                }
            } else {
                add_file(entity_id);
            }
        }
        for (const auto& file : tree.at("files").array()) {
            const auto kind = file.at("kind").string();
            const auto relative_path = file.at("relativePath").string();
            const bool affected_function =
                file.at("entityId").string() == entity_id && (kind == "function-source" || kind == "function-header");
            if ((kind == "type-header" && affected_paths.contains(relative_path)) || affected_function) {
                changed.emplace_back(relative_path);
                invalidated.emplace_back(relative_path);
            }
        }
        auto result = object({{"entityId", entity_id},
                              {"changedFiles", std::move(changed)},
                              {"removedFiles", tree.at("removedFiles")},
                              {"invalidatedFiles", std::move(invalidated)},
                              {"sourceVersion", static_cast<std::int64_t>(tree.at("sourceVersion").integer())},
                              {"revision", static_cast<std::int64_t>(revision)}});
        if (facade_) {
            if (const auto type = facade_->query()->data_type(entity_id))
                result.object().emplace("type", type_detail(*type));
            for (const auto& file : facade_->query()->data_type_files()) {
                if (file.id != entity_id)
                    continue;
                result.object().emplace("fileBinding", type_file_value(file));
                break;
            }
        }
        return result;
    }

    /// Moves ordered type members to one file while removing duplicate ownership from previous bindings.
    [[nodiscard]] std::uint64_t rebind_type_file_members(std::string_view file_id,
                                                         const std::vector<std::string>& type_ids) {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        auto latest_revision = facade_->query()->current_revision().value;
        for (auto binding : facade_->query()->data_type_files()) {
            if (binding.id == file_id)
                continue;
            const auto original_size = binding.type_ids.size();
            std::erase_if(binding.type_ids,
                          [&](const auto& type_id) { return std::ranges::find(type_ids, type_id) != type_ids.end(); });
            if (binding.type_ids.size() == original_size)
                continue;
            if (binding.type_ids.empty()) {
                const auto removed = facade_->remove_data_type_file(binding.id);
                if (!removed)
                    throw RpcError{-32001, removed.error().message};
                latest_revision = removed->value;
            } else {
                const auto updated = facade_->upsert_data_type_file(std::move(binding));
                if (!updated)
                    throw RpcError{-32001, updated.error().message};
                latest_revision = updated->value;
            }
        }
        for (const auto& type_id : type_ids) {
            const auto type = facade_->query()->data_type(type_id);
            if (!type || type->file_id == file_id)
                continue;
            auto moved = *type;
            moved.file_id = std::string(file_id);
            const auto updated = facade_->upsert_data_type(std::move(moved));
            if (!updated)
                throw RpcError{-32001, updated.error().message};
            latest_revision = updated->value;
        }
        return latest_revision;
    }

    /// Creates a new type and an optional generated-file binding.
    [[nodiscard]] JsonValue type_create(const JsonValue& params) {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        auto type = parse_type_descriptor(params);
        if (type.id.empty())
            type.id = "type." + type.name + "." + std::to_string(++marker_sequence_);
        if (facade_->query()->data_type(type.id))
            throw RpcError{-32602, "Data type ID already exists: " + type.id};
        if (type.file_id.empty()) {
            type.file_id = "type-file." + type.id;
        }
        auto files = facade_->query()->data_type_files();
        auto file = std::ranges::find_if(files, [&](const auto& candidate) { return candidate.id == type.file_id; });
        core::DataTypeFileBinding binding;
        if (file == files.end()) {
            const auto* relative = params.find("relativePath");
            const auto relative_path = validated_type_path(
                relative != nullptr && relative->is_string() ? relative->string() : "types/" + type.name + ".h");
            binding = core::DataTypeFileBinding{type.file_id, relative_path, {type.id}, true};
        } else {
            binding = *file;
            if (std::ranges::find(binding.type_ids, type.id) == binding.type_ids.end())
                binding.type_ids.push_back(type.id);
        }
        const auto revision = facade_->upsert_data_type_with_file(type, std::move(binding));
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        return type_mutation_result(type.id, revision->value);
    }

    /// Updates a type and target binding, then removes its emptied previous header.
    [[nodiscard]] JsonValue type_update(const JsonValue& params) {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "typeId");
        const auto existing = facade_->query()->data_type(id);
        if (!existing)
            throw RpcError{-32602, "Unknown data type: " + id};
        if (const auto expected = expected_revision(params); expected && expected->value != existing->revision)
            throw RpcError{-32602, "Stale data type revision for " + id};
        auto type = parse_type_descriptor(params, *existing);
        type.id = id;
        const auto previous_file_id = existing->file_id;
        const auto* requested_file_id = params.find("fileId");
        const auto* requested_path = params.find("relativePath");
        std::optional<core::DataTypeFileBinding> target_binding;
        bool target_binding_changed = false;
        std::string original_target_path;
        if (requested_file_id != nullptr) {
            if (!requested_file_id->is_string())
                throw RpcError{-32602, "fileId must be a string"};
        } else if (requested_path != nullptr) {
            if (!requested_path->is_string())
                throw RpcError{-32602, "relativePath must be a string"};
            const auto path = validated_type_path(requested_path->string());
            const auto bindings = facade_->query()->data_type_files();
            const auto matching =
                std::ranges::find(bindings, path, [](const auto& file) { return file.relative_path; });
            if (matching != bindings.end()) {
                type.file_id = matching->id;
                target_binding = *matching;
            } else {
                std::string generated_id;
                do {
                    generated_id = "type-file." + id + "." + std::to_string(++marker_sequence_);
                } while (std::ranges::any_of(bindings, [&](const auto& file) { return file.id == generated_id; }));
                type.file_id = generated_id;
                target_binding = core::DataTypeFileBinding{generated_id, path, {id}, true};
                target_binding_changed = true;
            }
        }
        const auto new_file_id = type.file_id;
        if (!new_file_id.empty() && !target_binding) {
            const auto bindings = facade_->query()->data_type_files();
            const auto target = std::ranges::find(bindings, new_file_id, [](const auto& file) { return file.id; });
            if (target == bindings.end())
                throw RpcError{-32602, "Unknown target type file: " + new_file_id};
            target_binding = *target;
            original_target_path = target->relative_path;
        }
        if (requested_path != nullptr && requested_file_id != nullptr) {
            if (!requested_path->is_string())
                throw RpcError{-32602, "relativePath must be a string"};
            if (!target_binding)
                throw RpcError{-32602, "relativePath requires a generated type file"};
            target_binding->relative_path = validated_type_path(requested_path->string());
            target_binding_changed = target_binding_changed || target_binding->relative_path != original_target_path;
        }
        if (target_binding) {
            if (std::ranges::find(target_binding->type_ids, id) == target_binding->type_ids.end()) {
                target_binding->type_ids.push_back(id);
                target_binding_changed = true;
            }
        }
        const auto revision = target_binding_changed ? facade_->upsert_data_type_with_file(type, target_binding)
                                                     : facade_->upsert_data_type(type);
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        auto latest_revision = revision->value;
        if (previous_file_id != new_file_id) {
            auto bindings = facade_->query()->data_type_files();
            for (auto& binding : bindings) {
                const auto old_member = std::ranges::find(binding.type_ids, id);
                if (binding.id == previous_file_id && old_member != binding.type_ids.end()) {
                    binding.type_ids.erase(old_member);
                    const auto file_revision = facade_->upsert_data_type_file(std::move(binding));
                    if (!file_revision)
                        throw RpcError{-32001, file_revision.error().message};
                    latest_revision = file_revision->value;
                } else if (binding.id == new_file_id && old_member == binding.type_ids.end()) {
                    binding.type_ids.push_back(id);
                    const auto file_revision = facade_->upsert_data_type_file(std::move(binding));
                    if (!file_revision)
                        throw RpcError{-32001, file_revision.error().message};
                    latest_revision = file_revision->value;
                }
            }
            for (const auto& binding : facade_->query()->data_type_files()) {
                if (binding.id != previous_file_id || !binding.type_ids.empty())
                    continue;
                const auto file_revision = facade_->remove_data_type_file(binding.id);
                if (!file_revision)
                    throw RpcError{-32001, file_revision.error().message};
                latest_revision = file_revision->value;
            }
        }
        return type_mutation_result(id, latest_revision);
    }

    /// Removes one type after rejecting projected dependents.
    [[nodiscard]] JsonValue type_delete(const JsonValue& params) {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "typeId");
        if (!facade_->query()->data_type(id))
            throw RpcError{-32602, "Unknown data type: " + id};
        if (const auto expected = expected_revision(params);
            expected && expected->value != facade_->query()->data_type(id)->revision)
            throw RpcError{-32602, "Stale data type revision for " + id};
        for (const auto& type : facade_->query()->data_types())
            if (type.id != id &&
                (type.element_type == id ||
                 std::ranges::any_of(type.fields, [&](const auto& field) { return field.type_id == id; }) ||
                 (type.function_signature &&
                  (type.function_signature->return_type == id ||
                   std::ranges::any_of(type.function_signature->parameters,
                                       [&](const auto& parameter) { return parameter.type_id == id; })))))
                throw RpcError{-32602, "Data type has dependents: " + type.id};
        const auto revision = facade_->remove_data_type(id);
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        auto latest_revision = revision->value;
        for (auto file : facade_->query()->data_type_files()) {
            const auto iterator = std::ranges::find(file.type_ids, id);
            if (iterator == file.type_ids.end())
                continue;
            file.type_ids.erase(iterator);
            const auto file_revision = facade_->upsert_data_type_file(std::move(file));
            if (!file_revision)
                throw RpcError{-32001, file_revision.error().message};
            latest_revision = file_revision->value;
        }
        return type_mutation_result(id, latest_revision);
    }

    /// Returns all generated type-file bindings from the canonical projection.
    [[nodiscard]] JsonValue type_file_list(const JsonValue& params) const {
        JsonValue::Array result;
        if (!facade_)
            return result;
        const auto* requested = params.find("fileId");
        if (requested != nullptr && !requested->is_string())
            throw RpcError{-32602, "fileId must be a string"};
        for (const auto& file : facade_->query()->data_type_files()) {
            if (requested != nullptr && file.id != requested->string())
                continue;
            result.push_back(type_file_value(file));
        }
        return result;
    }

    /// Creates one generated type header binding.
    [[nodiscard]] JsonValue type_file_create(const JsonValue& params) {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto& value = params.find("file") != nullptr ? *params.find("file") : params;
        const auto path = validated_type_path(descriptor_string(value, "relativePath"));
        JsonValue::Array ids;
        if (const auto* members = value.find("typeIds"); members != nullptr) {
            if (!members->is_array())
                throw RpcError{-32602, "file.typeIds must be an array"};
            ids = members->array();
        }
        core::DataTypeFileBinding file{
            descriptor_string(value, "fileId",
                              descriptor_string(value, "id", "type-file." + std::to_string(++marker_sequence_))),
            path,
            {},
            true};
        for (const auto& id : ids) {
            if (!id.is_string() || !facade_->query()->data_type(id.string()))
                throw RpcError{-32602, "Type file references an unknown type"};
            file.type_ids.push_back(id.string());
        }
        const auto file_id = file.id;
        const auto revision = facade_->upsert_data_type_file(std::move(file));
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        const auto bindings = facade_->query()->data_type_files();
        const auto saved =
            std::ranges::find_if(bindings, [&](const auto& candidate) { return candidate.id == file_id; });
        if (saved == bindings.end())
            throw RpcError{-32001, "Created type file was not projected: " + file_id};
        const auto latest_revision = rebind_type_file_members(file_id, saved->type_ids);
        return type_mutation_result(file_id, latest_revision);
    }

    /// Replaces one generated type-file binding and its ordered members.
    [[nodiscard]] JsonValue type_file_update(const JsonValue& params) {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto& value = params.find("file") != nullptr ? *params.find("file") : params;
        const auto id = descriptor_string(value, "fileId", descriptor_string(value, "id"));
        if (id.empty())
            throw RpcError{-32602, "Type file ID is required"};
        const auto files = facade_->query()->data_type_files();
        auto existing = std::ranges::find_if(files, [&](const auto& file) { return file.id == id; });
        if (existing == files.end())
            throw RpcError{-32602, "Unknown type file: " + id};
        if (const auto expected = expected_revision(params); expected && expected->value != existing->revision)
            throw RpcError{-32602, "Stale type file revision for " + id};
        core::DataTypeFileBinding file = *existing;
        file.relative_path = validated_type_path(descriptor_string(value, "relativePath", file.relative_path));
        if (const auto* members = value.find("typeIds"); members != nullptr) {
            if (!members->is_array())
                throw RpcError{-32602, "file.typeIds must be an array"};
            file.type_ids.clear();
            for (const auto& member : members->array()) {
                if (!member.is_string() || !facade_->query()->data_type(member.string()))
                    throw RpcError{-32602, "Type file references an unknown type"};
                file.type_ids.push_back(member.string());
            }
        }
        const auto revision = facade_->upsert_data_type_file(file);
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        const auto latest_revision = rebind_type_file_members(id, file.type_ids);
        return type_mutation_result(id, latest_revision);
    }

    /// Deletes an empty generated type-file binding.
    [[nodiscard]] JsonValue type_file_delete(const JsonValue& params) {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "fileId");
        const auto files = facade_->query()->data_type_files();
        const auto iterator = std::ranges::find_if(files, [&](const auto& file) { return file.id == id; });
        if (iterator == files.end())
            throw RpcError{-32602, "Unknown type file: " + id};
        if (const auto expected = expected_revision(params); expected && expected->value != iterator->revision)
            throw RpcError{-32602, "Stale type file revision for " + id};
        auto latest_revision = facade_->query()->current_revision();
        if (!iterator->type_ids.empty()) {
            const auto* reassignment = params.find("reassignFileId");
            if (reassignment == nullptr || !reassignment->is_string() || reassignment->string().empty())
                throw RpcError{-32602, "Non-empty type file requires reassignFileId before deletion"};
            const auto target_id = reassignment->string();
            const auto target_iterator =
                std::ranges::find_if(files, [&](const auto& file) { return file.id == target_id; });
            if (target_iterator == files.end() || target_id == id)
                throw RpcError{-32602, "Unknown reassignment type file: " + target_id};
            auto target = *target_iterator;
            for (const auto& type_id : iterator->type_ids) {
                if (std::ranges::find(target.type_ids, type_id) == target.type_ids.end())
                    target.type_ids.push_back(type_id);
                if (const auto type = facade_->query()->data_type(type_id)) {
                    auto moved = *type;
                    moved.file_id = target_id;
                    const auto type_revision = facade_->upsert_data_type(std::move(moved));
                    if (!type_revision)
                        throw RpcError{-32001, type_revision.error().message};
                    latest_revision = *type_revision;
                }
            }
            const auto target_revision = facade_->upsert_data_type_file(std::move(target));
            if (!target_revision)
                throw RpcError{-32001, target_revision.error().message};
            latest_revision = *target_revision;
        }
        const auto revision = facade_->remove_data_type_file(id);
        if (!revision)
            throw RpcError{-32001, revision.error().message};
        latest_revision = *revision;
        return type_mutation_result(id, latest_revision.value);
    }

    /// Computes projected type/function/file impact before an edit is committed.
    [[nodiscard]] JsonValue type_impact(const JsonValue& params) const {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        const auto id = required_string(params, "typeId");
        if (!facade_->query()->data_type(id))
            throw RpcError{-32602, "Unknown data type: " + id};
        JsonValue::Array types;
        JsonValue::Array functions;
        JsonValue::Array files;
        JsonValue::Array affected_paths;
        JsonValue::Array references;
        for (const auto& type : facade_->query()->data_types()) {
            if (type.id == id || type.element_type == id ||
                std::ranges::any_of(type.fields, [&](const auto& field) { return field.type_id == id; }) ||
                (type.function_signature &&
                 (type.function_signature->return_type == id ||
                  std::ranges::any_of(type.function_signature->parameters,
                                      [&](const auto& parameter) { return parameter.type_id == id; }))))
                types.emplace_back(type.id);
        }
        for (const auto& binding : facade_->query()->data_type_files()) {
            if (std::ranges::find(binding.type_ids, id) != binding.type_ids.end() ||
                std::ranges::any_of(types, [&](const auto& affected) {
                    return std::ranges::find(binding.type_ids, affected.string()) != binding.type_ids.end();
                })) {
                files.emplace_back(binding.id);
                affected_paths.emplace_back(binding.relative_path);
            }
        }
        for (const auto& function : facade_->query()->functions()) {
            if (function.signature && (function.signature->return_type.value() == id ||
                                       std::ranges::any_of(function.signature->parameters, [&](const auto& parameter) {
                                           return parameter.type.value() == id;
                                       })))
                functions.emplace_back(function.key.entity.value());
        }
        return object({{"typeId", id},
                       {"affectedTypeIds", std::move(types)},
                       {"affectedFunctionIds", std::move(functions)},
                       {"affectedFileIds", std::move(files)},
                       {"affectedFiles", std::move(affected_paths)},
                       {"references", std::move(references)}});
    }

    /// Returns recent-first entity matches, including category defaults for an empty query.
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
        const auto query_view = facade_ ? facade_->query() : std::shared_ptr<const core::contracts::IProjectQuery>{};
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
                           {"file", (std::filesystem::path(descriptor_.rootPath) / "recode" /
                                     std::filesystem::path(relative_path))
                                        .generic_string()},
                           {"line", line},
                           {"column", column}});
        };
        const auto source_navigation = [&](std::string_view relative_path, std::string_view entity_id,
                                           std::string_view entity_type) {
            const auto absolute_path =
                (std::filesystem::path(descriptor_.rootPath) / "recode" / relative_path).generic_string();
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
        for (const auto& function : functions_) {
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
                                            {"imageId", image_id_},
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
                add_result(object(
                    {{"id", symbol.id.value()},
                     {"kind", "functions"},
                     {"entityKind", "functions"},
                     {"category", imported ? "import" : "export"},
                     {"name", symbol.name},
                     {"detail", imported ? "external symbol" : "exported symbol"},
                     {"lastModified", static_cast<std::int64_t>(entity_last_modified(symbol.id.value()))},
                     {"navigation",
                      object({{"kind", "listing"}, {"imageId", image_id_}, {"address", address_string(address)}})}}));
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
                                                       {"imageId", image_id_},
                                                       {"address", address_string(*symbol.address)}})}}));
                }
            }
            if (filter == "all" || filter == "bookmarks") {
                for (const auto& bookmark : bookmarks_) {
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
                                                              {"imageId", image_id_},
                                                              {"address", bookmark.at("address")}})}}));
                }
            }
            if (filter == "all" || filter == "breakpoints") {
                for (const auto& breakpoint : breakpoints_) {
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
                                                              {"imageId", image_id_},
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
                            add_result(object(
                                {{"id", id},
                                 {"kind", "breakpoints"},
                                 {"entityKind", "breakpoints"},
                                 {"name", name},
                                 {"detail", detail},
                                 {"lastModified", std::int64_t{0}},
                                 {"navigation",
                                  object({{"kind", "listing"}, {"imageId", image_id_}, {"address", address}})}}));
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
            const auto iterator =
                std::ranges::find(bookmarks_, id, [](const auto& bookmark) { return bookmark.at("id").string(); });
            if (iterator == bookmarks_.end())
                throw RpcError{-32602, "Unknown bookmark"};
            bookmarks_.erase(iterator);
            return object({{"deletedId", id}});
        }
        if (kind == "breakpoints") {
            const auto iterator = std::ranges::find(
                breakpoints_, id, [](const auto& breakpoint) { return breakpoint.at("id").string(); });
            if (iterator == breakpoints_.end()) {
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
            breakpoints_.erase(iterator);
            synchronize_listing_address(address, false);
            return object({{"deletedId", id}});
        }
        throw RpcError{-32001, "Native analysis entities cannot be deleted through this runtime"};
    }

    /// Returns direct dependency IDs from native basic-block successors.
    [[nodiscard]] JsonValue function_dependencies(const JsonValue& params) const {
        const auto& function = find_function(required_string(params, "functionId"));
        JsonValue::Array dependencies;
        for (const auto& block : function.blocks)
            for (const auto& successor : block.successors)
                dependencies.push_back(successor.value());
        return dependencies;
    }

    /// Returns exact generated source ranges for one stable entity and marks declaration locations.
    [[nodiscard]] JsonValue symbol_references(const JsonValue& params) const {
        const auto symbol_id = required_string(params, "symbolId");
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        // Stable IDs may belong to canonical type children or generated locals, not only indexed code symbols.
        auto known_symbol = std::ranges::any_of(facade_->query()->symbols(),
                                                [&](const auto& symbol) { return symbol.id.value() == symbol_id; });
        const auto data_types = facade_->query()->data_types();
        for (const auto& type : data_types) {
            known_symbol =
                known_symbol || type.id == symbol_id ||
                std::ranges::any_of(type.fields, [&](const auto& field) { return field.id == symbol_id; }) ||
                std::ranges::any_of(type.enum_values, [&](const auto& value) { return value.id == symbol_id; });
            if (type.function_signature)
                for (const auto& parameter : type.function_signature->parameters)
                    known_symbol = known_symbol || parameter.id == symbol_id;
        }
        for (const auto& function : functions_) {
            known_symbol = known_symbol || function.key.entity.value() == symbol_id ||
                           std::ranges::any_of(function.variables,
                                               [&](const auto& variable) { return variable.id.value() == symbol_id; });
            if (function.signature)
                for (std::size_t index = 0; index < function.signature->parameters.size(); ++index)
                    known_symbol = known_symbol ||
                                   function.key.entity.value() + ".parameter." + std::to_string(index) == symbol_id;
        }
        // Address-derived globals are discovered from decompiler markup, not the canonical symbol index.
        if (!known_symbol && generated_global_symbols_.empty())
            generated_global_symbols_ = collect_generated_global_symbols();
        known_symbol =
            known_symbol || global_symbol_names_.contains(symbol_id) || generated_global_symbols_.contains(symbol_id);
        if (!known_symbol)
            throw RpcError{-32602, "Unknown symbol"};

        const auto root = std::filesystem::path(descriptor_.rootPath) / "recode";
        std::map<std::string, std::set<std::string>> type_declarations;
        for (const auto& file : facade_->query()->data_type_files()) {
            const auto path = (root / file.relative_path).generic_string();
            auto& declarations = type_declarations[path];
            for (const auto& type_id : file.type_ids) {
                declarations.insert(type_id);
                const auto type = facade_->query()->data_type(type_id);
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
                    auto referenced_type = facade_->query()->data_type(referenced_type_id);
                    std::set<std::string> visited_type_ids;
                    while (referenced_type &&
                           (referenced_type->kind == core::DataTypeKind::pointer ||
                            referenced_type->kind == core::DataTypeKind::array) &&
                           visited_type_ids.insert(referenced_type->id).second)
                        referenced_type = facade_->query()->data_type(referenced_type->element_type);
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
        for (const auto& file : facade_->query()->data_type_files()) {
            const auto path = (root / file.relative_path).generic_string();
            const auto map = source_map(object({{"documentPath", path}}));
            append_document_references(path, "type-header", map.at("entries").array());
        }
        for (const auto& function : functions_) {
            const auto source_path = (root / function_source_relative_path(function, ".cpp")).generic_string();
            const auto header_path = (root / function_source_relative_path(function, ".h")).generic_string();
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
        if (required_string(params, "imageId") != image_id_)
            throw RpcError{-32602, "Unknown image ID"};
    }

    /// Validates a listing entry/address pair against the indexed rows.
    void validate_entry(std::string_view entry, std::string_view address) const {
        const auto parsed = parse_address(address);
        const auto iterator = std::ranges::find_if(instructions_, [&](const auto& instruction) {
            return "entry." + address_string(instruction.key.address) == entry && instruction.key.address == parsed;
        });
        if (iterator == instructions_.end())
            throw RpcError{-32602, "Listing entry and address do not identify the same instruction"};
    }

    /// Returns whether a marker color is in the public contract.
    [[nodiscard]] static bool valid_color(std::string_view color) {
        return color == "blue" || color == "green" || color == "yellow" || color == "red" || color == "purple";
    }

    /// Lowercases ASCII search text deterministically.
    [[nodiscard]] static std::string lower(std::string value) {
        std::ranges::transform(value, value.begin(),
                               [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        return value;
    }

    /// Returns the first projected instruction address or zero for an empty image.
    [[nodiscard]] std::string first_address() const {
        return listing_rows_.empty() ? "0x0" : address_string(listing_row_address(listing_rows_.front()));
    }

    /// Returns the last projected instruction address or zero for an empty image.
    [[nodiscard]] std::string last_address() const {
        return listing_rows_.empty() ? "0x0" : address_string(listing_row_address(listing_rows_.back()));
    }

    /// Returns the revision visible to generated-source consumers, including
    /// process-local variable renames that have no canonical event yet.
    [[nodiscard]] std::uint64_t source_version() const {
        const auto canonical = facade_ ? facade_->query()->current_revision().value : std::uint64_t{};
        return std::max(canonical, source_revision_);
    }

    /// Stores the frontend project identity without owning project resources.
    struct Descriptor final {
        std::string id;
        std::string name;
        std::string rootPath;
        std::string binaryPath;
        std::string architecture;
        std::string compiler;
        bool analysisComplete{};
    };

    std::shared_ptr<project::RuntimeCore> runtime_;
    DebugSessionRegistry debug_sessions_;
    std::shared_ptr<api::ProjectFacade> facade_;
    Descriptor descriptor_;
    std::vector<core::FunctionSnapshot> functions_;
    std::vector<core::Instruction> instructions_;
    mutable std::map<std::string, JsonValue::Array> instruction_pcode_cache_;
    mutable std::deque<std::string> instruction_pcode_cache_order_;
    std::vector<core::Symbol> symbols_;
    std::vector<ListingRow> listing_rows_;
    std::vector<std::size_t> instruction_positions_;
    std::map<core::Address, std::size_t> function_index_by_entry_;
    std::map<core::Address, std::size_t> instruction_index_by_address_;
    std::vector<std::vector<std::size_t>> function_instruction_indices_;
    JsonValue::Array bookmarks_;
    JsonValue::Array breakpoints_;
    JsonValue settings_{default_settings()};
    std::string image_id_{"no-image"};
    std::uint64_t preferred_image_base_{};
    std::uint64_t listing_version_{};
    std::uint64_t marker_sequence_{};
    std::uint64_t service_timestamp_{};
    std::uint64_t source_revision_{};
    std::string cleanup_error_;
    mutable std::map<std::string, GeneratedFunctionArtifact> source_artifacts_;
    std::map<std::string, std::pair<std::string, std::string>> function_renames_;
    std::map<std::string, std::pair<std::string, std::string>> variable_renames_;
    std::map<std::string, std::pair<std::string, std::string>> global_renames_;
    std::map<std::string, std::string> global_type_overrides_;
    mutable std::map<std::string, std::string> global_symbol_names_;
    mutable std::map<std::string, GeneratedGlobalSymbol> generated_global_symbols_;
    mutable std::map<std::string, std::string> parameter_symbol_names_;
    bool analyzed_{};
    mutable std::mutex mutex_;
};

} // namespace recode::runtime::rpc
