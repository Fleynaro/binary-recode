// Module purpose: This module projects existing object-view, field-slot, and points-to facts into a bounded finite
// graph suitable for recursive type reasoning. It preserves contextual alternatives and explicit reference edges
// without asserting nominal type or runtime-object equality from shape similarity.
export module recode.service.class_recovery.regular_type_graph;

import std;
import recode.core.contracts.class_recovery;
import recode.core.diagnostics;
import recode.observability.telemetry;

namespace recode::services::class_recovery::detail {

using namespace recode::core::contracts;
using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::Result;
namespace telemetry = recode::observability::telemetry;

namespace {

/// Combines two path contexts when either side is unconstrained and rejects sibling alternatives.
/// @param left Context already carried by the current graph path.
/// @param right Context attached to the fact being followed.
/// @return The more specific compatible context, or no value when both facts belong to different alternatives.
[[nodiscard]] std::optional<std::uint32_t> compatible_type_graph_context(std::uint32_t left,
                                                                        std::uint32_t right) {
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    if (left != no_context && right != no_context && left != right)
        return std::nullopt;
    return left == no_context ? right : left;
}

/// Combines evidence strengths along one type-shape route, retaining the least certain component.
/// @param left Strength of the prefix route.
/// @param right Strength of the newly followed field or points-to fact.
/// @return The weaker strength according to the contract's stable enum ordering.
[[nodiscard]] SemanticEvidenceStrength weaker_type_graph_strength(SemanticEvidenceStrength left,
                                                                  SemanticEvidenceStrength right) {
    return static_cast<SemanticEvidenceStrength>(
        std::max(std::to_underlying(left), std::to_underlying(right)));
}

/// Compares branch atoms that name the same function-local predicate and CFG edge.
/// @param left First typed guard atom.
/// @param right Second typed guard atom from another context record.
/// @return True only when both atoms describe the same machine comparison and edge polarity.
[[nodiscard]] bool same_type_graph_guard_atom(const SemanticGuardPredicate& left,
                                             const SemanticGuardPredicate& right) {
    return left.left_occurrence == right.left_occurrence && left.right_occurrence == right.right_occurrence &&
           left.branch_condition_occurrence == right.branch_condition_occurrence &&
           left.comparison_operation_occurrence == right.comparison_operation_occurrence &&
           left.alternative_group == right.alternative_group && left.controlling_edge == right.controlling_edge &&
           left.predicate == right.predicate && left.strength == right.strength &&
           left.left_width_bits == right.left_width_bits && left.right_width_bits == right.right_width_bits &&
           left.left_operand_mask == right.left_operand_mask &&
           left.right_operand_mask == right.right_operand_mask;
}

/// Recognizes duplicate context rows for one function-local path without merging caller and callee scopes.
/// @param left Context row attached to the projected source field.
/// @param right Context row attached to a source-value type-use fact.
/// @return True when the same function, caller alternatives, and full guarded path formula are represented.
[[nodiscard]] bool same_type_graph_guard_formula(SemanticContextFactView left,
                                                SemanticContextFactView right) {
    if (left.function_index != right.function_index ||
        !std::ranges::equal(left.alternative_contexts, right.alternative_contexts) ||
        left.guard_routes.size() != right.guard_routes.size())
        return false;
    if (left.guard_routes.empty())
        return left.predicate == right.predicate;
    for (std::size_t route_index = 0U; route_index < left.guard_routes.size(); ++route_index) {
        const auto left_route = left.guard_alternative(route_index);
        const auto right_route = right.guard_alternative(route_index);
        if (left_route.complete != right_route.complete ||
            left_route.predicates.size() != right_route.predicates.size())
            return false;
        for (std::size_t atom_index = 0U; atom_index < left_route.predicates.size(); ++atom_index)
            if (!same_type_graph_guard_atom(left_route.predicates[atom_index],
                                            right_route.predicates[atom_index]))
                return false;
    }
    return true;
}

/// Allows type-use facts from a projected helper only when their local guard is the same proven route.
/// @param model Immutable semantic model owning both context rows.
/// @param source_context Original callee field context carried separately by the graph edge.
/// @param evidence_context Context on the type-use fact being considered.
/// @return True for the same context ID or an equivalent function-local formula; false for sibling routes.
[[nodiscard]] bool compatible_projected_source_context(const ProgramSemanticModel& model,
                                                       std::uint32_t source_context,
                                                       std::uint32_t evidence_context) {
    if (source_context == evidence_context)
        return true;
    if (source_context >= model.contexts.size() || evidence_context >= model.contexts.size())
        return false;
    // Context interning can retain separate subject summaries for an identical typed path. Comparing the complete
    // typed formulas is safe here because their occurrence and CFG-edge IDs are function-local and both rows must
    // name the same owning function. Raw predicate text alone is never enough to join two routes.
    return same_type_graph_guard_formula(model.contexts.view(source_context),
                                         model.contexts.view(evidence_context));
}

/// Marks recursive strongly connected components without recursively expanding their member views.
/// @param graph Mutable query result whose edges already refer to query-local node indexes.
/// @return No value; assigns component IDs only to nodes in actual directed cycles.
/// @pre Every edge target_node_index is either absent or a valid node index.
void identify_recursive_type_graph_components(SemanticRegularTypeGraph& graph) {
    const auto node_count = graph.nodes.size();
    std::vector<std::vector<std::uint32_t>> outgoing(node_count);
    std::vector<std::vector<std::uint32_t>> incoming(node_count);
    for (const auto& edge : graph.edges) {
        if (!edge.target_node_index || edge.source_node_index >= node_count ||
            *edge.target_node_index >= node_count)
            continue;
        outgoing[edge.source_node_index].push_back(*edge.target_node_index);
        incoming[*edge.target_node_index].push_back(edge.source_node_index);
    }

    // Iterative Kosaraju passes keep graph depth independent of the native call stack.
    std::vector<bool> visited(node_count, false);
    std::vector<std::uint32_t> finish_order;
    finish_order.reserve(node_count);
    for (std::uint32_t start = 0U; start < node_count; ++start) {
        if (visited[start])
            continue;
        std::vector<std::pair<std::uint32_t, std::size_t>> stack{{start, 0U}};
        visited[start] = true;
        while (!stack.empty()) {
            auto& [current, next_index] = stack.back();
            if (next_index < outgoing[current].size()) {
                const auto next = outgoing[current][next_index++];
                if (!visited[next]) {
                    visited[next] = true;
                    stack.emplace_back(next, 0U);
                }
                continue;
            }
            finish_order.push_back(current);
            stack.pop_back();
        }
    }

    std::ranges::fill(visited, false);
    std::uint32_t next_component{};
    for (auto order = finish_order.rbegin(); order != finish_order.rend(); ++order) {
        if (visited[*order])
            continue;
        std::vector<std::uint32_t> members;
        std::vector<std::uint32_t> stack{*order};
        visited[*order] = true;
        while (!stack.empty()) {
            const auto current = stack.back();
            stack.pop_back();
            members.push_back(current);
            for (const auto predecessor : incoming[current]) {
                if (visited[predecessor])
                    continue;
                visited[predecessor] = true;
                stack.push_back(predecessor);
            }
        }

        const bool has_self_edge = members.size() == 1U &&
            std::ranges::find(outgoing[members.front()], members.front()) != outgoing[members.front()].end();
        if (members.size() < 2U && !has_self_edge)
            continue;
        for (const auto member : members)
            graph.nodes[member].recursive_component = next_component;
        ++next_component;
    }
    graph.recursive_component_count = next_component;
}

/// Marks recursive knots in the directed pointee-shape constraint graph.
/// @param graph Query result whose type constraints already refer to query-local node indexes.
/// @return No value; assigns a separate component ID only to nodes in a real constraint cycle.
/// @pre Constraint endpoints are query-local indexes; malformed endpoints are ignored defensively.
/// @post Structural layout recursion and assignability-constraint recursion remain independently labeled.
void identify_recursive_type_constraint_components(SemanticRegularTypeGraph& graph) {
    const auto node_count = graph.nodes.size();
    std::vector<std::vector<std::uint32_t>> outgoing(node_count);
    std::vector<std::vector<std::uint32_t>> incoming(node_count);
    for (const auto& constraint : graph.type_constraints) {
        if (constraint.source_node_index >= node_count || constraint.destination_node_index >= node_count)
            continue;
        outgoing[constraint.source_node_index].push_back(constraint.destination_node_index);
        incoming[constraint.destination_node_index].push_back(constraint.source_node_index);
    }

    // Use iterative Kosaraju passes so a long chain of type constraints cannot consume the native call stack.
    std::vector<bool> visited(node_count, false);
    std::vector<std::uint32_t> finish_order;
    finish_order.reserve(node_count);
    for (std::uint32_t start = 0U; start < node_count; ++start) {
        if (visited[start])
            continue;
        std::vector<std::pair<std::uint32_t, std::size_t>> stack{{start, 0U}};
        visited[start] = true;
        while (!stack.empty()) {
            auto& [current, next_index] = stack.back();
            if (next_index < outgoing[current].size()) {
                const auto next = outgoing[current][next_index++];
                if (!visited[next]) {
                    visited[next] = true;
                    stack.emplace_back(next, 0U);
                }
                continue;
            }
            finish_order.push_back(current);
            stack.pop_back();
        }
    }

    std::ranges::fill(visited, false);
    std::uint32_t next_component{};
    for (auto order = finish_order.rbegin(); order != finish_order.rend(); ++order) {
        if (visited[*order])
            continue;
        std::vector<std::uint32_t> members;
        std::vector<std::uint32_t> stack{*order};
        visited[*order] = true;
        while (!stack.empty()) {
            const auto current = stack.back();
            stack.pop_back();
            members.push_back(current);
            for (const auto predecessor : incoming[current]) {
                if (visited[predecessor])
                    continue;
                visited[predecessor] = true;
                stack.push_back(predecessor);
            }
        }

        const bool has_self_constraint = members.size() == 1U &&
            std::ranges::find(outgoing[members.front()], members.front()) != outgoing[members.front()].end();
        if (members.size() < 2U && !has_self_constraint)
            continue;
        for (const auto member : members)
            graph.nodes[member].recursive_type_constraint_component = next_component;
        ++next_component;
    }
    graph.recursive_type_constraint_component_count = next_component;
}

/// Marks recursive equations in the bounded parent-to-child regular type constraint graph.
/// @param graph Query result containing only deduplicated constraints and their field-decomposition dependencies.
/// @return No value; labels actual recursive constraint equations without expanding them.
/// @post Every component is query-local and distinct from both layout SCCs and variance-edge SCCs.
void identify_recursive_constraint_equation_components(SemanticRegularTypeGraph& graph) {
    const auto constraint_count = graph.type_constraints.size();
    std::vector<std::vector<std::uint32_t>> outgoing(constraint_count);
    std::vector<std::vector<std::uint32_t>> incoming(constraint_count);
    for (const auto& dependency : graph.constraint_dependencies) {
        if (dependency.source_constraint_index >= constraint_count ||
            dependency.destination_constraint_index >= constraint_count)
            continue;
        outgoing[dependency.source_constraint_index].push_back(dependency.destination_constraint_index);
        incoming[dependency.destination_constraint_index].push_back(dependency.source_constraint_index);
    }

    // Iterative Kosaraju processing keeps deeply recursive regular constraints off the native call stack.
    std::vector<bool> visited(constraint_count, false);
    std::vector<std::uint32_t> finish_order;
    finish_order.reserve(constraint_count);
    for (std::uint32_t start = 0U; start < constraint_count; ++start) {
        if (visited[start])
            continue;
        std::vector<std::pair<std::uint32_t, std::size_t>> stack{{start, 0U}};
        visited[start] = true;
        while (!stack.empty()) {
            auto& [current, next_index] = stack.back();
            if (next_index < outgoing[current].size()) {
                const auto next = outgoing[current][next_index++];
                if (!visited[next]) {
                    visited[next] = true;
                    stack.emplace_back(next, 0U);
                }
                continue;
            }
            finish_order.push_back(current);
            stack.pop_back();
        }
    }

    std::ranges::fill(visited, false);
    std::uint32_t next_component{};
    for (auto order = finish_order.rbegin(); order != finish_order.rend(); ++order) {
        if (visited[*order])
            continue;
        std::vector<std::uint32_t> members;
        std::vector<std::uint32_t> stack{*order};
        visited[*order] = true;
        while (!stack.empty()) {
            const auto current = stack.back();
            stack.pop_back();
            members.push_back(current);
            for (const auto predecessor : incoming[current]) {
                if (visited[predecessor])
                    continue;
                visited[predecessor] = true;
                stack.push_back(predecessor);
            }
        }
        const bool has_self_equation = members.size() == 1U &&
            std::ranges::find(outgoing[members.front()], members.front()) != outgoing[members.front()].end();
        if (members.size() < 2U && !has_self_equation)
            continue;
        for (const auto member : members)
            graph.type_constraints[member].recursive_equation_component = next_component;
        ++next_component;
    }
    graph.recursive_constraint_equation_component_count = next_component;
}

} // namespace

/// Builds a bounded regular graph from candidate object views and their field-backed points-to facts.
/// @param model Immutable semantic generation containing the authoritative view, field, and inclusion tables.
/// @param query Root group, optional route context, and strict graph expansion budgets.
/// @return A finite graph with explicit recursive references and local provenance handles.
/// @errors Returns invalid_argument when the root, context, or configured hard bounds are invalid and forwards
///         page-store diagnostics encountered while following points-to memberships.
/// @sideeffects None; the graph and its SCC labels are query-local values and do not alter the model.
export [[nodiscard]] Result<SemanticRegularTypeGraph> build_regular_type_graph(
    const ProgramSemanticModel& model, const SemanticRegularTypeGraphQuery& query) {
    telemetry::Span span{"class_recovery.query_regular_type_graph", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "class_recovery"};
    span.attribute("class_recovery.regular_type_graph_node_budget",
                   static_cast<std::int64_t>(query.maximum_nodes));
    span.attribute("class_recovery.regular_type_graph_edge_budget",
                   static_cast<std::int64_t>(query.maximum_edges));
    span.attribute("class_recovery.regular_type_graph_type_evidence_budget",
                   static_cast<std::int64_t>(query.maximum_type_evidence));
    span.attribute("class_recovery.regular_type_graph_type_constraint_budget",
                   static_cast<std::int64_t>(query.maximum_type_constraints));
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    if (model.model_id.empty() || model.query_index.model_id != model.model_id ||
        query.root_group >= model.object_groups.size() ||
        (query.context_id != no_context && query.context_id >= model.contexts.size()) ||
        query.maximum_nodes == 0U ||
        query.maximum_nodes > semantic_regular_type_graph_maximum_node_budget ||
        query.maximum_edges == 0U ||
        query.maximum_edges > semantic_regular_type_graph_maximum_edge_budget ||
        query.maximum_type_evidence == 0U ||
        query.maximum_type_evidence > semantic_regular_type_graph_maximum_type_evidence_budget ||
        query.maximum_type_constraints == 0U ||
        query.maximum_type_constraints > semantic_regular_type_graph_maximum_type_constraint_budget)
    {
        const auto error = Error::make(
            DiagnosticCode::invalid_argument,
            "Regular type graph query has a stale model index, invalid root/context, or an out-of-range budget");
        span.fail(error, "validate_regular_type_graph_query");
        return std::unexpected(error);
    }

    struct PendingView final {
        /// Query-local node index awaiting its owned field rows.
        std::uint32_t node_index{};
    };
    SemanticRegularTypeGraph graph;
    graph.model_id = model.model_id;
    graph.complete = model.complete;

    using ViewKey = std::pair<std::uint32_t, std::uint32_t>;
    std::map<ViewKey, std::uint32_t> node_by_view;
    std::deque<PendingView> pending;
    bool node_budget_reached{};
    bool edge_budget_reached{};
    bool type_evidence_budget_reached{};
    bool type_constraint_budget_reached{};
    bool type_constraint_relation_scan_budget_reached{};
    std::uint32_t type_constraint_work_count{};
    std::uint64_t type_constraint_relation_scan_count{};
    std::optional<Error> type_evidence_read_error;
    /// Adds one stable bounded cause while retaining every independent incompleteness source in fixed order.
    /// @param reason Controlled truncation category, never input text or an unbounded identifier.
    /// @return No value; appends the reason without duplicates.
    const auto append_truncation_reason = [&](std::string_view reason) {
        if (!graph.truncation_reason.empty())
            graph.truncation_reason += "+";
        graph.truncation_reason += reason;
    };

    /// Interns one group/context view while preserving the strongest route seen for that exact state.
    /// @param group Candidate object-view identity from the immutable model.
    /// @param context Context selected by the compatible source route.
    /// @param strength Certainty accumulated along this route.
    /// @return Query-local node index, or no value after the graph node budget is exhausted.
    const auto intern_view = [&](std::uint32_t group, std::uint32_t context,
                                 SemanticEvidenceStrength strength) -> std::optional<std::uint32_t> {
        if (group >= model.object_groups.size())
            return std::nullopt;
        const ViewKey key{group, context};
        if (const auto found = node_by_view.find(key); found != node_by_view.end()) {
            auto& prior = graph.nodes[found->second].path_strength;
            if (std::to_underlying(strength) < std::to_underlying(prior))
                prior = strength;
            return found->second;
        }
        if (graph.nodes.size() >= query.maximum_nodes) {
            node_budget_reached = true;
            return std::nullopt;
        }
        const auto index = static_cast<std::uint32_t>(graph.nodes.size());
        graph.nodes.push_back(SemanticRegularTypeGraphNode{group, context, strength, std::nullopt});
        node_by_view.emplace(key, index);
        pending.push_back(PendingView{index});
        return index;
    };

    const auto root = intern_view(query.root_group, query.context_id, SemanticEvidenceStrength::must);
    if (!root) {
        const auto error = Error::make(DiagnosticCode::invalid_argument,
                                       "Regular type graph root could not be represented");
        span.fail(error, "intern_regular_type_graph_root");
        return std::unexpected(error);
    }
    graph.root_node_index = *root;

    while (!pending.empty() && !edge_budget_reached) {
        const auto pending_view = pending.front();
        pending.pop_front();
        ++graph.traversed_group_states;
        const auto source = graph.nodes[pending_view.node_index];
        const auto posting_begin = std::lower_bound(
            model.query_index.fields_by_owner_group.begin(), model.query_index.fields_by_owner_group.end(),
            SemanticGroupPosting{source.object_group_id, 0U},
            [](const SemanticGroupPosting& left, const SemanticGroupPosting& right) {
                return std::tie(left.group_id, left.row_index) < std::tie(right.group_id, right.row_index);
            });
        const auto posting_end = std::upper_bound(
            posting_begin, model.query_index.fields_by_owner_group.end(),
            SemanticGroupPosting{source.object_group_id, std::numeric_limits<std::uint32_t>::max()},
            [](const SemanticGroupPosting& left, const SemanticGroupPosting& right) {
                return std::tie(left.group_id, left.row_index) < std::tie(right.group_id, right.row_index);
            });
        for (auto posting = posting_begin; posting != posting_end; ++posting) {
            if (graph.edges.size() >= query.maximum_edges) {
                edge_budget_reached = true;
                break;
            }
            if (posting->row_index >= model.fields.size())
                continue;
            const auto& field = model.fields[posting->row_index];
            if (field.owner_group != source.object_group_id)
                continue;
            const auto field_context = compatible_type_graph_context(source.context_id, field.context_id);
            if (!field_context)
                continue;

            std::vector<std::uint32_t> compatible_targets;
            if (field.content_occurrence && *field.content_occurrence < model.occurrences.size()) {
                const auto occurrence = *field.content_occurrence;
                const auto& point_postings = model.query_index.points_to_facts_by_occurrence;
                auto point = std::lower_bound(
                    point_postings.begin(), point_postings.end(),
                    SemanticOccurrencePosting{occurrence, 0U},
                    [](const SemanticOccurrencePosting& left, const SemanticOccurrencePosting& right) {
                        return std::tie(left.occurrence, left.row_index) <
                               std::tie(right.occurrence, right.row_index);
                    });
                for (; point != point_postings.end() && point->occurrence == occurrence; ++point) {
                    if (point->row_index >= model.points_to_facts.size())
                        continue;
                    const auto fact_result = model.points_to_facts.read(point->row_index);
                    if (!fact_result) {
                        span.fail(fact_result.error(), "read_regular_type_graph_points_to_fact");
                        return std::unexpected(fact_result.error());
                    }
                    const auto& fact = *fact_result;
                    if (fact.pointer_occurrence != occurrence ||
                        !compatible_type_graph_context(*field_context, fact.context_id))
                        continue;
                    compatible_targets.push_back(point->row_index);
                }
            }

            /// Appends one field route with stable source-model handles and the path certainty accumulated so far.
            /// @param points_to_index Optional inclusion row for one alternative target.
            /// @param target_node Optional graph node for a represented target group.
            /// @param target_group Optional model group even when the node budget blocks expansion.
            /// @param context Route context after combining field and target facts.
            /// @param strength Accumulated route strength.
            /// @param region Optional points-to region preserving unresolved target identity.
            /// @param open Whether unrepresented targets may remain.
            /// @param kind Distinguishes field-only, points-to, and exact owner-root value evidence.
            /// @return True when appended; false after the explicit edge budget is reached.
            const auto append_edge = [&](std::optional<std::uint32_t> points_to_index,
                                         std::optional<std::uint32_t> target_node,
                                         std::optional<std::uint32_t> target_group,
                                         std::uint32_t context, SemanticEvidenceStrength strength,
                                         std::optional<std::uint32_t> region, bool open,
                                         SemanticRegularTypeGraphEdgeKind kind) {
                if (graph.edges.size() >= query.maximum_edges) {
                    edge_budget_reached = true;
                    return false;
                }
                SemanticRegularTypeGraphEdge edge;
                edge.source_node_index = pending_view.node_index;
                edge.kind = kind;
                edge.target_node_index = target_node;
                edge.target_object_group = target_group;
                edge.field_index = posting->row_index;
                edge.content_occurrence = field.content_occurrence;
                edge.points_to_fact_index = points_to_index;
                edge.target_region_id = region;
                edge.context_id = context;
                // Caller projections retain their invocation context on the edge. Keep the source field's local
                // guard context independently so source-operation type evidence can be attached without merging
                // function-local predicate identities.
                if (field.projection_source_field && *field.projection_source_field < posting->row_index &&
                    *field.projection_source_field < model.fields.size()) {
                    // A projected row can itself be projected. Source-side type-use facts remain attached to the
                    // original machine observation, so follow the strictly decreasing provenance indexes to that
                    // row instead of treating an intermediate caller context as the field's local guard.
                    auto source_field_index = *field.projection_source_field;
                    while (source_field_index < model.fields.size() &&
                           model.fields[source_field_index].projection_source_field &&
                           *model.fields[source_field_index].projection_source_field < source_field_index)
                        source_field_index = *model.fields[source_field_index].projection_source_field;
                    if (source_field_index < model.fields.size()) {
                        const auto source_context = model.fields[source_field_index].context_id;
                        if (source_context != no_context)
                            edge.projection_source_context_id = source_context;
                    }
                }
                edge.strength = strength;
                edge.target_set_open = open;
                if (!type_evidence_budget_reached && field.content_occurrence &&
                    *field.content_occurrence < model.occurrences.size()) {
                    const auto occurrence = *field.content_occurrence;
                    const auto& evidence_postings = model.query_index.type_evidence_by_occurrence;
                    auto evidence = std::lower_bound(
                        evidence_postings.begin(), evidence_postings.end(),
                        SemanticOccurrencePosting{occurrence, 0U},
                        [](const SemanticOccurrencePosting& left, const SemanticOccurrencePosting& right) {
                            return std::tie(left.occurrence, left.row_index) <
                                   std::tie(right.occurrence, right.row_index);
                        });
                    for (; evidence != evidence_postings.end() && evidence->occurrence == occurrence; ++evidence) {
                        if (evidence->row_index >= model.type_evidence.size())
                            continue;
                        const auto fact_result = model.type_evidence.read(evidence->row_index);
                        if (!fact_result) {
                            type_evidence_read_error = fact_result.error();
                            return false;
                        }
                        const auto& fact = *fact_result;
                        const bool matches_route_context =
                            compatible_type_graph_context(context, fact.context_id).has_value();
                        const bool matches_projected_source_context = edge.projection_source_context_id &&
                            compatible_projected_source_context(model, *edge.projection_source_context_id,
                                                                fact.context_id);
                        if (fact.subject_occurrence != occurrence ||
                            (!matches_route_context && !matches_projected_source_context))
                            continue;
                        // Type-use facts refine interpretation of the value node but do not invent a declared
                        // source type. Exhaustion omits only annotations; the structural field route is retained.
                        if (graph.attached_type_evidence_count >= query.maximum_type_evidence) {
                            type_evidence_budget_reached = true;
                            break;
                        }
                        edge.type_evidence_indexes.push_back(evidence->row_index);
                        ++graph.attached_type_evidence_count;
                    }
                }
                graph.edges.push_back(std::move(edge));
                return true;
            };

            // A field can store the exact pointer value that roots its containing view. This supports a regular
            // self-reference even when the pointer's abstract region is otherwise open and has no concrete target
            // group; the separate points-to row below still preserves that unresolved region alternative.
            const auto& source_roots = model.object_groups[source.object_group_id].root_occurrences;
            const bool content_is_source_root = field.content_occurrence &&
                std::ranges::find(source_roots, *field.content_occurrence) != source_roots.end();
            if (content_is_source_root) {
                const auto self_target = intern_view(source.object_group_id, *field_context,
                    weaker_type_graph_strength(source.path_strength, field.strength));
                if (!append_edge(std::nullopt, self_target, source.object_group_id, *field_context,
                                 weaker_type_graph_strength(source.path_strength, field.strength),
                                 std::nullopt, false, SemanticRegularTypeGraphEdgeKind::same_root_value))
                    break;
            }

            if (compatible_targets.empty()) {
                if (!content_is_source_root &&
                    !append_edge(std::nullopt, std::nullopt, std::nullopt, *field_context,
                                 weaker_type_graph_strength(source.path_strength, field.strength),
                                 std::nullopt, field.content_occurrence.has_value(),
                                 SemanticRegularTypeGraphEdgeKind::field_contents))
                    break;
                continue;
            }
            for (const auto point_index : compatible_targets) {
                // Do not intern a target that cannot be connected because the edge budget is already exhausted;
                // otherwise the bounded result would contain an unreachable node with no provenance route.
                if (graph.edges.size() >= query.maximum_edges) {
                    edge_budget_reached = true;
                    break;
                }
                const auto fact_result = model.points_to_facts.read(point_index);
                if (!fact_result) {
                    span.fail(fact_result.error(), "read_regular_type_graph_points_to_fact");
                    return std::unexpected(fact_result.error());
                }
                const auto& fact = *fact_result;
                const auto context = compatible_type_graph_context(*field_context, fact.context_id);
                if (!context)
                    continue;
                const auto strength = weaker_type_graph_strength(
                    weaker_type_graph_strength(source.path_strength, field.strength), fact.strength);
                std::optional<std::uint32_t> target_node;
                if (fact.target_object_group && *fact.target_object_group < model.object_groups.size())
                    target_node = intern_view(*fact.target_object_group, *context, strength);
                if (!append_edge(point_index, target_node, fact.target_object_group, *context, strength,
                                 fact.region_id, fact.target_set_open,
                                 SemanticRegularTypeGraphEdgeKind::points_to_target))
                    break;
            }
            if (edge_budget_reached)
                break;
        }
    }

    if (type_evidence_read_error) {
        span.fail(*type_evidence_read_error, "read_regular_type_graph_type_evidence");
        return std::unexpected(*type_evidence_read_error);
    }

    // Pointer-slot assignability is a type constraint, not a runtime copy edge. Once the regular graph has exposed
    // both pointer values and their represented targets, project only the variance implied by the loaded value's
    // explicit pointee capability. Keeping this pass separate prevents structural subtype constraints from being
    // mistaken for points-to inclusion, exact bits, or nominal type identity.
    struct PointeeRoute final {
        std::uint32_t target_node_index{};
        std::uint32_t points_to_fact_index{};
        std::uint32_t content_occurrence{};
        std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
        SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
        bool target_set_open{true};
    };
    struct FieldTargetRoute final {
        std::uint32_t field_index{};
        PointeeRoute pointee;
    };
    std::map<std::uint32_t, std::vector<PointeeRoute>> pointee_routes_by_value;
    std::map<std::uint32_t, std::vector<std::uint32_t>> type_evidence_by_value;
    std::map<std::pair<std::uint32_t, std::uint32_t>, std::vector<std::uint32_t>>
        type_evidence_by_view_field;
    std::map<std::uint32_t, std::vector<FieldTargetRoute>> pointee_routes_by_view;
    std::vector<std::uint32_t> relation_indexes;
    std::vector<std::uint32_t> indexed_content_occurrences;
    const auto relation_scan_budget = static_cast<std::uint64_t>(query.maximum_type_constraints) * 16U;
    for (const auto& edge : graph.edges) {
        if (!edge.content_occurrence)
            continue;
        const auto occurrence = *edge.content_occurrence;
        indexed_content_occurrences.push_back(occurrence);
        if (edge.kind == SemanticRegularTypeGraphEdgeKind::points_to_target && edge.target_node_index &&
            edge.points_to_fact_index && edge.field_index < model.fields.size()) {
            const PointeeRoute route{*edge.target_node_index, *edge.points_to_fact_index, occurrence,
                                     edge.context_id, edge.strength, edge.target_set_open};
            pointee_routes_by_value[occurrence].push_back(PointeeRoute{
                route.target_node_index, route.points_to_fact_index, route.content_occurrence,
                route.context_id, route.strength, route.target_set_open});
            pointee_routes_by_view[edge.source_node_index].push_back(FieldTargetRoute{edge.field_index, route});
        }
        for (const auto evidence_index : edge.type_evidence_indexes) {
            type_evidence_by_value[occurrence].push_back(evidence_index);
            type_evidence_by_view_field[{edge.source_node_index, edge.field_index}].push_back(evidence_index);
        }
    }
    std::ranges::sort(indexed_content_occurrences);
    indexed_content_occurrences.erase(
        std::unique(indexed_content_occurrences.begin(), indexed_content_occurrences.end()),
        indexed_content_occurrences.end());
    for (const auto occurrence : indexed_content_occurrences) {
        const auto& relation_postings = model.query_index.relations_by_occurrence;
        auto relation = std::lower_bound(
            relation_postings.begin(), relation_postings.end(), SemanticOccurrencePosting{occurrence, 0U},
            [](const SemanticOccurrencePosting& left, const SemanticOccurrencePosting& right) {
                return std::tie(left.occurrence, left.row_index) <
                       std::tie(right.occurrence, right.row_index);
            });
        for (; relation != relation_postings.end() && relation->occurrence == occurrence; ++relation) {
            if (type_constraint_relation_scan_count >= relation_scan_budget) {
                type_constraint_relation_scan_budget_reached = true;
                break;
            }
            ++type_constraint_relation_scan_count;
            relation_indexes.push_back(relation->row_index);
        }
        if (type_constraint_relation_scan_budget_reached)
            break;
    }
    std::ranges::sort(relation_indexes);
    relation_indexes.erase(std::unique(relation_indexes.begin(), relation_indexes.end()), relation_indexes.end());
    for (auto& [occurrence, evidence_indexes] : type_evidence_by_value) {
        (void)occurrence;
        std::ranges::sort(evidence_indexes);
        evidence_indexes.erase(std::unique(evidence_indexes.begin(), evidence_indexes.end()),
                               evidence_indexes.end());
    }
    for (auto& [view_field, evidence_indexes] : type_evidence_by_view_field) {
        (void)view_field;
        std::ranges::sort(evidence_indexes);
        evidence_indexes.erase(std::unique(evidence_indexes.begin(), evidence_indexes.end()),
                               evidence_indexes.end());
    }

    using TypeConstraintKey = std::tuple<std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                         std::uint32_t, std::uint8_t, std::uint32_t, std::uint32_t>;
    std::map<TypeConstraintKey, std::uint32_t> type_constraint_index_by_key;
    const auto append_type_constraint = [&](const PointeeRoute& stored_target,
                                            const PointeeRoute& loaded_target,
                                            std::uint32_t relation_index,
                                            std::uint32_t evidence_index,
                                            std::uint32_t context_id,
                                            SemanticEvidenceStrength strength,
                                            SemanticRegularTypeGraphVarianceKind variance,
                                            std::optional<std::uint32_t> parent_constraint_index = std::nullopt,
                                            std::optional<std::uint32_t> slot_source_field_index = std::nullopt,
                                            std::optional<std::uint32_t> slot_destination_field_index = std::nullopt)
        -> std::optional<std::uint32_t> {
        const bool read_covariance = variance == SemanticRegularTypeGraphVarianceKind::read_covariant;
        const auto& source_target = read_covariance ? stored_target : loaded_target;
        const auto& destination_target = read_covariance ? loaded_target : stored_target;
        const auto root_source_fact = parent_constraint_index ? 0U : source_target.points_to_fact_index;
        const auto root_destination_fact = parent_constraint_index ? 0U : destination_target.points_to_fact_index;
        const auto key = TypeConstraintKey{relation_index, source_target.target_node_index,
                                           destination_target.target_node_index, evidence_index, context_id,
                                           std::to_underlying(variance), root_source_fact, root_destination_fact};
        if (const auto existing = type_constraint_index_by_key.find(key);
            existing != type_constraint_index_by_key.end())
            return existing->second;
        if (graph.type_constraints.size() >= query.maximum_type_constraints) {
            type_constraint_budget_reached = true;
            return std::nullopt;
        }
        SemanticRegularTypeGraphTypeConstraint constraint;
        constraint.source_node_index = source_target.target_node_index;
        constraint.destination_node_index = destination_target.target_node_index;
        constraint.relation_index = relation_index;
        constraint.stored_points_to_fact_index = stored_target.points_to_fact_index;
        constraint.loaded_points_to_fact_index = loaded_target.points_to_fact_index;
        constraint.capability_evidence_index = evidence_index;
        constraint.context_id = context_id;
        constraint.variance = variance;
        constraint.strength = strength;
        constraint.stored_target_set_open = stored_target.target_set_open;
        constraint.loaded_target_set_open = loaded_target.target_set_open;
        constraint.source_points_to_fact_index = source_target.points_to_fact_index;
        constraint.destination_points_to_fact_index = destination_target.points_to_fact_index;
        constraint.parent_constraint_index = parent_constraint_index;
        constraint.source_field_index = read_covariance ? slot_source_field_index : slot_destination_field_index;
        constraint.destination_field_index = read_covariance ? slot_destination_field_index : slot_source_field_index;
        constraint.source_content_occurrence = source_target.content_occurrence;
        constraint.destination_content_occurrence = destination_target.content_occurrence;
        const auto index = static_cast<std::uint32_t>(graph.type_constraints.size());
        graph.type_constraints.push_back(std::move(constraint));
        type_constraint_index_by_key.emplace(key, index);
        return index;
    };

    for (const auto relation_index : relation_indexes) {
        if (relation_index >= model.relations.size())
            continue;
        SemanticRelationFactView relation;
        try {
            relation = model.relations.view(relation_index);
        } catch (const std::exception&) {
            const auto error = Error::make(DiagnosticCode::projection_failure,
                                           "Cannot read a relation used by the bounded type-constraint query");
            span.fail(error, "read_regular_type_graph_type_relation");
            return std::unexpected(error);
        }
        if (relation.kind != SemanticRelationKind::type_assignability ||
            !pointee_routes_by_value.contains(relation.source_occurrence) ||
            !pointee_routes_by_value.contains(relation.destination_occurrence) ||
            !type_evidence_by_value.contains(relation.destination_occurrence))
            continue;

        const auto& stored_targets = pointee_routes_by_value.at(relation.source_occurrence);
        const auto& loaded_targets = pointee_routes_by_value.at(relation.destination_occurrence);
        const auto& evidence_indexes = type_evidence_by_value.at(relation.destination_occurrence);
        for (const auto stored_target : stored_targets) {
            for (const auto loaded_target : loaded_targets) {
                for (const auto evidence_index : evidence_indexes) {
                    if (type_constraint_work_count >= query.maximum_type_constraints) {
                        type_constraint_budget_reached = true;
                        break;
                    }
                    ++type_constraint_work_count;
                    if (evidence_index >= model.type_evidence.size())
                        continue;
                    const auto evidence_result = model.type_evidence.read(evidence_index);
                    if (!evidence_result) {
                        span.fail(evidence_result.error(), "read_regular_type_graph_capability_evidence");
                        return std::unexpected(evidence_result.error());
                    }
                    const auto& evidence = *evidence_result;
                    if (evidence.subject_occurrence != relation.destination_occurrence ||
                        evidence.has_explicit_subject_bits() ||
                        evidence.kind != SemanticTypeKind::data_pointer ||
                        evidence.bound_kind != SemanticTypeBoundKind::upper_requirement ||
                        evidence.pointer_capability == SemanticPointerAccessCapability::none)
                        continue;

                    auto context = compatible_type_graph_context(stored_target.context_id, relation.context_id);
                    if (!context)
                        continue;
                    context = compatible_type_graph_context(*context, loaded_target.context_id);
                    if (!context)
                        continue;
                    context = compatible_type_graph_context(*context, evidence.context_id);
                    if (!context)
                        continue;

                    auto strength = weaker_type_graph_strength(relation.strength, stored_target.strength);
                    strength = weaker_type_graph_strength(strength, loaded_target.strength);
                    strength = weaker_type_graph_strength(strength, evidence.strength);
                    if (stored_target.target_set_open || loaded_target.target_set_open)
                        strength = weaker_type_graph_strength(strength, SemanticEvidenceStrength::may);

                    if (evidence.pointer_capability == SemanticPointerAccessCapability::read_pointee ||
                        evidence.pointer_capability == SemanticPointerAccessCapability::write_pointee) {
                        const auto variance = evidence.pointer_capability ==
                                SemanticPointerAccessCapability::read_pointee
                            ? SemanticRegularTypeGraphVarianceKind::read_covariant
                            : SemanticRegularTypeGraphVarianceKind::write_contravariant;
                        if (!append_type_constraint(stored_target, loaded_target, relation_index, evidence_index,
                                                    *context, strength, variance))
                            break;
                    }
                }
                if (type_constraint_budget_reached)
                    break;
            }
            if (type_constraint_budget_reached)
                break;
        }
        if (type_constraint_budget_reached)
            break;
    }

    struct FieldSlotShape final {
        std::int64_t byte_offset{};
        std::uint32_t access_width_bytes{};
        std::optional<SemanticBitRange> logical_bits;
        std::uint32_t mapping_offset{};
        std::uint32_t mapping_count{};
        std::uint64_t mapping_hash{};
    };
    using FieldSlotKey = std::tuple<std::int64_t, std::uint32_t, bool, std::uint32_t, std::uint32_t,
                                    std::uint32_t, std::uint64_t>;
    std::set<std::uint32_t> graph_field_indexes;
    for (const auto& [node_index, routes] : pointee_routes_by_view) {
        (void)node_index;
        for (const auto& route : routes)
            graph_field_indexes.insert(route.field_index);
    }

    // Retain one compact, query-local copy of each candidate field's packed coordinate map. The hard map-row cap
    // prevents a single graph query from materializing an unbounded payload even when the source fact table is paged.
    std::vector<SemanticBitRangeMapping> recursive_field_mapping_arena;
    std::map<std::uint32_t, FieldSlotShape> field_slot_shapes;
    bool recursive_type_constraint_mapping_budget_reached{};
    for (const auto field_index : graph_field_indexes) {
        bool has_affine_address{};
        std::uint32_t mapping_count{};
        try {
            has_affine_address = model.fields.has_affine_address(field_index);
            mapping_count = model.fields.bit_mapping_count(field_index);
        } catch (const std::exception&) {
            const auto error = Error::make(DiagnosticCode::projection_failure,
                                           "Cannot read a field shape for recursive type-constraint projection");
            span.fail(error, "read_recursive_type_constraint_field_shape");
            return std::unexpected(error);
        }
        if (has_affine_address)
            continue;
        if (mapping_count > semantic_regular_type_graph_maximum_constraint_mapping_rows -
                                recursive_field_mapping_arena.size()) {
            recursive_type_constraint_mapping_budget_reached = true;
            continue;
        }
        SemanticFieldObservationView field;
        try {
            field = model.fields.view(field_index);
        } catch (const std::exception&) {
            const auto error = Error::make(DiagnosticCode::projection_failure,
                                           "Cannot read packed coordinates for recursive type-constraint projection");
            span.fail(error, "read_recursive_type_constraint_field_coordinates");
            return std::unexpected(error);
        }
        if (field.bit_mappings.size() != mapping_count || !field.address_terms.empty() || field.array_stride_bytes)
            continue;
        if (field.access_width_bytes == 0U ||
            field.access_width_bytes > std::numeric_limits<std::uint32_t>::max() / 8U)
            continue;
        const auto access_width_bits = static_cast<std::uint32_t>(field.access_width_bytes * 8U);
        bool valid_coordinates = !field.logical_bits ||
            (field.logical_bits->begin_bit < field.logical_bits->end_bit &&
             field.logical_bits->end_bit <= access_width_bits);
        if (!field.bit_mappings.empty()) {
            valid_coordinates = valid_coordinates && std::ranges::is_sorted(
                field.bit_mappings, [](const auto& left, const auto& right) { return left < right; });
            if (field.bit_mappings.size() == 1U) {
                const auto& mapping = field.bit_mappings.front();
                valid_coordinates = valid_coordinates && field.logical_bits &&
                    mapping.value_bits != mapping.memory_bits && *field.logical_bits == mapping.memory_bits;
            } else {
                valid_coordinates = valid_coordinates && !field.logical_bits;
            }
            for (std::size_t mapping_index = 0U;
                 valid_coordinates && mapping_index < field.bit_mappings.size(); ++mapping_index) {
                const auto& mapping = field.bit_mappings[mapping_index];
                valid_coordinates = mapping.value_bits.begin_bit < mapping.value_bits.end_bit &&
                    mapping.memory_bits.begin_bit < mapping.memory_bits.end_bit &&
                    mapping.value_bits.end_bit - mapping.value_bits.begin_bit ==
                        mapping.memory_bits.end_bit - mapping.memory_bits.begin_bit &&
                    mapping.memory_bits.end_bit <= access_width_bits;
                if (valid_coordinates && mapping_index > 0U) {
                    const auto& previous = field.bit_mappings[mapping_index - 1U];
                    valid_coordinates = previous.value_bits.end_bit == mapping.value_bits.begin_bit;
                    for (std::size_t prior = 0U; valid_coordinates && prior < mapping_index; ++prior) {
                        const auto& prior_mapping = field.bit_mappings[prior];
                        valid_coordinates = prior_mapping.memory_bits.end_bit <= mapping.memory_bits.begin_bit ||
                            mapping.memory_bits.end_bit <= prior_mapping.memory_bits.begin_bit;
                    }
                }
            }
        }
        if (!valid_coordinates)
            continue;

        FieldSlotShape shape;
        shape.byte_offset = field.byte_offset;
        shape.access_width_bytes = field.access_width_bytes;
        shape.logical_bits = field.logical_bits;
        shape.mapping_offset = static_cast<std::uint32_t>(recursive_field_mapping_arena.size());
        shape.mapping_count = mapping_count;
        std::uint64_t hash = 14695981039346656037ULL;
        const auto hash_coordinate = [&](std::uint32_t coordinate) {
            for (unsigned shift = 0U; shift < 32U; shift += 8U) {
                hash ^= static_cast<std::uint8_t>((coordinate >> shift) & 0xffU);
                hash *= 1099511628211ULL;
            }
        };
        for (const auto& mapping : field.bit_mappings) {
            hash_coordinate(mapping.value_bits.begin_bit);
            hash_coordinate(mapping.value_bits.end_bit);
            hash_coordinate(mapping.memory_bits.begin_bit);
            hash_coordinate(mapping.memory_bits.end_bit);
        }
        shape.mapping_hash = hash;
        recursive_field_mapping_arena.insert(recursive_field_mapping_arena.end(),
                                             field.bit_mappings.begin(), field.bit_mappings.end());
        field_slot_shapes.emplace(field_index, shape);
    }

    const auto field_slot_key = [](const FieldSlotShape& shape) {
        return FieldSlotKey{shape.byte_offset, shape.access_width_bytes, shape.logical_bits.has_value(),
                            shape.logical_bits ? shape.logical_bits->begin_bit : 0U,
                            shape.logical_bits ? shape.logical_bits->end_bit : 0U,
                            shape.mapping_count, shape.mapping_hash};
    };
    std::vector<std::map<FieldSlotKey, std::vector<FieldTargetRoute>>> field_routes_by_node(graph.nodes.size());
    for (const auto& [node_index, routes] : pointee_routes_by_view) {
        if (node_index >= field_routes_by_node.size())
            continue;
        auto& slots = field_routes_by_node[node_index];
        for (const auto& route : routes) {
            const auto shape = field_slot_shapes.find(route.field_index);
            if (shape == field_slot_shapes.end())
                continue;
            slots[field_slot_key(shape->second)].push_back(route);
        }
    }

    std::map<std::pair<std::uint32_t, std::uint32_t>, bool> exact_field_pair_checks;
    std::map<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                        std::uint32_t, std::uint32_t, std::uint32_t>, std::uint32_t>
        constraint_dependency_index_by_key;
    bool recursive_type_constraint_work_budget_reached{};
    const auto recursive_type_constraint_work_budget =
        static_cast<std::uint64_t>(query.maximum_type_constraints) * 4U;
    const auto take_recursive_constraint_work = [&]() {
        if (graph.recursive_type_constraint_work_count >= recursive_type_constraint_work_budget) {
            recursive_type_constraint_work_budget_reached = true;
            return false;
        }
        ++graph.recursive_type_constraint_work_count;
        return true;
    };
    const auto append_constraint_dependency = [&](std::uint32_t parent_index, std::uint32_t child_index,
                                                  std::uint32_t source_field_index,
                                                  std::uint32_t destination_field_index,
                                                  const PointeeRoute& slot_source,
                                                  const PointeeRoute& slot_destination,
                                                  std::uint32_t capability_evidence_index,
                                                  std::uint32_t context_id,
                                                  SemanticEvidenceStrength strength,
                                                  SemanticRegularTypeGraphVarianceKind variance) {
        const bool read_covariance = variance == SemanticRegularTypeGraphVarianceKind::read_covariant;
        const auto& normalized_source = read_covariance ? slot_source : slot_destination;
        const auto& normalized_destination = read_covariance ? slot_destination : slot_source;
        const auto& normalized_source_field = read_covariance ? source_field_index : destination_field_index;
        const auto& normalized_destination_field = read_covariance ? destination_field_index : source_field_index;
        const auto key = std::tuple{parent_index, child_index, normalized_source_field,
                                    normalized_destination_field,
                                    normalized_source.points_to_fact_index,
                                    normalized_destination.points_to_fact_index, capability_evidence_index,
                                    context_id};
        if (const auto prior = constraint_dependency_index_by_key.find(key);
            prior != constraint_dependency_index_by_key.end()) {
            auto& dependency = graph.constraint_dependencies[prior->second];
            if (std::to_underlying(strength) < std::to_underlying(dependency.strength))
                dependency.strength = strength;
            return;
        }
        if (graph.constraint_dependencies.size() >= recursive_type_constraint_work_budget) {
            recursive_type_constraint_work_budget_reached = true;
            return;
        }
        const auto dependency_index = static_cast<std::uint32_t>(graph.constraint_dependencies.size());
        graph.constraint_dependencies.push_back(SemanticRegularTypeGraphConstraintDependency{
            parent_index, child_index, normalized_source_field, normalized_destination_field,
            normalized_source.points_to_fact_index, normalized_destination.points_to_fact_index,
            capability_evidence_index, normalized_source.content_occurrence,
            normalized_destination.content_occurrence, context_id, strength});
        constraint_dependency_index_by_key.emplace(key, dependency_index);
    };

    // Child constraints are appended to the same vector and visited by this cursor, yielding a bounded monotone
    // closure. Canonical regular variables let a recursive field route point back to an existing query node instead
    // of expanding an infinite tree; each edge retains the complete local premise handles.
    for (std::uint32_t parent_index = 0U;
         parent_index < graph.type_constraints.size() && !type_constraint_budget_reached &&
         !recursive_type_constraint_work_budget_reached;
         ++parent_index) {
        const auto parent = graph.type_constraints[parent_index];
        if (parent.source_node_index >= field_routes_by_node.size() ||
            parent.destination_node_index >= field_routes_by_node.size())
            continue;
        const auto& source_slots = field_routes_by_node[parent.source_node_index];
        const auto& destination_slots = field_routes_by_node[parent.destination_node_index];
        const auto& evidence_postings = type_evidence_by_view_field;
        for (const auto& [slot_key, source_routes] : source_slots) {
            const auto destination_slot = destination_slots.find(slot_key);
            if (destination_slot == destination_slots.end())
                continue;
            for (const auto& source_route : source_routes) {
                const auto destination_shape = field_slot_shapes.find(destination_slot->second.front().field_index);
                const auto source_shape = field_slot_shapes.find(source_route.field_index);
                if (source_shape == field_slot_shapes.end() || destination_shape == field_slot_shapes.end())
                    continue;
                for (const auto& destination_route : destination_slot->second) {
                    if (!take_recursive_constraint_work())
                        break;
                    const auto field_pair = std::pair{source_route.field_index, destination_route.field_index};
                    auto exact_pair = exact_field_pair_checks.find(field_pair);
                    if (exact_pair == exact_field_pair_checks.end()) {
                        const auto& source_field_map = source_shape->second;
                        const auto& destination_field_map = destination_shape->second;
                        const auto source_mappings = std::span<const SemanticBitRangeMapping>{
                            recursive_field_mapping_arena}.subspan(source_field_map.mapping_offset,
                                                                    source_field_map.mapping_count);
                        const auto destination_mappings = std::span<const SemanticBitRangeMapping>{
                            recursive_field_mapping_arena}.subspan(destination_field_map.mapping_offset,
                                                                    destination_field_map.mapping_count);
                        exact_pair = exact_field_pair_checks.emplace(
                            field_pair, std::ranges::equal(source_mappings, destination_mappings)).first;
                    }
                    if (!exact_pair->second)
                        continue;

                    auto context = compatible_type_graph_context(parent.context_id,
                                                                 source_route.pointee.context_id);
                    if (!context)
                        continue;
                    context = compatible_type_graph_context(*context, destination_route.pointee.context_id);
                    if (!context)
                        continue;
                    const auto evidence_rows = evidence_postings.find(
                        {parent.destination_node_index, destination_route.field_index});
                    if (evidence_rows == evidence_postings.end())
                        continue;
                    for (const auto evidence_index : evidence_rows->second) {
                        if (!take_recursive_constraint_work())
                            break;
                        if (evidence_index >= model.type_evidence.size())
                            continue;
                        const auto evidence_result = model.type_evidence.read(evidence_index);
                        if (!evidence_result) {
                            span.fail(evidence_result.error(), "read_recursive_type_constraint_capability");
                            return std::unexpected(evidence_result.error());
                        }
                        const auto& evidence = *evidence_result;
                        if (evidence.subject_occurrence != destination_route.pointee.content_occurrence ||
                            evidence.has_explicit_subject_bits() ||
                            evidence.kind != SemanticTypeKind::data_pointer ||
                            evidence.bound_kind != SemanticTypeBoundKind::upper_requirement ||
                            evidence.pointer_capability == SemanticPointerAccessCapability::none ||
                            evidence.bit_width == 0U)
                            continue;
                        const auto field_value_width_matches = [&](const FieldSlotShape& shape) {
                            if (shape.mapping_count == 0U)
                                return shape.logical_bits
                                    ? shape.logical_bits->end_bit <= evidence.bit_width
                                    : shape.access_width_bytes <= std::numeric_limits<std::uint32_t>::max() / 8U &&
                                          shape.access_width_bytes * 8U == evidence.bit_width;
                            const auto mappings = std::span<const SemanticBitRangeMapping>{
                                recursive_field_mapping_arena}.subspan(shape.mapping_offset, shape.mapping_count);
                            return std::ranges::all_of(mappings, [&](const SemanticBitRangeMapping& mapping) {
                                return mapping.value_bits.end_bit <= evidence.bit_width;
                            });
                        };
                        if (!field_value_width_matches(source_shape->second) ||
                            !field_value_width_matches(destination_shape->second))
                            continue;
                        const auto evidence_context =
                            compatible_type_graph_context(*context, evidence.context_id);
                        if (!evidence_context)
                            continue;

                        auto strength = weaker_type_graph_strength(parent.strength, source_route.pointee.strength);
                        strength = weaker_type_graph_strength(strength, destination_route.pointee.strength);
                        strength = weaker_type_graph_strength(strength, evidence.strength);
                        if (source_route.pointee.target_set_open || destination_route.pointee.target_set_open)
                            strength = weaker_type_graph_strength(strength, SemanticEvidenceStrength::may);
                        const auto variance = evidence.pointer_capability ==
                                SemanticPointerAccessCapability::read_pointee
                            ? SemanticRegularTypeGraphVarianceKind::read_covariant
                            : SemanticRegularTypeGraphVarianceKind::write_contravariant;
                        const auto child_index = append_type_constraint(
                            source_route.pointee, destination_route.pointee, parent.relation_index, evidence_index,
                            *evidence_context, strength, variance, parent_index, source_route.field_index,
                            destination_route.field_index);
                        if (!child_index)
                            break;
                        append_constraint_dependency(parent_index, *child_index, source_route.field_index,
                                                     destination_route.field_index, source_route.pointee,
                                                     destination_route.pointee, evidence_index, *evidence_context, strength,
                                                     variance);
                        if (type_constraint_budget_reached || recursive_type_constraint_work_budget_reached)
                            break;
                    }
                    if (type_constraint_budget_reached || recursive_type_constraint_work_budget_reached)
                        break;
                }
                if (type_constraint_budget_reached || recursive_type_constraint_work_budget_reached)
                    break;
            }
            if (type_constraint_budget_reached || recursive_type_constraint_work_budget_reached)
                break;
        }
    }
    if (type_constraint_relation_scan_budget_reached)
        type_constraint_budget_reached = true;
    if (recursive_type_constraint_mapping_budget_reached)
        append_truncation_reason("recursive_type_constraint_mapping_budget");
    if (recursive_type_constraint_work_budget_reached)
        append_truncation_reason("recursive_type_constraint_work_budget");

    if (!model.complete)
        append_truncation_reason("source_model_partial");
    if (node_budget_reached)
        append_truncation_reason("node_budget");
    if (edge_budget_reached)
        append_truncation_reason("edge_budget");
    if (type_evidence_budget_reached)
        append_truncation_reason("type_evidence_budget");
    if (type_constraint_budget_reached)
        append_truncation_reason("type_constraint_budget");
    graph.complete = graph.truncation_reason.empty();
    identify_recursive_type_graph_components(graph);
    identify_recursive_type_constraint_components(graph);
    identify_recursive_constraint_equation_components(graph);
    const auto read_covariant_constraint_count = std::ranges::count(
        graph.type_constraints, SemanticRegularTypeGraphVarianceKind::read_covariant,
        &SemanticRegularTypeGraphTypeConstraint::variance);
    const auto write_contravariant_constraint_count = std::ranges::count(
        graph.type_constraints, SemanticRegularTypeGraphVarianceKind::write_contravariant,
        &SemanticRegularTypeGraphTypeConstraint::variance);
    span.attribute("class_recovery.regular_type_graph_node_count",
                   static_cast<std::int64_t>(graph.nodes.size()));
    span.attribute("class_recovery.regular_type_graph_edge_count",
                   static_cast<std::int64_t>(graph.edges.size()));
    span.attribute("class_recovery.regular_type_graph_attached_type_evidence_count",
                   static_cast<std::int64_t>(graph.attached_type_evidence_count));
    graph.type_constraint_count = static_cast<std::uint32_t>(graph.type_constraints.size());
    graph.recursive_type_constraint_mapping_row_count =
        static_cast<std::uint32_t>(recursive_field_mapping_arena.size());
    span.attribute("class_recovery.regular_type_graph_type_constraint_count",
                   static_cast<std::int64_t>(graph.type_constraint_count));
    span.attribute("class_recovery.regular_type_graph_read_covariant_constraint_count",
                   static_cast<std::int64_t>(read_covariant_constraint_count));
    span.attribute("class_recovery.regular_type_graph_write_contravariant_constraint_count",
                   static_cast<std::int64_t>(write_contravariant_constraint_count));
    span.attribute("class_recovery.regular_type_graph_type_constraint_work_count",
                   static_cast<std::int64_t>(type_constraint_work_count));
    span.attribute("class_recovery.regular_type_graph_type_constraint_relation_scan_count",
                   static_cast<std::int64_t>(type_constraint_relation_scan_count));
    span.attribute("class_recovery.regular_type_graph_recursive_component_count",
                   static_cast<std::int64_t>(graph.recursive_component_count));
    span.attribute("class_recovery.regular_type_graph_recursive_type_constraint_component_count",
                   static_cast<std::int64_t>(graph.recursive_type_constraint_component_count));
    span.attribute("class_recovery.regular_type_graph_constraint_dependency_count",
                   static_cast<std::int64_t>(graph.constraint_dependencies.size()));
    span.attribute("class_recovery.regular_type_graph_recursive_constraint_equation_component_count",
                   static_cast<std::int64_t>(graph.recursive_constraint_equation_component_count));
    span.attribute("class_recovery.regular_type_graph_recursive_type_constraint_work_count",
                   static_cast<std::int64_t>(graph.recursive_type_constraint_work_count));
    span.attribute("class_recovery.regular_type_graph_recursive_type_constraint_mapping_row_count",
                   static_cast<std::int64_t>(graph.recursive_type_constraint_mapping_row_count));
    span.attribute("class_recovery.regular_type_graph_traversed_state_count",
                   static_cast<std::int64_t>(graph.traversed_group_states));
    span.attribute("class_recovery.regular_type_graph_truncation_reason",
                   graph.truncation_reason.empty() ? std::string{"none"} : graph.truncation_reason);
    span.attribute("class_recovery.regular_type_graph_complete", graph.complete);
    if (graph.recursive_component_count != 0U || graph.recursive_type_constraint_component_count != 0U ||
        graph.recursive_constraint_equation_component_count != 0U || graph.type_constraint_count != 0U ||
        !graph.complete) {
        telemetry::log_required(
            telemetry::Severity::info, "class_recovery",
            "Built a finite contextual type-shape graph",
            std::array{telemetry::Field{"node_count", static_cast<std::int64_t>(graph.nodes.size())},
                       telemetry::Field{"edge_count", static_cast<std::int64_t>(graph.edges.size())},
                       telemetry::Field{"attached_type_evidence_count",
                                        static_cast<std::int64_t>(graph.attached_type_evidence_count)},
                       telemetry::Field{"type_constraint_count",
                                        static_cast<std::int64_t>(graph.type_constraint_count)},
                       telemetry::Field{"read_covariant_constraint_count",
                                        static_cast<std::int64_t>(read_covariant_constraint_count)},
                       telemetry::Field{"write_contravariant_constraint_count",
                                        static_cast<std::int64_t>(write_contravariant_constraint_count)},
                       telemetry::Field{"type_constraint_work_count",
                                        static_cast<std::int64_t>(type_constraint_work_count)},
                       telemetry::Field{"type_constraint_relation_scan_count",
                                        static_cast<std::int64_t>(type_constraint_relation_scan_count)},
                       telemetry::Field{"recursive_component_count",
                                        static_cast<std::int64_t>(graph.recursive_component_count)},
                       telemetry::Field{"recursive_type_constraint_component_count",
                                        static_cast<std::int64_t>(
                                            graph.recursive_type_constraint_component_count)},
                       telemetry::Field{"constraint_dependency_count",
                                        static_cast<std::int64_t>(graph.constraint_dependencies.size())},
                       telemetry::Field{"recursive_constraint_equation_component_count",
                                        static_cast<std::int64_t>(
                                            graph.recursive_constraint_equation_component_count)},
                       telemetry::Field{"recursive_type_constraint_work_count",
                                        static_cast<std::int64_t>(graph.recursive_type_constraint_work_count)},
                       telemetry::Field{"recursive_type_constraint_mapping_row_count",
                                        static_cast<std::int64_t>(
                                            graph.recursive_type_constraint_mapping_row_count)},
                       telemetry::Field{"complete", graph.complete},
                       telemetry::Field{"truncation_reason",
                                        graph.truncation_reason.empty() ? std::string{"none"}
                                                                        : graph.truncation_reason}});
    }
    span.result(graph.complete ? "ok" : "partial");
    return graph;
}

} // namespace recode::services::class_recovery::detail
