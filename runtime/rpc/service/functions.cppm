// Module purpose: This module implements function metadata and prototype endpoints, CFG and instruction queries,
// decompiler results, and related function operations using borrowed project snapshots.
export module recode.runtime.rpc.service.functions;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.rpc.json;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.protocol.error;
import recode.runtime.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace api = recode::runtime::api;
namespace telemetry = recode::runtime::telemetry;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::service::source::GeneratedFunctionArtifact;

/// Provides function snapshots and narrow DTO, lookup, and address conversion callbacks.
/// Snapshot references and mutable state are borrowed from BackendService and require its request lock to remain held
/// for the lifetime of the per-request service; the project facade keeps shared ownership of the active project.
struct FunctionRpcContext final {
    /// Projected function records owned or indexed by this value.
    const std::vector<core::FunctionSnapshot>& functions;
    /// Decoded instructions that make up the represented function or range.
    const std::vector<core::Instruction>& instructions;
    /// Instruction positions indexed by their program addresses.
    const std::map<core::Address, std::size_t>& instruction_index_by_address;
    /// Identity of the binary image loaded into the project.
    const std::string& image_id;
    /// Version of listing state associated with this snapshot.
    const std::uint64_t& listing_version;
    /// Public API facade through which project operations are invoked.
    std::shared_ptr<api::ProjectFacade> facade;
    /// Callback that resolves a function identity to its immutable snapshot.
    std::function<const core::FunctionSnapshot&(std::string_view)> find_function;
    /// Callback that builds the summary JSON value for a function.
    std::function<JsonValue(const core::FunctionSnapshot&)> function_summary;
    /// Callback that builds the metadata JSON value for a function.
    std::function<JsonValue(const core::FunctionSnapshot&)> function_metadata;
    /// Callback that converts an instruction into its RPC data-transfer object.
    std::function<JsonValue(const core::Instruction&)> instruction_dto;
    /// Callback that parses a client address spelling into the core address type.
    std::function<core::Address(std::string_view)> parse_address;
    /// Callback that formats a core address for RPC output.
    std::function<std::string(const core::Address&)> address_string;
    /// Text representing the project ID in this function RPC context.
    const std::string& project_id;
    /// Name overrides applied to variables in generated function sources.
    std::map<std::string, std::pair<std::string, std::string>>& variable_renames;
    /// Stable symbol names assigned to function parameters.
    std::map<std::string, std::string>& parameter_symbol_names;
    /// Revision from which the generated source was produced.
    std::uint64_t& source_revision;
    /// Callback that returns generated function source and reports whether it was cached.
    std::function<std::string(const core::FunctionSnapshot&, bool&)> generated_source;
    /// Callback that returns the current generated-source version.
    std::function<std::uint64_t()> source_version;
    /// Callback that retrieves the generated high-P-code artifact for a function.
    std::function<const GeneratedFunctionArtifact&(const core::FunctionSnapshot&)> high_pcode_artifact;
    /// Callback that recovers a function signature for generated source.
    std::function<std::optional<core::FunctionSignature>(const core::FunctionSnapshot&, std::string_view)>
        recover_signature;
    /// Callback that refreshes the project software model after a mutation.
    std::function<void()> refresh_model;
    /// Callback that builds the RPC result for a data-type mutation.
    std::function<JsonValue(std::string, std::uint64_t, std::string)> type_mutation_result;
};

/// Owns function search, address, CFG, instruction-range, and dependency RPC endpoints.
class FunctionRpcService final {
public:
    /// Creates an endpoint service over the active function snapshots and DTO callbacks.
    /// @param context RPC context containing the project services needed by this endpoint.
    explicit FunctionRpcService(FunctionRpcContext context) : context_(std::move(context)) {}

