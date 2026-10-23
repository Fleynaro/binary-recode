// Module purpose: This module projects existing object-view, field-slot, and points-to facts into a bounded finite
// graph suitable for recursive type reasoning. It preserves contextual alternatives and explicit reference edges
// without asserting nominal type or runtime-object equality from shape similarity.
export module recode.service.class_recovery.regular_type_graph;

import std;
import recode.core.contracts.class_recovery;
import recode.core.diagnostics;
import recode.runtime.telemetry;

namespace recode::services::class_recovery::detail {

using namespace recode::core::contracts;
using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::Result;
namespace telemetry = recode::runtime::telemetry;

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

} // namespace

/// Builds a bounded regular graph from candidate object views and their field-backed points-to facts.
/// @param model Immutable semantic generation containing the authoritative view, field, and inclusion tables.
/// @param query Root group, optional route context, and strict graph expansion budgets.
/// @return A finite graph with explicit recursive references and local provenance handles.
/// @errors Returns invalid_argument when the root, context, or configured hard bounds are invalid.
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
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    if (model.model_id.empty() || model.query_index.model_id != model.model_id ||
        query.root_group >= model.object_groups.size() ||
        (query.context_id != no_context && query.context_id >= model.contexts.size()) ||
        query.maximum_nodes == 0U ||
        query.maximum_nodes > semantic_regular_type_graph_maximum_node_budget ||
        query.maximum_edges == 0U ||
        query.maximum_edges > semantic_regular_type_graph_maximum_edge_budget ||
        query.maximum_type_evidence == 0U ||
        query.maximum_type_evidence > semantic_regular_type_graph_maximum_type_evidence_budget)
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
                    const auto& fact = model.points_to_facts[point->row_index];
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
                        const auto& fact = model.type_evidence[evidence->row_index];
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
                const auto& fact = model.points_to_facts[point_index];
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

    if (!model.complete)
        append_truncation_reason("source_model_partial");
    if (node_budget_reached)
        append_truncation_reason("node_budget");
    if (edge_budget_reached)
        append_truncation_reason("edge_budget");
    if (type_evidence_budget_reached)
        append_truncation_reason("type_evidence_budget");
    graph.complete = graph.truncation_reason.empty();
    identify_recursive_type_graph_components(graph);
    span.attribute("class_recovery.regular_type_graph_node_count",
                   static_cast<std::int64_t>(graph.nodes.size()));
    span.attribute("class_recovery.regular_type_graph_edge_count",
                   static_cast<std::int64_t>(graph.edges.size()));
    span.attribute("class_recovery.regular_type_graph_attached_type_evidence_count",
                   static_cast<std::int64_t>(graph.attached_type_evidence_count));
    span.attribute("class_recovery.regular_type_graph_recursive_component_count",
                   static_cast<std::int64_t>(graph.recursive_component_count));
    span.attribute("class_recovery.regular_type_graph_traversed_state_count",
                   static_cast<std::int64_t>(graph.traversed_group_states));
    span.attribute("class_recovery.regular_type_graph_truncation_reason",
                   graph.truncation_reason.empty() ? std::string{"none"} : graph.truncation_reason);
    span.attribute("class_recovery.regular_type_graph_complete", graph.complete);
    if (graph.recursive_component_count != 0U || !graph.complete) {
        telemetry::log_required(
            telemetry::Severity::info, "class_recovery",
            "Built a finite contextual type-shape graph",
            std::array{telemetry::Field{"node_count", static_cast<std::int64_t>(graph.nodes.size())},
                       telemetry::Field{"edge_count", static_cast<std::int64_t>(graph.edges.size())},
                       telemetry::Field{"attached_type_evidence_count",
                                        static_cast<std::int64_t>(graph.attached_type_evidence_count)},
                       telemetry::Field{"recursive_component_count",
                                        static_cast<std::int64_t>(graph.recursive_component_count)},
                       telemetry::Field{"complete", graph.complete},
                       telemetry::Field{"truncation_reason",
                                        graph.truncation_reason.empty() ? std::string{"none"}
                                                                        : graph.truncation_reason}});
    }
    span.result(graph.complete ? "ok" : "partial");
    return graph;
}

} // namespace recode::services::class_recovery::detail
