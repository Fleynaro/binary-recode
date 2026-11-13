// Module purpose: This test-only applied example turns immutable Global DFG memory, address-expression, and
// discriminator facts into auditable class-like layouts. It follows pointer-derived addresses and bounded caller
// contexts, preserving evidence and uncertainty to demonstrate how clients can build analyses on Global DFG.
export module global_dfg.simple_class_recovery;

import std;
import recode.core.contracts.global_dfg;
import global_dfg.simple_class_recovery.contracts;
import recode.core.diagnostics;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;

namespace recode::services::global_dfg::simple_class_recovery::detail {

using namespace recode::core;
using namespace recode::core::contracts;
using namespace recode::services::global_dfg::simple_class_recovery;
namespace telemetry = recode::observability::telemetry;

/// Returns the graph value with one stable local identity.
/// @param graph Immutable graph owning the requested SSA value.
/// @param id Value identity carried by a memory or operation record.
/// @return Matching value iterator or graph.values.end() when the identity is absent.
[[nodiscard]] std::vector<GlobalDfgValue>::const_iterator find_value(
    const GlobalDfgLocalGraph& graph, GlobalDfgId id) {
    const auto indexed = graph.value_index.find(id);
    if (indexed != graph.value_index.end() && indexed->second < graph.values.size() &&
        graph.values[indexed->second].id == id)
        return graph.values.cbegin() + static_cast<std::ptrdiff_t>(indexed->second);
    return std::ranges::find(graph.values, id, &GlobalDfgValue::id);
}

/// Returns the Low P-code operation with one stable local identity.
/// @param graph Immutable graph owning the requested operation.
/// @param id Operation identity carried by an SSA definition or memory access.
/// @return Matching operation iterator or graph.operations.end() when the identity is absent.
[[nodiscard]] std::vector<GlobalDfgOperation>::const_iterator find_operation(
    const GlobalDfgLocalGraph& graph, GlobalDfgId id) {
    const auto indexed = graph.operation_index.find(id);
    if (indexed != graph.operation_index.end() && indexed->second < graph.operations.size() &&
        graph.operations[indexed->second].id == id)
        return graph.operations.cbegin() + static_cast<std::ptrdiff_t>(indexed->second);
    return std::ranges::find(graph.operations, id, &GlobalDfgOperation::id);
}

/// Identifies one exact call result while retaining its site and machine output slice.
/// @param target_entry Direct target entry embedded in the call boundary.
/// @param call_site Stable call-site identity required for a context-matched resolver query.
/// @param output_storage ABI or machine storage slice representing the call result.
struct DirectCallSource final {
    /// Direct target entry whose output is being stored in a pointer field.
    std::uint64_t target_entry{};
    /// Call-site identity that keeps argument and result evidence in one dynamic context.
    GlobalDfgCallSiteId call_site;
    /// Result register or stack slice read by the caller's Low P-code after this call.
    StorageLocation output_storage;
};

/// Resolves a local value to one direct call result without merging separate call-site contexts.
/// @param graph Immutable graph containing the value, its definitions, and call boundaries.
/// @param value_id SSA value being checked as a possible constructor-produced pointer.
/// @param visited Value identities already explored, used to stop malformed or cyclic SSA relations.
/// @return Exact call source when every copy or PHI alternative comes from the same call site.
[[nodiscard]] std::optional<DirectCallSource> direct_call_source_for_value(
    const GlobalDfgLocalGraph& graph, GlobalDfgId value_id, std::unordered_set<GlobalDfgId>& visited) {
    if (!visited.insert(value_id).second || visited.size() > 64U)
        return std::nullopt;
    const auto value = find_value(graph, value_id);
    if (value == graph.values.end())
        return std::nullopt;
    if (value->kind == GlobalDfgValueKind::call_effect && value->call_site) {
        const auto boundary = std::ranges::find(graph.call_boundaries, *value->call_site,
                                                &GlobalDfgCallBoundary::id);
        if (boundary == graph.call_boundaries.end() || !boundary->direct_target || !value->storage)
            return std::nullopt;
        return DirectCallSource{*boundary->direct_target, boundary->id, *value->storage};
    }

    std::vector<GlobalDfgId> sources = value->inputs;
    if (sources.empty() && value->defining_operation) {
        const auto definition = find_operation(graph, *value->defining_operation);
        if (definition != graph.operations.end() && definition->low_pcode.opcode == PcodeOpcode::copy)
            sources = definition->inputs;
    }
    if (sources.empty())
        return std::nullopt;

    // A PHI or copied register is constructor-backed only if every reaching source resolves to the same callee.
    std::optional<DirectCallSource> common_source;
    for (const auto source : sources) {
        auto branch_visited = visited;
        const auto call_source = direct_call_source_for_value(graph, source, branch_visited);
        if (!call_source ||
            (common_source && (common_source->target_entry != call_source->target_entry ||
                               common_source->call_site != call_source->call_site ||
                               common_source->output_storage != call_source->output_storage)))
            return std::nullopt;
        common_source = call_source;
    }
    return common_source;
}

/// Follows only exact copies and agreeing PHIs to one register or stack entry input in a target function.
/// @param graph Callee graph that owns the resolved return value.
/// @param value_id Return-value node whose input identity is being checked.
/// @param visited Value identities already explored, used to stop cycles and repeated alternatives.
/// @return One exact ABI-visible input slice, or no value for constants, arithmetic, unique-space values, or ambiguity.
[[nodiscard]] std::optional<StorageLocation> identity_return_input_storage(
    const GlobalDfgLocalGraph& graph, GlobalDfgId value_id, std::unordered_set<GlobalDfgId>& visited) {
    if (!visited.insert(value_id).second || visited.size() > 64U)
        return std::nullopt;
    const auto value = find_value(graph, value_id);
    if (value == graph.values.end())
        return std::nullopt;
    if (value->kind == GlobalDfgValueKind::local_entry && value->storage &&
        (value->storage->space.name() == "register" || value->storage->space.name() == "stack"))
        return value->storage;
    std::vector<GlobalDfgId> sources;
    if (value->kind == GlobalDfgValueKind::phi) {
        sources = value->inputs;
    } else if (value->kind == GlobalDfgValueKind::operation_output && value->defining_operation) {
        const auto definition = find_operation(graph, *value->defining_operation);
        if (definition != graph.operations.end() && definition->low_pcode.opcode == PcodeOpcode::copy)
            sources = definition->inputs;
    }
    if (sources.empty())
        return std::nullopt;
    std::optional<StorageLocation> common_input;
    for (const auto source : sources) {
        auto branch_visited = visited;
        const auto input = identity_return_input_storage(graph, source, branch_visited);
        if (!input || (common_input && *common_input != *input))
            return std::nullopt;
        common_input = input;
    }
    return common_input;
}

/// Verifies a call's returned pointer is a must-bound register/stack input forwarded unchanged by its target.
/// @param service Global DFG service used to resolve this exact call's target result and argument binding.
/// @param caller_graph Graph containing the pointer STORE and the call boundary being checked.
/// @param source Direct call result source retained from the stored SSA value.
/// @param pointer_width Byte width of the pointer field and expected returned input.
/// @param base_policy Recovery query budgets and snapshot preconditions.
/// @return True only when every result and corresponding call input is complete, must, and call-site matched.
[[nodiscard]] bool direct_call_forwards_bound_pointer_input(
    const IGlobalDataFlowService& service, const GlobalDfgLocalGraph& caller_graph,
    const DirectCallSource& source, std::uint32_t pointer_width, GlobalDfgQueryPolicy base_policy) {
    if (source.output_storage.size != pointer_width)
        return false;
    base_policy.expected_graph_version = caller_graph.graph_version;
    const auto returned = service.resolve_call_output(
        source.call_site, GlobalDfgLocation{source.output_storage, false, {}}, base_policy);
    if (!returned || returned->has_unresolved_remainder || returned->alternatives.empty())
        return false;
    std::optional<StorageLocation> common_input_storage;
    for (const auto& alternative : returned->alternatives) {
        if (alternative.certainty == GlobalDfgProofState::unknown || !alternative.value.function ||
            !alternative.value.graph_version || !alternative.value.value_id)
            return false;
        const auto callee = service.get_local_graph(*alternative.value.function, alternative.value.graph_version);
        if (!callee)
            return false;
        std::unordered_set<GlobalDfgId> visited;
        const auto input_storage = identity_return_input_storage(**callee, *alternative.value.value_id, visited);
        if (!input_storage || input_storage->size != pointer_width ||
            (common_input_storage && *common_input_storage != *input_storage))
            return false;
        common_input_storage = input_storage;
        const auto input = service.resolve_call_input(
            source.call_site, GlobalDfgLocation{*input_storage, false, {}}, base_policy);
        if (!input || input->has_unresolved_remainder || input->alternatives.empty())
            return false;
        for (const auto& argument : input->alternatives)
            if (argument.certainty == GlobalDfgProofState::unknown ||
                argument.value.kind == GlobalDfgValueKind::unknown ||
                argument.value.function != std::optional<FunctionKey>{caller_graph.function})
                return false;
    }
    return true;
}

/// Interprets a width-tagged Low P-code constant as a signed byte displacement.
/// @param value SSA constant whose width defines its signed interpretation.
/// @return Sign-extended displacement or no value for unsupported widths and nonconstants.
[[nodiscard]] std::optional<std::int64_t> signed_constant(const GlobalDfgValue& value) {
    if (value.kind != GlobalDfgValueKind::constant || !value.constant_value || !value.storage ||
        value.storage->size == 0U || value.storage->size > sizeof(std::uint64_t))
        return std::nullopt;
    const auto bit_width = value.storage->size * 8U;
    auto bits = *value.constant_value;
    if (bit_width < 64U) {
        const auto mask = (std::uint64_t{1U} << bit_width) - 1U;
        bits &= mask;
        if ((bits & (std::uint64_t{1U} << (bit_width - 1U))) != 0U)
            bits |= ~mask;
    }
    return std::bit_cast<std::int64_t>(bits);
}

/// Adds two signed field displacements without wrapping their object-relative coordinate.
/// @param left Existing object-relative byte displacement.
/// @param right Constant displacement contributed by one address operation.
/// @return Exact signed sum or no value when overflow would make the field ambiguous.
[[nodiscard]] std::optional<std::int64_t> checked_add(std::int64_t left, std::int64_t right) {
    if ((right > 0 && left > std::numeric_limits<std::int64_t>::max() - right) ||
        (right < 0 && left < std::numeric_limits<std::int64_t>::min() - right))
        return std::nullopt;
    return left + right;
}

/// Stores the candidate-relative result of a bounded Low P-code address walk.
struct AddressExpression final {
    /// Candidate object root was reached through an exact SSA data dependency.
    bool rooted{};
    /// Constant displacement within the current object or array field.
    std::int64_t offset{};
    /// Pointer field offsets followed after the candidate root.
    std::vector<std::int64_t> pointer_chain;
    /// True when the final address adds a scaled runtime index.
    bool indexed{};
    /// Machine storage supplying the dynamic array index, if it can be named exactly.
    std::optional<StorageLocation> index_storage;
    /// Constant byte stride multiplied by the dynamic index, when available.
    std::optional<std::uint32_t> stride_bytes;
};

/// Resolves a multiplication of one runtime value by a positive constant into an array index and byte stride.
/// @param graph Immutable graph owning the multiply result.
/// @param value_id SSA result expected to be an INT_MULT operation output.
/// @return Index storage and stride when exactly represented; otherwise no result.
[[nodiscard]] std::optional<std::pair<StorageLocation, std::uint32_t>> scaled_index(
    const GlobalDfgLocalGraph& graph, GlobalDfgId value_id) {
    const auto value = find_value(graph, value_id);
    if (value == graph.values.end() || !value->defining_operation)
        return std::nullopt;
    const auto operation = find_operation(graph, *value->defining_operation);
    if (operation == graph.operations.end() || operation->low_pcode.opcode != PcodeOpcode::int_mult ||
        operation->inputs.size() != 2U)
        return std::nullopt;
    const auto left = find_value(graph, operation->inputs[0]);
    const auto right = find_value(graph, operation->inputs[1]);
    if (left == graph.values.end() || right == graph.values.end())
        return std::nullopt;
    const GlobalDfgValue* index = nullptr;
    std::optional<std::int64_t> factor = signed_constant(*right);
    if (factor && left->storage)
        index = &*left;
    else {
        factor = signed_constant(*left);
        if (factor && right->storage)
            index = &*right;
    }
    if (!index || !factor || *factor <= 0 ||
        static_cast<std::uint64_t>(*factor) > std::numeric_limits<std::uint32_t>::max())
        return std::nullopt;
    return std::pair{*index->storage, static_cast<std::uint32_t>(*factor)};
}

/// Determines whether a value's dependency tree reaches one exact candidate pointer.
/// @param graph Immutable graph containing every local value and definition.
/// @param value_id Value whose dependency tree is inspected.
/// @param candidate Exact machine storage slice used as the receiver root.
/// @param visited Value identities already visited on this dependency path.
/// @param depth Current recursive dependency depth.
/// @return True when a supported dependency reaches the candidate, false otherwise.
[[nodiscard]] bool depends_on_candidate(const GlobalDfgLocalGraph& graph, GlobalDfgId value_id,
                                        const StorageLocation& candidate,
                                        std::unordered_set<GlobalDfgId>& visited, std::size_t depth) {
    if (depth > 64U || !visited.insert(value_id).second)
        return false;
    const auto value = find_value(graph, value_id);
    if (value == graph.values.end())
        return false;
    if (value->storage && *value->storage == candidate)
        return true;
    if (value->defining_operation) {
        const auto definition = find_operation(graph, *value->defining_operation);
        if (definition != graph.operations.end()) {
            for (const auto input : definition->inputs) {
                auto branch_visited = visited;
                if (depends_on_candidate(graph, input, candidate, branch_visited, depth + 1U))
                    return true;
            }
            if (definition->low_pcode.opcode == PcodeOpcode::load) {
                const auto access = std::ranges::find(graph.memory_accesses, definition->id,
                                                      &GlobalDfgMemoryAccess::operation);
                if (access != graph.memory_accesses.end() && access->address_value) {
                    auto branch_visited = visited;
                    return depends_on_candidate(graph, *access->address_value, candidate, branch_visited,
                                                depth + 1U);
                }
            }
        }
    }
    return false;
}

/// Follows a computed address through copies, constant additions, scaled indexes, and pointer-valued loads.
/// @param graph Immutable graph containing every referenced SSA definition.
/// @param value_id SSA value currently interpreted as an address or object pointer.
/// @param candidate Exact storage slice that terminates this object-root search.
/// @param maximum_pointer_depth Configured upper bound for pointer LOAD links.
/// @param visited Value identities already explored on this path, used to stop cyclic definitions.
/// @param depth Current address-expression recursion depth.
/// @return Candidate-relative address expression or no value when the expression is unsupported or bounded.
[[nodiscard]] std::optional<AddressExpression> resolve_address(
    const GlobalDfgLocalGraph& graph, GlobalDfgId value_id, const StorageLocation& candidate,
    std::size_t maximum_pointer_depth, std::unordered_set<GlobalDfgId>& visited, std::size_t depth) {
    if (depth > 64U || !visited.insert(value_id).second)
        return std::nullopt;
    const auto value = find_value(graph, value_id);
    if (value == graph.values.end())
        return std::nullopt;
    // A pointer loaded from an ABI stack slot can be the chosen root even though it has a local LOAD definition.
    if (value->storage && *value->storage == candidate &&
        (!value->defining_operation ||
         (candidate.space.name() == "unique" && value->kind == GlobalDfgValueKind::operation_output)))
        return AddressExpression{true};
    if (value->kind == GlobalDfgValueKind::constant) {
        const auto constant = signed_constant(*value);
        if (constant)
            return AddressExpression{false, *constant};
        return std::nullopt;
    }
    if (!value->defining_operation)
        return std::nullopt;
    const auto definition = find_operation(graph, *value->defining_operation);
    if (definition == graph.operations.end())
        return std::nullopt;
    if (definition->low_pcode.opcode == PcodeOpcode::copy && definition->inputs.size() == 1U) {
        auto branch_visited = visited;
        return resolve_address(graph, definition->inputs.front(), candidate, maximum_pointer_depth,
                               branch_visited, depth + 1U);
    }

    if ((definition->low_pcode.opcode == PcodeOpcode::int_add ||
         definition->low_pcode.opcode == PcodeOpcode::int_sub) && definition->inputs.size() == 2U) {
        const auto left = find_value(graph, definition->inputs[0]);
        const auto right = find_value(graph, definition->inputs[1]);
        if (left == graph.values.end() || right == graph.values.end())
            return std::nullopt;
        const auto left_offset = signed_constant(*left);
        const auto right_offset = signed_constant(*right);
        const bool subtract = definition->low_pcode.opcode == PcodeOpcode::int_sub;
        if (right_offset) {
            auto branch_visited = visited;
            auto base = resolve_address(graph, definition->inputs[0], candidate, maximum_pointer_depth,
                                        branch_visited, depth + 1U);
            if (base && base->rooted) {
                if (subtract && *right_offset == std::numeric_limits<std::int64_t>::min())
                    return std::nullopt;
                const auto combined = checked_add(base->offset, subtract ? -*right_offset : *right_offset);
                if (!combined)
                    return std::nullopt;
                base->offset = *combined;
                return base;
            }
        }
        if (!subtract && left_offset) {
            auto branch_visited = visited;
            auto base = resolve_address(graph, definition->inputs[1], candidate, maximum_pointer_depth,
                                        branch_visited, depth + 1U);
            if (base && base->rooted) {
                const auto combined = checked_add(base->offset, *left_offset);
                if (!combined)
                    return std::nullopt;
                base->offset = *combined;
                return base;
            }
        }
        if (!subtract) {
            for (const auto [base_ordinal, scaled_ordinal] :
                 std::array<std::pair<std::size_t, std::size_t>, 2>{{{0U, 1U}, {1U, 0U}}}) {
                auto branch_visited = visited;
                auto base = resolve_address(graph, definition->inputs[base_ordinal], candidate,
                                            maximum_pointer_depth, branch_visited, depth + 1U);
                const auto scale = scaled_index(graph, definition->inputs[scaled_ordinal]);
                if (!base || !base->rooted || !scale)
                    continue;
                base->indexed = true;
                base->index_storage = scale->first;
                base->stride_bytes = scale->second;
                return base;
            }
        }
        return std::nullopt;
    }

    if (definition->low_pcode.opcode == PcodeOpcode::load) {
        if (maximum_pointer_depth == 0U)
            return std::nullopt;
        const auto parent_access = std::ranges::find(graph.memory_accesses, definition->id,
                                                     &GlobalDfgMemoryAccess::operation);
        if (parent_access == graph.memory_accesses.end() || !parent_access->address_value)
            return std::nullopt;
        auto branch_visited = visited;
        auto parent = resolve_address(graph, *parent_access->address_value, candidate, maximum_pointer_depth - 1U,
                                      branch_visited, depth + 1U);
        if (!parent || !parent->rooted || parent->indexed)
            return std::nullopt;
        parent->pointer_chain.push_back(parent->offset);
        if (parent->pointer_chain.size() > maximum_pointer_depth)
            return std::nullopt;
        parent->offset = 0;
        return parent;
    }
    return std::nullopt;
}

/// Produces a stable field-shape key that ignores source names and function order.
/// @param fields Candidate nested-layout field map ordered by offset, width, and array stride.
/// @return Stable structural signature used to compare nested target observations.
[[nodiscard]] std::string nested_shape_key(
    const std::map<std::tuple<std::int64_t, std::uint32_t, bool, std::optional<std::uint32_t>>,
                   GlobalDfgRecoveredField>& fields) {
    std::string key;
    for (const auto& [range, field] : fields) {
        static_cast<void>(field);
        const auto& [offset, width, indexed, stride] = range;
        key += std::to_string(offset) + ":" + std::to_string(width) + ":" + (indexed ? "a" : "s") + ":";
        key += stride ? std::to_string(*stride) : "-";
        key.push_back(';');
    }
    return key;
}

/// Adds one bounded reason code only once to a recovery result.
/// @param result Accumulator whose partial status must remain explicit.
/// @param reason Stable low-cardinality reason identifying an unresolved or truncated stage.
void add_incomplete_reason(GlobalDfgClassRecoveryResult& result, std::string reason) {
    result.incomplete = true;
    if (std::ranges::find(result.incomplete_reasons, reason) == result.incomplete_reasons.end())
        result.incomplete_reasons.push_back(std::move(reason));
}

/// Records a partial packed-field pass without changing the completeness of byte-layout recovery.
/// @param result Mutable recovery result whose value-flow boundary is being described.
/// @param reason Stable value-flow or query-budget reason code.
/// @return No value; the reason is retained once and the packed-field status becomes partial.
void add_bit_field_incomplete_reason(GlobalDfgClassRecoveryResult& result, std::string reason) {
    result.bit_field_analysis_incomplete = true;
    if (std::ranges::find(result.bit_field_incomplete_reasons, reason) ==
        result.bit_field_incomplete_reasons.end())
        result.bit_field_incomplete_reasons.push_back(std::move(reason));
}

/// Groups retained evidence rows by byte range while preserving read/write and variant counts.
/// @param evidence Access observations belonging to one candidate layout.
/// @return Deterministically ordered aggregate field ranges.
[[nodiscard]] std::map<std::tuple<std::int64_t, std::uint32_t, bool, std::optional<std::uint32_t>>,
                        GlobalDfgRecoveredField>
aggregate_fields(std::span<const GlobalDfgClassFieldEvidence> evidence) {
    std::map<std::tuple<std::int64_t, std::uint32_t, bool, std::optional<std::uint32_t>>,
             GlobalDfgRecoveredField> fields;
    for (const auto& observation : evidence) {
        const auto key = std::tuple{observation.field_offset, observation.access_width_bytes,
                                    observation.indexed_array_access,
                                    observation.array_element_stride_bytes};
        auto& field = fields[key];
        field.offset = observation.field_offset;
        field.width_bytes = observation.access_width_bytes;
        field.indexed_array = observation.indexed_array_access;
        field.array_element_stride_bytes = observation.array_element_stride_bytes;
        ++field.evidence_count;
        if (observation.is_write)
            ++field.write_count;
        else
            ++field.read_count;
        field.discriminator_values.insert(field.discriminator_values.end(),
                                          observation.discriminator_values.begin(),
                                          observation.discriminator_values.end());
    }
    for (auto& [key, field] : fields) {
        static_cast<void>(key);
        std::ranges::sort(field.discriminator_values);
        const auto unique_end = std::ranges::unique(field.discriminator_values).begin();
        field.discriminator_values.erase(unique_end, field.discriminator_values.end());
    }
    return fields;
}

/// Describes one terminal logical value and the exact bits it selects from a packed memory container.
struct PackedBitSelection final {
    /// SSA value whose downstream exact consumers no longer perform another range-only transformation.
    GlobalDfgId selected_value{};
    /// Bit interval in the original LOAD result, not in an intermediate shifted or masked value.
    GlobalDfgBitRange bit_range;
    /// Exact transitions along the selected path, retaining operation witnesses for reports and audits.
    std::vector<GlobalDfgValueFlowTransition> route;
};

/// Returns whether a semantic edge proves a payload range map suitable for layout inference.
/// @param transition Candidate Global DFG transition returned by transparent value-flow traversal.
/// @param graph Immutable graph whose local values define this packed-memory query.
/// @return True only for local payload transitions with exact supported bit mapping and value endpoints.
[[nodiscard]] bool is_exact_local_payload_transition(const GlobalDfgValueFlowTransition& transition,
                                                     const GlobalDfgLocalGraph& graph) {
    if (!transition.source || transition.source->is_operation ||
        transition.source->function != graph.function ||
        transition.source->graph_version != graph.graph_version ||
        transition.destination.function != graph.function ||
        transition.destination.graph_version != graph.graph_version ||
        transition.role != GlobalDfgValueFlowRole::payload ||
        transition.precision != GlobalDfgValueFlowPrecision::exact_mapping)
        return false;
    // Computed support and unknown semantics can describe influence, but they do not prove a field bit position.
    return transition.semantics == GlobalDfgValueFlowSemantics::exact_identity ||
           transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition ||
           transition.semantics == GlobalDfgValueFlowSemantics::inversion;
}

/// Adds a bit interval while coalescing duplicates and overlap without changing half-open coordinates.
/// @param ranges Existing normalized value-bit intervals.
/// @param added New nonempty interval to insert.
/// @return No value; ranges remain sorted and disjoint after insertion.
void merge_bit_range(std::vector<GlobalDfgBitRange>& ranges, GlobalDfgBitRange added) {
    if (added.begin_bit >= added.end_bit)
        return;
    ranges.push_back(added);
    std::ranges::sort(ranges, [](const auto& left, const auto& right) {
        return std::tie(left.begin_bit, left.end_bit) < std::tie(right.begin_bit, right.end_bit);
    });
    std::vector<GlobalDfgBitRange> merged;
    merged.reserve(ranges.size());
    for (const auto& range : ranges) {
        if (!merged.empty() && range.begin_bit <= merged.back().end_bit)
            merged.back().end_bit = std::max(merged.back().end_bit, range.end_bit);
        else
            merged.push_back(range);
    }
    ranges = std::move(merged);
}

/// Maps demanded destination intervals backward through one exact piecewise bit-range transition.
/// @param transition Exact semantic relation being traversed toward its source.
/// @param demanded Destination intervals currently known to contribute to a selected value.
/// @return Source intervals whose bits map one-to-one to the demanded destination bits.
[[nodiscard]] std::vector<GlobalDfgBitRange> map_exact_ranges_backward(
    const GlobalDfgValueFlowTransition& transition, std::span<const GlobalDfgBitRange> demanded) {
    std::vector<GlobalDfgBitRange> mapped;
    if (transition.source_ranges.empty() ||
        transition.source_ranges.size() != transition.destination_ranges.size())
        return mapped;
    for (std::size_t mapping_index = 0U; mapping_index < transition.source_ranges.size(); ++mapping_index) {
        const auto& source = transition.source_ranges[mapping_index];
        const auto& destination = transition.destination_ranges[mapping_index];
        const auto source_width = source.end_bit - source.begin_bit;
        const auto destination_width = destination.end_bit - destination.begin_bit;
        // Repetition and widening require different semantics and must not be flattened into a field offset.
        if (source_width != destination_width)
            continue;
        for (const auto& selected : demanded) {
            const auto begin = std::max(selected.begin_bit, destination.begin_bit);
            const auto end = std::min(selected.end_bit, destination.end_bit);
            if (begin >= end)
                continue;
            const auto source_begin = source.begin_bit + (begin - destination.begin_bit);
            merge_bit_range(mapped, GlobalDfgBitRange{source_begin, source_begin + (end - begin)});
        }
    }
    return mapped;
}

/// Finds terminal exact bit selections that originate in one fixed-width memory LOAD result.
/// @param graph Immutable local graph that owns every returned transition endpoint.
/// @param container_value SSA value produced by the packed storage LOAD.
/// @param flow Complete or partial forward value-flow result rooted at the container value.
/// @return Exact bit selections at the outer edge of extraction/composition paths; computed paths are excluded.
[[nodiscard]] std::vector<PackedBitSelection> find_terminal_packed_bit_selections(
    const GlobalDfgLocalGraph& graph, GlobalDfgId container_value,
    const GlobalDfgValueFlowResult& flow) {
    using LocalNodeKey = std::pair<GlobalDfgId, bool>;
    const auto node_key = [](const GlobalDfgNodeRef& node) -> LocalNodeKey {
        return {node.id, node.is_operation};
    };
    std::vector<std::size_t> exact_transition_indices;
    std::map<LocalNodeKey, std::vector<std::size_t>> incoming;
    std::set<LocalNodeKey> exact_consumers;
    std::unordered_set<GlobalDfgId> stored_container_values;
    for (const auto& access : graph.memory_accesses)
        if (access.is_write && access.content_value && access.size_bytes > 0U)
            stored_container_values.insert(*access.content_value);
    for (std::size_t index = 0U; index < flow.transitions.size(); ++index) {
        const auto& transition = flow.transitions[index];
        if (!is_exact_local_payload_transition(transition, graph))
            continue;
        exact_transition_indices.push_back(index);
        incoming[node_key(transition.destination)].push_back(index);
        exact_consumers.insert(node_key(*transition.source));
    }

    std::vector<PackedBitSelection> selections;
    std::unordered_set<GlobalDfgId> inspected_terminal_values;
    for (const auto& node : flow.nodes) {
        const auto terminal_id = node.id;
        if (node.is_operation || node.function != graph.function ||
            node.graph_version != graph.graph_version || !inspected_terminal_values.insert(terminal_id).second)
            continue;
        if (terminal_id == container_value || exact_consumers.contains(node_key(node)) ||
            stored_container_values.contains(terminal_id))
            continue;
        const auto terminal_value = find_value(graph, terminal_id);
        const auto terminal_edges = incoming.find(node_key(node));
        if (terminal_value == graph.values.end() || !terminal_value->storage ||
            terminal_edges == incoming.end())
            continue;

        std::vector<GlobalDfgBitRange> initial_demand;
        for (const auto edge_index : terminal_edges->second)
            for (const auto& range : flow.transitions[edge_index].destination_ranges)
                merge_bit_range(initial_demand, range);
        if (initial_demand.empty())
            continue;

        struct PendingRange final {
            /// Local SSA value whose demanded bits are propagated toward the memory container.
            GlobalDfgId value{};
            /// Node kind keeps an operation identity distinct from an SSA value with the same numeric ID.
            bool is_operation{};
            /// Demanded half-open bits in that value's local coordinates.
            GlobalDfgBitRange range;
        };
        std::deque<PendingRange> pending;
        for (const auto& range : initial_demand)
            pending.push_back(PendingRange{terminal_id, false, range});
        std::set<std::tuple<GlobalDfgId, bool, std::uint32_t, std::uint32_t>> visited;
        std::vector<GlobalDfgBitRange> container_ranges;
        std::vector<std::size_t> route_indices;
        while (!pending.empty()) {
            const auto current = pending.front();
            pending.pop_front();
            if (!visited.emplace(current.value, current.is_operation, current.range.begin_bit,
                                 current.range.end_bit).second)
                continue;
            const auto parents = incoming.find(LocalNodeKey{current.value, current.is_operation});
            if (parents == incoming.end())
                continue;
            const std::array<GlobalDfgBitRange, 1U> demanded{current.range};
            for (const auto edge_index : parents->second) {
                const auto& transition = flow.transitions[edge_index];
                const auto mapped = map_exact_ranges_backward(transition, demanded);
                if (mapped.empty())
                    continue;
                route_indices.push_back(edge_index);
                const auto source_key = node_key(*transition.source);
                if (source_key == LocalNodeKey{container_value, false}) {
                    for (const auto& range : mapped)
                        merge_bit_range(container_ranges, range);
                    continue;
                }
                for (const auto& range : mapped)
                    pending.push_back(PendingRange{transition.source->id, transition.source->is_operation, range});
            }
        }

        const auto container = find_value(graph, container_value);
        if (container == graph.values.end() || !container->storage ||
            container->storage->size > std::numeric_limits<std::uint32_t>::max() / 8U)
            continue;
        const auto container_width = container->storage->size * 8U;
        for (const auto& range : container_ranges) {
            // A full-width copy describes the container, not a packed logical member within that container.
            if (range.begin_bit >= range.end_bit || range.end_bit > container_width ||
                (range.begin_bit == 0U && range.end_bit == container_width))
                continue;
            std::vector<GlobalDfgValueFlowTransition> route;
            for (const auto edge_index : exact_transition_indices)
                if (std::ranges::find(route_indices, edge_index) != route_indices.end())
                    route.push_back(flow.transitions[edge_index]);
            selections.push_back(PackedBitSelection{terminal_id, range, std::move(route)});
        }
    }
    std::ranges::sort(selections, [](const auto& left, const auto& right) {
        return std::tie(left.bit_range.begin_bit, left.bit_range.end_bit, left.selected_value) <
               std::tie(right.bit_range.begin_bit, right.bit_range.end_bit, right.selected_value);
    });
    selections.erase(std::unique(selections.begin(), selections.end(), [](const auto& left, const auto& right) {
                         return left.bit_range == right.bit_range;
                     }), selections.end());
    return selections;
}

/// Aggregates exact packed-field observations by containing byte range and logical bit interval.
/// @param evidence Machine observations from one recovered candidate layout.
/// @return Stable map keyed by physical offset/width and logical half-open bit range.
[[nodiscard]] std::map<std::tuple<std::int64_t, std::uint32_t, std::uint32_t, std::uint32_t>,
                        GlobalDfgRecoveredBitField>
aggregate_bit_fields(std::span<const GlobalDfgClassBitFieldEvidence> evidence) {
    std::map<std::tuple<std::int64_t, std::uint32_t, std::uint32_t, std::uint32_t>, GlobalDfgRecoveredBitField> fields;
    for (const auto& observation : evidence) {
        const auto key = std::tuple{observation.field_offset, observation.storage_width_bytes,
                                    observation.bit_range.begin_bit, observation.bit_range.end_bit};
        auto& field = fields[key];
        field.offset = observation.field_offset;
        field.storage_width_bytes = observation.storage_width_bytes;
        field.bit_range = observation.bit_range;
        ++field.evidence_count;
        if (observation.is_write)
            ++field.write_count;
        else
            ++field.read_count;
        field.discriminator_values.insert(field.discriminator_values.end(), observation.discriminator_values.begin(),
                                          observation.discriminator_values.end());
    }
    for (auto& [key, field] : fields) {
        static_cast<void>(key);
        std::ranges::sort(field.discriminator_values);
        const auto unique_end = std::ranges::unique(field.discriminator_values).begin();
        field.discriminator_values.erase(unique_end, field.discriminator_values.end());
    }
    return fields;
}

} // namespace recode::services::global_dfg::simple_class_recovery::detail

