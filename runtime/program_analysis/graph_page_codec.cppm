// Module purpose: Encodes stable, independently pageable JSON rows for the runtime's local Global DFG viewer.
// The canonical Global DFG remains the source of truth; this codec is a presentation projection used by the runtime
// page store so a cold RPC read does not need to rebuild and retain a complete function graph.
module;

#include <nlohmann/json.hpp>

export module recode.runtime.program_analysis.graph_page_codec;

import std;
import recode.core;
import recode.core.contracts.global_dfg;

export namespace recode::runtime::program_analysis {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

/// The finite function-local graph sections exposed by the Global DFG runtime API.
enum class DfgGraphSection : std::uint8_t { blocks, cfg_edges, operations, values, memory_accesses, call_boundaries };

/// A bounded slice of canonical JSON objects for one viewer section.
struct EncodedDfgGraphSectionPage final {
    DfgGraphSection section{DfgGraphSection::blocks};
    std::uint64_t total_rows{};
    std::uint64_t offset{};
    std::vector<std::string> rows_json;
};

/// Stable lowercase section name shared with the public JSON-RPC contract.
[[nodiscard]] inline std::string_view dfg_graph_section_name(DfgGraphSection section) noexcept {
    switch (section) {
    case DfgGraphSection::blocks: return "blocks";
    case DfgGraphSection::cfg_edges: return "cfgEdges";
    case DfgGraphSection::operations: return "operations";
    case DfgGraphSection::values: return "values";
    case DfgGraphSection::memory_accesses: return "memoryAccesses";
    case DfgGraphSection::call_boundaries: return "callBoundaries";
    }
    return "";
}

/// Parses only the stable public section names; unknown names are rejected rather than silently mapped.
[[nodiscard]] inline std::optional<DfgGraphSection> parse_dfg_graph_section(std::string_view name) noexcept {
    if (name == "blocks") return DfgGraphSection::blocks;
    if (name == "cfgEdges") return DfgGraphSection::cfg_edges;
    if (name == "operations") return DfgGraphSection::operations;
    if (name == "values") return DfgGraphSection::values;
    if (name == "memoryAccesses") return DfgGraphSection::memory_accesses;
    if (name == "callBoundaries") return DfgGraphSection::call_boundaries;
    return std::nullopt;
}

/// Returns the number of rows in a selected graph section without copying its records.
[[nodiscard]] inline std::uint64_t dfg_graph_section_row_count(const contracts::GlobalDfgLocalGraph& graph,
                                                                DfgGraphSection section) noexcept {
    switch (section) {
    case DfgGraphSection::blocks: return graph.blocks.size();
    case DfgGraphSection::cfg_edges: return graph.cfg_edges.size();
    case DfgGraphSection::operations: return graph.operations.size();
    case DfgGraphSection::values: return graph.values.size();
    case DfgGraphSection::memory_accesses: return graph.memory_accesses.size();
    case DfgGraphSection::call_boundaries: return graph.call_boundaries.size();
    }
    return 0U;
}

/// Serializes at most `limit` selected rows in deterministic order using the exact field names consumed by the DFG UI.
/// Numeric IDs and counts retain the established RPC contract; values outside SQLite's signed range saturate safely.
/// A single row is bounded before it is returned; the caller can therefore persist a page without materializing a
/// complete section or function-wide JSON document.
[[nodiscard]] inline core::Result<EncodedDfgGraphSectionPage> encode_dfg_graph_section_page(
    const contracts::GlobalDfgLocalGraph& graph, DfgGraphSection section, std::uint64_t offset,
    std::uint32_t limit, std::uint64_t maximum_page_bytes = 8U * 1024U * 1024U) {
    using Json = nlohmann::json;
    constexpr std::uint64_t maximum_page_rows = 128U;
    if (dfg_graph_section_name(section).empty() || limit == 0U || limit > maximum_page_rows ||
        maximum_page_bytes == 0U || maximum_page_bytes > 64U * 1024U * 1024U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Global DFG page codec received an invalid section or bound"));

    const auto total = dfg_graph_section_row_count(graph, section);
    if (offset > total)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Global DFG page offset is beyond the selected section"));
    const auto end = std::min(total, offset + static_cast<std::uint64_t>(limit));
    EncodedDfgGraphSectionPage page{section, total, offset, {}};
    page.rows_json.reserve(static_cast<std::size_t>(end - offset));
    std::uint64_t encoded_bytes{};

    const auto decimal = [](std::uint64_t value) -> Json {
        constexpr auto maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        return static_cast<std::int64_t>(std::min(value, maximum));
    };
    const auto optional_id = [&decimal](const auto& value) -> Json {
        return value ? decimal(static_cast<std::uint64_t>(*value)) : Json(nullptr);
    };
    const auto storage = [&decimal](const std::optional<core::StorageLocation>& value) -> Json {
        if (!value)
            return nullptr;
        return Json{{"space", value->space.name()}, {"offset", decimal(value->offset)},
                    {"sizeBytes", value->size}};
    };

    for (auto index = offset; index < end; ++index) {
        Json row;
        switch (section) {
        case DfgGraphSection::blocks: {
            const auto& block = graph.blocks[static_cast<std::size_t>(index)];
            Json operations = Json::array();
            for (const auto id : block.operations) operations.push_back(decimal(id));
            Json predecessors = Json::array();
            for (const auto id : block.predecessors) predecessors.push_back(decimal(id));
            Json successors = Json::array();
            for (const auto id : block.successors) successors.push_back(decimal(id));
            row = Json{{"id", decimal(block.id)}, {"instructionCount", decimal(block.instructions.size())},
                       {"operationIds", std::move(operations)}, {"predecessorEdgeIds", std::move(predecessors)},
                       {"successorEdgeIds", std::move(successors)}, {"loopHeader", block.is_loop_header}};
            break;
        }
        case DfgGraphSection::cfg_edges: {
            const auto& edge = graph.cfg_edges[static_cast<std::size_t>(index)];
            const auto predicate = [&] {
                switch (edge.predicate) {
                case contracts::GlobalDfgEdgePredicate::unconditional: return "unconditional";
                case contracts::GlobalDfgEdgePredicate::branch_taken: return "branch_taken";
                case contracts::GlobalDfgEdgePredicate::branch_not_taken: return "branch_not_taken";
                case contracts::GlobalDfgEdgePredicate::switch_case: return "switch_case";
                case contracts::GlobalDfgEdgePredicate::switch_default: return "switch_default";
                default: return "unknown";
                }
            }();
            const auto transfer = [&] {
                switch (edge.transfer_kind) {
                case contracts::GlobalDfgControlTransferKind::exceptional: return "exceptional";
                case contracts::GlobalDfgControlTransferKind::non_returning: return "non_returning";
                default: return "normal";
                }
            }();
            row = Json{{"id", decimal(edge.id)}, {"sourceBlock", decimal(edge.source)},
                       {"outgoingOrdinal", edge.outgoing_ordinal}, {"destinationBlock", optional_id(edge.destination)},
                       {"externalTarget", edge.external_target ? Json(core::format_address(*edge.external_target)) : Json(nullptr)},
                       {"incomingOrdinal", edge.incoming_ordinal ? Json(*edge.incoming_ordinal) : Json(nullptr)},
                       {"predicate", predicate}, {"transferKind", transfer},
                       {"caseValue", edge.case_value ? decimal(*edge.case_value) : Json(nullptr)},
                       {"guard", edge.guard_expression}, {"backEdge", edge.is_back_edge}};
            break;
        }
        case DfgGraphSection::operations: {
            const auto& operation = graph.operations[static_cast<std::size_t>(index)];
            Json inputs = Json::array();
            for (const auto id : operation.inputs) inputs.push_back(decimal(id));
            row = Json{{"id", decimal(operation.id)}, {"address", core::format_address(operation.instruction_address)},
                       {"pcodeOrdinal", operation.pcode_ordinal},
                       {"opcode", std::string{core::pcode_opcode_name(operation.low_pcode.opcode)}},
                       {"blockId", decimal(operation.parent_block)}, {"inputs", std::move(inputs)},
                       {"output", optional_id(operation.output)}, {"memoryAccessId", optional_id(operation.memory_access)},
                       {"synthetic", operation.synthetic}};
            break;
        }
        case DfgGraphSection::values: {
            const auto& value = graph.values[static_cast<std::size_t>(index)];
            const auto kind = [&] {
                switch (value.kind) {
                case contracts::GlobalDfgValueKind::constant: return "constant";
                case contracts::GlobalDfgValueKind::operation_output: return "operation_output";
                case contracts::GlobalDfgValueKind::local_entry: return "local_entry";
                case contracts::GlobalDfgValueKind::phi: return "phi";
                case contracts::GlobalDfgValueKind::call_effect: return "call_effect";
                case contracts::GlobalDfgValueKind::register_composition: return "register_composition";
                case contracts::GlobalDfgValueKind::memory_result: return "memory_result";
                default: return "unknown";
                }
            }();
            Json inputs = Json::array();
            for (const auto id : value.inputs) inputs.push_back(decimal(id));
            Json incoming_edges = Json::array();
            for (const auto id : value.phi_incoming_edges) incoming_edges.push_back(decimal(id));
            Json uses = Json::array();
            for (const auto& use : value.uses)
                uses.push_back(Json{{"consumer", decimal(use.consumer)}, {"inputOrdinal", use.input_ordinal},
                                    {"consumerIsValue", use.consumer_is_value}});
            Json composition = nullptr;
            if (value.register_composition) {
                const auto mode = value.register_composition->mode ==
                                          contracts::GlobalDfgRegisterWriteMode::zero_extend_high_bits
                                      ? "zero_extend_high_bits" : "preserve_unwritten_bits";
                composition = Json{{"writtenStorage", Json{{"space", value.register_composition->written_storage.space.name()},
                                                            {"offset", decimal(value.register_composition->written_storage.offset)},
                                                            {"sizeBytes", value.register_composition->written_storage.size}}},
                                   {"mode", mode}};
            }
            row = Json{{"id", decimal(value.id)}, {"kind", kind}, {"storage", storage(value.storage)},
                       {"definingOperation", optional_id(value.defining_operation)},
                       {"constantValue", value.constant_value ? decimal(*value.constant_value) : Json(nullptr)},
                       {"inputs", std::move(inputs)}, {"phiIncomingEdgeIds", std::move(incoming_edges)},
                       {"uses", std::move(uses)}, {"registerComposition", std::move(composition)},
                       {"callSiteId", value.call_site ? Json(*value.call_site) : Json(nullptr)},
                       {"persistent", value.persistent}};
            break;
        }
        case DfgGraphSection::memory_accesses: {
            const auto& access = graph.memory_accesses[static_cast<std::size_t>(index)];
            Json reaching = Json::array();
            for (const auto id : access.may_reach_accesses) reaching.push_back(decimal(id));
            row = Json{{"id", decimal(access.id)}, {"operationId", decimal(access.operation)},
                       {"memorySpace", access.memory_space ? Json(access.memory_space->name()) : Json(nullptr)},
                       {"addressValue", optional_id(access.address_value)}, {"contentValue", optional_id(access.content_value)},
                       {"sizeBytes", access.size_bytes}, {"isWrite", access.is_write}, {"volatile", access.volatile_access},
                       {"atomic", access.atomic_access}, {"mayReachAccessIds", std::move(reaching)},
                       {"normalizedBase", storage(access.normalized_base)},
                       {"normalizedOffset", access.normalized_offset ? Json(*access.normalized_offset) : Json(nullptr)},
                       {"unknownEffect", access.has_unknown_effect}};
            break;
        }
        case DfgGraphSection::call_boundaries: {
            const auto& call = graph.call_boundaries[static_cast<std::size_t>(index)];
            const auto kind = [&] {
                switch (call.kind) {
                case contracts::GlobalDfgCallKind::direct: return "direct";
                case contracts::GlobalDfgCallKind::indirect: return "indirect";
                case contracts::GlobalDfgCallKind::tail: return "tail";
                default: return "unknown";
                }
            }();
            row = Json{{"callSiteId", call.id}, {"operationId", decimal(call.operation)},
                       {"blockId", decimal(call.block)}, {"kind", kind}, {"targetValue", optional_id(call.target_value)},
                       {"directTarget", call.direct_target ? decimal(*call.direct_target) : Json(nullptr)},
                       {"beforeOperation", decimal(call.before_operation)}, {"afterOperation", decimal(call.after_operation)},
                       {"residualUnknownTarget", call.residual_unknown_target},
                       {"targetSetVersion", decimal(call.target_set_version)}};
            break;
        }
        }
        auto encoded = row.dump(-1, ' ', false, Json::error_handler_t::strict);
        if (encoded.size() > maximum_page_bytes || encoded_bytes > maximum_page_bytes - encoded.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "One Global DFG page exceeded its configured immutable-object byte budget",
                "Retry with smaller page rows or inspect the function's oversized adjacency record."));
        encoded_bytes += static_cast<std::uint64_t>(encoded.size());
        page.rows_json.push_back(std::move(encoded));
    }
    return page;
}

} // namespace recode::runtime::program_analysis
