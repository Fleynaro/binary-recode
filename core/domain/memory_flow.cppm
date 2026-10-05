// Module purpose: This module overlays a bounded same-basic-block reaching-write analysis on exact native LOAD/STORE
// observations. It reports only graph-local may/must candidates, requires proven full-range matches for definite
// transfer, and treats unknown effects and unmodeled cross-block state as uncertainty rather than transparent flow.
export module recode.core.memory_flow;

import std;
import recode.core.address_space;
import recode.core.diagnostics;
import recode.core.memory_expression;
import recode.core.pcode_opcode;

export namespace recode::core {

/// Bounds pairwise store/load comparisons so pathological blocks fail with a stable resource diagnostic.
inline constexpr std::size_t maximum_memory_flow_pair_checks = 1'000'000U;
/// Identifies the exact conservative transfer rules whose observations are returned by this module.
inline constexpr std::string_view memory_flow_analysis_version{"memory-flow.v1"};

/// States the strongest reaching-write result justified for one LOAD in its exact DFG block.
enum class MemoryFlowCertainty : std::uint8_t {
    /// One full-range, exact-address STORE is the last possible writer before this LOAD in the same block.
    must,
    /// One or more same-block STOREs may supply bytes, but a possible overlap or effect prevents a must claim.
    may,
    /// The captured evidence cannot identify any same-block candidate writer or establish the incoming memory state.
    unknown
};

/// Retains conservative same-block memory-flow evidence for one native LOAD operation.
struct MemoryFlowObservation final {
    /// Exact DFG identity required to interpret all operation references in this row.
    std::string graph_scope;
    /// LOAD whose incoming memory state is summarized.
    std::uint64_t load_operation_id{};
    /// Target address space captured for the load; absence remains unknown.
    std::optional<AddressSpaceId> memory_space;
    /// Width in bytes of the loaded result, independent of its pointer width.
    std::optional<std::uint32_t> access_width_bytes;
    /// Strongest certainty justified by same-block order and effects.
    MemoryFlowCertainty certainty{MemoryFlowCertainty::unknown};
    /// Exact full-range writer when every later same-block event is proven non-clobbering.
    std::optional<std::uint64_t> must_reaching_store_id;
    /// Ordered candidate writers that may still contribute bytes to the load.
    std::vector<std::uint64_t> may_reaching_store_ids;
    /// Whether an unknown memory effect after the strongest candidate weakens a must claim.
    bool effect_barrier_after_candidate{};
    /// Explanation for may/unknown results; a must result has no uncertainty reason.
    std::optional<std::string> reason;

    /// Compares the exact load, candidate writes, and conservative result classification.
    friend bool operator==(const MemoryFlowObservation&, const MemoryFlowObservation&) = default;
};

/// Returns the stable wire spelling for one reaching-write certainty.
/// @param certainty Strongest same-block result represented by a memory-flow observation.
/// @return `must`, `may`, or `unknown` for typed API and report output.
[[nodiscard]] inline constexpr std::string_view memory_flow_certainty_name(MemoryFlowCertainty certainty) noexcept {
    switch (certainty) {
        case MemoryFlowCertainty::must:
            return "must";
        case MemoryFlowCertainty::may:
            return "may";
        case MemoryFlowCertainty::unknown:
            return "unknown";
    }
    return "unknown";
}

/// Derives same-block reaching-write candidates from graph-like retained DFG ranges.
/// @tparam Values Sized forward range whose rows provide the fields consumed by the memory-expression pass.
/// @tparam Operations Sized forward range with exact IDs, ordered operands, opcodes, optional parent blocks, and
/// spaces.
/// @param graph_scope Exact DFG identity used to scope all LOAD and STORE IDs in the result.
/// @param values Immutable retained SSA values; the analyzer borrows rows only for this call.
/// @param operations Immutable retained High P-Code operations in captured sequence order.
/// @return One ordered result per LOAD, or a bounded/resource diagnostic without partial must facts.
template <class Values, class Operations>
    requires std::ranges::sized_range<const Values> && std::ranges::forward_range<const Values> &&
             std::ranges::sized_range<const Operations> && std::ranges::forward_range<const Operations>
[[nodiscard]] Result<std::vector<MemoryFlowObservation>>
derive_memory_flow_observations(std::string_view graph_scope, const Values& values, const Operations& operations);

} // namespace recode::core