export namespace recode::services::global_dfg::simple_class_recovery {

/// Recovers generic class-like layouts from bounded Global DFG memory and call-context evidence.
/// It also consumes exact Transparent bit-range value-flow paths to infer logical packed fields without decoding
/// P-code opcodes itself. The referenced graph service must outlive this analyzer; its public query contract is the
/// only graph dependency.
class GlobalDfgClassRecoveryAnalyzer final {
public:
    /// Binds this analyzer to one project-local Global DFG service.
    /// @param service Service owning immutable local graphs and coherent call-target query operations.
    explicit GlobalDfgClassRecoveryAnalyzer(
        const recode::core::contracts::IGlobalDataFlowService& service) noexcept : service_(&service) {}

    /// Collects pointer-based access and transparent packed-bit evidence, applies constructor tags, and aggregates layouts.
    /// @param candidates Candidate receiver roots and opaque family grouping keys supplied by the caller.
    /// @param policy Explicit candidate, evidence, value-flow query, pointer-depth, and nested query budgets.
    /// @return Machine-derived recovered layouts, raw evidence, and any bounded incompleteness.
    /// @errors Returns invalid_argument for malformed candidates/budgets and the originating graph diagnostic when a
    /// requested graph cannot be loaded.
    [[nodiscard]] recode::core::Result<GlobalDfgClassRecoveryResult> recover(
        std::span<const GlobalDfgClassRecoveryCandidate> candidates,
        GlobalDfgClassRecoveryPolicy policy = {}) const {
        using namespace recode::core;
        using namespace recode::core::contracts;
        using namespace recode::services::global_dfg::simple_class_recovery;
        namespace telemetry = recode::observability::telemetry;
        using detail::add_incomplete_reason;
        using detail::add_bit_field_incomplete_reason;
        using detail::aggregate_bit_fields;
        using detail::aggregate_fields;
        using detail::depends_on_candidate;
        using detail::direct_call_forwards_bound_pointer_input;
        using detail::direct_call_source_for_value;
        using detail::find_terminal_packed_bit_selections;
        using detail::find_operation;
        using detail::find_value;
        using detail::resolve_address;

        telemetry::Span span{"global_dfg.class_recovery.run", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        GlobalDfgClassRecoveryResult result;
        if (candidates.empty() || candidates.size() > policy.maximum_candidates ||
            policy.maximum_candidates == 0U || policy.maximum_evidence == 0U ||
            policy.maximum_pointer_depth == 0U || policy.maximum_value_flow_queries == 0U) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Class recovery request has invalid candidates or work limits",
                                           "Supply one or more bounded candidate graphs and positive evidence limits.");
            span.fail(error, "request_validation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "class_recovery_request",
                                      error);
            return std::unexpected(error);
        }

