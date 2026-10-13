// Module purpose: This module turns immutable Global DFG memory, address-expression, and discriminator facts into
// auditable class-like layouts. It follows pointer-derived addresses and bounded caller contexts, preserves every
// access observation, and only groups variants or nested targets when machine evidence supports the relationship.
export module recode.service.global_dfg.class_recovery;

import std;
import recode.core.contracts.global_dfg;
import recode.core.contracts.global_dfg_class_recovery;
import recode.core.diagnostics;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.runtime.telemetry;

namespace recode::services::global_dfg::class_recovery_detail {

using namespace recode::core;
using namespace recode::core::contracts;
namespace telemetry = recode::runtime::telemetry;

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

} // namespace recode::services::global_dfg::class_recovery_detail

export namespace recode::services::global_dfg {

/// Recovers generic class-like layouts from bounded Global DFG memory and call-context evidence.
/// The referenced graph service must outlive this analyzer; its public query contract is the only graph dependency.
class GlobalDfgClassRecoveryAnalyzer final {
public:
    /// Binds this analyzer to one project-local Global DFG service.
    /// @param service Service owning immutable local graphs and coherent call-target query operations.
    explicit GlobalDfgClassRecoveryAnalyzer(
        const recode::core::contracts::IGlobalDataFlowService& service) noexcept : service_(&service) {}

    /// Collects pointer-based access evidence and aggregates discriminator variants and nested layouts.
    /// @param candidates Candidate receiver roots and opaque family grouping keys supplied by the caller.
    /// @param policy Explicit candidate, evidence, pointer-depth, and nested query budgets.
    /// @return Machine-derived recovered layouts, raw evidence, and any bounded incompleteness.
    /// @errors Returns invalid_argument for malformed candidates/budgets and the originating graph diagnostic when a
    /// requested graph cannot be loaded.
    [[nodiscard]] recode::core::Result<recode::core::contracts::GlobalDfgClassRecoveryResult> recover(
        std::span<const recode::core::contracts::GlobalDfgClassRecoveryCandidate> candidates,
        recode::core::contracts::GlobalDfgClassRecoveryPolicy policy = {}) const {
        using namespace recode::core;
        using namespace recode::core::contracts;
        namespace telemetry = recode::runtime::telemetry;
        using class_recovery_detail::add_incomplete_reason;
        using class_recovery_detail::aggregate_fields;
        using class_recovery_detail::depends_on_candidate;
        using class_recovery_detail::find_operation;
        using class_recovery_detail::resolve_address;

        telemetry::Span span{"global_dfg.class_recovery.run", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        GlobalDfgClassRecoveryResult result;
        if (candidates.empty() || candidates.size() > policy.maximum_candidates ||
            policy.maximum_candidates == 0U || policy.maximum_evidence == 0U ||
            policy.maximum_pointer_depth == 0U) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Class recovery request has invalid candidates or work limits",
                                           "Supply one or more bounded candidate graphs and positive evidence limits.");
            span.fail(error, "request_validation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "class_recovery_request",
                                      error);
            return std::unexpected(error);
        }

        std::map<std::string, std::vector<GlobalDfgClassFieldEvidence>> evidence_by_family;
        using NestedLayoutKey = std::pair<std::string, std::vector<std::int64_t>>;
        std::map<NestedLayoutKey, std::vector<GlobalDfgClassFieldEvidence>> evidence_by_nested_layout;
        std::map<std::string, std::set<std::uint64_t>> discriminator_values_by_family;
        std::map<std::string, std::set<std::int64_t>> discriminator_offsets_by_family;
        std::uint64_t expected_target_snapshot = 0U;
        bool have_target_snapshot = false;
        std::size_t scanned_accesses = 0U;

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
            const auto discriminator = service_->analyze_discriminator(object_candidate, query_policy);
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

            std::map<GlobalDfgId, std::vector<GlobalDfgDiscriminatorEvidence>> discriminator_by_access;
            for (const auto& observation : discriminator.evidence) {
                discriminator_by_access[observation.field_access].push_back(observation);
                if (observation.same_object_proven && observation.discriminator_value)
                    discriminator_values_by_family[candidate.family_id].insert(*observation.discriminator_value);
                if (observation.same_object_proven && observation.discriminator_offset)
                    discriminator_offsets_by_family[candidate.family_id].insert(*observation.discriminator_offset);
            }
            for (const auto& access : graph.memory_accesses) {
                if (scanned_accesses >= policy.maximum_evidence ||
                    result.evidence.size() >= policy.maximum_evidence) {
                    add_incomplete_reason(result, "class_recovery_evidence_budget");
                    break;
                }
                ++scanned_accesses;
                ++result.visited_states;
                const auto operation = find_operation(graph, access.operation);
                if (operation == graph.operations.end() || !access.address_value || access.size_bytes == 0U)
                    continue;
                std::unordered_set<GlobalDfgId> visited;
                auto expression = resolve_address(graph, *access.address_value, candidate.base_storage,
                                                   policy.maximum_pointer_depth, visited, 0U);
                if ((!expression || !expression->rooted) && access.normalized_base &&
                    *access.normalized_base == candidate.base_storage && access.normalized_offset)
                    expression = class_recovery_detail::AddressExpression{true, *access.normalized_offset};
                if (!expression || !expression->rooted) {
                    std::unordered_set<GlobalDfgId> dependency_path;
                    if (depends_on_candidate(graph, *access.address_value, candidate.base_storage, dependency_path, 0U))
                        add_incomplete_reason(result, "unsupported_candidate_address_expression");
                    continue;
                }
                const auto field_offset = expression->offset;
                if (field_offset < candidate.first_field_offset || field_offset >= candidate.end_field_offset)
                    continue;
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
                if (evidence.context_incomplete)
                    add_incomplete_reason(result, "field_context_incomplete");
                evidence_by_family[candidate.family_id].push_back(evidence);
                if (!evidence.pointer_chain.empty())
                    evidence_by_nested_layout[NestedLayoutKey{candidate.family_id, evidence.pointer_chain}]
                        .push_back(evidence);
                result.evidence.push_back(std::move(evidence));
            }
        }

