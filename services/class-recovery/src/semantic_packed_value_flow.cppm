// Module purpose: This module identifies memory values whose bits flow into packed, sliced, or masked operations.
// It propagates those demands backward only through width-safe value transfers, allowing the Class Recovery builder
// to query the shared transparent Global DFG engine without missing a LOAD hidden behind an exact COPY chain.
export module recode.service.class_recovery.packed_value_flow;

import std;
import recode.core.contracts.global_dfg;
import recode.core.pcode_opcode;

namespace recode::services::class_recovery {

using recode::core::PcodeOpcode;
using recode::core::contracts::GlobalDfgId;
using recode::core::contracts::GlobalDfgLocalGraph;
using recode::core::contracts::GlobalDfgOperation;
using recode::core::contracts::GlobalDfgValue;
using recode::core::contracts::GlobalDfgValueKind;

/// Summarizes the value nodes demanded by any packed or range-sensitive consumer in one local graph.
/// The builder uses these handles only to select bounded transparent-flow queries; the summary is not persisted.
export struct PackedValueFlowDemand final {
    /// Values that can reach a packed/range consumer through an exact-width or value-preserving extension edge.
    std::unordered_set<GlobalDfgId> value_ids;
    /// Number of consumer input occurrences that seeded a demand, including repeated operands.
    std::uint64_t consumer_input_seed_count{};
    /// Number of eligible transparent transfers found while propagating demand toward memory producers.
    std::uint64_t transparent_transfer_edge_count{};
    /// Number of seed/transfer values omitted after the caller's hard state budget was reached.
    std::uint64_t omitted_value_count{};
    /// False when the requested closure exceeded its explicit state budget or referenced a missing value.
    bool complete{true};
};

/// Finds every graph-local value that can supply bits to an operation requiring packed-range interpretation.
/// @param graph Immutable local DFG whose value and operation tables define the demand graph.
/// @param maximum_states Maximum distinct demanded values retained before the result becomes partial.
/// @return Bounded reverse demand closure and counts suitable for one aggregate telemetry record.
/// @pre The graph is a validated immutable Global DFG snapshot and maximum_states is nonzero.
/// @post Only exact-width COPY/CAST and source-preserving zero/sign extensions are crossed; arithmetic remains a
///       consumer boundary so an influence edge is never reclassified as copied bits.
export template <typename Graph>
[[nodiscard]] PackedValueFlowDemand discover_packed_value_flow_demand(
    const Graph& graph, std::size_t maximum_states) {
    PackedValueFlowDemand result;
    if (maximum_states == 0U) {
        result.complete = false;
        return result;
    }

    std::unordered_map<GlobalDfgId, const GlobalDfgValue*> values_by_id;
    values_by_id.reserve(graph.values.size());
    for (const auto& value : graph.values)
        values_by_id.emplace(value.id, &value);

    const auto is_range_consumer = [](PcodeOpcode opcode) {
        switch (opcode) {
            case PcodeOpcode::subpiece:
            case PcodeOpcode::piece:
            case PcodeOpcode::insert:
            case PcodeOpcode::int_and:
            case PcodeOpcode::int_or:
            case PcodeOpcode::int_xor:
            case PcodeOpcode::int_left:
            case PcodeOpcode::int_right:
            case PcodeOpcode::int_sright:
            case PcodeOpcode::int_negate:
                return true;
            default:
                return false;
        }
    };
    const auto is_value_preserving_transfer = [](const GlobalDfgOperation& operation,
                                                 const auto& values) {
        const auto opcode = operation.low_pcode.opcode;
        if (!operation.output || operation.inputs.size() != 1U ||
            (opcode != PcodeOpcode::copy && opcode != PcodeOpcode::cast &&
             opcode != PcodeOpcode::int_zext && opcode != PcodeOpcode::int_sext))
            return false;
        const auto source = values.find(operation.inputs.front());
        const auto destination = values.find(*operation.output);
        if (source == values.end() || destination == values.end() || !source->second->storage ||
            !destination->second->storage || source->second->storage->size == 0U ||
            destination->second->storage->size == 0U)
            return false;
        const auto source_width = source->second->storage->size;
        const auto destination_width = destination->second->storage->size;
        if (opcode == PcodeOpcode::copy || opcode == PcodeOpcode::cast)
            return source_width == destination_width;
        return source_width < destination_width;
    };

    // Reverse edges are limited to transfers whose bit relation is explicit. Arithmetic is intentionally excluded:
    // it may depend on a packed lane, but must not make its operands look like exact copies of a memory word.
    std::unordered_map<GlobalDfgId, std::vector<GlobalDfgId>> transfer_sources_by_output;
    transfer_sources_by_output.reserve(graph.operations.size());
    std::vector<GlobalDfgId> pending;
    const auto add_demand = [&](GlobalDfgId value_id) {
        const auto value = values_by_id.find(value_id);
        if (value == values_by_id.end()) {
            result.complete = false;
            ++result.omitted_value_count;
            return;
        }
        // Constants are selectors or masks, not candidate memory payloads; keeping them out of the closure avoids
        // spending the shared budget on values that can never be a LOAD content origin.
        if (value->second->kind == GlobalDfgValueKind::constant)
            return;
        if (result.value_ids.contains(value_id))
            return;
        if (result.value_ids.size() >= maximum_states) {
            result.complete = false;
            ++result.omitted_value_count;
            return;
        }
        result.value_ids.insert(value_id);
        pending.push_back(value_id);
    };

    for (const auto& operation : graph.operations) {
        if (is_range_consumer(operation.low_pcode.opcode)) {
            for (const auto input : operation.inputs) {
                const auto value = values_by_id.find(input);
                if (value == values_by_id.end() || value->second->kind != GlobalDfgValueKind::constant)
                    ++result.consumer_input_seed_count;
                add_demand(input);
            }
        }
        if (is_value_preserving_transfer(operation, values_by_id)) {
            transfer_sources_by_output[*operation.output].push_back(operation.inputs.front());
        }
    }

    // A many-consumer graph shares one visited set: every producer that reaches any packed sink is demanded once,
    // even when several independent lanes or masks branch from the same copied word.
    while (!pending.empty()) {
        const auto output = pending.back();
        pending.pop_back();
        const auto sources = transfer_sources_by_output.find(output);
        if (sources == transfer_sources_by_output.end())
            continue;
        for (const auto source : sources->second) {
            ++result.transparent_transfer_edge_count;
            add_demand(source);
        }
    }
    return result;
}

} // namespace recode::services::class_recovery