namespace recode::core::memory_flow_detail {

/// Classifies how safely two exact access sites can be related by their retained ranges.
enum class RangeRelation : std::uint8_t {
    /// Different known spaces or byte intervals separated in a proven common address basis cannot overlap.
    disjoint,
    /// The expressions and byte widths identify the same complete access range.
    exact_range,
    /// The records may overlap, but the evidence does not establish an identical complete range.
    may_overlap
};

/// Returns only range relations supported by graph scope, memory space, width, and modular address evidence.
/// @param left First exact LOAD/STORE site.
/// @param right Second exact LOAD/STORE site.
/// @return Disjoint only for distinct known spaces or safely separated modular intervals; otherwise conservative
/// overlap.
[[nodiscard]] RangeRelation relation(const MemoryAccessObservation& left, const MemoryAccessObservation& right) {
    if (left.graph_scope != right.graph_scope)
        return RangeRelation::may_overlap;
    if (left.memory_space && right.memory_space && left.memory_space != right.memory_space)
        return RangeRelation::disjoint;
    if (!left.memory_space || !right.memory_space || !left.access_width_bytes || !right.access_width_bytes ||
        *left.access_width_bytes == 0U || *right.access_width_bytes == 0U || !left.address_expression ||
        !right.address_expression)
        return RangeRelation::may_overlap;
    if (!left.address_expression->memory_space || !right.address_expression->memory_space ||
        left.address_expression->memory_space != left.memory_space ||
        right.address_expression->memory_space != right.memory_space ||
        left.address_expression->graph_scope != right.address_expression->graph_scope ||
        left.address_expression->pointer_width_bytes != right.address_expression->pointer_width_bytes)
        return RangeRelation::may_overlap;

    if (memory_expressions_equivalent(*left.address_expression, *right.address_expression)) {
        return *left.access_width_bytes == *right.access_width_bytes ? RangeRelation::exact_range
                                                                     : RangeRelation::may_overlap;
    }

    // Equal SSA term vectors give both addresses the same unknown base, so modular displacement distance is exact.
    if (left.address_expression->terms != right.address_expression->terms)
        return RangeRelation::may_overlap;
    const auto pointer_width = left.address_expression->pointer_width_bytes;
    if (pointer_width == 0U || pointer_width > sizeof(std::uint64_t))
        return RangeRelation::may_overlap;
    const auto mask = pointer_width == sizeof(std::uint64_t) ? std::numeric_limits<std::uint64_t>::max()
                                                             : (std::uint64_t{1U} << (pointer_width * 8U)) - 1U;
    const auto left_start = left.address_expression->displacement_bits & mask;
    const auto right_start = right.address_expression->displacement_bits & mask;
    const auto left_to_right = (right_start - left_start) & mask;
    const auto right_to_left = (left_start - right_start) & mask;
    // On a modular address ring, each start must be at least the other interval's full length away.
    if (left_to_right >= *left.access_width_bytes && right_to_left >= *right.access_width_bytes)
        return RangeRelation::disjoint;
    return RangeRelation::may_overlap;
}

/// Retains one relevant ordered block event without taking ownership of graph rows.
struct BlockEvent final {
    /// Index in the owning DFG operation vector, which defines within-block native order.
    std::size_t operation_index{};
    /// Exact LOAD/STORE observation when this event is a native memory access.
    const MemoryAccessObservation* access{};
    /// An unmodeled write/call/effect barrier that may clobber the observed memory range.
    bool unknown_effect{};
};

} // namespace recode::core::memory_flow_detail