        std::map<std::string, std::vector<GlobalDfgClassFieldEvidence>> evidence_by_family;
        std::map<std::string, std::vector<GlobalDfgClassBitFieldEvidence>> bit_field_evidence_by_family;
        using NestedLayoutKey = std::pair<std::string, std::vector<std::int64_t>>;
        std::map<NestedLayoutKey, std::vector<GlobalDfgClassFieldEvidence>> evidence_by_nested_layout;
        std::map<NestedLayoutKey, std::vector<GlobalDfgClassBitFieldEvidence>> bit_field_evidence_by_nested_layout;
        using FamilyOffsetKey = std::pair<std::string, std::int64_t>;
        std::map<FamilyOffsetKey, std::set<std::uint64_t>> constructor_targets_by_pointer_field;
        std::map<FamilyOffsetKey, std::set<std::uint64_t>> self_pointer_tags_by_field;
        std::set<FamilyOffsetKey> untagged_self_pointer_fields;
        std::set<FamilyOffsetKey> fields_with_nonself_pointer_stores;
        std::map<std::string, std::set<std::uint64_t>> discriminator_values_by_family;
        std::map<std::string, std::set<std::int64_t>> discriminator_offsets_by_family;
        std::uint64_t expected_target_snapshot = 0U;
        bool have_target_snapshot = false;
        std::size_t scanned_accesses = 0U;
        std::size_t value_flow_queries = 0U;