        telemetry::Span aggregation_span{"global_dfg.class_recovery.aggregate",
                                         telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "global_dfg"};
        aggregation_span.attribute("recode.global_dfg.recovery.input_evidence_count",
                                   static_cast<std::int64_t>(result.evidence.size()));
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
            result.types.push_back(std::move(base));
            for (auto& [tag, variant] : variants) {
                static_cast<void>(tag);
                result.types.push_back(std::move(variant));
            }
        }

        // Keep opaque family IDs and pointer paths as structured keys; delimiter parsing would corrupt caller IDs.
        using NestedFields = std::map<
            std::tuple<std::int64_t, std::uint32_t, bool, std::optional<std::uint32_t>>, GlobalDfgRecoveredField>;
        using NestedShapeKey = std::pair<std::vector<std::int64_t>, std::string>;
        std::map<NestedShapeKey, std::map<NestedLayoutKey, NestedFields>> shapes_by_signature;
        std::map<NestedShapeKey, std::set<std::string>> families_by_signature;
        for (const auto& [family_path, nested_evidence] : evidence_by_nested_layout) {
            auto fields = aggregate_fields(nested_evidence);
            const auto signature = NestedShapeKey{family_path.second,
                                                  class_recovery_detail::nested_shape_key(fields)};
            families_by_signature[signature].insert(family_path.first);
            shapes_by_signature[signature].insert_or_assign(family_path, std::move(fields));
        }
        std::map<NestedLayoutKey, std::string> nested_type_for_family_path;
        std::size_t nested_ordinal = 0U;
        for (auto& [signature, family_shapes] : shapes_by_signature) {
            const auto& families = families_by_signature[signature];
            GlobalDfgRecoveredType nested;
            nested.nested_pointer_target = true;
            nested.contributing_families.assign(families.begin(), families.end());
            nested.type_id = families.size() > 1U ? "recovered:shared-pointer-target:" +
                                                        std::to_string(++nested_ordinal)
                                                  : "recovered:nested-pointer-target:" +
                                                        std::to_string(++nested_ordinal);
            for (const auto& [range, field] : family_shapes.begin()->second) {
                static_cast<void>(range);
                nested.fields.push_back(field);
            }
            for (const auto& [family_path, fields] : family_shapes) {
                static_cast<void>(fields);
                nested_type_for_family_path.emplace(family_path, nested.type_id);
            }
            result.types.push_back(std::move(nested));
        }

        // Link root or variant pointer fields only when every matching observed path names one target layout.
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
                if (linked_targets.size() == 1U) {
                    field.pointer = true;
                    field.pointer_target_type_id = *linked_targets.begin();
                }
            }
        }

        std::ranges::sort(result.incomplete_reasons);
        std::ranges::sort(result.types, {}, &GlobalDfgRecoveredType::type_id);
        std::ranges::sort(result.evidence, [](const auto& left, const auto& right) {
            return std::tuple{left.family_id, left.pointer_chain, left.field_offset, left.access_width_bytes,
                              left.function.entity.value(), left.operation, left.is_write} <
                   std::tuple{right.family_id, right.pointer_chain, right.field_offset, right.access_width_bytes,
                              right.function.entity.value(), right.operation, right.is_write};
        });
        aggregation_span.attribute("recode.global_dfg.recovery.output_type_count",
                                   static_cast<std::int64_t>(result.types.size()));
        aggregation_span.attribute("recode.global_dfg.recovery.output_evidence_count",
                                   static_cast<std::int64_t>(result.evidence.size()));
        aggregation_span.attribute("recode.global_dfg.recovery.incomplete", result.incomplete);
        aggregation_span.result(result.incomplete ? "partial" : "ok");
        span.attribute("recode.global_dfg.recovery.candidate_count",
                       static_cast<std::int64_t>(candidates.size()));
        span.attribute("recode.global_dfg.recovery.evidence_count",
                       static_cast<std::int64_t>(result.evidence.size()));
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
        return result;
    }

private:
    /// Nonowning service reference; callers retain ownership for the analyzer's entire lifetime.
    const recode::core::contracts::IGlobalDataFlowService* service_{};
};

} // namespace recode::services::global_dfg