namespace recode::core {

/// Derives exact same-block STORE candidates without pretending to solve CFG joins or global memory SSA.
/// @param graph_scope Exact DFG identity used to scope all operation references.
/// @param values Retained SSA value rows borrowed while address expressions are derived.
/// @param operations Retained High P-Code rows in producer sequence order.
/// @return One bounded memory-flow observation per LOAD, or a diagnostic if graph or pair limits are exceeded.
template <class Values, class Operations>
    requires std::ranges::sized_range<const Values> && std::ranges::forward_range<const Values> &&
             std::ranges::sized_range<const Operations> && std::ranges::forward_range<const Operations>
Result<std::vector<MemoryFlowObservation>>
derive_memory_flow_observations(std::string_view graph_scope, const Values& values, const Operations& operations) {
    using memory_flow_detail::BlockEvent;
    using memory_flow_detail::RangeRelation;
    if (graph_scope.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument, "A memory graph scope cannot be empty"));
    if (values.size() > maximum_memory_expression_graph_records ||
        operations.size() > maximum_memory_expression_graph_records)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A memory-flow graph exceeds its configured record bound"));

    const auto access_result = derive_memory_access_observations(graph_scope, values, operations);
    if (!access_result)
        return std::unexpected(access_result.error());
    std::unordered_map<std::uint64_t, const MemoryAccessObservation*> access_by_operation;
    access_by_operation.reserve(access_result->size());
    for (const auto& access : *access_result)
        access_by_operation.emplace(access.operation_id, &access);

    std::unordered_map<std::uint32_t, std::vector<BlockEvent>> events_by_block;
    std::vector<BlockEvent> unlocated_barriers;
    events_by_block.reserve(std::min(operations.size(), std::size_t{4096U}));
    std::vector<std::pair<std::size_t, const MemoryAccessObservation*>> loads;
    loads.reserve(access_result->size());
    std::size_t operation_index = 0U;
    for (const auto& operation : operations) {
        const auto access_position = access_by_operation.find(operation.id);
        const MemoryAccessObservation* access =
            access_position == access_by_operation.end() ? nullptr : access_position->second;
        if (access != nullptr && access->direction == MemoryAccessDirection::read)
            loads.emplace_back(operation_index, access);

        const auto semantics = pcode_operation_semantics(operation.opcode);
        const bool is_store = access != nullptr && access->direction == MemoryAccessDirection::write;
        const bool unknown_effect =
            access == nullptr &&
            (semantics.effects.unknown_effect || semantics.effects.writes_memory || semantics.effects.may_call);
        if (is_store || unknown_effect) {
            BlockEvent event{operation_index, access, unknown_effect};
            if (operation.parent_block)
                events_by_block[*operation.parent_block].push_back(event);
            else {
                // Without a block identity this possible write/effect may intervene on any later local route.
                event.unknown_effect = true;
                unlocated_barriers.push_back(event);
            }
        }
        ++operation_index;
    }