        /// Retains one coherent graph/query revision so family discriminator facts are known before any field scan.
        struct CandidateFacts final {
            /// Immutable local graph retained for field collection after the discriminator prepass.
            std::shared_ptr<const GlobalDfgLocalGraph> graph;
            /// Cached caller/local discriminator proof used by field classification.
            GlobalDfgDiscriminatorEvidenceResult discriminator;
        };
        std::vector<CandidateFacts> candidate_facts;
        candidate_facts.reserve(candidates.size());
        std::size_t candidate_ordinal = 0U;
        for (const auto& candidate : candidates) {
            telemetry::Span candidate_span{"global_dfg.class_recovery.candidate",
                                           telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "global_dfg"};
            candidate_span.attribute("recode.global_dfg.recovery.candidate_ordinal",
                                     static_cast<std::int64_t>(candidate_ordinal++));
            if (candidate.family_id.empty() || candidate.end_field_offset <= candidate.first_field_offset ||
                candidate.base_storage.size == 0U) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Class recovery candidate is malformed",
                                               "Use a nonempty family key, a nonempty storage slice, and an increasing field range.");
                span.fail(error, "candidate_validation");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "class_recovery_candidate",
                                          error);
                candidate_span.fail(error, "candidate_validation");
                return std::unexpected(error);
            }
            const auto loaded = service_->get_local_graph(candidate.function, candidate.graph_version);
            if (!loaded) {
                span.fail(loaded.error(), "candidate_graph_lookup");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                          "class_recovery_candidate_graph", loaded.error());
                candidate_span.fail(loaded.error(), "candidate_graph_lookup");
                return std::unexpected(loaded.error());
            }
            const auto& graph = **loaded;
            candidate_span.attribute("recode.global_dfg.graph_version",
                                     static_cast<std::int64_t>(graph.graph_version));
            candidate_span.attribute("recode.global_dfg.recovery.local_access_count",
                                     static_cast<std::int64_t>(graph.memory_accesses.size()));
            auto query_policy = policy.query;
            query_policy.expected_graph_version = graph.graph_version;
            if (have_target_snapshot)
                query_policy.expected_target_snapshot_version = expected_target_snapshot;
            GlobalDfgObjectFamilyCandidate object_candidate{
                candidate.function, candidate.base_storage, candidate.first_field_offset,
                candidate.end_field_offset, graph.graph_version};
            auto discriminator = service_->analyze_discriminator(object_candidate, query_policy);
            if (!have_target_snapshot) {
                expected_target_snapshot = discriminator.target_snapshot_version;
                have_target_snapshot = true;
            } else if (expected_target_snapshot != discriminator.target_snapshot_version) {
                add_incomplete_reason(result, "target_snapshot_changed");
            }
            result.target_snapshot_version = discriminator.target_snapshot_version;
            if (discriminator.incomplete)
                add_incomplete_reason(result, discriminator.incomplete_reason.empty()
                                                  ? "discriminator_evidence_incomplete"
                                                  : discriminator.incomplete_reason);
            candidate_span.attribute("recode.global_dfg.recovery.discriminator_evidence_count",
                                     static_cast<std::int64_t>(discriminator.evidence.size()));
            candidate_span.attribute("recode.global_dfg.recovery.context_incomplete",
                                     discriminator.incomplete);
            candidate_span.result(discriminator.incomplete ? "partial" : "ok");
            result.visited_states += discriminator.evidence.size();
            for (const auto& observation : discriminator.evidence) {
                if (!observation.same_object_proven)
                    continue;
                if (observation.discriminator_value)
                    discriminator_values_by_family[candidate.family_id].insert(*observation.discriminator_value);
                if (observation.discriminator_offset)
                    discriminator_offsets_by_family[candidate.family_id].insert(*observation.discriminator_offset);
            }
            candidate_facts.push_back(CandidateFacts{*loaded, std::move(discriminator)});
        }

        // Precollecting discriminator facts makes constructor field classification independent of candidate order.
        std::size_t field_candidate_ordinal = 0U;
        for (std::size_t candidate_index = 0U; candidate_index < candidates.size(); ++candidate_index) {
            const auto& candidate = candidates[candidate_index];
            const auto& graph = *candidate_facts[candidate_index].graph;
            const auto& discriminator = candidate_facts[candidate_index].discriminator;
            telemetry::Span field_span{"global_dfg.class_recovery.field_candidate",
                                       telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "global_dfg"};
            field_span.attribute("recode.global_dfg.recovery.candidate_ordinal",
                                 static_cast<std::int64_t>(field_candidate_ordinal++));
            field_span.attribute("recode.global_dfg.graph_version",
                                 static_cast<std::int64_t>(graph.graph_version));
            field_span.attribute("recode.global_dfg.recovery.local_access_count",
                                 static_cast<std::int64_t>(graph.memory_accesses.size()));
            const auto evidence_count_before_candidate = result.evidence.size();
            std::map<GlobalDfgId, std::vector<GlobalDfgDiscriminatorEvidence>> discriminator_by_access;
            for (const auto& observation : discriminator.evidence) {
                discriminator_by_access[observation.field_access].push_back(observation);
                if (observation.same_object_proven && observation.discriminator_value)
                    discriminator_values_by_family[candidate.family_id].insert(*observation.discriminator_value);
                if (observation.same_object_proven && observation.discriminator_offset)
                    discriminator_offsets_by_family[candidate.family_id].insert(*observation.discriminator_offset);
            }
            std::optional<std::uint64_t> active_local_discriminator;
            std::optional<GlobalDfgNodeRef> active_discriminator_store;
            std::optional<GlobalDfgId> active_discriminator_block;
            std::size_t operation_scan_index = 0U;
            const auto family_tags = discriminator_values_by_family.find(candidate.family_id);
            const auto family_offsets = discriminator_offsets_by_family.find(candidate.family_id);
            const bool has_exact_family_discriminator =
                family_tags != discriminator_values_by_family.end() && !family_tags->second.empty() &&
                family_offsets != discriminator_offsets_by_family.end() && family_offsets->second.size() == 1U;
            const auto discriminator_offset = has_exact_family_discriminator
                                                  ? std::optional<std::int64_t>{*family_offsets->second.begin()}
                                                  : std::nullopt;
            for (const auto& access : graph.memory_accesses) {
                if (scanned_accesses >= policy.maximum_evidence ||
                    result.evidence.size() >= policy.maximum_evidence) {
                    add_incomplete_reason(result, "class_recovery_evidence_budget");
                    break;
                }
                ++scanned_accesses;
                ++result.visited_states;
                while (operation_scan_index < graph.operations.size() &&
                       graph.operations[operation_scan_index].id != access.operation) {
                    const auto& skipped_operation = graph.operations[operation_scan_index++];
                    // A tag store is only propagated inside one basic block; a different block may be conditional.
                    if (active_discriminator_block &&
                        *active_discriminator_block != skipped_operation.parent_block) {
                        active_local_discriminator.reset();
                        active_discriminator_store.reset();
                    }
                    active_discriminator_block = skipped_operation.parent_block;
                    // Calls can mutate the object through aliases, so only a later explicit tag store restores proof.
                    if (skipped_operation.low_pcode.opcode == PcodeOpcode::call) {
                        active_local_discriminator.reset();
                        active_discriminator_store.reset();
                    }
                }
                const auto operation = find_operation(graph, access.operation);
                if (operation == graph.operations.end() || !access.address_value || access.size_bytes == 0U)
                    continue;
                ++operation_scan_index;
                if (active_discriminator_block && *active_discriminator_block != operation->parent_block) {
                    active_local_discriminator.reset();
                    active_discriminator_store.reset();
                }
                active_discriminator_block = operation->parent_block;
                std::unordered_set<GlobalDfgId> visited;
                auto expression = resolve_address(graph, *access.address_value, candidate.base_storage,
                                                   policy.maximum_pointer_depth, visited, 0U);
                if ((!expression || !expression->rooted) && access.normalized_base &&
                    *access.normalized_base == candidate.base_storage && access.normalized_offset)
                    expression = detail::AddressExpression{true, *access.normalized_offset};
                if (!expression || !expression->rooted) {
                    std::unordered_set<GlobalDfgId> dependency_path;
                    if (depends_on_candidate(graph, *access.address_value, candidate.base_storage, dependency_path, 0U))
                        add_incomplete_reason(result, "unsupported_candidate_address_expression");
                    continue;
                }
                const auto field_offset = expression->offset;
                if (field_offset < candidate.first_field_offset || field_offset >= candidate.end_field_offset)
                    continue;
                const bool writes_discriminator = access.is_write && discriminator_offset &&
                                                  field_offset == *discriminator_offset &&
                                                  expression->pointer_chain.empty();
                // A new root-object tag write replaces previous facts before its own evidence is classified.
                if (writes_discriminator) {
                    active_local_discriminator.reset();
                    active_discriminator_store.reset();
                }
                GlobalDfgClassFieldEvidence evidence;
                evidence.family_id = candidate.family_id;
                evidence.function = graph.function;
                evidence.graph_version = graph.graph_version;
                evidence.memory_access = access.id;
                evidence.operation = access.operation;
                evidence.field_offset = field_offset;
                evidence.access_width_bytes = access.size_bytes;
                evidence.is_write = access.is_write;
                evidence.pointer_chain = std::move(expression->pointer_chain);
                evidence.indexed_array_access = expression->indexed;
                evidence.array_index_storage = expression->index_storage;
                evidence.array_element_stride_bytes = expression->stride_bytes;
                evidence.operation_reference = GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                                  access.operation, true};
                const auto guard = graph.operation_guards.find(access.operation);
                if (guard != graph.operation_guards.end())
                    evidence.local_guard = guard->second.expression;
                if (discriminator.incomplete)
                    evidence.context_incomplete = true;
                if (const auto found = discriminator_by_access.find(access.id);
                    found != discriminator_by_access.end()) {
                    for (const auto& tag : found->second) {
                        if (!tag.same_object_proven)
                            continue;
                        if (tag.discriminator_value)
                            evidence.discriminator_values.push_back(*tag.discriminator_value);
                        if (tag.discriminator_offset) {
                            if (!evidence.discriminator_offset)
                                evidence.discriminator_offset = tag.discriminator_offset;
                            else if (evidence.discriminator_offset != tag.discriminator_offset)
                                evidence.context_incomplete = true;
                        }
                        evidence.provenance.insert(evidence.provenance.end(), tag.provenance.begin(),
                                                   tag.provenance.end());
                    }
                    std::ranges::sort(evidence.discriminator_values);
                    const auto unique_end = std::ranges::unique(evidence.discriminator_values).begin();
                    evidence.discriminator_values.erase(unique_end, evidence.discriminator_values.end());
                }
                if (active_local_discriminator && discriminator_offset) {
                    evidence.discriminator_values.push_back(*active_local_discriminator);
                    evidence.discriminator_offset = discriminator_offset;
                    if (active_discriminator_store)
                        evidence.provenance.push_back(*active_discriminator_store);
                    std::ranges::sort(evidence.discriminator_values);
                    const auto unique_end = std::ranges::unique(evidence.discriminator_values).begin();
                    evidence.discriminator_values.erase(unique_end, evidence.discriminator_values.end());
                }
                if (evidence.context_incomplete)
                    add_incomplete_reason(result, "field_context_incomplete");

                // A common direct target proves code reuse, not pointee identity. Only a complete machine result that
                // forwards one bound ABI input unchanged can join partial nested layouts across object families.
                if (evidence.is_write && evidence.pointer_chain.empty() &&
                    access.size_bytes == candidate.base_storage.size) {
                    const FamilyOffsetKey key{candidate.family_id, field_offset};
                    bool proves_self_pointer = false;
                    if (access.content_value) {
                        std::unordered_set<GlobalDfgId> return_visited;
                        auto identity_policy = policy.query;
                        identity_policy.expected_graph_version = graph.graph_version;
                        if (have_target_snapshot)
                            identity_policy.expected_target_snapshot_version = expected_target_snapshot;
                        if (const auto source = direct_call_source_for_value(graph, *access.content_value,
                                                                             return_visited);
                            source && direct_call_forwards_bound_pointer_input(
                                          *service_, graph, *source, access.size_bytes, identity_policy))
                            constructor_targets_by_pointer_field[key].insert(source->target_entry);

                        // Only a stored address that resolves to this exact candidate root proves a self link.
                        std::unordered_set<GlobalDfgId> pointer_visited;
                        const auto stored_address = resolve_address(graph, *access.content_value,
                                                                    candidate.base_storage,
                                                                    policy.maximum_pointer_depth,
                                                                    pointer_visited, 0U);
                        proves_self_pointer = stored_address && stored_address->rooted &&
                                              stored_address->offset == 0 &&
                                              stored_address->pointer_chain.empty() &&
                                              !stored_address->indexed;
                        if (proves_self_pointer) {
                            if (evidence.discriminator_values.empty())
                                untagged_self_pointer_fields.insert(key);
                            else {
                                auto& tags = self_pointer_tags_by_field[key];
                                tags.insert(evidence.discriminator_values.begin(),
                                            evidence.discriminator_values.end());
                            }
                        }
                    }
                    // A non-self pointer-width value makes self assignments insufficient evidence that every
                    // dereference still names the candidate root. Keep those accesses nested and prevent the
                    // recovered pointer field from claiming an unsupported self-type target.
                    if (!proves_self_pointer)
                        fields_with_nonself_pointer_stores.insert(key);
                }
                if (!access.is_write && access.content_value) {
                    if (value_flow_queries >= policy.maximum_value_flow_queries) {
                        add_bit_field_incomplete_reason(result, "class_recovery_value_flow_budget");
                    } else {
                        const auto loaded_value = find_value(graph, *access.content_value);
                        if (loaded_value != graph.values.end() && loaded_value->storage &&
                            loaded_value->storage->size == access.size_bytes) {
                            telemetry::Span bit_range_span{"global_dfg.class_recovery.bit_range_query",
                                                           telemetry::current_operation_id(),
                                                           telemetry::SpanKind::internal, "global_dfg"};
                            bit_range_span.attribute("recode.global_dfg.graph_version",
                                                     static_cast<std::int64_t>(graph.graph_version));
                            bit_range_span.attribute("recode.global_dfg.recovery.container_width_bytes",
                                                     static_cast<std::int64_t>(access.size_bytes));
                            bit_range_span.attribute("recode.global_dfg.recovery.memory_access_id",
                                                     static_cast<std::int64_t>(access.id));
                            auto flow_policy = GlobalDfgValueFlowPolicy{};
                            flow_policy.query = policy.query;
                            flow_policy.query.expected_graph_version = graph.graph_version;
                            if (have_target_snapshot)
                                flow_policy.query.expected_target_snapshot_version = expected_target_snapshot;
                            const auto flow = service_->forward_value_flow(
                                GlobalDfgValueFlowOrigin{graph.function, *access.content_value,
                                                         graph.graph_version, {}},
                                flow_policy);
                            ++value_flow_queries;
                            result.value_flow_query_count = value_flow_queries;
                            result.value_flow_transition_count += flow.transitions.size();
                            result.visited_states += flow.visited_states;
                            bit_range_span.attribute("recode.global_dfg.value_flow.transition_count",
                                                     static_cast<std::int64_t>(flow.transitions.size()));
                            bit_range_span.attribute("recode.global_dfg.value_flow.visited_states",
                                                     static_cast<std::int64_t>(flow.visited_states));
                            bit_range_span.attribute("recode.global_dfg.value_flow.incomplete", flow.incomplete);
                            bit_range_span.attribute("recode.global_dfg.value_flow.incomplete_reason",
                                                     flow.incomplete_reason);
                            const auto selections = find_terminal_packed_bit_selections(
                                graph, *access.content_value, flow);
                            bit_range_span.attribute("recode.global_dfg.recovery.packed_field_count",
                                                     static_cast<std::int64_t>(selections.size()));
                            bit_range_span.result(flow.incomplete ? "partial" : "ok");
                            if (flow.incomplete) {
                                add_bit_field_incomplete_reason(result, "packed_value_flow_incomplete");
                                if (!flow.incomplete_reason.empty())
                                    add_bit_field_incomplete_reason(
                                        result, "packed_value_flow:" + flow.incomplete_reason);
                            }
                            for (const auto& selection : selections) {
                                GlobalDfgClassBitFieldEvidence bit_evidence;
                                bit_evidence.family_id = candidate.family_id;
                                bit_evidence.function = graph.function;
                                bit_evidence.graph_version = graph.graph_version;
                                bit_evidence.memory_access = access.id;
                                bit_evidence.container_value = *access.content_value;
                                bit_evidence.selected_value = selection.selected_value;
                                bit_evidence.field_offset = field_offset;
                                bit_evidence.storage_width_bytes = access.size_bytes;
                                bit_evidence.bit_range = selection.bit_range;
                                bit_evidence.pointer_chain = evidence.pointer_chain;
                                bit_evidence.discriminator_values = evidence.discriminator_values;
                                bit_evidence.value_flow_route = selection.route;
                                bit_field_evidence_by_family[candidate.family_id].push_back(bit_evidence);
                                result.bit_field_evidence.push_back(std::move(bit_evidence));
                            }
                            telemetry::log(telemetry::Severity::debug, "global_dfg",
                                           "Packed field ranges derived from transparent value flow",
                                           std::array{
                                               telemetry::Field{"recode.global_dfg.value_flow.transition_count",
                                                                static_cast<std::int64_t>(flow.transitions.size())},
                                               telemetry::Field{"recode.global_dfg.recovery.packed_field_count",
                                                                static_cast<std::int64_t>(selections.size())},
                                               telemetry::Field{"recode.global_dfg.value_flow.incomplete",
                                                                flow.incomplete}});
                        }
                    }
                }
                if (access.is_write && access.content_value) {
                    const auto content = find_value(graph, *access.content_value);
                    const auto previous_fields = bit_field_evidence_by_family.find(candidate.family_id);
                    if (content != graph.values.end() && content->storage &&
                        content->storage->size == access.size_bytes &&
                        previous_fields != bit_field_evidence_by_family.end()) {
                        std::vector<GlobalDfgBitRange> covered_ranges;
                        for (const auto& previous : previous_fields->second)
                            if (!previous.is_write && previous.function == graph.function &&
                                previous.graph_version == graph.graph_version &&
                                previous.field_offset == field_offset &&
                                previous.storage_width_bytes == access.size_bytes &&
                                previous.pointer_chain == evidence.pointer_chain &&
                                previous.discriminator_values == evidence.discriminator_values)
                                // Adjacent fields can share one container but remain separate logical members.
                                // Merge only duplicate observations here; joining touching ranges would erase
                                // the field boundary before the STORE coverage query is issued.
                                if (std::ranges::find(covered_ranges, previous.bit_range) == covered_ranges.end())
                                    covered_ranges.push_back(previous.bit_range);
                        std::ranges::sort(covered_ranges, {}, &GlobalDfgBitRange::begin_bit);
                        for (const auto range : covered_ranges) {
                            if (value_flow_queries >= policy.maximum_value_flow_queries) {
                                add_bit_field_incomplete_reason(result, "class_recovery_value_flow_budget");
                                break;
                            }
                            telemetry::Span write_flow_span{"global_dfg.class_recovery.bit_range_write_query",
                                                            telemetry::current_operation_id(),
                                                            telemetry::SpanKind::internal, "global_dfg"};
                            write_flow_span.attribute("recode.global_dfg.graph_version",
                                                      static_cast<std::int64_t>(graph.graph_version));
                            write_flow_span.attribute("recode.global_dfg.recovery.memory_access_id",
                                                      static_cast<std::int64_t>(access.id));
                            write_flow_span.attribute("recode.global_dfg.recovery.storage_width_bytes",
                                                      static_cast<std::int64_t>(access.size_bytes));
                            write_flow_span.attribute("recode.global_dfg.recovery.bit_range_begin",
                                                      static_cast<std::int64_t>(range.begin_bit));
                            write_flow_span.attribute("recode.global_dfg.recovery.bit_range_end",
                                                      static_cast<std::int64_t>(range.end_bit));
                            auto flow_policy = GlobalDfgValueFlowPolicy{};
                            flow_policy.query = policy.query;
                            flow_policy.query.expected_graph_version = graph.graph_version;
                            if (have_target_snapshot)
                                flow_policy.query.expected_target_snapshot_version = expected_target_snapshot;
                            const auto flow = service_->backward_value_flow(
                                GlobalDfgValueFlowOrigin{graph.function, *access.content_value,
                                                         graph.graph_version, {range}},
                                flow_policy);
                            ++value_flow_queries;
                            result.value_flow_query_count = value_flow_queries;
                            result.value_flow_transition_count += flow.transitions.size();
                            result.visited_states += flow.visited_states;
                            write_flow_span.attribute("recode.global_dfg.value_flow.transition_count",
                                                      static_cast<std::int64_t>(flow.transitions.size()));
                            write_flow_span.attribute("recode.global_dfg.value_flow.incomplete", flow.incomplete);
                            write_flow_span.attribute("recode.global_dfg.value_flow.incomplete_reason",
                                                      flow.incomplete_reason);
                            write_flow_span.result(flow.incomplete ? "partial" : "ok");
                            if (flow.incomplete) {
                                add_bit_field_incomplete_reason(result, "packed_value_flow_incomplete");
                                if (!flow.incomplete_reason.empty())
                                    add_bit_field_incomplete_reason(
                                        result, "packed_value_flow:" + flow.incomplete_reason);
                            }
                            GlobalDfgClassBitFieldEvidence write_evidence;
                            write_evidence.family_id = candidate.family_id;
                            write_evidence.function = graph.function;
                            write_evidence.graph_version = graph.graph_version;
                            write_evidence.memory_access = access.id;
                            write_evidence.container_value = *access.content_value;
                            write_evidence.selected_value = *access.content_value;
                            write_evidence.field_offset = field_offset;
                            write_evidence.storage_width_bytes = access.size_bytes;
                            write_evidence.bit_range = range;
                            write_evidence.is_write = true;
                            write_evidence.pointer_chain = evidence.pointer_chain;
                            write_evidence.discriminator_values = evidence.discriminator_values;
                            write_evidence.value_flow_route = flow.transitions;
                            bit_field_evidence_by_family[candidate.family_id].push_back(write_evidence);
                            result.bit_field_evidence.push_back(std::move(write_evidence));
                            telemetry::log(telemetry::Severity::debug, "global_dfg",
                                           "Packed field range is covered by a container STORE",
                                           std::array{
                                               telemetry::Field{"recode.global_dfg.value_flow.transition_count",
                                                                static_cast<std::int64_t>(flow.transitions.size())},
                                               telemetry::Field{"recode.global_dfg.recovery.bit_range_begin",
                                                                static_cast<std::int64_t>(range.begin_bit)},
                                               telemetry::Field{"recode.global_dfg.recovery.bit_range_end",
                                                                static_cast<std::int64_t>(range.end_bit)},
                                               telemetry::Field{"recode.global_dfg.value_flow.incomplete",
                                                                flow.incomplete}});
                        }
                    }
                }
                evidence_by_family[candidate.family_id].push_back(evidence);
                result.evidence.push_back(std::move(evidence));
                // Only a complete, exact write of a discriminator value already observed in this family can start
                // local constructor context; arbitrary constants do not create a new class variant by themselves.
                if (writes_discriminator && access.content_value && !graph.cfg_incomplete &&
                    !graph.has_unmodeled_control_flow &&
                    guard != graph.operation_guards.end() && guard->second.complete) {
                    const auto stored_tag = find_value(graph, *access.content_value);
                    if (stored_tag != graph.values.end() && stored_tag->constant_value && stored_tag->storage &&
                        stored_tag->storage->size == access.size_bytes &&
                        family_tags != discriminator_values_by_family.end() &&
                        family_tags->second.contains(*stored_tag->constant_value)) {
                        active_local_discriminator = *stored_tag->constant_value;
                        active_discriminator_store =
                            GlobalDfgNodeRef{graph.function, graph.graph_version, access.operation, true};
                    }
                }
            }
            field_span.attribute("recode.global_dfg.recovery.collected_evidence_count",
                                 static_cast<std::int64_t>(result.evidence.size() - evidence_count_before_candidate));
            field_span.attribute("recode.global_dfg.recovery.collected_bit_field_count",
                                 static_cast<std::int64_t>(result.bit_field_evidence.size()));
            field_span.result(result.incomplete ? "partial" : "ok");
        }

        // Rebase reads through a proven self pointer to the same object so they do not fabricate a nested type.
        for (auto& [family_id, family_evidence] : evidence_by_family)
            for (auto& evidence : family_evidence) {
                if (evidence.pointer_chain.empty() || evidence.context_incomplete)
                    continue;
                const FamilyOffsetKey key{family_id, evidence.pointer_chain.front()};
                if (fields_with_nonself_pointer_stores.contains(key))
                    continue;
                const auto self_tags = self_pointer_tags_by_field.find(key);
                if (self_tags == self_pointer_tags_by_field.end() || self_tags->second.empty() ||
                    self_tags->second.size() != 1U)
                    continue;
                bool same_variant = std::ranges::all_of(evidence.discriminator_values, [&](const auto tag) {
                    return self_tags->second.contains(tag);
                });
                if (evidence.discriminator_values.empty() && evidence.local_guard != "true" &&
                    !evidence.local_guard.starts_with("unknown")) {
                    // A dereference through the self field normalizes to the loaded pointer, so the discriminator
                    // query may not attach its tag directly. Reuse only a same-function root-field proof under the
                    // exact same complete guard; matching a numeric constant by itself would not prove the object.
                    const auto guarded_root_evidence = std::ranges::find_if(
                        family_evidence, [&](const auto& candidate_evidence) {
                            return candidate_evidence.pointer_chain.empty() &&
                                   candidate_evidence.function == evidence.function &&
                                   candidate_evidence.graph_version == evidence.graph_version &&
                                   candidate_evidence.local_guard == evidence.local_guard &&
                                   std::ranges::any_of(candidate_evidence.discriminator_values, [&](const auto tag) {
                                       return self_tags->second.contains(tag);
                                   });
                        });
                    same_variant = guarded_root_evidence != family_evidence.end();
                    if (same_variant) {
                        // Preserve the proven variant on the rebased field; leaving it untagged would incorrectly
                        // move a Vehicle member into the shared base layout during the later aggregation pass.
                        evidence.discriminator_values.assign(self_tags->second.begin(), self_tags->second.end());
                        evidence.provenance.insert(evidence.provenance.end(), guarded_root_evidence->provenance.begin(),
                                                   guarded_root_evidence->provenance.end());
                        const auto offsets = discriminator_offsets_by_family.find(family_id);
                        if (offsets != discriminator_offsets_by_family.end() && offsets->second.size() == 1U)
                            evidence.discriminator_offset = *offsets->second.begin();
                    }
                }
                if (same_variant)
                    evidence.pointer_chain.erase(evidence.pointer_chain.begin());
            }
        for (const auto& [family_id, family_evidence] : evidence_by_family)
            for (const auto& evidence : family_evidence)
                if (!evidence.pointer_chain.empty())
                    evidence_by_nested_layout[NestedLayoutKey{family_id, evidence.pointer_chain}].push_back(evidence);
        for (const auto& [family_id, family_evidence] : bit_field_evidence_by_family)
            for (const auto& evidence : family_evidence)
                if (!evidence.pointer_chain.empty())
                    bit_field_evidence_by_nested_layout[NestedLayoutKey{family_id, evidence.pointer_chain}]
                        .push_back(evidence);

        telemetry::Span aggregation_span{"global_dfg.class_recovery.aggregate",
                                         telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "global_dfg"};
        aggregation_span.attribute("recode.global_dfg.recovery.input_evidence_count",
                                   static_cast<std::int64_t>(result.evidence.size()));
        aggregation_span.attribute("recode.global_dfg.recovery.input_bit_field_evidence_count",
                                   static_cast<std::int64_t>(result.bit_field_evidence.size()));
        aggregation_span.attribute("recode.global_dfg.recovery.value_flow_query_count",
                                   static_cast<std::int64_t>(result.value_flow_query_count));
        aggregation_span.attribute("recode.global_dfg.recovery.bit_field_analysis_incomplete",
                                   result.bit_field_analysis_incomplete);
        aggregation_span.attribute("recode.global_dfg.value_flow.transition_count",
                                   static_cast<std::int64_t>(result.value_flow_transition_count));
        // Build each root family from exact byte ranges, then split only fields with one same-object tag value.
        for (auto& [family_id, family_evidence] : evidence_by_family) {
            std::vector<GlobalDfgClassFieldEvidence> root_evidence;
            std::ranges::copy_if(family_evidence, std::back_inserter(root_evidence),
                                 [](const auto& item) { return item.pointer_chain.empty(); });
            if (root_evidence.empty())
                continue;
            auto fields = aggregate_fields(root_evidence);
            const auto tags = discriminator_values_by_family.find(family_id);
            const auto offsets = discriminator_offsets_by_family.find(family_id);
            const bool has_variant_split =
                tags != discriminator_values_by_family.end() && tags->second.size() >= 2U &&
                offsets != discriminator_offsets_by_family.end() && offsets->second.size() == 1U;
            if (tags != discriminator_values_by_family.end() && tags->second.size() >= 2U &&
                offsets != discriminator_offsets_by_family.end() && offsets->second.size() > 1U)
                add_incomplete_reason(result, "conflicting_discriminator_offsets");

            GlobalDfgRecoveredType base;
            base.type_id = "recovered:" + family_id;
            base.contributing_families.push_back(family_id);
            if (has_variant_split)
                base.discriminator_offset = *offsets->second.begin();
            std::map<std::uint64_t, GlobalDfgRecoveredType> variants;
            if (has_variant_split)
                for (const auto tag : tags->second) {
                    GlobalDfgRecoveredType variant;
                    variant.type_id = base.type_id + ":variant:" + std::to_string(tag);
                    variant.parent_type_id = base.type_id;
                    variant.discriminator_offset = base.discriminator_offset;
                    variant.discriminator_value = tag;
                    variant.contributing_families.push_back(family_id);
                    variants.emplace(tag, std::move(variant));
                }
            for (auto& [range, field] : fields) {
                const auto& [offset, width, indexed, stride] = range;
                static_cast<void>(width);
                static_cast<void>(indexed);
                static_cast<void>(stride);
                field.discriminator = has_variant_split && base.discriminator_offset == offset;
                std::vector<const GlobalDfgClassFieldEvidence*> matching;
                for (const auto& observation : root_evidence)
                    if (observation.field_offset == offset && observation.access_width_bytes == field.width_bytes &&
                        observation.indexed_array_access == field.indexed_array &&
                        observation.array_element_stride_bytes == field.array_element_stride_bytes)
                        matching.push_back(&observation);
                const bool has_untagged_use = std::ranges::any_of(matching, [](const auto* observation) {
                    return observation->discriminator_values.empty();
                });
                field.shared_across_variants = field.discriminator_values.size() > 1U;
                bool used_by_variant = false;
                if (has_variant_split && !field.discriminator && !field.shared_across_variants &&
                    !has_untagged_use && field.discriminator_values.size() == 1U) {
                    const auto found = variants.find(field.discriminator_values.front());
                    if (found != variants.end()) {
                        found->second.fields.push_back(field);
                        used_by_variant = true;
                    }
                }
                // Untagged fields remain visible in the base layout without claiming source-language inheritance.
                if (!used_by_variant)
                    base.fields.push_back(field);
            }
            std::vector<GlobalDfgClassBitFieldEvidence> root_bit_evidence;
            if (const auto found = bit_field_evidence_by_family.find(family_id);
                found != bit_field_evidence_by_family.end())
                std::ranges::copy_if(found->second, std::back_inserter(root_bit_evidence),
                                     [](const auto& item) { return item.pointer_chain.empty(); });
            auto bit_fields = aggregate_bit_fields(root_bit_evidence);
            for (auto& [range, field] : bit_fields) {
                const auto& [offset, width, bit_begin, bit_end] = range;
                static_cast<void>(width);
                static_cast<void>(bit_begin);
                static_cast<void>(bit_end);
                std::vector<const GlobalDfgClassBitFieldEvidence*> matching;
                for (const auto& observation : root_bit_evidence)
                    if (observation.field_offset == offset &&
                        observation.storage_width_bytes == field.storage_width_bytes &&
                        observation.bit_range == field.bit_range)
                        matching.push_back(&observation);
                const bool has_untagged_use = std::ranges::any_of(matching, [](const auto* observation) {
                    return observation->discriminator_values.empty();
                });
                const bool shared_across_variants = field.discriminator_values.size() > 1U;
                const bool has_one_variant_tag = field.discriminator_values.size() == 1U && !has_untagged_use &&
                                                  !shared_across_variants;
                bool used_by_variant = false;
                if (has_variant_split && has_one_variant_tag) {
                    const auto variant = variants.find(field.discriminator_values.front());
                    if (variant != variants.end()) {
                        variant->second.bit_fields.push_back(field);
                        used_by_variant = true;
                    }
                }
                if (!used_by_variant)
                    base.bit_fields.push_back(field);
            }
            result.types.push_back(std::move(base));
            for (auto& [tag, variant] : variants) {
                static_cast<void>(tag);
                result.types.push_back(std::move(variant));
            }
        }

        // Constructor identity can join partial field observations; otherwise require equal machine field shapes.
        using NestedShapeKey = std::pair<std::vector<std::int64_t>, std::string>;
        std::map<NestedShapeKey, std::vector<NestedLayoutKey>> paths_by_identity;
        std::map<NestedShapeKey, std::set<std::string>> families_by_identity;
        for (const auto& [family_path, nested_evidence] : evidence_by_nested_layout) {
            auto fields = aggregate_fields(nested_evidence);
            std::string identity = "shape:" + detail::nested_shape_key(fields);
            if (!family_path.second.empty()) {
                const auto constructor = constructor_targets_by_pointer_field.find(
                    FamilyOffsetKey{family_path.first, family_path.second.front()});
                if (constructor != constructor_targets_by_pointer_field.end() && constructor->second.size() == 1U)
                    identity = "constructor:" + std::to_string(*constructor->second.begin());
            }
            const NestedShapeKey signature{family_path.second, std::move(identity)};
            families_by_identity[signature].insert(family_path.first);
            paths_by_identity[signature].push_back(family_path);
        }
        std::map<NestedLayoutKey, std::string> nested_type_for_family_path;
        std::size_t nested_ordinal = 0U;
        std::size_t constructor_linked_nested_target_count = 0U;
        for (const auto& [signature, family_paths] : paths_by_identity) {
            const auto& families = families_by_identity[signature];
            GlobalDfgRecoveredType nested;
            nested.nested_pointer_target = true;
            nested.contributing_families.assign(families.begin(), families.end());
            nested.type_id = families.size() > 1U ? "recovered:shared-pointer-target:" +
                                                        std::to_string(++nested_ordinal)
                                                  : "recovered:nested-pointer-target:" +
                                                        std::to_string(++nested_ordinal);
            std::vector<GlobalDfgClassFieldEvidence> merged_evidence;
            for (const auto& family_path : family_paths) {
                const auto& path_evidence = evidence_by_nested_layout.at(family_path);
                merged_evidence.insert(merged_evidence.end(), path_evidence.begin(), path_evidence.end());
                nested_type_for_family_path.emplace(family_path, nested.type_id);
            }
            const auto fields = aggregate_fields(merged_evidence);
            for (const auto& [range, field] : fields) {
                static_cast<void>(range);
                nested.fields.push_back(field);
            }
            std::vector<GlobalDfgClassBitFieldEvidence> merged_bit_evidence;
            for (const auto& family_path : family_paths) {
                const auto found = bit_field_evidence_by_nested_layout.find(family_path);
                if (found != bit_field_evidence_by_nested_layout.end())
                    merged_bit_evidence.insert(merged_bit_evidence.end(), found->second.begin(), found->second.end());
            }
            const auto nested_bit_fields = aggregate_bit_fields(merged_bit_evidence);
            for (const auto& [range, field] : nested_bit_fields) {
                static_cast<void>(range);
                nested.bit_fields.push_back(field);
            }
            if (signature.second.starts_with("constructor:") && families.size() > 1U)
                ++constructor_linked_nested_target_count;
            result.types.push_back(std::move(nested));
        }

        // Link constructor-backed self pointers to their own variant before considering nested pointer paths.
        for (auto& type : result.types) {
            if (type.nested_pointer_target)
                continue;
            if (type.contributing_families.empty())
                continue;
            for (auto& field : type.fields) {
                std::set<std::string> linked_targets;
                for (const auto& [family_path, nested_type] : nested_type_for_family_path) {
                    if (std::ranges::find(type.contributing_families, family_path.first) ==
                            type.contributing_families.end() ||
                        family_path.second.empty())
                        continue;
                    if (family_path.second.front() == field.offset)
                        linked_targets.insert(nested_type);
                }
                std::optional<std::string> self_target;
                for (const auto& family_id : type.contributing_families) {
                    const FamilyOffsetKey key{family_id, field.offset};
                    if (fields_with_nonself_pointer_stores.contains(key))
                        continue;
                    const auto tags = self_pointer_tags_by_field.find(key);
                    if (tags != self_pointer_tags_by_field.end() && tags->second.size() == 1U) {
                        const auto target_variant = std::ranges::find_if(result.types, [&](const auto& candidate) {
                            return !candidate.nested_pointer_target && candidate.discriminator_value &&
                                   *candidate.discriminator_value == *tags->second.begin() &&
                                   candidate.type_id == "recovered:" + family_id + ":variant:" +
                                                           std::to_string(*tags->second.begin());
                        });
                        if (target_variant != result.types.end())
                            self_target = target_variant->type_id;
                    } else if (untagged_self_pointer_fields.contains(key)) {
                        self_target = "recovered:" + family_id;
                    }
                }
                if (self_target) {
                    field.pointer = true;
                    field.pointer_target_type_id = *self_target;
                } else if (linked_targets.size() == 1U) {
                    field.pointer = true;
                    field.pointer_target_type_id = *linked_targets.begin();
                }
            }
        }

        std::ranges::sort(result.incomplete_reasons);
        std::ranges::sort(result.bit_field_incomplete_reasons);
        std::ranges::sort(result.types, {}, &GlobalDfgRecoveredType::type_id);
        std::ranges::sort(result.evidence, [](const auto& left, const auto& right) {
            return std::tuple{left.family_id, left.pointer_chain, left.field_offset, left.access_width_bytes,
                              left.function.entity.value(), left.operation, left.is_write} <
                   std::tuple{right.family_id, right.pointer_chain, right.field_offset, right.access_width_bytes,
                              right.function.entity.value(), right.operation, right.is_write};
        });
        std::ranges::sort(result.bit_field_evidence, [](const auto& left, const auto& right) {
            return std::tuple{left.family_id, left.pointer_chain, left.field_offset,
                              left.bit_range.begin_bit, left.bit_range.end_bit,
                              left.function.entity.value(), left.is_write, left.selected_value} <
                   std::tuple{right.family_id, right.pointer_chain, right.field_offset,
                              right.bit_range.begin_bit, right.bit_range.end_bit,
                              right.function.entity.value(), right.is_write, right.selected_value};
        });
        aggregation_span.attribute("recode.global_dfg.recovery.output_type_count",
                                   static_cast<std::int64_t>(result.types.size()));
        aggregation_span.attribute("recode.global_dfg.recovery.constructor_linked_nested_target_count",
                                   static_cast<std::int64_t>(constructor_linked_nested_target_count));
        aggregation_span.attribute("recode.global_dfg.recovery.output_evidence_count",
                                   static_cast<std::int64_t>(result.evidence.size()));
        aggregation_span.attribute("recode.global_dfg.recovery.output_bit_field_count",
                                   static_cast<std::int64_t>(result.bit_field_evidence.size()));
        aggregation_span.attribute("recode.global_dfg.recovery.incomplete", result.incomplete);
        aggregation_span.result(result.incomplete ? "partial" : "ok");
        span.attribute("recode.global_dfg.recovery.candidate_count",
                       static_cast<std::int64_t>(candidates.size()));
        span.attribute("recode.global_dfg.recovery.evidence_count",
                       static_cast<std::int64_t>(result.evidence.size()));
        span.attribute("recode.global_dfg.recovery.bit_field_evidence_count",
                       static_cast<std::int64_t>(result.bit_field_evidence.size()));
        span.attribute("recode.global_dfg.recovery.bit_field_analysis_incomplete",
                       result.bit_field_analysis_incomplete);
        span.attribute("recode.global_dfg.recovery.value_flow_query_count",
                       static_cast<std::int64_t>(result.value_flow_query_count));
        span.attribute("recode.global_dfg.value_flow.transition_count",
                       static_cast<std::int64_t>(result.value_flow_transition_count));
        span.attribute("recode.global_dfg.recovery.type_count",
                       static_cast<std::int64_t>(result.types.size()));
        span.attribute("recode.global_dfg.recovery.visited_states",
                       static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.recovery.incomplete", result.incomplete);
        span.attribute("recode.global_dfg.recovery.incomplete_reason_count",
                       static_cast<std::int64_t>(result.incomplete_reasons.size()));
        span.result(result.incomplete ? "partial" : "ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Class recovery completed",
                       std::array{
                           telemetry::Field{"recode.global_dfg.recovery.candidate_count",
                                             static_cast<std::int64_t>(candidates.size())},
                           telemetry::Field{"recode.global_dfg.recovery.evidence_count",
                                             static_cast<std::int64_t>(result.evidence.size())},
                           telemetry::Field{"recode.global_dfg.recovery.bit_field_evidence_count",
                                             static_cast<std::int64_t>(result.bit_field_evidence.size())},
                           telemetry::Field{"recode.global_dfg.recovery.value_flow_query_count",
                                             static_cast<std::int64_t>(result.value_flow_query_count)},
                           telemetry::Field{"recode.global_dfg.recovery.bit_field_analysis_incomplete",
                                             result.bit_field_analysis_incomplete},
                           telemetry::Field{"recode.global_dfg.recovery.type_count",
                                             static_cast<std::int64_t>(result.types.size())},
                           telemetry::Field{"recode.global_dfg.recovery.incomplete", result.incomplete}});
        if (result.incomplete)
            telemetry::log_required(telemetry::Severity::warning, "global_dfg",
                                    "Class recovery retained an incomplete evidence boundary",
                                    std::array{telemetry::Field{"recode.global_dfg.recovery.reason_count",
                                                               static_cast<std::int64_t>(
                                                                   result.incomplete_reasons.size())},
                                               telemetry::Field{"recode.global_dfg.recovery.evidence_count",
                                                               static_cast<std::int64_t>(result.evidence.size())}});
        if (result.bit_field_analysis_incomplete)
            telemetry::log_required(telemetry::Severity::warning, "global_dfg",
                                    "Packed field recovery retained a partial value-flow boundary",
                                    std::array{telemetry::Field{
                                                   "recode.global_dfg.recovery.bit_field_incomplete_reason_count",
                                                   static_cast<std::int64_t>(
                                                       result.bit_field_incomplete_reasons.size())},
                                               telemetry::Field{
                                                   "recode.global_dfg.recovery.bit_field_evidence_count",
                                                   static_cast<std::int64_t>(
                                                       result.bit_field_evidence.size())}});
        return result;
    }

private:
    /// Nonowning service reference; callers retain ownership for the analyzer's entire lifetime.
    const recode::core::contracts::IGlobalDataFlowService* service_{};
};

} // namespace recode::services::global_dfg::simple_class_recovery