    /// Returns function metadata for one stable function ID.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue function_get(const JsonValue& params) const {
        return context_.function_metadata(context_.find_function(required_string(params, "functionId")));
    }

    /// Searches function prototypes and signature types on the backend, returning only a bounded ranked page.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue function_prototype_search(const JsonValue& params) const {
        if (!context_.facade)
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

        for (const auto& function : context_.functions)
            add_match("function", function.key.entity.value(), function.name, {},
                      context_.address_string(function.key.entry));
        std::map<std::string, std::string> type_paths;
        for (const auto& file : context_.facade->query()->data_type_files())
            for (const auto& type_id : file.type_ids)
                type_paths.insert_or_assign(type_id, file.relative_path);
        for (const auto& type : context_.facade->query()->data_types()) {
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

    /// Resolves an address to a containing native function or JSON null.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue function_resolve_address(const JsonValue& params) const {
        if (required_string(params, "imageId") != context_.image_id)
            throw RpcError{-32602, "Unknown image ID"};
        const auto address = context_.parse_address(required_string(params, "address"));
        for (const auto& function : context_.functions)
            if (function.body.contains(address))
                return context_.function_summary(function);
        return JsonValue{};
    }

    /// Returns a CFG DTO from native basic block ownership and successors.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue cfg_get(const JsonValue& params) const {
        const auto& function = context_.find_function(required_string(params, "functionId"));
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
                                     {"start", context_.address_string(start)},
                                     {"end", context_.address_string(end)},
                                     {"instructionCount", static_cast<std::int64_t>(block.instruction_starts.size())},
                                     {"isEntry", block.id.value() == entry_id}}));
            const core::Instruction* terminal_instruction = nullptr;
            if (!block.instruction_starts.empty()) {
                const auto address = core::Address{function.key.entry.space, block.instruction_starts.back()};
                if (const auto found = context_.instruction_index_by_address.find(address);
                    found != context_.instruction_index_by_address.end())
                    terminal_instruction = &context_.instructions[found->second];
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
                       {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Returns a bounded instruction address range.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue instructions_get(const JsonValue& params) const {
        if (required_string(params, "imageId") != context_.image_id)
            throw RpcError{-32602, "Unknown image ID"};
        const auto start = context_.parse_address(required_string(params, "startAddress"));
        const auto end = context_.parse_address(required_string(params, "endAddress"));
        if (start.offset > end.offset)
            throw RpcError{-32602, "startAddress must not exceed endAddress"};
        std::size_t limit = 512U;
        if (const auto* max = params.find("maxInstructions"); max != nullptr) {
            if (!max->is_number() || max->integer() <= 0)
                throw RpcError{-32602, "maxInstructions must be positive"};
            limit = std::min<std::size_t>(static_cast<std::size_t>(max->integer()), 512U);
        }
        JsonValue::Array values;
        for (const auto& instruction : context_.instructions) {
            if (instruction.key.address.space != start.space || instruction.key.address.offset < start.offset ||
                instruction.key.address.offset > end.offset)
                continue;
            values.push_back(context_.instruction_dto(instruction));
            if (values.size() >= limit)
                break;
        }
        return object(
            {{"imageId", context_.image_id},
             {"startAddress", values.empty() ? context_.address_string(start) : values.front().at("address").string()},
             {"endAddress", values.empty() ? context_.address_string(end) : values.back().at("address").string()},
             {"instructions", std::move(values)},
             {"hasMoreBefore", false},
             {"hasMoreAfter", false},
             {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Rejects unsupported destructive instruction mutation rather than lying
    /// about the native projection after deleting only a presentation row.
    [[nodiscard]] JsonValue instruction_delete(
        const JsonValue& /* JSON request payload for the unsupported instruction deletion operation. */) const {
        throw RpcError{-32001, "Instruction deletion is not yet supported by the native event model"};
    }

    /// Validates and durably replaces an ordinary function prototype through the shared core command.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue function_prototype_set(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto function_id = required_string(params, "functionId");
        const auto& function = context_.find_function(function_id);
        const auto* prototype = params.find("prototype");
        if (prototype == nullptr || !prototype->is_object())
            throw RpcError{-32602, "prototype must be an object"};

        core::FunctionSignature signature;
        const auto return_type = required_string(*prototype, "returnTypeId");
        if (!context_.facade->query()->data_type(return_type))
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
            if (!context_.facade->query()->data_type(type_id))
                throw RpcError{-32602, "Function prototype references an unknown parameter type: " + type_id};
            core::FunctionParameter parameter{name,  core::DataTypeId{type_id},
                                              {},    static_cast<std::uint32_t>(index),
                                              false, descriptor_string(value, "comment")};
            parameter.id = id;
            signature.parameters.push_back(std::move(parameter));
        }
        auto previous_signature = function.signature;
        if (!previous_signature && context_.facade) {
            const auto decompiled = context_.facade->decompile(function.key).get();
            if (decompiled && !decompiled->c_source.empty())
                previous_signature = context_.recover_signature(function, decompiled->c_source);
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
            core::CommandId{"rpc-set-function-prototype-" + function_id + "-" +
                            std::to_string(context_.source_version())},
            core::ProjectId{context_.project_id},
            core::CorrelationId{"rpc-set-function-prototype-correlation-" + function_id},
            std::nullopt,
            context_.facade->query()->current_revision(),
            core::contracts::ExecutionMode::inline_mode,
            core::contracts::WorkPriority::interactive,
            core::contracts::AssignFunctionSignature{function.key, std::move(signature)}};
        const auto committed = context_.facade->execute(request);
        if (!committed)
            throw RpcError{-32602, committed.error().message};
        if (committed->status != core::contracts::CommandStatus::completed)
            throw RpcError{-32001, "Function prototype assignment did not complete"};
        // A complete prototype replaces every parameter name, so discard stale process-local parameter overlays.
        const auto parameter_prefix = function_id + ".parameter.";
        std::erase_if(context_.variable_renames,
                      [&](const auto& rename) { return rename.first.starts_with(parameter_prefix); });
        std::erase_if(context_.parameter_symbol_names,
                      [&](const auto& parameter) { return parameter.first.starts_with(parameter_prefix); });
        context_.refresh_model();
        ++context_.source_revision;
        const auto revision = committed->committed_revision.value_or(core::Revision{context_.source_version()});
        return context_.type_mutation_result(function_id, revision.value, {});
    }

    /// Returns generated C for a function and records lookup duration, source revision, and cache outcome.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue decompiler_get(const JsonValue& params) const {
        telemetry::Span span{"decompiler.artifact.get", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompiler"};
        bool cache_hit{};
        try {
            const auto function_id = required_string(params, "functionId");
            span.attribute("recode.function.id", function_id);
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};
            const auto& function = context_.find_function(function_id);
            span.attribute("recode.function.address", static_cast<std::int64_t>(function.key.entry.offset));

            const auto& artifact = context_.generated_source(function, cache_hit);
            span.attribute("recode.decompiler.source_artifact.cache_hit", cache_hit);
            span.attribute("recode.decompiler.source_artifact.cache_outcome", cache_hit ? "hit" : "generated");
            span.attribute("recode.source.version", static_cast<std::int64_t>(context_.source_version()));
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
                    telemetry::Field{"recode.source.version", static_cast<std::int64_t>(context_.source_version())},
                    telemetry::Field{"recode.result", std::string{cache_outcome}}});
            return object({{"functionId", function.key.entity.value()},
                           {"language", "c"},
                           {"source", artifact},
                           {"version", static_cast<std::int64_t>(context_.source_version())}});
        } catch (...) {
            span.fail("Function source artifact retrieval failed");
            throw;
        }
    }

    /// Returns the requested Full SSA or backend-simplified graph with bounded mode and result telemetry.
    /// @param params JSON-RPC parameter object supplied by the caller.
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

            const auto& function = context_.find_function(function_id);
            const auto& artifact = context_.high_pcode_artifact(function);
            auto graph = object({
                {"functionId", function.key.entity.value()},
                {"version", static_cast<std::int64_t>(context_.source_version())},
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

private:
    /// Project callbacks and services used by function-related RPC methods.
    FunctionRpcContext context_;

    /// Reads a required non-empty string from function endpoint parameters.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string required_string(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_string() || member->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return member->string();
    }

    /// Reads an optional string member and preserves the established editable-descriptor diagnostic.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    /// @param fallback Fallback value used when the preferred value is unavailable.
    [[nodiscard]] static std::string descriptor_string(const JsonValue& value, std::string_view key,
                                                       std::string fallback = {}) {
        const auto* member = value.find(key);
        if (member == nullptr)
            return fallback;
        if (!member->is_string())
            throw RpcError{-32602, "Type field must be a string: " + std::string(key)};
        return member->string();
    }
};

} // namespace recode::runtime::rpc::service