    std::vector<MemoryFlowObservation> result;
    result.reserve(loads.size());
    std::size_t pair_checks = 0U;
    for (const auto& [load_index, load] : loads) {
        const auto load_operation =
            std::ranges::find_if(operations, [&](const auto& candidate) { return candidate.id == load->operation_id; });
        if (load_operation == std::ranges::end(operations) || !load_operation->parent_block) {
            result.push_back(MemoryFlowObservation{.graph_scope = std::string{graph_scope},
                                                   .load_operation_id = load->operation_id,
                                                   .memory_space = load->memory_space,
                                                   .access_width_bytes = load->access_width_bytes,
                                                   .certainty = MemoryFlowCertainty::unknown,
                                                   .reason = "the LOAD lacks an exact basic-block identity"});
            continue;
        }

        const auto block = events_by_block.find(*load_operation->parent_block);
        std::vector<std::pair<const BlockEvent*, RangeRelation>> possible_stores;
        const auto classify_store = [&](const BlockEvent& event) -> Result<void> {
            if (event.operation_index >= load_index || event.access == nullptr ||
                event.access->direction != MemoryAccessDirection::write)
                return {};
            if (++pair_checks > maximum_memory_flow_pair_checks)
                return std::unexpected(Error::make(
                    DiagnosticCode::resource_unavailable,
                    "Memory-flow analysis exceeded its pair-check bound; narrow the graph or inspect memoryAccesses"));
            const auto relation = memory_flow_detail::relation(*event.access, *load);
            if (relation != RangeRelation::disjoint)
                possible_stores.emplace_back(&event, relation);
            return {};
        };
        if (block != events_by_block.end())
            for (const auto& event : block->second)
                if (auto classified = classify_store(event); !classified)
                    return std::unexpected(classified.error());

        const auto exact_store = std::ranges::find_if(possible_stores | std::views::reverse, [](const auto& candidate) {
            return candidate.second == RangeRelation::exact_range;
        });
        const std::optional<std::size_t> last_exact_index =
            exact_store == std::ranges::end(possible_stores | std::views::reverse)
                ? std::nullopt
                : std::optional<std::size_t>{exact_store->first->operation_index};

        std::vector<std::uint64_t> candidate_ids;
        candidate_ids.reserve(possible_stores.size());
        bool later_possible_write = false;
        for (const auto& [event, relation] : possible_stores) {
            // A later exact-range write replaces every earlier candidate for this complete loaded interval.
            if (last_exact_index && event->operation_index < *last_exact_index)
                continue;
            candidate_ids.push_back(event->access->operation_id);
            if (last_exact_index && event->operation_index > *last_exact_index && relation != RangeRelation::disjoint)
                later_possible_write = true;
        }

        std::optional<std::size_t> strongest_candidate_index = last_exact_index;
        if (!strongest_candidate_index && !possible_stores.empty())
            strongest_candidate_index = possible_stores.back().first->operation_index;
        const auto barrier_after_candidate = [&](const BlockEvent& event) {
            return event.unknown_effect && event.operation_index < load_index && strongest_candidate_index &&
                   event.operation_index > *strongest_candidate_index;
        };
        bool effect_barrier_after_candidate = false;
        if (block != events_by_block.end())
            effect_barrier_after_candidate = std::ranges::any_of(block->second, barrier_after_candidate);
        effect_barrier_after_candidate =
            effect_barrier_after_candidate || std::ranges::any_of(unlocated_barriers, barrier_after_candidate);
        const auto precedes_load_as_barrier = [load_index](const BlockEvent& event) {
            return event.unknown_effect && event.operation_index < load_index;
        };
        const bool any_preceding_effect_barrier =
            (block != events_by_block.end() && std::ranges::any_of(block->second, precedes_load_as_barrier)) ||
            std::ranges::any_of(unlocated_barriers, precedes_load_as_barrier);

        MemoryFlowObservation observation{.graph_scope = std::string{graph_scope},
                                          .load_operation_id = load->operation_id,
                                          .memory_space = load->memory_space,
                                          .access_width_bytes = load->access_width_bytes,
                                          .may_reaching_store_ids = std::move(candidate_ids),
                                          .effect_barrier_after_candidate = effect_barrier_after_candidate};
        if (last_exact_index && !later_possible_write && !effect_barrier_after_candidate) {
            observation.certainty = MemoryFlowCertainty::must;
            const auto last_exact_event = exact_store->first;
            observation.must_reaching_store_id = last_exact_event->access->operation_id;
        } else if (!observation.may_reaching_store_ids.empty()) {
            observation.certainty = MemoryFlowCertainty::may;
            if (effect_barrier_after_candidate)
                observation.reason = "an unknown memory effect may clobber the candidate before the LOAD";
            else if (!last_exact_index)
                observation.reason = "same-block writes may overlap, but none is a proven full-range match";
            else
                observation.reason = "a later may-alias write can modify part or all of the loaded range";
        } else {
            observation.certainty = MemoryFlowCertainty::unknown;
            observation.reason = any_preceding_effect_barrier
                                     ? "an unknown memory effect precedes the LOAD and incoming state is not analyzed"
                                     : "entry and predecessor-block memory state are not analyzed";
        }
        result.push_back(std::move(observation));
    }
    return result;
}

} // namespace recode::core
