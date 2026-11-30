// Module purpose: This module implements the standalone native decompiler pipeline over ReCode providers. It validates
// decoded p-code, drives Ghidra-compatible flow/SSA/actions, and captures immutable graph and source provenance before
// native state is released.
module;

#include <pugixml.hpp>
#include <nlohmann/json.hpp>

module decompiler;
import std;
import recode.observability.telemetry;
import recode.decompiler;
import recode.decompiler.paramid;
import recode.decompiler.signature;
import sleigh_runtime;

// Provider frontend provenance: this adapter invokes the ported Ghidra engine
// under this project's explicit provider boundary; analysis algorithms remain in the
// source files mapped by services/decompiler/CMakeLists.txt.

namespace recode::decompiler {
namespace telemetry = recode::observability::telemetry;
namespace detail {

/// Identifies the versioned JSON envelope used to persist a portable High-Pcode graph snapshot.
inline constexpr std::string_view high_pcode_cache_json_schema{"recode.decompiler.high_pcode_cache"};
/// Advances when serialized cache identity or snapshot fields change incompatibly.
inline constexpr std::uint32_t high_pcode_cache_json_version{4};
/// Identifies the pointer-free function graph layout independently from the outer JSON envelope.
inline constexpr std::uint32_t high_pcode_cache_graph_version{8};
/// Bounds JSON parsing before nlohmann allocates a potentially untrusted cache document.
inline constexpr std::size_t high_pcode_cache_json_max_bytes{64U * 1024U * 1024U};

/// Describes the process-wide cooperative budget used by native action pipelines.
struct NativeActionBudgetConfig final {
    /// Deadline duration applied to each native action pipeline.
    std::chrono::milliseconds timeout{120'000};
    /// Configuration origin attached to the pipeline span.
    std::string_view source{"default"};
};

/// Reads the optional action budget once so ordinary function requests pay no environment parsing cost.
[[nodiscard]] static const NativeActionBudgetConfig& native_action_budget_config() noexcept {
    static const NativeActionBudgetConfig config = [] {
        constexpr std::uint64_t default_timeout_ms{120'000};
        constexpr std::uint64_t minimum_timeout_ms{1'000};
        constexpr std::uint64_t maximum_timeout_ms{600'000};
        const char* const configured = std::getenv("RECODE_DECOMPILER_ACTION_TIMEOUT_MS");
        if (configured == nullptr)
            return NativeActionBudgetConfig{};

        const std::string_view value{configured};
        std::uint64_t timeout_ms{};
        const char* const end = value.data() + value.size();
        const auto parsed = std::from_chars(value.data(), end, timeout_ms, 10);
        if (value.empty() || parsed.ec != std::errc{} || parsed.ptr != end || timeout_ms < minimum_timeout_ms ||
            timeout_ms > maximum_timeout_ms) {
            return NativeActionBudgetConfig{std::chrono::milliseconds{default_timeout_ms}, "invalid_fallback"};
        }
        return NativeActionBudgetConfig{
            std::chrono::milliseconds{static_cast<std::chrono::milliseconds::rep>(timeout_ms)},
            "process_environment"};
    }();
    return config;
}

/// Holds validated cache identity and graph values while native graph objects are rebuilt.
struct HighPcodeCacheJsonPayload final {
    /// Function identity and flow bounds required to match one currently retained cache.
    FunctionDescription function;
    /// Fingerprint of the named architecture spaces, registers, and ABI facts required to rebuild the graph.
    std::string architecture_fingerprint;
    /// Portable graph records containing local IDs and stable names instead of native object addresses.
    nlohmann::json portable_graph;
    /// Digest of the canonical portable graph JSON, used to detect accidental cache corruption.
    std::string portable_graph_digest;
    /// Original provider prototype, retained so a later source-type update can be checked against its ABI.
    PrototypeDescription root_prototype;
};

/// Parses an unsigned address encoded as decimal text so JSON consumers do not lose 64-bit precision.
/// @param value JSON value that must contain a non-empty decimal string.
/// @param field_path Stable field path included in a bounded caller-facing validation error.
/// @return Parsed unsigned 64-bit address.
/// @throws std::invalid_argument if the value is not a complete unsigned decimal representation.
[[nodiscard]] static std::uint64_t parse_json_address(const nlohmann::json& value, std::string_view field_path) {
    if (!value.is_string())
        throw std::invalid_argument("High-Pcode cache JSON field " + std::string{field_path} +
                                    " must be an unsigned decimal string");
    const std::string encoded = value.get<std::string>();
    std::uint64_t address{};
    const char* const begin = encoded.data();
    const char* const end = begin + encoded.size();
    const auto parsed = std::from_chars(begin, end, address, 10);
    if (encoded.empty() || parsed.ec != std::errc{} || parsed.ptr != end)
        throw std::invalid_argument("High-Pcode cache JSON field " + std::string{field_path} +
                                    " is not a valid unsigned decimal address");
    return address;
}

/// Encodes storage facts with decimal offsets so JSON implementations preserve the full native address width.
/// @param storage Provider storage location with a named address space.
/// @return Stable JSON object containing a space name, decimal offset, and byte size.
[[nodiscard]] static nlohmann::json encode_storage(const Storage& storage) {
    return nlohmann::json{{"space", storage.space.name()}, {"offset", std::to_string(storage.offset)},
                          {"size", storage.size}};
}

/// Parses one optional provider storage description from the versioned cache envelope.
/// @param value JSON null or an object produced by `encode_storage`.
/// @param field_path Stable field path used in bounded validation errors.
/// @return Parsed storage location, or no value when the JSON field is null.
/// @throws std::invalid_argument when the object is incomplete or has invalid dimensions.
[[nodiscard]] static std::optional<Storage> parse_optional_storage(const nlohmann::json& value,
                                                                   std::string_view field_path) {
    if (value.is_null())
        return std::nullopt;
    if (!value.is_object())
        throw std::invalid_argument("High-Pcode cache JSON field " + std::string{field_path} + " must be an object or null");
    const std::string space_name = value.at("space").get<std::string>();
    const std::uint64_t offset = parse_json_address(value.at("offset"), std::string{field_path} + ".offset");
    const std::uint32_t size = value.at("size").get<std::uint32_t>();
    if (space_name.empty() || size == 0U)
        throw std::invalid_argument("High-Pcode cache JSON field " + std::string{field_path} + " has invalid storage");
    return Storage{space_name, offset, size};
}

/// Encodes every provider prototype fact that affects the original graph's ABI contract.
/// @param prototype Original provider prototype associated with the cached root function.
/// @return Pointer-free JSON description including ordered parameter pieces and calling-convention behavior.
[[nodiscard]] static nlohmann::json encode_provider_prototype(const PrototypeDescription& prototype) {
    const auto encode_storage_sequence = [](const std::vector<Storage>& values) {
        nlohmann::json encoded = nlohmann::json::array();
        for (const Storage& value : values)
            encoded.push_back(encode_storage(value));
        return encoded;
    };
    nlohmann::json parameters = nlohmann::json::array();
    for (const PrototypeParameterDescription& parameter : prototype.parameters) {
        parameters.push_back(nlohmann::json{{"name", parameter.name}, {"type", parameter.type_name},
                                            {"storage", parameter.storage ? encode_storage(*parameter.storage)
                                                                           : nlohmann::json{}},
                                            {"storagePieces", encode_storage_sequence(parameter.storage_pieces)},
                                            {"indirectStorage", parameter.indirect_storage},
                                            {"thisPointer", parameter.this_pointer}});
    }
    return nlohmann::json{
        {"callingConvention", prototype.calling_convention},
        {"returnType", prototype.return_type},
        {"returnStorage", prototype.return_storage ? encode_storage(*prototype.return_storage) : nlohmann::json{}},
        {"returnStoragePieces", encode_storage_sequence(prototype.return_storage_pieces)},
        {"parameters", std::move(parameters)},
        {"inferInputs", prototype.infer_inputs},
        {"noReturn", prototype.no_return},
        {"inline", prototype.inline_function},
        {"variadic", prototype.variadic},
        {"callFixup", prototype.call_fixup ? nlohmann::json{*prototype.call_fixup} : nlohmann::json{}},
        {"hiddenReturnStorage", prototype.hidden_return_storage ? encode_storage(*prototype.hidden_return_storage)
                                                                  : nlohmann::json{}}};
}

/// Parses an original root prototype without consulting pointers or process-local prototype objects.
/// @param value JSON object produced by `encode_provider_prototype`.
/// @return Provider prototype used to rebuild the original native function signature.
/// @throws std::invalid_argument when fields, storage, or parameter counts are malformed.
[[nodiscard]] static PrototypeDescription parse_provider_prototype(const nlohmann::json& value) {
    if (!value.is_object())
        throw std::invalid_argument("High-Pcode cache JSON rootPrototype field must be an object");
    PrototypeDescription prototype;
    prototype.calling_convention = value.at("callingConvention").get<std::string>();
    prototype.return_type = value.at("returnType").get<std::string>();
    prototype.return_storage = parse_optional_storage(value.at("returnStorage"), "rootPrototype.returnStorage");
    prototype.hidden_return_storage =
        parse_optional_storage(value.at("hiddenReturnStorage"), "rootPrototype.hiddenReturnStorage");
    prototype.no_return = value.at("noReturn").get<bool>();
    if (const auto infer_inputs = value.find("inferInputs"); infer_inputs != value.end())
        prototype.infer_inputs = infer_inputs->get<bool>();
    prototype.inline_function = value.at("inline").get<bool>();
    prototype.variadic = value.at("variadic").get<bool>();
    const nlohmann::json& call_fixup = value.at("callFixup");
    if (!call_fixup.is_null())
        prototype.call_fixup = call_fixup.get<std::string>();
    const auto parse_storage_sequence = [](const nlohmann::json& encoded, std::string_view field_path) {
        if (!encoded.is_array() || encoded.size() > 4096U)
            throw std::invalid_argument("High-Pcode cache JSON field " + std::string{field_path} +
                                        " must be a bounded storage array");
        std::vector<Storage> result;
        result.reserve(encoded.size());
        for (std::size_t index = 0; index < encoded.size(); ++index) {
            const std::optional<Storage> storage =
                parse_optional_storage(encoded[index], std::string{field_path} + "[" + std::to_string(index) + "]");
            if (!storage)
                throw std::invalid_argument("High-Pcode cache JSON storage-piece arrays cannot contain null");
            result.push_back(*storage);
        }
        return result;
    };
    prototype.return_storage_pieces = parse_storage_sequence(value.at("returnStoragePieces"),
                                                             "rootPrototype.returnStoragePieces");
    const nlohmann::json& parameters = value.at("parameters");
    if (!parameters.is_array() || parameters.size() > 4096U)
        throw std::invalid_argument("High-Pcode cache JSON rootPrototype.parameters must be a bounded array");
    prototype.parameters.reserve(parameters.size());
    for (std::size_t index = 0; index < parameters.size(); ++index) {
        const nlohmann::json& item = parameters[index];
        if (!item.is_object())
            throw std::invalid_argument("High-Pcode cache JSON root prototype parameter must be an object");
        PrototypeParameterDescription parameter;
        parameter.name = item.at("name").get<std::string>();
        parameter.type_name = item.at("type").get<std::string>();
        const std::string path = "rootPrototype.parameters[" + std::to_string(index) + "]";
        parameter.storage = parse_optional_storage(item.at("storage"), path + ".storage");
        parameter.storage_pieces = parse_storage_sequence(item.at("storagePieces"), path + ".storagePieces");
        parameter.indirect_storage = item.at("indirectStorage").get<bool>();
        parameter.this_pointer = item.value("thisPointer", false);
        if (parameter.name.empty() || parameter.type_name.empty())
            throw std::invalid_argument("High-Pcode cache JSON root prototype parameter has an empty name or type");
        prototype.parameters.push_back(std::move(parameter));
    }
    if (prototype.calling_convention.empty() || prototype.return_type.empty())
        throw std::invalid_argument("High-Pcode cache JSON root prototype has an empty convention or return type");
    return prototype;
}

/// Computes a stable fingerprint for architecture facts that give meaning to addresses and opcodes.
/// @param description Public architecture description used to initialize the native engine.
/// @return SHA-256 digest of canonical architecture metadata; no native address-space pointers are included.
[[nodiscard]] static std::string high_pcode_architecture_fingerprint(const ArchitectureDescription& description) {
    nlohmann::json spaces = nlohmann::json::array();
    for (const SpaceDescription& space : description.spaces) {
        spaces.push_back(nlohmann::json{{"name", space.name}, {"addressSize", space.address_size},
                                       {"wordSize", space.word_size}, {"bigEndian", space.big_endian},
                                       {"index", space.index}, {"delay", space.delay},
                                       {"physical", space.physical}, {"overlayBase", space.overlay_base}});
    }
    nlohmann::json registers = nlohmann::json::array();
    for (const RegisterDescription& reg : description.registers) {
        registers.push_back(nlohmann::json{{"name", reg.name}, {"storage", encode_storage(reg.location)}});
    }
    const nlohmann::json architecture{{"name", description.name},
                                      {"codeSpace", description.code_space},
                                      {"dataSpace", description.data_space},
                                      {"stackRegister", description.stack_register},
                                      {"callingConvention", description.calling_convention},
                                      {"defaultCallingConvention", description.default_calling_convention},
                                      {"pointerSize", description.pointer_size},
                                      {"wcharSize", description.wchar_size},
                                      {"spaces", std::move(spaces)},
                                      {"registers", std::move(registers)}};
    return recode::core::sha256_digest_hex(architecture.dump());
}

/// Encodes one native Address as its architecture-owned space name and full-precision offset.
/// @param address Address in the graph, which must have a valid address space.
/// @return Pointer-free address object for the portable cache format.
/// @throws std::invalid_argument when a graph record has no valid address.
[[nodiscard]] static nlohmann::json encode_graph_address(const ghidra::Address& address) {
    if (address.isInvalid() || address.getSpace() == nullptr)
        throw std::invalid_argument("Portable High-Pcode graph contains an invalid address");
    return nlohmann::json{{"space", address.getSpace()->getName()}, {"offset", std::to_string(address.getOffset())}};
}

/// Rebuilds a native Address only after resolving the named space in the importing Architecture.
/// @param value JSON address object containing a space name and decimal offset.
/// @param architecture Fresh native Architecture that owns the target address spaces.
/// @param field_path Stable field path used in bounded validation errors.
/// @return Address whose AddrSpace pointer belongs exclusively to the importing Architecture.
/// @throws std::invalid_argument when the address shape, space, or offset is invalid.
[[nodiscard]] static ghidra::Address parse_graph_address(const nlohmann::json& value,
                                                        ghidra::Architecture* architecture,
                                                        std::string_view field_path) {
    if (!value.is_object())
        throw std::invalid_argument("High-Pcode cache JSON field " + std::string{field_path} + " must be an object");
    const std::string space_name = value.at("space").get<std::string>();
    const std::uint64_t offset = parse_json_address(value.at("offset"), std::string{field_path} + ".offset");
    ghidra::AddrSpace* space = architecture->getSpaceByName(space_name);
    if (space == nullptr || offset > space->getHighest())
        throw std::invalid_argument("High-Pcode cache JSON field " + std::string{field_path} +
                                    " references an unknown or out-of-range address space");
    return ghidra::Address(space, offset);
}

/// Returns an explicit schema name for each structured block kind, including types whose native XML names collide.
/// @param type Native control-flow block kind owned by the current function.
/// @return Stable JSON name that is independent of compiler enum ordinals.
/// @throws std::invalid_argument when a structured kind is unsupported by the portable cache schema.
[[nodiscard]] static std::string portable_structure_type_name(ghidra::FlowBlock::block_type type) {
    using Type = ghidra::FlowBlock::block_type;
    switch (type) {
        case Type::t_plain: return "plain";
        case Type::t_basic: return "basic";
        case Type::t_graph: return "graph";
        case Type::t_copy: return "copy";
        case Type::t_goto: return "goto";
        case Type::t_multigoto: return "multigoto";
        case Type::t_ls: return "list";
        case Type::t_condition: return "condition";
        case Type::t_if: return "if";
        case Type::t_ifelse: return "ifelse";
        case Type::t_ifnoexit: return "ifnoexit";
        case Type::t_ifgoto: return "ifgoto";
        case Type::t_whiledo: return "whiledo";
        case Type::t_dowhile: return "dowhile";
        case Type::t_switch: return "switch";
        case Type::t_infloop: return "infloop";
    }
    throw std::invalid_argument("High-Pcode cache contains an unknown structured block kind");
}

/// Captures the already-final structured control-flow tree using cache-local block and operation identities.
/// @param data Fully analyzed function whose structured tree supplies source branch and loop decisions.
/// @param basic_block_ids Stable IDs for basic blocks in the portable High-Pcode graph.
/// @param operation_ids Stable IDs for operations in the portable High-Pcode graph.
/// @return JSON graph with no pointers, owning-graph references, or architecture-local IDs.
/// @throws std::invalid_argument when the structure contains unsupported nodes or cross-graph references.
[[nodiscard]] static nlohmann::json encode_portable_structured_flow(
    const ghidra::Funcdata& data, const std::map<const ghidra::FlowBlock*, std::uint32_t>& basic_block_ids,
    const std::map<const ghidra::PcodeOp*, std::uint32_t>& operation_ids) {
    const ghidra::BlockGraph& root = data.getStructure();
    std::vector<const ghidra::FlowBlock*> nodes;
    std::map<const ghidra::FlowBlock*, std::uint32_t> node_ids;
    const auto visit = [&](const auto& self, const ghidra::FlowBlock* node) -> void {
        if (node == nullptr)
            throw std::invalid_argument("High-Pcode cache contains a null structured block");
        if (node_ids.contains(node))
            return;
        if (nodes.size() >= 1'000'000U)
            throw std::length_error("High-Pcode cache structured graph exceeds its node limit");
        node_ids.emplace(node, static_cast<std::uint32_t>(nodes.size()));
        nodes.push_back(node);
        const auto type = node->getType();
        if (type == ghidra::FlowBlock::t_switch)
            throw std::invalid_argument("High-Pcode cache cannot persist structured switch metadata yet");
        if (type == ghidra::FlowBlock::t_copy || type == ghidra::FlowBlock::t_plain ||
            type == ghidra::FlowBlock::t_basic)
            return;
        const auto* graph = dynamic_cast<const ghidra::BlockGraph*>(node);
        if (graph == nullptr)
            throw std::invalid_argument("High-Pcode cache structured block is not a materializable native graph");
        for (ghidra::int4 index = 0; index < graph->getSize(); ++index)
            self(self, graph->getBlock(index));
    };
    visit(visit, &root);

    const auto node_id = [&](const ghidra::FlowBlock* node, std::string_view field) -> std::uint32_t {
        const auto found = node_ids.find(node);
        if (found == node_ids.end())
            throw std::invalid_argument("High-Pcode cache structured reference escapes its tree: " + std::string{field});
        return found->second;
    };
    const auto operation_id = [&](const ghidra::PcodeOp* operation, std::string_view field) -> nlohmann::json {
        if (operation == nullptr)
            return nullptr;
        const auto found = operation_ids.find(operation);
        if (found == operation_ids.end())
            throw std::invalid_argument("High-Pcode cache loop metadata references an absent operation: " +
                                        std::string{field});
        return found->second;
    };

    nlohmann::json encoded_nodes = nlohmann::json::array();
    for (std::size_t id = 0; id < nodes.size(); ++id) {
        const ghidra::FlowBlock* node = nodes[id];
        const ghidra::FlowBlock::block_type type = node->getType();
        nlohmann::json record{{"id", static_cast<std::uint32_t>(id)},
                              {"type", portable_structure_type_name(type)},
                              {"flowIndex", node->getIndex()},
                              {"flags", node->getFlags()},
                              {"children", nlohmann::json::array()},
                              {"edges", nlohmann::json::array()}};
        if (type == ghidra::FlowBlock::t_copy) {
            const ghidra::FlowBlock* copied = node->subBlock(0);
            const auto basic = basic_block_ids.find(copied);
            if (basic == basic_block_ids.end())
                throw std::invalid_argument("High-Pcode cache structured copy targets a block outside its function");
            record["basicBlock"] = basic->second;
        } else if (type == ghidra::FlowBlock::t_condition) {
            record["conditionOpcode"] = static_cast<std::uint32_t>(
                static_cast<const ghidra::BlockCondition*>(node)->getOpcode());
        } else if (type == ghidra::FlowBlock::t_goto) {
            const auto* branch = static_cast<const ghidra::BlockGoto*>(node);
            record["gotoTarget"] = node_id(branch->getGotoTarget(), "gotoTarget");
            record["gotoType"] = branch->getGotoType();
        } else if (type == ghidra::FlowBlock::t_multigoto) {
            const auto* branch = static_cast<const ghidra::BlockMultiGoto*>(node);
            nlohmann::json targets = nlohmann::json::array();
            for (ghidra::int4 target = 0; target < branch->numGotos(); ++target)
                targets.push_back(node_id(branch->getGoto(target), "multiGotoTargets"));
            record["gotoTargets"] = std::move(targets);
            record["defaultGoto"] = branch->hasDefaultGoto();
        } else if (type == ghidra::FlowBlock::t_ifgoto) {
            const auto* branch = static_cast<const ghidra::BlockIfGoto*>(node);
            record["gotoTarget"] = node_id(branch->getGotoTarget(), "ifGotoTarget");
            record["gotoType"] = branch->getGotoType();
        } else if (type == ghidra::FlowBlock::t_whiledo) {
            const auto* loop = static_cast<const ghidra::BlockWhileDo*>(node);
            record["initializerOperation"] = operation_id(loop->getInitializeOp(), "initializerOperation");
            record["iteratorOperation"] = operation_id(loop->getIterateOp(), "iteratorOperation");
            record["loopDefinitionOperation"] = operation_id(loop->getLoopDefinitionOp(), "loopDefinitionOperation");
        }

        const auto* graph = dynamic_cast<const ghidra::BlockGraph*>(node);
        if (graph != nullptr) {
            std::map<const ghidra::FlowBlock*, std::uint32_t> local_ids;
            for (ghidra::int4 child = 0; child < graph->getSize(); ++child) {
                const ghidra::FlowBlock* component = graph->getBlock(child);
                local_ids.emplace(component, static_cast<std::uint32_t>(child));
                record["children"].push_back(node_id(component, "children"));
            }
            for (ghidra::int4 source = 0; source < graph->getSize(); ++source) {
                const ghidra::FlowBlock* block = graph->getBlock(source);
                for (ghidra::int4 edge = 0; edge < block->sizeOut(); ++edge) {
                    const auto target = local_ids.find(block->getOut(edge));
                    if (target == local_ids.end())
                        throw std::invalid_argument("High-Pcode cache structured edge escapes its containing graph");
                    record["edges"].push_back(nlohmann::json{
                        {"source", static_cast<std::uint32_t>(source)},
                        {"target", target->second},
                        {"outgoingOrdinal", static_cast<std::uint32_t>(edge)},
                        {"incomingOrdinal", static_cast<std::uint32_t>(block->getOutRevIndex(edge))},
                        {"flags", block->getOutEdgeFlags(edge)}});
                }
            }
        }
        encoded_nodes.push_back(std::move(record));
    }
    return nlohmann::json{{"schema", "recode.decompiler.structured_flow"}, {"version", 1U}, {"root", 0U},
                          {"nodes", std::move(encoded_nodes)}};
}

/// Encodes a native datatype using stable names or a recursive value description for anonymous types.
/// @param type Native datatype to persist; null means the Varnode or HighVariable intentionally has no type.
/// @param depth Current dependency nesting depth used to reject pathological or cyclic anonymous shapes.
/// @return Pointer-free datatype JSON that can be rebuilt through the importing Architecture's TypeFactory.
/// @throws std::invalid_argument when an anonymous datatype kind has no portable representation.
/// @throws std::length_error when recursive datatype dependencies exceed the supported depth.
[[nodiscard]] static nlohmann::json encode_portable_datatype(const ghidra::Datatype* type, std::uint32_t depth = 0U) {
    if (type == nullptr)
        return nullptr;
    if (depth > 64U)
        throw std::length_error("High-Pcode cache datatype dependency exceeds its nesting limit");

    const std::string type_name = type->getName();
    const std::uint32_t metatype = static_cast<std::uint32_t>(type->getMetatype());
    nlohmann::json record{{"name", type_name}, {"size", type->getSize()}, {"metatype", metatype}};
    // Provider named types are looked up by stable name in the importing architecture; only anonymous shapes need
    // structural records because their native TypeFactory identities are local to one process.
    if (!type_name.empty()) {
        record["kind"] = "named";
        return record;
    }
    if (const auto* relative = dynamic_cast<const ghidra::TypePointerRel*>(type)) {
        record["kind"] = "pointerRelative";
        record["wordSize"] = relative->getWordSize();
        record["byteOffset"] = relative->getByteOffset();
        record["parent"] = encode_portable_datatype(relative->getParent(), depth + 1U);
        record["target"] = encode_portable_datatype(relative->getPtrTo(), depth + 1U);
        return record;
    }
    if (const auto* pointer = dynamic_cast<const ghidra::TypePointer*>(type)) {
        record["kind"] = "pointer";
        record["wordSize"] = pointer->getWordSize();
        record["space"] = pointer->getSpace() == nullptr
                               ? nlohmann::json{}
                               : nlohmann::json{pointer->getSpace()->getName()};
        record["target"] = encode_portable_datatype(pointer->getPtrTo(), depth + 1U);
        return record;
    }
    if (const auto* array = dynamic_cast<const ghidra::TypeArray*>(type)) {
        record["kind"] = "array";
        record["elementCount"] = array->numElements();
        record["element"] = encode_portable_datatype(array->getBase(), depth + 1U);
        return record;
    }
    if (type->getMetatype() == ghidra::TYPE_INT || type->getMetatype() == ghidra::TYPE_UINT ||
        type->getMetatype() == ghidra::TYPE_UNKNOWN || type->getMetatype() == ghidra::TYPE_BOOL ||
        type->getMetatype() == ghidra::TYPE_FLOAT) {
        record["kind"] = "base";
        return record;
    }
    throw std::invalid_argument("High-Pcode cache cannot persist an anonymous datatype shape");
}

/// Produces a portable snapshot of an analyzed SSA graph using function-local IDs rather than native pointers.
/// @param data Fully analyzed native function whose High-Pcode graph is being cached.
/// @return Versioned object containing Varnodes, operations, basic blocks, ordered CFG edges, and stage counters.
/// @throws std::invalid_argument when the graph contains an unsupported block or dangling reference.
[[nodiscard]] static nlohmann::json encode_portable_high_pcode_graph(const ghidra::Funcdata& data) {
    const ghidra::BlockGraph& basic_blocks = data.getBasicBlocks();
    if (basic_blocks.getSize() == 0)
        throw std::invalid_argument("High-Pcode cache cannot serialize a function without basic blocks");

    std::vector<const ghidra::Varnode*> varnodes;
    for (auto iter = data.beginLoc(); iter != data.endLoc(); ++iter)
        varnodes.push_back(*iter);
    std::ranges::sort(varnodes, {}, &ghidra::Varnode::getCreateIndex);
    std::map<const ghidra::Varnode*, std::uint32_t> varnode_ids;
    std::map<const ghidra::HighVariable*, std::uint32_t> high_variable_ids;
    for (std::size_t index = 0; index < varnodes.size(); ++index) {
        if (index > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error("High-Pcode cache graph has too many Varnodes");
        varnode_ids.emplace(varnodes[index], static_cast<std::uint32_t>(index));
        const ghidra::Varnode* varnode = varnodes[index];
        if (!varnode->isAnnotation() && varnode->getHigh() != nullptr)
            high_variable_ids.try_emplace(varnode->getHigh(), static_cast<std::uint32_t>(high_variable_ids.size()));
    }
    std::vector<const ghidra::HighVariable*> high_variables(high_variable_ids.size(), nullptr);
    for (const auto& [high, id] : high_variable_ids)
        high_variables[id] = high;

    std::map<const ghidra::FlowBlock*, std::uint32_t> block_ids;
    std::vector<const ghidra::BlockBasic*> blocks;
    std::vector<const ghidra::PcodeOp*> operations;
    std::map<const ghidra::PcodeOp*, std::uint32_t> operation_ids;
    for (std::uint32_t block_index = 0; block_index < static_cast<std::uint32_t>(basic_blocks.getSize()); ++block_index) {
        const ghidra::FlowBlock* flow_block = basic_blocks.getBlock(static_cast<ghidra::int4>(block_index));
        if (flow_block == nullptr || flow_block->getType() != ghidra::FlowBlock::t_basic)
            throw std::invalid_argument("Portable High-Pcode cache supports only the native basic-block graph");
        const auto* block = static_cast<const ghidra::BlockBasic*>(flow_block);
        block_ids.emplace(flow_block, block_index);
        blocks.push_back(block);
        for (auto op = block->beginOp(); op != block->endOp(); ++op) {
            if (operations.size() > std::numeric_limits<std::uint32_t>::max())
                throw std::length_error("High-Pcode cache graph has too many operations");
            operation_ids.emplace(*op, static_cast<std::uint32_t>(operations.size()));
            operations.push_back(*op);
        }
    }

    std::set<const ghidra::Varnode*> space_selectors;
    for (const ghidra::PcodeOp* operation : operations) {
        if ((operation->code() == ghidra::CPUI_LOAD || operation->code() == ghidra::CPUI_STORE) &&
            operation->numInput() > 0 && operation->getIn(0)->isConstant()) {
            space_selectors.insert(operation->getIn(0));
        }
    }

    nlohmann::json encoded_varnodes = nlohmann::json::array();
    for (std::size_t index = 0; index < varnodes.size(); ++index) {
        const ghidra::Varnode* varnode = varnodes[index];
        const ghidra::AddrSpace* space = varnode->getSpace();
        nlohmann::json record{{"id", static_cast<std::uint32_t>(index)},
                              {"creationIndex", varnode->getCreateIndex()},
                              {"size", varnode->getSize()},
                              {"flags", varnode->getFlags()},
                              {"additionalFlags", varnode->getAdditionalFlags()},
                              {"mergeGroup", varnode->getMergeGroup()},
                              {"consumeMask", std::to_string(varnode->getConsume())},
                              {"nonzeroMask", std::to_string(varnode->getNZMask())},
                              {"type", varnode->getType() == nullptr ? std::string{} : varnode->getType()->getName()},
                              {"datatype", encode_portable_datatype(varnode->getType())},
                              {"highVariable", nullptr}};
        if (!varnode->isAnnotation() && varnode->getHigh() != nullptr)
            record["highVariable"] = high_variable_ids.at(varnode->getHigh());

        if (space->getType() == ghidra::IPTR_IOP) {
            const ghidra::PcodeOp* referenced_op = ghidra::PcodeOp::getOpFromConst(varnode->getAddr());
            const auto referenced = operation_ids.find(referenced_op);
            if (referenced == operation_ids.end())
                throw std::invalid_argument("High-Pcode cache contains an IOP reference outside its function graph");
            record["kind"] = "iop";
            record["operation"] = referenced->second;
        } else if (space->getType() == ghidra::IPTR_FSPEC) {
            ghidra::FuncCallSpecs* specs = ghidra::FuncCallSpecs::getFspecFromConst(varnode->getAddr());
            if (specs == nullptr)
                throw std::invalid_argument("High-Pcode cache contains a null call-spec annotation");
            const auto referenced = operation_ids.find(specs->getOp());
            if (referenced == operation_ids.end())
                throw std::invalid_argument("High-Pcode cache contains a call-spec reference outside its function graph");
            record["kind"] = "fspec";
            record["operation"] = referenced->second;
        } else if (space_selectors.contains(varnode)) {
            ghidra::AddrSpace* selected_space = varnode->getSpaceFromConst();
            if (selected_space == nullptr)
                throw std::invalid_argument("High-Pcode cache contains a null LOAD/STORE address space");
            record["kind"] = "space";
            record["space"] = selected_space->getName();
        } else if (varnode->isAnnotation()) {
            record["kind"] = "codeReference";
            record["address"] = encode_graph_address(varnode->getAddr());
        } else if (varnode->isConstant()) {
            record["kind"] = "constant";
            record["space"] = space->getName();
            record["offset"] = std::to_string(varnode->getOffset());
        } else {
            record["kind"] = "storage";
            record["space"] = space->getName();
            record["offset"] = std::to_string(varnode->getOffset());
        }
        encoded_varnodes.push_back(std::move(record));
    }

    nlohmann::json encoded_high_variables = nlohmann::json::array();
    for (std::size_t index = 0; index < high_variables.size(); ++index) {
        const ghidra::HighVariable* high_variable = high_variables[index];
        const ghidra::Datatype* type = high_variable->getType();
        nlohmann::json type_varnode = nullptr;
        if (type != nullptr) {
            // Anonymous native types cannot be looked up by display name after import. Point at an existing member
            // that already carries the exact datatype so the importing Architecture reuses its fresh type object.
            for (std::size_t varnode_id = 0; varnode_id < varnodes.size(); ++varnode_id) {
                const ghidra::Varnode* member = varnodes[varnode_id];
                if (!member->isAnnotation() && member->getHigh() == high_variable && member->getType() == type) {
                    type_varnode = static_cast<std::uint32_t>(varnode_id);
                    break;
                }
            }
        }
        encoded_high_variables.push_back(nlohmann::json{
            {"id", static_cast<std::uint32_t>(index)},
            {"hasType", type != nullptr},
            {"type", type == nullptr ? std::string{} : type->getName()},
            {"size", type == nullptr ? 0 : type->getSize()},
            {"metatype", type == nullptr ? 0U : static_cast<std::uint32_t>(type->getMetatype())},
            {"datatype", encode_portable_datatype(type)},
            {"typeVarnode", std::move(type_varnode)},
            {"typeFinalized", high_variable->isTypeFinalized()}});
    }

    nlohmann::json encoded_operations = nlohmann::json::array();
    for (std::size_t index = 0; index < operations.size(); ++index) {
        const ghidra::PcodeOp* operation = operations[index];
        const auto parent = block_ids.find(operation->getParent());
        if (parent == block_ids.end())
            throw std::invalid_argument("High-Pcode cache operation has no owning basic block");
        nlohmann::json inputs = nlohmann::json::array();
        for (ghidra::int4 slot = 0; slot < operation->numInput(); ++slot) {
            const auto input = varnode_ids.find(operation->getIn(slot));
            if (input == varnode_ids.end())
                throw std::invalid_argument("High-Pcode cache operation references a Varnode outside its function graph");
            inputs.push_back(input->second);
        }
        nlohmann::json output = nullptr;
        if (operation->getOut() != nullptr) {
            const auto found = varnode_ids.find(operation->getOut());
            if (found == varnode_ids.end())
                throw std::invalid_argument("High-Pcode cache output references a Varnode outside its function graph");
            output = found->second;
        }
        nlohmann::json call_target = nullptr;
        if (operation->code() == ghidra::CPUI_CALL || operation->code() == ghidra::CPUI_CALLIND) {
            ghidra::FuncCallSpecs* specs = data.getCallSpecs(operation);
            if (specs != nullptr && !specs->getEntryAddress().isInvalid())
                call_target = encode_graph_address(specs->getEntryAddress());
        }
        encoded_operations.push_back(nlohmann::json{{"id", static_cast<std::uint32_t>(index)},
                                                    {"opcode", ghidra::get_opname(operation->code())},
                                                    {"address", encode_graph_address(operation->getAddr())},
                                                    {"time", std::to_string(operation->getTime())},
                                                    {"order", std::to_string(operation->getSeqNum().getOrder())},
                                                    {"flags", operation->getFlags()},
                                                    {"additionalFlags", operation->getAdditionalFlags()},
                                                    {"block", parent->second},
                                                    {"inputs", std::move(inputs)},
                                                    {"output", std::move(output)},
                                                    {"callTarget", std::move(call_target)}});
    }

    nlohmann::json encoded_blocks = nlohmann::json::array();
    nlohmann::json encoded_edges = nlohmann::json::array();
    for (std::size_t block_index = 0; block_index < blocks.size(); ++block_index) {
        const ghidra::BlockBasic* block = blocks[block_index];
        nlohmann::json ranges = nlohmann::json::array();
        for (auto range = block->getCover().begin(); range != block->getCover().end(); ++range) {
            ranges.push_back(nlohmann::json{{"space", range->getSpace()->getName()},
                                            {"first", std::to_string(range->getFirst())},
                                            {"last", std::to_string(range->getLast())}});
        }
        nlohmann::json block_operations = nlohmann::json::array();
        for (auto operation = block->beginOp(); operation != block->endOp(); ++operation)
            block_operations.push_back(operation_ids.at(*operation));
        encoded_blocks.push_back(nlohmann::json{{"id", static_cast<std::uint32_t>(block_index)},
                                                {"flowIndex", block->getIndex()},
                                                {"flags", block->getFlags()},
                                                {"ranges", std::move(ranges)},
                                                {"operations", std::move(block_operations)}});
        for (ghidra::int4 edge_index = 0; edge_index < block->sizeOut(); ++edge_index) {
            const auto target = block_ids.find(block->getOut(edge_index));
            if (target == block_ids.end())
                throw std::invalid_argument("High-Pcode cache CFG edge targets a block outside its function graph");
            encoded_edges.push_back(nlohmann::json{{"source", static_cast<std::uint32_t>(block_index)},
                                                   {"target", target->second},
                                                   {"outgoingOrdinal", static_cast<std::uint32_t>(edge_index)},
                                                   {"incomingOrdinal",
                                                    static_cast<std::uint32_t>(block->getOutRevIndex(edge_index))},
                                                   {"flags", block->getOutEdgeFlags(edge_index)}});
        }
    }
    const auto start_block = block_ids.find(basic_blocks.getStartBlock());
    if (start_block == block_ids.end())
        throw std::invalid_argument("High-Pcode cache basic-block graph has no portable start block");

    const ghidra::Funcdata::CachedFunctionState function_state = data.getCachedFunctionState();
    return nlohmann::json{{"schema", "recode.decompiler.high_pcode_graph"},
                          {"version", high_pcode_cache_graph_version},
                          {"nextVarnodeCreationIndex", data.getVarnodeCreateIndex()},
                          {"highLevelIndex", data.getHighLevelIndex()},
                          {"castPhaseIndex", data.getCastPhaseIndex()},
                          {"cleanUpIndex", data.getCleanUpIndex()},
                          {"functionState",
                           {{"blocksUnreachable", function_state.blocks_unreachable},
                            {"blocksGenerated", function_state.blocks_generated},
                            {"processingStarted", function_state.processing_started},
                            {"processingComplete", function_state.processing_complete},
                            {"typeRecoveryOn", function_state.type_recovery_on},
                            {"typeRecoveryStarted", function_state.type_recovery_started},
                            {"noCode", function_state.no_code},
                            {"jumpTableRecoveryOn", function_state.jump_table_recovery_on},
                            {"jumpTableRecoveryDisabled", function_state.jump_table_recovery_disabled},
                            {"unimplementedPresent", function_state.unimplemented_present},
                            {"badDataPresent", function_state.bad_data_present},
                            {"doublePrecisionOn", function_state.double_precision_on},
                            {"typeRecoveryExceeded", function_state.type_recovery_exceeded},
                            {"normalizationOn", function_state.normalization_on}}},
                          {"flowStart", encode_graph_address(data.getFlowStart())},
                          {"flowEnd", encode_graph_address(data.getFlowEnd())},
                          {"startBlock", start_block->second},
                          {"blockGraphFlags", basic_blocks.getFlags()},
                          {"varnodes", std::move(encoded_varnodes)},
                          {"highVariables", std::move(encoded_high_variables)},
                          {"operations", std::move(encoded_operations)},
                          {"blocks", std::move(encoded_blocks)},
                          {"edges", std::move(encoded_edges)},
                          {"structure", encode_portable_structured_flow(data, block_ids, operation_ids)}};
}

/// Resolves a provider-described type for portable graph import before the full implementation appears later in the unit.
/// @param context Provider set supplying the type description, if the native factory does not already know the name.
/// @param types Importing Architecture type factory that owns the returned native datatype.
/// @param name Provider-defined name used to find or construct the type.
/// @param cache Per-Architecture type memo that preserves recursive and repeated type identity.
/// @param pointer_size Architecture pointer width used for pointer-shaped provider types without explicit widths.
/// @param declarations Optional output collection for source declarations required by the resolved type.
/// @return Native datatype owned by `types`, or null when provider metadata cannot resolve a usable type.
static ghidra::Datatype* resolve_provider_type(const ProviderContext& context, ghidra::TypeFactory* types,
                                               const std::string& name, std::map<std::string, ghidra::Datatype*>& cache,
                                               std::uint32_t pointer_size, std::vector<std::string>* declarations);
/// Resolves the named provider calling convention to a model owned by the native architecture.
static ghidra::ProtoModel* resolve_provider_model(ghidra::Architecture* architecture, std::string_view convention);

/// Parses the stable textual kind used for a structured control-flow node.
/// @param value JSON node's `type` field.
/// @return Native block kind corresponding to the versioned portable schema.
/// @throws std::invalid_argument when the value is unknown or unsupported.
[[nodiscard]] static ghidra::FlowBlock::block_type parse_portable_structure_type(const nlohmann::json& value) {
    if (!value.is_string())
        throw std::invalid_argument("High-Pcode structured node type must be a string");
    const std::string type = value.get<std::string>();
    using Type = ghidra::FlowBlock::block_type;
    if (type == "plain") return Type::t_plain;
    if (type == "graph") return Type::t_graph;
    if (type == "copy") return Type::t_copy;
    if (type == "goto") return Type::t_goto;
    if (type == "multigoto") return Type::t_multigoto;
    if (type == "list") return Type::t_ls;
    if (type == "condition") return Type::t_condition;
    if (type == "if") return Type::t_if;
    if (type == "ifelse") return Type::t_ifelse;
    if (type == "ifnoexit") return Type::t_ifnoexit;
    if (type == "ifgoto") return Type::t_ifgoto;
    if (type == "whiledo") return Type::t_whiledo;
    if (type == "dowhile") return Type::t_dowhile;
    if (type == "infloop") return Type::t_infloop;
    if (type == "switch")
        throw std::invalid_argument("High-Pcode cache structured switch metadata is not supported by this schema");
    throw std::invalid_argument("High-Pcode cache contains an unsupported structured node type");
}

/// Restores the final structured flow tree using fresh nodes and function-local references from JSON.
/// @param data Importing Funcdata whose base graph and PcodeOps have already been restored.
/// @param encoded Versioned structured graph DTO included in the portable High-Pcode graph.
/// @param basic_blocks Fresh base-graph blocks addressed by the DTO's stable indices.
/// @param operations Fresh operations addressed by the DTO's stable indices.
/// @throws std::invalid_argument when the DTO is malformed, cyclic, incomplete, or references absent IR objects.
static void restore_portable_structured_flow(ghidra::Funcdata& data, const nlohmann::json& encoded,
                                             const std::vector<ghidra::BlockBasic*>& basic_blocks,
                                             const std::vector<ghidra::PcodeOp*>& operations) {
    if (!encoded.is_object() || encoded.at("schema").get<std::string>() != "recode.decompiler.structured_flow" ||
        encoded.at("version").get<std::uint32_t>() != 1U || encoded.at("root").get<std::uint32_t>() != 0U)
        throw std::invalid_argument("High-Pcode structured graph schema or root is unsupported");
    const nlohmann::json& encoded_nodes = encoded.at("nodes");
    if (!encoded_nodes.is_array() || encoded_nodes.empty() || encoded_nodes.size() > 1'000'000U)
        throw std::invalid_argument("High-Pcode structured graph has an invalid node count");

    const auto is_graph_type = [](ghidra::FlowBlock::block_type type) {
        return type != ghidra::FlowBlock::t_plain && type != ghidra::FlowBlock::t_copy &&
               type != ghidra::FlowBlock::t_basic;
    };
    std::vector<ghidra::FlowBlock::block_type> types;
    std::vector<std::vector<std::uint32_t>> children(encoded_nodes.size());
    std::vector<std::uint32_t> parent_counts(encoded_nodes.size());
    types.reserve(encoded_nodes.size());
    for (std::size_t index = 0; index < encoded_nodes.size(); ++index) {
        const nlohmann::json& node = encoded_nodes[index];
        if (!node.is_object() || node.at("id").get<std::uint32_t>() != index)
            throw std::invalid_argument("High-Pcode structured node IDs must be dense and ordered");
        const ghidra::FlowBlock::block_type type = parse_portable_structure_type(node.at("type"));
        if (type == ghidra::FlowBlock::t_basic)
            throw std::invalid_argument("High-Pcode structured graph cannot own a basic block directly");
        if (!node.at("children").is_array() || !node.at("edges").is_array())
            throw std::invalid_argument("High-Pcode structured node children and edges must be arrays");
        if (is_graph_type(type)) {
            if (node.at("children").size() > 1'000'000U || node.at("edges").size() > 8'000'000U)
                throw std::invalid_argument("High-Pcode structured node exceeds its child or edge limit");
        } else if (!node.at("children").empty() || !node.at("edges").empty()) {
            throw std::invalid_argument("High-Pcode leaf node unexpectedly contains children or edges");
        }
        for (const nlohmann::json& child_json : node.at("children")) {
            const std::uint32_t child = child_json.get<std::uint32_t>();
            if (child >= encoded_nodes.size() || child == 0U || ++parent_counts[child] != 1U)
                throw std::invalid_argument("High-Pcode structured node has an invalid or multiply-owned child");
            children[index].push_back(child);
        }
        if (type == ghidra::FlowBlock::t_copy &&
            node.at("basicBlock").get<std::uint32_t>() >= basic_blocks.size())
            throw std::invalid_argument("High-Pcode structured copy references an absent basic block");
        if (type == ghidra::FlowBlock::t_condition) {
            const auto opcode = node.at("conditionOpcode").get<std::uint32_t>();
            if (opcode != ghidra::CPUI_BOOL_AND && opcode != ghidra::CPUI_BOOL_OR)
                throw std::invalid_argument("High-Pcode structured condition has an unsupported boolean opcode");
        }
        if (type == ghidra::FlowBlock::t_whiledo) {
            for (const std::string_view field : {"initializerOperation", "iteratorOperation", "loopDefinitionOperation"}) {
                if (!node.at(field).is_null() && node.at(field).get<std::uint32_t>() >= operations.size())
                    throw std::invalid_argument("High-Pcode structured loop references an absent operation");
            }
        }
        if (type == ghidra::FlowBlock::t_goto || type == ghidra::FlowBlock::t_ifgoto) {
            if (node.at("gotoTarget").get<std::uint32_t>() >= encoded_nodes.size())
                throw std::invalid_argument("High-Pcode structured goto references an absent node");
            static_cast<void>(node.at("gotoType").get<std::uint32_t>());
        }
        if (type == ghidra::FlowBlock::t_multigoto) {
            if (!node.at("gotoTargets").is_array())
                throw std::invalid_argument("High-Pcode multi-goto targets must be an array");
            static_cast<void>(node.at("defaultGoto").get<bool>());
            for (const nlohmann::json& target : node.at("gotoTargets")) {
                if (target.get<std::uint32_t>() >= encoded_nodes.size())
                    throw std::invalid_argument("High-Pcode multi-goto references an absent node");
            }
        }
        types.push_back(type);
    }
    if (types.front() != ghidra::FlowBlock::t_graph || parent_counts.front() != 0U ||
        std::ranges::any_of(std::views::iota(std::size_t{1}, encoded_nodes.size()),
                            [&](std::size_t index) { return parent_counts[index] != 1U; }))
        throw std::invalid_argument("High-Pcode structured graph is not a single rooted tree");

    // Validate edge ordinals and endpoints before allocating any graph nodes, so malformed cache data cannot leave
    // partially adopted native children in the Architecture-owned Funcdata.
    for (std::size_t node_index = 0; node_index < encoded_nodes.size(); ++node_index) {
        const nlohmann::json& edge_list = encoded_nodes[node_index].at("edges");
        std::vector<std::vector<bool>> outgoing(children[node_index].size());
        std::vector<std::vector<bool>> incoming(children[node_index].size());
        for (const nlohmann::json& edge : edge_list) {
            const std::uint32_t source = edge.at("source").get<std::uint32_t>();
            const std::uint32_t target = edge.at("target").get<std::uint32_t>();
            const std::uint32_t out_index = edge.at("outgoingOrdinal").get<std::uint32_t>();
            const std::uint32_t in_index = edge.at("incomingOrdinal").get<std::uint32_t>();
            if (source >= children[node_index].size() || target >= children[node_index].size() ||
                out_index >= edge_list.size() || in_index >= edge_list.size())
                throw std::invalid_argument("High-Pcode structured edge references an absent component");
            outgoing[source].resize(std::max(outgoing[source].size(), static_cast<std::size_t>(out_index + 1U)));
            incoming[target].resize(std::max(incoming[target].size(), static_cast<std::size_t>(in_index + 1U)));
            if (outgoing[source][out_index] || incoming[target][in_index])
                throw std::invalid_argument("High-Pcode structured edges contain duplicate ordinals");
            outgoing[source][out_index] = true;
            incoming[target][in_index] = true;
        }
        for (const auto* sides : {&outgoing, &incoming}) {
            for (const auto& side : *sides) {
                if (std::ranges::find(side, false) != side.end())
                    throw std::invalid_argument("High-Pcode structured edge ordinals contain a gap");
            }
        }
    }

    ghidra::BlockGraph& root = data.getStructure();
    if (root.getSize() != 0)
        throw std::invalid_argument("High-Pcode structured restore requires an empty native structure graph");
    std::vector<ghidra::FlowBlock*> nodes(encoded_nodes.size(), nullptr);
    nodes[0] = &root;
    for (std::size_t index = 1; index < encoded_nodes.size(); ++index) {
        const nlohmann::json& node = encoded_nodes[index];
        ghidra::FlowBlock* copied_basic = nullptr;
        if (types[index] == ghidra::FlowBlock::t_copy)
            copied_basic = basic_blocks[node.at("basicBlock").get<std::uint32_t>()];
        nodes[index] = ghidra::BlockGraph::createCachedStructureNode(types[index], copied_basic);
        nodes[index]->restoreFlags(node.at("flags").get<std::uint32_t>());
        nodes[index]->restoreIndex(node.at("flowIndex").get<ghidra::int4>());
    }
    const nlohmann::json& root_json = encoded_nodes[0];
    root.restoreFlags(root_json.at("flags").get<std::uint32_t>());
    root.restoreIndex(root_json.at("flowIndex").get<ghidra::int4>());

    for (std::size_t index = 0; index < encoded_nodes.size(); ++index) {
        const nlohmann::json& node = encoded_nodes[index];
        if (types[index] == ghidra::FlowBlock::t_condition) {
            static_cast<ghidra::BlockCondition*>(nodes[index])->restoreCachedOpcode(
                static_cast<ghidra::OpCode>(node.at("conditionOpcode").get<std::uint32_t>()));
        } else if (types[index] == ghidra::FlowBlock::t_goto) {
            static_cast<ghidra::BlockGoto*>(nodes[index])->restoreCachedGoto(
                nodes[node.at("gotoTarget").get<std::uint32_t>()], node.at("gotoType").get<std::uint32_t>());
        } else if (types[index] == ghidra::FlowBlock::t_multigoto) {
            auto* branch = static_cast<ghidra::BlockMultiGoto*>(nodes[index]);
            for (const nlohmann::json& target : node.at("gotoTargets"))
                branch->addEdge(nodes[target.get<std::uint32_t>()]);
            if (node.at("defaultGoto").get<bool>())
                branch->setDefaultGoto();
        } else if (types[index] == ghidra::FlowBlock::t_ifgoto) {
            static_cast<ghidra::BlockIfGoto*>(nodes[index])->restoreCachedGoto(
                nodes[node.at("gotoTarget").get<std::uint32_t>()], node.at("gotoType").get<std::uint32_t>());
        } else if (types[index] == ghidra::FlowBlock::t_whiledo) {
            const auto read_operation = [&](std::string_view field) -> ghidra::PcodeOp* {
                const nlohmann::json& reference = node.at(field);
                return reference.is_null() ? nullptr : operations[reference.get<std::uint32_t>()];
            };
            static_cast<ghidra::BlockWhileDo*>(nodes[index])->restoreCachedLoopOperations(
                read_operation("initializerOperation"), read_operation("iteratorOperation"),
                read_operation("loopDefinitionOperation"));
        }
    }

    std::vector<std::uint8_t> restore_state(nodes.size());
    const auto restore_node = [&](const auto& self, std::uint32_t index) -> void {
        if (restore_state[index] == 2U)
            return;
        if (restore_state[index] == 1U)
            throw std::invalid_argument("High-Pcode structured graph contains a cycle in its ownership tree");
        restore_state[index] = 1U;
        if (is_graph_type(types[index])) {
            std::vector<ghidra::FlowBlock*> components;
            components.reserve(children[index].size());
            for (const std::uint32_t child : children[index]) {
                self(self, child);
                components.push_back(nodes[child]);
            }
            std::vector<ghidra::BlockEdgeRestore> edges;
            const nlohmann::json& edge_list = encoded_nodes[index].at("edges");
            edges.reserve(edge_list.size());
            for (const nlohmann::json& edge : edge_list) {
                edges.push_back(ghidra::BlockEdgeRestore{edge.at("source").get<std::uint32_t>(),
                                                          edge.at("target").get<std::uint32_t>(),
                                                          edge.at("outgoingOrdinal").get<std::uint32_t>(),
                                                          edge.at("incomingOrdinal").get<std::uint32_t>(),
                                                          edge.at("flags").get<std::uint32_t>()});
            }
            auto* graph = dynamic_cast<ghidra::BlockGraph*>(nodes[index]);
            if (graph == nullptr)
                throw ghidra::LowlevelError("Portable structured graph node has an invalid native type");
            graph->restoreCachedStructure(components, edges,
                                          encoded_nodes[index].at("flowIndex").get<ghidra::int4>(),
                                          encoded_nodes[index].at("flags").get<std::uint32_t>());
        }
        restore_state[index] = 2U;
    };
    restore_node(restore_node, 0U);
}

/// Rebuilds a portable datatype value with fresh Architecture-owned references.
/// @param descriptor Pointer-free datatype description emitted by `encode_portable_datatype`.
/// @param architecture Importing Architecture that owns the reconstructed type factory and spaces.
/// @param context Provider metadata used to resolve named types absent from the native core types.
/// @param type_cache Per-Architecture cache shared by ordinary provider type construction.
/// @param pointer_size Architecture pointer width in bytes.
/// @param declarations Receives source declarations for named provider datatypes.
/// @param depth Current recursive dependency depth, bounded to prevent pathological input.
/// @return Fresh Architecture-owned Datatype matching the portable description, or null for JSON null.
static ghidra::Datatype* decode_portable_datatype(
    const nlohmann::json& descriptor, ghidra::Architecture* architecture, const ProviderContext& context,
    std::map<std::string, ghidra::Datatype*>& type_cache, std::uint32_t pointer_size,
    std::vector<std::string>* declarations, std::uint32_t depth = 0U);

/// Resolves a unique native p-code enum name instead of the printer mnemonic, which is not one-to-one.
/// @param encoded_opcode Stable operation name stored in the portable graph.
/// @return The importing build's corresponding native opcode.
/// @throws std::invalid_argument when the name is unknown, blank, or not canonical.
[[nodiscard]] static ghidra::OpCode parse_portable_opcode(const nlohmann::json& encoded_opcode) {
    if (!encoded_opcode.is_string())
        throw std::invalid_argument("High-Pcode cache opcode must be a stable name");
    const std::string name = encoded_opcode.get<std::string>();
    const ghidra::OpCode opcode = ghidra::get_opcode(name);
    if (opcode <= 0 || opcode >= ghidra::CPUI_MAX || name != ghidra::get_opname(opcode))
        throw std::invalid_argument("High-Pcode cache references an unknown or non-canonical opcode");
    return opcode;
}

/// Reconstructs a complete native High-Pcode graph from validated cache-local IDs in a fresh Architecture.
/// @param data Empty root Funcdata already configured with its original provider prototype and symbols.
/// @param architecture Importing Architecture that owns all newly resolved pointers and types.
/// @param graph Versioned portable graph object parsed from JSON and checked by its canonical digest.
/// @param resolve_function Creates or returns a fresh function object for a stable target address.
/// @param context Providers used to resolve any named data-types referenced by graph values.
/// @param type_cache Per-Architecture provider type cache used by the normal decompiler frontend.
/// @param pointer_size Architecture pointer width in bytes.
/// @param declarations Receives source declarations required by resolved provider types.
/// @param body_ranges Exact half-open code regions captured with the cache identity.
/// @throws std::invalid_argument when graph IDs, types, spaces, opcodes, or references are invalid.
/// @throws LowlevelError when native graph ownership or linking invariants reject a record.
static void restore_portable_high_pcode_graph(
    ghidra::Funcdata& data, ghidra::Architecture* architecture, const nlohmann::json& graph,
    const std::function<ghidra::Funcdata*(const ghidra::Address&)>& resolve_function,
    const ProviderContext& context, std::map<std::string, ghidra::Datatype*>& type_cache,
    std::uint32_t pointer_size, std::vector<std::string>* declarations,
    const std::vector<FunctionCodeRange>& body_ranges) {
    // Preserve the native restoration phase in unexpected LowlevelError diagnostics; the serialized DTO itself stays
    // pointer-free and contains no exception or architecture state.
    std::string restore_stage = "validating graph header";
    try {
    if (!graph.is_object() || graph.at("schema").get<std::string>() != "recode.decompiler.high_pcode_graph" ||
        graph.at("version").get<std::uint32_t>() != high_pcode_cache_graph_version)
        throw std::invalid_argument("High-Pcode cache graph schema or version is unsupported");

    const nlohmann::json& encoded_blocks = graph.at("blocks");
    const nlohmann::json& encoded_operations = graph.at("operations");
    const nlohmann::json& encoded_varnodes = graph.at("varnodes");
    const nlohmann::json& encoded_high_variables = graph.at("highVariables");
    const nlohmann::json& encoded_edges = graph.at("edges");
    if (!encoded_blocks.is_array() || encoded_blocks.empty() || encoded_blocks.size() > 1'000'000U ||
        !encoded_operations.is_array() || encoded_operations.size() > 4'000'000U ||
        !encoded_varnodes.is_array() || encoded_varnodes.size() > 8'000'000U ||
        !encoded_high_variables.is_array() || encoded_high_variables.size() > encoded_varnodes.size() ||
        !encoded_edges.is_array() || encoded_edges.size() > 8'000'000U) {
        throw std::invalid_argument("High-Pcode cache graph has invalid or excessive record counts");
    }

    ghidra::BlockGraph& basic_blocks = data.getBasicBlocks();
    if (basic_blocks.getSize() != 0)
        throw std::invalid_argument("High-Pcode cache import requires an empty root Funcdata graph");
    restore_stage = "restoring basic blocks and CFG edges";
    std::vector<ghidra::BlockBasic*> blocks;
    blocks.reserve(encoded_blocks.size());
    for (std::size_t index = 0; index < encoded_blocks.size(); ++index) {
        const nlohmann::json& record = encoded_blocks[index];
        if (!record.is_object() || record.at("id").get<std::uint32_t>() != index)
            throw std::invalid_argument("High-Pcode cache block IDs must be dense and ordered");
        ghidra::BlockBasic* block = basic_blocks.newBlockBasic(&data);
        block->restoreFlags(record.at("flags").get<std::uint32_t>());
        block->restoreIndex(record.at("flowIndex").get<ghidra::int4>());
        const nlohmann::json& ranges = record.at("ranges");
        if (!ranges.is_array() || ranges.size() > 1'000'000U)
            throw std::invalid_argument("High-Pcode cache block ranges must be a bounded array");
        for (std::size_t range_index = 0; range_index < ranges.size(); ++range_index) {
            const nlohmann::json& range = ranges[range_index];
            const std::string range_path = "portableGraph.blocks[" + std::to_string(index) + "].ranges[" +
                                           std::to_string(range_index) + "]";
            const std::string space_name = range.at("space").get<std::string>();
            ghidra::AddrSpace* space = architecture->getSpaceByName(space_name);
            const std::uint64_t first = parse_json_address(range.at("first"), range_path + ".first");
            const std::uint64_t last = parse_json_address(range.at("last"), range_path + ".last");
            if (space == nullptr || last < first || last > space->getHighest())
                throw std::invalid_argument("High-Pcode cache block range has invalid address-space bounds");
            block->restoreCoverRange(ghidra::Range(space, first, last));
        }
        blocks.push_back(block);
    }

    std::vector<ghidra::BlockEdgeRestore> edges;
    edges.reserve(encoded_edges.size());
    for (std::size_t index = 0; index < encoded_edges.size(); ++index) {
        const nlohmann::json& record = encoded_edges[index];
        if (!record.is_object())
            throw std::invalid_argument("High-Pcode cache edge record must be an object");
        edges.push_back(ghidra::BlockEdgeRestore{record.at("source").get<std::uint32_t>(),
                                                  record.at("target").get<std::uint32_t>(),
                                                  record.at("outgoingOrdinal").get<std::uint32_t>(),
                                                  record.at("incomingOrdinal").get<std::uint32_t>(),
                                                  record.at("flags").get<std::uint32_t>()});
    }
    basic_blocks.restoreEdges(edges);
    const std::uint32_t start_block = graph.at("startBlock").get<std::uint32_t>();
    if (start_block >= blocks.size())
        throw std::invalid_argument("High-Pcode cache start block is outside the graph");
    basic_blocks.setStartBlock(blocks[start_block]);
    basic_blocks.restoreFlags(graph.at("blockGraphFlags").get<std::uint32_t>());
    for (std::size_t index = 0; index < blocks.size(); ++index)
        blocks[index]->restoreFlags(encoded_blocks[index].at("flags").get<std::uint32_t>());

    restore_stage = "creating Pcode operations";
    std::vector<ghidra::PcodeOp*> operations;
    std::vector<ghidra::OpCode> operation_codes;
    operations.reserve(encoded_operations.size());
    operation_codes.reserve(encoded_operations.size());
    for (std::size_t index = 0; index < encoded_operations.size(); ++index) {
        const nlohmann::json& record = encoded_operations[index];
        if (!record.is_object() || record.at("id").get<std::uint32_t>() != index)
            throw std::invalid_argument("High-Pcode cache operation IDs must be dense and ordered");
        const ghidra::OpCode opcode = parse_portable_opcode(record.at("opcode"));
        const std::uint32_t block_id = record.at("block").get<std::uint32_t>();
        if (block_id >= blocks.size())
            throw std::invalid_argument("High-Pcode cache operation references an invalid basic block");
        const nlohmann::json& inputs = record.at("inputs");
        if (!inputs.is_array() || inputs.size() > 4096U)
            throw std::invalid_argument("High-Pcode cache operation has an invalid input list");
        const ghidra::Address address =
            parse_graph_address(record.at("address"), architecture,
                                "portableGraph.operations[" + std::to_string(index) + "].address");
        const std::uint64_t time = parse_json_address(record.at("time"),
                                                      "portableGraph.operations[" + std::to_string(index) + "].time");
        ghidra::PcodeOp* operation = data.newOp(static_cast<ghidra::int4>(inputs.size()),
                                                ghidra::SeqNum(address, static_cast<ghidra::uintm>(time)));
        data.opSetOpcode(operation, opcode);
        operations.push_back(operation);
        operation_codes.push_back(opcode);
    }

    restore_stage = "restoring call specifications";
    std::map<std::uint32_t, ghidra::FuncCallSpecs*> call_specs_by_operation;
    for (std::size_t index = 0; index < encoded_operations.size(); ++index) {
        const nlohmann::json& record = encoded_operations[index];
        const ghidra::OpCode opcode = operation_codes[index];
        if (opcode != ghidra::CPUI_CALL && opcode != ghidra::CPUI_CALLIND) {
            continue;
        }
        ghidra::Address target;
        const nlohmann::json& target_json = record.at("callTarget");
        if (!target_json.is_null())
            target = parse_graph_address(target_json, architecture,
                                         "portableGraph.operations[" + std::to_string(index) + "].callTarget");
        auto specs = std::make_unique<ghidra::FuncCallSpecs>(operations[index], target);
        if (!target.isInvalid()) {
            ghidra::Funcdata* callee = resolve_function(target);
            if (callee == nullptr)
                throw std::invalid_argument("High-Pcode cache could not resolve a call target in the importing session");
            specs->setFuncdata(callee);
            specs->copy(callee->getFuncProto());
        }
        ghidra::FuncCallSpecs* const native_specs = specs.get();
        data.addCachedCallSpecs(native_specs);
        call_specs_by_operation.emplace(static_cast<std::uint32_t>(index), specs.release());
    }

    /// Keeps a pointer into the immutable JSON document beside its cache-local identity and native ordering fact.
    /// The pointer is only an import-time view and is never copied into the serialized graph or retained after import.
    struct VarnodeRestoreRecord final {
        /// Non-owning reference to this record in the JSON document for the duration of graph materialization.
        const nlohmann::json* json{};
        /// Dense cache-local ID used by operation operands and high-variable membership references.
        std::uint32_t id{};
        /// Original Varnode creation ordinal used to reproduce native ordering without storing a pointer.
        std::uint32_t creation_index{};
    };
    std::vector<VarnodeRestoreRecord> varnode_records;
    varnode_records.reserve(encoded_varnodes.size());
    for (std::size_t index = 0; index < encoded_varnodes.size(); ++index) {
        const nlohmann::json& record = encoded_varnodes[index];
        if (!record.is_object() || record.at("id").get<std::uint32_t>() != index)
            throw std::invalid_argument("High-Pcode cache Varnode IDs must be dense and ordered");
        varnode_records.push_back(VarnodeRestoreRecord{&record, static_cast<std::uint32_t>(index),
                                                        record.at("creationIndex").get<std::uint32_t>()});
    }
    std::ranges::sort(varnode_records, {}, &VarnodeRestoreRecord::creation_index);
    for (std::size_t index = 1; index < varnode_records.size(); ++index) {
        if (varnode_records[index - 1U].creation_index == varnode_records[index].creation_index)
            throw std::invalid_argument("High-Pcode cache Varnode creation ordinals must be unique");
    }

    restore_stage = "creating Varnodes and resolving their types";
    std::vector<ghidra::Varnode*> varnodes(encoded_varnodes.size(), nullptr);
    std::vector<std::pair<ghidra::Varnode*, std::uint32_t>> high_memberships;
    high_memberships.reserve(encoded_varnodes.size());
    std::vector<ghidra::Varnode*> untyped_varnodes;
    untyped_varnodes.reserve(encoded_varnodes.size());
    for (const VarnodeRestoreRecord& restore_record : varnode_records) {
        const nlohmann::json& record = *restore_record.json;
        const std::string kind = record.at("kind").get<std::string>();
        const std::uint32_t size = record.at("size").get<std::uint32_t>();
        if (size == 0U || size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max()))
            throw std::invalid_argument("High-Pcode cache Varnode size is invalid");
        ghidra::Datatype* type = nullptr;
        const std::string type_name = record.at("type").get<std::string>();
        const nlohmann::json& datatype_descriptor = record.at("datatype");
        type = decode_portable_datatype(datatype_descriptor, architecture, context, type_cache, pointer_size,
                                        declarations);
        if ((type == nullptr && !type_name.empty()) ||
            (type != nullptr && type->getName() != type_name))
            throw std::invalid_argument("High-Pcode cache Varnode datatype does not match its display name");
        const bool has_recorded_type = type != nullptr;

        ghidra::Varnode* varnode = nullptr;
        if (kind == "iop") {
            const std::uint32_t operation_id = record.at("operation").get<std::uint32_t>();
            if (operation_id >= operations.size())
                throw std::invalid_argument("High-Pcode cache IOP annotation references an invalid operation");
            varnode = data.newVarnodeIop(operations[operation_id]);
        } else if (kind == "fspec") {
            const std::uint32_t operation_id = record.at("operation").get<std::uint32_t>();
            const auto specs = call_specs_by_operation.find(operation_id);
            if (specs == call_specs_by_operation.end())
                throw std::invalid_argument("High-Pcode cache FSPEC annotation references a non-call operation");
            varnode = data.newVarnodeCallSpecs(specs->second);
        } else if (kind == "space") {
            const std::string space_name = record.at("space").get<std::string>();
            ghidra::AddrSpace* space = architecture->getSpaceByName(space_name);
            if (space == nullptr)
                throw std::invalid_argument("High-Pcode cache address-space selector names an unknown space");
            varnode = data.newVarnodeSpace(space);
        } else if (kind == "codeReference") {
            const ghidra::Address target = parse_graph_address(
                record.at("address"), architecture,
                "portableGraph.varnodes[" + std::to_string(restore_record.id) + "].address");
            varnode = data.newCodeRef(target);
        } else if (kind == "constant" || kind == "storage") {
            const std::string space_name = record.at("space").get<std::string>();
            ghidra::AddrSpace* space = architecture->getSpaceByName(space_name);
            const std::uint64_t offset = parse_json_address(
                record.at("offset"), "portableGraph.varnodes[" + std::to_string(restore_record.id) + "].offset");
            if (space == nullptr || offset > space->getHighest())
                throw std::invalid_argument("High-Pcode cache Varnode names an unknown or out-of-range space");
            if (kind == "constant") {
                varnode = data.newConstant(static_cast<ghidra::int4>(size), offset);
            } else {
                varnode = data.newVarnode(static_cast<ghidra::int4>(size), ghidra::Address(space, offset), type);
            }
        } else {
            throw std::invalid_argument("High-Pcode cache Varnode kind is unsupported");
        }
        if (varnode == nullptr)
            throw ghidra::LowlevelError("Native Varnode construction returned null");
        if (!has_recorded_type)
            untyped_varnodes.push_back(varnode);
        else if (kind != "iop" && kind != "fspec" && kind != "space" && type != varnode->getType())
            varnode->updateType(type, false, true);
        varnodes[restore_record.id] = varnode;
        if (!record.at("highVariable").is_null())
            high_memberships.emplace_back(varnode, record.at("highVariable").get<std::uint32_t>());
    }

    for (const VarnodeRestoreRecord& restore_record : varnode_records) {
        const nlohmann::json& record = *restore_record.json;
        const std::uint32_t flags = record.at("flags").get<std::uint32_t>();
        if ((flags & ghidra::Varnode::input) != 0U) {
            ghidra::Varnode* input = data.setInputVarnode(varnodes[restore_record.id]);
            if (input != varnodes[restore_record.id])
                throw std::invalid_argument("High-Pcode cache input Varnode overlaps a different restored value");
        }
    }

    restore_stage = "linking operation operands and outputs";
    for (std::size_t operation_id = 0; operation_id < encoded_operations.size(); ++operation_id) {
        const nlohmann::json& record = encoded_operations[operation_id];
        ghidra::PcodeOp* operation = operations[operation_id];
        const nlohmann::json& output = record.at("output");
        if (!output.is_null()) {
            const std::uint32_t output_id = output.get<std::uint32_t>();
            if (output_id >= varnodes.size())
                throw std::invalid_argument("High-Pcode cache operation has an invalid output Varnode ID");
            data.opSetOutput(operation, varnodes[output_id]);
            if (operation->getOut() != varnodes[output_id])
                throw std::invalid_argument("High-Pcode cache output Varnode conflicts with an existing definition");
        }
        const nlohmann::json& inputs = record.at("inputs");
        for (std::size_t slot = 0; slot < inputs.size(); ++slot) {
            const std::uint32_t input_id = inputs[slot].get<std::uint32_t>();
            if (input_id >= varnodes.size())
                throw std::invalid_argument("High-Pcode cache operation has an invalid input Varnode ID");
            data.opSetInput(operation, varnodes[input_id], static_cast<ghidra::int4>(slot));
            if (operation->getIn(static_cast<ghidra::int4>(slot)) != varnodes[input_id])
                throw std::invalid_argument("High-Pcode cache input Varnode requires a non-portable duplicate");
        }
        const std::uint32_t block_id = record.at("block").get<std::uint32_t>();
        const nlohmann::json& block_operations = encoded_blocks[block_id].at("operations");
        if (!block_operations.is_array() ||
            std::ranges::count_if(block_operations, [operation_id](const nlohmann::json& item) {
                return item.is_number_unsigned() && item.get<std::uint32_t>() == operation_id;
            }) != 1) {
            throw std::invalid_argument("High-Pcode cache operation membership is inconsistent with its block");
        }
        data.opInsertEnd(operation, blocks[block_id]);
        data.restoreCachedOperationState(operation, record.at("flags").get<std::uint32_t>(),
                                         record.at("additionalFlags").get<std::uint32_t>(),
                                         parse_json_address(record.at("order"), "portableGraph.operations.order"));
    }

    for (const nlohmann::json& block_record : encoded_blocks) {
        const nlohmann::json& block_operations = block_record.at("operations");
        if (!block_operations.is_array())
            throw std::invalid_argument("High-Pcode cache block operation list must be an array");
        for (const nlohmann::json& operation_id_json : block_operations) {
            const std::uint32_t operation_id = operation_id_json.get<std::uint32_t>();
            if (operation_id >= encoded_operations.size() ||
                encoded_operations[operation_id].at("block").get<std::uint32_t>() !=
                    block_record.at("id").get<std::uint32_t>()) {
                throw std::invalid_argument("High-Pcode cache block lists an operation owned by another block");
            }
        }
    }

    for (const VarnodeRestoreRecord& restore_record : varnode_records) {
        const nlohmann::json& record = *restore_record.json;
        data.restoreCachedVarnodeState(varnodes[restore_record.id], record.at("flags").get<std::uint32_t>(),
                                       record.at("additionalFlags").get<std::uint16_t>(),
                                       record.at("mergeGroup").get<std::int16_t>(),
                                       parse_json_address(record.at("consumeMask"), "portableGraph.varnodes.consumeMask"),
                                       parse_json_address(record.at("nonzeroMask"), "portableGraph.varnodes.nonzeroMask"),
                                       restore_record.creation_index);
    }
    restore_stage = "reconstructing HighVariable groups";
    data.setHighLevel();
    // Bind persistent provider symbols before coalescing cached HighVariables so symbol discovery cannot split a
    // restored SSA group while rebuilding the importing Architecture's Scope mappings.
    data.mapGlobals();
    data.restoreCachedHighVariableGroups(high_memberships);
    // HighVariable creation requires a temporary concrete type; restore intentional null types after partitioning.
    for (ghidra::Varnode* varnode : untyped_varnodes)
        varnode->updateType(nullptr);
    // High-level assignment marks Varnodes dirty while creating native groups, so restore serialized stable flags last.
    for (const VarnodeRestoreRecord& restore_record : varnode_records) {
        const nlohmann::json& record = *restore_record.json;
        data.restoreCachedVarnodeState(varnodes[restore_record.id], record.at("flags").get<std::uint32_t>(),
                                       record.at("additionalFlags").get<std::uint16_t>(),
                                       record.at("mergeGroup").get<std::int16_t>(),
                                       parse_json_address(record.at("consumeMask"), "portableGraph.varnodes.consumeMask"),
                                       parse_json_address(record.at("nonzeroMask"), "portableGraph.varnodes.nonzeroMask"),
                                       restore_record.creation_index);
    }

    restore_stage = "restoring HighVariable type state";
    std::vector<ghidra::Datatype*> high_variable_types(encoded_high_variables.size(), nullptr);
    std::vector<bool> high_variable_type_finalized(encoded_high_variables.size());
    for (std::size_t index = 0; index < encoded_high_variables.size(); ++index) {
        const nlohmann::json& record = encoded_high_variables[index];
        if (!record.is_object() || record.at("id").get<std::uint32_t>() != index)
            throw std::invalid_argument("High-Pcode cache HighVariable IDs must be dense and ordered");
        const std::string type_name = record.at("type").get<std::string>();
        const std::uint32_t type_size = record.at("size").get<std::uint32_t>();
        const bool has_type = record.at("hasType").get<bool>();
        const nlohmann::json& datatype_descriptor = record.at("datatype");
        const nlohmann::json& type_varnode_json = record.at("typeVarnode");
        if (!has_type) {
            if (!type_name.empty())
                throw std::invalid_argument("High-Pcode cache has a name for an absent HighVariable type");
            if (type_size != 0U)
                throw std::invalid_argument("High-Pcode cache has a size for an absent HighVariable type");
            if (!datatype_descriptor.is_null())
                throw std::invalid_argument("High-Pcode cache has a datatype descriptor for an absent HighVariable type");
            if (!type_varnode_json.is_null())
                throw std::invalid_argument("High-Pcode cache has a member reference for an absent HighVariable type");
        } else {
            if (type_size == 0U || type_size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max()))
                throw std::invalid_argument("High-Pcode cache HighVariable type has an invalid size");
            ghidra::Datatype* type = nullptr;
            if (!type_varnode_json.is_null()) {
                const std::uint32_t type_varnode_id = type_varnode_json.get<std::uint32_t>();
                if (type_varnode_id >= varnodes.size() || varnodes[type_varnode_id] == nullptr ||
                    encoded_varnodes[type_varnode_id].at("highVariable").get<std::uint32_t>() != index) {
                    throw std::invalid_argument("High-Pcode cache HighVariable type references an invalid member");
                }
                type = varnodes[type_varnode_id]->getType();
                // A member can have had its annotation cleared by the native HighVariable builder. Its complete
                // descriptor remains the authority for the derived type in that case.
            }
            type = decode_portable_datatype(datatype_descriptor, architecture, context, type_cache, pointer_size,
                                            declarations);
            if (type == nullptr || type->getName() != type_name ||
                type->getSize() != static_cast<ghidra::int4>(type_size) ||
                static_cast<std::uint32_t>(type->getMetatype()) != record.at("metatype").get<std::uint32_t>())
                throw std::invalid_argument("High-Pcode cache HighVariable datatype does not match its descriptor");
            high_variable_types[index] = type;
        }
        high_variable_type_finalized[index] = record.at("typeFinalized").get<bool>();
    }
    std::vector<ghidra::Funcdata::CachedHighVariableType> high_variable_type_restores;
    std::vector<bool> high_variable_type_seen(encoded_high_variables.size());
    for (const auto& [varnode, group_id] : high_memberships) {
        if (group_id >= encoded_high_variables.size())
            throw std::invalid_argument("High-Pcode cache Varnode references an invalid HighVariable ID");
        if (high_variable_type_seen[group_id])
            continue;
        high_variable_type_seen[group_id] = true;
        high_variable_type_restores.push_back(ghidra::Funcdata::CachedHighVariableType{
            varnode, high_variable_types[group_id], high_variable_type_finalized[group_id]});
    }
    if (std::ranges::find(high_variable_type_seen, false) != high_variable_type_seen.end())
        throw std::invalid_argument("High-Pcode cache includes an unreferenced HighVariable type record");
    data.restoreCachedHighVariableTypes(high_variable_type_restores);

    restore_stage = "restoring processed flow bounds and structured control flow";
    const ghidra::Address flow_start = parse_graph_address(graph.at("flowStart"), architecture,
                                                           "portableGraph.flowStart");
    const ghidra::Address flow_end = parse_graph_address(graph.at("flowEnd"), architecture,
                                                         "portableGraph.flowEnd");
    std::vector<ghidra::FlowRange> native_body_ranges;
    native_body_ranges.reserve(body_ranges.size());
    for (const FunctionCodeRange& range : body_ranges) {
        if (range.end_exclusive <= range.start)
            throw std::invalid_argument("High-Pcode cache function contains an empty body range");
        ghidra::AddrSpace* code_space = architecture->getSpaceByName(flow_start.getSpace()->getName());
        const std::uint64_t last = range.end_exclusive - 1U;
        if (code_space == nullptr || last > code_space->getHighest())
            throw std::invalid_argument("High-Pcode cache function body range exceeds its code space");
        native_body_ranges.push_back(
            ghidra::FlowRange{ghidra::Address(code_space, range.start), ghidra::Address(code_space, range.end_exclusive)});
    }
    const nlohmann::json& state_json = graph.at("functionState");
    if (!state_json.is_object())
        throw std::invalid_argument("High-Pcode cache function state must be an object");
    const ghidra::Funcdata::CachedFunctionState function_state{
        .blocks_unreachable = state_json.at("blocksUnreachable").get<bool>(),
        .blocks_generated = state_json.at("blocksGenerated").get<bool>(),
        .processing_started = state_json.at("processingStarted").get<bool>(),
        .processing_complete = state_json.at("processingComplete").get<bool>(),
        .type_recovery_on = state_json.at("typeRecoveryOn").get<bool>(),
        .type_recovery_started = state_json.at("typeRecoveryStarted").get<bool>(),
        .no_code = state_json.at("noCode").get<bool>(),
        .jump_table_recovery_on = state_json.at("jumpTableRecoveryOn").get<bool>(),
        .jump_table_recovery_disabled = state_json.at("jumpTableRecoveryDisabled").get<bool>(),
        .unimplemented_present = state_json.at("unimplementedPresent").get<bool>(),
        .bad_data_present = state_json.at("badDataPresent").get<bool>(),
        .double_precision_on = state_json.at("doublePrecisionOn").get<bool>(),
        .type_recovery_exceeded = state_json.at("typeRecoveryExceeded").get<bool>(),
        .normalization_on = state_json.at("normalizationOn").get<bool>()};
    data.markCachedGraphProcessed(graph.at("highLevelIndex").get<std::uint32_t>(),
                                  graph.at("castPhaseIndex").get<std::uint32_t>(),
                                  graph.at("cleanUpIndex").get<std::uint32_t>(),
                                  graph.at("nextVarnodeCreationIndex").get<std::uint32_t>(),
                                  function_state,
                                  flow_start, flow_end, native_body_ranges);
    restore_portable_structured_flow(data, graph.at("structure"), blocks, operations);
    } catch (const ghidra::LowlevelError& error) {
        throw ghidra::LowlevelError("Portable High-Pcode import failed while " + restore_stage + ": " + error.explain);
    }
}

/// Parses and validates the stable JSON envelope before graph restoration allocates native objects.
/// @param encoded_json Serialized cache envelope, limited to the versioned maximum byte count.
/// @return Validated function identity, original prototype, architecture identity, and portable graph snapshot.
/// @throws std::invalid_argument if the JSON syntax, schema, version, field types, or ranges are invalid.
/// @throws std::length_error if the input exceeds the supported JSON payload size.
[[nodiscard]] static HighPcodeCacheJsonPayload parse_high_pcode_cache_json(std::string_view encoded_json) {
    if (encoded_json.size() > high_pcode_cache_json_max_bytes)
        throw std::length_error("High-Pcode cache JSON exceeds the 64 MiB payload limit");

    nlohmann::json root;
    try {
        root = nlohmann::json::parse(encoded_json.begin(), encoded_json.end());
    } catch (const nlohmann::json::exception& error) {
        throw std::invalid_argument("High-Pcode cache JSON is malformed: " + std::string{error.what()});
    }
    if (!root.is_object())
        throw std::invalid_argument("High-Pcode cache JSON root must be an object");

    try {
        if (root.at("schema").get<std::string>() != high_pcode_cache_json_schema)
            throw std::invalid_argument("High-Pcode cache JSON schema is not supported");
        if (root.at("version").get<std::uint32_t>() != high_pcode_cache_json_version)
            throw std::invalid_argument("High-Pcode cache JSON version is not supported");

        const nlohmann::json& function_json = root.at("function");
        if (!function_json.is_object())
            throw std::invalid_argument("High-Pcode cache JSON function field must be an object");

        HighPcodeCacheJsonPayload payload;
        payload.function.name = function_json.at("name").get<std::string>();
        payload.function.entry = parse_json_address(function_json.at("entry"), "function.entry");
        payload.function.end = parse_json_address(function_json.at("end"), "function.end");
        if (payload.function.name.empty() || payload.function.end <= payload.function.entry)
            throw std::invalid_argument("High-Pcode cache JSON function identity is invalid");

        const nlohmann::json& body_ranges = function_json.at("bodyRanges");
        if (!body_ranges.is_array())
            throw std::invalid_argument("High-Pcode cache JSON bodyRanges field must be an array");
        payload.function.body_ranges.reserve(body_ranges.size());
        for (std::size_t index = 0; index < body_ranges.size(); ++index) {
            const nlohmann::json& range_json = body_ranges[index];
            if (!range_json.is_object())
                throw std::invalid_argument("High-Pcode cache JSON body range must be an object");
            const std::string range_path = "function.bodyRanges[" + std::to_string(index) + "]";
            FunctionCodeRange range;
            range.start = parse_json_address(range_json.at("start"), range_path + ".start");
            range.end_exclusive = parse_json_address(range_json.at("endExclusive"), range_path + ".endExclusive");
            if (range.end_exclusive <= range.start)
                throw std::invalid_argument("High-Pcode cache JSON body range must be non-empty");
            payload.function.body_ranges.push_back(range);
        }

        const nlohmann::json& instruction_starts = function_json.at("instructionStarts");
        if (!instruction_starts.is_array())
            throw std::invalid_argument("High-Pcode cache JSON instructionStarts field must be an array");
        payload.function.instruction_starts.reserve(instruction_starts.size());
        for (std::size_t index = 0; index < instruction_starts.size(); ++index) {
            payload.function.instruction_starts.push_back(parse_json_address(
                instruction_starts[index], "function.instructionStarts[" + std::to_string(index) + "]"));
        }

        payload.architecture_fingerprint = root.at("architectureFingerprint").get<std::string>();
        if (payload.architecture_fingerprint.size() != 64U)
            throw std::invalid_argument("High-Pcode cache JSON architecture fingerprint is invalid");
        payload.portable_graph = root.at("portableGraph");
        if (!payload.portable_graph.is_object())
            throw std::invalid_argument("High-Pcode cache JSON portableGraph field must be an object");
        payload.portable_graph_digest = root.at("portableGraphDigest").get<std::string>();
        if (payload.portable_graph_digest.size() != 64U ||
            recode::core::sha256_digest_hex(payload.portable_graph.dump()) != payload.portable_graph_digest) {
            throw std::invalid_argument("High-Pcode cache JSON portable graph digest does not match its contents");
        }
        payload.root_prototype = parse_provider_prototype(root.at("rootPrototype"));
        return payload;
    } catch (const nlohmann::json::exception& error) {
        throw std::invalid_argument("High-Pcode cache JSON has an invalid field: " + std::string{error.what()});
    }
}

/// Summarizes visible warning and error comments in generated C source.
struct OutputDiagnosticCommentCounts final {
    /// Number of block comments rendered as warnings.
    std::uint64_t warning_count{};
    /// Number of block comments rendered as errors.
    std::uint64_t error_count{};
    /// Exact warning bodies needed to backfill any source path that bypasses Funcdata warning helpers.
    std::vector<std::string> warning_bodies;
    /// Exact error bodies, which are always mirrored to mandatory ERROR telemetry.
    std::vector<std::string> error_bodies;
};

/// Counts visible warning and error comments while ignoring string and character literals.
/// @param source Generated C source whose visible diagnostics are reconciled with structured telemetry.
/// @return Number of warning and error block comments found in actual source comments.
[[nodiscard]] static OutputDiagnosticCommentCounts count_output_diagnostic_comments(std::string_view source) {
    OutputDiagnosticCommentCounts counts;
    std::size_t index{};
    while (index < source.size()) {
        // Skip quoted text so a string literal containing comment syntax cannot inflate output diagnostics.
        if (source[index] == '"' || source[index] == '\'') {
            const char delimiter = source[index++];
            bool escaped = false;
            while (index < source.size()) {
                const char value = source[index++];
                if (escaped) {
                    escaped = false;
                } else if (value == '\\') {
                    escaped = true;
                } else if (value == delimiter) {
                    break;
                }
            }
            continue;
        }
        // Line comments are not native warning comments and cannot contain a block-comment boundary.
        if (source[index] == '/' && index + 1U < source.size() && source[index + 1U] == '/') {
            const auto line_end = source.find('\n', index + 2U);
            index = line_end == std::string_view::npos ? source.size() : line_end + 1U;
            continue;
        }
        // Inspect only actual block-comment bodies because these are how PrintC emits warning diagnostics.
        if (source[index] == '/' && index + 1U < source.size() && source[index + 1U] == '*') {
            const auto comment_end = source.find("*/", index + 2U);
            if (comment_end == std::string_view::npos)
                break;
            std::size_t content = index + 2U;
            while (content < comment_end && std::isspace(static_cast<unsigned char>(source[content])))
                ++content;
            const auto body = source.substr(content, comment_end - content);
            if (body.starts_with("WARNING") || body.starts_with("DISPLAY WARNING")) {
                ++counts.warning_count;
                counts.warning_bodies.emplace_back(body);
            } else if (body.starts_with("ERROR") || body.starts_with("DISPLAY ERROR") || body.starts_with("FATAL")) {
                ++counts.error_count;
                counts.error_bodies.emplace_back(body);
            }
            index = comment_end + 2U;
            continue;
        }
        ++index;
    }
    return counts;
}

/// Stores bounded shape counts for C source without retaining source text in ordinary telemetry.
struct CRenderQuality final {
    /// Number of lines in generated source, including a final unterminated line.
    std::uint64_t line_count{};
    /// Number of statement terminators outside comments and literals.
    std::uint64_t statement_count{};
    /// Number of declaration-like type tokens in generated source.
    std::uint64_t declaration_token_count{};
    /// Number of labels, goto statements, switch statements, and switch cases.
    std::uint64_t label_count{};
    std::uint64_t goto_count{};
    std::uint64_t switch_count{};
    std::uint64_t switch_case_count{};
    /// Number of identifier-led call-like expressions, including a small number of declaration false positives.
    std::uint64_t call_like_count{};
    /// Number of explicit native `undefined` type spellings in output.
    std::uint64_t undefined_type_count{};
    /// Number of cast-like type tokens immediately following an opening parenthesis.
    std::uint64_t cast_like_count{};
    /// Number of C block or line comments outside string and character literals.
    std::uint64_t comment_count{};
};

/// Counts readable source-shape indicators while skipping comments and quoted literals.
/// @param source Generated C text whose complexity is summarized as numeric attributes.
/// @return Approximate source shape counts; no source body is copied into telemetry.
[[nodiscard]] static CRenderQuality count_c_render_quality(std::string_view source) {
    CRenderQuality result;
    result.line_count = static_cast<std::uint64_t>(std::ranges::count(source, '\n')) +
                        static_cast<std::uint64_t>(!source.empty() && source.back() != '\n');
    constexpr std::array<std::string_view, 12> declaration_tokens{
        "void", "char", "short", "int", "long", "float", "double", "struct", "union", "enum", "typedef",
        "undefined"};
    constexpr std::array<std::string_view, 4> cast_tokens{"char", "int", "long", "undefined"};
    constexpr std::array<std::string_view, 5> non_call_tokens{"if", "while", "for", "switch", "sizeof"};
    std::string_view previous_identifier;
    std::size_t index{};
    while (index < source.size()) {
        if (source[index] == '"' || source[index] == '\'') {
            const char delimiter = source[index++];
            bool escaped = false;
            while (index < source.size()) {
                const char value = source[index++];
                if (escaped)
                    escaped = false;
                else if (value == '\\')
                    escaped = true;
                else if (value == delimiter)
                    break;
            }
            previous_identifier = {};
            continue;
        }
        if (source[index] == '/' && index + 1U < source.size() && source[index + 1U] == '/') {
            ++result.comment_count;
            const auto end = source.find('\n', index + 2U);
            index = end == std::string_view::npos ? source.size() : end;
            previous_identifier = {};
            continue;
        }
        if (source[index] == '/' && index + 1U < source.size() && source[index + 1U] == '*') {
            ++result.comment_count;
            const auto end = source.find("*/", index + 2U);
            index = end == std::string_view::npos ? source.size() : end + 2U;
            previous_identifier = {};
            continue;
        }
        const auto character = static_cast<unsigned char>(source[index]);
        if (std::isalpha(character) || character == '_') {
            const std::size_t start = index++;
            while (index < source.size()) {
                const auto next = static_cast<unsigned char>(source[index]);
                if (!std::isalnum(next) && next != '_')
                    break;
                ++index;
            }
            const std::string_view token = source.substr(start, index - start);
            if (std::ranges::find(declaration_tokens, token) != declaration_tokens.end())
                ++result.declaration_token_count;
            if (token == "undefined")
                ++result.undefined_type_count;
            if (token == "goto")
                ++result.goto_count;
            if (token == "switch")
                ++result.switch_count;
            if (token == "case" || token == "default")
                ++result.switch_case_count;
            previous_identifier = token;
            continue;
        }
        if (source[index] == ';')
            ++result.statement_count;
        if (source[index] == ':' && !previous_identifier.empty())
            ++result.label_count;
        if (source[index] == '(' && !previous_identifier.empty()) {
            if (std::ranges::find(cast_tokens, previous_identifier) != cast_tokens.end())
                ++result.cast_like_count;
            if (std::ranges::find(non_call_tokens, previous_identifier) == non_call_tokens.end())
                ++result.call_like_count;
        }
        if (!std::isspace(character))
            previous_identifier = {};
        ++index;
    }
    return result;
}

/// Formats an address-space offset as unsigned hexadecimal text for readable telemetry attributes.
/// @param offset Address offset to render without narrowing it to a signed integer.
/// @return Lowercase `0x`-prefixed hexadecimal offset.
[[nodiscard]] static std::string hex_offset(std::uint64_t offset) {
    std::ostringstream text;
    text << "0x" << std::hex << offset;
    return text.str();
}

/// Returns the stable numeric encoding of a canonical p-code opcode.
[[nodiscard]] constexpr std::uint32_t opcode_value(recode::core::PcodeOpcode opcode) noexcept {
    return std::to_underlying(opcode);
}

/// Emits a bounded full-stage snapshot only for an explicitly targeted decompiler TRACE diagnostic.
[[nodiscard]] static bool trace_details_enabled() noexcept {
    static const bool enabled = [] {
        const char* configured = std::getenv("RECODE_DECOMPILER_TRACE_DETAILS");
        if (configured == nullptr)
            return false;
        const std::string_view value{configured};
        const auto equals_ascii_case_insensitive = [](std::string_view candidate, std::string_view expected) {
            return candidate.size() == expected.size() &&
                   std::equal(candidate.begin(), candidate.end(), expected.begin(), [](unsigned char left,
                                                                                       unsigned char right) {
                       const auto lower = [](unsigned char character) {
                           return character >= 'A' && character <= 'Z'
                                      ? static_cast<unsigned char>(character + ('a' - 'A'))
                                      : character;
                       };
                       return lower(left) == lower(right);
                   });
        };
        return value == "1" || equals_ascii_case_insensitive(value, "true") ||
               equals_ascii_case_insensitive(value, "yes") || equals_ascii_case_insensitive(value, "on");
    }();
    return enabled;
}

/// Emits a bounded full-stage snapshot only when decompiler TRACE and explicit detail logging are enabled.
static void trace_stage_snapshot(std::string_view stage, std::string_view snapshot,
                                 const FunctionDescription& function) {
    if (!telemetry::enabled(telemetry::Severity::trace, "decompiler") || !trace_details_enabled()) {
        return;
    }

    try {
        constexpr std::size_t snapshot_limit = 64U * 1024U;
        const std::size_t captured_size = std::min(snapshot.size(), snapshot_limit);
        telemetry::Span snapshot_span{"decompiler.trace.snapshot", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "decompiler"};
        snapshot_span.attribute("recode.function.name", function.name.substr(0, 256));
        snapshot_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        snapshot_span.attribute("recode.decompiler.snapshot.stage", stage);
        snapshot_span.attribute("recode.decompiler.snapshot.source_bytes", static_cast<std::int64_t>(snapshot.size()));
        snapshot_span.attribute("recode.decompiler.snapshot.captured_bytes",
                                static_cast<std::int64_t>(captured_size));
        snapshot_span.attribute("recode.decompiler.snapshot.truncated", captured_size != snapshot.size());
        std::string message;
        message.reserve(captured_size + stage.size() + 64U);
        message.append(stage);
        message.append(" snapshot\n");
        message.append(snapshot.substr(0, captured_size));
        const bool truncated = captured_size != snapshot.size();
        if (truncated) {
            message.append("\n...[truncated ");
            message.append(std::to_string(snapshot.size() - captured_size));
            message.append(" trailing bytes]");
        }

        telemetry::log(
            telemetry::Severity::trace, "decompiler", message,
            std::array{telemetry::Field{"recode.decompiler.stage", std::string{stage}},
                       telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                       telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                       telemetry::Field{"recode.decompiler.snapshot_bytes", static_cast<std::int64_t>(snapshot.size())},
                       telemetry::Field{"recode.decompiler.snapshot_truncated", truncated}});
        snapshot_span.result(truncated ? "captured_truncated" : "captured");
    } catch (...) {
        telemetry::log_required(
            telemetry::Severity::warning, "decompiler", "Decompiler stage snapshot could not be constructed",
            std::array{telemetry::Field{"recode.diagnostic.code", "decompiler.snapshot_capture_failed"},
                       telemetry::Field{"recode.diagnostic.scope", "telemetry"},
                       telemetry::Field{"recode.diagnostic.origin", std::string{stage}},
                       telemetry::Field{"recode.diagnostic.severity", "WARN"},
                       telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                       telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)}});
    }
}

/// Checks one provider storage record before it is converted to native
/// VarnodeData. Non-empty spaces and non-zero, non-wrapping ranges are
/// required because the native engine cannot represent malformed varnodes.
static void validate_storage(const Storage& storage, std::string_view context) {
    if (storage.space.empty() || storage.size == 0) {
        throw ghidra::BadDataError(std::string(context) + " has an empty space or zero size");
    }
    if (storage.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
        throw ghidra::BadDataError(std::string(context) + " exceeds the native varnode size limit");
    }
    // Constant-space offsets are values, not byte addresses, and may use the
    // full uint64 range without making the represented varnode wrap.
    if (storage.space.name() != "const" &&
        storage.offset > std::numeric_limits<std::uint64_t>::max() - (storage.size - 1U)) {
        throw ghidra::BadDataError(std::string(context) + " address range overflows");
    }
}

/// Validates the provider input count against the native p-code operation
/// contract before `validate_instruction` accepts the record.
static void validate_provider_pcode_arity(const PcodeOperation& operation);

/// Validates one complete provider instruction at the frontend boundary.
/// Opcode values are checked before the native enum cast, while every storage
/// range and the instruction end address are checked for representability.
/// This is the provider-side equivalent of the bounds assumptions in
/// `Ghidra/Features/Decompiler/src/decompile/cpp/translate.cc`.
static void validate_instruction(const Instruction& instruction, std::uint64_t requested_address) {
    if (instruction.address != requested_address) {
        throw ghidra::BadDataError("Provider returned an instruction at a different address");
    }
    if (instruction.length == 0 ||
        instruction.length > static_cast<std::size_t>(std::numeric_limits<ghidra::int4>::max()) ||
        requested_address > std::numeric_limits<std::uint64_t>::max() - instruction.length) {
        throw ghidra::BadDataError("Provider returned an invalid instruction length or overflowing address");
    }
    for (const PcodeOperation& operation : instruction.pcode) {
        if (opcode_value(operation.opcode) == 0 ||
            opcode_value(operation.opcode) >= static_cast<std::uint32_t>(ghidra::CPUI_MAX)) {
            throw ghidra::BadDataError("Provider returned an invalid p-code opcode");
        }
        validate_provider_pcode_arity(operation);
        if (operation.output) {
            validate_storage(*operation.output, "P-code output");
        }
        if (operation.inputs.size() > static_cast<std::size_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw ghidra::BadDataError("P-code input count exceeds the native limit");
        }
        for (const Storage& input : operation.inputs) {
            validate_storage(input, "P-code input");
        }
    }
}

/// Returns whether a legacy LOAD/STORE constant selector names the supplied
/// memory space. `memory_space` is the canonical frontend field, but the old
/// selector is accepted without dropping a real constant address.
static bool has_matching_memory_selector(const PcodeOperation& operation, ghidra::AddrSpace* memory_space,
                                         const ghidra::Translate* translator) {
    if (operation.inputs.empty() || operation.inputs.front().space.name() != "const") {
        return false;
    }
    const ghidra::Address encoded_space = translator->createConstFromSpace(memory_space);
    return operation.inputs.front().offset == encoded_space.getOffset();
}

/// Checks a provider storage range against the actual native address space
/// limit after its name has been resolved.
static void validate_space_range(const Storage& storage, ghidra::AddrSpace* space, std::string_view context) {
    if (space->getType() == ghidra::IPTR_CONSTANT) {
        return;
    }
    if (storage.offset > space->getHighest() || storage.size - 1U > space->getHighest() - storage.offset) {
        throw ghidra::BadDataError(std::string(context) + " exceeds its address space");
    }
}

/// Returns one provider storage sequence while rejecting ambiguous single and
/// split representations. Ordered sequences use the native decompiler's
/// most-significant-to-least-significant convention from `translate.cc`.
static std::vector<Storage> provider_storage_sequence(const std::optional<Storage>& single,
                                                      const std::vector<Storage>& ordered, std::string_view context) {
    if (single && !ordered.empty()) {
        throw ghidra::BadDataError(std::string(context) + " specifies both one storage location and ordered pieces");
    }
    if (!ordered.empty()) {
        return ordered;
    }
    if (single) {
        return {*single};
    }
    return {};
}

/// Validates provider input counts before the native `PcodeEmitFd::dump`
/// implementation can index its `vars` array. The fixed arities mirror the
/// operation contracts in `typeop.cc`; CALL-like and metadata operations retain
/// their original variable-tail forms. LOAD/STORE use one fewer public operand
/// when `memory_space` carries the address-space selector, while a matching
/// leading constant remains accepted for compatibility with native p-code.
/// The frontend rejects malformed records before native emission, preserving
/// the provider boundary's diagnostic rather than exposing a native crash.
/// Original indexing boundary: `Ghidra/Features/Decompiler/src/decompile/cpp/funcdata.cc`,
/// `PcodeEmitFd::dump`, and `translate.cc`, `PcodeEmit::dump` callers.
static void validate_provider_pcode_arity(const PcodeOperation& operation) {
    const auto opname = [&] {
        return std::string(ghidra::get_opname(static_cast<ghidra::OpCode>(opcode_value(operation.opcode))));
    };
    const auto fail_exact = [&](std::size_t expected) {
        if (operation.inputs.size() != expected) {
            throw ghidra::BadDataError("Provider p-code " + opname() + " has " +
                                       std::to_string(operation.inputs.size()) + " inputs; expected " +
                                       std::to_string(expected));
        }
    };
    const auto fail_minimum = [&](std::size_t expected) {
        if (operation.inputs.size() < expected) {
            throw ghidra::BadDataError("Provider p-code " + opname() + " has " +
                                       std::to_string(operation.inputs.size()) + " inputs; expected at least " +
                                       std::to_string(expected));
        }
    };
    const auto fail_memory = [&](std::size_t canonical, std::size_t native) {
        if (!operation.memory_space) {
            fail_exact(native);
            return;
        }
        if (operation.inputs.size() == canonical) {
            return;
        }
        if (operation.inputs.size() == native && !operation.inputs.front().space.empty() &&
            operation.inputs.front().space.name() == "const") {
            return;
        }
        throw ghidra::BadDataError("Provider p-code " + opname() + " has " + std::to_string(operation.inputs.size()) +
                                   " inputs; expected " + std::to_string(canonical) + " canonical operands or " +
                                   std::to_string(native) + " operands with a leading constant-space selector");
    };

    switch (static_cast<ghidra::OpCode>(opcode_value(operation.opcode))) {
        case ghidra::CPUI_COPY:
            fail_exact(1);
            break;
        case ghidra::CPUI_LOAD:
            fail_memory(1, 2);
            break;
        case ghidra::CPUI_STORE:
            fail_memory(2, 3);
            break;
        case ghidra::CPUI_BRANCH:
        case ghidra::CPUI_BRANCHIND:
            fail_exact(1);
            break;
        case ghidra::CPUI_CBRANCH:
            fail_exact(2);
            break;
        case ghidra::CPUI_CALL:
        case ghidra::CPUI_CALLIND:
        case ghidra::CPUI_CALLOTHER:
        case ghidra::CPUI_RETURN:
        case ghidra::CPUI_MULTIEQUAL:
        case ghidra::CPUI_CPOOLREF:
        case ghidra::CPUI_NEW:
            fail_minimum(1);
            break;
        case ghidra::CPUI_INDIRECT:
        case ghidra::CPUI_PIECE:
        case ghidra::CPUI_SUBPIECE:
        case ghidra::CPUI_PTRSUB:
            fail_exact(2);
            break;
        case ghidra::CPUI_PTRADD:
        case ghidra::CPUI_SEGMENTOP:
        case ghidra::CPUI_INSERT:
        case ghidra::CPUI_ZPULL:
        case ghidra::CPUI_SPULL:
            fail_exact(3);
            break;
        case ghidra::CPUI_INT_EQUAL:
        case ghidra::CPUI_INT_NOTEQUAL:
        case ghidra::CPUI_INT_SLESS:
        case ghidra::CPUI_INT_SLESSEQUAL:
        case ghidra::CPUI_INT_LESS:
        case ghidra::CPUI_INT_LESSEQUAL:
        case ghidra::CPUI_INT_ADD:
        case ghidra::CPUI_INT_SUB:
        case ghidra::CPUI_INT_CARRY:
        case ghidra::CPUI_INT_SCARRY:
        case ghidra::CPUI_INT_SBORROW:
        case ghidra::CPUI_INT_XOR:
        case ghidra::CPUI_INT_AND:
        case ghidra::CPUI_INT_OR:
        case ghidra::CPUI_INT_LEFT:
        case ghidra::CPUI_INT_RIGHT:
        case ghidra::CPUI_INT_SRIGHT:
        case ghidra::CPUI_INT_MULT:
        case ghidra::CPUI_INT_DIV:
        case ghidra::CPUI_INT_SDIV:
        case ghidra::CPUI_INT_REM:
        case ghidra::CPUI_INT_SREM:
        case ghidra::CPUI_BOOL_XOR:
        case ghidra::CPUI_BOOL_AND:
        case ghidra::CPUI_BOOL_OR:
        case ghidra::CPUI_FLOAT_EQUAL:
        case ghidra::CPUI_FLOAT_NOTEQUAL:
        case ghidra::CPUI_FLOAT_LESS:
        case ghidra::CPUI_FLOAT_LESSEQUAL:
        case ghidra::CPUI_FLOAT_ADD:
        case ghidra::CPUI_FLOAT_DIV:
        case ghidra::CPUI_FLOAT_MULT:
        case ghidra::CPUI_FLOAT_SUB:
            fail_exact(2);
            break;
        case ghidra::CPUI_INT_ZEXT:
        case ghidra::CPUI_INT_SEXT:
        case ghidra::CPUI_INT_2COMP:
        case ghidra::CPUI_INT_NEGATE:
        case ghidra::CPUI_BOOL_NEGATE:
        case ghidra::CPUI_FLOAT_NAN:
        case ghidra::CPUI_FLOAT_NEG:
        case ghidra::CPUI_FLOAT_ABS:
        case ghidra::CPUI_FLOAT_SQRT:
        case ghidra::CPUI_FLOAT_INT2FLOAT:
        case ghidra::CPUI_FLOAT_FLOAT2FLOAT:
        case ghidra::CPUI_FLOAT_TRUNC:
        case ghidra::CPUI_FLOAT_CEIL:
        case ghidra::CPUI_FLOAT_FLOOR:
        case ghidra::CPUI_FLOAT_ROUND:
        case ghidra::CPUI_CAST:
        case ghidra::CPUI_POPCOUNT:
        case ghidra::CPUI_LZCOUNT:
            fail_exact(1);
            break;
        default:
            throw ghidra::BadDataError("Provider p-code opcode has no native arity contract: " +
                                       std::to_string(opcode_value(operation.opcode)));
    }
}

/// Converts a native address into a stable textual address-space/offset identity.
/// @param address Native address captured before its owning Funcdata graph is released.
/// @return Stable address identity, or `unknown` when the native address is invalid.
static std::string native_address_identity(const ghidra::Address& address) {
    if (address.isInvalid() || address.getSpace() == nullptr)
        return "unknown";
    return std::string{address.getSpace()->getName()} + "." + std::to_string(address.getOffset());
}

/// Builds the same ordered storage/scope identity used by native HighSymbol varnode provenance.
/// @param symbol Native symbol whose map entries define its storage and use scope.
/// @return Length-prefixed identity that remains independent of native pointers and entry ordering.
static std::string native_high_symbol_identity(const ghidra::Symbol& symbol) {
    std::vector<std::string> entry_identities;
    entry_identities.reserve(static_cast<std::size_t>(symbol.numEntries()));
    for (ghidra::int4 index = 0; index < symbol.numEntries(); ++index) {
        const ghidra::SymbolEntry* entry = symbol.getMapEntry(index);
        if (entry->isDynamic()) {
            const auto* dynamic = static_cast<const ghidra::DynamicEntry*>(entry);
            entry_identities.push_back("dynamic." + native_address_identity(entry->getFirstUseAddress()) + "." +
                                       std::to_string(dynamic->getHash()));
        } else {
            const auto* mapped = static_cast<const ghidra::MapEntry*>(entry);
            entry_identities.push_back("mapped." + native_address_identity(mapped->getAddr()) + "." +
                                       std::to_string(mapped->getSize()) + "." +
                                       native_address_identity(entry->getFirstUseAddress()));
        }
    }
    std::ranges::sort(entry_identities);
    std::string identity;
    for (const auto& entry_identity : entry_identities) {
        identity.append(std::to_string(entry_identity.size()));
        identity.push_back('.');
        identity.append(entry_identity);
        identity.push_back('.');
    }
    return identity;
}

/// Captures mapped function locals independently of whether Clang emitted a selectable variable token.
/// @param data Live native function scope whose HighSymbols are still owned by Funcdata.
/// @param result Output record that receives portable local names, storage, and first-use scope.
/// @post Every representable mapped local is copied once; parameters and non-local address spaces are excluded.
static void capture_native_local_symbols(const ghidra::Funcdata& data, DecompilationResult& result) {
    result.recovered_variables.clear();
    const ghidra::ScopeLocal* scope = data.getScopeLocal();
    if (scope == nullptr)
        return;

    std::set<const ghidra::Symbol*> captured_symbols;
    for (auto iterator = scope->begin(); iterator != scope->end(); ++iterator) {
        const ghidra::MapEntry* mapped_entry = *iterator;
        if (mapped_entry == nullptr)
            continue;
        const ghidra::Symbol* symbol = mapped_entry->getSymbol();
        if (symbol == nullptr || symbol->getCategory() == ghidra::Symbol::function_parameter ||
            symbol->getName().empty() || symbol->getType() == nullptr || symbol->getType()->getSize() <= 0 ||
            !captured_symbols.insert(symbol).second)
            continue;

        recode::core::VariableDescription variable;
        variable.id = recode::core::EntityId{native_high_symbol_identity(*symbol)};
        variable.name = symbol->getName();
        variable.type = recode::core::DataTypeId{symbol->getType()->getName()};
        variable.source = "native-high-symbol";
        variable.isolated = symbol->isIsolated();
        for (ghidra::int4 index = 0; index < symbol->numEntries(); ++index) {
            const ghidra::SymbolEntry* entry = symbol->getMapEntry(index);
            // Dynamic-only entries have no addressable storage for the mapped-local type provider.
            if (entry->isDynamic() || entry->getSize() <= 0)
                continue;
            const auto* storage_entry = static_cast<const ghidra::MapEntry*>(entry);
            const ghidra::Address& address = storage_entry->getAddr();
            if (address.isInvalid() || address.getSpace() == nullptr)
                continue;
            const std::string space_name = address.getSpace()->getName();
            if (space_name != "stack" && space_name != "register" && space_name != "unique")
                continue;
            const auto storage_size = static_cast<std::uint32_t>(entry->getSize());
            const recode::core::StorageLocation storage{space_name, address.getOffset(), storage_size};
            if (!std::ranges::contains(variable.storage.pieces, storage))
                variable.storage.pieces.push_back(storage);
            const ghidra::Address first_use = entry->getFirstUseAddress();
            if (!variable.first_use_address && !first_use.isInvalid())
                variable.first_use_address = first_use.getOffset();
        }
        if (!variable.storage.pieces.empty())
            result.recovered_variables.push_back(std::move(variable));
    }
}

/// Copies the live native Funcdata provenance graph into stable value records.
///
/// Original sources: `Ghidra/Features/Decompiler/src/decompile/cpp/funcdata.cc`
/// (`Funcdata::beginOpAll`, `Funcdata::beginLoc`) and
/// `Ghidra/Features/Decompiler/src/decompile/cpp/prettyprint.cc`
/// (`EmitMarkup::tagVariable`, `EmitMarkup::tagOp`), plus `database.cc`
/// (`ScopeLocal` storage mappings). Sequence time is deliberately retained as
/// the cross-representation key for Clang `opref`; mapped local declarations
/// are also captured directly because array accesses need not emit a variable token.
static void capture_native_provenance(const ghidra::Funcdata& data, DecompilationResult& result) {
    result.pcode_provenance.clear();
    result.varnode_provenance.clear();
    result.recovered_variables.clear();
    result.high_control_flow_blocks.clear();
    result.high_control_flow_edges.clear();

    // Funcdata owns the basic graph used by its High P-Code operations. Function-local
    // vector positions provide IDs so edges and phi operands remain portable after release.
    const ghidra::BlockGraph& graph = data.getBasicBlocks();
    std::unordered_map<const ghidra::FlowBlock*, std::uint32_t> block_ids;
    block_ids.reserve(static_cast<std::size_t>(graph.getSize()));
    for (ghidra::int4 index = 0; index < graph.getSize(); ++index) {
        const auto block_id = static_cast<std::uint32_t>(index);
        const ghidra::FlowBlock* flow_block = graph.getBlock(index);
        block_ids.emplace(flow_block, block_id);
        const auto* block = static_cast<const ghidra::BlockBasic*>(flow_block);
        HighControlFlowBlockProvenance snapshot;
        snapshot.id = block_id;
        const ghidra::Address entry_address = block->getEntryAddr();
        if (!entry_address.isInvalid() && entry_address.getSpace() != nullptr) {
            snapshot.address_space = entry_address.getSpace()->getName();
            snapshot.entry_address = entry_address.getOffset();
        }
        result.high_control_flow_blocks.push_back(std::move(snapshot));
    }
    for (ghidra::int4 index = 0; index < graph.getSize(); ++index) {
        const auto* block = static_cast<const ghidra::FlowBlock*>(graph.getBlock(index));
        const auto* basic_block = static_cast<const ghidra::BlockBasic*>(block);
        const ghidra::PcodeOp* terminator = basic_block->lastOp();
        for (ghidra::int4 outgoing = 0; outgoing < block->sizeOut(); ++outgoing) {
            const ghidra::FlowBlock* target = block->getOut(outgoing);
            const auto target_id = block_ids.find(target);
            const auto incoming = block->getOutRevIndex(outgoing);
            if (target_id == block_ids.end() || incoming < 0 || incoming >= target->sizeIn() ||
                target->getIn(incoming) != block)
                throw std::logic_error("Native High CFG edge has inconsistent endpoint slots");
            HighControlFlowEdgeProvenance edge{
                static_cast<std::uint32_t>(index),    target_id->second,
                static_cast<std::uint32_t>(outgoing), static_cast<std::uint32_t>(incoming),
                block->isBackEdgeOut(outgoing),       block->isLoopOut(outgoing),
                block->isIrreducibleOut(outgoing),    block->isGotoOut(outgoing),
                block->isLoopExitOut(outgoing),       block->isDefaultBranch(outgoing),
            };

            // Ghidra's output ordering and PcodeOp polarity flags are separate contracts. Preserve both
            // so later guard analysis can normalize them with the original condition Varnode in hand.
            if (terminator != nullptr && terminator->code() == ghidra::CPUI_CBRANCH) {
                if (terminator->numInput() > 1 && terminator->getIn(1) != nullptr) {
                    edge.condition_state = recode::core::DecompilationHighControlFlowConditionState::cbranch;
                    edge.branch_condition_value = static_cast<std::uint32_t>(terminator->getIn(1)->getCreateIndex());
                    edge.condition_boolean_flip = terminator->isBooleanFlip();
                    edge.fallthrough_when_true = terminator->isFallthruTrue();
                    const ghidra::FlowBlock* true_output = basic_block->getTrueOut();
                    const ghidra::FlowBlock* false_output = basic_block->getFalseOut();
                    if (true_output != nullptr && false_output != nullptr && true_output != false_output) {
                        if (target == true_output)
                            edge.native_true_edge = true;
                        else if (target == false_output)
                            edge.native_true_edge = false;
                    }
                }
            } else if ((terminator == nullptr || terminator->code() != ghidra::CPUI_BRANCHIND) &&
                       block->sizeOut() <= 1) {
                // A single-successor direct/fall-through block has no captured CBRANCH predicate. Indirect
                // branches and multi-target dispatches remain unknown even if the current CFG is narrow.
                edge.condition_state = recode::core::DecompilationHighControlFlowConditionState::no_condition;
            }
            result.high_control_flow_edges.push_back(std::move(edge));
        }
    }

    for (auto iter = data.beginLoc(); iter != data.endLoc(); ++iter) {
        const ghidra::Varnode* varnode = *iter;
        VarnodeProvenance snapshot;
        snapshot.create_index = varnode->getCreateIndex();
        snapshot.space = varnode->getSpace() == nullptr ? std::string{} : varnode->getSpace()->getName();
        snapshot.offset = varnode->getOffset();
        snapshot.size = static_cast<std::uint32_t>(varnode->getSize());
        if (snapshot.space == "iop") {
            // iop stores a native PcodeOp pointer; resolve it while the Funcdata graph is alive so persistence can use
            // the operation's stable sequence number instead of process-specific address bits.
            if (const ghidra::PcodeOp* referenced = ghidra::PcodeOp::getOpFromConst(varnode->getAddr());
                referenced != nullptr)
                snapshot.referenced_operation = referenced->getTime();
        }
        if (const ghidra::PcodeOp* definition = varnode->getDef(); definition != nullptr) {
            snapshot.defining_op = definition->getTime();
        }
        if (!varnode->isFree()) {
            // Some transient SSA Varnodes intentionally have no HighVariable;
            // the native accessor reports that state with LowlevelError rather
            // than a nullable result, so provenance capture must not alter
            // successful decompilation of those graphs.
            try {
                ghidra::HighVariable* high = varnode->getHigh();
                if (high != nullptr) {
                    if (ghidra::Symbol* symbol = high->getSymbol(); symbol != nullptr) {
                        snapshot.high_variable_name = symbol->getName();
                        if (const ghidra::SymbolEntry* selected_entry = high->getSymbolEntry();
                            selected_entry != nullptr && !selected_entry->isDynamic()) {
                            const ghidra::Address& first_use = selected_entry->getFirstUseAddress();
                            if (!first_use.isInvalid())
                                snapshot.symbol_first_use_address = first_use.getOffset();
                        }
                        // A HighSymbol may cover several storage ranges, so sort and length-prefix every entry to
                        // preserve merge identity without depending on map order or ambiguous delimiters.
                        snapshot.stable_symbol_identity = native_high_symbol_identity(*symbol);
                        if (snapshot.stable_symbol_identity.empty()) {
                            // A dynamic symbol can lack a stored entry while the symbol map is being assembled;
                            // Ghidra's DFG hash then supplies its stable PC-plus-identity fallback.
                            const ghidra::Varnode* representative = high->getNameRepresentative();
                            if (representative != nullptr) {
                                ghidra::DynamicHash dynamic_hash;
                                // The native API keeps a mutable Funcdata signature although this hash reads its graph.
                                dynamic_hash.uniqueHash(representative, const_cast<ghidra::Funcdata*>(&data));
                                snapshot.stable_symbol_identity =
                                    "dynamic." + native_address_identity(dynamic_hash.getAddress()) + "." +
                                    std::to_string(dynamic_hash.getHash());
                            }
                        }
                    }
                }
            } catch (const ghidra::LowlevelError&) {
                snapshot.high_variable_name.clear();
            }
        }
        result.varnode_provenance.push_back(std::move(snapshot));
    }

    for (auto iter = data.beginOpAll(); iter != data.endOpAll(); ++iter) {
        const ghidra::PcodeOp* operation = iter->second;
        PcodeOpProvenance snapshot;
        snapshot.sequence = operation->getTime();
        snapshot.opcode = operation->getOpName();
        snapshot.opcode_value = static_cast<std::uint32_t>(operation->code());
        // Native opcode tables use BUILD as an internal Sleigh placeholder for MULTIEQUAL; the exported graph keeps
        // the semantic opcode so merge categorization and consumers agree with the actual SSA operation.
        if (operation->code() == ghidra::CPUI_MULTIEQUAL)
            snapshot.opcode = "MULTIEQUAL";
        snapshot.address_space =
            operation->getAddr().getSpace() == nullptr ? std::string{} : operation->getAddr().getSpace()->getName();
        snapshot.address = operation->getAddr().getOffset();
        if (const ghidra::Varnode* output = operation->getOut(); output != nullptr) {
            snapshot.output_varnode = output->getCreateIndex();
        }
        for (ghidra::int4 slot = 0; slot < operation->numInput(); ++slot) {
            snapshot.input_varnodes.push_back(operation->getIn(slot)->getCreateIndex());
        }
        if ((operation->code() == ghidra::CPUI_LOAD || operation->code() == ghidra::CPUI_STORE) &&
            operation->numInput() > 0) {
            // LOAD/STORE input zero names the target space through a constant Varnode; keeping this separately
            // prevents consumers from mistaking the selector for the effective-address operand.
            try {
                if (ghidra::AddrSpace* memory_space = operation->getIn(0)->getSpaceFromConst(); memory_space != nullptr)
                    snapshot.memory_space = memory_space->getName();
            } catch (const ghidra::LowlevelError&) {
                // Preserve the memory operation with unknown space when native metadata is malformed or incomplete.
            }
        }
        if (operation->code() == ghidra::CPUI_CALL || operation->code() == ghidra::CPUI_CALLIND) {
            if (ghidra::FuncCallSpecs* specs = data.getCallSpecs(operation); specs != nullptr) {
                const ghidra::Address target = specs->getEntryAddress();
                if (!target.isInvalid() && target.getSpace() != nullptr) {
                    snapshot.call_target_space = target.getSpace()->getName();
                    snapshot.call_target_address = target.getOffset();
                }
            }
        }
        if (const ghidra::BlockBasic* parent = operation->getParent(); parent != nullptr) {
            if (const auto parent_id = block_ids.find(parent); parent_id != block_ids.end())
                snapshot.parent_block = parent_id->second;
            if (operation->code() == ghidra::CPUI_MULTIEQUAL) {
                snapshot.phi_inputs.reserve(static_cast<std::size_t>(operation->numInput()));
                for (ghidra::int4 slot = 0; slot < operation->numInput(); ++slot) {
                    PhiInputProvenance phi_input;
                    phi_input.operand_ordinal = static_cast<std::uint32_t>(slot);
                    if (slot < parent->sizeIn()) {
                        const ghidra::FlowBlock* predecessor = parent->getIn(slot);
                        const auto predecessor_id = block_ids.find(predecessor);
                        const auto predecessor_outgoing = parent->getInRevIndex(slot);
                        if (predecessor_id != block_ids.end() && predecessor_outgoing >= 0 &&
                            predecessor_outgoing < predecessor->sizeOut() &&
                            predecessor->getOut(predecessor_outgoing) == parent) {
                            phi_input.predecessor_block = predecessor_id->second;
                            phi_input.predecessor_outgoing_ordinal = static_cast<std::uint32_t>(predecessor_outgoing);
                            phi_input.incoming_ordinal = static_cast<std::uint32_t>(slot);
                        }
                    }
                    snapshot.phi_inputs.push_back(std::move(phi_input));
                }
            }
        }
        result.pcode_provenance.push_back(std::move(snapshot));
    }
    // Native declaration emission can include locals omitted from Clang variable markup, so preserve ScopeLocal too.
    capture_native_local_symbols(data, result);
}

/// Reads one signed markup integer while accepting the decimal and hexadecimal
/// forms emitted by the native XML encoder.
static std::optional<std::int64_t> read_markup_signed(const pugi::xml_node& node, const char* name) {
    const pugi::xml_attribute attribute = node.attribute(name);
    if (!attribute) {
        return std::nullopt;
    }
    try {
        std::size_t consumed = 0;
        const std::string value = attribute.as_string();
        const std::int64_t parsed = std::stoll(value, &consumed, 0);
        if (consumed != value.size()) {
            return std::nullopt;
        }
        return parsed;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

/// Reads one unsigned markup reference such as `opref` or `varref`.
static std::optional<std::uint64_t> read_markup_unsigned(const pugi::xml_node& node, const char* name) {
    const pugi::xml_attribute attribute = node.attribute(name);
    if (!attribute) {
        return std::nullopt;
    }
    try {
        std::size_t consumed = 0;
        const std::string value = attribute.as_string();
        const std::uint64_t parsed = std::stoull(value, &consumed, 0);
        if (consumed != value.size()) {
            return std::nullopt;
        }
        return parsed;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

/// Appends one identity to a small deterministic provenance set.
template <typename Value> static void append_unique(std::vector<Value>& values, const Value& value) {
    if (!std::ranges::contains(values, value)) {
        values.push_back(value);
    }
}

/// Identifies markup elements that a viewer can present as clickable tokens.
static bool is_selectable_markup_element(std::string_view element) {
    return element == "variable" || element == "field" || element == "bitfield" || element == "op" ||
           element == "funcname" || element == "value" || element == "syntax" || element == "type" ||
           element == "label" || element == "comment" || element == "return_type";
}

/// Treat native control-flow operator roots as source anchors when their markup has no enclosing statement element.
static bool is_markup_statement_anchor(std::string_view element, std::string_view content) {
    if (element == "statement") {
        return true;
    }
    if (element != "op") {
        return false;
    }
    return content == "if" || content == "for" || content == "while" || content == "do" || content == "switch";
}

/// Detects a native markup anchor regardless of whether its token text is stored as an attribute or text node.
static bool is_markup_statement_anchor(const pugi::xml_node& node) {
    const auto element = std::string_view{node.name()};
    const char* content = node.attribute("content").as_string();
    if (*content == '\0') {
        content = node.text().as_string();
    }
    return is_markup_statement_anchor(element, content);
}

/// Recursively snapshots the native markup tree and returns all operation
/// references below the current element. The returned set lets the caller
/// associate every token in a statement with all of that statement's PcodeOps.
static std::vector<std::uint64_t>
collect_markup_tree(const pugi::xml_node& xml_node, std::optional<std::uint64_t> parent_id,
                    std::optional<std::uint64_t> inherited_statement_id, std::vector<ClangMarkupNodeProvenance>& nodes,
                    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>>& statement_operations) {
    const std::uint64_t node_id = nodes.size();
    const bool statement = is_markup_statement_anchor(xml_node);
    const std::optional<std::uint64_t> statement_id = statement ? std::optional{node_id} : inherited_statement_id;
    ClangMarkupNodeProvenance node;
    node.id = node_id;
    node.element = xml_node.name();
    node.content = xml_node.attribute("content").as_string();
    if (node.content.empty()) {
        node.content = xml_node.text().as_string();
    }
    node.selectable = is_selectable_markup_element(node.element);
    node.parent_id = parent_id;
    node.statement_id = statement_id;
    if (const std::optional<std::uint64_t> varnode = read_markup_unsigned(xml_node, "varref"); varnode) {
        node.varnode_ref = static_cast<std::uint32_t>(*varnode);
    }
    node.field_offset = read_markup_signed(xml_node, "off");
    if (const std::optional<std::uint64_t> operation = read_markup_unsigned(xml_node, "opref"); operation) {
        node.primary_operation_ref = *operation;
        node.operation_refs.push_back(*operation);
    }
    nodes.push_back(std::move(node));

    std::vector<std::uint64_t> subtree_operations = nodes.back().operation_refs;
    for (pugi::xml_node child = xml_node.first_child(); child; child = child.next_sibling()) {
        if (child.type() != pugi::node_element) {
            continue;
        }
        const std::vector<std::uint64_t> child_operations =
            collect_markup_tree(child, node_id, statement_id, nodes, statement_operations);
        // A nested statement or control-flow root owns its own source range. Do not fold its operations into the
        // parent's range, otherwise selecting an outer condition also selects every instruction in its body.
        // Non-anchor markup remains part of the current statement and keeps multi-op expressions mapped to all of
        // their originating instructions.
        if (!is_markup_statement_anchor(child)) {
            for (const std::uint64_t operation : child_operations) {
                append_unique(subtree_operations, operation);
            }
        }
    }
    if (statement) {
        statement_operations.emplace(node_id, subtree_operations);
    }
    return subtree_operations;
}

/// Converts native Clang XML markup into stable node records and complete
/// Pcode/ASM reverse indexes for the viewer-facing result.
static void capture_structured_clang_provenance(DecompilationResult& result) {
    result.clang_nodes.clear();
    result.instruction_provenance.clear();
    for (PcodeOpProvenance& operation : result.pcode_provenance) {
        operation.clang_node_ids.clear();
        const auto decoded_instruction =
            std::ranges::find_if(result.raw_instructions, [&operation](const Instruction& candidate) {
                return candidate.address == operation.address;
            });
        const std::uint32_t instruction_length = decoded_instruction == result.raw_instructions.end()
                                                     ? 0
                                                     : static_cast<std::uint32_t>(decoded_instruction->length);
        auto instruction =
            std::ranges::find_if(result.instruction_provenance, [&operation](const InstructionProvenance& candidate) {
                return candidate.address_space == operation.address_space && candidate.address == operation.address;
            });
        if (instruction == result.instruction_provenance.end()) {
            result.instruction_provenance.push_back(InstructionProvenance{
                operation.address_space, operation.address, instruction_length, {operation.sequence}, {}});
        } else {
            append_unique(instruction->pcode_operations, operation.sequence);
        }
    }
    std::ranges::sort(result.instruction_provenance,
                      [](const InstructionProvenance& left, const InstructionProvenance& right) {
                          if (left.address_space != right.address_space) {
                              return left.address_space < right.address_space;
                          }
                          return left.address < right.address;
                      });
    for (VarnodeProvenance& varnode : result.varnode_provenance) {
        varnode.clang_node_ids.clear();
    }

    pugi::xml_document document;
    const pugi::xml_parse_result parsed = document.load_string(result.clang_markup.c_str());
    if (!parsed) {
        throw ghidra::LowlevelError("Native Clang markup could not be parsed: " + std::string(parsed.description()));
    }
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> statement_operations;
    for (pugi::xml_node child = document.first_child(); child; child = child.next_sibling()) {
        if (child.type() == pugi::node_element) {
            collect_markup_tree(child, std::nullopt, std::nullopt, result.clang_nodes, statement_operations);
        }
    }
    for (ClangMarkupNodeProvenance& node : result.clang_nodes) {
        if (node.statement_id.has_value()) {
            node.operation_refs = statement_operations.at(*node.statement_id);
        }
    }

    // The original emitter annotates the case value, while the visible `case`
    // keyword is a syntax token. Link that syntax token to its adjacent value
    // so either part of a case label has deterministic viewer provenance.
    for (std::size_t index = 0; index < result.clang_nodes.size(); ++index) {
        ClangMarkupNodeProvenance& node = result.clang_nodes[index];
        if (node.element != "syntax" || (node.content != "case" && node.content != "default") ||
            !node.operation_refs.empty()) {
            continue;
        }
        for (std::size_t candidate = index + 1; candidate < result.clang_nodes.size(); ++candidate) {
            const ClangMarkupNodeProvenance& value = result.clang_nodes[candidate];
            if (value.parent_id == node.parent_id && value.element == "value" && !value.operation_refs.empty()) {
                node.operation_refs = value.operation_refs;
                break;
            }
        }
    }

    for (ClangMarkupNodeProvenance& node : result.clang_nodes) {
        for (const std::uint64_t sequence : node.operation_refs) {
            const auto operation =
                std::ranges::find_if(result.pcode_provenance, [sequence](const PcodeOpProvenance& candidate) {
                    return candidate.sequence == sequence;
                });
            if (operation == result.pcode_provenance.end()) {
                continue;
            }
            append_unique(operation->clang_node_ids, node.id);
            append_unique(node.originating_addresses, operation->address);
            const auto instruction = std::ranges::find_if(
                result.instruction_provenance, [&operation](const InstructionProvenance& candidate) {
                    return candidate.address_space == operation->address_space &&
                           candidate.address == operation->address;
                });
            if (instruction != result.instruction_provenance.end()) {
                append_unique(instruction->clang_node_ids, node.id);
            }
        }
        if (node.varnode_ref.has_value()) {
            const auto varnode =
                std::ranges::find_if(result.varnode_provenance, [&node](const VarnodeProvenance& candidate) {
                    return candidate.create_index == *node.varnode_ref;
                });
            if (varnode != result.varnode_provenance.end()) {
                append_unique(varnode->clang_node_ids, node.id);
            }
        }
    }
}

/// Builds a debugger-only, one-statement-per-instruction map without changing exact Clang provenance.
/// Direct Clang operation references seed a reverse SSA def-use search; decoded storage operands recover references
/// optimized out of the native graph; any remaining instruction receives the nearest statement for debug coverage.
static void capture_debug_instruction_mappings(DecompilationResult& result) {
    using Mapping = recode::core::DecompilationDebugInstructionMapping;
    using MappingKind = recode::core::DecompilationDebugMappingKind;

    result.debug_instruction_mappings.clear();
    if (result.raw_instructions.empty()) {
        return;
    }

    std::unordered_map<std::uint64_t, const PcodeOpProvenance*> operations_by_sequence;
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> operations_by_address;
    for (const PcodeOpProvenance& operation : result.pcode_provenance) {
        operations_by_sequence.emplace(operation.sequence, &operation);
        append_unique(operations_by_address[operation.address], operation.sequence);
    }

    std::unordered_map<std::uint64_t, std::uint64_t> direct_statement_by_operation;
    std::vector<std::uint64_t> statement_ids;
    std::optional<std::uint64_t> function_source_anchor_id;
    for (const ClangMarkupNodeProvenance& node : result.clang_nodes) {
        if (node.element == "function") {
            function_source_anchor_id = node.id;
        }
        if (!is_markup_statement_anchor(node.element, node.content) || !node.statement_id.has_value()) {
            continue;
        }
        statement_ids.push_back(*node.statement_id);
        for (const std::uint64_t sequence : node.operation_refs) {
            if (!operations_by_sequence.contains(sequence)) {
                continue;
            }
            const auto [statement, inserted] = direct_statement_by_operation.emplace(sequence, *node.statement_id);
            if (!inserted && *node.statement_id < statement->second) {
                statement->second = *node.statement_id;
            }
        }
    }
    if (statement_ids.empty()) {
        if (!function_source_anchor_id.has_value()) {
            return;
        }
        statement_ids.push_back(*function_source_anchor_id);
    }

    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> operation_addresses_by_statement;
    std::unordered_set<std::uint64_t> directly_mapped_statements;
    for (const auto& [sequence, statement_id] : direct_statement_by_operation) {
        const auto operation = operations_by_sequence.find(sequence);
        if (operation == operations_by_sequence.end()) {
            continue;
        }
        directly_mapped_statements.insert(statement_id);
        append_unique(operation_addresses_by_statement[statement_id], operation->second->address);
    }

    std::unordered_map<std::uint32_t, const VarnodeProvenance*> varnodes_by_id;
    for (const VarnodeProvenance& varnode : result.varnode_provenance) {
        varnodes_by_id.emplace(varnode.create_index, &varnode);
    }
    std::map<std::pair<std::string, std::uint64_t>, std::vector<std::uint64_t>> statements_by_storage;
    for (const ClangMarkupNodeProvenance& node : result.clang_nodes) {
        if (!node.statement_id.has_value() || !directly_mapped_statements.contains(*node.statement_id) ||
            !node.varnode_ref.has_value()) {
            continue;
        }
        const auto varnode = varnodes_by_id.find(*node.varnode_ref);
        if (varnode == varnodes_by_id.end() || varnode->second->high_variable_name.empty()) {
            continue;
        }
        append_unique(statements_by_storage[{varnode->second->space, varnode->second->offset}], *node.statement_id);
    }

    const auto statement_for_storage =
        [&statements_by_storage, &operation_addresses_by_statement](
            const Storage& storage,
            std::uint64_t instruction_address) -> std::optional<std::pair<std::uint64_t, std::uint64_t>> {
        const auto statements = statements_by_storage.find({storage.space.name(), storage.offset});
        if (statements == statements_by_storage.end()) {
            return std::nullopt;
        }
        std::optional<std::pair<std::uint64_t, std::uint64_t>> best;
        for (const std::uint64_t statement_id : statements->second) {
            const auto addresses = operation_addresses_by_statement.find(statement_id);
            if (addresses == operation_addresses_by_statement.end()) {
                continue;
            }
            for (const std::uint64_t address : addresses->second) {
                const std::uint64_t distance =
                    address < instruction_address ? instruction_address - address : address - instruction_address;
                const std::pair candidate{distance, statement_id};
                if (!best.has_value() || candidate < *best) {
                    best = candidate;
                }
            }
        }
        return best;
    };

    std::unordered_map<std::uint32_t, std::uint64_t> definition_by_varnode;
    for (const VarnodeProvenance& varnode : result.varnode_provenance) {
        if (varnode.defining_op.has_value() && operations_by_sequence.contains(*varnode.defining_op)) {
            definition_by_varnode.emplace(varnode.create_index, *varnode.defining_op);
        }
    }

    // Edges are intentionally built from SSA definitions and uses only. They support debug line selection without
    // adding inferred nodes or addresses to the original, exact Clang markup provenance graph.
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> operation_neighbors;
    const auto connect_operations = [&operation_neighbors](std::uint64_t definition, std::uint64_t use) {
        if (definition == use) {
            return;
        }
        append_unique(operation_neighbors[definition], use);
        append_unique(operation_neighbors[use], definition);
    };
    for (const PcodeOpProvenance& operation : result.pcode_provenance) {
        for (const std::uint32_t input : operation.input_varnodes) {
            const auto definition = definition_by_varnode.find(input);
            if (definition != definition_by_varnode.end()) {
                connect_operations(definition->second, operation.sequence);
            }
        }
    }

    // A multi-source breadth-first search propagates the closest source statement over the SSA graph in linear time.
    using SearchItem = std::tuple<std::size_t, std::uint64_t, std::uint64_t>;
    std::priority_queue<SearchItem, std::vector<SearchItem>, std::greater<>> pending;
    std::unordered_map<std::uint64_t, std::pair<std::size_t, std::uint64_t>> closest_statement_by_operation;
    for (const auto& [sequence, statement_id] : direct_statement_by_operation) {
        const auto candidate = std::pair<std::size_t, std::uint64_t>{0, statement_id};
        const auto [found, inserted] = closest_statement_by_operation.emplace(sequence, candidate);
        if (inserted || candidate < found->second) {
            found->second = candidate;
            pending.emplace(candidate.first, candidate.second, sequence);
        }
    }
    while (!pending.empty()) {
        const auto [distance, statement_id, sequence] = pending.top();
        pending.pop();
        const auto current = closest_statement_by_operation.find(sequence);
        if (current == closest_statement_by_operation.end() || current->second != std::pair{distance, statement_id}) {
            continue;
        }
        const auto neighbors = operation_neighbors.find(sequence);
        if (neighbors == operation_neighbors.end()) {
            continue;
        }
        for (const std::uint64_t neighbor : neighbors->second) {
            const std::pair<std::size_t, std::uint64_t> candidate{distance + 1, statement_id};
            const auto [found, inserted] = closest_statement_by_operation.emplace(neighbor, candidate);
            if (!inserted && !(candidate < found->second)) {
                continue;
            }
            found->second = candidate;
            pending.emplace(candidate.first, candidate.second, neighbor);
        }
    }

    std::vector<std::optional<std::pair<std::uint64_t, MappingKind>>> assignments(result.raw_instructions.size());
    std::vector<std::pair<std::uint64_t, std::uint64_t>> semantic_anchors;
    for (std::size_t index = 0; index < result.raw_instructions.size(); ++index) {
        const Instruction& instruction = result.raw_instructions[index];
        const auto operations = operations_by_address.find(instruction.address);
        std::optional<std::pair<std::size_t, std::uint64_t>> best;
        if (operations != operations_by_address.end()) {
            for (const std::uint64_t sequence : operations->second) {
                const auto candidate = closest_statement_by_operation.find(sequence);
                if (candidate != closest_statement_by_operation.end() &&
                    (!best.has_value() || candidate->second < *best)) {
                    best = candidate->second;
                }
            }
        }
        if (best.has_value() && best->first == 0) {
            assignments[index] = std::pair{best->second, MappingKind::semantic};
            semantic_anchors.emplace_back(instruction.address, best->second);
            continue;
        }

        std::optional<std::pair<std::uint64_t, std::uint64_t>> storage_match;
        for (const PcodeOperation& operation : instruction.pcode) {
            const auto consider_storage = [&](const Storage& storage) {
                const auto candidate = statement_for_storage(storage, instruction.address);
                if (!candidate.has_value()) {
                    return;
                }
                if (!storage_match.has_value() || *candidate < *storage_match) {
                    storage_match = *candidate;
                }
            };
            if (operation.output.has_value()) {
                consider_storage(*operation.output);
            }
            for (const Storage& input : operation.inputs) {
                consider_storage(input);
            }
        }
        if (storage_match.has_value()) {
            assignments[index] = std::pair{storage_match->second, MappingKind::data_flow};
            semantic_anchors.emplace_back(instruction.address, storage_match->second);
        } else if (best.has_value()) {
            assignments[index] = std::pair{best->second, MappingKind::data_flow};
            semantic_anchors.emplace_back(instruction.address, best->second);
        }
    }

    // Sort and collapse instruction anchors once so large functions do not require scanning every semantic
    // instruction for each uncovered bookkeeping instruction.
    std::ranges::sort(semantic_anchors);
    std::vector<std::pair<std::uint64_t, std::uint64_t>> unique_semantic_anchors;
    for (const auto& anchor : semantic_anchors) {
        if (unique_semantic_anchors.empty() || unique_semantic_anchors.back().first != anchor.first) {
            unique_semantic_anchors.push_back(anchor);
        } else {
            unique_semantic_anchors.back().second = std::min(unique_semantic_anchors.back().second, anchor.second);
        }
    }
    semantic_anchors = std::move(unique_semantic_anchors);

    // Any instruction left outside the semantic/SSA graph uses a stable nearest source anchor. Binary search keeps
    // lookup logarithmic, and ties select the preceding instruction so trailing cleanup belongs to its last source
    // statement.
    for (std::size_t index = 0; index < result.raw_instructions.size(); ++index) {
        if (assignments[index].has_value()) {
            continue;
        }
        const Instruction& instruction = result.raw_instructions[index];
        std::uint64_t statement_id = statement_ids.front();
        if (!semantic_anchors.empty()) {
            const auto after = std::ranges::lower_bound(semantic_anchors, instruction.address, std::ranges::less{},
                                                        [](const auto& anchor) { return anchor.first; });
            std::optional<std::pair<std::uint64_t, std::uint64_t>> nearest;
            const auto consider_anchor = [&instruction, &nearest](const auto& candidate) {
                const std::uint64_t distance = candidate.first < instruction.address
                                                   ? instruction.address - candidate.first
                                                   : candidate.first - instruction.address;
                if (!nearest.has_value()) {
                    nearest = candidate;
                    return;
                }
                const std::uint64_t nearest_distance = nearest->first < instruction.address
                                                           ? instruction.address - nearest->first
                                                           : nearest->first - instruction.address;
                if (std::tuple{distance, candidate.first > instruction.address, candidate.first, candidate.second} <
                    std::tuple{nearest_distance, nearest->first > instruction.address, nearest->first,
                               nearest->second}) {
                    nearest = candidate;
                }
            };
            if (after != semantic_anchors.end()) {
                consider_anchor(*after);
            }
            if (after != semantic_anchors.begin()) {
                consider_anchor(*std::prev(after));
            }
            statement_id = nearest->second;
        }
        assignments[index] = std::pair{statement_id, MappingKind::coverage};
    }

    for (std::size_t index = 0; index < result.raw_instructions.size(); ++index) {
        const Instruction& instruction = result.raw_instructions[index];
        const auto& assignment = *assignments[index];
        result.debug_instruction_mappings.push_back(Mapping{
            instruction.address, static_cast<std::uint32_t>(instruction.length), assignment.first, assignment.second});
    }
}

/// Normalizes native Sleigh LOAD/STORE selector operands into the shared provider contract.
///
/// The runtime retains the native constant-space selector as provenance. The
/// decompiler frontend materializes that selector itself from `memory_space`,
/// so it removes only the leading selector while retaining real constants.
[[nodiscard]] static PcodeOperation normalize_sleigh_operation(const PcodeOperation& operation) {
    PcodeOperation normalized = operation;
    std::size_t first_input = 0;
    if (operation.memory_space.has_value() &&
        (operation.opcode == PcodeOpcode::load || operation.opcode == PcodeOpcode::store) &&
        !operation.inputs.empty() && operation.inputs.front().space.name() == "const") {
        first_input = 1;
    }
    normalized.inputs.assign(operation.inputs.begin() + static_cast<std::ptrdiff_t>(first_input),
                             operation.inputs.end());
    return normalized;
}

/// Converts a provider storage sequence into a native parameter address. The
/// native `ParameterPieces` algorithm creates a formal join address when the
/// physical locations are not contiguous, preserving the original ABI piece
/// ordering and endian behavior described by `fspec.cc` and `translate.cc`.
static ghidra::ParameterPieces make_provider_storage(ghidra::Architecture* architecture, ghidra::Datatype* type,
                                                     const std::vector<Storage>& storage, ghidra::uint4 flags,
                                                     std::string_view context) {
    ghidra::ParameterPieces result{};
    result.type = type;
    result.flags = flags;
    if (storage.empty()) {
        return result;
    }

    std::vector<ghidra::VarnodeData> native_pieces;
    native_pieces.reserve(storage.size());
    for (const Storage& piece : storage) {
        validate_storage(piece, context);
        ghidra::AddrSpace* space = architecture->getSpaceByName(piece.space.name());
        if (space == nullptr) {
            throw std::runtime_error(std::string(context) +
                                     " references an unknown storage space: " + piece.space.name());
        }
        validate_space_range(piece, space, context);
        native_pieces.push_back(ghidra::VarnodeData{space, piece.offset, static_cast<ghidra::uint4>(piece.size)});
    }
    result.assignAddressFromPieces(native_pieces, true, architecture);
    return result;
}

/// Adapts the provider contract to the native Ghidra Translate interface.
class ProviderTranslate final : public ghidra::Translate {
public:
    /// Builds address spaces and register mappings from provider metadata.
    ProviderTranslate(const ArchitectureDescription& description, std::shared_ptr<PcodeProvider> provider)
        : provider_(std::move(provider)), pointer_size_(description.pointer_size) {
        if (!provider_) {
            throw std::invalid_argument("A p-code provider is required");
        }
        if (pointer_size_ == 0 ||
            pointer_size_ > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Architecture pointer size is outside the native range");
        }
        insertSpace(new ghidra::ConstantSpace(this, this));

        std::vector<SpaceDescription> descriptions = description.spaces;
        if (descriptions.empty()) {
            descriptions.push_back(SpaceDescription{"ram", 8, 1, false, 2, 0, true});
            descriptions.push_back(SpaceDescription{"register", 8, 1, false, 3, 0, true});
        }
        // Insert physical spaces first so provider overlays can resolve their
        // containment relationship without depending on XML decode order.
        for (const SpaceDescription& space : descriptions) {
            if (space.name == "const" || space.name == "unique" || space.name.empty() || !space.overlay_base.empty()) {
                continue;
            }
            const int index = space.index < 1 ? numSpaces() : space.index;
            insertSpace(new ghidra::AddrSpace(
                this, this, ghidra::IPTR_PROCESSOR, space.name, space.big_endian, space.address_size, space.word_size,
                index, space.physical ? ghidra::AddrSpace::hasphysical : 0, space.delay, space.delay));
        }
        for (const SpaceDescription& space : descriptions) {
            if (space.overlay_base.empty()) {
                continue;
            }
            ghidra::AddrSpace* base = getSpaceByName(space.overlay_base);
            if (base == nullptr) {
                throw std::invalid_argument("Provider overlay references an unknown base space: " + space.overlay_base);
            }
            const int index = space.index < 1 ? numSpaces() : space.index;
            insertSpace(new ghidra::OverlaySpace(this, this, space.name, index, base));
        }
        insertSpace(new ghidra::UniqueSpace(this, this, numSpaces(), ghidra::AddrSpace::hasphysical));

        code_space_name_ = description.code_space;
        data_space_name_ = description.data_space;
        if (getSpaceByName(code_space_name_) == nullptr) {
            code_space_name_ = firstProcessorSpace();
        }
        if (getSpaceByName(data_space_name_) == nullptr) {
            data_space_name_ = code_space_name_;
        }
        setDefaultCodeSpace(getSpaceByName(code_space_name_)->getIndex());
        setDefaultDataSpace(getSpaceByName(data_space_name_)->getIndex());

        for (const RegisterDescription& register_description : description.registers) {
            ghidra::AddrSpace* space = getSpaceByName(register_description.location.space.name());
            if (space == nullptr) {
                throw std::invalid_argument("Register references an unknown address space: " +
                                            register_description.location.space.name());
            }
            validate_storage(register_description.location, "Register description");
            validate_space_range(register_description.location, space, "Register description");
            registers_.emplace(register_description.name,
                               ghidra::VarnodeData{space, register_description.location.offset,
                                                   static_cast<ghidra::uint4>(register_description.location.size)});
        }
    }

    /// Provides the provider's no-op XML initialization hook.
    void initialize(ghidra::DocumentStorage&) override {}

    /// Resolves a named register location.
    const ghidra::VarnodeData& getRegister(const ghidra::string& name) const override {
        const auto iterator = registers_.find(name);
        if (iterator == registers_.end()) {
            throw ghidra::LowlevelError("Unknown provider register: " + name);
        }
        return iterator->second;
    }

    /// Returns the smallest named register containing a location.
    ghidra::string getRegisterName(ghidra::AddrSpace* space, ghidra::uintb offset, ghidra::int4 size) const override {
        if (size <= 0 || offset > std::numeric_limits<ghidra::uintb>::max() - static_cast<ghidra::uintb>(size)) {
            return {};
        }
        ghidra::string result;
        for (const auto& entry : registers_) {
            const ghidra::VarnodeData& location = entry.second;
            if (location.space == space && location.offset <= offset &&
                location.offset <= std::numeric_limits<ghidra::uintb>::max() - location.size &&
                offset + static_cast<ghidra::uintb>(size) <= location.offset + location.size &&
                (result.empty() || location.size < getRegister(result).size)) {
                result = entry.first;
            }
        }
        return result;
    }

    /// Returns a named register with an exactly matching location.
    ghidra::string getExactRegisterName(ghidra::AddrSpace* space, ghidra::uintb offset,
                                        ghidra::int4 size) const override {
        for (const auto& entry : registers_) {
            const ghidra::VarnodeData& location = entry.second;
            if (location.space == space && location.offset == offset && location.size == size) {
                return entry.first;
            }
        }
        return {};
    }

    /// Copies all named register mappings into the requested map.
    void getAllRegisters(std::map<ghidra::VarnodeData, ghidra::string>& result) const override {
        for (const auto& entry : registers_) {
            result.emplace(entry.second, entry.first);
        }
    }

    /// Supplies language-declared names so native CALLOTHER rendering matches the loaded Sleigh specification.
    /// @param result Receives user-op names indexed by the CALLOTHER selector.
    void getUserOpNames(std::vector<ghidra::string>& result) const override {
        result = provider_ ? provider_->user_operation_names() : std::vector<ghidra::string>{};
    }

    /// Decodes only enough information to determine instruction length.
    ghidra::int4 instructionLength(const ghidra::Address& address) const override {
        const auto result = provider_->decode(address.getOffset());
        if (!result) {
            throw ghidra::BadDataError(result.error().message);
        }
        validate_instruction(*result, address.getOffset());
        return static_cast<ghidra::int4>(result->length);
    }

    /// Emits provider p-code as native VarnodeData values.
    ghidra::int4 oneInstruction(ghidra::PcodeEmit& emit, const ghidra::Address& address) const override {
        const auto result = provider_->decode(address.getOffset());
        if (!result) {
            throw ghidra::BadDataError(result.error().message);
        }
        validate_instruction(*result, address.getOffset());
        const bool has_call = std::any_of(result->pcode.begin(), result->pcode.end(), [](const PcodeOperation& op) {
            return opcode_value(op.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_CALL) ||
                   opcode_value(op.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_CALLIND);
        });
        for (const PcodeOperation& operation : result->pcode) {
            // x86 CALL semantics materialize the return PC as a STORE before
            // the CALL op. The native compiler specification models this
            // location as the function return-address effect; discard only
            // that exact synthetic store so it cannot become a user local.
            if (has_call && opcode_value(operation.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_STORE) &&
                !operation.inputs.empty() && operation.inputs.back().space.name() == "const" &&
                address.getOffset() <= std::numeric_limits<std::uint64_t>::max() - result->length &&
                operation.inputs.back().offset == address.getOffset() + result->length) {
                continue;
            }
            std::vector<ghidra::VarnodeData> inputs;
            std::size_t input_index = 0;
            if (operation.memory_space.has_value() &&
                (opcode_value(operation.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_LOAD) ||
                 opcode_value(operation.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_STORE))) {
                ghidra::AddrSpace* memory_space = getSpaceByName(operation.memory_space->name());
                if (memory_space == nullptr) {
                    throw ghidra::BadDataError("P-code references an unknown memory space: " +
                                               operation.memory_space->name());
                }
                // The original PcodeEmitFd::dump implementation treats the
                // first input as a native varnode before creating the PcodeOp.
                // Validate any legacy selector after resolving its target so a
                // mismatch becomes a diagnostic, not an array access; see
                // `funcdata.cc`, `PcodeEmitFd::dump`.
                if (operation.inputs.size() ==
                        (opcode_value(operation.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_LOAD) ? 2U : 3U) &&
                    !has_matching_memory_selector(operation, memory_space, this)) {
                    throw ghidra::BadDataError(
                        "Provider p-code " +
                        std::string(ghidra::get_opname(static_cast<ghidra::OpCode>(opcode_value(operation.opcode)))) +
                        " has a legacy selector for a different memory space");
                }
                const ghidra::Address encoded_space = createConstFromSpace(memory_space);
                inputs.push_back(ghidra::VarnodeData{getConstantSpace(), encoded_space.getOffset(),
                                                     static_cast<ghidra::uint4>(pointer_size_)});
                if (has_matching_memory_selector(operation, memory_space, this)) {
                    input_index = 1;
                }
            }
            inputs.reserve(inputs.size() + operation.inputs.size());
            for (; input_index < operation.inputs.size(); ++input_index) {
                inputs.push_back(materialize(operation.inputs[input_index]));
            }
            ghidra::VarnodeData output{};
            ghidra::VarnodeData* output_pointer = nullptr;
            if (operation.output.has_value()) {
                output = materialize(*operation.output);
                output_pointer = &output;
            }
            emit.dump(address, static_cast<ghidra::OpCode>(opcode_value(operation.opcode)), output_pointer,
                      inputs.empty() ? nullptr : inputs.data(), static_cast<ghidra::int4>(inputs.size()));
        }
        return static_cast<ghidra::int4>(result->length);
    }

    /// Emits provider assembly text through the native assembly callback.
    ghidra::int4 printAssembly(ghidra::AssemblyEmit& emit, const ghidra::Address& address) const override {
        const auto result = provider_->decode(address.getOffset());
        if (!result) {
            throw ghidra::BadDataError(result.error().message);
        }
        validate_instruction(*result, address.getOffset());
        emit.dump(address, result->mnemonic, result->assembly);
        return static_cast<ghidra::int4>(result->length);
    }

private:
    /// Converts one public storage record into the native storage triple.
    ghidra::VarnodeData materialize(const Storage& storage) const {
        validate_storage(storage, "P-code storage");
        ghidra::AddrSpace* space = getSpaceByName(storage.space.name());
        if (space == nullptr) {
            throw ghidra::BadDataError("P-code references an unknown address space: " + storage.space.name());
        }
        validate_space_range(storage, space, "P-code storage");
        return ghidra::VarnodeData{space, storage.offset, static_cast<ghidra::uint4>(storage.size)};
    }

    /// Finds the first processor space when a provider omits a default name.
    ghidra::string firstProcessorSpace() const {
        for (int index = 0; index < numSpaces(); ++index) {
            ghidra::AddrSpace* space = getSpace(index);
            if (space != nullptr && space->getType() == ghidra::IPTR_PROCESSOR) {
                return space->getName();
            }
        }
        throw std::invalid_argument("Architecture description has no processor address space");
    }

    std::shared_ptr<PcodeProvider> provider_;
    std::uint32_t pointer_size_;
    std::map<ghidra::string, ghidra::VarnodeData> registers_;
    ghidra::string code_space_name_;
    ghidra::string data_space_name_;
};

/// Supplies memory to the native LoadImage interface.
class ProviderLoadImage final : public ghidra::LoadImage {
public:
    /// Creates a load image backed by the caller's memory provider.
    explicit ProviderLoadImage(std::shared_ptr<MemoryProvider> memory)
        : ghidra::LoadImage("provider-memory"), memory_(std::move(memory)) {}

    /// Reads bytes from the provider and reports unavailable ranges as native errors.
    void loadFill(ghidra::uint1* destination, ghidra::int4 size, const ghidra::Address& address) override {
        if (destination == nullptr || size < 0) {
            throw ghidra::DataUnavailError("Invalid provider memory request");
        }
        if (!memory_) {
            throw ghidra::DataUnavailError("No memory provider is configured");
        }
        const ghidra::AddrSpace* space = address.getSpace();
        if (space == nullptr) {
            throw ghidra::DataUnavailError("Provider memory request has no address space");
        }
        // The native LoadImage contract always carries an Address, not merely
        // an offset. Preserve its space when crossing into the provider API;
        // this follows `loadimage_ghidra.cc`, `LoadImageGhidra::loadFill`, and
        // the address construction in `emulateutil.cc` and `memstate.cc`.
        const auto result = memory_->read(space->getName(), address.getOffset(), static_cast<std::size_t>(size));
        if (!result) {
            throw ghidra::DataUnavailError(result.error().message);
        }
        std::copy(result->begin(), result->end(), destination);
    }

    /// Identifies the provider-backed image.
    ghidra::string getArchType() const override {
        return "provider";
    }

    /// Leaves provider addresses unchanged.
    void adjustVma(long) override {}

private:
    std::shared_ptr<MemoryProvider> memory_;
};

/// Materializes one provider-owned p-code injection against the native context.
class ProviderInjectPayload final : public ghidra::InjectPayload {
public:
    /// Constructs a payload from parameter names and already materialized operations.
    ProviderInjectPayload(ghidra::Architecture* architecture, const std::string& name, ghidra::int4 type,
                          const std::vector<std::string>& input_names, const std::vector<std::string>& output_names,
                          const std::vector<InjectionOperation>& operations, ghidra::int4 parameter_shift,
                          bool incidental_copy)
        : ghidra::InjectPayload(name, type), architecture_(architecture), operations_(operations) {
        paramshift = parameter_shift;
        this->incidentalCopy = incidental_copy;
        for (const std::string& input_name : input_names) {
            inputlist.emplace_back(input_name, 0);
        }
        for (const std::string& output_name : output_names) {
            output.emplace_back(output_name, 0);
        }
        orderParameters();
    }

    /// Emits each provider operation after resolving context input and output placeholders.
    void inject(ghidra::InjectContext& context, ghidra::PcodeEmit& emit) const override {
        for (const InjectionOperation& operation : operations_) {
            if (operation.opcode == 0 || operation.opcode >= static_cast<std::uint32_t>(ghidra::CPUI_MAX)) {
                throw ghidra::BadDataError("Provider injection contains an invalid p-code opcode");
            }
            std::vector<ghidra::VarnodeData> inputs;
            inputs.reserve(operation.inputs.size());
            for (const InjectionVarnode& varnode : operation.inputs) {
                inputs.push_back(resolve(varnode, context));
            }
            ghidra::VarnodeData output{};
            ghidra::VarnodeData* output_pointer = nullptr;
            if (operation.output) {
                output = resolve(*operation.output, context);
                output_pointer = &output;
            }
            emit.dump(context.baseaddr, static_cast<ghidra::OpCode>(operation.opcode), output_pointer,
                      inputs.empty() ? nullptr : inputs.data(), static_cast<ghidra::int4>(inputs.size()));
        }
    }

    /// Rejects XML decoding because provider payloads are supplied as structured records.
    void decode(ghidra::Decoder&) override {
        throw ghidra::LowlevelError("Provider injection payloads do not decode XML");
    }

    /// Prints a compact operation listing useful in native diagnostics.
    void printTemplate(std::ostream& stream) const override {
        stream << "provider injection " << name << " (" << operations_.size() << " operations)";
    }

    /// Identifies the provider metadata source of this payload.
    ghidra::string getSource() const override {
        return "provider injection: " + name;
    }

private:
    /// Resolves one provider varnode against the current injection context.
    ghidra::VarnodeData resolve(const InjectionVarnode& varnode, const ghidra::InjectContext& context) const {
        if (varnode.kind == InjectionVarnodeKind::input) {
            if (varnode.index >= context.inputlist.size()) {
                throw ghidra::BadDataError("Provider injection input index is out of range");
            }
            return context.inputlist[varnode.index];
        }
        if (varnode.kind == InjectionVarnodeKind::output) {
            if (varnode.index >= context.output.size()) {
                throw ghidra::BadDataError("Provider injection output index is out of range");
            }
            return context.output[varnode.index];
        }
        detail::validate_storage(varnode.storage, "Provider injection storage");
        ghidra::AddrSpace* space = architecture_->getSpaceByName(varnode.storage.space.name());
        if (space == nullptr) {
            throw ghidra::BadDataError("Provider injection references an unknown address space: " +
                                       varnode.storage.space.name());
        }
        detail::validate_space_range(varnode.storage, space, "Provider injection storage");
        return ghidra::VarnodeData{space, varnode.storage.offset, static_cast<ghidra::uint4>(varnode.storage.size)};
    }

    ghidra::Architecture* architecture_;
    std::vector<InjectionOperation> operations_;
};

/// Implements provider-owned call-fixup and callother-fixup registration.
class ProviderInjectLibrary final : public ghidra::PcodeInjectLibrary {
public:
    /// Constructs an injection library and registers supplied payloads before analysis.
    ProviderInjectLibrary(ghidra::Architecture* architecture, ghidra::uint4 temporary_base,
                          std::vector<CallFixupDescription> call_fixups,
                          std::vector<CallOtherFixupDescription> call_other_fixups)
        : ghidra::PcodeInjectLibrary(architecture, temporary_base), architecture_(architecture) {
        for (const CallFixupDescription& description : call_fixups) {
            registerCallFixupDescription(description);
        }
        for (const CallOtherFixupDescription& description : call_other_fixups) {
            registerCallOtherFixupDescription(description);
        }
    }

    /// Rejects dynamic XML allocation because provider payloads are structured records.
    ghidra::int4 allocateInject(const ghidra::string&, const ghidra::string&, ghidra::int4) override {
        throw ghidra::LowlevelError("Provider injection allocation requires a structured provider payload");
    }

    /// Leaves provider payloads finalized during construction.
    void registerInject(ghidra::int4) override {}

    /// Rejects textual SLEIGH because this boundary accepts structured p-code only.
    ghidra::int4 manualCallFixup(const ghidra::string&, const ghidra::string&) override {
        throw ghidra::LowlevelError("Provider call-fixup requires InjectionOperation records, not SLEIGH text");
    }

    /// Rejects textual callother SLEIGH for the same structured-provider reason.
    ghidra::int4 manualCallOtherFixup(const ghidra::string&, const ghidra::string&, const std::vector<ghidra::string>&,
                                      const ghidra::string&) override {
        throw ghidra::LowlevelError("Provider callother-fixup requires InjectionOperation records, not SLEIGH text");
    }

    /// Returns the reusable provider injection context.
    ghidra::InjectContext& getCachedContext() override {
        return context_;
    }

    /// Returns native p-code behaviors for provider payload consumers.
    const std::vector<ghidra::OpBehavior*>& getBehaviors() override {
        if (behaviors_.empty()) {
            architecture_->collectBehaviors(behaviors_);
        }
        return behaviors_;
    }

private:
    /// Registers one call-fixup and publishes its name-to-id mapping.
    void registerCallFixupDescription(const CallFixupDescription& description) {
        if (description.name.empty()) {
            throw std::invalid_argument("Provider call-fixup name must not be empty");
        }
        const ghidra::int4 id = static_cast<ghidra::int4>(injection.size());
        injection.push_back(new ProviderInjectPayload(architecture_, description.name,
                                                      ghidra::InjectPayload::CALLFIXUP_TYPE, description.input_names,
                                                      description.output_names, description.operations,
                                                      description.parameter_shift, description.incidental_copy));
        registerCallFixup(description.name, id);
    }

    /// Registers one callother-fixup and publishes its target-op mapping.
    void registerCallOtherFixupDescription(const CallOtherFixupDescription& description) {
        if (description.name.empty()) {
            throw std::invalid_argument("Provider callother-fixup name must not be empty");
        }
        const std::vector<std::string> outputs = description.output_name.empty()
                                                     ? std::vector<std::string>{}
                                                     : std::vector<std::string>{description.output_name};
        const ghidra::int4 id = static_cast<ghidra::int4>(injection.size());
        injection.push_back(
            new ProviderInjectPayload(architecture_, description.name, ghidra::InjectPayload::CALLOTHERFIXUP_TYPE,
                                      description.input_names, outputs, description.operations, 0, false));
        registerCallOtherFixup(description.name, id);
    }

    /// Concrete context required by the native abstract injection API.
    class EmptyContext final : public ghidra::InjectContext {
    public:
        /// Encodes no state because provider contexts never cross an XML boundary.
        void encode(ghidra::Encoder&) const override {}
    };

    EmptyContext context_;
    std::vector<ghidra::OpBehavior*> behaviors_;
    ghidra::Architecture* architecture_;
};

/// Owns the native Architecture subsystems configured from explicit providers.
class ProviderArchitecture final : public ghidra::Architecture {
public:
    /// Constructs the native engine and all in-memory provider-backed services.
    ProviderArchitecture(const ArchitectureDescription& description, std::shared_ptr<PcodeProvider> provider,
                         std::shared_ptr<MemoryProvider> memory, std::shared_ptr<InjectionProvider> injections,
                         AnalysisOptions analysis_options)
        : description_(description), provider_(std::move(provider)), memory_(std::move(memory)),
          injections_(std::move(injections)), analysis_options_(analysis_options),
          readonly_propagation_ranges_(memory_ ? memory_->readonly_propagation_ranges() : std::nullopt) {
        ghidra::forcePrintCLanguageRegistration();
        if (description_.pointer_size == 0) {
            throw std::invalid_argument("Architecture pointer size must be greater than zero");
        }
        const auto supplied_space = [&](const std::string& name) {
            return std::any_of(description_.spaces.begin(), description_.spaces.end(),
                               [&](const SpaceDescription& space) { return space.name == name; });
        };
        if (!description_.spaces.empty()) {
            const auto first_space = std::find_if(description_.spaces.begin(), description_.spaces.end(),
                                                  [](const SpaceDescription& space) { return !space.name.empty(); });
            if (first_space == description_.spaces.end()) {
                throw std::invalid_argument("Architecture description has no named processor address space");
            }
            if (!supplied_space(description_.code_space)) {
                description_.code_space = first_space->name;
            }
            if (!supplied_space(description_.data_space)) {
                description_.data_space = description_.code_space;
            }
        }
        initialize();
    }

    /// Returns the owned provider translator.
    ProviderTranslate* providerTranslate() const {
        return static_cast<ProviderTranslate*>(const_cast<ghidra::Translate*>(translate));
    }

    /// Prints warnings to the provider diagnostic stream and emits the native warning boundary.
    /// @param message Warning text selected by a native action or rule.
    /// @sideeffect Preserves the legacy warning stream and emits a WARN log with a typed span event.
    void printWarning(const ghidra::string& message) const override {
        warnings_ << message << '\n';
        ++warning_count_;
        const std::string_view message_view{message};
        std::string diagnostic_code{"architecture.warning"};
        std::string warning_kind{"architecture"};
        std::string warning_identity;
        constexpr std::string_view action_prefix{"Applied action "};
        constexpr std::string_view rule_prefix{"Applied rule "};
        if (message_view.starts_with(action_prefix)) {
            diagnostic_code = "action.applied_warning";
            warning_kind = "action";
            warning_identity = message_view.substr(action_prefix.size(), 256U);
        } else if (message_view.starts_with(rule_prefix)) {
            diagnostic_code = "rule.applied_warning";
            warning_kind = "rule";
            warning_identity = message_view.substr(rule_prefix.size(), 256U);
        }
        telemetry::Span warning_span{"decompiler.diagnostic", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "decompiler"};
        std::vector<telemetry::Field> fields{
            telemetry::Field{"recode.diagnostic.code", diagnostic_code},
            telemetry::Field{"recode.diagnostic.message", std::string{message}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"architecture"}},
            telemetry::Field{"recode.diagnostic.origin", std::string{"native_action_or_rule"}},
            telemetry::Field{"recode.diagnostic.severity", std::string{"WARN"}},
            telemetry::Field{"recode.diagnostic.affects_output", false},
            telemetry::Field{"recode.decompiler.warning.kind", warning_kind},
            telemetry::Field{"recode.decompiler.architecture.warning_count",
                             static_cast<std::int64_t>(warning_count_)},
        };
        if (!warning_identity.empty()) {
            fields.push_back(telemetry::Field{warning_kind == "action" ? "recode.decompiler.action.name"
                                                                        : "recode.decompiler.rule.name",
                                              warning_identity});
        }
        warning_span.attribute("recode.diagnostic.code", diagnostic_code);
        warning_span.attribute("recode.diagnostic.scope", "architecture");
        warning_span.attribute("recode.diagnostic.origin", "native_action_or_rule");
        warning_span.attribute("recode.diagnostic.affects_output", false);
        warning_span.attribute("recode.decompiler.warning.kind", warning_kind);
        if (!warning_identity.empty()) {
            warning_span.attribute(warning_kind == "action" ? "recode.decompiler.action.name"
                                                              : "recode.decompiler.rule.name",
                                  warning_identity);
        }
        warning_span.event("decompiler.diagnostic", fields);
        warning_span.result("recorded");
        telemetry::log_required(telemetry::Severity::warning, "decompiler", message, fields);
    }

    /// Returns the number of native action or rule warnings retained for this architecture instance.
    /// @return Aggregate warning count, used on function and rendering spans.
    [[nodiscard]] std::uint64_t warningCount() const noexcept {
        return warning_count_;
    }

    /// Keeps immutable source annotations available while permitting folds only from the provider allow-list.
    [[nodiscard]] bool isReadOnlyPropagationAllowed(const ghidra::Address& address, ghidra::int4 size) const override {
        if (!readonly_propagation_ranges_)
            return true;
        if (size <= 0 || address.getSpace() == nullptr)
            return false;

        const std::string_view space{address.getSpace()->getName()};
        const std::uint64_t offset = address.getOffset();
        const std::uint64_t requested_size = static_cast<std::uint64_t>(size);
        return std::ranges::any_of(*readonly_propagation_ranges_, [&](const MemoryRangeDescription& range) {
            return range.space == space && range.size >= requested_size && offset >= range.first &&
                   offset - range.first <= range.size - requested_size;
        });
    }

private:
    /// Installs preferred vector lane widths directly into native architecture metadata.
    /// Grouping by register size matches Ghidra's register_data semantics without parsing synthetic XML.
    void configure_provider_laned_registers() {
        std::map<ghidra::int4, ghidra::uint4> lane_masks;
        for (const RegisterDescription& register_description : description_.registers) {
            if (register_description.vector_lane_sizes.empty()) {
                continue;
            }
            if (register_description.location.size == 0 || register_description.location.size >
                                                              static_cast<std::uint32_t>(
                                                                  std::numeric_limits<ghidra::int4>::max())) {
                throw std::invalid_argument("Provider vector register has an invalid storage width: " +
                                            register_description.name);
            }
            const auto register_size = static_cast<ghidra::int4>(register_description.location.size);
            ghidra::uint4& lane_mask = lane_masks[register_size];
            for (const std::uint32_t lane_size : register_description.vector_lane_sizes) {
                if (lane_size == 0 || lane_size >= register_description.location.size || lane_size > 16U) {
                    throw std::invalid_argument("Provider vector register has an invalid lane width: " +
                                                register_description.name);
                }
                lane_mask |= ghidra::uint4{1} << lane_size;
            }
        }
        lanerecords.clear();
        lanerecords.reserve(lane_masks.size());
        for (const auto& [register_size, lane_mask] : lane_masks) {
            lanerecords.emplace_back(register_size, lane_mask);
        }
    }

    /// Applies provider volatile ranges after the compiler-spec bootstrap has
    /// created the final global scope and address-space map.
    void apply_provider_volatile_ranges() {
        if (!memory_) {
            return;
        }
        for (const MemoryRangeDescription& volatile_range : memory_->volatile_ranges()) {
            if (volatile_range.size == 0 ||
                volatile_range.first > std::numeric_limits<std::uint64_t>::max() - (volatile_range.size - 1U)) {
                throw std::invalid_argument("Provider volatile range is empty or overflows its address space");
            }
            ghidra::AddrSpace* space = translate->getSpaceByName(volatile_range.space);
            if (space == nullptr) {
                throw std::invalid_argument("Provider volatile range references an unknown space: " +
                                            volatile_range.space);
            }
            const std::uint64_t last = volatile_range.first + volatile_range.size - 1U;
            if (volatile_range.first > space->getHighest() || last > space->getHighest()) {
                throw std::invalid_argument("Provider volatile range exceeds its address space: " +
                                            volatile_range.space);
            }
            symboltab->setPropertyRange(ghidra::Varnode::volatil, ghidra::Range(space, volatile_range.first, last));
        }
    }

    /// Marks provider-declared immutable bytes so native read-only propagation can resolve their values.
    void apply_provider_readonly_ranges() {
        if (!memory_) {
            return;
        }
        for (const MemoryRangeDescription& readonly_range : memory_->readonly_ranges()) {
            if (readonly_range.size == 0 ||
                readonly_range.first > std::numeric_limits<std::uint64_t>::max() - (readonly_range.size - 1U)) {
                throw std::invalid_argument("Provider read-only range is empty or overflows its address space");
            }
            ghidra::AddrSpace* space = translate->getSpaceByName(readonly_range.space);
            if (space == nullptr) {
                throw std::invalid_argument("Provider read-only range references an unknown space: " +
                                            readonly_range.space);
            }
            const std::uint64_t last = readonly_range.first + readonly_range.size - 1U;
            if (readonly_range.first > space->getHighest() || last > space->getHighest()) {
                throw std::invalid_argument("Provider read-only range exceeds its address space: " +
                                            readonly_range.space);
            }
            symboltab->setPropertyRange(ghidra::Varnode::readonly,
                                        ghidra::Range(space, readonly_range.first, last));
        }
    }

    /// Applies provider-owned analysis options through the native option
    /// dispatcher before action construction. This preserves the original
    /// option validation and side effects instead of assigning only a subset
    /// of the corresponding Architecture fields.
    void apply_provider_analysis_options() {
        if (analysis_options_.readonly_propagate) {
            options->set(ghidra::ElementId::find("readonly", 0), "on");
        }
        if (analysis_options_.disable_cast_printing) {
            // The option owns a visible user-facing warning, so provider runs can verify printer diagnostics too.
            options->set(ghidra::ElementId::find("nocastprinting", 0), "on");
        }
        if (auto* c_printer = dynamic_cast<ghidra::PrintC*>(print); c_printer != nullptr) {
            c_printer->setCppFeaturesEnabled(analysis_options_.cpp_features_enabled);
        }
        if (analysis_options_.maximum_instructions) {
            if (*analysis_options_.maximum_instructions >
                static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
                throw std::invalid_argument("Provider instruction limit exceeds the native supported range");
            }
            options->set(ghidra::ElementId::find("maxinstruction", 0),
                         std::to_string(*analysis_options_.maximum_instructions));
        }
        if (!analysis_options_.instruction_limit_error) {
            // Preserve native defaults while allowing callers to opt into the documented truncation recovery path.
            options->set(ghidra::ElementId::find("errortoomanyinstructions", 0), "off");
        }
        if (analysis_options_.integer_format != DisplayFormat::none) {
            const auto format_name = [&]() -> std::string {
                switch (analysis_options_.integer_format) {
                    case DisplayFormat::hexadecimal:
                        return "hex";
                    case DisplayFormat::decimal:
                        return "dec";
                    case DisplayFormat::octal:
                        return "oct";
                    case DisplayFormat::binary:
                        return "bin";
                    case DisplayFormat::character:
                        return "char";
                    case DisplayFormat::none:
                        break;
                }
                throw std::invalid_argument("Provider integer format is invalid");
            }();
            options->set(ghidra::ElementId::find("integerformat", 0), format_name);
        }
        switch (analysis_options_.nan_handling) {
            case NanHandling::native_default:
                break;
            case NanHandling::none:
                options->set(ghidra::ElementId::find("nanignore", 0), "none");
                break;
            case NanHandling::compare:
                options->set(ghidra::ElementId::find("nanignore", 0), "compare");
                break;
            case NanHandling::all:
                options->set(ghidra::ElementId::find("nanignore", 0), "all");
                break;
        }
    }

    /// Builds every native subsystem that does not require XML or Java state.
    void initialize() {
        loader = new ProviderLoadImage(memory_);
        translate = new ProviderTranslate(description_, provider_);
        copySpaces(translate);
        insertSpace(new ghidra::OtherSpace(this, translate, ghidra::OtherSpace::INDEX));
        insertSpace(new ghidra::FspecSpace(this, translate, numSpaces()));
        insertSpace(new ghidra::IopSpace(this, translate, numSpaces()));
        insertSpace(new ghidra::JoinSpace(this, translate, numSpaces()));
        configure_provider_laned_registers();
        context = new ghidra::ContextInternal();
        types = new ghidra::TypeFactory(this);
        types->setupSizes();
        types->setCoreType("void", 1, ghidra::TYPE_VOID, false);
        types->setCoreType("bool", 1, ghidra::TYPE_BOOL, false);
        types->setCoreType("uint1", 1, ghidra::TYPE_UINT, false);
        types->setCoreType("uint2", 2, ghidra::TYPE_UINT, false);
        types->setCoreType("uint4", 4, ghidra::TYPE_UINT, false);
        types->setCoreType("uint8", 8, ghidra::TYPE_UINT, false);
        types->setCoreType("int1", 1, ghidra::TYPE_INT, false);
        types->setCoreType("int2", 2, ghidra::TYPE_INT, false);
        types->setCoreType("int4", 4, ghidra::TYPE_INT, false);
        types->setCoreType("int8", 8, ghidra::TYPE_INT, false);
        types->setCoreType("float4", 4, ghidra::TYPE_FLOAT, false);
        types->setCoreType("float8", 8, ghidra::TYPE_FLOAT, false);
        types->setCoreType("float10", 10, ghidra::TYPE_FLOAT, false);
        types->setCoreType("float16", 16, ghidra::TYPE_FLOAT, false);
        types->setCoreType("xunknown1", 1, ghidra::TYPE_UNKNOWN, false);
        types->setCoreType("xunknown2", 2, ghidra::TYPE_UNKNOWN, false);
        types->setCoreType("xunknown4", 4, ghidra::TYPE_UNKNOWN, false);
        types->setCoreType("xunknown8", 8, ghidra::TYPE_UNKNOWN, false);
        types->setCoreType("code", 1, ghidra::TYPE_CODE, false);
        types->setCoreType("char", 1, ghidra::TYPE_INT, true);
        types->setCoreType("wchar2", 2, ghidra::TYPE_INT, true);
        types->setCoreType("wchar4", 4, ghidra::TYPE_INT, true);
        types->cacheCoreTypes();
        commentdb = new ghidra::CommentDatabaseInternal();
        stringManager = new ghidra::StringManagerUnicode(this, 4096);
        cpool = new ghidra::ConstantPoolInternal();
        symboltab = new ghidra::Database(this, true);
        symboltab->attachScope(new ghidra::ScopeInternal(0, "", this), nullptr);
        symboltab->addRange(symboltab->getGlobalScope(), getDefaultDataSpace(), 0, getDefaultDataSpace()->getHighest());
        const std::vector<CallFixupDescription> call_fixups =
            injections_ ? injections_->call_fixups() : std::vector<CallFixupDescription>{};
        const std::vector<CallOtherFixupDescription> call_other_fixups =
            injections_ ? injections_->call_other_fixups() : std::vector<CallOtherFixupDescription>{};
        pcodeinjectlib = new ProviderInjectLibrary(this, translate->getUniqueStart(ghidra::Translate::INJECT),
                                                   call_fixups, call_other_fixups);
        userops.initialize(this);
        for (const CallOtherFixupDescription& description : call_other_fixups) {
            const ghidra::int4 payload_id =
                pcodeinjectlib->getPayloadId(ghidra::InjectPayload::CALLOTHERFIXUP_TYPE, description.name);
            if (payload_id < 0) {
                throw std::invalid_argument("Provider callother-fixup was not registered: " + description.name);
            }
            userops.registerInjected(description.name, description.userop_index, payload_id);
        }
        // XML compiler specifications normally register these operations while
        // decoding <volatile>. Provider architectures have no XML document, so
        // install the native defaults explicitly before volatile analysis runs.
        userops.registerBuiltin(ghidra::UserPcodeOp::BUILTIN_VOLATILE_READ);
        userops.registerBuiltin(ghidra::UserPcodeOp::BUILTIN_VOLATILE_WRITE);
        ghidra::DocumentStorage specification;
        // The bootstrap model follows `architecture.cc`'s compiler-spec
        // boundary but is deliberately assembled only from provider metadata.
        // It must not mention x86 registers, `ram`, or `stack` for an
        // architecture that did not supply those names.
        const auto xml_escape = [](std::string_view value) {
            std::string escaped;
            for (const char character : value) {
                switch (character) {
                    case '&':
                        escaped += "&amp;";
                        break;
                    case '<':
                        escaped += "&lt;";
                        break;
                    case '>':
                        escaped += "&gt;";
                        break;
                    case '\"':
                        escaped += "&quot;";
                        break;
                    case '\'':
                        escaped += "&apos;";
                        break;
                    default:
                        escaped += character;
                        break;
                }
            }
            return escaped;
        };
        const std::string model_name =
            description_.calling_convention.empty() || description_.calling_convention == "__thiscall"
                ? "provider-default"
                : description_.calling_convention;
        std::string bootstrap_stack_register = description_.stack_register;
        const auto stack_register_exists = [&](std::string_view name) {
            return std::any_of(description_.registers.begin(), description_.registers.end(),
                               [&](const RegisterDescription& reg) { return reg.name == name; });
        };
        const bool has_declared_stack_register = stack_register_exists(description_.stack_register);
        if (!stack_register_exists(bootstrap_stack_register)) {
            const auto first_register = std::find_if(
                description_.registers.begin(), description_.registers.end(),
                [](const RegisterDescription& reg) { return !reg.name.empty() && reg.location.size != 0; });
            if (first_register == description_.registers.end()) {
                throw std::invalid_argument("Architecture bootstrap requires at least one named register");
            }
            // The native ProtoModel requires a stack space even for a
            // provider that has no declared ABI stack register. Use the first
            // provider register only as a generic bootstrap anchor; never
            // synthesize an x86 register or address-space name.
            bootstrap_stack_register = first_register->name;
        }
        std::string input_register_entries;
        std::string output_register_entry;
        std::vector<std::pair<std::string, std::string>> input_register_candidates;
        for (const RegisterDescription& register_description : description_.registers) {
            if (register_description.name.empty() || register_description.location.size == 0) {
                continue;
            }
            const std::string entry = "<pentry minsize=\"1\" maxsize=\"" +
                                      std::to_string(register_description.location.size) + "\"><register name=\"" +
                                      xml_escape(register_description.name) + "\"/></pentry>";
            if (output_register_entry.empty()) {
                output_register_entry = entry;
            } else if (register_description.name != bootstrap_stack_register) {
                input_register_candidates.emplace_back(register_description.name, entry);
            }
        }
        // Keep the bootstrap model small and deterministic. Provider register
        // order remains authoritative; when more than four inputs are offered,
        // retain the first and last two slots rather than introducing an ABI
        // name or architecture-specific calling convention.
        const auto append_input = [&](std::size_t index) {
            input_register_entries += input_register_candidates[index].second;
        };
        if (input_register_candidates.size() <= 4) {
            for (std::size_t index = 0; index < input_register_candidates.size(); ++index) {
                append_input(index);
            }
        } else {
            append_input(0);
            append_input(1);
            append_input(input_register_candidates.size() - 2);
            append_input(input_register_candidates.size() - 1);
        }
        const std::string data_space = xml_escape(description_.data_space);
        const auto has_register = [&](std::string_view name) {
            return std::any_of(description_.registers.begin(), description_.registers.end(),
                               [&](const RegisterDescription& reg) { return reg.name == name; });
        };
        const bool legacy_x86 = description_.data_space == "ram" && description_.stack_register == "RSP" &&
                                has_register("RCX") && has_register("RDX") && has_register("R8") &&
                                has_register("R9") && has_register("RAX");
        std::string specification_xml;
        if (legacy_x86) {
            // Preserve the original provider's x86-64 bootstrap contract and
            // generated C output while allowing generic descriptions below.
            // Keep wide-character lowering tied to the caller's ABI description; Windows x64 uses two-byte wchar_t.
            // Ghidra distinguishes the selected default model from the named `__fastcall` model even though
            // both use the same Windows x64 register ABI. That distinction keeps default C declarations quiet.
            const bool uses_default_model =
                description_.calling_convention.empty() || description_.calling_convention == "default";
            const std::string legacy_model_name = uses_default_model ? "default" : description_.calling_convention;
            const bool has_windows_x64_float_args = has_register("XMM0_Qa") && has_register("XMM1_Qa") &&
                                                    has_register("XMM2_Qa") && has_register("XMM3_Qa");
            std::string x64_input_contents;
            std::string x64_output_contents;
            const std::string small_aggregate_input_rule =
                "<rule><datatype name=\"struct\" sizes=\"3,5,6,7\"/><convert_to_ptr/></rule>";
            const std::string small_aggregate_output_rule =
                "<rule><datatype name=\"struct\" sizes=\"3,5,6,7\"/><hidden_return/></rule>";
            if (has_windows_x64_float_args) {
                // Only advertise positional XMM alternatives when the caller supplied their Sleigh register aliases.
                x64_input_contents =
                    "<group><pentry minsize=\"4\" maxsize=\"8\" metatype=\"float\"><register name=\"XMM0_Qa\"/>"
                    "</pentry><pentry minsize=\"1\" maxsize=\"8\"><register name=\"RCX\"/></pentry></group>"
                    "<group><pentry minsize=\"4\" maxsize=\"8\" metatype=\"float\"><register name=\"XMM1_Qa\"/>"
                    "</pentry><pentry minsize=\"1\" maxsize=\"8\"><register name=\"RDX\"/></pentry></group>"
                    "<group><pentry minsize=\"4\" maxsize=\"8\" metatype=\"float\"><register name=\"XMM2_Qa\"/>"
                    "</pentry><pentry minsize=\"1\" maxsize=\"8\"><register name=\"R8\"/></pentry></group>"
                    "<group><pentry minsize=\"4\" maxsize=\"8\" metatype=\"float\"><register name=\"XMM3_Qa\"/>"
                    "</pentry><pentry minsize=\"1\" maxsize=\"8\"><register name=\"R9\"/></pentry></group>"
                    "<pentry minsize=\"1\" maxsize=\"500\" align=\"8\"><addr offset=\"40\" space=\"stack\"/>"
                    "</pentry>";
                x64_output_contents =
                    "<output><pentry minsize=\"4\" maxsize=\"8\" metatype=\"float\"><register name=\"XMM0_Qa\"/>"
                    "</pentry><pentry minsize=\"1\" maxsize=\"8\"><register name=\"RAX\"/></pentry></output>";
            } else {
                // Sparse legacy providers lack XMM aliases; retain their earlier integer-only model and wchar setup.
                x64_input_contents = "<pentry minsize=\"1\" maxsize=\"8\"><register name=\"RCX\"/></pentry>"
                                     "<pentry minsize=\"1\" maxsize=\"8\"><register name=\"RDX\"/></pentry>"
                                     "<pentry minsize=\"1\" maxsize=\"8\"><register name=\"R8\"/></pentry>"
                                     "<pentry minsize=\"1\" maxsize=\"8\"><register name=\"R9\"/></pentry>";
                x64_output_contents =
                    "<output><pentry minsize=\"1\" maxsize=\"8\"><register name=\"RAX\"/></pentry></output>";
            }
            const auto x64_prototype = [&](std::string_view name, bool this_before_return) {
                if (!has_windows_x64_float_args) {
                    // Legacy providers without XMM aliases retain their exact integer-only bootstrap contract.
                    return "<prototype name=\"" + xml_escape(name) + "\" extrapop=\"8\" stackshift=\"8\"><input>" +
                           x64_input_contents + "</input>" + x64_output_contents + "</prototype>";
                }
                std::string prototype = "<prototype name=\"" + xml_escape(name) + "\" extrapop=\"8\" stackshift=\"8\">";
                prototype += "<input pointermax=\"8\"";
                if (this_before_return) {
                    // Windows thiscall inserts its object pointer before any hidden structure-return pointer.
                    prototype += " thisbeforeretpointer=\"true\"";
                }
                prototype += ">" + x64_input_contents;
                if (!this_before_return) {
                    // The original fastcall model converts only 3/5/6/7-byte aggregates; x86-64 __thiscall does not.
                    prototype += small_aggregate_input_rule;
                }
                prototype += "</input>" + x64_output_contents;
                if (!this_before_return) {
                    // Keep the hidden return-pointer rule scoped to the original Windows fastcall model.
                    prototype.insert(prototype.size() - std::string("</output>").size(), small_aggregate_output_rule);
                }
                // Sparse providers may omit registers they never model, so only name preserved locations they declared.
                prototype += "<unaffected>";
                // Optional architectural state is declared only when this provider exports its Sleigh register.
                for (const std::string_view register_name : {std::string_view{"DF"}, std::string_view{"GS_OFFSET"}}) {
                    if (has_register(register_name)) {
                        prototype += "<register name=\"" + std::string(register_name) + "\"/>";
                    }
                }
                constexpr std::array<std::string_view, 9> windows_x64_preserved_gp{"RBX", "RBP", "RDI", "RSI", "RSP",
                                                                                   "R12", "R13", "R14", "R15"};
                for (const std::string_view register_name : windows_x64_preserved_gp) {
                    if (has_register(register_name)) {
                        prototype += "<register name=\"" + std::string(register_name) + "\"/>";
                    }
                }
                if (has_windows_x64_float_args) {
                    for (std::uint32_t index = 6; index < 16; ++index) {
                        const std::string register_name = "XMM" + std::to_string(index);
                        if (has_register(register_name)) {
                            prototype += "<register name=\"" + register_name + "\"/>";
                        }
                    }
                }
                prototype += "</unaffected><killedbycall><register name=\"RAX\"/>";
                if (has_register("XMM0")) {
                    prototype += "<register name=\"XMM0\"/>";
                }
                // The compiler spec excludes the return-address/home-space area from local stack discovery.
                prototype += "</killedbycall><localrange>"
                             "<range space=\"stack\" first=\"0xfffffffffff0bdc1\" last=\"0xffffffffffffffff\"/>"
                             "<range space=\"stack\" first=\"8\" last=\"39\"/>"
                             "</localrange></prototype>";
                return prototype;
            };
            specification_xml = "<compiler_spec><data_organization><wchar_size value=\"" +
                                std::to_string(description_.wchar_size) +
                                "\"/></data_organization><global><range space=\"ram\"/>";
            if (has_register("MXCSR")) {
                // Some legacy providers omit SIMD control state; never reference a register absent from their model.
                specification_xml += "<register name=\"MXCSR\"/>";
            }
            specification_xml += "</global>";
            specification_xml += "<stackpointer register=\"RSP\" space=\"ram\"/>";
            specification_xml += "<returnaddress><varnode space=\"stack\" offset=\"0\" size=\"8\"/></returnaddress>";
            specification_xml += "<default_proto>" +
                                 x64_prototype(legacy_model_name, legacy_model_name == "__thiscall") +
                                 "</default_proto>";
            if (legacy_model_name != "__fastcall") {
                // Alias targets must be real models; Ghidra rejects aliases whose parent is itself an alias.
                specification_xml += x64_prototype("__fastcall", false);
            }
            if (legacy_model_name != "__thiscall") {
                specification_xml += x64_prototype("__thiscall", true);
            }
            // Both standard aliases resolve directly to the real fastcall model, never through an alias chain.
            constexpr std::string_view windows_x64_alias_parent = "__fastcall";
            for (const std::string_view convention : {std::string_view{"__cdecl"}, std::string_view{"__stdcall"}}) {
                if (convention != legacy_model_name) {
                    specification_xml += "<modelalias name=\"" + xml_escape(convention) + "\" parent=\"" +
                                         xml_escape(windows_x64_alias_parent) + "\"/>";
                }
            }
            specification_xml += "</compiler_spec>";
        } else {
            specification_xml = "<compiler_spec><global><range space=\"" + data_space + "\"/></global>";
            if (getSpaceByName(description_.data_space) != nullptr) {
                specification_xml += "<stackpointer register=\"" + xml_escape(bootstrap_stack_register) +
                                     "\" space=\"" + data_space + "\"/>";
                if (has_declared_stack_register && getSpaceByName("stack") != nullptr) {
                    specification_xml += "<returnaddress><varnode space=\"stack\" offset=\"0\" size=\"" +
                                         std::to_string(description_.pointer_size) + "\"/></returnaddress>";
                }
            }
            specification_xml += "<default_proto><prototype name=\"" + xml_escape(model_name) +
                                 "\" extrapop=\"0\"><input>" + input_register_entries + "</input><output>" +
                                 output_register_entry + "</output></prototype></default_proto></compiler_spec>";
        }
        try {
            std::istringstream specification_text(specification_xml);
            ghidra::Document* document = specification.parseDocument(specification_text);
            specification.registerTag(document->getRoot());
            parseCompilerConfig(specification);
            // Compiler-spec parsing creates the stack address space after the provider's global scope exists;
            // resize each scope's range map now, matching Architecture::init before native analysis uses stack vars.
            symboltab->adjustCaches();
            apply_provider_analysis_options();
            apply_provider_volatile_ranges();
            apply_provider_readonly_ranges();
            if (defaultfp != nullptr) {
                // The architecture's implicit convention is ABI metadata, not a valid C++ identifier.
                // Preserve explicitly named models while allowing an empty/default choice to use the host ABI.
                const bool has_explicit_convention =
                    !description_.calling_convention.empty() && description_.calling_convention != "default";
                defaultfp->setPrintInDecl(has_explicit_convention);
            }
            const_cast<ghidra::Translate*>(translate)->setDefaultFloatFormats();
            ghidra::DocumentStorage empty;
            buildInstructions(empty);
            buildAction(empty);
            print->initializeFromArchitecture();
        } catch (const ghidra::LowlevelError& error) {
            // LowlevelError is not a std::exception; normalize it so frontend callers receive a stage-specific reason.
            throw std::runtime_error("Native architecture/compiler specification setup failed: " + error.explain);
        }
    }

    /// Provides the factory hook for the native Architecture base.
    ghidra::Translate* buildTranslator(ghidra::DocumentStorage&) override {
        return const_cast<ghidra::Translate*>(translate);
    }

    /// Provides the factory hook for the native Architecture base.
    void buildLoader(ghidra::DocumentStorage&) override {}

    /// Returns the already-created empty injection library.
    ghidra::PcodeInjectLibrary* buildPcodeInjectLibrary() override {
        return pcodeinjectlib;
    }

    /// Keeps the provider-created type factory.
    void buildTypegrp(ghidra::DocumentStorage&) override {}

    /// Keeps primitive type defaults supplied by TypeFactory.
    void buildCoreTypes(ghidra::DocumentStorage&) override {}

    /// Keeps the in-memory comment database.
    void buildCommentDB(ghidra::DocumentStorage&) override {}

    /// Keeps the in-memory string manager.
    void buildStringManager(ghidra::DocumentStorage&) override {}

    /// Keeps the in-memory constant pool.
    void buildConstantPool(ghidra::DocumentStorage&) override {}

    /// Keeps the empty context database.
    void buildContext(ghidra::DocumentStorage&) override {}

    /// Does not import external symbols; callers provide them through the contract.
    void buildSymbols(ghidra::DocumentStorage&) override {}

    /// Does not load processor XML; provider metadata is already materialized.
    void buildSpecFile(ghidra::DocumentStorage&) override {}

    /// Does not mutate provider address spaces after construction.
    void modifySpaces(ghidra::Translate*) override {}

    /// Resolves no architecture fields beyond the explicit description.
    void resolveArchitecture() override {
        archid = description_.name;
    }

    ArchitectureDescription description_;
    std::shared_ptr<PcodeProvider> provider_;
    std::shared_ptr<MemoryProvider> memory_;
    std::shared_ptr<InjectionProvider> injections_;
    AnalysisOptions analysis_options_;
    /// Optional value-folding allow-list; absent means every immutable range remains eligible.
    std::optional<std::vector<MemoryRangeDescription>> readonly_propagation_ranges_;
    /// Counts native architecture warning callbacks for this request-owned engine instance.
    mutable std::uint64_t warning_count_{};
    mutable std::ostringstream warnings_;
};

/// Converts the provider display-format enum to the native decompiler encoding.
///
/// The native `Datatype` and `Scope` APIs use the historical ordinal values
/// 1=hex, 2=decimal, 3=octal, 4=binary, and 5=character.
static ghidra::uint4 native_display_format(DisplayFormat format) {
    switch (format) {
        case DisplayFormat::none:
            return 0;
        case DisplayFormat::hexadecimal:
            return 1;
        case DisplayFormat::decimal:
            return 2;
        case DisplayFormat::octal:
            return 3;
        case DisplayFormat::binary:
            return 4;
        case DisplayFormat::character:
            return 5;
    }
    throw std::invalid_argument("Provider display format is invalid");
}

/// Applies a provider format only when it explicitly forces one.
///
/// Leaving the native default untouched is important for compiler-spec types
/// shared by multiple provider records. The caller owns the returned type.
static ghidra::Datatype* apply_type_display_format(ghidra::TypeFactory* types, ghidra::Datatype* type,
                                                   DisplayFormat format) {
    if (format != DisplayFormat::none) {
        types->setDisplayFormat(type, native_display_format(format));
    }
    return type;
}

/// Resolves a provider type into the native type factory while retaining the
/// provider's composite shape, signedness, explicit sizes, typedef identity,
/// and optional source declaration. Recursive types are inserted into the
/// cache before their fields are resolved so self-referential providers can be
/// represented by the native factory.
/// Composite construction follows `type.cc`'s TypeFactory/TypeStruct/TypeUnion
/// responsibilities rather than reducing provider declarations to integers.
static ghidra::Datatype* resolve_provider_type(const ProviderContext& context, ghidra::TypeFactory* types,
                                               const std::string& name, std::map<std::string, ghidra::Datatype*>& cache,
                                               std::uint32_t pointer_size, std::vector<std::string>* declarations) {
    const auto cached = cache.find(name);
    if (cached != cache.end())
        return cached->second;
    if (name == "void") {
        return types->getTypeVoid();
    }

    // Prototype recovery can represent a C pointer-to-array declarator as a transient provider name such as
    // `undefined1(*)[16]`. Preserve the ABI shape when no persistent project datatype exists for that declarator.
    // The provider has already bounded the extent; validate it again at this boundary before constructing native
    // array and pointer types.
    constexpr std::string_view pointer_array_marker{"(*)["};
    const auto pointer_array = name.find(pointer_array_marker);
    if (pointer_array != std::string::npos && pointer_array > 0U && name.back() == ']') {
        const auto extent = std::string_view{name}.substr(
            pointer_array + pointer_array_marker.size(), name.size() - pointer_array - pointer_array_marker.size() - 1U);
        std::uint64_t element_count{};
        bool valid_extent = !extent.empty();
        for (const auto digit : extent) {
            if (digit < '0' || digit > '9' || element_count > (1'048'576U - 9U) / 10U) {
                valid_extent = false;
                break;
            }
            element_count = element_count * 10U + static_cast<std::uint64_t>(digit - '0');
        }
        if (valid_extent && element_count > 0U && element_count <= 1'048'576U) {
            const auto element_name = name.substr(0U, pointer_array);
            ghidra::Datatype* element =
                resolve_provider_type(context, types, element_name, cache, pointer_size, declarations);
            ghidra::TypeArray* array = types->getTypeArray(static_cast<ghidra::int4>(element_count), element);
            if (pointer_size == 0U || pointer_size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max()))
                throw std::invalid_argument("Provider pointer-to-array has an invalid pointer size: " + name);
            const ghidra::uint4 word_size = types->getArch()->getDefaultDataSpace()->getWordSize();
            ghidra::TypePointer* pointer =
                types->getTypePointer(static_cast<ghidra::int4>(pointer_size), array, word_size);
            cache.emplace(name, pointer);
            return pointer;
        }
    }

    TypeDescription description;
    description.name = name;
    description.size = pointer_size;
    description.kind = name == "wchar_t" ? TypeKind::unicode_character
                                         : (name.find("unsigned") != std::string::npos ? TypeKind::unsigned_integer
                                                                                       : TypeKind::signed_integer);
    if (context.types) {
        if (const std::optional<TypeDescription> supplied = context.types->type_named(name)) {
            description = *supplied;
        }
    }
    const std::string effective_name = description.name.empty() ? name : description.name;
    if (effective_name != name) {
        const auto canonical_cached = cache.find(effective_name);
        if (canonical_cached != cache.end()) {
            cache.emplace(name, canonical_cached->second);
            return apply_type_display_format(types, canonical_cached->second, description.display_format);
        }
    }
    if (declarations != nullptr && !description.declaration.empty() &&
        std::find(declarations->begin(), declarations->end(), description.declaration) == declarations->end()) {
        declarations->push_back(description.declaration);
    }
    // Compiler specifications can predeclare provider names. Reusing those
    // native datatypes avoids redefining a composite when several functions
    // reference the same metadata name.
    ghidra::TypeCode* incomplete_function_type{};
    if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
        if (description.kind == TypeKind::function_definition) {
            if (existing->getMetatype() != ghidra::TYPE_CODE) {
                throw std::invalid_argument("Provider function type conflicts with an existing native type: " +
                                            effective_name);
            }
            const auto* existing_function = static_cast<const ghidra::TypeCode*>(existing);
            if (description.function_signature && existing_function->getPrototype() == nullptr) {
                if (!existing_function->isIncomplete()) {
                    throw std::invalid_argument("Provider function type conflicts with an unprototyped native type: " +
                                                effective_name);
                }
                incomplete_function_type = const_cast<ghidra::TypeCode*>(existing_function);
            } else {
                cache.emplace(name, existing);
                return apply_type_display_format(types, existing, description.display_format);
            }
        } else if (description.kind != TypeKind::pointer ||
                   (existing->getMetatype() == ghidra::TYPE_PTR &&
                    existing->getSize() == static_cast<ghidra::int4>(
                        description.size == 0U ? pointer_size : description.size))) {
            // Preserve native/provider identities for existing nonpointer types and matching-width pointers.
            // A same-named pointer of a different width must flow through the width check below.
            cache.emplace(name, existing);
            return apply_type_display_format(types, existing, description.display_format);
        }
    }

    if (description.kind == TypeKind::void_type || name == "void") {
        cache.emplace(name, types->getTypeVoid());
        return types->getTypeVoid();
    }
    if (description.kind == TypeKind::function_definition) {
        ghidra::TypeCode* function_type{};
        if (!description.function_signature) {
            function_type = types->getProviderFunctionType(effective_name);
        } else {
            const TypeFunctionSignatureDescription& signature = *description.function_signature;
            if (signature.parameters.size() >
                static_cast<std::size_t>(std::numeric_limits<ghidra::int4>::max())) {
                throw std::invalid_argument("Provider function type has too many parameters: " + effective_name);
            }
            function_type = incomplete_function_type != nullptr
                                ? incomplete_function_type
                                : types->getIncompleteProviderFunctionType(effective_name);
            // Publish the stable named node before resolving its dependencies. Imported virtual methods can point
            // back through their owning class and vtable; recursive edges must retain this exact function type.
            cache.insert_or_assign(name, function_type);
            if (effective_name != name)
                cache.insert_or_assign(effective_name, function_type);
            try {
                ghidra::PrototypePieces pieces{};
                pieces.model = resolve_provider_model(types->getArch(), signature.calling_convention);
                pieces.name = effective_name;
                pieces.outtype = resolve_provider_type(
                    context, types, signature.return_type.empty() ? std::string{"void"} : signature.return_type,
                    cache, pointer_size, declarations);
                pieces.firstVarArgSlot = -1;
                pieces.innames.reserve(signature.parameters.size());
                pieces.intypes.reserve(signature.parameters.size());
                for (const TypeFunctionParameterDescription& parameter : signature.parameters) {
                    pieces.innames.push_back(parameter.name);
                    pieces.intypes.push_back(resolve_provider_type(context, types, parameter.type_name, cache,
                                                                   pointer_size, declarations));
                }
                if (signature.variadic)
                    pieces.firstVarArgSlot = static_cast<ghidra::int4>(pieces.intypes.size());
                types->setProviderFunctionPrototype(function_type, pieces, signature.no_return);
            } catch (...) {
                const auto erase_placeholder = [&](const std::string& key) {
                    const auto found = cache.find(key);
                    if (found != cache.end() && found->second == function_type)
                        cache.erase(found);
                };
                erase_placeholder(name);
                if (effective_name != name)
                    erase_placeholder(effective_name);
                throw;
            }
        }
        cache.insert_or_assign(name, function_type);
        if (effective_name != name)
            cache.insert_or_assign(effective_name, function_type);
        return apply_type_display_format(types, function_type, description.display_format);
    }
    if (description.kind == TypeKind::pointer) {
        ghidra::Datatype* pointed_to =
            resolve_provider_type(context, types, description.element_type, cache, pointer_size, declarations);
        const std::uint32_t size = description.size == 0 ? pointer_size : description.size;
        if (size == 0 || size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider pointer type has an invalid size: " + effective_name);
        }
        if (!description.relative_parent_type.empty()) {
            ghidra::Datatype* parent = resolve_provider_type(context, types, description.relative_parent_type, cache,
                                                             pointer_size, declarations);
            if (parent->getMetatype() != ghidra::TYPE_STRUCT && parent->getMetatype() != ghidra::TYPE_ARRAY) {
                throw std::invalid_argument("Provider relative pointer parent is not a structure or array: " +
                                            effective_name);
            }
            if (description.relative_offset == 0 || description.relative_offset >= parent->getSize() ||
                description.relative_offset < -parent->getSize()) {
                throw std::invalid_argument("Provider relative pointer offset is outside its parent: " +
                                            effective_name);
            }
            const ghidra::uint4 word_size = types->getArch()->getDefaultDataSpace()->getWordSize();
            ghidra::TypePointerRel* relative =
                types->getTypePointerRel(static_cast<ghidra::int4>(size), parent, pointed_to, word_size,
                                         description.relative_offset, effective_name);
            cache.emplace(name, relative);
            return apply_type_display_format(types, relative, description.display_format);
        }
        if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
            if (existing->getMetatype() != ghidra::TYPE_PTR || existing->getSize() != static_cast<ghidra::int4>(size)) {
                throw std::invalid_argument("Provider pointer conflicts with an existing type: " + effective_name);
            }
            cache.emplace(name, existing);
            return apply_type_display_format(types, existing, description.display_format);
        }
        // `TypeFactory::getTypePointer` stores the addressable-unit width in
        // each pointer. Use the architecture data space, not byte-addressing
        // by default; this is the same invariant used by `type.cc` and the
        // pointer construction in `fspec.cc`.
        const ghidra::uint4 word_size = types->getArch()->getDefaultDataSpace()->getWordSize();
        ghidra::TypePointer* pointer =
            types->getTypePointer(static_cast<ghidra::int4>(size), pointed_to, word_size, effective_name);
        cache.emplace(name, pointer);
        return apply_type_display_format(types, pointer, description.display_format);
    }
    if (description.kind == TypeKind::array) {
        if (description.element_count > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider array has too many elements: " + effective_name);
        }
        ghidra::Datatype* element =
            resolve_provider_type(context, types, description.element_type, cache, pointer_size, declarations);
        // Native TypeArray uses the aligned element stride, not the packed
        // nominal size. Match its constructor in `type.cc` so arrays of types
        // with tail padding retain the original field layout.
        const std::uint64_t element_stride = static_cast<std::uint64_t>(element->getAlignSize());
        if (element_stride == 0 && description.element_count != 0) {
            throw std::invalid_argument("Provider array element has no aligned storage: " + effective_name);
        }
        if (description.element_count != 0 &&
            element_stride > std::numeric_limits<std::uint64_t>::max() / description.element_count) {
            throw std::invalid_argument("Provider array size overflows the native type limit: " + effective_name);
        }
        const std::uint64_t array_size = element_stride * description.element_count;
        if (array_size > static_cast<std::uint64_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider array size overflows the native type limit: " + effective_name);
        }
        if (description.size != 0 && description.size != array_size) {
            throw std::invalid_argument("Provider array size does not match its element layout: " + effective_name);
        }
        if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
            if (existing->getMetatype() != ghidra::TYPE_ARRAY ||
                existing->getSize() != static_cast<ghidra::int4>(array_size)) {
                throw std::invalid_argument("Provider array conflicts with an existing type: " + effective_name);
            }
            cache.emplace(name, existing);
            return apply_type_display_format(types, existing, description.display_format);
        }
        ghidra::TypeArray* array = types->getTypeArray(static_cast<ghidra::int4>(description.element_count), element);
        cache.emplace(name, array);
        return apply_type_display_format(types, array, description.display_format);
    }
    if (description.kind == TypeKind::enumeration) {
        const std::uint32_t enum_size = description.size == 0 ? pointer_size : description.size;
        if (enum_size == 0 || enum_size > 8U ||
            enum_size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider enumeration has an invalid size: " + effective_name);
        }
        ghidra::Datatype* existing = types->findByName(effective_name);
        if (existing != nullptr &&
            (!existing->isEnumType() || existing->getSize() != static_cast<ghidra::int4>(enum_size))) {
            throw std::invalid_argument("Provider enumeration conflicts with an existing type: " + effective_name);
        }
        auto* enumeration =
            existing == nullptr
                ? types->getTypeEnum(effective_name, static_cast<ghidra::int4>(enum_size), description.signed_value)
                : static_cast<ghidra::TypeEnum*>(existing);
        const std::uint64_t value_mask = enum_size >= sizeof(std::uint64_t)
                                             ? std::numeric_limits<std::uint64_t>::max()
                                             : (std::uint64_t{1} << (enum_size * 8U)) - 1U;
        std::map<ghidra::uintb, ghidra::string> values;
        for (const TypeEnumValueDescription& value : description.enum_values) {
            if (value.name.empty()) {
                throw std::invalid_argument("Provider enumeration contains an unnamed value: " + effective_name);
            }
            values[static_cast<ghidra::uintb>(static_cast<std::uint64_t>(value.value) & value_mask)] = value.name;
        }
        types->setEnumValues(values, enumeration);
        cache.emplace(name, enumeration);
        return apply_type_display_format(types, enumeration, description.display_format);
    }
    if (description.kind == TypeKind::structure || description.kind == TypeKind::union_type) {
        const bool is_union = description.kind == TypeKind::union_type;
        const ghidra::type_metatype expected_metatype = is_union ? ghidra::TYPE_UNION : ghidra::TYPE_STRUCT;
        ghidra::Datatype* composite = types->findByName(effective_name);
        if (composite != nullptr) {
            if (composite->getMetatype() != expected_metatype) {
                throw std::invalid_argument("Provider type changes composite kind: " + effective_name);
            }
            // A complete native definition may have come from another
            // provider lookup or compiler specification. Reuse it instead of
            // passing it through assignRawFields a second time.
            if (!composite->isIncomplete()) {
                if (description.size != 0 && composite->getSize() != static_cast<ghidra::int4>(description.size)) {
                    throw std::invalid_argument("Provider composite conflicts with an existing type: " +
                                                effective_name);
                }
                cache.emplace(name, composite);
                return apply_type_display_format(types, composite, description.display_format);
            }
        } else {
            composite = is_union ? static_cast<ghidra::Datatype*>(types->getTypeUnion(effective_name))
                                 : static_cast<ghidra::Datatype*>(types->getTypeStruct(effective_name));
        }
        cache.emplace(name, composite);
        std::vector<ghidra::TypeField> fields;
        ghidra::int4 field_id = 0;
        std::vector<ghidra::TypeBitField> bitfields;
        const auto align_up = [&](std::uint64_t value, std::uint64_t alignment) -> std::uint64_t {
            if (alignment <= 1) {
                return value;
            }
            const std::uint64_t remainder = value % alignment;
            if (remainder == 0) {
                return value;
            }
            const std::uint64_t result = value + alignment - remainder;
            if (result < value) {
                throw std::invalid_argument("Provider composite layout overflows: " + effective_name);
            }
            return result;
        };
        // Provider layouts can be authoritative even when their declared size is not rounded to native field
        // alignment; PDB structs use this path to retain CodeView member offsets and sizeof exactly.
        const bool explicit_layout = description.explicit_layout ||
                                     (description.explicit_bitfield_layout && !description.bitfields.empty());

        std::uint64_t inferred_size = 0;
        std::uint64_t maximum_alignment = 1;
        ghidra::uint4 exact_layout_flags = 0;
        if (is_union) {
            if (!description.bitfields.empty()) {
                throw std::invalid_argument("Provider unions do not support bitfields: " + effective_name);
            }
            for (const TypeFieldDescription& field : description.fields) {
                ghidra::Datatype* field_type =
                    resolve_provider_type(context, types, field.type_name, cache, pointer_size, declarations);
                if (field_type->getSize() <= 0) {
                    throw std::invalid_argument("Provider union field has no storage: " + effective_name);
                }
                fields.emplace_back(field_id++, 0, field.name, field_type);
                inferred_size = std::max(inferred_size, static_cast<std::uint64_t>(field_type->getSize()));
                maximum_alignment = std::max(maximum_alignment, static_cast<std::uint64_t>(field_type->getAlignment()));
            }
        } else if (explicit_layout) {
            auto* structure = static_cast<ghidra::TypeStruct*>(composite);
            std::uint64_t explicit_end = 0;
            const bool is_big_endian = types->getArch()->getDefaultDataSpace()->isBigEndian();
            // Exact provider offsets must survive installation; native auto-layout would repack them by declaration
            // order.
            if (!description.bitfields.empty())
                exact_layout_flags = ghidra::Datatype::has_bitfields;
            std::vector<std::pair<std::uint64_t, std::uint64_t>> ordinary_field_ranges;
            for (const TypeFieldDescription& field : description.fields) {
                ghidra::Datatype* field_type =
                    resolve_provider_type(context, types, field.type_name, cache, pointer_size, declarations);
                if (field_type->getSize() <= 0) {
                    throw std::invalid_argument("Provider structure field has no storage: " + effective_name);
                }
                const std::uint64_t field_begin = field.offset;
                const std::uint64_t field_end = field_begin + static_cast<std::uint64_t>(field_type->getSize());
                if (field_end < field_begin ||
                    (description.size != 0U && field_end > static_cast<std::uint64_t>(description.size))) {
                    throw std::invalid_argument("Provider structure field exceeds its declared size: " +
                                                effective_name);
                }
                for (const auto& [existing_begin, existing_end] : ordinary_field_ranges) {
                    if (field_begin < existing_end && existing_begin < field_end) {
                        throw std::invalid_argument("Provider structure fields overlap: " + effective_name);
                    }
                }
                ordinary_field_ranges.emplace_back(field_begin, field_end);
                explicit_end = std::max(explicit_end, field_end);
                maximum_alignment = std::max(maximum_alignment, static_cast<std::uint64_t>(field_type->getAlignment()));
                fields.emplace_back(field_id++, static_cast<ghidra::int4>(field.offset), field.name, field_type);
            }
            for (const TypeBitFieldDescription& description_bitfield : description.bitfields) {
                if (description_bitfield.name.empty() || description_bitfield.bit_count == 0 ||
                    description_bitfield.storage_length == 0 ||
                    static_cast<std::uint64_t>(description_bitfield.bit_offset) + description_bitfield.bit_count >
                        static_cast<std::uint64_t>(description_bitfield.storage_length) * 8U ||
                    description_bitfield.group > description.fields.size()) {
                    throw std::invalid_argument("Provider structure contains an invalid bitfield: " + effective_name);
                }
                ghidra::Datatype* field_type = resolve_provider_type(context, types, description_bitfield.type_name,
                                                                     cache, pointer_size, declarations);
                const ghidra::type_metatype metatype = field_type->getMetatype();
                if (metatype != ghidra::TYPE_INT && metatype != ghidra::TYPE_UINT && metatype != ghidra::TYPE_BOOL) {
                    throw std::invalid_argument("Provider bitfield type is not an integer: " + effective_name);
                }
                const std::uint64_t type_bits = static_cast<std::uint64_t>(field_type->getSize()) * 8U;
                if (description_bitfield.bit_count > type_bits) {
                    throw std::invalid_argument("Provider bitfield exceeds its storage type: " + effective_name);
                }
                const auto byte_offset = static_cast<ghidra::int4>(description_bitfield.byte_offset);
                const auto storage_length = static_cast<ghidra::int4>(description_bitfield.storage_length);
                const auto bit_offset = static_cast<ghidra::int4>(description_bitfield.bit_offset);
                const auto bit_count = static_cast<ghidra::int4>(description_bitfield.bit_count);
                explicit_end = std::max(explicit_end, static_cast<std::uint64_t>(description_bitfield.byte_offset) +
                                                          description_bitfield.storage_length);
                if (description.size != 0U &&
                    explicit_end > static_cast<std::uint64_t>(description.size)) {
                    throw std::invalid_argument("Provider bitfield exceeds its declared structure size: " +
                                                effective_name);
                }
                maximum_alignment = std::max(maximum_alignment, static_cast<std::uint64_t>(field_type->getAlignment()));
                bitfields.emplace_back(static_cast<ghidra::int4>(bitfields.size()), bit_count, is_big_endian,
                                       description_bitfield.name, field_type);
                bitfields.back().bits =
                    ghidra::BitRange(byte_offset, storage_length, bit_offset, bit_count, is_big_endian);
            }

            for (std::size_t left = 0; left < bitfields.size(); ++left) {
                for (std::size_t right = left + 1; right < bitfields.size(); ++right) {
                    const auto overlap = bitfields[left].bits.overlapTest(bitfields[right].bits);
                    if (overlap != -1 && overlap != 1) {
                        throw std::invalid_argument("Provider bitfields overlap: " + effective_name);
                    }
                }
                for (const ghidra::TypeField& field : fields) {
                    const ghidra::BitRange field_range(field.offset, field.type->getSize(), is_big_endian);
                    const auto overlap = bitfields[left].bits.overlapTest(field_range);
                    if (overlap != -1 && overlap != 1) {
                        throw std::invalid_argument("Provider bitfield overlaps an ordinary field: " + effective_name);
                    }
                }
            }
            std::ranges::stable_sort(fields, {}, &ghidra::TypeField::offset);
            std::ranges::stable_sort(bitfields, [](const auto& left, const auto& right) {
                const auto left_end = left.bits.byteOffset + left.bits.byteSize;
                const auto right_end = right.bits.byteOffset + right.bits.byteSize;
                if (left_end != right_end)
                    return left_end < right_end;
                if (left.bits.byteOffset != right.bits.byteOffset)
                    return left.bits.byteOffset < right.bits.byteOffset;
                return left.bits.leastSigBit < right.bits.leastSigBit;
            });
            for (std::size_t index = 0; index < bitfields.size(); ++index)
                bitfields[index].ident = static_cast<ghidra::int4>(index);
            inferred_size = description.explicit_layout && description.size != 0U
                                ? explicit_end
                                : align_up(explicit_end, maximum_alignment);
        } else {
            const bool has_bitfields = !description.bitfields.empty();
            std::uint64_t cursor = 0;
            std::vector<std::uint32_t> adjusted_groups(description.fields.size() + 1U);
            std::uint32_t padding_count = 0;
            for (std::size_t index = 0; index < description.fields.size(); ++index) {
                const TypeFieldDescription& field = description.fields[index];
                ghidra::Datatype* field_type =
                    resolve_provider_type(context, types, field.type_name, cache, pointer_size, declarations);
                if (field_type->getSize() <= 0) {
                    throw std::invalid_argument("Provider structure field has no storage: " + effective_name);
                }
                if (has_bitfields && field.offset != 0) {
                    throw std::invalid_argument(
                        "Provider structures with bitfields must use native declaration-order offsets: " +
                        effective_name);
                }
                const std::uint64_t aligned_cursor =
                    align_up(cursor, static_cast<std::uint64_t>(field_type->getAlignment()));
                const std::uint64_t requested_offset = field.offset;
                if (!has_bitfields && requested_offset < aligned_cursor) {
                    throw std::invalid_argument("Provider structure field offsets overlap or are out of order: " +
                                                effective_name);
                }
                const std::uint64_t target = has_bitfields ? aligned_cursor : requested_offset;
                if (!has_bitfields && target > aligned_cursor) {
                    const std::uint64_t gap = target - aligned_cursor;
                    if (gap > static_cast<std::uint64_t>(std::numeric_limits<ghidra::int4>::max())) {
                        throw std::invalid_argument("Provider structure padding is too large: " + effective_name);
                    }
                    fields.emplace_back(field_id++, -1, "__provider_padding_" + std::to_string(padding_count++),
                                        types->getBase(static_cast<ghidra::int4>(gap), ghidra::TYPE_UNKNOWN));
                    cursor = target;
                }
                if (has_bitfields) {
                    adjusted_groups[index] = static_cast<std::uint32_t>(fields.size());
                }
                fields.emplace_back(field_id++, -1, field.name, field_type);
                cursor = target + static_cast<std::uint64_t>(field_type->getAlignSize());
                maximum_alignment = std::max(maximum_alignment, static_cast<std::uint64_t>(field_type->getAlignment()));
            }
            adjusted_groups.back() = static_cast<std::uint32_t>(fields.size());

            std::optional<std::uint32_t> previous_group;
            std::map<std::uint32_t, std::uint64_t> group_bits;
            std::map<std::uint32_t, std::uint32_t> group_alignment;
            for (const TypeBitFieldDescription& bitfield : description.bitfields) {
                if (bitfield.name.empty() || bitfield.bit_count == 0 || bitfield.group > description.fields.size()) {
                    throw std::invalid_argument("Provider structure contains an invalid bitfield: " + effective_name);
                }
                if (previous_group && bitfield.group < *previous_group) {
                    throw std::invalid_argument("Provider bitfield groups are not in declaration order: " +
                                                effective_name);
                }
                previous_group = bitfield.group;
                ghidra::Datatype* field_type =
                    resolve_provider_type(context, types, bitfield.type_name, cache, pointer_size, declarations);
                const ghidra::type_metatype metatype = field_type->getMetatype();
                if (metatype != ghidra::TYPE_INT && metatype != ghidra::TYPE_UINT && metatype != ghidra::TYPE_BOOL) {
                    throw std::invalid_argument("Provider bitfield type is not an integer: " + effective_name);
                }
                const std::uint64_t type_bits = static_cast<std::uint64_t>(field_type->getSize()) * 8U;
                if (bitfield.bit_count > type_bits) {
                    throw std::invalid_argument("Provider bitfield exceeds its storage type: " + effective_name);
                }
                const std::uint32_t native_group = adjusted_groups[bitfield.group];
                bitfields.emplace_back(
                    static_cast<ghidra::int4>(native_group), static_cast<ghidra::int4>(bitfield.bit_count),
                    types->getArch()->getDefaultDataSpace()->isBigEndian(), bitfield.name, field_type);
                group_bits[native_group] += bitfield.bit_count;
                group_alignment[native_group] =
                    std::max(group_alignment[native_group], static_cast<std::uint32_t>(field_type->getAlignment()));
            }

            // Recalculate the exact layout used by TypeStruct::assignFieldOffsets
            // so an explicitly reported size can be checked before and after
            // native field assignment, including interleaved bitfield groups.
            cursor = 0;
            maximum_alignment = 1;
            for (std::size_t position = 0; position <= fields.size(); ++position) {
                const auto group = group_bits.find(static_cast<std::uint32_t>(position));
                if (group != group_bits.end()) {
                    const std::uint64_t alignment = group_alignment.at(group->first);
                    cursor = align_up(cursor, alignment);
                    cursor += (group->second + 7U) / 8U;
                    maximum_alignment = std::max(maximum_alignment, alignment);
                }
                if (position == fields.size()) {
                    break;
                }
                const ghidra::Datatype* field_type = fields[position].type;
                cursor = align_up(cursor, static_cast<std::uint64_t>(field_type->getAlignment()));
                cursor += static_cast<std::uint64_t>(field_type->getAlignSize());
                maximum_alignment = std::max(maximum_alignment, static_cast<std::uint64_t>(field_type->getAlignment()));
            }
            inferred_size = align_up(cursor, maximum_alignment);
        }
        if (description.size != 0) {
            if (description.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max()) ||
                description.size < inferred_size) {
                throw std::invalid_argument("Provider composite type has an incompatible size: " + effective_name);
            }
            if (is_union) {
                if (description.size > inferred_size) {
                    fields.emplace_back(
                        field_id++, 0, "__provider_padding",
                        types->getBase(static_cast<ghidra::int4>(description.size), ghidra::TYPE_UNKNOWN));
                }
            } else if (!explicit_layout && description.size > inferred_size) {
                const ghidra::int4 padding_size = static_cast<ghidra::int4>(description.size - inferred_size);
                fields.emplace_back(field_id++, -1, "__provider_padding",
                                    types->getBase(padding_size, ghidra::TYPE_UNKNOWN));
            }
        }
        if (is_union) {
            auto* union_type = static_cast<ghidra::TypeUnion*>(composite);
            types->assignRawFields(union_type, fields);
        } else if (explicit_layout && description.size == 0U && fields.empty() && bitfields.empty()) {
            // Ghidra GZF records can contain a forward-declared structure with no known extent or members.
            // TypeFactory::getTypeStruct already created the correct incomplete native type. Keep it incomplete so
            // pointers to it remain usable; inventing a one-byte layout would misrepresent by-value storage.
        } else if (explicit_layout) {
            auto* structure = static_cast<ghidra::TypeStruct*>(composite);
            const std::uint64_t final_size = description.size == 0 ? inferred_size : description.size;
            const std::uint64_t final_alignment =
                description.alignment == 0 ? maximum_alignment : description.alignment;
            if (final_size > static_cast<std::uint64_t>(std::numeric_limits<ghidra::int4>::max()) ||
                final_alignment > static_cast<std::uint64_t>(std::numeric_limits<ghidra::int4>::max())) {
                throw std::invalid_argument("Provider structure layout exceeds native limits: " + effective_name);
            }
            types->assignExplicitFields(structure, fields, bitfields, static_cast<ghidra::int4>(final_size),
                                        static_cast<ghidra::int4>(final_alignment), exact_layout_flags);
        } else {
            auto* structure = static_cast<ghidra::TypeStruct*>(composite);
            types->assignRawFields(structure, fields, bitfields);
        }
        if (description.size != 0 && composite->getSize() != static_cast<ghidra::int4>(description.size)) {
            throw std::invalid_argument("Native composite layout does not match provider size: " + effective_name);
        }
        return apply_type_display_format(types, composite, description.display_format);
    }

    if (description.kind == TypeKind::unicode_character) {
        const std::uint32_t size = description.size == 0 ? 2 : description.size;
        if (size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider unicode type has an invalid size: " + effective_name);
        }
        if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
            if (existing->getMetatype() != ghidra::TYPE_INT || existing->getSize() != static_cast<ghidra::int4>(size)) {
                throw std::invalid_argument("Provider unicode type conflicts with an existing type: " + effective_name);
            }
            cache.emplace(name, existing);
            return apply_type_display_format(types, existing, description.display_format);
        }
        ghidra::Datatype* result =
            types->getProviderUnicode(effective_name, static_cast<ghidra::int4>(size), ghidra::TYPE_INT);
        cache.emplace(name, result);
        return apply_type_display_format(types, result, description.display_format);
    }
    if (description.kind == TypeKind::typedef_type) {
        if (description.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider typedef has an invalid size: " + effective_name);
        }
        ghidra::Datatype* underlying =
            description.element_type.empty()
                ? types->getBase(static_cast<ghidra::int4>(description.size == 0 ? 1 : description.size),
                                 description.signed_value ? ghidra::TYPE_INT : ghidra::TYPE_UINT)
                : resolve_provider_type(context, types, description.element_type, cache, pointer_size, declarations);
        if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
            if (existing->getTypedef() != underlying || existing->getSize() != underlying->getSize()) {
                throw std::invalid_argument("Provider typedef conflicts with an existing type: " + effective_name);
            }
            cache.emplace(name, existing);
            return apply_type_display_format(types, existing, description.display_format);
        }
        ghidra::Datatype* result = types->getTypedef(underlying, effective_name, 0, 0);
        cache.emplace(name, result);
        return apply_type_display_format(types, result, description.display_format);
    }
    const ghidra::type_metatype metatype = description.kind == TypeKind::unknown            ? ghidra::TYPE_UNKNOWN
                                           : description.kind == TypeKind::boolean          ? ghidra::TYPE_BOOL
                                           : description.kind == TypeKind::floating_point   ? ghidra::TYPE_FLOAT
                                           : description.kind == TypeKind::unsigned_integer ? ghidra::TYPE_UINT
                                           : description.kind == TypeKind::signed_integer && !description.signed_value
                                               ? ghidra::TYPE_UINT
                                               : ghidra::TYPE_INT;
    if (description.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
        throw std::invalid_argument("Provider type has an invalid size: " + effective_name);
    }
    const ghidra::int4 size = static_cast<ghidra::int4>(description.size == 0 ? 1 : description.size);
    if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
        if (existing->getMetatype() != metatype || existing->getSize() != size) {
            throw std::invalid_argument("Provider base type conflicts with an existing type: " + effective_name);
        }
        cache.emplace(name, existing);
        return apply_type_display_format(types, existing, description.display_format);
    }
    ghidra::Datatype* result = types->getBase(size, metatype, effective_name);
    cache.emplace(name, result);
    return apply_type_display_format(types, result, description.display_format);
}

/// Rebuilds one portable datatype value through the importing Architecture's TypeFactory.
/// @param descriptor Pointer-free object emitted by `encode_portable_datatype`, or JSON null.
/// @param architecture Architecture that owns every datatype returned by this function.
/// @param context Provider metadata used when a named type is not part of the native architecture core.
/// @param type_cache Per-Architecture provider type cache, shared with prototype construction.
/// @param pointer_size Architecture pointer width used by provider type resolution.
/// @param declarations Receives any named provider declarations needed by the generated C source.
/// @param depth Current dependency nesting depth; recursive anonymous shapes are limited to 64 levels.
/// @return Fresh Architecture-owned datatype equivalent to the serialized value, or null for JSON null.
/// @throws std::invalid_argument when a shape, metatype, type name, or address space cannot be restored safely.
/// @throws std::length_error when the type dependency tree exceeds its nesting bound.
static ghidra::Datatype* decode_portable_datatype(
    const nlohmann::json& descriptor, ghidra::Architecture* architecture, const ProviderContext& context,
    std::map<std::string, ghidra::Datatype*>& type_cache, std::uint32_t pointer_size,
    std::vector<std::string>* declarations, std::uint32_t depth) {
    if (descriptor.is_null())
        return nullptr;
    if (!descriptor.is_object())
        throw std::invalid_argument("High-Pcode cache datatype descriptor must be an object or null");
    if (depth > 64U)
        throw std::length_error("High-Pcode cache datatype dependency exceeds its nesting limit");

    const std::string kind = descriptor.at("kind").get<std::string>();
    const std::string name = descriptor.at("name").get<std::string>();
    const std::uint32_t size = descriptor.at("size").get<std::uint32_t>();
    const std::uint32_t metatype_value = descriptor.at("metatype").get<std::uint32_t>();
    if (size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max()) ||
        metatype_value > ghidra::TYPE_VOID)
        throw std::invalid_argument("High-Pcode cache datatype descriptor has an invalid size or metatype");

    ghidra::Datatype* type = nullptr;
    if (kind == "named") {
        if (name.empty())
            throw std::invalid_argument("High-Pcode cache named datatype has an empty name");
        type = architecture->types->findByName(name);
        if (type == nullptr) {
            try {
                type = resolve_provider_type(context, architecture->types, name, type_cache, pointer_size, declarations);
            } catch (const std::exception&) {
                type = nullptr;
            }
        }
    } else if (kind == "base") {
        if (!name.empty() || size == 0U)
            throw std::invalid_argument("High-Pcode cache anonymous base datatype has invalid identity");
        const auto metatype = static_cast<ghidra::type_metatype>(metatype_value);
        if (metatype != ghidra::TYPE_INT && metatype != ghidra::TYPE_UINT && metatype != ghidra::TYPE_UNKNOWN &&
            metatype != ghidra::TYPE_BOOL && metatype != ghidra::TYPE_FLOAT)
            throw std::invalid_argument("High-Pcode cache anonymous base datatype uses a non-base metatype");
        type = architecture->types->getBase(static_cast<ghidra::int4>(size), metatype);
    } else if (kind == "pointer") {
        if (!name.empty() || size == 0U)
            throw std::invalid_argument("High-Pcode cache anonymous pointer has invalid identity");
        ghidra::Datatype* target = decode_portable_datatype(descriptor.at("target"), architecture, context, type_cache,
                                                            pointer_size, declarations, depth + 1U);
        if (target == nullptr)
            throw std::invalid_argument("High-Pcode cache pointer has no pointed-to datatype");
        const std::uint32_t word_size = descriptor.at("wordSize").get<std::uint32_t>();
        if (word_size == 0U || word_size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max()))
            throw std::invalid_argument("High-Pcode cache pointer has an invalid addressable-unit size");
        const nlohmann::json& space_json = descriptor.at("space");
        if (space_json.is_null()) {
            type = architecture->types->getTypePointer(static_cast<ghidra::int4>(size), target, word_size);
        } else {
            const std::string space_name = space_json.get<std::string>();
            ghidra::AddrSpace* space = architecture->getSpaceByName(space_name);
            if (space == nullptr || space->getWordSize() != word_size || space->getAddrSize() != size)
                throw std::invalid_argument("High-Pcode cache pointer names an incompatible address space");
            type = architecture->types->getTypePointerWithSpace(target, space, name);
        }
    } else if (kind == "pointerRelative") {
        if (!name.empty() || size == 0U)
            throw std::invalid_argument("High-Pcode cache anonymous relative pointer has invalid identity");
        ghidra::Datatype* parent = decode_portable_datatype(descriptor.at("parent"), architecture, context, type_cache,
                                                            pointer_size, declarations, depth + 1U);
        ghidra::Datatype* target = decode_portable_datatype(descriptor.at("target"), architecture, context, type_cache,
                                                            pointer_size, declarations, depth + 1U);
        if (parent == nullptr || target == nullptr)
            throw std::invalid_argument("High-Pcode cache relative pointer has an invalid parent or target");
        const std::uint32_t word_size = descriptor.at("wordSize").get<std::uint32_t>();
        const std::int32_t byte_offset = descriptor.at("byteOffset").get<std::int32_t>();
        if (word_size == 0U || word_size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max()))
            throw std::invalid_argument("High-Pcode cache relative pointer has an invalid addressable-unit size");
        type = architecture->types->getTypePointerRel(static_cast<ghidra::int4>(size), parent, target,
                                                      static_cast<ghidra::int4>(word_size), byte_offset, name);
    } else if (kind == "array") {
        if (!name.empty())
            throw std::invalid_argument("High-Pcode cache anonymous array has an unexpected name");
        ghidra::Datatype* element = decode_portable_datatype(descriptor.at("element"), architecture, context, type_cache,
                                                             pointer_size, declarations, depth + 1U);
        const std::uint32_t element_count = descriptor.at("elementCount").get<std::uint32_t>();
        if (element == nullptr || element_count == 0U ||
            element_count > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max()))
            throw std::invalid_argument("High-Pcode cache array has an invalid element type or count");
        type = architecture->types->getTypeArray(static_cast<ghidra::int4>(element_count), element);
    } else {
        throw std::invalid_argument("High-Pcode cache datatype kind is unsupported");
    }

    if (type == nullptr || type->getName() != name || type->getSize() != static_cast<ghidra::int4>(size) ||
        static_cast<std::uint32_t>(type->getMetatype()) != metatype_value)
        throw std::invalid_argument("High-Pcode cache datatype descriptor does not match the importing architecture");
    return type;
}

/// Resolves a provider calling-convention name to a native model. The
/// architecture default is used for the explicit `default` value. Recognized
/// conventions are registered by the provider compiler-spec bootstrap; any
/// other name remains a native unknown model and is retained in declarations.
static ghidra::ProtoModel* resolve_provider_model(ghidra::Architecture* architecture, std::string_view convention) {
    if (convention.empty() || convention == "default") {
        return architecture->defaultfp;
    }
    if (ghidra::ProtoModel* model = architecture->getModel(std::string(convention)); model != nullptr) {
        return model;
    }
    return architecture->createUnknownModel(std::string(convention));
}

/// Builds the flags that preserve one provider parameter's declared storage interpretation.
/// @param parameter Provider parameter whose indirect-storage contract must survive native symbol creation.
/// @return Type/name/size locks plus native indirect-storage and implicit-receiver bits when requested.
static ghidra::uint4 provider_parameter_flags(const PrototypeParameterDescription& parameter) {
    // `indirectstorage` changes how native analysis relates the ABI slot to the logical value; pointer spelling alone
    // cannot preserve that distinction when compiler-spec storage and the provider's declared type differ.
    return ghidra::ParameterPieces::typelock | ghidra::ParameterPieces::namelock | ghidra::ParameterPieces::sizelock |
           (parameter.indirect_storage ? ghidra::ParameterPieces::indirectstorage : 0U) |
           (parameter.this_pointer ? ghidra::ParameterPieces::isthis : 0U);
}

/// Reuses a convention-assigned parameter location while imposing provider storage, receiver, and indirect-value facts.
/// @param assigned Native parameter slot whose ABI address and type have already been selected by the model.
/// @param parameter Provider metadata supplying the logical name and parameter-role assertions.
/// @return Locked parameter pieces at the assigned location with the indirect-storage bit applied.
static ghidra::ParameterPieces reflag_assigned_parameter(ghidra::ProtoParameter* assigned,
                                                         const PrototypeParameterDescription& parameter,
                                                         ghidra::Datatype* declared_type) {
    if (assigned == nullptr)
        throw ghidra::BadDataError("Indirect provider parameter has no convention-assigned ABI location");
    if (declared_type == nullptr)
        throw ghidra::BadDataError("Provider parameter has no resolved declared type");

    ghidra::ParameterPieces result{};
    result.addr = assigned->getAddress();
    // Keep the ABI-assigned slot, but do not keep its provisional type. In particular, native x64 models
    // initially assign an implicit receiver as void*; the provider's resolved class pointer is authoritative.
    result.type = declared_type;
    result.flags = provider_parameter_flags(parameter);
    // Preserve ABI roles already assigned by the model when replacing the native parameter record.
    if (assigned->isThisPointer())
        result.flags |= ghidra::ParameterPieces::isthis;
    if (assigned->isHiddenReturn())
        result.flags |= ghidra::ParameterPieces::hiddenretparm;
    return result;
}

/// Applies provider types, the requested calling convention, and exact
/// parameter/return storage without asking the bootstrap ABI to reassign any
/// explicitly supplied locations. The model fills omitted locations, while
/// provider locations override those entries exactly.
/// Storage installation follows `fspec.cc`'s FuncProto::setPieces/setParam
/// contract so void returns without explicit storage remain valid native
/// prototypes.
static void apply_provider_prototype(ghidra::Architecture* architecture, ghidra::Funcdata* data,
                                     const std::string& function_name, const PrototypeDescription& prototype,
                                     const ProviderContext& context, std::uint32_t pointer_size,
                                     std::map<std::string, ghidra::Datatype*>& type_cache,
                                     std::vector<std::string>* declarations,
                                     bool infer_missing_root_return_storage = false) {
    telemetry::Span prototype_span{"decompiler.prototype.install", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "decompiler"};
    prototype_span.attribute("recode.function.name", function_name.substr(0, 256));
    prototype_span.attribute("recode.function.address_hex", detail::hex_offset(data->getAddress().getOffset()));
    prototype_span.attribute("recode.decompiler.prototype.source", "provider_metadata");
    prototype_span.attribute("recode.decompiler.prototype.is_root", infer_missing_root_return_storage);
    prototype_span.attribute("recode.decompiler.prototype.parameter_count",
                             static_cast<std::int64_t>(prototype.parameters.size()));
    prototype_span.attribute("recode.decompiler.prototype.this_pointer_count",
                             static_cast<std::int64_t>(std::ranges::count_if(
                                 prototype.parameters, [](const PrototypeParameterDescription& parameter) {
                                     return parameter.this_pointer;
                                 })));
    prototype_span.attribute("recode.decompiler.prototype.return_storage_piece_count",
                             static_cast<std::int64_t>(prototype.return_storage_pieces.size() +
                                                       static_cast<std::size_t>(prototype.return_storage.has_value())));
    prototype_span.attribute("recode.decompiler.prototype.return_type", prototype.return_type.substr(0, 256));
    prototype_span.attribute("recode.decompiler.prototype.infer_inputs", prototype.infer_inputs);
    prototype_span.attribute("recode.decompiler.prototype.calling_convention", prototype.calling_convention);
    prototype_span.attribute("recode.decompiler.prototype.variadic", prototype.variadic);
    prototype_span.attribute("recode.decompiler.prototype.no_return", prototype.no_return);
    prototype_span.attribute("recode.decompiler.prototype.inline", prototype.inline_function);
    prototype_span.attribute("recode.decompiler.prototype.hidden_return_storage",
                             prototype.hidden_return_storage.has_value());
    prototype_span.attribute("recode.decompiler.prototype.call_fixup_present", prototype.call_fixup.has_value());
    ghidra::PrototypePieces pieces{};
    pieces.model = resolve_provider_model(architecture, prototype.calling_convention);
    pieces.name = function_name;
    pieces.outtype = resolve_provider_type(context, architecture->types, prototype.return_type, type_cache,
                                           pointer_size, declarations);
    pieces.firstVarArgSlot = -1;
    if (prototype.hidden_return_storage) {
        if (prototype.return_type.empty() || prototype.return_type == "void") {
            throw std::invalid_argument("A hidden return storage requires a non-void provider return type");
        }
        const std::string hidden_type_name = prototype.return_type + " *";
        ghidra::Datatype* hidden_type = architecture->types->findByName(hidden_type_name);
        if (hidden_type == nullptr) {
            const ghidra::uint4 word_size = architecture->getDefaultDataSpace()->getWordSize();
            hidden_type = architecture->types->getTypePointer(static_cast<ghidra::int4>(pointer_size), pieces.outtype,
                                                              word_size, hidden_type_name);
        }
        pieces.innames.push_back("rethidden");
        pieces.intypes.push_back(hidden_type);
    }
    for (const PrototypeParameterDescription& parameter : prototype.parameters) {
        pieces.innames.push_back(parameter.name);
        pieces.intypes.push_back(resolve_provider_type(context, architecture->types, parameter.type_name, type_cache,
                                                       pointer_size, declarations));
    }
    if (prototype.variadic) {
        if (pieces.intypes.size() > static_cast<std::size_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider variadic prototype has too many fixed parameters");
        }
        // Ghidra's firstVarArgSlot counts the fixed native input slots, including
        // an explicitly described hidden return pointer.
        pieces.firstVarArgSlot = static_cast<ghidra::int4>(pieces.intypes.size());
    }

    ghidra::FuncProto& function_prototype = data->getFuncProto();
    const bool has_ordered_storage =
        !prototype.return_storage_pieces.empty() ||
        std::any_of(prototype.parameters.begin(), prototype.parameters.end(),
                    [](const PrototypeParameterDescription& parameter) { return !parameter.storage_pieces.empty(); });
    const std::vector<Storage> return_storage = provider_storage_sequence(
        prototype.return_storage, prototype.return_storage_pieces, "Prototype return storage");
    if (has_ordered_storage && !return_storage.empty()) {
        // A custom storage vector lets FuncProto install one logical parameter
        // over a native join address without allowing the bootstrap model to
        // reinterpret an explicitly supplied ABI. This follows `fspec.cc`'s
        // setCustomPieces path and the original JoinRecord contract.
        std::vector<ghidra::ParameterPieces> storage;
        storage.reserve(prototype.parameters.size() + 2U);
        storage.push_back(make_provider_storage(architecture, pieces.outtype, return_storage,
                                                ghidra::ParameterPieces::typelock | ghidra::ParameterPieces::sizelock,
                                                "Prototype return storage"));
        if (prototype.hidden_return_storage) {
            const std::vector<Storage> hidden_storage =
                provider_storage_sequence(prototype.hidden_return_storage, {}, "Prototype hidden return storage");
            storage.push_back(
                make_provider_storage(architecture, pieces.intypes.front(), hidden_storage,
                                      ghidra::ParameterPieces::hiddenretparm | ghidra::ParameterPieces::typelock |
                                          ghidra::ParameterPieces::namelock | ghidra::ParameterPieces::sizelock,
                                      "Prototype hidden return storage"));
        }
        const std::size_t parameter_type_offset = prototype.hidden_return_storage ? 1U : 0U;
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& parameter = prototype.parameters[index];
            const std::vector<Storage> parameter_storage =
                provider_storage_sequence(parameter.storage, parameter.storage_pieces, "Prototype parameter storage");
            if (parameter_storage.empty()) {
                throw ghidra::BadDataError("Ordered provider prototype requires storage for every parameter");
            }
            storage.push_back(make_provider_storage(architecture, pieces.intypes[index + parameter_type_offset],
                                                    parameter_storage, provider_parameter_flags(parameter),
                                                    "Prototype parameter storage"));
        }
        function_prototype.setCustomPieces(pieces, storage);
    } else if (has_ordered_storage) {
        // Without an explicit output location, keep the native output intact
        // and override only explicitly supplied input locations. This covers
        // void functions and non-void prototypes whose ABI model supplies the
        // return location.
        function_prototype.setCustomStorage(true);
        function_prototype.setPieces(pieces);
        if (prototype.hidden_return_storage) {
            const std::vector<Storage> hidden_storage =
                provider_storage_sequence(prototype.hidden_return_storage, {}, "Prototype hidden return storage");
            ghidra::ParameterPieces hidden =
                make_provider_storage(architecture, pieces.intypes.front(), hidden_storage,
                                      ghidra::ParameterPieces::hiddenretparm | ghidra::ParameterPieces::typelock |
                                          ghidra::ParameterPieces::namelock | ghidra::ParameterPieces::sizelock,
                                      "Prototype hidden return storage");
            function_prototype.setParam(0, "rethidden", hidden);
        }
        const std::size_t parameter_type_offset = prototype.hidden_return_storage ? 1U : 0U;
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& parameter = prototype.parameters[index];
            const std::vector<Storage> parameter_storage =
                provider_storage_sequence(parameter.storage, parameter.storage_pieces, "Prototype parameter storage");
            if (parameter_storage.empty()) {
                throw ghidra::BadDataError("Ordered provider prototype requires storage for every parameter");
            }
            ghidra::ParameterPieces native_parameter =
                make_provider_storage(architecture, pieces.intypes[index + parameter_type_offset], parameter_storage,
                                      provider_parameter_flags(parameter), "Prototype parameter storage");
            function_prototype.setParam(static_cast<ghidra::int4>(index + parameter_type_offset), parameter.name,
                                        native_parameter);
        }
    } else {
        function_prototype.setCustomStorage(true);
        function_prototype.setPieces(pieces);
        if (prototype.return_storage) {
            validate_storage(*prototype.return_storage, "Prototype return storage");
            ghidra::AddrSpace* output_space = architecture->getSpaceByName(prototype.return_storage->space.name());
            if (output_space == nullptr) {
                throw std::runtime_error("Prototype references an unknown return storage space: " +
                                         prototype.return_storage->space.name());
            }
            validate_space_range(*prototype.return_storage, output_space, "Prototype return storage");
            ghidra::ParameterPieces output{};
            output.type = pieces.outtype;
            output.flags = ghidra::ParameterPieces::typelock | ghidra::ParameterPieces::sizelock;
            output.addr = ghidra::Address(output_space, prototype.return_storage->offset);
            function_prototype.setOutput(output);
        }
        if (prototype.hidden_return_storage) {
            validate_storage(*prototype.hidden_return_storage, "Prototype hidden return storage");
            ghidra::AddrSpace* hidden_space =
                architecture->getSpaceByName(prototype.hidden_return_storage->space.name());
            if (hidden_space == nullptr) {
                throw std::runtime_error("Prototype references an unknown hidden return storage space: " +
                                         prototype.hidden_return_storage->space.name());
            }
            validate_space_range(*prototype.hidden_return_storage, hidden_space, "Prototype hidden return storage");
            ghidra::ParameterPieces hidden{};
            hidden.type = pieces.intypes.front();
            hidden.flags = ghidra::ParameterPieces::hiddenretparm | ghidra::ParameterPieces::typelock |
                           ghidra::ParameterPieces::namelock | ghidra::ParameterPieces::sizelock;
            hidden.addr = ghidra::Address(hidden_space, prototype.hidden_return_storage->offset);
            function_prototype.setParam(0, "rethidden", hidden);
        }
        const std::size_t parameter_index_offset = prototype.hidden_return_storage ? 1U : 0U;
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& parameter = prototype.parameters[index];
            if (!parameter.storage) {
                continue;
            }
            ghidra::ParameterPieces parameter_storage{};
            parameter_storage.type = pieces.intypes[index + parameter_index_offset];
            parameter_storage.flags = provider_parameter_flags(parameter);
            validate_storage(*parameter.storage, "Prototype parameter storage");
            ghidra::AddrSpace* parameter_space = architecture->getSpaceByName(parameter.storage->space.name());
            if (parameter_space == nullptr) {
                throw std::runtime_error("Prototype references an unknown parameter storage space: " +
                                         parameter.storage->space.name());
            }
            validate_space_range(*parameter.storage, parameter_space, "Prototype parameter storage");
            parameter_storage.addr = ghidra::Address(parameter_space, parameter.storage->offset);
            function_prototype.setParam(static_cast<ghidra::int4>(index + parameter_index_offset), parameter.name,
                                        parameter_storage);
        }
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& parameter = prototype.parameters[index];
            if ((!parameter.indirect_storage && !parameter.this_pointer) || parameter.storage ||
                !parameter.storage_pieces.empty())
                continue;
            const auto parameter_index = static_cast<ghidra::int4>(index + parameter_index_offset);
            const ghidra::ParameterPieces parameter_storage = reflag_assigned_parameter(
                function_prototype.getParam(parameter_index), parameter, pieces.intypes[index + parameter_index_offset]);
            function_prototype.setParam(parameter_index, parameter.name, parameter_storage);
        }
    }
    function_prototype.setNoReturn(prototype.no_return);
    // The provider-storage branches bypass updateAllTypes, so preserve the same
    // variadic state explicitly for both model-assigned and custom ABIs.
    function_prototype.setDotdotdot(prototype.variadic);
    if (prototype.infer_inputs)
        function_prototype.setInputLock(false);
    function_prototype.setInline(prototype.inline_function);
    if (const ghidra::ProtoParameter* output = function_prototype.getOutput(); output != nullptr) {
        const ghidra::Address output_address = output->getAddress();
        prototype_span.attribute("recode.decompiler.prototype.output_storage_size",
                                 static_cast<std::int64_t>(std::max(output->getSize(), 0)));
        prototype_span.attribute("recode.decompiler.prototype.output_storage_address_valid",
                                 !output_address.isInvalid());
        prototype_span.attribute("recode.decompiler.prototype.output_type_metatype",
                                 static_cast<std::int64_t>(output->getType()->getMetatype()));
    }
    const bool has_explicit_return_storage =
        prototype.return_storage.has_value() || !prototype.return_storage_pieces.empty();
    const bool preserve_direct_tail_return = infer_missing_root_return_storage && prototype.direct_tail_thunk;
    const bool infer_root_return_storage =
        infer_missing_root_return_storage && !has_explicit_return_storage && !prototype.hidden_return_storage &&
        !prototype.return_type.empty() && prototype.return_type != "void" &&
        pieces.outtype->getMetatype() == ghidra::TYPE_UNKNOWN && !preserve_direct_tail_return;
    if (infer_root_return_storage) {
        // GZF function records retain the return datatype but do not include an ABI register location. Keep the
        // provider's type as a hint while allowing the native output-prototype action to select the register proven
        // by the function's RETURN data-flow (for example XMM0 for an undefined8 value returned as packed floats).
        function_prototype.setOutputLock(false);
    }
    // Report the actual installed lock instead of the temporary lock assigned while constructing parameter pieces.
    if (const auto* output = function_prototype.getOutput(); output != nullptr) {
        prototype_span.attribute("recode.decompiler.prototype.output_type_locked", output->isTypeLocked());
        prototype_span.attribute("recode.decompiler.prototype.output_size_locked", output->isSizeTypeLocked());
    }
    prototype_span.attribute("recode.decompiler.prototype.root_return_storage_inference_enabled",
                             infer_root_return_storage);
    prototype_span.attribute("recode.decompiler.prototype.direct_tail_return_lock_preserved",
                             preserve_direct_tail_return);
    if (prototype.call_fixup) {
        const ghidra::int4 injection_id =
            architecture->pcodeinjectlib->getPayloadId(ghidra::InjectPayload::CALLFIXUP_TYPE, *prototype.call_fixup);
        if (injection_id < 0) {
            throw std::invalid_argument("Unknown provider call-fixup: " + *prototype.call_fixup);
        }
        function_prototype.setInjectId(injection_id);
    }
    function_prototype.clearProviderErrors();
    prototype_span.result("installed");
}

/// Counts the distinct provider flow corrections applied to one native function.
struct ProviderFlowOverrideCounts final {
    /// Direct destinations supplied for indirect calls.
    std::uint64_t indirect_call_target_count{};
    /// Manually supplied jump table models.
    std::uint64_t jump_table_count{};
    /// Raw p-code control-flow overrides.
    std::uint64_t flow_override_count{};
    /// Destination address substitutions.
    std::uint64_t destination_override_count{};
    /// Forced goto edges.
    std::uint64_t force_goto_count{};
    /// Total case destinations contained in manual jump-table models.
    std::uint64_t jump_table_case_count{};
};

/// Applies provider flow records before the native `Funcdata::followFlow` pass.
static ProviderFlowOverrideCounts apply_flow_description(ghidra::Architecture* architecture, ghidra::Funcdata* data,
                                                         const FlowDescription& description) {
    telemetry::Span override_span{"decompiler.override.apply", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "decompiler"};
    override_span.attribute("recode.function.name", data->getDisplayName().substr(0, 256));
    override_span.attribute("recode.function.address_hex", detail::hex_offset(data->getAddress().getOffset()));
    override_span.attribute("recode.decompiler.override.origin", "provider_metadata");
    ProviderFlowOverrideCounts counts;
    ghidra::AddrSpace* code_space = architecture->getDefaultCodeSpace();
    for (const IndirectCallTargetDescription& target : description.indirect_call_targets) {
        data->getOverride().insertDeindirect(ghidra::Address(code_space, target.call_address),
                                             ghidra::Address(code_space, target.target_address));
        ++counts.indirect_call_target_count;
    }
    for (const JumpTableDescription& jump_table : description.jump_tables) {
        if (jump_table.target_addresses.empty()) {
            throw std::invalid_argument("Provider jump-table override must contain at least one target");
        }
        std::vector<ghidra::Address> targets;
        targets.reserve(jump_table.target_addresses.size());
        for (const std::uint64_t target : jump_table.target_addresses) {
            targets.emplace_back(code_space, target);
        }
        ghidra::JumpTable* native_table =
            data->installJumpTable(ghidra::Address(code_space, jump_table.branch_address));
        const ghidra::Address normalized = jump_table.normalized_switch_address
                                               ? ghidra::Address(code_space, *jump_table.normalized_switch_address)
                                               : ghidra::Address();
        native_table->setOverride(targets, normalized, jump_table.normalized_switch_hash, jump_table.starting_value);
        ++counts.jump_table_count;
        counts.jump_table_case_count += jump_table.target_addresses.size();
    }
    for (const FlowOverrideDescription& override_description : description.flow_overrides) {
        if (override_description.type.empty()) {
            throw std::invalid_argument("Provider flow override type must not be empty");
        }
        data->getOverride().insertFlowOverride(ghidra::Address(code_space, override_description.address),
                                               override_description.type);
        ++counts.flow_override_count;
    }
    for (const DestinationOverrideDescription& override_description : description.destination_overrides) {
        if (override_description.type.empty()) {
            throw std::invalid_argument("Provider destination override type must not be empty");
        }
        data->getOverride().insertDestinationOverride(ghidra::Address(code_space, override_description.address),
                                                      ghidra::Address(code_space, override_description.target_address),
                                                      override_description.type);
        ++counts.destination_override_count;
    }
    for (const ForceGotoDescription& force_goto : description.force_gotos) {
        data->getOverride().insertForceGoto(ghidra::Address(code_space, force_goto.address),
                                            ghidra::Address(code_space, force_goto.target_address));
        ++counts.force_goto_count;
    }
    override_span.attribute("recode.decompiler.override.indirect_call_target_count",
                            static_cast<std::int64_t>(counts.indirect_call_target_count));
    override_span.attribute("recode.decompiler.override.jump_table_count",
                            static_cast<std::int64_t>(counts.jump_table_count));
    override_span.attribute("recode.decompiler.override.jump_table_case_count",
                            static_cast<std::int64_t>(counts.jump_table_case_count));
    override_span.attribute("recode.decompiler.override.flow_override_count",
                            static_cast<std::int64_t>(counts.flow_override_count));
    override_span.attribute("recode.decompiler.override.destination_override_count",
                            static_cast<std::int64_t>(counts.destination_override_count));
    override_span.attribute("recode.decompiler.override.force_goto_count",
                            static_cast<std::int64_t>(counts.force_goto_count));
    override_span.attribute("recode.decompiler.override.precedence", "provider_before_native_flow");
    override_span.result("applied");
    return counts;
}

} // namespace detail

/// Owns providers, native architecture state, and reusable High-Pcode graph handles for a decompilation session.
class Decompiler::State {
public:
    /// Associates one analyzed function graph with its serialized identity, source prototype, and live weak handles.
    struct CachedHighPcode final {
        /// Native function object retained by the owning Architecture.
        ghidra::Funcdata* function_data{};
        /// Provider prototype whose source-level types can be updated without changing its ABI layout.
        std::optional<PrototypeDescription> provider_prototype;
        /// Function bounds and flow evidence used to reject stale serialized snapshots.
        FunctionDescription function_identity;
        /// Weak cache handles retain graph-registration identity without copying the native graph or pinning dropped snapshots.
        std::vector<std::weak_ptr<const HighPcodeCache>> cache_tokens;
    };

    /// Constructs one standalone native architecture and a focused action group for imported-graph type recovery.
    /// @param description Architecture facts used to initialize the native engine.
    /// @param context Providers and options that supply this decompiler session's inputs.
    /// @throws std::exception if native architecture or action-group initialization fails.
    State(ArchitectureDescription description, ProviderContext context)
        : description(std::move(description)), context(std::move(context)), provider(this->context.pcode),
          memory(this->context.memory),
          architecture(std::make_unique<detail::ProviderArchitecture>(this->description, this->provider, this->memory,
                                                                      this->context.injections,
                                                                      this->context.analysis_options)),
          high_pcode_cache_owner(std::make_shared<const std::uint8_t>(0)) {
        // Cached graphs already completed full analysis, so expose just the native type-recovery group for later
        // source-type changes without replaying provider flow or unrelated transformations.
        static const char* high_pcode_type_groups[] = {"typerecovery", "casts", ""};
        architecture->allacts.setGroup("high_pcode_typerecovery", high_pcode_type_groups);
        // Structured blocks are rebuilt by the individual structure actions after import; replaying the full
        // blockrecovery group would normalize an already-final High-Pcode CFG a second time.
    }

    ArchitectureDescription description;
    ProviderContext context;
    std::shared_ptr<PcodeProvider> provider;
    std::shared_ptr<MemoryProvider> memory;
    std::map<std::string, ghidra::Datatype*> type_cache;
    std::vector<std::string> type_declarations;
    std::unique_ptr<detail::ProviderArchitecture> architecture;
    /// Shared session identity kept alive while the Architecture owns every cached Funcdata graph.
    std::shared_ptr<const std::uint8_t> high_pcode_cache_owner;
    /// Next session-local token; zero is reserved to detect counter exhaustion.
    std::uint64_t next_high_pcode_cache_id{1};
    /// Native High-Pcode graphs available for source-only re-decompilation.
    std::map<std::uint64_t, CachedHighPcode> high_pcode_cache_entries;
};

/// Owns the stateful Sleigh decoder and its conversion context.
class SleighPcodeProvider::State {
public:
    /// Loads a compiled SLA and stores decoder inputs.
    State(std::filesystem::path path, std::shared_ptr<MemoryProvider> memory,
          std::vector<std::pair<std::string, std::uint64_t>> context)
        : decoder(std::move(path)), memory(std::move(memory)) {
        for (const auto& value : context) {
            processor_context.values.push_back({value.first, value.second});
        }
    }

    sleigh_runtime::Decoder decoder;
    std::shared_ptr<MemoryProvider> memory;
    sleigh_runtime::ProcessorContext processor_context;
};

/// Loads a compiled SLA and stores its provider-backed decoder state.
SleighPcodeProvider::SleighPcodeProvider(std::filesystem::path path, std::shared_ptr<MemoryProvider> memory,
                                         std::vector<std::pair<std::string, std::uint64_t>> context)
    : state_(std::make_unique<State>(std::move(path), std::move(memory), std::move(context))) {}

/// Releases the opaque decoder state.
SleighPcodeProvider::~SleighPcodeProvider() = default;

/// Transfers ownership of decoder state.
SleighPcodeProvider::SleighPcodeProvider(SleighPcodeProvider&&) noexcept = default;

/// Transfers ownership of decoder state.
SleighPcodeProvider& SleighPcodeProvider::operator=(SleighPcodeProvider&&) noexcept = default;

/// Decodes one instruction through the existing public Sleigh runtime.
std::expected<Instruction, ProviderError> SleighPcodeProvider::decode(std::uint64_t address) const {
    if (!state_->memory) {
        return std::unexpected(ProviderError{"SleighPcodeProvider requires a memory provider"});
    }
    std::expected<std::vector<std::uint8_t>, ProviderError> bytes =
        std::unexpected(ProviderError{"No mapped bytes are available"});
    ProviderError last_error{"No mapped bytes are available"};
    for (std::size_t window = 16; window != 0; --window) {
        const auto attempt = state_->memory->read(address, window);
        if (attempt) {
            bytes = *attempt;
            break;
        }
        last_error = attempt.error();
    }
    if (!bytes) {
        return std::unexpected(last_error);
    }
    const auto decoded = state_->decoder.decode(address, *bytes, state_->processor_context);
    if (!decoded) {
        return std::unexpected(ProviderError{decoded.error().message});
    }
    // Sleigh already returns the canonical decode snapshot. Normalize only the
    // native selector encoding while keeping the same domain value types.
    Instruction result = *decoded;
    for (PcodeOperation& operation : result.pcode) {
        operation = detail::normalize_sleigh_operation(operation);
    }
    if (result.length == 0 || result.length > bytes->size()) {
        return std::unexpected(ProviderError{"Sleigh decoder returned an instruction longer than its mapped window"});
    }
    try {
        detail::validate_instruction(result, address);
    } catch (const ghidra::LowlevelError& error) {
        return std::unexpected(ProviderError{error.explain});
    } catch (const std::exception& error) {
        return std::unexpected(ProviderError{error.what()});
    }
    return result;
}

/// Returns the user-operation selector table from the same SLA used for instruction decoding.
/// @return SLA user-op names in selector order, or an empty table after the provider was moved from.
std::vector<std::string> SleighPcodeProvider::user_operation_names() const {
    return state_ ? state_->decoder.user_operation_names() : std::vector<std::string>{};
}

/// Initializes native identifier and capability registries before any Architecture owns option handlers.
static void initialize_native_registries_once() {
    static std::once_flag capability_initialization;
    std::call_once(capability_initialization, [] {
        // OptionDatabase is constructed by Architecture's base before ProviderArchitecture::initialize runs.
        // Register IDs first so option names such as `readonly` never collapse to the uninitialized ID zero.
        ghidra::AttributeId::initialize();
        ghidra::ElementId::initialize();
        ghidra::CapabilityPoint::initializeAll();
    });
}

/// Constructs the provider-backed native decompiler.
Decompiler::Decompiler(ArchitectureDescription description, std::shared_ptr<PcodeProvider> provider,
                       std::shared_ptr<MemoryProvider> memory) {
    ghidra::forcePrintCLanguageRegistration();
    initialize_native_registries_once();
    ProviderContext context;
    context.pcode = std::move(provider);
    context.memory = std::move(memory);
    state_ = std::make_unique<State>(std::move(description), std::move(context));
}

/// Constructs the provider-backed native decompiler with all external services.
Decompiler::Decompiler(ArchitectureDescription description, ProviderContext context) {
    ghidra::forcePrintCLanguageRegistration();
    initialize_native_registries_once();
    if (!context.pcode) {
        throw std::invalid_argument("A p-code provider is required");
    }
    state_ = std::make_unique<State>(std::move(description), std::move(context));
}

/// Releases the opaque native architecture state.
Decompiler::~Decompiler() = default;

/// Transfers native ownership state.
Decompiler::Decompiler(Decompiler&&) noexcept = default;

/// Transfers native ownership state.
Decompiler& Decompiler::operator=(Decompiler&&) noexcept = default;

/// Runs the original Funcdata pipeline and captures its diagnostic representations.
DecompilationResult Decompiler::decompile(const FunctionDescription& function) const {
    ghidra::TokenSplit::resetCountBase();
    telemetry::Span decompile_span{"decompiler.native", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "decompiler"};
    std::string native_stage{"request_validation"};
    telemetry::RequiredErrorCaptureScope required_error_capture;
    const auto record_native_failure = [&](std::string_view code, std::string_view exception_class,
                                           std::string_view message) {
        decompile_span.attribute("recode.decompiler.failure_stage", native_stage);
        decompile_span.attribute("recode.error.code", code);
        decompile_span.attribute("recode.error.exception_class", exception_class);
        decompile_span.attribute("recode.error.recoverable", false);
        decompile_span.fail(message);
        if (required_error_capture.observed())
            return;
        const std::array fields{
            telemetry::Field{"recode.diagnostic.code", std::string{code}},
            telemetry::Field{"recode.diagnostic.message", std::string{message.substr(0, 1024)}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"native_decompilation"}},
            telemetry::Field{"recode.diagnostic.origin", native_stage},
            telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
            telemetry::Field{"recode.diagnostic.recoverable", false},
            telemetry::Field{"recode.error.exception_class", std::string{exception_class}},
            telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
            telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
        };
        decompile_span.event("decompiler.diagnostic.native_failure", fields);
        telemetry::log_required(telemetry::Severity::error, "decompiler", message, fields);
    };
    try {
    ghidra::WarningCaptureScope output_warning_capture;
    decompile_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
    decompile_span.attribute("recode.function.address_hex", detail::hex_offset(function.entry));
    decompile_span.attribute("recode.function.name", function.name.substr(0, 256));
    decompile_span.attribute("recode.function.end", std::to_string(function.end));
    decompile_span.attribute("recode.function.end_hex", detail::hex_offset(function.end));
    decompile_span.attribute("recode.decompiler.capture_provenance", function.capture_provenance);
    decompile_span.attribute("recode.decompiler.generate_signature", function.generate_signature);
    decompile_span.attribute("recode.decompiler.request_mode",
                             function.body_ranges.empty() && function.instruction_starts.empty() ? "ordinary"
                                                                                                 : "candidate_body");
    decompile_span.attribute("recode.decompiler.body_range_count",
                             static_cast<std::int64_t>(function.body_ranges.empty() ? 1U : function.body_ranges.size()));
    decompile_span.attribute("recode.decompiler.instruction_start_count",
                             static_cast<std::int64_t>(function.instruction_starts.size()));
    decompile_span.attribute("recode.decompiler.requested_text", true);
    decompile_span.attribute("recode.decompiler.requested_control_flow", true);
    decompile_span.attribute("recode.decompiler.requested_provenance", function.capture_provenance);
    decompile_span.attribute("recode.decompiler.requested_signature", function.generate_signature);
    decompile_span.attribute("recode.decompiler.provider.pcode_present", state_->context.pcode != nullptr);
    decompile_span.attribute("recode.decompiler.provider.memory_present", state_->context.memory != nullptr);
    decompile_span.attribute("recode.decompiler.provider.functions_present", state_->context.functions != nullptr);
    decompile_span.attribute("recode.decompiler.provider.flow_present", state_->context.flow != nullptr);
    decompile_span.attribute("recode.decompiler.provider.symbols_present", state_->context.symbols != nullptr);
    decompile_span.attribute("recode.decompiler.provider.types_present", state_->context.types != nullptr);
    decompile_span.attribute("recode.decompiler.provider.prototypes_present", state_->context.prototypes != nullptr);
    decompile_span.attribute("recode.decompiler.architecture.name", state_->description.name.substr(0, 128));
    decompile_span.attribute("recode.decompiler.architecture.code_space", state_->description.code_space);
    decompile_span.attribute("recode.decompiler.architecture.data_space", state_->description.data_space);
    decompile_span.attribute("recode.decompiler.architecture.pointer_size",
                             static_cast<std::int64_t>(state_->description.pointer_size));
    decompile_span.attribute("recode.decompiler.architecture.calling_convention",
                             state_->description.default_calling_convention.substr(0, 128));
    const auto code_space_description =
        std::ranges::find(state_->description.spaces, state_->description.code_space, &SpaceDescription::name);
    if (code_space_description != state_->description.spaces.end()) {
        decompile_span.attribute("recode.decompiler.architecture.code_space_word_size_bytes",
                                 static_cast<std::int64_t>(code_space_description->word_size));
        decompile_span.attribute("recode.decompiler.architecture.code_space_big_endian",
                                 code_space_description->big_endian);
    }
    if (function.end <= function.entry) {
        decompile_span.fail("Function body range is invalid");
        throw std::invalid_argument("FunctionDescription requires an end address greater than entry");
    }
    /// Invalidates a cached graph before full analysis mutates the Funcdata state for that same function.
    /// @param cache_entry Session cache record paired with its native function graph and serialized identity.
    /// @return True when the graph belongs to the function being reanalyzed.
    const auto cache_entry_is_stale = [&](const auto& cache_entry) {
        // Keep the small identity record after public handles expire so a previously serialized JSON value can
        // recover a fresh handle; a new full pass at the same entry replaces the graph and makes that record stale.
        return cache_entry.second.function_identity.entry == function.entry;
    };
    std::erase_if(state_->high_pcode_cache_entries, cache_entry_is_stale);
    const std::uint64_t body_outer_extent_bytes = function.end - function.entry;
    std::uint64_t body_bytes{};
    bool body_range_byte_count_saturated{};
    bool body_ranges_valid = true;
    if (function.body_ranges.empty()) {
        body_bytes = body_outer_extent_bytes;
    } else {
        for (const FunctionCodeRange& range : function.body_ranges) {
            if (range.end_exclusive <= range.start) {
                body_ranges_valid = false;
                break;
            }
            const std::uint64_t range_bytes = range.end_exclusive - range.start;
            if (range_bytes > std::numeric_limits<std::uint64_t>::max() - body_bytes) {
                body_bytes = std::numeric_limits<std::uint64_t>::max();
                body_range_byte_count_saturated = true;
                break;
            }
            body_bytes += range_bytes;
        }
    }
    const auto telemetry_size = [](std::uint64_t value) {
        return static_cast<std::int64_t>(std::min<std::uint64_t>(
            value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
    };
    decompile_span.attribute("recode.function.body_bytes", telemetry_size(body_bytes));
    decompile_span.attribute("recode.function.body_outer_extent_bytes", telemetry_size(body_outer_extent_bytes));
    decompile_span.attribute("recode.function.body_range_count",
                             telemetry_size(static_cast<std::uint64_t>(function.body_ranges.size())));
    decompile_span.attribute("recode.function.body_ranges_valid", body_ranges_valid);
    decompile_span.attribute("recode.function.body_byte_count_saturated", body_range_byte_count_saturated);
    if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
        telemetry::log(
            telemetry::Severity::trace, "decompiler", "Native decompilation started",
            std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                       telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                       telemetry::Field{"recode.decompiler.body_bytes", telemetry_size(body_bytes)},
                       telemetry::Field{"recode.decompiler.body_outer_extent_bytes",
                                        telemetry_size(body_outer_extent_bytes)},
                       telemetry::Field{"recode.decompiler.body_range_count",
                                        telemetry_size(static_cast<std::uint64_t>(function.body_ranges.size()))},
                       telemetry::Field{"recode.decompiler.body_ranges_valid", body_ranges_valid},
                       telemetry::Field{"recode.decompiler.body_byte_count_saturated",
                                        body_range_byte_count_saturated},
                       telemetry::Field{"recode.decompiler.capture_provenance", function.capture_provenance},
                       telemetry::Field{"recode.decompiler.generate_signature", function.generate_signature}});
    }
    DecompilationResult result;
    /// Attaches the bounded function-size denominator used by normalized stage-duration metrics.
    const auto annotate_function_complexity = [&](telemetry::Span& stage_span) {
        stage_span.attribute("recode.decompiler.instruction_count",
                             static_cast<std::int64_t>(result.raw_instructions.size()));
    };
    /// Copies warning totals onto the result and detects loss between comment insertion and C rendering.
    const auto reconcile_output_warnings = [&] {
        const ghidra::WarningCaptureSummary captured = output_warning_capture.summary();
        result.output_warning_record_count = captured.output_warning_record_count;
        result.output_warning_comment_count = captured.output_warning_comment_count;
        result.duplicate_warning_comment_count = captured.duplicate_warning_comment_count;
        result.warning_capture_failure_count = captured.capture_failure_count;
        const detail::OutputDiagnosticCommentCounts rendered = detail::count_output_diagnostic_comments(result.c_source);
        result.rendered_warning_comment_count = rendered.warning_count;
        result.output_error_count = rendered.error_count;
        const bool warning_counts_match = result.output_warning_comment_count == result.rendered_warning_comment_count;
        // Rendered errors are emitted below as required ERROR records; they are output quality findings, not parity failures.
        result.diagnostic_reconciliation_mismatch_count = warning_counts_match ? 0U : 1U;
        decompile_span.attribute("recode.decompiler.output_warning_record_count",
                                 static_cast<std::int64_t>(result.output_warning_record_count));
        decompile_span.attribute("recode.decompiler.output_warning_comment_count",
                                 static_cast<std::int64_t>(result.output_warning_comment_count));
        decompile_span.attribute("recode.decompiler.duplicate_warning_comment_count",
                                 static_cast<std::int64_t>(result.duplicate_warning_comment_count));
        decompile_span.attribute("recode.decompiler.rendered_warning_comment_count",
                                 static_cast<std::int64_t>(result.rendered_warning_comment_count));
        decompile_span.attribute("recode.decompiler.output_error_count",
                                 static_cast<std::int64_t>(result.output_error_count));
        decompile_span.attribute("recode.decompiler.has_output_error", result.output_error_count != 0U);
        decompile_span.attribute("recode.decompiler.has_output_warning",
                                 result.rendered_warning_comment_count != 0U);
        decompile_span.attribute("recode.decompiler.diagnostic_reconciliation_mismatch_count",
                                 static_cast<std::int64_t>(result.diagnostic_reconciliation_mismatch_count));
        decompile_span.attribute("recode.decompiler.warning_capture_failure_count",
                                 static_cast<std::int64_t>(captured.capture_failure_count));
        for (const std::string& warning_body : rendered.warning_bodies) {
            if (output_warning_capture.has_output_warning(warning_body))
                continue;
            const std::array fields{
                telemetry::Field{"recode.diagnostic.code", std::string{"output_warning_without_native_diagnostic"}},
                telemetry::Field{"recode.diagnostic.message", warning_body},
                telemetry::Field{"recode.diagnostic.scope", std::string{"rendered_source"}},
                telemetry::Field{"recode.diagnostic.origin", std::string{"c_output_reconciliation"}},
                telemetry::Field{"recode.diagnostic.severity", std::string{"WARN"}},
                telemetry::Field{"recode.diagnostic.affects_output", true},
                telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
            };
            decompile_span.event("decompiler.diagnostic.output_warning_without_native_diagnostic", fields);
            telemetry::log_required(telemetry::Severity::warning, "decompiler", warning_body, fields);
        }
        if (!warning_counts_match) {
            const std::array fields{
                telemetry::Field{"recode.diagnostic.code", std::string{"output_warning_parity_mismatch"}},
                telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
                telemetry::Field{"recode.decompiler.output_warning_comment_count",
                                 static_cast<std::int64_t>(result.output_warning_comment_count)},
                telemetry::Field{"recode.decompiler.rendered_warning_comment_count",
                                 static_cast<std::int64_t>(result.rendered_warning_comment_count)},
            };
            decompile_span.event("decompiler.diagnostic.reconciliation_mismatch", fields);
            telemetry::log_required(telemetry::Severity::error, "decompiler",
                                    "Decompiler output warning count does not match structured diagnostics", fields);
        }
        for (const std::string& error_body : rendered.error_bodies) {
            const std::array fields{
                telemetry::Field{"recode.diagnostic.code", std::string{"rendered_output_error"}},
                telemetry::Field{"recode.diagnostic.message", error_body},
                telemetry::Field{"recode.diagnostic.scope", std::string{"rendered_source"}},
                telemetry::Field{"recode.diagnostic.origin", std::string{"c_output_reconciliation"}},
                telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
                telemetry::Field{"recode.diagnostic.affects_output", true},
                telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
            };
            decompile_span.event("decompiler.diagnostic.rendered_output_error", fields);
            telemetry::log_required(telemetry::Severity::error, "decompiler", error_body, fields);
        }
    };
    const auto decompilation_outcome = [&]() -> std::string_view {
        if (result.diagnostic_reconciliation_mismatch_count != 0U)
            return "completed_with_telemetry_mismatch";
        if (result.output_error_count != 0U)
            return "completed_with_output_errors";
        if (result.rendered_warning_comment_count != 0U)
            return "completed_with_warnings";
        return "complete";
    };
    /// Emits one mandatory provider-contract ERROR before the exception reaches the owning native boundary.
    const auto record_provider_contract_failure = [&](std::string_view code, std::string_view message,
                                                      std::optional<std::uint64_t> address) {
        telemetry::Span failure_span{"decompiler.provider.contract", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "decompiler"};
        failure_span.attribute("recode.function.name", function.name.substr(0, 256));
        failure_span.attribute("recode.function.address_hex", detail::hex_offset(function.entry));
        failure_span.attribute("recode.decompiler.provider.contract_code", code);
        if (address)
            failure_span.attribute("recode.decompiler.provider.contract_address_hex", detail::hex_offset(*address));
        const std::array fields{
            telemetry::Field{"recode.diagnostic.code", std::string{code}},
            telemetry::Field{"recode.diagnostic.message", std::string{message.substr(0, 1024)}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"provider_contract"}},
            telemetry::Field{"recode.diagnostic.origin", std::string{"provider_adapter"}},
            telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
            telemetry::Field{"recode.diagnostic.recoverable", false},
            telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
            telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
            telemetry::Field{"recode.decompiler.provider.contract_address_hex",
                             address ? detail::hex_offset(*address) : std::string{"unavailable"}},
        };
        failure_span.event("decompiler.diagnostic.provider_contract", fields);
        failure_span.fail(message);
        telemetry::log_required(telemetry::Severity::error, "decompiler", message, fields);
    };
    /// Decodes one bounded provider body and validates its instruction and p-code contract.
    const auto decode_body = [&](const FunctionDescription& body) {
        telemetry::Span body_span{"decompiler.decode_body", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "decompiler"};
        body_span.attribute("recode.decompiler.body.name", body.name.substr(0, 256));
        body_span.attribute("recode.decompiler.body.entry_hex", detail::hex_offset(body.entry));
        body_span.attribute("recode.decompiler.body.end_exclusive_hex", detail::hex_offset(body.end));
        body_span.attribute("recode.decompiler.body.root", body.entry == function.entry);
        body_span.attribute("recode.decompiler.body.exact_instruction_evidence", !body.instruction_starts.empty());
        body_span.attribute("recode.decompiler.body.instruction_start_count",
                            static_cast<std::int64_t>(body.instruction_starts.size()));
        if (body.end <= body.entry) {
            record_provider_contract_failure("invalid_provider_body_range",
                                             "Function provider returned an invalid body range", body.entry);
            throw std::invalid_argument("FunctionProvider returned an invalid function range");
        }
        auto body_ranges = body.body_ranges;
        if (body_ranges.empty())
            body_ranges.push_back(FunctionCodeRange{body.entry, body.end});
        body_span.attribute("recode.decompiler.body.range_count", static_cast<std::int64_t>(body_ranges.size()));
        constexpr std::size_t body_range_sample_limit = 8U;
        const auto body_range_sample_count = std::min(body_ranges.size(), body_range_sample_limit);
        for (std::size_t index = 0; index < body_range_sample_count; ++index) {
            const std::string prefix = "recode.decompiler.body.range." + std::to_string(index) + ".";
            body_span.attribute(prefix + "start_hex", detail::hex_offset(body_ranges[index].start));
            body_span.attribute(prefix + "end_exclusive_hex", detail::hex_offset(body_ranges[index].end_exclusive));
        }
        body_span.attribute("recode.decompiler.body.range_sample_truncated_count",
                            static_cast<std::int64_t>(body_ranges.size() - body_range_sample_count));
        std::uint64_t previous_range_end{};
        for (std::size_t index = 0; index < body_ranges.size(); ++index) {
            const auto& range = body_ranges[index];
            if (range.start >= range.end_exclusive || range.end_exclusive > body.end ||
                (index > 0U && range.start < previous_range_end))
                throw std::invalid_argument("FunctionDescription has invalid or overlapping body ranges");
            previous_range_end = range.end_exclusive;
        }
        if (!body.body_ranges.empty() && !std::ranges::any_of(body_ranges, [&](const auto& range) {
                return range.start <= body.entry && body.entry < range.end_exclusive;
            }))
            throw std::invalid_argument("FunctionDescription body ranges do not contain the function entry");

        // Candidate starts are exact decode evidence; they prevent bytes from a competing body in a hole from being
        // accepted merely because the native frontend represents a function with one outer symbol range.
        const auto decode_at = [&](std::uint64_t address, std::uint64_t range_end) {
            const auto decoded = state_->provider->decode(address);
            if (!decoded) {
                record_provider_contract_failure("provider_decode_failed",
                                                 "Instruction provider rejected an address", address);
                throw std::runtime_error(decoded.error().message);
            }
            try {
                detail::validate_instruction(*decoded, address);
            } catch (const ghidra::LowlevelError& error) {
                record_provider_contract_failure("provider_instruction_invalid",
                                                 "Instruction provider returned invalid p-code", address);
                throw std::runtime_error(error.explain);
            }
            if (address >= range_end || decoded->length > range_end - address) {
                record_provider_contract_failure("provider_instruction_out_of_range",
                                                 "Decoded instruction exceeds its body range", address);
                // Keep the exact bounded decode facts in the failure because this path can only reproduce after
                // earlier project mutations have changed which persisted instruction candidate wins the query.
                throw std::runtime_error(
                    "Provider returned an instruction outside the function range (body=" + body.name +
                    ", entry=" + detail::hex_offset(body.entry) + ", address=" + detail::hex_offset(address) +
                    ", length=" + std::to_string(decoded->length) + ", range_end=" + detail::hex_offset(range_end) +
                    ")");
            }
            return *decoded;
        };

        std::vector<Instruction> instructions;
        if (!body.instruction_starts.empty()) {
            std::uint64_t previous_instruction_end{};
            for (std::size_t index = 0; index < body.instruction_starts.size(); ++index) {
                const auto address = body.instruction_starts[index];
                if ((index > 0U && address <= body.instruction_starts[index - 1U]) ||
                    (index > 0U && address < previous_instruction_end))
                    throw std::invalid_argument("FunctionDescription instruction starts overlap or are unordered");
                const auto range = std::ranges::find_if(body_ranges, [&](const auto& candidate) {
                    return candidate.start <= address && address < candidate.end_exclusive;
                });
                if (range == body_ranges.end())
                    throw std::invalid_argument("FunctionDescription instruction start is outside its body ranges");
                auto decoded = decode_at(address, range->end_exclusive);
                previous_instruction_end = address + decoded.length;
                instructions.push_back(std::move(decoded));
            }
        } else {
            // Compatibility descriptions retain sequential decoding but never scan across an explicit body gap.
            for (const auto& range : body_ranges)
                for (std::uint64_t address = range.start; address < range.end_exclusive;) {
                    auto decoded = decode_at(address, range.end_exclusive);
                    address += decoded.length;
                    instructions.push_back(std::move(decoded));
                }
        }
        std::uint64_t decoded_pcode_operation_count{};
        std::uint64_t decoded_instruction_byte_count{};
        for (const Instruction& instruction : instructions) {
            decoded_pcode_operation_count += instruction.pcode.size();
            decoded_instruction_byte_count += instruction.length;
        }
        std::uint64_t captured_body_bytes{};
        for (const auto& range : body_ranges)
            captured_body_bytes += range.end_exclusive - range.start;
        body_span.attribute("recode.decompiler.body.outer_range_byte_count",
                            static_cast<std::int64_t>(body.end - body.entry));
        body_span.attribute("recode.decompiler.body.captured_range_byte_count",
                            static_cast<std::int64_t>(captured_body_bytes));
        body_span.attribute("recode.decompiler.body.uncovered_gap_byte_count",
                            static_cast<std::int64_t>((body.end - body.entry) - captured_body_bytes));
        body_span.attribute("recode.decompiler.body.decoded_instruction_count",
                            static_cast<std::int64_t>(instructions.size()));
        body_span.attribute("recode.decompiler.body.decoded_instruction_byte_count",
                            static_cast<std::int64_t>(decoded_instruction_byte_count));
        body_span.attribute("recode.decompiler.body.decoded_provider_pcode_operation_count",
                            static_cast<std::int64_t>(decoded_pcode_operation_count));
        body_span.result("decoded");
        return instructions;
    };

    std::vector<FunctionDescription> bodies{function};
    if (state_->context.functions) {
        for (const FunctionDescription& supplied : state_->context.functions->functions()) {
            if (supplied.entry == function.entry) {
                if (supplied.end != function.end) {
                    record_provider_contract_failure("provider_root_range_conflict",
                                                     "Function provider conflicts with the root body", supplied.entry);
                    throw std::invalid_argument("FunctionProvider conflicts with the requested root body");
                }
                continue;
            }
            bodies.push_back(supplied);
        }
    }
    std::map<std::uint64_t, std::vector<Instruction>> decoded_bodies;
    {
        native_stage = "decode_bodies";
        telemetry::Span decode_span{"decompiler.decode_bodies", telemetry::current_operation_id(),
                                    telemetry::SpanKind::internal, "decompiler"};
        decode_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        try {
            for (const FunctionDescription& body : bodies) {
                if (!decoded_bodies.emplace(body.entry, decode_body(body)).second) {
                    record_provider_contract_failure("duplicate_provider_body",
                                                     "Function provider returned duplicate body entries", body.entry);
                    throw std::invalid_argument("FunctionProvider returned duplicate function entries");
                }
            }
            result.raw_instructions = decoded_bodies.at(function.entry);
            std::size_t total_decoded_instructions{};
            std::size_t total_provider_pcode_operations{};
            for (const auto& [address, body] : decoded_bodies) {
                static_cast<void>(address);
                total_decoded_instructions += body.size();
                for (const Instruction& instruction : body) {
                    total_provider_pcode_operations += instruction.pcode.size();
                }
            }
            decode_span.attribute("recode.decompiler.body_count", static_cast<std::int64_t>(decoded_bodies.size()));
            decode_span.attribute("recode.decompiler.instruction_count",
                                  static_cast<std::int64_t>(total_decoded_instructions));
            decompile_span.attribute("recode.decompiler.raw_instruction_count",
                                     static_cast<std::int64_t>(result.raw_instructions.size()));
            decode_span.attribute("recode.decompiler.provider_pcode_operation_count",
                                  static_cast<std::int64_t>(total_provider_pcode_operations));
            decode_span.result("ok");
            if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
                telemetry::log(
                    telemetry::Severity::trace, "decompiler", "Provider instruction decoding completed",
                    std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                               telemetry::Field{"recode.decompiler.body_count",
                                                static_cast<std::int64_t>(decoded_bodies.size())},
                               telemetry::Field{"recode.decompiler.instruction_count",
                                                static_cast<std::int64_t>(total_decoded_instructions)},
                               telemetry::Field{"recode.decompiler.provider_pcode_operation_count",
                                                static_cast<std::int64_t>(total_provider_pcode_operations)}});
            }
        } catch (...) {
            decode_span.fail("Provider instruction decoding failed");
            throw;
        }
    }

    ghidra::AddrSpace* code_space = state_->architecture->getDefaultCodeSpace();
    const ghidra::Address entry(code_space, function.entry);
    // Ghidra follows explicit in-space branches even when the destination is another function's entry. Restrict that
    // compatibility to exact provider bodies so a branch never grants access to unrelated bytes in an outer gap.
    const auto owner_flow_ranges = [&](const FunctionDescription& body) {
        ghidra::vector<ghidra::FlowRange> ranges;
        if (body.body_ranges.empty()) {
            ranges.push_back(ghidra::FlowRange{ghidra::Address(code_space, body.entry),
                                               ghidra::Address(code_space, body.end)});
            return ranges;
        }
        ranges.reserve(body.body_ranges.size());
        for (const auto& range : body.body_ranges)
            ranges.push_back(ghidra::FlowRange{ghidra::Address(code_space, range.start),
                                               ghidra::Address(code_space, range.end_exclusive)});
        return ranges;
    };
    std::map<std::uint64_t, ghidra::vector<ghidra::FlowRange>> reached_ranges_by_entry;
    for (const FunctionDescription& owner : bodies) {
        const auto decoded_owner = decoded_bodies.find(owner.entry);
        if (decoded_owner == decoded_bodies.end())
            continue;
        std::set<std::uint64_t> reached_entries;
        for (const Instruction& instruction : decoded_owner->second) {
            if (!instruction.flow.target ||
                (instruction.flow.kind != recode::core::FlowKind::branch &&
                 instruction.flow.kind != recode::core::FlowKind::conditional_branch) ||
                instruction.flow.target->space.name() != code_space->getName())
                continue;

            const std::uint64_t target = instruction.flow.target->offset;
            const auto child = std::ranges::find_if(bodies, [&](const FunctionDescription& candidate) {
                return candidate.entry == target && candidate.entry != owner.entry;
            });
            if (child != bodies.end())
                reached_entries.insert(child->entry);
        }
        if (state_->context.flow) {
            const auto flow = state_->context.flow->flow_at(owner.entry);
            if (flow) {
                // Persisted computed-jump edges can target separate saved functions; admit only those exact child
                // intervals so switch arms reach their code without widening the owner's decoded body range.
                for (const JumpTableDescription& table : flow->jump_tables) {
                    for (const std::uint64_t target : table.target_addresses) {
                        const auto child = std::ranges::find_if(bodies, [&](const FunctionDescription& candidate) {
                            return candidate.entry == target && candidate.entry != owner.entry;
                        });
                        if (child != bodies.end())
                            reached_entries.insert(child->entry);
                    }
                }
            }
        }
        ghidra::vector<ghidra::FlowRange>& reached_ranges = reached_ranges_by_entry[owner.entry];
        for (const std::uint64_t child_entry : reached_entries) {
            const auto child = std::ranges::find_if(bodies, [&](const FunctionDescription& candidate) {
                return candidate.entry == child_entry;
            });
            if (child == bodies.end())
                continue;
            const auto child_ranges = owner_flow_ranges(*child);
            reached_ranges.insert(reached_ranges.end(), child_ranges.begin(), child_ranges.end());
        }
    }
    native_stage = "metadata_install";
    telemetry::Span metadata_span{"decompiler.metadata.install", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "decompiler"};
    annotate_function_complexity(metadata_span);
    metadata_span.attribute("recode.function.name", function.name.substr(0, 256));
    metadata_span.attribute("recode.function.address_hex", detail::hex_offset(function.entry));
    metadata_span.attribute("recode.decompiler.metadata.symbol_provider_present", state_->context.symbols != nullptr);
    metadata_span.attribute("recode.decompiler.metadata.type_provider_present", state_->context.types != nullptr);
    metadata_span.attribute("recode.decompiler.metadata.prototype_provider_present",
                            state_->context.prototypes != nullptr);
    metadata_span.attribute("recode.decompiler.metadata.flow_provider_present", state_->context.flow != nullptr);
    auto lookup_symbol = [&](std::uint64_t address) -> std::optional<SymbolDescription> {
        if (!state_->context.symbols) {
            return std::nullopt;
        }
        return state_->context.symbols->symbol_at(address);
    };
    std::vector<SymbolDescription> enumerated_symbols;
    std::size_t provider_data_symbol_count{};
    std::size_t provider_function_symbol_count{};
    std::uint64_t data_symbol_installed_count{};
    std::uint64_t data_symbol_aliased_count{};
    std::uint64_t data_symbol_collision_renamed_count{};
    std::uint64_t data_symbol_rejected_count{};
    std::uint64_t data_symbol_type_fallback_count{};
    std::uint64_t data_symbol_bounded_array_count{};
    std::uint64_t function_symbol_installed_count{};
    std::uint64_t function_symbol_reused_count{};
    std::uint64_t function_symbol_synthesized_external_count{};
    std::uint64_t function_symbol_collision_renamed_count{};
    std::uint64_t function_symbol_rejected_count{};
    std::map<std::pair<std::string, std::uint64_t>, std::uint32_t> observed_data_access_sizes;
    std::set<std::uint64_t> unresolved_data_address_constants;
    // Address constants are often split between an image-base register and an RVA before a dynamic array index is
    // added. Retain only each value's exact constant or its constant base so access-scoped global lookup can recover
    // the addressed object without materializing the project-wide symbol set in every native decompilation.
    struct PcodeAddressExpression final {
        std::optional<std::uint64_t> exact;
        std::optional<std::uint64_t> base;
    };
    using PcodeLocationKey = std::tuple<std::string, std::uint64_t, std::uint32_t>;
    std::map<PcodeLocationKey, PcodeAddressExpression> pcode_address_values;
    const auto pcode_location_key = [](const Storage& storage) {
        return PcodeLocationKey{storage.space.name(), storage.offset, storage.size};
    };
    const auto address_expression_for = [&](const Storage& storage) {
        if (storage.space.name() == "const")
            return PcodeAddressExpression{storage.offset, storage.offset};
        const auto value = pcode_address_values.find(pcode_location_key(storage));
        return value == pcode_address_values.end() ? PcodeAddressExpression{} : value->second;
    };
    const auto add_address_expressions = [](const PcodeAddressExpression& left,
                                            const PcodeAddressExpression& right) {
        if (left.exact && right.exact) {
            const std::uint64_t value = *left.exact + *right.exact;
            return PcodeAddressExpression{value, value};
        }
        if (left.exact)
            return PcodeAddressExpression{std::nullopt, right.base ? *right.base + *left.exact : *left.exact};
        if (right.exact)
            return PcodeAddressExpression{std::nullopt, left.base ? *left.base + *right.exact : *right.exact};
        return PcodeAddressExpression{std::nullopt, left.base ? left.base : right.base};
    };
    const auto subtract_address_expressions = [](const PcodeAddressExpression& left,
                                                 const PcodeAddressExpression& right) {
        if (left.exact && right.exact) {
            const std::uint64_t value = *left.exact - *right.exact;
            return PcodeAddressExpression{value, value};
        }
        if (right.exact)
            return PcodeAddressExpression{
                std::nullopt,
                left.base ? std::optional<std::uint64_t>{*left.base - *right.exact} : std::nullopt};
        return PcodeAddressExpression{std::nullopt, left.exact ? left.exact : left.base};
    };
    const auto record_data_access_size = [&](std::string_view space, std::uint64_t address, std::uint32_t size) {
        if (size == 0U)
            return;
        auto& observed = observed_data_access_sizes[{std::string{space}, address}];
        observed = std::max(observed, size);
    };
    for (const auto& [body_entry, body] : decoded_bodies) {
        static_cast<void>(body_entry);
        // P-code storage is local to a decoded body; clearing it prevents register values from leaking across
        // discontiguous fragments while still allowing constants to flow through every operation in this body.
        pcode_address_values.clear();
        for (const Instruction& instruction : body) {
            for (const PcodeOperation& operation : instruction.pcode) {
                if (operation.memory_space && !operation.inputs.empty() &&
                    (operation.opcode == PcodeOpcode::load || operation.opcode == PcodeOpcode::store)) {
                    const PcodeAddressExpression address = address_expression_for(operation.inputs.front());
                    const std::uint32_t access_size = operation.opcode == PcodeOpcode::load
                                                          ? (operation.output ? operation.output->size : 0U)
                                                          : (operation.inputs.size() >= 2U
                                                                 ? operation.inputs.back().size
                                                                 : 0U);
                    if (address.exact)
                        record_data_access_size(operation.memory_space->name(), *address.exact, access_size);
                    else if (address.base)
                        record_data_access_size(operation.memory_space->name(), *address.base, access_size);
                }

                // Persisted simplified P-code can expose exact RAM varnodes directly, unlike raw LOAD/STORE.
                if (operation.output)
                    record_data_access_size(operation.output->space.name(), operation.output->offset,
                                            operation.output->size);
                for (const Storage& input : operation.inputs) {
                    if (input.space.name() == "const") {
                        // Address constants can flow through registers and arithmetic before LOAD/STORE, so their
                        // eventual RAM access no longer carries a fixed address-space selector at the memory op.
                        unresolved_data_address_constants.insert(input.offset);
                    } else {
                        record_data_access_size(input.space.name(), input.offset, input.size);
                    }
                }

                // Raw fixed-address memory operations carry a constant pointer and a separate space selector.
                if (operation.memory_space && !operation.inputs.empty() &&
                    operation.inputs.front().space.name() == "const") {
                    if (operation.opcode == PcodeOpcode::load && operation.output) {
                        record_data_access_size(operation.memory_space->name(), operation.inputs.front().offset,
                                                operation.output->size);
                    } else if (operation.opcode == PcodeOpcode::store && operation.inputs.size() >= 2U) {
                        record_data_access_size(operation.memory_space->name(), operation.inputs.front().offset,
                                                operation.inputs.back().size);
                    }
                }

                if (!operation.output)
                    continue;
                PcodeAddressExpression output_value;
                if (!operation.inputs.empty()) {
                    const PcodeAddressExpression first = address_expression_for(operation.inputs.front());
                    switch (operation.opcode) {
                    case PcodeOpcode::copy:
                    case PcodeOpcode::cast:
                    case PcodeOpcode::int_zext:
                    case PcodeOpcode::int_sext:
                        output_value = first;
                        break;
                    case PcodeOpcode::int_add:
                        if (operation.inputs.size() >= 2U)
                            output_value = add_address_expressions(first, address_expression_for(operation.inputs[1]));
                        break;
                    case PcodeOpcode::int_sub:
                        if (operation.inputs.size() >= 2U)
                            output_value = subtract_address_expressions(first,
                                                                        address_expression_for(operation.inputs[1]));
                        break;
                    case PcodeOpcode::ptradd:
                    case PcodeOpcode::ptrsub:
                        if (operation.inputs.size() >= 2U) {
                            const auto index = address_expression_for(operation.inputs[1]);
                            const bool has_exact_scale = operation.opcode == PcodeOpcode::ptradd &&
                                                         operation.inputs.size() >= 3U &&
                                                         address_expression_for(operation.inputs[2]).exact.has_value();
                            if (first.exact && index.exact &&
                                (operation.opcode == PcodeOpcode::ptrsub || has_exact_scale)) {
                                const std::uint64_t scale = has_exact_scale
                                                               ? *address_expression_for(operation.inputs[2]).exact
                                                               : 1U;
                                const std::uint64_t displacement = *index.exact * scale;
                                const std::uint64_t value = operation.opcode == PcodeOpcode::ptradd
                                                                ? *first.exact + displacement
                                                                : *first.exact - displacement;
                                output_value = PcodeAddressExpression{value, value};
                            } else if (first.exact || first.base) {
                                output_value = PcodeAddressExpression{
                                    std::nullopt, first.base ? first.base : first.exact};
                            }
                        }
                        break;
                    default:
                        break;
                    }
                }
                const PcodeLocationKey output_key = pcode_location_key(*operation.output);
                if (output_value.exact || output_value.base)
                    pcode_address_values.insert_or_assign(output_key, std::move(output_value));
                else
                    pcode_address_values.erase(output_key);
            }
        }
    }
    std::vector<DataAccessDescription> observed_data_accesses;
    observed_data_accesses.reserve(observed_data_access_sizes.size() + unresolved_data_address_constants.size());
    for (const auto& [location, size] : observed_data_access_sizes) {
        const auto& [space, address] = location;
        const std::uint64_t extent = static_cast<std::uint64_t>(size - 1U);
        const std::uint64_t last = extent > std::numeric_limits<std::uint64_t>::max() - address
                                       ? std::numeric_limits<std::uint64_t>::max()
                                       : address + extent;
        observed_data_accesses.push_back(DataAccessDescription{space, address, last});
    }
    for (const std::uint64_t address : unresolved_data_address_constants)
        observed_data_accesses.push_back(DataAccessDescription{"", address, address, true});
    if (state_->context.symbols) {
        enumerated_symbols = state_->context.symbols->symbols_for_data_accesses(observed_data_accesses);
        for (const SymbolDescription& symbol : enumerated_symbols) {
            if (symbol.kind == SymbolKind::data)
                ++provider_data_symbol_count;
            else if (symbol.kind == SymbolKind::function)
                ++provider_function_symbol_count;
        }
    }
    metadata_span.attribute("recode.decompiler.metadata.data_access_range_count",
                            static_cast<std::int64_t>(observed_data_accesses.size()));
    if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
        telemetry::log(
            telemetry::Severity::trace, "decompiler", "Access-scoped provider symbol inventory captured",
            std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                       telemetry::Field{"recode.decompiler.symbol_count",
                                        static_cast<std::int64_t>(enumerated_symbols.size())},
                       telemetry::Field{"recode.decompiler.data_symbol_count",
                                        static_cast<std::int64_t>(provider_data_symbol_count)},
                       telemetry::Field{"recode.decompiler.function_symbol_count",
                                        static_cast<std::int64_t>(provider_function_symbol_count)},
                       telemetry::Field{"recode.decompiler.data_access_range_count",
                                        static_cast<std::int64_t>(observed_data_accesses.size())}});
    }
    const auto find_enumerated_symbol = [&](std::uint64_t address, SymbolKind kind) -> const SymbolDescription* {
        const auto found =
            std::find_if(enumerated_symbols.begin(), enumerated_symbols.end(), [&](const SymbolDescription& candidate) {
                return candidate.address == address && candidate.kind == kind;
            });
        return found == enumerated_symbols.end() ? nullptr : &*found;
    };
    const auto qualified_symbol_name = [](const std::string& name, const std::string& namespace_name) {
        // Provider records may carry a fully scoped source spelling in `name` while also preserving the
        // namespace that owns it. Parsing that qualified name as-is avoids creating paths such as
        // `exception::std_::exception::vftable` from the valid `std_::exception::vftable` spelling.
        if (name.find("::") != std::string::npos || namespace_name.empty())
            return name;
        return namespace_name + "::" + name;
    };
    const auto unqualified_symbol_name = [](const std::string& name) {
        const std::size_t separator = name.rfind("::");
        return separator == std::string::npos ? name : name.substr(separator + 2U);
    };
    auto add_function_symbol = [&](std::uint64_t address, const std::string& name, const std::string& namespace_name) {
        if (ghidra::Funcdata* existing = state_->architecture->symboltab->getGlobalScope()->queryFunction(
                ghidra::Address(code_space, address))) {
            // Native flow may create a fallback function shell before the
            // provider symbol inventory is applied.  Preserve the shell's
            // analysis state but replace its generated name with the
            // provider-owned symbol, matching the original external-symbol
            // resolution contract used by the decompiler datatests.
            const std::string basename = unqualified_symbol_name(name);
            if (!basename.empty() && existing->getSymbol()->getName() != basename) {
                existing->getSymbol()->setProviderInfo(basename, existing->getSymbol()->getType());
            }
            ++function_symbol_reused_count;
            return existing->getSymbol();
        }
        ghidra::Scope* scope = state_->architecture->symboltab->getGlobalScope();
        std::string basename = name;
        const auto qualified_name = qualified_symbol_name(name, namespace_name);
        if (qualified_name.find("::") != std::string::npos) {
            scope = state_->architecture->symboltab->findCreateScopeFromSymbolName(qualified_name, basename, scope);
        }
        ghidra::FunctionSymbol* created = scope->addFunction(ghidra::Address(code_space, address), basename);
        if (created == nullptr) {
            ++function_symbol_rejected_count;
            metadata_span.attribute("recode.decompiler.metadata.function_symbol_rejected_count",
                                    static_cast<std::int64_t>(function_symbol_rejected_count));
            metadata_span.fail("Native symbol database rejected a provider function symbol");
            throw std::runtime_error("Native symbol database rejected provider function symbol: " + name);
        }
        ++function_symbol_installed_count;
        if (created->getName() != basename)
            ++function_symbol_collision_renamed_count;
        const std::string provider_basename = unqualified_symbol_name(name);
        if (!provider_basename.empty() && created->getName() != provider_basename) {
            // Native symbols normalize names containing C++ scopes; retain the
            // unqualified spelling because the native Scope already carries the namespace path.
            created->setProviderInfo(provider_basename, created->getType());
        }
        if (qualified_name.find("::") != std::string::npos) {
            // Match `database_ghidra.cc`, `ScopeGhidraNamespace::addMapInternal`:
            // namespace-owned function mappings participate in address lookup.
            state_->architecture->symboltab->addRange(scope, code_space, address, address);
        }
        return created;
    };
    std::map<std::uint64_t, ghidra::Symbol*> provider_data_symbols;
    const auto add_data_symbol = [&](const SymbolDescription& symbol) {
        if (symbol.kind != SymbolKind::data) {
            return;
        }
        if (symbol.name.empty()) {
            throw std::invalid_argument("Provider data symbol has an empty name");
        }
        // Scope::addSymbol maps the object in the scope that owns its name.
        // Use the provider-selected space, falling back to the resolved native
        // data space when older metadata omitted a name.
        // Original namespace and mapping behavior: `database.cc`,
        // `Database::findCreateScopeFromSymbolName` and `Scope::addSymbol`.
        ghidra::AddrSpace* data_space = symbol.space.empty() ? state_->architecture->getDefaultDataSpace()
                                                             : state_->architecture->getSpaceByName(symbol.space);
        if (data_space == nullptr) {
            throw std::runtime_error("Provider data symbol references an unknown space: " + symbol.space);
        }
        const auto unknown_storage_type = [&]() {
            if (symbol.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
                throw std::invalid_argument("Provider data symbol has an invalid size: " + symbol.name);
            }
            const ghidra::int4 size = static_cast<ghidra::int4>(symbol.size == 0 ? 1 : symbol.size);
            return state_->architecture->types->getBase(size, ghidra::TYPE_UNKNOWN);
        };
        ghidra::Datatype* type = nullptr;
        if (symbol.type_name.empty()) {
            if (symbol.string_data) {
                // A selected string without an imported type still has stronger element-type evidence than an
                // opaque byte extent. Materialize the provider's string marker as `char[N]` so native pointer and
                // return-type recovery sees the same character element type used by ordinary typed C strings.
                const std::uint32_t size = symbol.size == 0U ? 1U : symbol.size;
                if (size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max()))
                    throw std::invalid_argument("Provider string symbol has an invalid size: " + symbol.name);
                ghidra::Datatype* character_type = state_->architecture->types->findByName("char");
                if (character_type == nullptr || character_type->getSize() != 1)
                    throw std::runtime_error("Native architecture has no one-byte char type for string symbols");
                type = state_->architecture->types->getTypeArray(static_cast<ghidra::int4>(size), character_type);
            } else {
                type = unknown_storage_type();
            }
        } else {
            type = detail::resolve_provider_type(state_->context, state_->architecture->types, symbol.type_name,
                                                 state_->type_cache, state_->description.pointer_size,
                                                 &state_->type_declarations);
            // Imported GZF pointer descriptors can be structurally correct while carrying size zero: unlike a
            // function ABI, a persisted pointer type is not intrinsically tied to one architecture width. When
            // installing an address-backed object into this architecture's symbol table, materialize every such
            // pointer layer at the active ABI width before validating the object's storage extent. Otherwise a
            // valid typed global is silently replaced by an integer fallback, and later pointer arithmetic loses
            // the pointee type (for example, a global `T **` becomes an integer-sized scalar).
            const auto materialize_pointer_width = [&](auto&& self, ghidra::Datatype* candidate,
                                                       std::uint32_t depth) -> ghidra::Datatype* {
                if (candidate == nullptr || depth >= 32U || candidate->getMetatype() != ghidra::TYPE_PTR)
                    return candidate;
                auto* pointer = dynamic_cast<ghidra::TypePointer*>(candidate);
                if (pointer == nullptr)
                    return candidate;
                ghidra::Datatype* pointed_to = self(self, pointer->getPtrTo(), depth + 1U);
                const ghidra::int4 expected_size = static_cast<ghidra::int4>(state_->description.pointer_size);
                if (pointer->getSize() == expected_size && pointed_to == pointer->getPtrTo())
                    return candidate;
                const ghidra::uint4 word_size = pointer->getWordSize() == 0U
                                                    ? state_->architecture->getDefaultDataSpace()->getWordSize()
                                                    : pointer->getWordSize();
                return state_->architecture->types->getTypePointer(expected_size, pointed_to, word_size);
            };
            type = materialize_pointer_width(materialize_pointer_width, type, 0U);
            if (type == nullptr || type->getSize() <= 0 ||
                (symbol.size != 0 && type->getSize() != static_cast<ghidra::int4>(symbol.size))) {
                // One inconsistent PDB layout must not force every function to listing fallback; preserve its
                // declared storage extent and name when its native type is absent or contradicts that extent.
                type = unknown_storage_type();
                ++data_symbol_type_fallback_count;
            } else if (symbol.array_extent_limit != 0U &&
                       symbol.array_extent_limit < static_cast<std::uint32_t>(type->getSize())) {
                // A distinct string cannot occupy a vtable slot, but it can legitimately share storage with a
                // character or byte array. Bound only function-pointer arrays and keep the type of their real slots.
                if (const auto* array = dynamic_cast<const ghidra::TypeArray*>(type)) {
                    auto* slot = dynamic_cast<ghidra::TypePointer*>(array->getBase());
                    if (slot != nullptr && slot->getPtrTo()->getMetatype() == ghidra::TYPE_CODE &&
                        slot->getAlignSize() > 0 &&
                        symbol.array_extent_limit % static_cast<std::uint32_t>(slot->getAlignSize()) == 0U) {
                        type = state_->architecture->types->getTypeArray(
                            static_cast<ghidra::int4>(symbol.array_extent_limit) / slot->getAlignSize(), slot);
                        ++data_symbol_bounded_array_count;
                    }
                }
            }
        }
        if (type == nullptr || type->getSize() <= 0) {
            throw std::invalid_argument("Provider data symbol has no representable storage type: " + symbol.name);
        }
        if (symbol.address > data_space->getHighest() ||
            static_cast<std::uint64_t>(type->getSize()) - 1U > data_space->getHighest() - symbol.address) {
            throw std::invalid_argument("Provider data symbol exceeds its address space: " + symbol.name);
        }
        ghidra::Scope* scope = state_->architecture->symboltab->getGlobalScope();
        std::string basename = symbol.name;
        const auto qualified_name = qualified_symbol_name(symbol.name, symbol.namespace_name);
        if (qualified_name.find("::") != std::string::npos) {
            scope = state_->architecture->symboltab->findCreateScopeFromSymbolName(
                qualified_name, basename, scope);
        }
        const std::uint64_t identity = symbol.alias_identity != 0 ? symbol.alias_identity : symbol.identity;
        ghidra::MapEntry* mapping = nullptr;
        const auto existing_identity = provider_data_symbols.find(identity);
        if (identity != 0 && existing_identity != provider_data_symbols.end()) {
            ++data_symbol_aliased_count;
            mapping = scope->addMapPoint(existing_identity->second, ghidra::Address(data_space, symbol.address),
                                         ghidra::Address());
        } else {
            mapping = scope->addSymbol(basename, type, ghidra::Address(data_space, symbol.address), ghidra::Address());
            if (mapping != nullptr)
                ++data_symbol_installed_count;
            if (mapping != nullptr && identity != 0) {
                provider_data_symbols.emplace(identity, mapping->getSymbol());
            }
        }
        if (mapping == nullptr) {
            throw std::runtime_error("Native symbol database rejected provider data symbol: " + symbol.name);
        }
        if (qualified_name.find("::") != std::string::npos) {
            // Native Ghidra's `ScopeGhidraNamespace::addMapInternal` adds the
            // mapped range to a namespace so address-based symbol resolution
            // can discover it without flattening the qualified name.
            state_->architecture->symboltab->addRange(
                scope, data_space, symbol.address, symbol.address + static_cast<std::uint64_t>(type->getSize()) - 1U);
        }
        ghidra::Symbol* native_symbol = mapping->getSymbol();
        if (symbol.string_data)
            native_symbol->setStringData(true);
        if (native_symbol->getName() != basename)
            ++data_symbol_collision_renamed_count;
        // Read-only float data needs a locked scalar type so constant propagation can turn its bytes into an
        // IEEE value; other identity-free symbols must remain unlocked to preserve native union and volatile-load
        // analysis. Stable provider identities continue to lock their declared type as before.
        if (identity != 0 || symbol.type_is_authoritative ||
            (symbol.read_only && type->getMetatype() == ghidra::TYPE_FLOAT))
            native_symbol->setProviderInfo(native_symbol->getName(), type, identity);
        else
            // Provider names are authoritative even when their types are intentionally unknown; lock only the
            // spelling so later global recovery cannot replace a PDB or user name with a generated DAT label.
            scope->setAttribute(native_symbol, ghidra::Varnode::namelock);
        if (symbol.read_only) {
            scope->setAttribute(native_symbol, ghidra::Varnode::readonly);
        }
        if (symbol.display_format != DisplayFormat::none) {
            scope->setDisplayFormat(native_symbol, detail::native_display_format(symbol.display_format));
        }
    };
    for (const SymbolDescription& symbol : enumerated_symbols) {
        try {
            SymbolDescription materialized = symbol;
            if (materialized.referenced_data_target) {
                auto* pointer_space = materialized.space.empty()
                                          ? state_->architecture->getDefaultDataSpace()
                                          : state_->architecture->getSpaceByName(materialized.space);
                if (pointer_space != nullptr)
                    state_->architecture->addExplicitHighPtr(
                        ghidra::Range(pointer_space, materialized.address, materialized.address));
            }
            if (materialized.kind == SymbolKind::data && materialized.size == 0U) {
                const ghidra::AddrSpace* default_data_space = state_->architecture->getDefaultDataSpace();
                const std::string symbol_space =
                    materialized.space.empty() ? default_data_space->getName() : materialized.space;
                const auto inferred_size = observed_data_access_sizes.find({symbol_space, materialized.address});
                if (inferred_size != observed_data_access_sizes.end()) {
                    // Untyped exports need the accessed width so native global mapping does not create overlapping
                    // underscore-prefixed symbols; explicit provider extents remain untouched.
                    materialized.size = inferred_size->second;
                }
            }
            add_data_symbol(materialized);
        } catch (...) {
            ++data_symbol_rejected_count;
            metadata_span.attribute("recode.decompiler.metadata.data_symbol_rejected_count",
                                    static_cast<std::int64_t>(data_symbol_rejected_count));
            metadata_span.fail("Provider data symbol could not be installed into the native symbol database");
            throw;
        }
    }
    std::map<std::uint64_t, ghidra::FunctionSymbol*> native_functions;
    // Keep the complete function-name inventory for address rendering, but resolve ABI and flow metadata only for
    // functions that participate in the decoded graph. QueryFlowProvider reads each function body from SQLite, so
    // asking it about every project symbol here turns one decompilation into a project-wide body scan.
    std::set<std::uint64_t> metadata_function_addresses;
    for (const auto& [address, body] : decoded_bodies) {
        static_cast<void>(body);
        metadata_function_addresses.insert(address);
    }
    // The original Architecture symbol-loading path installs every function
    // returned by LoadImage::getNextSymbol before flow recovery. Do the same
    // for the provider inventory, including functions not reached by the root
    // body; see `architecture.cc`, `Architecture::readLoaderSymbols` and
    // `database.cc`, `Scope::addFunction`.
    for (const SymbolDescription& symbol : enumerated_symbols) {
        if (symbol.kind != SymbolKind::function) {
            continue;
        }
        const std::uint64_t address = symbol.address;
        const std::string function_name = symbol.name.empty() ? "FUN_" + detail::hex_offset(address).substr(2U)
                                                               : symbol.name;
        native_functions[address] = add_function_symbol(address, function_name, symbol.namespace_name);
    }
    auto install_external_function = [&](std::uint64_t address, const std::string& fallback_name) {
        std::string external_name = fallback_name;
        std::string external_namespace;
        const SymbolDescription* enumerated = find_enumerated_symbol(address, SymbolKind::function);
        if (enumerated != nullptr && !enumerated->name.empty()) {
            external_name = enumerated->name;
            external_namespace = enumerated->namespace_name;
        } else if (const std::optional<SymbolDescription> symbol = lookup_symbol(address);
                   symbol && symbol->kind == SymbolKind::function && !symbol->name.empty()) {
            external_name = symbol->name;
            external_namespace = symbol->namespace_name;
        } else if (state_->context.functions != nullptr) {
            const std::optional<FunctionDescription> function = state_->context.functions->function_at(address);
            if (function && function->entry == address && !function->name.empty()) {
                external_name = function->name;
                external_namespace = function->namespace_name;
            } else {
                ++function_symbol_synthesized_external_count;
            }
        } else {
            ++function_symbol_synthesized_external_count;
        }
        ghidra::FunctionSymbol* external_symbol = add_function_symbol(address, external_name, external_namespace);
        native_functions[address] = external_symbol;
        return external_symbol;
    };
    for (const auto& [address, body] : decoded_bodies) {
        const FunctionDescription* supplied = nullptr;
        for (const FunctionDescription& candidate : bodies) {
            if (candidate.entry == address) {
                supplied = &candidate;
                break;
            }
        }
        std::string name = supplied == nullptr ? "FUN_" + detail::hex_offset(address).substr(2U) : supplied->name;
        std::string namespace_name;
        if (const SymbolDescription* enumerated = find_enumerated_symbol(address, SymbolKind::function);
            enumerated != nullptr) {
            name = enumerated->name.empty() ? name : enumerated->name;
            namespace_name = enumerated->namespace_name;
        } else if (const std::optional<SymbolDescription> symbol = lookup_symbol(address);
                   symbol && symbol->kind == SymbolKind::function) {
            name = symbol->name.empty() ? name : symbol->name;
            namespace_name = symbol->namespace_name;
        }
        native_functions[address] = add_function_symbol(address, name, namespace_name);
    }
    for (const auto& [address, body] : decoded_bodies) {
        for (const Instruction& instruction : body) {
            for (const PcodeOperation& operation : instruction.pcode) {
                if ((detail::opcode_value(operation.opcode) != static_cast<std::uint32_t>(ghidra::CPUI_CALL) &&
                     detail::opcode_value(operation.opcode) != static_cast<std::uint32_t>(ghidra::CPUI_CALLIND)) ||
                    operation.inputs.empty()) {
                    continue;
                }
                if (detail::opcode_value(operation.opcode) == static_cast<std::uint32_t>(ghidra::CPUI_CALLIND) &&
                    operation.inputs.front().space.name() != "const" &&
                    operation.inputs.front().space.name() != state_->description.code_space) {
                    continue;
                }
                const std::uint64_t target = operation.inputs.front().offset;
                metadata_function_addresses.insert(target);
                if (native_functions.find(target) == native_functions.end()) {
            install_external_function(target, "FUN_" + detail::hex_offset(target).substr(2U));
                }
            }
        }
    }
    std::map<std::uint64_t, FlowDescription> provider_flows;
    for (const FunctionDescription& body : bodies) {
        if (!state_->context.flow) {
            continue;
        }
        const std::optional<FlowDescription> flow = state_->context.flow->flow_at(body.entry);
        if (!flow) {
            continue;
        }
        provider_flows.emplace(body.entry, *flow);
        for (const IndirectCallTargetDescription& target : flow->indirect_call_targets) {
            metadata_function_addresses.insert(target.target_address);
            if (native_functions.find(target.target_address) == native_functions.end()) {
                install_external_function(target.target_address,
                                          "FUN_" + detail::hex_offset(target.target_address).substr(2U));
            }
        }
    }
    // Tail branches are not CPUI_CALL operations, but the flow provider can promote exact project-function tails to
    // CALL_RETURN. Their target ABIs must therefore be installed just like direct call targets.
    for (const auto& [address, body] : decoded_bodies) {
        static_cast<void>(address);
        for (const Instruction& instruction : body) {
            if (!instruction.flow.target || instruction.flow.target->space.name() != state_->description.code_space ||
                instruction.flow.kind != core::FlowKind::branch)
                continue;
            metadata_function_addresses.insert(instruction.flow.target->offset);
        }
    }
    std::size_t applied_prototype_count{};
    std::size_t applied_flow_count{};
    detail::ProviderFlowOverrideCounts applied_flow_overrides;
    std::optional<PrototypeDescription> root_provider_prototype;
    std::vector<std::uint64_t> native_function_addresses;
    native_function_addresses.reserve(native_functions.size());
    for (const auto& [address, symbol] : native_functions) {
        static_cast<void>(symbol);
        native_function_addresses.push_back(address);
    }
    constexpr std::size_t prototype_prefetch_page_size{64U};
    for (std::size_t page_start{}; page_start < native_function_addresses.size();
         page_start += prototype_prefetch_page_size) {
        const auto page_count = std::min(prototype_prefetch_page_size, native_function_addresses.size() - page_start);
        const std::span<const std::uint64_t> native_page{native_function_addresses.data() + page_start, page_count};
        std::vector<std::uint64_t> prototype_page;
        if (state_->context.prototypes) {
            prototype_page.reserve(native_page.size());
            for (const std::uint64_t address : native_page)
                if (metadata_function_addresses.contains(address))
                    prototype_page.push_back(address);
            if (!prototype_page.empty())
                state_->context.prototypes->prefetch(prototype_page);
        }

        for (const std::uint64_t address : native_page) {
            ghidra::FunctionSymbol* symbol = native_functions.at(address);
            ghidra::Funcdata* native_data = symbol->getFunction();
            std::string native_name = symbol->getName();
            if (state_->context.prototypes && metadata_function_addresses.contains(address)) {
                const std::optional<PrototypeDescription> prototype = state_->context.prototypes->prototype_at(address);
                if (prototype) {
                    // Cache refresh is rooted in the analyzed function's own ABI; callee prototypes cannot define its token.
                    if (address == function.entry)
                        root_provider_prototype = *prototype;
                    detail::apply_provider_prototype(state_->architecture.get(), native_data, native_name, *prototype,
                                                     state_->context, state_->description.pointer_size,
                                                     state_->type_cache, &state_->type_declarations,
                                                     address == function.entry);
                    ++applied_prototype_count;
                }
            }
            const auto flow = provider_flows.find(address);
            if (flow != provider_flows.end()) {
                const detail::ProviderFlowOverrideCounts counts = detail::apply_flow_description(
                    state_->architecture.get(), native_data, flow->second);
                applied_flow_overrides.indirect_call_target_count += counts.indirect_call_target_count;
                applied_flow_overrides.jump_table_count += counts.jump_table_count;
                applied_flow_overrides.jump_table_case_count += counts.jump_table_case_count;
                applied_flow_overrides.flow_override_count += counts.flow_override_count;
                applied_flow_overrides.destination_override_count += counts.destination_override_count;
                applied_flow_overrides.force_goto_count += counts.force_goto_count;
                ++applied_flow_count;
            }
        }
    }
    metadata_span.attribute("recode.decompiler.metadata.symbol_count",
                            static_cast<std::int64_t>(enumerated_symbols.size()));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_count",
                            static_cast<std::int64_t>(provider_data_symbol_count));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_count",
                            static_cast<std::int64_t>(provider_function_symbol_count));
    metadata_span.attribute("recode.decompiler.metadata.native_data_symbol_count",
                            static_cast<std::int64_t>(provider_data_symbols.size()));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_installed_count",
                            static_cast<std::int64_t>(data_symbol_installed_count));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_aliased_count",
                            static_cast<std::int64_t>(data_symbol_aliased_count));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_collision_renamed_count",
                            static_cast<std::int64_t>(data_symbol_collision_renamed_count));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_rejected_count",
                            static_cast<std::int64_t>(data_symbol_rejected_count));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_type_fallback_count",
                            static_cast<std::int64_t>(data_symbol_type_fallback_count));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_bounded_array_count",
                            static_cast<std::int64_t>(data_symbol_bounded_array_count));
    metadata_span.attribute("recode.decompiler.metadata.native_function_count",
                            static_cast<std::int64_t>(native_functions.size()));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_installed_count",
                            static_cast<std::int64_t>(function_symbol_installed_count));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_reused_count",
                            static_cast<std::int64_t>(function_symbol_reused_count));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_synthesized_external_count",
                            static_cast<std::int64_t>(function_symbol_synthesized_external_count));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_collision_renamed_count",
                            static_cast<std::int64_t>(function_symbol_collision_renamed_count));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_rejected_count",
                            static_cast<std::int64_t>(function_symbol_rejected_count));
    metadata_span.attribute("recode.decompiler.metadata.provider_prototype_count",
                            static_cast<std::int64_t>(applied_prototype_count));
    metadata_span.attribute("recode.decompiler.metadata.prototype_candidate_function_count",
                            static_cast<std::int64_t>(metadata_function_addresses.size()));
    metadata_span.attribute("recode.decompiler.metadata.cached_flow_function_count",
                            static_cast<std::int64_t>(provider_flows.size()));
    metadata_span.attribute("recode.decompiler.metadata.flow_metadata_function_count",
                            static_cast<std::int64_t>(applied_flow_count));
    metadata_span.attribute("recode.decompiler.metadata.type_cache_count",
                            static_cast<std::int64_t>(state_->type_cache.size()));
    metadata_span.attribute("recode.decompiler.metadata.type_declaration_count",
                            static_cast<std::int64_t>(state_->type_declarations.size()));
    metadata_span.attribute("recode.decompiler.metadata.indirect_call_target_override_count",
                            static_cast<std::int64_t>(applied_flow_overrides.indirect_call_target_count));
    metadata_span.attribute("recode.decompiler.metadata.jump_table_override_count",
                            static_cast<std::int64_t>(applied_flow_overrides.jump_table_count));
    metadata_span.attribute("recode.decompiler.metadata.jump_table_case_count",
                            static_cast<std::int64_t>(applied_flow_overrides.jump_table_case_count));
    metadata_span.attribute("recode.decompiler.metadata.flow_override_count",
                            static_cast<std::int64_t>(applied_flow_overrides.flow_override_count));
    metadata_span.attribute("recode.decompiler.metadata.destination_override_count",
                            static_cast<std::int64_t>(applied_flow_overrides.destination_override_count));
    metadata_span.attribute("recode.decompiler.metadata.force_goto_count",
                            static_cast<std::int64_t>(applied_flow_overrides.force_goto_count));
    metadata_span.attribute("recode.decompiler.metadata.type_accept_count",
                            static_cast<std::int64_t>(state_->type_cache.size()));
    metadata_span.result(data_symbol_type_fallback_count == 0U ? "installed" : "installed_with_type_fallbacks");
    if (data_symbol_type_fallback_count != 0U) {
        telemetry::log(telemetry::Severity::warning, "decompiler",
                       "Provider data symbols kept their names with unknown storage types",
                       std::array{telemetry::Field{"recode.function.address",
                                                    static_cast<std::int64_t>(function.entry)},
                                  telemetry::Field{"recode.decompiler.metadata.data_symbol_type_fallback_count",
                                                   static_cast<std::int64_t>(data_symbol_type_fallback_count)}});
    }
    if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
        telemetry::log(
            telemetry::Severity::trace, "decompiler", "Provider symbols, prototypes, and flow metadata installed",
            std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                       telemetry::Field{"recode.decompiler.native_function_count",
                                        static_cast<std::int64_t>(native_functions.size())},
                       telemetry::Field{"recode.decompiler.native_data_symbol_count",
                                        static_cast<std::int64_t>(provider_data_symbols.size())},
                       telemetry::Field{"recode.decompiler.prototype_count",
                                        static_cast<std::int64_t>(applied_prototype_count)},
                       telemetry::Field{"recode.decompiler.flow_metadata_count",
                                        static_cast<std::int64_t>(applied_flow_count)}});
    }
    ghidra::FunctionSymbol* symbol = native_functions.at(function.entry);
    ghidra::Funcdata* data = symbol->getFunction();
    const std::string function_name = symbol->getName();
    /// Retains a successfully analyzed root graph and its compact identity after public handles expire; the opaque
    /// token prevents reuse outside this Architecture, while JSON stores only its pointer-free value representation.
    /// @return No value; updates the session cache and the pending decompilation result when a usable root exists.
    /// @throws std::overflow_error if the session-local cache identifier space is exhausted.
    const auto attach_high_pcode_cache = [&] {
        if (result.high_pcode.empty() || !root_provider_prototype)
            return;
        if (state_->next_high_pcode_cache_id == 0U)
            throw std::overflow_error("High P-Code cache token space is exhausted");
        const std::uint64_t cache_id = state_->next_high_pcode_cache_id++;
        auto cache_token = std::shared_ptr<const HighPcodeCache>(
            new HighPcodeCache{state_->high_pcode_cache_owner, cache_id, function, result.high_pcode});
        state_->high_pcode_cache_entries.insert_or_assign(
            cache_id, State::CachedHighPcode{data, root_provider_prototype, function, {cache_token}});
        result.high_pcode_cache = std::move(cache_token);
    };
    // The body owns its own intervals; directly reached child intervals remain edge-only and are never seeded.
    const auto follow_body = [&](ghidra::Funcdata& body_data, const FunctionDescription& body,
                                 const ghidra::vector<ghidra::FlowRange>& reached_ranges) {
        // Start at the declared entry even when an auxiliary tail-dispatch block sorts before it; exact ranges still
        // permit reachable cross-region flow while preventing the lower-address block from becoming a false entry.
        const auto native_ranges = owner_flow_ranges(body);
        body_data.followFlow(ghidra::Address(code_space, body.entry), native_ranges.back().end_exclusive,
                             native_ranges, reached_ranges);

        // Mirror compiler-spec tracked register defaults at this function entry. A seed is an ordinary register
        // definition in the SSA graph, so writes such as x86 STD/CLD still override it on their reachable paths.
        if (state_->description.entry_register_defaults.empty()) {
            return;
        }
        ghidra::FlowBlock* entry_flow = body_data.getBasicBlocks().getStartBlock();
        if (entry_flow == nullptr || entry_flow->getType() != ghidra::FlowBlock::t_basic) {
            return;
        }
        auto* entry_block = static_cast<ghidra::BlockBasic*>(entry_flow);
        const auto first_operation = entry_block->beginOp();
        if (first_operation == entry_block->endOp()) {
            return;
        }
        for (const auto& [register_name, value] : state_->description.entry_register_defaults) {
            const auto register_description =
                std::find_if(state_->description.registers.begin(), state_->description.registers.end(),
                             [&](const RegisterDescription& candidate) { return candidate.name == register_name; });
            // Architecture descriptions can expose only the registers needed by a focused provider. A tracked
            // compiler-spec default for a register omitted from that view has no corresponding native varnode,
            // so leave it unapplied instead of making an otherwise valid decompilation fail.
            if (register_description == state_->description.registers.end())
                continue;
            if (register_description->location.size == 0U ||
                register_description->location.size > static_cast<std::uint32_t>(
                                                          std::numeric_limits<ghidra::int4>::max())) {
                throw std::invalid_argument("Entry register default has an invalid register width: " + register_name);
            }
            ghidra::AddrSpace* register_space =
                state_->architecture->getSpaceByName(register_description->location.space.name());
            if (register_space == nullptr) {
                throw std::invalid_argument("Entry register default references an unknown address space: " +
                                            register_description->location.space.name());
            }
            const ghidra::int4 size = static_cast<ghidra::int4>(register_description->location.size);
            ghidra::PcodeOp* seed = body_data.newOp(1, (*first_operation)->getAddr());
            body_data.opSetOpcode(seed, ghidra::CPUI_COPY);
            body_data.opSetOutput(seed, body_data.newVarnodeOut(
                                            size,
                                            ghidra::Address(register_space, register_description->location.offset),
                                            seed));
            body_data.opSetInput(seed, body_data.newConstant(size, value), 0);
            body_data.opInsertBefore(seed, *first_operation);
        }
    };

    {
        native_stage = "flow_recovery";
        telemetry::Span flow_span{"decompiler.flow_recovery", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "decompiler"};
        flow_span.attribute("recode.function.name", function_name.substr(0, 256));
        flow_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        try {
            if (state_->context.comments) {
                for (const Instruction& instruction : result.raw_instructions) {
                    const std::optional<std::string> comment =
                        state_->context.comments->comment_at(instruction.address);
                    if (comment) {
                        state_->architecture->commentdb->addComment(
                            ghidra::Comment::user1, entry, ghidra::Address(code_space, instruction.address), *comment);
                    }
                }
            }
            for (const FunctionDescription& body : bodies) {
                if (body.entry == function.entry) {
                    continue;
                }
                follow_body(*native_functions.at(body.entry)->getFunction(), body,
                            reached_ranges_by_entry.at(body.entry));
            }
            follow_body(*data, function, reached_ranges_by_entry.at(function.entry));
            // Keep native jump-table destinations structured so analyzer callers can repair omitted case blocks
            // without parsing rendered C or guessing targets from instruction shapes.
            for (ghidra::int4 table_index = 0; table_index < data->numJumpTables(); ++table_index) {
                ghidra::JumpTable* table = data->getJumpTable(table_index);
                // Analyzer consumers use this list as completed destination evidence. An address table can be
                // nonempty while Ghidra still marks it partial (for example, when recovery exceeded its branch
                // budget); exposing those targets would make the caller claim speculative case blocks.
                if (table == nullptr || !table->isRecovered() || table->isPartial() || table->numEntries() <= 0)
                    continue;
                RecoveredJumpTableDescription recovered;
                recovered.branch_address = table->getOpAddress().getOffset();
                recovered.target_addresses.reserve(static_cast<std::size_t>(table->numEntries()));
                for (ghidra::int4 target_index = 0; target_index < table->numEntries(); ++target_index)
                    recovered.target_addresses.push_back(table->getAddressByIndex(target_index).getOffset());
                std::ranges::sort(recovered.target_addresses);
                recovered.target_addresses.erase(
                    std::unique(recovered.target_addresses.begin(), recovered.target_addresses.end()),
                    recovered.target_addresses.end());
                if (!recovered.target_addresses.empty())
                    result.recovered_jump_tables.push_back(std::move(recovered));
            }
            flow_span.attribute("recode.decompiler.body_count", static_cast<std::int64_t>(bodies.size()));
            flow_span.attribute("recode.decompiler.instruction_count",
                                static_cast<std::int64_t>(result.raw_instructions.size()));
            flow_span.result("ok");
        } catch (...) {
            flow_span.fail("Native flow recovery failed");
            throw;
        }
    }

    if (state_->context.variables) {
        telemetry::Span variable_provider_span{"decompiler.local_variable.provider", telemetry::current_operation_id(),
                                               telemetry::SpanKind::internal, "decompiler"};
        variable_provider_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        std::uint64_t described_variable_count{};
        std::uint64_t scope_bound_variable_count{};
        std::uint64_t recommendation_variable_count{};
        for (const VariableDescription& variable : state_->context.variables->variables_at(function.entry)) {
            ++described_variable_count;
            ghidra::AddrSpace* variable_space = state_->architecture->getSpaceByName(variable.storage.space.name());
            if (variable_space == nullptr) {
                variable_provider_span.fail("A selected local references an unknown storage space");
                throw std::runtime_error("Variable references an unknown storage space: " +
                                         variable.storage.space.name());
            }
            ghidra::Address variable_address(variable_space, variable.storage.offset);
            ghidra::Datatype* variable_type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, variable.type_name, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            const bool explicitly_typed_stack_object = variable_space->getType() == ghidra::IPTR_SPACEBASE &&
                                                        variable.isolated;
            if (variable.first_use_address || explicitly_typed_stack_object) {
                // A mapped HighSymbol needs its storage and first-use scope installed before type recovery; an
                // address-only recommendation can otherwise land on a different value reusing the same register.
                // Stack objects without a first-use PC use a forced mapping only for explicit isolated user types;
                // ordinary inferred locals keep the recommendation path so overlapping lifetimes do not collide.
                const ghidra::Address usepoint = variable.first_use_address
                                                      ? ghidra::Address(code_space, *variable.first_use_address)
                                                      : ghidra::Address();
                ghidra::MapEntry* mapping =
                    data->getScopeLocal()->addSymbol(variable.name, variable_type, variable_address, usepoint);
                ghidra::Symbol* provider_symbol = mapping->getSymbol();
                provider_symbol->setProviderInfo(variable.name, variable_type, variable.identity);
                provider_symbol->setIsolated(variable.isolated);
                ++scope_bound_variable_count;
            } else {
                // Legacy providers without a mapped scope still use native input recommendations.
                data->getScopeLocal()->addTypeRecommendation(variable_address, variable_type);
                data->getScopeLocal()->addNameRecommendation(variable_address, entry, variable_type->getSize(),
                                                             variable.name);
                ++recommendation_variable_count;
            }
        }
        data->getScopeLocal()->applyTypeRecommendations();
        variable_provider_span.attribute("recode.decompiler.local_variable.description_count",
                                         static_cast<std::int64_t>(described_variable_count));
        variable_provider_span.attribute("recode.decompiler.local_variable.scope_bound_count",
                                         static_cast<std::int64_t>(scope_bound_variable_count));
        variable_provider_span.attribute("recode.decompiler.local_variable.recommendation_count",
                                         static_cast<std::int64_t>(recommendation_variable_count));
        variable_provider_span.result(described_variable_count == 0U ? "no_variables" : "applied");
        telemetry::log(telemetry::Severity::debug, "decompiler", "Local variable provider metadata was installed",
                       std::array{telemetry::Field{"recode.function.address",
                                                   static_cast<std::int64_t>(function.entry)},
                                  telemetry::Field{"recode.decompiler.local_variable.description_count",
                                                   static_cast<std::int64_t>(described_variable_count)},
                                  telemetry::Field{"recode.decompiler.local_variable.scope_bound_count",
                                                   static_cast<std::int64_t>(scope_bound_variable_count)},
                                  telemetry::Field{"recode.decompiler.local_variable.recommendation_count",
                                                   static_cast<std::int64_t>(recommendation_variable_count)}});
    }

    {
        native_stage = "raw_pcode_capture";
        std::ostringstream raw;
        telemetry::Span raw_pcode_span{"decompiler.raw_pcode.capture", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "decompiler"};
        annotate_function_complexity(raw_pcode_span);
        raw_pcode_span.attribute("recode.function.name", function_name.substr(0, 256));
        raw_pcode_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        raw_pcode_span.attribute("recode.decompiler.instruction_count",
                                 static_cast<std::int64_t>(result.raw_instructions.size()));
        try {
            data->printRaw(raw);
            result.raw_pcode = raw.str();
            raw_pcode_span.attribute("recode.decompiler.raw_pcode_bytes",
                                     static_cast<std::int64_t>(result.raw_pcode.size()));
            detail::trace_stage_snapshot("low_pcode", result.raw_pcode, function);
            raw_pcode_span.result("ok");
        } catch (...) {
            raw_pcode_span.fail("Low P-code snapshot generation failed");
            throw;
        }
    }

    ghidra::Action* action = state_->architecture->allacts.getCurrent();
    std::string previous_action;
    if (function.generate_signature) {
        native_stage = "signature_normalization";
        telemetry::Span signature_span{"decompiler.signature.normalize", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "decompiler"};
        annotate_function_complexity(signature_span);
        // Ported from Ghidra/Features/Decompiler/src/decompile/cpp/signature_ghidra.cc:
        // SignaturesAt runs only normalize before GraphSigManager. Capture the
        // BSim result at that boundary, then restore the caller's action and
        // finish the ordinary decompiler pipeline for the other artifacts.
        signature_span.attribute("recode.function.name", function_name.substr(0, 256));
        signature_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        signature_span.attribute("recode.decompiler.instruction_count",
                                 static_cast<std::int64_t>(result.raw_instructions.size()));
        previous_action = state_->architecture->allacts.getCurrentName();
        ghidra::Action* normalize = state_->architecture->allacts.setCurrent("normalize");
        if (normalize == nullptr) {
            signature_span.fail("Normalize action is unavailable for signature generation");
            throw ghidra::LowlevelError("Unable to select the normalize action for signature generation");
        }
        try {
            normalize->reset(*data);
            const ghidra::int4 normalize_changes = normalize->perform(*data);
            signature_span.attribute("recode.decompiler.signature_normalize_change_count",
                                     static_cast<std::int64_t>(normalize_changes));
            if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
                try {
                    std::ostringstream normalized_high_pcode;
                    data->printVarnodeTree(normalized_high_pcode);
                    detail::trace_stage_snapshot("signature_normalized_high_pcode", normalized_high_pcode.str(),
                                                 function);
                } catch (...) {
                    telemetry::log(telemetry::Severity::warning, "decompiler",
                                   "Signature-stage p-code snapshot could not be constructed");
                }
            }
            ghidra::SigManager::setSettings(function.signature_settings);
            ghidra::GraphSigManager signature_manager;
            signature_manager.setMaxIteration(function.signature_max_iterations);
            signature_manager.setMaxBlockIteration(function.signature_max_block_iterations);
            signature_manager.setMaxVarnode(static_cast<ghidra::int4>(function.signature_max_varnodes));
            signature_manager.setCurrentFunction(data);
            signature_manager.generate();
            signature_manager.getSignatureVector(result.signature_features);
            result.signature_overall_hash = signature_manager.getOverallHash();
            result.signature_has_unimplemented = data->hasUnimplemented();
            result.signature_has_bad_data = data->hasBadData();
            for (ghidra::uint4 index = 0; index < data->numCalls(); ++index) {
                const ghidra::Address& call_address = data->getCallSpecs(index)->getEntryAddress();
                if (!call_address.isInvalid())
                    result.signature_call_addresses.push_back(call_address.getOffset());
            }
            signature_span.attribute("recode.decompiler.signature_feature_count",
                                     static_cast<std::int64_t>(result.signature_features.size()));
            signature_span.attribute("recode.decompiler.signature_call_count",
                                     static_cast<std::int64_t>(result.signature_call_addresses.size()));
            signature_span.attribute("recode.decompiler.signature_has_unimplemented",
                                     result.signature_has_unimplemented);
            signature_span.attribute("recode.decompiler.signature_has_bad_data", result.signature_has_bad_data);
            if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
                telemetry::log(
                    telemetry::Severity::trace, "decompiler", "Signature features generated",
                    std::array{
                        telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                        telemetry::Field{"recode.decompiler.signature.feature_count",
                                         static_cast<std::int64_t>(result.signature_features.size())},
                        telemetry::Field{"recode.decompiler.signature.overall_hash",
                                         std::to_string(result.signature_overall_hash)},
                        telemetry::Field{"recode.decompiler.signature.call_count",
                                         static_cast<std::int64_t>(result.signature_call_addresses.size())},
                        telemetry::Field{"recode.decompiler.signature.has_unimplemented",
                                         result.signature_has_unimplemented},
                        telemetry::Field{"recode.decompiler.signature.has_bad_data", result.signature_has_bad_data}});
            }
            signature_span.result("ok");
        } catch (...) {
            signature_span.fail("Signature normalization failed");
            state_->architecture->allacts.setCurrent(previous_action);
            throw;
        }
        state_->architecture->allacts.setCurrent(previous_action);
        // Normalize marks the Funcdata as processed. Rebuild the root graph so
        // the normal decompiler action can still produce C output without
        // contaminating the already-captured signature snapshot.
        data->clear();
        follow_body(*data, function, reached_ranges_by_entry.at(function.entry));
    }
    if (action != nullptr) {
        native_stage = "native_action_pipeline";
        telemetry::Span action_span{"decompiler.native_action_pipeline", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "decompiler"};
        const auto& native_action_budget = detail::native_action_budget_config();
        action_span.attribute("recode.decompiler.action.timeout_ms",
                              static_cast<std::int64_t>(native_action_budget.timeout.count()));
        action_span.attribute("recode.decompiler.action.timeout_source", native_action_budget.source);
        action_span.attribute("recode.decompiler.action.timeout_check_rule_interval",
                              static_cast<std::int64_t>(256));
        annotate_function_complexity(action_span);
        action_span.attribute("recode.function.name", function_name.substr(0, 256));
        action_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        action_span.attribute("recode.decompiler.instruction_count",
                              static_cast<std::int64_t>(result.raw_instructions.size()));
        action_span.attribute("recode.decompiler.action.name", action->getName());
        try {
            data->setNativeActionDeadline(std::chrono::steady_clock::now() + native_action_budget.timeout);
            struct NativeActionDeadlineReset final {
                ghidra::Funcdata& data;
                ~NativeActionDeadlineReset() {
                    data.clearNativeActionDeadline();
                }
            } deadline_reset{*data};
            action->reset(*data);
            const ghidra::int4 action_changes = action->perform(*data);
            action_span.attribute("recode.decompiler.action.change_count", static_cast<std::int64_t>(action_changes));
            action_span.attribute("recode.decompiler.action.apply_count",
                                  static_cast<std::int64_t>(action->getNumApply()));
            action_span.attribute("recode.decompiler.action.test_count",
                                  static_cast<std::int64_t>(action->getNumTests()));
            const auto action_applies = action->getNumApply();
            const auto action_changes_positive = std::max<ghidra::int4>(0, action_changes);
            action_span.attribute("recode.decompiler.action.test_to_change_ratio",
                                  action_changes_positive == 0
                                      ? 0.0
                                      : static_cast<double>(action->getNumTests()) /
                                            static_cast<double>(action_changes_positive));
            action_span.attribute("recode.decompiler.action.apply_amplification",
                                  action_changes_positive == 0
                                      ? 0.0
                                      : static_cast<double>(action_applies) /
                                            static_cast<double>(action_changes_positive));
            if (action_changes < 0) {
                action_span.fail("Native action pipeline stopped before completion");
            } else {
                if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
                    telemetry::log(telemetry::Severity::trace, "decompiler", "Native action pipeline completed",
                                   std::array{telemetry::Field{"recode.function.name", function_name.substr(0, 256)},
                                              telemetry::Field{"recode.function.address",
                                                               static_cast<std::int64_t>(function.entry)},
                                              telemetry::Field{"recode.decompiler.action.name", action->getName()},
                                              telemetry::Field{"recode.decompiler.action.change_count",
                                                               static_cast<std::int64_t>(action_changes)},
                                              telemetry::Field{"recode.decompiler.action.apply_count",
                                                               static_cast<std::int64_t>(action->getNumApply())},
                                              telemetry::Field{"recode.decompiler.action.test_count",
                                                               static_cast<std::int64_t>(action->getNumTests())}});
                }
                action_span.result("ok");
            }
            action_span.attribute("recode.decompiler.action.timeout_occurred",
                                  data->nativeActionDeadlineWasExceeded());
        } catch (...) {
            action_span.attribute("recode.decompiler.action.timeout_occurred",
                                  data->nativeActionDeadlineWasExceeded());
            action_span.fail("Native action pipeline failed");
            throw;
        }
    }
    // Preserve the prototype model and parameter decisions made by the native engine. The C printer suppresses a
    // default convention token, so rendered text alone cannot report the x86-64 Windows model chosen here.
    const ghidra::FuncProto& recovered_native_prototype = data->getFuncProto();
    result.recovered_prototype.calling_convention = recovered_native_prototype.getModelName();
    if (result.recovered_prototype.calling_convention == "default" &&
        !state_->description.default_calling_convention.empty()) {
        // The C printer and generic model retain `default`; export the architecture's ABI name for analyzers.
        result.recovered_prototype.calling_convention = state_->description.default_calling_convention;
    }
    result.recovered_prototype.variadic = recovered_native_prototype.isDotdotdot();
    const auto capture_storage = [](const ghidra::ProtoParameter* parameter) -> std::optional<Storage> {
        if (parameter == nullptr || parameter->getType() == nullptr || parameter->getSize() <= 0) {
            return std::nullopt;
        }
        const ghidra::Address address = parameter->getAddress();
        if (address.isInvalid() || address.getSpace() == nullptr ||
            address.getSpace()->getType() == ghidra::IPTR_JOIN) {
            // Joined locations cannot be encoded as one Storage record; callers can retain existing piece metadata.
            return std::nullopt;
        }
        return Storage{address.getSpace()->getName(), address.getOffset(),
                       static_cast<std::uint32_t>(parameter->getSize())};
    };
    if (const ghidra::ProtoParameter* output = recovered_native_prototype.getOutput();
        output != nullptr && output->getType() != nullptr) {
        result.recovered_prototype.return_type = output->getType()->getName();
    }
    if (const auto output_storage = capture_storage(recovered_native_prototype.getOutput())) {
        result.recovered_prototype.return_storage = output_storage;
    }
    const ghidra::int4 recovered_parameter_count = recovered_native_prototype.numParams();
    result.recovered_prototype.parameters.reserve(static_cast<std::size_t>(std::max(0, recovered_parameter_count)));
    for (ghidra::int4 index = 0; index < recovered_parameter_count; ++index) {
        const ghidra::ProtoParameter* parameter = recovered_native_prototype.getParam(index);
        if (parameter == nullptr || parameter->getType() == nullptr) {
            continue;
        }
        result.recovered_prototype.parameters.push_back({parameter->getName(), parameter->getType()->getName(),
                                                         capture_storage(parameter), parameter->isThisPointer(),
                                                         parameter->isHiddenReturn()});
    }
    // Ghidra's HighParamID commits input measurements from ParamIDAnalysis(fd, false), not only the final FuncProto.
    try {
        const ghidra::ParamIDAnalysis parameter_id_analysis(data, false);
        for (const ghidra::ParameterMeasureDescription& measure : parameter_id_analysis.input_measurements()) {
            if (measure.size == 0 || measure.type_name.empty()) {
                continue;
            }
            std::optional<Storage> measure_storage;
            if (!measure.space.empty()) {
                measure_storage = Storage{measure.space, measure.offset, measure.size};
            }
            result.parameter_id_inputs.push_back({{}, measure.type_name, std::move(measure_storage), false, false});
        }
    } catch (const std::exception&) {
        result.parameter_id_inputs.clear();
        try {
            telemetry::log(
                telemetry::Severity::warning, "decompiler",
                "Native parameter-measure capture was unavailable for a completed decompilation",
                std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                           telemetry::Field{"recode.error.category", "parameter_measure_standard_exception"}});
        } catch (...) {
            // Telemetry must not turn an optional measurement into a failed decompilation.
        }
    } catch (...) {
        result.parameter_id_inputs.clear();
        try {
            telemetry::log(
                telemetry::Severity::warning, "decompiler",
                "Native parameter-measure capture was unavailable for a completed decompilation",
                std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                           telemetry::Field{"recode.error.category", "parameter_measure_unknown_exception"}});
        } catch (...) {
            // Telemetry must not turn an optional measurement into a failed decompilation.
        }
    }
    // Install provider-owned dynamic constant formats after native action
    // analysis and before C printing. This is the same lifecycle point used by
    // the original `force varnode` and `map convert` interface commands: the
    // p-code use has a stable dynamic hash, while the printer has not yet
    // emitted the function.
    for (const ConstantFormatDescription& format : state_->context.constant_formats) {
        if (format.format == DisplayFormat::none) {
            throw std::invalid_argument("Provider constant format must select an integer representation");
        }
        if (format.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider constant format has an invalid encoded width");
        }
        const std::uint32_t native_format = detail::native_display_format(format.format);
        if (format.pcode_address > code_space->getHighest()) {
            throw std::invalid_argument("Provider constant format address exceeds the code space");
        }
        bool matched = false;
        for (auto variable = data->beginLoc(); variable != data->endLoc() && !matched; ++variable) {
            ghidra::Varnode* varnode = *variable;
            // A value can occur at the same p-code address with different
            // widths after Sleigh construction. Preserve the provider's
            // optional size discriminator before attaching a dynamic symbol.
            if ((format.size != 0 && varnode->getSize() != format.size) || !varnode->constantMatch(format.value)) {
                continue;
            }
            for (auto use = varnode->beginDescend(); use != varnode->endDescend(); ++use) {
                if ((*use)->getAddr() != ghidra::Address(code_space, format.pcode_address)) {
                    continue;
                }
                data->buildDynamicSymbol(varnode);
                ghidra::HighVariable* high = varnode->getHigh();
                ghidra::Symbol* symbol = high == nullptr ? nullptr : high->getSymbol();
                if (symbol == nullptr) {
                    throw std::runtime_error("Provider constant format could not create a dynamic symbol");
                }
                symbol->getScope()->setDisplayFormat(symbol, native_format);
                symbol->getScope()->setAttribute(symbol, ghidra::Varnode::typelock);
                matched = true;
                break;
            }
        }
        if (!matched) {
            if (format.hash == 0) {
                throw std::invalid_argument("Provider constant format does not identify a p-code use");
            }
            data->getScopeLocal()->addEquateSymbol("", native_format, format.value,
                                                   ghidra::Address(code_space, format.pcode_address), format.hash);
        }
    }
    if (state_->context.variables) {
        data->getScopeLocal()->applyTypeRecommendations();
        data->getScopeLocal()->recoverNameRecommendationsForSymbols();
        // Aggregate map outcomes distinguish identity misses from type-lock failures without emitting per-local events.
        telemetry::Span local_symbol_span{"decompiler.local_variable.provider_finalize",
                                          telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                          "decompiler"};
        local_symbol_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        std::uint64_t described_variable_count{};
        std::uint64_t mapped_variable_count{};
        std::uint64_t missing_mapping_count{};
        std::uint64_t mapping_scope_mismatch_count{};
        std::uint64_t unique_rebind_count{};
        std::uint64_t unique_type_lock_match_count{};
        std::uint64_t unique_high_type_match_count{};
        std::uint64_t stack_type_sync_count{};
        for (const VariableDescription& variable : state_->context.variables->variables_at(function.entry)) {
            ++described_variable_count;
            ghidra::AddrSpace* variable_space = state_->architecture->getSpaceByName(variable.storage.space.name());
            if (variable_space == nullptr) {
                continue;
            }
            ghidra::Datatype* variable_type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, variable.type_name, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            const ghidra::Address variable_address(variable_space, variable.storage.offset);
            ghidra::MapEntry* map = nullptr;
            if (variable.first_use_address) {
                // Query the storage range at its exact usepoint; findSymbolBefore intentionally excludes a mapping
                // that begins at this storage address and therefore misses mapped unique locals.
                const ghidra::Address usepoint(code_space, *variable.first_use_address);
                ghidra::uint4 flags{};
                map = data->getScopeLocal()->queryProperties(variable_address, variable_type->getSize(), usepoint, flags);
                if (map != nullptr &&
                    (map->getAddr() != variable_address || map->getFirstUseAddress() != usepoint ||
                     map->getSize() < variable_type->getSize())) {
                    ++mapping_scope_mismatch_count;
                    map = nullptr;
                }
            } else {
                map = data->getScopeLocal()->findOverlap(variable_address, variable_type->getSize());
            }
            if (map != nullptr) {
                ++mapped_variable_count;
                ghidra::Symbol* provider_symbol = map->getSymbol();
                provider_symbol->setProviderInfo(variable.name, variable_type, variable.identity);
                provider_symbol->setIsolated(variable.isolated);
                if (variable.storage.space.name() == "unique" && variable.first_use_address) {
                    // Stack-local synchronization ignores internal unique space, so explicitly bind its exact first-use
                    // Varnode after native analysis and finalize the HighVariable before C rendering can emit casts.
                    ghidra::Varnode* selected_value = data->findLinkedVarnode(map);
                    if (selected_value == nullptr || selected_value->getHigh() == nullptr)
                        throw std::runtime_error(
                            "The selected unique-space local could not be rebound to its recovered HighVariable");
                    const ghidra::Address usepoint(code_space, *variable.first_use_address);
                    data->remapVarnode(selected_value, provider_symbol, usepoint);
                    selected_value->updateType(variable_type, true, true);
                    selected_value->getHigh()->finalizeDatatype(state_->architecture->types);
                    ++unique_rebind_count;
                    unique_type_lock_match_count += selected_value->getType() == variable_type ? 1U : 0U;
                    unique_high_type_match_count +=
                        selected_value->getHigh()->getType() == variable_type ? 1U : 0U;
                } else if (variable_space->getType() == ghidra::IPTR_SPACEBASE && variable.isolated) {
                    // A source-selected stack aggregate may cover several address-tied Varnodes. Reapply its locked
                    // map type to every matching storage instance after analysis so STORE inputs and the rendered
                    // HighVariable use the edited element type, not only the declaration's edited spelling.
                    std::vector<ghidra::Varnode*> linked_values;
                    data->findLinkedVarnodes(map, linked_values);
                    for (ghidra::Varnode* linked_value : linked_values) {
                        if (linked_value == nullptr)
                            continue;
                        static_cast<void>(map->updateType(linked_value));
                        if (ghidra::HighVariable* high = linked_value->getHigh()) {
                            high->finalizeDatatype(state_->architecture->types);
                            ++stack_type_sync_count;
                        }
                    }
                }
            } else {
                ++missing_mapping_count;
            }
        }
        local_symbol_span.attribute("recode.decompiler.local_variable.description_count",
                                    static_cast<std::int64_t>(described_variable_count));
        local_symbol_span.attribute("recode.decompiler.local_variable.mapped_count",
                                    static_cast<std::int64_t>(mapped_variable_count));
        local_symbol_span.attribute("recode.decompiler.local_variable.missing_mapping_count",
                                    static_cast<std::int64_t>(missing_mapping_count));
        local_symbol_span.attribute("recode.decompiler.local_variable.mapping_scope_mismatch_count",
                                    static_cast<std::int64_t>(mapping_scope_mismatch_count));
        local_symbol_span.attribute("recode.decompiler.local_variable.unique_rebind_count",
                                    static_cast<std::int64_t>(unique_rebind_count));
        local_symbol_span.attribute("recode.decompiler.local_variable.unique_type_lock_match_count",
                                    static_cast<std::int64_t>(unique_type_lock_match_count));
        local_symbol_span.attribute("recode.decompiler.local_variable.unique_high_type_match_count",
                                    static_cast<std::int64_t>(unique_high_type_match_count));
        local_symbol_span.attribute("recode.decompiler.local_variable.stack_type_sync_count",
                                    static_cast<std::int64_t>(stack_type_sync_count));
        local_symbol_span.result("applied");
    }
    if (state_->context.prototypes) {
        const std::optional<PrototypeDescription> prototype = state_->context.prototypes->prototype_at(function.entry);
        if (prototype) {
            ghidra::Datatype* return_type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, prototype->return_type, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            if (prototype->return_storage && data->getFuncProto().getOutput() != nullptr) {
                data->getFuncProto().getOutput()->overrideSizeLockType(return_type);
            }
        }
    }

    // Snapshot final type outcomes after provider recommendations and recovered prototype corrections have been
    // applied, so unknown and locked counts describe the values that feed output rendering.
    {
        telemetry::Span type_span{"decompiler.type_recovery.summary", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "decompiler"};
        annotate_function_complexity(type_span);
        type_span.attribute("recode.function.name", function_name.substr(0, 256));
        type_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        constexpr std::array<std::string_view, 18> metatype_labels{
            "partial_union", "partial_struct", "partial_enum", "union", "struct", "enum_int", "enum_uint",
            "array", "relative_pointer", "pointer", "float", "code", "bool", "unsigned_integer",
            "signed_integer", "unknown", "spacebase", "void"};
        std::array<std::uint64_t, metatype_labels.size()> metatype_counts{};
        std::array<std::uint64_t, 5> width_counts{};
        std::uint64_t locked_type_count{};
        std::uint64_t unlocked_concrete_type_count{};
        std::uint64_t null_type_count{};
        std::uint64_t cast_operation_count{};
        std::uint64_t pointer_arithmetic_operation_count{};
        for (auto varnode = data->beginLoc(); varnode != data->endLoc(); ++varnode) {
            const ghidra::Varnode* value = *varnode;
            const ghidra::Datatype* type = value->getType();
            if (type == nullptr) {
                ++null_type_count;
                continue;
            }
            const auto metatype_index = static_cast<std::size_t>(type->getMetatype());
            if (metatype_index < metatype_counts.size())
                ++metatype_counts[metatype_index];
            if (value->isTypeLock())
                ++locked_type_count;
            else if (type->getMetatype() != ghidra::TYPE_UNKNOWN)
                ++unlocked_concrete_type_count;
            const ghidra::int4 width = type->getSize();
            ++width_counts[width <= 1 ? 0U : width <= 2 ? 1U : width <= 4 ? 2U : width <= 8 ? 3U : 4U];
        }
        for (auto operation = data->beginOpAlive(); operation != data->endOpAlive(); ++operation) {
            cast_operation_count += (*operation)->code() == ghidra::CPUI_CAST ? 1U : 0U;
            pointer_arithmetic_operation_count +=
                ((*operation)->code() == ghidra::CPUI_PTRADD || (*operation)->code() == ghidra::CPUI_PTRSUB) ? 1U : 0U;
        }
        type_span.attribute("recode.decompiler.type.varnode_count", static_cast<std::int64_t>(data->numVarnodes()));
        type_span.attribute("recode.decompiler.type.type_locked_varnode_count",
                            static_cast<std::int64_t>(locked_type_count));
        type_span.attribute("recode.decompiler.type.unlocked_concrete_varnode_count",
                            static_cast<std::int64_t>(unlocked_concrete_type_count));
        type_span.attribute("recode.decompiler.type.unknown_fallback_count",
                            static_cast<std::int64_t>(metatype_counts[15]));
        type_span.attribute("recode.decompiler.type.null_type_count", static_cast<std::int64_t>(null_type_count));
        type_span.attribute("recode.decompiler.type.cast_operation_count",
                            static_cast<std::int64_t>(cast_operation_count));
        type_span.attribute("recode.decompiler.type.pointer_arithmetic_operation_count",
                            static_cast<std::int64_t>(pointer_arithmetic_operation_count));
        constexpr std::array<std::string_view, 5> width_labels{"le_1_byte", "2_bytes", "3_to_4_bytes", "5_to_8_bytes",
                                                               "gt_8_bytes"};
        for (std::size_t index = 0; index < metatype_counts.size(); ++index) {
            type_span.attribute("recode.decompiler.type.metatype." + std::string{metatype_labels[index]} + ".count",
                                static_cast<std::int64_t>(metatype_counts[index]));
        }
        for (std::size_t index = 0; index < width_counts.size(); ++index) {
            type_span.attribute("recode.decompiler.type.width." + std::string{width_labels[index]} + ".count",
                                static_cast<std::int64_t>(width_counts[index]));
        }
        type_span.result("summarized");
    }

    native_stage = "artifact_capture";
    {
        telemetry::Span artifact_span{"decompiler.graph_ast_provenance", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "decompiler"};
        annotate_function_complexity(artifact_span);
        artifact_span.attribute("recode.function.name", function_name.substr(0, 256));
        artifact_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        artifact_span.attribute("recode.decompiler.instruction_count",
                                static_cast<std::int64_t>(result.raw_instructions.size()));
        try {
            std::ostringstream high;
            data->printVarnodeTree(high);
            result.high_pcode = high.str();
            result.data_flow = result.high_pcode;
            detail::trace_stage_snapshot("high_pcode", result.high_pcode, function);
            std::ostringstream flow;
            data->printBlockTree(flow);
            result.control_flow = flow.str();
            detail::trace_stage_snapshot("control_flow", result.control_flow, function);
            std::ostringstream ast;
            data->printLocalRange(ast);
            result.ast = ast.str();
            detail::trace_stage_snapshot("ast", result.ast, function);
            detail::capture_native_provenance(*data, result);
            std::uint64_t high_cfg_back_edge_count{};
            std::uint64_t high_cfg_loop_edge_count{};
            std::uint64_t high_cfg_irreducible_edge_count{};
            std::uint64_t high_cfg_goto_edge_count{};
            std::uint64_t high_cfg_loop_exit_count{};
            std::uint64_t high_cfg_default_switch_edge_count{};
            for (const HighControlFlowEdgeProvenance& edge : result.high_control_flow_edges) {
                high_cfg_back_edge_count += edge.back_edge ? 1U : 0U;
                high_cfg_loop_edge_count += edge.loop_edge ? 1U : 0U;
                high_cfg_irreducible_edge_count += edge.irreducible ? 1U : 0U;
                high_cfg_goto_edge_count += edge.goto_edge ? 1U : 0U;
                high_cfg_loop_exit_count += edge.loop_exit ? 1U : 0U;
                high_cfg_default_switch_edge_count += edge.default_switch ? 1U : 0U;
            }
            const std::uint64_t phi_operation_count = static_cast<std::uint64_t>(std::ranges::count_if(
                result.pcode_provenance,
                [](const PcodeOpProvenance& operation) { return operation.opcode == "MULTIEQUAL"; }));
            artifact_span.attribute("recode.decompiler.graph.phase", "post_structuring");
            artifact_span.attribute("recode.decompiler.graph.block_count",
                                    static_cast<std::int64_t>(result.high_control_flow_blocks.size()));
            artifact_span.attribute("recode.decompiler.graph.edge_count",
                                    static_cast<std::int64_t>(result.high_control_flow_edges.size()));
            artifact_span.attribute("recode.decompiler.graph.back_edge_count",
                                    static_cast<std::int64_t>(high_cfg_back_edge_count));
            artifact_span.attribute("recode.decompiler.graph.loop_edge_count",
                                    static_cast<std::int64_t>(high_cfg_loop_edge_count));
            artifact_span.attribute("recode.decompiler.graph.irreducible_edge_count",
                                    static_cast<std::int64_t>(high_cfg_irreducible_edge_count));
            artifact_span.attribute("recode.decompiler.graph.goto_edge_count",
                                    static_cast<std::int64_t>(high_cfg_goto_edge_count));
            artifact_span.attribute("recode.decompiler.graph.loop_exit_count",
                                    static_cast<std::int64_t>(high_cfg_loop_exit_count));
            artifact_span.attribute("recode.decompiler.graph.default_switch_edge_count",
                                    static_cast<std::int64_t>(high_cfg_default_switch_edge_count));
            artifact_span.attribute("recode.decompiler.high_pcode.operation_count",
                                    static_cast<std::int64_t>(result.pcode_provenance.size()));
            artifact_span.attribute("recode.decompiler.high_pcode.varnode_count",
                                    static_cast<std::int64_t>(result.varnode_provenance.size()));
            artifact_span.attribute("recode.decompiler.high_pcode.phi_operation_count",
                                    static_cast<std::int64_t>(phi_operation_count));
            artifact_span.attribute("recode.decompiler.high_pcode_bytes",
                                    static_cast<std::int64_t>(result.high_pcode.size()));
            artifact_span.attribute("recode.decompiler.control_flow_bytes",
                                    static_cast<std::int64_t>(result.control_flow.size()));
            artifact_span.attribute("recode.decompiler.ast_bytes", static_cast<std::int64_t>(result.ast.size()));
            artifact_span.attribute("recode.decompiler.provenance_operation_count",
                                    static_cast<std::int64_t>(result.pcode_provenance.size()));
            artifact_span.result("ok");
        } catch (const ghidra::LowlevelError& error) {
            artifact_span.fail("High P-code, CFG, AST, or provenance capture failed");
            // Preserve Ghidra's plain-struct error detail while identifying the failed frontend stage.
            throw std::runtime_error("Native artifact capture failed: " + error.explain);
        } catch (...) {
            artifact_span.fail("High P-code, CFG, AST, or provenance capture failed");
            throw;
        }
    }
    native_stage = "c_render";
    {
        telemetry::Span rendering_span{"decompiler.c_render", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "decompiler"};
        annotate_function_complexity(rendering_span);
        rendering_span.attribute("recode.function.name", function_name.substr(0, 256));
        rendering_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        rendering_span.attribute("recode.decompiler.instruction_count",
                                 static_cast<std::int64_t>(result.raw_instructions.size()));
        try {
            std::ostringstream c_output;
            // Provider declarations are source-level metadata rather than native
            // engine objects. Emit each supplied declaration once before the function
            // so typedefs and composite declarations are not silently discarded.
            // Recursive type resolution records aliases before their element types;
            // reverse insertion order restores dependency order for emitted C.
            for (auto declaration = state_->type_declarations.rbegin(); declaration != state_->type_declarations.rend();
                 ++declaration) {
                c_output << *declaration;
                if (declaration->empty() || declaration->back() != '\n') {
                    c_output << '\n';
                }
            }
            state_->architecture->print->setOutputStream(&c_output);
            state_->architecture->print->setMarkup(false);
            state_->architecture->print->setFlat(false);
            state_->architecture->print->docFunction(data);
            result.c_source = c_output.str();
            const detail::CRenderQuality quality = detail::count_c_render_quality(result.c_source);
            const detail::OutputDiagnosticCommentCounts diagnostics =
                detail::count_output_diagnostic_comments(result.c_source);
            rendering_span.attribute("recode.decompiler.output_bytes",
                                     static_cast<std::int64_t>(result.c_source.size()));
            rendering_span.attribute("recode.decompiler.output_line_count",
                                     static_cast<std::int64_t>(quality.line_count));
            rendering_span.attribute("recode.decompiler.output_statement_count",
                                     static_cast<std::int64_t>(quality.statement_count));
            rendering_span.attribute("recode.decompiler.output_declaration_token_count",
                                     static_cast<std::int64_t>(quality.declaration_token_count));
            rendering_span.attribute("recode.decompiler.output_label_count",
                                     static_cast<std::int64_t>(quality.label_count));
            rendering_span.attribute("recode.decompiler.output_goto_count",
                                     static_cast<std::int64_t>(quality.goto_count));
            rendering_span.attribute("recode.decompiler.output_switch_count",
                                     static_cast<std::int64_t>(quality.switch_count));
            rendering_span.attribute("recode.decompiler.output_switch_case_count",
                                     static_cast<std::int64_t>(quality.switch_case_count));
            rendering_span.attribute("recode.decompiler.output_call_like_count",
                                     static_cast<std::int64_t>(quality.call_like_count));
            rendering_span.attribute("recode.decompiler.output_undefined_type_count",
                                     static_cast<std::int64_t>(quality.undefined_type_count));
            rendering_span.attribute("recode.decompiler.output_cast_like_count",
                                     static_cast<std::int64_t>(quality.cast_like_count));
            rendering_span.attribute("recode.decompiler.output_comment_count",
                                     static_cast<std::int64_t>(quality.comment_count));
            rendering_span.attribute("recode.decompiler.output_warning_comment_count",
                                     static_cast<std::int64_t>(diagnostics.warning_count));
            rendering_span.attribute("recode.decompiler.output_error_count",
                                     static_cast<std::int64_t>(diagnostics.error_count));
            rendering_span.attribute("recode.decompiler.architecture_warning_count",
                                     static_cast<std::int64_t>(state_->architecture->warningCount()));
            detail::trace_stage_snapshot("c_source", result.c_source, function);
            rendering_span.result(diagnostics.warning_count != 0U || diagnostics.error_count != 0U
                                      ? "complete_with_warnings"
                                      : "complete");
        } catch (const ghidra::LowlevelError& error) {
            rendering_span.fail("C source rendering failed");
            // Preserve Ghidra's plain-struct error detail while identifying the failed frontend stage.
            throw std::runtime_error("Native C rendering failed: " + error.explain);
        } catch (...) {
            rendering_span.fail("C source rendering failed");
            throw;
        }
    }
    reconcile_output_warnings();
    if (!function.capture_provenance) {
        attach_high_pcode_cache();
        decompile_span.result(decompilation_outcome());
        return result;
    }

    // Emit the same function through the original Clang XML markup path after
    // plain output has been captured.  Use a fresh native printer so the
    // existing architecture-owned printer retains its established lifecycle;
    // `EmitMarkup` writes the authoritative `varref`/`opref` edges and no
    // C-text parsing is involved in this snapshot.
    native_stage = "markup_capture";
    telemetry::Span markup_span{"decompiler.markup_render", telemetry::current_operation_id(),
                                telemetry::SpanKind::internal, "decompiler"};
    annotate_function_complexity(markup_span);
    markup_span.attribute("recode.function.name", function_name.substr(0, 256));
    markup_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
    markup_span.attribute("recode.decompiler.instruction_count",
                          static_cast<std::int64_t>(result.raw_instructions.size()));
    try {
        std::ostringstream markup_output;
        std::unique_ptr<ghidra::PrintLanguage> markup_print(
            ghidra::PrintLanguageCapability::getDefault()->buildLanguage(state_->architecture.get()));
        markup_print->initializeFromArchitecture();
        markup_print->adjustTypeOperators();
        markup_print->setOutputStream(&markup_output);
        markup_print->setMarkup(true);
        markup_print->setPackedOutput(false);
        markup_print->setFlat(false);
        markup_print->docFunction(data);
        result.clang_markup = markup_output.str();
        detail::capture_structured_clang_provenance(result);
        detail::capture_debug_instruction_mappings(result);
        const std::size_t selectable_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.clang_nodes, [](const ClangMarkupNodeProvenance& node) { return node.selectable; }));
        const std::size_t statement_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.clang_nodes, [](const ClangMarkupNodeProvenance& node) { return node.element == "statement"; }));
        const std::size_t parented_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.clang_nodes, [](const ClangMarkupNodeProvenance& node) { return node.parent_id.has_value(); }));
        const std::size_t operation_referenced_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.clang_nodes,
            [](const ClangMarkupNodeProvenance& node) { return !node.operation_refs.empty(); }));
        const std::size_t varnode_referenced_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.clang_nodes, [](const ClangMarkupNodeProvenance& node) { return node.varnode_ref.has_value(); }));
        const std::size_t unmapped_instruction_count = static_cast<std::size_t>(std::ranges::count_if(
            result.instruction_provenance,
            [](const InstructionProvenance& instruction) { return instruction.clang_node_ids.empty(); }));
        markup_span.attribute("recode.decompiler.markup_bytes", static_cast<std::int64_t>(result.clang_markup.size()));
        markup_span.attribute("recode.decompiler.markup_node_count",
                              static_cast<std::int64_t>(result.clang_nodes.size()));
        markup_span.attribute("recode.decompiler.markup_selectable_node_count",
                              static_cast<std::int64_t>(selectable_node_count));
        markup_span.attribute("recode.decompiler.markup_statement_node_count",
                              static_cast<std::int64_t>(statement_node_count));
        markup_span.attribute("recode.decompiler.markup_parented_node_count",
                              static_cast<std::int64_t>(parented_node_count));
        markup_span.attribute("recode.decompiler.markup_operation_referenced_node_count",
                              static_cast<std::int64_t>(operation_referenced_node_count));
        markup_span.attribute("recode.decompiler.markup_varnode_referenced_node_count",
                              static_cast<std::int64_t>(varnode_referenced_node_count));
        markup_span.attribute("recode.decompiler.markup_unmapped_instruction_count",
                              static_cast<std::int64_t>(unmapped_instruction_count));
        markup_span.attribute("recode.decompiler.markup_mapped_instruction_count",
                              static_cast<std::int64_t>(result.instruction_provenance.size() - unmapped_instruction_count));
        markup_span.attribute("recode.decompiler.markup_node_operation_reference_count", static_cast<std::int64_t>(
                                  std::accumulate(result.clang_nodes.begin(), result.clang_nodes.end(), std::size_t{},
                                                  [](std::size_t total, const ClangMarkupNodeProvenance& node) {
                                                      return total + node.operation_refs.size();
                                                  })));
        markup_span.attribute("recode.decompiler.debug_instruction_mapping_count",
                              static_cast<std::int64_t>(result.debug_instruction_mappings.size()));
        detail::trace_stage_snapshot("clang_markup", result.clang_markup, function);
        markup_span.result("ok");
    } catch (const ghidra::LowlevelError& error) {
        markup_span.fail("Clang markup rendering or provenance capture failed");
        const std::array fields{
            telemetry::Field{"recode.diagnostic.code", std::string{"markup_capture_failed"}},
            telemetry::Field{"recode.diagnostic.message", std::string{error.explain}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"markup"}},
            telemetry::Field{"recode.diagnostic.origin", std::string{"clang_markup_parser"}},
            telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
            telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
            telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
        };
        markup_span.event("decompiler.diagnostic", fields);
        telemetry::log_required(telemetry::Severity::error, "decompiler", error.explain, fields);
        // Preserve Ghidra's plain-struct error detail while identifying the failed frontend stage.
        throw std::runtime_error("Native Clang markup capture failed: " + error.explain);
    } catch (...) {
        markup_span.fail("Clang markup rendering or provenance capture failed");
        const std::array fields{
            telemetry::Field{"recode.diagnostic.code", std::string{"markup_capture_failed_unknown"}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"markup"}},
            telemetry::Field{"recode.diagnostic.origin", std::string{"clang_markup_parser"}},
            telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
            telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
            telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
        };
        markup_span.event("decompiler.diagnostic", fields);
        telemetry::log_required(telemetry::Severity::error, "decompiler",
                                "Clang markup capture failed with an unknown exception", fields);
        throw;
    }
    attach_high_pcode_cache();
    decompile_span.result(decompilation_outcome());
    return result;
    } catch (const ghidra::DecoderError& error) {
        record_native_failure("native.decoder_error", "DecoderError", error.explain);
        throw;
    } catch (const ghidra::BadDataError& error) {
        record_native_failure("native.bad_data", "BadDataError", error.explain);
        throw;
    } catch (const ghidra::RecovError& error) {
        record_native_failure("native.recoverable_error_escaped", "RecovError", error.explain);
        throw;
    } catch (const ghidra::LowlevelError& error) {
        record_native_failure("native.lowlevel_error", "LowlevelError", error.explain);
        throw;
    } catch (const std::exception& error) {
        record_native_failure("native.standard_exception", "std::exception", error.what());
        throw;
    } catch (...) {
        record_native_failure("native.unknown_exception", "unknown", "Native decompilation threw an unknown error");
        throw;
    }
}

/// Serializes a registered High-Pcode graph as process-independent JSON with cache-local IDs and named spaces.
/// @param cache Cache handle whose owner, registration, and retained root graph must match this decompiler.
/// @return Versioned JSON that can be persisted and restored by a later Decompiler with the same architecture.
/// @throws std::invalid_argument when the handle is foreign, expired, or no longer registered.
/// @throws std::length_error when the snapshot or encoded JSON exceeds the supported payload limit.
std::string Decompiler::serialize_high_pcode_cache(const HighPcodeCache& cache) const {
    telemetry::Span serialization_span{"decompiler.high_pcode.json.serialize", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "decompiler"};
    serialization_span.attribute("recode.decompiler.high_pcode.json.schema_version",
                                  static_cast<std::int64_t>(detail::high_pcode_cache_json_version));
    serialization_span.attribute("recode.decompiler.high_pcode.graph_registered", true);

    /// Records only bounded cache identity and failure category; the IR snapshot itself is never logged.
    /// @param category Stable low-cardinality classification for the failed serialization attempt.
    const auto record_failure = [&](std::string_view category) {
        serialization_span.attribute("recode.error.category", category);
        serialization_span.fail("High-Pcode cache JSON serialization failed");
        telemetry::log_required(
            telemetry::Severity::error, "decompiler", "High-Pcode cache JSON serialization failed",
            std::array{telemetry::Field{"recode.diagnostic.code", "high_pcode_cache_json_serialize_failed"},
                       telemetry::Field{"recode.error.category", std::string{category}},
                       telemetry::Field{"recode.decompiler.high_pcode.json.schema_version",
                                        static_cast<std::int64_t>(detail::high_pcode_cache_json_version)}});
    };

    try {
        if (!state_)
            throw std::invalid_argument("High-Pcode cache serialization requires a live decompiler");
        const std::shared_ptr<const std::uint8_t> cache_owner = cache.owner_.lock();
        if (!cache_owner || cache_owner != state_->high_pcode_cache_owner)
            throw std::invalid_argument("High-Pcode cache belongs to a different or expired decompiler session");
        const auto cached = state_->high_pcode_cache_entries.find(cache.cache_id_);
        if (cached == state_->high_pcode_cache_entries.end())
            throw std::invalid_argument("High-Pcode cache graph is no longer retained by this decompiler");
        const State::CachedHighPcode& cached_graph = cached->second;
        const bool registered_handle = std::ranges::any_of(cached_graph.cache_tokens, [&](const auto& cache_token) {
            const std::shared_ptr<const HighPcodeCache> registered = cache_token.lock();
            return registered && registered.get() == &cache;
        });
        if (!registered_handle || cached_graph.function_data == nullptr ||
            cached_graph.provider_prototype == std::nullopt || cache.high_pcode_.empty()) {
            throw std::invalid_argument("High-Pcode cache handle does not identify a retained root function graph");
        }
        nlohmann::json body_ranges = nlohmann::json::array();
        for (const FunctionCodeRange& range : cache.body_ranges_) {
            body_ranges.push_back(nlohmann::json{{"start", std::to_string(range.start)},
                                                 {"endExclusive", std::to_string(range.end_exclusive)}});
        }
        nlohmann::json instruction_starts = nlohmann::json::array();
        for (const std::uint64_t address : cache.instruction_starts_)
            instruction_starts.push_back(std::to_string(address));

        nlohmann::json portable_graph = detail::encode_portable_high_pcode_graph(*cached_graph.function_data);
        const std::string portable_graph_digest = recode::core::sha256_digest_hex(portable_graph.dump());

        const nlohmann::json envelope{
            {"schema", detail::high_pcode_cache_json_schema},
            {"version", detail::high_pcode_cache_json_version},
            {"function", {{"name", cache.function_name_},
                           {"entry", std::to_string(cache.function_entry_)},
                           {"end", std::to_string(cache.function_end_)},
                           {"bodyRanges", std::move(body_ranges)},
                           {"instructionStarts", std::move(instruction_starts)}}},
            {"architectureFingerprint", detail::high_pcode_architecture_fingerprint(state_->description)},
            {"rootPrototype", detail::encode_provider_prototype(*cached_graph.provider_prototype)},
            {"portableGraph", std::move(portable_graph)},
            {"portableGraphDigest", portable_graph_digest}};

        std::string encoded_json;
        try {
            encoded_json = envelope.dump();
        } catch (const nlohmann::json::exception& error) {
            throw std::invalid_argument("High-Pcode cache cannot be represented as UTF-8 JSON: " +
                                        std::string{error.what()});
        }
        if (encoded_json.size() > detail::high_pcode_cache_json_max_bytes)
            throw std::length_error("High-Pcode cache JSON exceeds the 64 MiB payload limit");

        serialization_span.attribute("recode.decompiler.high_pcode.json.payload_bytes",
                                     static_cast<std::int64_t>(encoded_json.size()));
        serialization_span.result("ok");
        if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
            telemetry::log(
                telemetry::Severity::trace, "decompiler", "High-Pcode cache JSON serialized",
                std::array{telemetry::Field{"recode.decompiler.high_pcode.json.schema_version",
                                            static_cast<std::int64_t>(detail::high_pcode_cache_json_version)},
                           telemetry::Field{"recode.decompiler.high_pcode.json.payload_bytes",
                                            static_cast<std::int64_t>(encoded_json.size())}});
        }
        return encoded_json;
    } catch (const std::length_error&) {
        record_failure("high_pcode_cache_json_too_large");
        throw;
    } catch (const std::invalid_argument&) {
        record_failure("high_pcode_cache_json_invalid_handle");
        throw;
    } catch (const std::exception&) {
        record_failure("high_pcode_cache_json_serialize_error");
        throw;
    } catch (...) {
        record_failure("high_pcode_cache_json_unknown_error");
        throw;
    }
}

/// Restores a validated portable graph in this Architecture and registers a process-local handle for later re-rendering.
/// @param encoded_json Versioned JSON previously returned by `serialize_high_pcode_cache`, including a stable graph DTO.
/// @return New local cache handle bound to the freshly materialized native graph.
/// @throws std::invalid_argument when JSON, architecture, graph records, metadata, or native references are incompatible.
/// @throws std::length_error when the JSON input exceeds the supported payload limit.
std::shared_ptr<const HighPcodeCache> Decompiler::deserialize_high_pcode_cache(std::string_view encoded_json) {
    telemetry::Span deserialization_span{"decompiler.high_pcode.json.deserialize", telemetry::current_operation_id(),
                                        telemetry::SpanKind::internal, "decompiler"};
    deserialization_span.attribute("recode.decompiler.high_pcode.json.schema_version",
                                   static_cast<std::int64_t>(detail::high_pcode_cache_json_version));
    deserialization_span.attribute("recode.decompiler.high_pcode.json.input_bytes",
                                   static_cast<std::int64_t>(std::min(encoded_json.size(), detail::high_pcode_cache_json_max_bytes)));

    /// Records a bounded import failure without copying untrusted JSON or parser text into telemetry.
    /// @param category Stable low-cardinality classification for the failed deserialization attempt.
    const auto record_failure = [&](std::string_view category) {
        deserialization_span.attribute("recode.error.category", category);
        deserialization_span.fail("High-Pcode cache JSON deserialization failed");
        telemetry::log_required(
            telemetry::Severity::error, "decompiler", "High-Pcode cache JSON deserialization failed",
            std::array{telemetry::Field{"recode.diagnostic.code", "high_pcode_cache_json_deserialize_failed"},
                       telemetry::Field{"recode.error.category", std::string{category}},
                       telemetry::Field{"recode.decompiler.high_pcode.json.schema_version",
                                        static_cast<std::int64_t>(detail::high_pcode_cache_json_version)}});
    };

    try {
        if (!state_)
            throw std::invalid_argument("High-Pcode cache import requires a live decompiler");
        detail::HighPcodeCacheJsonPayload payload = detail::parse_high_pcode_cache_json(encoded_json);
        const std::string current_architecture_fingerprint =
            detail::high_pcode_architecture_fingerprint(state_->description);
        if (payload.architecture_fingerprint != current_architecture_fingerprint)
            throw std::invalid_argument("High-Pcode cache architecture fingerprint does not match this Decompiler");
        if (state_->next_high_pcode_cache_id == 0U)
            throw std::overflow_error("High-Pcode cache handle counter is exhausted");

        ghidra::Architecture* architecture = state_->architecture.get();
        ghidra::AddrSpace* code_space = architecture->getSpaceByName(state_->description.code_space);
        if (code_space == nullptr || payload.function.entry > code_space->getHighest())
            throw std::invalid_argument("High-Pcode cache function entry is outside the importing code space");
        ghidra::Scope* global_scope = architecture->symboltab->getGlobalScope();
        std::map<std::uint64_t, ghidra::FunctionSymbol*> function_symbols;

        /// Creates a fresh native function shell or updates its provider-owned display name.
        /// @param address Stable function entry address from provider metadata or a call target.
        /// @param name Preferred function name, or empty to use a deterministic generated fallback.
        /// @param namespace_name Optional source namespace retained by the provider.
        /// @return Architecture-owned FunctionSymbol for the target function.
        /// @throws std::runtime_error when the native symbol database rejects the function mapping.
        const auto add_native_function = [&](std::uint64_t address, std::string name,
                                             const std::string& namespace_name) -> ghidra::FunctionSymbol* {
            const ghidra::Address native_address(code_space, address);
            if (ghidra::Funcdata* existing = global_scope->queryFunction(native_address)) {
                ghidra::FunctionSymbol* symbol = existing->getSymbol();
                if (symbol != nullptr && !name.empty() && symbol->getName() != name)
                    symbol->setProviderInfo(name, symbol->getType());
                function_symbols[address] = symbol;
                return symbol;
            }
            if (name.empty())
                name = "FUN_" + detail::hex_offset(address).substr(2U);
            ghidra::Scope* owner = global_scope;
            std::string basename = name;
            if (!namespace_name.empty())
                owner = architecture->symboltab->findCreateScopeFromSymbolName(namespace_name + "::" + name,
                                                                                 basename, owner);
            ghidra::FunctionSymbol* symbol = owner->addFunction(native_address, basename);
            if (symbol == nullptr)
                throw std::runtime_error("Native symbol database rejected a function required by the High-Pcode cache");
            if (symbol->getName() != name)
                symbol->setProviderInfo(name, symbol->getType());
            if (owner != global_scope)
                architecture->symboltab->addRange(owner, code_space, address, address);
            function_symbols[address] = symbol;
            return symbol;
        };

        std::map<std::uint64_t, SymbolDescription> function_descriptions;
        std::map<std::uint64_t, SymbolDescription> data_descriptions;
        if (state_->context.symbols != nullptr) {
            for (const SymbolDescription& symbol : state_->context.symbols->symbols()) {
                if (symbol.kind == SymbolKind::function)
                    function_descriptions.try_emplace(symbol.address, symbol);
                else
                    data_descriptions.try_emplace(symbol.address, symbol);
            }
        }
        if (state_->context.functions != nullptr) {
            for (const FunctionDescription& function : state_->context.functions->functions()) {
                function_descriptions.try_emplace(
                    function.entry, SymbolDescription{function.entry, function.name, "", SymbolKind::function});
            }
        }
        for (const auto& [address, description] : function_descriptions)
            add_native_function(address, description.name, description.namespace_name);
        add_native_function(payload.function.entry, payload.function.name, "");

        const nlohmann::json& encoded_operations = payload.portable_graph.at("operations");
        if (!encoded_operations.is_array())
            throw std::invalid_argument("High-Pcode cache operation records are missing");
        for (const nlohmann::json& operation : encoded_operations) {
            if (!operation.is_object() || operation.at("callTarget").is_null())
                continue;
            const ghidra::Address target = detail::parse_graph_address(
                operation.at("callTarget"), architecture, "portableGraph.operations.callTarget");
            if (target.getSpace() != code_space)
                throw std::invalid_argument("High-Pcode cache call target is not in the architecture code space");
            const auto description = function_descriptions.find(target.getOffset());
            const std::string name = description == function_descriptions.end() ? std::string{} : description->second.name;
            const std::string namespace_name = description == function_descriptions.end()
                                                   ? std::string{}
                                                   : description->second.namespace_name;
            add_native_function(target.getOffset(), name, namespace_name);
        }

        // Reinstall only provider data symbols referenced by persistent graph Varnodes. This preserves global names
        // and source types while avoiding unrelated project symbols and all old-session MapEntry pointers.
        std::set<std::pair<std::string, std::uint64_t>> referenced_globals;
        for (const nlohmann::json& varnode : payload.portable_graph.at("varnodes")) {
            if (varnode.at("kind").get<std::string>() == "storage" &&
                (varnode.at("flags").get<std::uint32_t>() & ghidra::Varnode::persist) != 0U) {
                referenced_globals.emplace(varnode.at("space").get<std::string>(),
                                           detail::parse_json_address(varnode.at("offset"), "portableGraph.varnodes.offset"));
            }
        }
        for (const auto& [space_name, address] : referenced_globals) {
            std::optional<SymbolDescription> description;
            const auto enumerated = std::ranges::find_if(data_descriptions, [&](const auto& entry) {
                const SymbolDescription& candidate = entry.second;
                const std::string candidate_space = candidate.space.empty() ? state_->description.data_space
                                                                              : candidate.space;
                return candidate.address == address && candidate_space == space_name;
            });
            if (enumerated != data_descriptions.end())
                description = enumerated->second;
            else if (state_->context.symbols != nullptr)
                description = state_->context.symbols->symbol_at(address);
            if (!description || description->kind != SymbolKind::data || description->name.empty())
                continue;
            const std::string symbol_space_name = description->space.empty() ? state_->description.data_space
                                                                              : description->space;
            ghidra::AddrSpace* symbol_space = architecture->getSpaceByName(symbol_space_name);
            if (symbol_space == nullptr || symbol_space_name != space_name)
                throw std::invalid_argument("High-Pcode cache global symbol references an unknown address space");
            ghidra::Datatype* symbol_type = nullptr;
            if (!description->type_name.empty())
                symbol_type = detail::resolve_provider_type(state_->context, architecture->types,
                                                            description->type_name, state_->type_cache,
                                                            state_->description.pointer_size,
                                                            &state_->type_declarations);
            if (symbol_type == nullptr) {
                const std::uint32_t size = description->size == 0U ? 1U : description->size;
                if (size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max()))
                    throw std::invalid_argument("High-Pcode cache global symbol has an invalid size");
                symbol_type = architecture->types->getBase(static_cast<ghidra::int4>(size), ghidra::TYPE_UNKNOWN);
            }
            ghidra::Scope* owner = global_scope;
            std::string basename = description->name;
            if (!description->namespace_name.empty())
                owner = architecture->symboltab->findCreateScopeFromSymbolName(
                    description->namespace_name + "::" + description->name, basename, owner);
            ghidra::MapEntry* mapping = owner->addSymbol(basename, symbol_type,
                                                         ghidra::Address(symbol_space, description->address),
                                                         ghidra::Address());
            if (mapping == nullptr)
                throw std::runtime_error("Native symbol database rejected a global required by the High-Pcode cache");
            const std::uint64_t identity = description->alias_identity != 0 ? description->alias_identity
                                                                             : description->identity;
            if (identity != 0U || (description->read_only && symbol_type->getMetatype() == ghidra::TYPE_FLOAT)) {
                mapping->getSymbol()->setProviderInfo(description->name, symbol_type, identity);
            } else {
                // Identity-free names remain unlocked by type recovery, matching the full-analysis provider path.
                owner->setAttribute(mapping->getSymbol(), ghidra::Varnode::namelock);
            }
            if (description->read_only)
                owner->setAttribute(mapping->getSymbol(), ghidra::Varnode::readonly);
            if (description->display_format != DisplayFormat::none)
                owner->setDisplayFormat(mapping->getSymbol(), detail::native_display_format(description->display_format));
            if (!description->namespace_name.empty())
                architecture->symboltab->addRange(owner, symbol_space, description->address,
                                                  description->address + static_cast<std::uint64_t>(symbol_type->getSize()) - 1U);
        }

        std::map<std::uint64_t, ghidra::Funcdata*> native_functions;
        for (const auto& [address, symbol] : function_symbols) {
            if (symbol == nullptr)
                throw std::runtime_error("High-Pcode cache function symbol has no native owner");
            ghidra::Funcdata* function_data = symbol->getFunction();
            if (address == payload.function.entry) {
                detail::apply_provider_prototype(architecture, function_data, payload.function.name,
                                                 payload.root_prototype, state_->context,
                                                 state_->description.pointer_size, state_->type_cache,
                                                 &state_->type_declarations, true);
            } else if (state_->context.prototypes != nullptr) {
                const std::optional<PrototypeDescription> prototype = state_->context.prototypes->prototype_at(address);
                if (prototype)
                    detail::apply_provider_prototype(architecture, function_data, symbol->getName(), *prototype,
                                                     state_->context, state_->description.pointer_size,
                                                     state_->type_cache, &state_->type_declarations);
            }
            native_functions.emplace(address, function_data);
        }
        ghidra::Funcdata* root_data = native_functions.at(payload.function.entry);
        const auto resolve_function = [&](const ghidra::Address& target) -> ghidra::Funcdata* {
            if (target.isInvalid() || target.getSpace() != code_space)
                return nullptr;
            const std::uint64_t address = target.getOffset();
            const auto existing = native_functions.find(address);
            if (existing != native_functions.end())
                return existing->second;
            ghidra::FunctionSymbol* symbol = add_native_function(address, {}, "");
            ghidra::Funcdata* function_data = symbol->getFunction();
            if (state_->context.prototypes != nullptr) {
                const std::optional<PrototypeDescription> prototype = state_->context.prototypes->prototype_at(address);
                if (prototype)
                    detail::apply_provider_prototype(architecture, function_data, symbol->getName(), *prototype,
                                                     state_->context, state_->description.pointer_size,
                                                     state_->type_cache, &state_->type_declarations);
            }
            native_functions.emplace(address, function_data);
            return function_data;
        };

        telemetry::Span restore_span{"decompiler.high_pcode.graph.restore", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "decompiler"};
        restore_span.attribute("recode.function.name", payload.function.name.substr(0, 256));
        restore_span.attribute("recode.decompiler.provider_decode_skipped", true);
        std::string restored_high_text;
        try {
            detail::restore_portable_high_pcode_graph(*root_data, architecture, payload.portable_graph,
                                                      resolve_function, state_->context, state_->type_cache,
                                                      state_->description.pointer_size, &state_->type_declarations,
                                                      payload.function.body_ranges);
            // Re-encoding before native recovery actions must reproduce the same value-only graph. This catches a
            // missing field or accidental native default before later actions can hide a lossy cache import.
            const nlohmann::json restored_snapshot = detail::encode_portable_high_pcode_graph(*root_data);
            if (restored_snapshot != payload.portable_graph) {
                const nlohmann::json differences = nlohmann::json::diff(payload.portable_graph, restored_snapshot);
                const std::string path = differences.empty() ? "unknown" : differences.front().value("path", "unknown");
                const std::string details = path == "/varnodes/0/type"
                                                ? " (cached=" + payload.portable_graph.at("varnodes")[0].at("type").get<std::string>() +
                                                      ", restored=" + restored_snapshot.at("varnodes")[0].at("type").get<std::string>() + ")"
                                                : std::string{};
                throw std::invalid_argument("Portable High-Pcode graph did not reproduce its serialized snapshot at " +
                                            path + details);
            }
            std::ostringstream restored_high_pcode;
            root_data->printVarnodeTree(restored_high_pcode);
            // This listing is a fresh process-local diagnostic view; only the graph DTO crosses persistence boundaries.
            restored_high_text = restored_high_pcode.str();
            // The serialized structured tree already preserves final branch, loop, and label decisions. Provider
            // globals were rebound before HighVariable groups were restored; only local/parameter names remain here.
            ghidra::int4 changes{};
            ghidra::ActionNameVars name_variables("merge");
            name_variables.reset(*root_data);
            if (name_variables.perform(*root_data) < 0)
                throw std::runtime_error("Native High-Pcode local-symbol restoration stopped before completion");

            restore_span.attribute("recode.decompiler.action.change_count", static_cast<std::int64_t>(changes));
            restore_span.result("ok");
        } catch (...) {
            restore_span.fail("Portable High-Pcode graph restoration failed");
            throw;
        }

        if (state_->next_high_pcode_cache_id == std::numeric_limits<std::uint64_t>::max())
            throw std::overflow_error("High-Pcode cache handle counter is exhausted");
        const std::uint64_t cache_id = state_->next_high_pcode_cache_id++;
        auto cache = std::shared_ptr<const HighPcodeCache>(
            new HighPcodeCache{state_->high_pcode_cache_owner, cache_id, payload.function,
                               std::move(restored_high_text)});
        State::CachedHighPcode cached_graph{root_data, payload.root_prototype, payload.function,
                                            {cache}};
        state_->high_pcode_cache_entries.emplace(cache_id, std::move(cached_graph));

        deserialization_span.attribute("recode.decompiler.high_pcode.cache_hit", true);
        deserialization_span.attribute("recode.decompiler.provider_decode_skipped", true);
        deserialization_span.attribute("recode.decompiler.high_pcode.json.restore_mode", "portable_graph");
        deserialization_span.result("ok");
        if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
            telemetry::log(
                telemetry::Severity::trace, "decompiler", "Portable High-Pcode cache graph restored",
                std::array{telemetry::Field{"recode.decompiler.high_pcode.json.schema_version",
                                            static_cast<std::int64_t>(detail::high_pcode_cache_json_version)},
                           telemetry::Field{"recode.decompiler.high_pcode.json.restore_mode", "portable_graph"},
                           telemetry::Field{"recode.decompiler.provider_decode_skipped", true}});
        }
        return cache;
    } catch (const std::length_error&) {
        record_failure("high_pcode_cache_json_too_large");
        throw;
    } catch (const std::invalid_argument&) {
        record_failure("high_pcode_cache_json_invalid_or_unmatched");
        throw;
    } catch (const std::exception&) {
        record_failure("high_pcode_cache_json_deserialize_error");
        throw;
    } catch (...) {
        record_failure("high_pcode_cache_json_unknown_error");
        throw;
    }
}

/// Reuses the retained native High-Pcode graph, reapplies type recovery, and renders C with a type-only prototype update.
/// @param function Function identity and body constraints that must match the cached graph.
/// @param cache Decompiler-local High-Pcode handle from a full decompilation or portable JSON import.
/// @param prototype Updated prototype; ABI layout and widths are checked before the native FuncProto is changed.
/// @return C source rendered from the cached graph without decoding instructions or rerunning the full native pipeline.
/// @throws std::invalid_argument when the cache does not match this session/function or when prototype layout changes.
/// @throws std::runtime_error when native type application or C rendering fails.
std::string Decompiler::redecompile_from_high_pcode(const FunctionDescription& function, const HighPcodeCache& cache,
                                                    const PrototypeDescription& prototype) const {
    telemetry::Span reuse_span{"decompiler.high_pcode.reuse", telemetry::current_operation_id(),
                               telemetry::SpanKind::internal, "decompiler"};
    reuse_span.attribute("recode.function.name", function.name.substr(0, 256));
    reuse_span.attribute("recode.function.address_hex", detail::hex_offset(function.entry));
    reuse_span.attribute("recode.decompiler.ir.input_stage", "high_pcode");
    reuse_span.attribute("recode.decompiler.high_pcode.reused", true);
    reuse_span.attribute("recode.decompiler.high_pcode.cache_hit", true);
    reuse_span.attribute("recode.decompiler.provider_decode_skipped", true);

    /// Emits one bounded required diagnostic when validation, type installation, or cached rendering fails.
    /// @param message Sanitized failure detail supplied by the caught error or the cache validator.
    /// @param category Stable failure class that identifies the source of the error.
    const auto record_failure = [&](std::string_view message, std::string_view category) {
        reuse_span.attribute("recode.decompiler.failure_stage", "high_pcode_reuse_or_c_render");
        reuse_span.attribute("recode.error.category", category);
        reuse_span.fail("Cached High-Pcode re-decompilation failed");
        const std::array fields{
            telemetry::Field{"recode.diagnostic.code", std::string{"high_pcode_redecompilation_failed"}},
            telemetry::Field{"recode.diagnostic.message", std::string{message.substr(0, 1024)}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"high_pcode_reuse"}},
            telemetry::Field{"recode.diagnostic.origin", std::string{"decompiler.high_pcode.reuse"}},
            telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
            telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
            telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
        };
        reuse_span.event("decompiler.diagnostic.high_pcode_reuse", fields);
        telemetry::log_required(telemetry::Severity::error, "decompiler", message.substr(0, 1024), fields);
    };

    try {
        if (!state_ || function.end <= function.entry)
            throw std::invalid_argument("High-Pcode re-decompilation requires a live decompiler and valid function range");

        // The native graph belongs to one Architecture and exact function body; reject stale or cross-session handles.
        const std::shared_ptr<const std::uint8_t> cache_owner = cache.owner_.lock();
        if (!cache_owner || cache_owner != state_->high_pcode_cache_owner)
            throw std::invalid_argument("High-Pcode cache belongs to a different or expired decompiler session");
        const auto cached = state_->high_pcode_cache_entries.find(cache.cache_id_);
        if (cached == state_->high_pcode_cache_entries.end())
            throw std::invalid_argument("High-Pcode cache is no longer available in this decompiler session");
        const State::CachedHighPcode& cached_graph = cached->second;
        // Several weak handles may identify one native graph after JSON import; only a live registered handle is valid.
        const bool registered_cache_handle = std::ranges::any_of(cached_graph.cache_tokens, [&](const auto& cache_token) {
            const std::shared_ptr<const HighPcodeCache> registered_token = cache_token.lock();
            return registered_token && registered_token.get() == &cache;
        });
        if (!registered_cache_handle)
            throw std::invalid_argument("High-Pcode cache token has expired or does not identify the retained graph");
        if (function.entry != cache.function_entry_ || function.end != cache.function_end_ ||
            function.name != cache.function_name_ || function.body_ranges.size() != cache.body_ranges_.size() ||
            function.instruction_starts != cache.instruction_starts_) {
            throw std::invalid_argument("High-Pcode cache does not match the requested function or body constraints");
        }
        for (std::size_t index = 0; index < function.body_ranges.size(); ++index) {
            if (function.body_ranges[index].start != cache.body_ranges_[index].start ||
                function.body_ranges[index].end_exclusive != cache.body_ranges_[index].end_exclusive) {
                throw std::invalid_argument("High-Pcode cache body ranges do not match the requested function");
            }
        }
        // Only root functions with an original provider prototype can safely accept the supported type-only update.
        if (cached_graph.function_data == nullptr || cached_graph.provider_prototype == std::nullopt ||
            cache.high_pcode_.empty())
            throw std::invalid_argument("High-Pcode cache requires a provider-supplied root prototype");

        // Only the source-level types may vary. These comparisons keep a cached graph from being paired with a new ABI.
        /// Compares address-space and extent facts that determine one logical ABI storage location.
        /// @param left First provider storage location.
        /// @param right Second provider storage location.
        /// @return True when both locations identify the same named space, byte offset, and width.
        const auto same_storage = [](const Storage& left, const Storage& right) {
            return left.space.name() == right.space.name() && left.offset == right.offset && left.size == right.size;
        };
        /// Compares optional ABI locations while treating two absent locations as equivalent.
        /// @param left First optional storage location.
        /// @param right Second optional storage location.
        /// @return True when both options have the same presence and, when present, the same location.
        const auto same_optional_storage = [&](const std::optional<Storage>& left, const std::optional<Storage>& right) {
            return left.has_value() == right.has_value() && (!left || same_storage(*left, *right));
        };
        /// Compares ordered split-storage pieces without normalizing away ABI significance.
        /// @param left First ordered storage sequence.
        /// @param right Second ordered storage sequence.
        /// @return True when each corresponding space, offset, and width is identical.
        const auto same_storage_sequence = [&](const std::vector<Storage>& left, const std::vector<Storage>& right) {
            return left.size() == right.size() &&
                   std::equal(left.begin(), left.end(), right.begin(), same_storage);
        };
        const auto& original_prototype = *cached_graph.provider_prototype;
        const bool prototype_layout_matches =
            prototype.calling_convention == original_prototype.calling_convention &&
            same_optional_storage(prototype.return_storage, original_prototype.return_storage) &&
            same_storage_sequence(prototype.return_storage_pieces, original_prototype.return_storage_pieces) &&
            same_optional_storage(prototype.hidden_return_storage, original_prototype.hidden_return_storage) &&
            prototype.no_return == original_prototype.no_return &&
            prototype.inline_function == original_prototype.inline_function &&
            prototype.variadic == original_prototype.variadic && prototype.call_fixup == original_prototype.call_fixup &&
            prototype.parameters.size() == original_prototype.parameters.size();
        if (!prototype_layout_matches)
            throw std::invalid_argument("High-Pcode re-decompilation supports only prototype type changes with stable ABI layout");
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& updated = prototype.parameters[index];
            const PrototypeParameterDescription& original = original_prototype.parameters[index];
            if (updated.name != original.name || !same_optional_storage(updated.storage, original.storage) ||
                !same_storage_sequence(updated.storage_pieces, original.storage_pieces) ||
                updated.indirect_storage != original.indirect_storage || updated.this_pointer != original.this_pointer) {
                throw std::invalid_argument(
                    "High-Pcode re-decompilation cannot change parameter names, storage, or receiver roles");
            }
        }

        // Equal byte widths are required because this path intentionally skips parameter measurement and flow analysis.
        /// Resolves one provider spelling to its native byte width for same-ABI cache validation.
        /// @param type_name Provider type identifier used by the original or updated prototype.
        /// @return Resolved native type width in bytes.
        /// @throws std::invalid_argument when the provider cannot resolve the named type.
        // The native type resolver owns string keys, so materialize each view only at this provider boundary.
        const auto native_type_size = [&](std::string_view type_name) {
            ghidra::Datatype* type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, std::string{type_name}, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            if (type == nullptr || type->getSize() < 0)
                throw std::invalid_argument("High-Pcode re-decompilation could not resolve a prototype type");
            return type->getSize();
        };
        if (native_type_size(prototype.return_type) != native_type_size(original_prototype.return_type))
            throw std::invalid_argument("High-Pcode re-decompilation cannot change the return type width");
        if (prototype.return_type != original_prototype.return_type && !prototype.return_storage &&
            prototype.return_storage_pieces.empty()) {
            throw std::invalid_argument("A changed return type requires explicit unchanged return storage");
        }
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& updated = prototype.parameters[index];
            const PrototypeParameterDescription& original = original_prototype.parameters[index];
            if (native_type_size(updated.type_name) != native_type_size(original.type_name))
                throw std::invalid_argument("High-Pcode re-decompilation cannot change a parameter type width");
            if (updated.type_name != original.type_name && !updated.storage && updated.storage_pieces.empty()) {
                throw std::invalid_argument("A changed parameter type requires explicit unchanged parameter storage");
            }
        }

        ghidra::FuncProto& retained_prototype = cached_graph.function_data->getFuncProto();
        const std::size_t native_parameter_offset = prototype.hidden_return_storage.has_value() ? 1U : 0U;
        // Reinstalling PrototypePieces after analysis replaces parameter symbols and disconnects them from High vars.
        // Resolve changed types into the existing backing symbols so the cached graph retains every storage identity.
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& updated = prototype.parameters[index];
            const PrototypeParameterDescription& original = original_prototype.parameters[index];
            // Unchanged types need no native mutation, which avoids needless churn in the retained graph.
            if (updated.type_name == original.type_name)
                continue;
            // The native API accepts a signed index; reject an unrepresentable provider index before casting it.
            if (index > static_cast<std::size_t>(std::numeric_limits<ghidra::int4>::max()) - native_parameter_offset)
                throw std::invalid_argument("High-Pcode re-decompilation has too many prototype parameters");
            ghidra::Datatype* updated_type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, updated.type_name, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            ghidra::ProtoParameter* native_parameter =
                retained_prototype.getParam(static_cast<ghidra::int4>(index + native_parameter_offset));
            // A missing slot means the cache and requested signature disagree; fail before touching native state.
            if (native_parameter == nullptr)
                throw std::runtime_error("Cached function prototype is missing a provider parameter symbol");
            ghidra::Symbol* parameter_symbol = native_parameter->getSymbol();
            // A parameter without its backing symbol cannot be retagged while preserving High-Pcode identity.
            if (parameter_symbol == nullptr)
                throw std::runtime_error("Cached function parameter has no backing symbol for its type update");
            // Updating the mapped Symbol preserves the parameter's storage, HighVariable links, name, and SSA uses.
            parameter_symbol->setProviderInfo(updated.name, updated_type);
            // Full analysis created a locked input Varnode using the old prototype type; update that same node so
            // cached type recovery can propagate the composite pointer through its existing High-Pcode uses.
            ghidra::Varnode* parameter_input = cached_graph.function_data->findVarnodeInput(
                native_parameter->getSize(), native_parameter->getAddress());
            // A missing Varnode means the native prototype no longer maps to its cached SSA input.
            if (parameter_input == nullptr)
                throw std::runtime_error("Cached function parameter has no input Varnode for its type update");
            parameter_input->updateType(updated_type, true, true);
        }
        // Return pieces can be replaced independently because they do not own the input symbols that identify High vars.
        if (prototype.return_type != original_prototype.return_type) {
            ghidra::Datatype* updated_return_type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, prototype.return_type, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            const std::vector<Storage> output_storage = detail::provider_storage_sequence(
                prototype.return_storage, prototype.return_storage_pieces, "Prototype return storage");
            // Return type replacement has no safe inferred ABI location, so require its unchanged storage explicitly.
            if (output_storage.empty())
                throw std::invalid_argument("A changed return type requires explicit unchanged return storage");
            const ghidra::ParameterPieces native_output = detail::make_provider_storage(
                state_->architecture.get(), updated_return_type, output_storage,
                ghidra::ParameterPieces::typelock | ghidra::ParameterPieces::sizelock,
                "Prototype return storage");
            retained_prototype.setOutput(native_output);
        }

        // The completed graph has already passed full analysis, but source-type changes must flow through pointer
        // arithmetic and memory operations again so struct offsets can become named member accesses in C output.
        // Strip only implied casts synthesized by the previous C typing pass; provider-authored operations and their
        // SSA identities remain intact, while the selected action group will rebuild casts for the updated types.
        std::vector<ghidra::PcodeOp*> synthesized_casts;
        for (auto operation = cached_graph.function_data->beginOpAlive();
             operation != cached_graph.function_data->endOpAlive(); ++operation) {
            ghidra::PcodeOp* candidate = *operation;
            if (candidate->code() == ghidra::CPUI_CAST && candidate->getOut() != nullptr &&
                candidate->getOut()->isImplied()) {
                synthesized_casts.push_back(candidate);
            }
        }
        for (ghidra::PcodeOp* synthesized_cast : synthesized_casts) {
            ghidra::Varnode* cast_output = synthesized_cast->getOut();
            if (cast_output == nullptr)
                continue;
            ghidra::Varnode* original_input = synthesized_cast->getIn(0);
            // Rewire every use before destroying the implied output; opDestroy requires it to have no descendants.
            std::vector<ghidra::PcodeOp*> consumers(cast_output->beginDescend(), cast_output->endDescend());
            for (ghidra::PcodeOp* consumer : consumers) {
                for (ghidra::int4 slot = 0; slot < consumer->numInput(); ++slot) {
                    if (consumer->getIn(slot) == cast_output)
                        cached_graph.function_data->opSetInput(consumer, original_input, slot);
                }
            }
            cached_graph.function_data->opDestroy(synthesized_cast);
        }

        ghidra::ActionDatabase& action_database = state_->architecture->allacts;
        // ActionDatabase stores its active root globally, so restore the caller's configured full-analysis action.
        const std::string previous_action = action_database.getCurrentName();
        telemetry::Span type_recovery_span{"decompiler.high_pcode.type_recovery", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "decompiler"};
        type_recovery_span.attribute("recode.function.name", function.name.substr(0, 256));
        type_recovery_span.attribute("recode.function.address_hex", detail::hex_offset(function.entry));
        type_recovery_span.attribute("recode.decompiler.ir.input_stage", "high_pcode");
        type_recovery_span.attribute("recode.decompiler.high_pcode.reused", true);
        try {
            ghidra::Action* type_recovery = action_database.setCurrent("high_pcode_typerecovery");
            if (type_recovery == nullptr)
                throw std::runtime_error("Native High-Pcode type-recovery action is unavailable");
            type_recovery->reset(*cached_graph.function_data);
            const ghidra::int4 changes = type_recovery->perform(*cached_graph.function_data);
            action_database.setCurrent(previous_action);
            type_recovery_span.attribute("recode.decompiler.action.change_count", static_cast<std::int64_t>(changes));
            if (changes < 0)
                throw std::runtime_error("Native High-Pcode type recovery stopped before completion");
            type_recovery_span.attribute("recode.decompiler.synthesized_cast_count",
                                         static_cast<std::int64_t>(synthesized_casts.size()));
            type_recovery_span.result("ok");
        } catch (...) {
            action_database.setCurrent(previous_action);
            type_recovery_span.fail("Cached High-Pcode type recovery failed");
            throw;
        }

        std::ostringstream c_output;
        // Emit provider declarations before the cached function so new typedefs and composites remain self-contained.
        for (auto declaration = state_->type_declarations.rbegin(); declaration != state_->type_declarations.rend();
             ++declaration) {
            c_output << *declaration;
            if (declaration->empty() || declaration->back() != '\n')
                c_output << '\n';
        }
        state_->architecture->print->setOutputStream(&c_output);
        state_->architecture->print->setMarkup(false);
        state_->architecture->print->setFlat(false);
        state_->architecture->print->docFunction(cached_graph.function_data);
        std::string c_source = c_output.str();
        const detail::CRenderQuality quality = detail::count_c_render_quality(c_source);
        reuse_span.attribute("recode.decompiler.high_pcode_bytes", static_cast<std::int64_t>(cache.high_pcode_.size()));
        reuse_span.attribute("recode.decompiler.prototype_parameter_count",
                             static_cast<std::int64_t>(prototype.parameters.size()));
        reuse_span.attribute("recode.decompiler.output_bytes", static_cast<std::int64_t>(c_source.size()));
        reuse_span.attribute("recode.decompiler.output_statement_count",
                             static_cast<std::int64_t>(quality.statement_count));
        reuse_span.result("ok");
        if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
            telemetry::log(
                telemetry::Severity::trace, "decompiler", "C source re-rendered from cached High P-Code",
                std::array{telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                           telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
                           telemetry::Field{"recode.decompiler.high_pcode_bytes",
                                            static_cast<std::int64_t>(cache.high_pcode_.size())},
                           telemetry::Field{"recode.decompiler.provider_decode_skipped", true},
                           telemetry::Field{"recode.decompiler.output_bytes",
                                            static_cast<std::int64_t>(c_source.size())}});
        }
        return c_source;
    } catch (const ghidra::LowlevelError& error) {
        record_failure(error.explain, "native_lowlevel_error");
        throw std::runtime_error("High-Pcode C rendering failed: " + error.explain);
    } catch (const std::exception& error) {
        record_failure(error.what(), "standard_exception");
        throw;
    } catch (...) {
        record_failure("Cached High-Pcode re-decompilation threw an unknown error", "unknown_exception");
        throw;
    }
}

} // namespace recode::decompiler
