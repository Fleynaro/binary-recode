// Module purpose: This integration suite checks that object-view and points-to evidence can be queried as a finite
// recursive type-shape graph. It builds the evidence from Low P-code, verifies a stack-local self-reference remains
// an explicit graph cycle, and records the result beside the ordinary semantic and Global DFG reports.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.regular_type_graph_tests;

import std;
import recode.core.abi_calling_convention;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.pcode_opcode;
import recode.runtime.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::regular_type_graph_tests {

using namespace recode::core::contracts;
using recode::core::PcodeOpcode;
namespace telemetry = recode::runtime::telemetry;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Builds Low P-code that stores an input Node pointer into its own next field and dereferences that link.
/// @param entry Function entry address anchoring all unique-space operation outputs.
/// @return Function graph input containing only machine operations and an established Microsoft x64 ABI profile.
/// @invariants The self-reference comes from storing the exact input pointer used for field addressing.
[[nodiscard]] GlobalDfgFunctionInput self_linked_stack_node_fixture(std::uint64_t entry) {
    const std::string name{"self_linked_stack_node"};
    const auto object = storage("register", 0x08U, 8U);
    const auto next_slot = storage("unique", entry + 0x108U, 8U);
    const auto next_value = storage("unique", entry + 0x110U, 8U);
    const auto value_address = storage("unique", entry + 0x118U, 8U);
    const auto value = storage("unique", entry + 0x120U, 8U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, next_slot, {object, storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), next_slot, object}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::load, next_value,
                      {storage("const", 1U, 8U), next_slot}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::int_add, value_address,
                      {next_value, storage("const", 0x10U, 8U)})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::load, value,
                      {storage("const", 1U, 8U), value_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Returns a readable byte offset for the graph's field-slot labels.
/// @param offset Signed owner-relative byte offset recovered from one memory operation.
/// @return Stable decimal displacement with an explicit sign.
[[nodiscard]] std::string graph_offset_label(std::int64_t offset) {
    return offset >= 0 ? "+" + std::to_string(offset) : std::to_string(offset);
}

/// Makes contextual state labels distinguish repeated views without exposing process-local pointers or addresses.
/// @param context_id Dense model context ID, or UINT32_MAX when the route has no contextual qualifier.
/// @return Mermaid-safe context label suitable for a report node or edge.
[[nodiscard]] std::string graph_context_label(std::uint32_t context_id) {
    return context_id == std::numeric_limits<std::uint32_t>::max()
        ? "context any"
        : "context C" + std::to_string(context_id);
}

/// Resolves an occurrence handle to its local node kind and ID for visual provenance labels.
/// @param model Semantic generation owning the occurrence and function manifest.
/// @param occurrence_index Dense occurrence index, expected to belong to this model generation.
/// @return Bounded label containing the function-manifest index and function-local node identity.
[[nodiscard]] std::string graph_occurrence_label(const ProgramSemanticModel& model,
                                                 std::uint32_t occurrence_index) {
    if (occurrence_index >= model.occurrences.size())
        return "occurrence O" + std::to_string(occurrence_index);
    const auto& occurrence = model.occurrences[occurrence_index];
    const auto kind = occurrence.kind == SemanticNodeKind::value ? "V" : "O";
    return "occurrence O" + std::to_string(occurrence_index) + " / function F" +
           std::to_string(occurrence.function_index) + " / local " + kind + std::to_string(occurrence.local_id);
}

/// Renders the finite recursive graph as Mermaid while retaining its field and points-to provenance handles.
/// @param model Semantic generation that owns every group, occurrence, field, and points-to row.
/// @param graph Bounded graph returned by the public service query.
/// @return Markdown section with a parse-safe Mermaid diagram and an explicit interpretation caveat.
[[nodiscard]] std::string render_regular_type_graph_section(
    const ProgramSemanticModel& model, const SemanticRegularTypeGraph& graph) {
    std::ostringstream output;
    output << "## Finite recursive type-shape graph\n\n"
              "Each box is a candidate object view, not a nominal type declaration. Field nodes retain the exact "
              "memory observation; value nodes retain the stored or loaded contents; points-to arrows refer to "
              "candidate views without merging their identity. A cycle is represented by a reference to an already "
              "drawn node, so recursive shapes remain finite.\n\n"
           << "Graph status: **" << (graph.complete ? "complete evidence slice" : "partial evidence slice")
           << "**; nodes: " << graph.nodes.size() << "; field routes: " << graph.edges.size()
           << "; recursive components: " << graph.recursive_component_count;
    if (!graph.truncation_reason.empty())
        output << "; frontier: " << graph.truncation_reason;
    output << ".\n\n" << std::string(3U, static_cast<char>(96)) << "mermaid\ngraph TD\n";

    for (std::uint32_t node_index = 0U; node_index < graph.nodes.size(); ++node_index) {
        const auto& node = graph.nodes[node_index];
        output << "  G" << node_index << "[\"candidate object view G" << node.object_group_id << "<br/>"
               << graph_context_label(node.context_id);
        if (node.recursive_component)
            output << "<br/>recursive component R" << *node.recursive_component;
        output << "\"]\n";
    }
    for (std::uint32_t edge_index = 0U; edge_index < graph.edges.size(); ++edge_index) {
        const auto& edge = graph.edges[edge_index];
        if (edge.source_node_index >= graph.nodes.size() || edge.field_index >= model.fields.size())
            continue;
        const auto& field = model.fields[edge.field_index];
        output << "  F" << edge_index << "[\"field " << graph_offset_label(field.byte_offset) << " B / "
               << field.access_width_bytes << " B access<br/>" << (field.is_write ? "WRITE" : "READ")
               << " / " << graph_occurrence_label(model, field.operation_occurrence) << "<br/>"
               << graph_context_label(edge.context_id) << " / "
               << (edge.strength == SemanticEvidenceStrength::must ? "must" :
                   edge.strength == SemanticEvidenceStrength::may ? "may" :
                   edge.strength == SemanticEvidenceStrength::hypothesis ? "hypothesis" : "unknown");
        if (field.logical_bits)
            output << "<br/>logical bits " << field.logical_bits->begin_bit << ".." << field.logical_bits->end_bit;
        output << "\"]\n"
               << "  G" << edge.source_node_index << " -->|owns| F" << edge_index << "\n";
        if (edge.content_occurrence) {
            output << "  V" << *edge.content_occurrence << "[\"contents "
                   << graph_occurrence_label(model, *edge.content_occurrence) << "\"]\n"
                   << "  F" << edge_index << " -->|contents| V" << *edge.content_occurrence << "\n";
        }
        if (edge.kind == SemanticRegularTypeGraphEdgeKind::same_root_value &&
            edge.target_node_index && *edge.target_node_index < graph.nodes.size() &&
            edge.content_occurrence) {
            const auto arrow = edge.strength == SemanticEvidenceStrength::must ? " -->|" : " -.->|";
            output << "  V" << *edge.content_occurrence << arrow << "same owner-root pointer value| G"
                   << *edge.target_node_index << "\n";
        } else if (edge.points_to_fact_index && edge.target_node_index &&
            *edge.target_node_index < graph.nodes.size() && edge.content_occurrence) {
            const auto relation = edge.strength == SemanticEvidenceStrength::must ? "points to must"
                : edge.strength == SemanticEvidenceStrength::may ? "points to may"
                : edge.strength == SemanticEvidenceStrength::hypothesis ? "points to hypothesis"
                : "points to unknown";
            const auto arrow = edge.strength == SemanticEvidenceStrength::must ? " -->|" : " -.->|";
            output << "  V" << *edge.content_occurrence << arrow << relation
                   << " region " << (edge.target_region_id ? std::to_string(*edge.target_region_id) : "unknown")
                   << "| G" << *edge.target_node_index << "\n";
        } else if (edge.target_object_group && !edge.target_node_index) {
            output << "  T" << edge_index << "[\"candidate group " << *edge.target_object_group
                   << " omitted by node budget";
            if (edge.target_region_id)
                output << "<br/>region " << *edge.target_region_id;
            output << "\"]\n";
            if (edge.content_occurrence)
                output << "  V" << *edge.content_occurrence << " -.->|truncated target| T" << edge_index << "\n";
        } else if (edge.points_to_fact_index && edge.target_region_id && edge.content_occurrence) {
            output << "  R" << *edge.target_region_id << "[target region " << *edge.target_region_id
                   << " not expanded as an object view]\n"
                   << "  V" << *edge.content_occurrence << " -.->|open or unresolved target| R"
                   << *edge.target_region_id << "\n";
        }
    }
    output << std::string(3U, static_cast<char>(96)) << "\n\n"
              "Repeated field routes retain separate operation and context provenance; they are not silently "
              "collapsed into one declaration. The graph is a finite representation of observed shape and inclusion "
              "evidence. Recursive edges do not "
              "by themselves prove that every object in the candidate views has one source-language class type.\n";
    return output.str();
}

/// Verifies self-referential object views are represented by finite graph back-references with machine provenance.
/// The same ABI input pointer is stored into the node's pointer field and later used through that field, so a
/// recovered self-edge is supported by a real STORE and points-to fact rather than by shape-only unification.
TEST(ClassRecoveryRegularTypeGraph, PreservesSelfPointerAsFiniteRecursiveReference) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0x9c0000U;
    auto input = self_linked_stack_node_fixture(entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto model_result = semantic_service->build(*global_dfg, "regular-recursive-self-linked-node-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto stored_self_link = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.is_write && field.byte_offset == 8 && field.content_occurrence &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == 0U;
    });
    ASSERT_NE(stored_self_link, model.fields.end())
        << "The exact self-pointer STORE must remain an owned +8-byte field observation.";

    const auto queried = semantic_service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{stored_self_link->owner_group});
    ASSERT_TRUE(queried) << queried.error().message;
    const auto& type_graph = *queried;
    ASSERT_LT(type_graph.root_node_index, type_graph.nodes.size());
    EXPECT_TRUE(std::ranges::any_of(type_graph.edges, [&](const SemanticRegularTypeGraphEdge& edge) {
        return edge.field_index == static_cast<std::uint32_t>(stored_self_link - model.fields.begin()) &&
               edge.kind == SemanticRegularTypeGraphEdgeKind::same_root_value &&
               edge.target_object_group == stored_self_link->owner_group && edge.target_node_index &&
               *edge.target_node_index == edge.source_node_index &&
               type_graph.nodes[edge.source_node_index].object_group_id == stored_self_link->owner_group;
    })) << "The field content's possible target must point back to its containing candidate view.";
    EXPECT_TRUE(std::ranges::any_of(type_graph.edges, [&](const SemanticRegularTypeGraphEdge& edge) {
        return edge.field_index == static_cast<std::uint32_t>(stored_self_link - model.fields.begin()) &&
               edge.kind == SemanticRegularTypeGraphEdgeKind::points_to_target && edge.target_set_open &&
               edge.target_region_id.has_value() && !edge.target_object_group;
    })) << "An open abstract target remains a separate uncertainty edge beside the exact root-value cycle.";
    EXPECT_GE(type_graph.recursive_component_count, 1U);
    EXPECT_TRUE(std::ranges::any_of(type_graph.nodes, [&](const SemanticRegularTypeGraphNode& node) {
        return node.object_group_id == stored_self_link->owner_group && node.recursive_component.has_value();
    })) << "The contextual state that closes the cycle is marked recursive even when the query root is unqualified.";
    EXPECT_FALSE(type_graph.complete);
    EXPECT_EQ(type_graph.truncation_reason, "source_model_partial");

    const std::vector<SemanticReportFunction> report_functions{
        {input, *graph_result,
         "struct Node { Node *next; unsigned long long value; };\n"
         "void initialize(Node *p) { p->next = p; observe(p->next->value); }"}};
    const auto graph_section = render_regular_type_graph_section(model, type_graph);
    verify_semantic_reports(
        *global_dfg, "RegularRecursiveTypeGraphSelfPointer",
    "An input object pointer is stored into its own pointer field, then the resulting link is dereferenced. "
        "The regular type-shape query must terminate with a finite reference cycle and preserve exact field and "
        "field and unresolved points-to provenance.",
        report_functions, model,
        {"The +8-byte pointer field records a STORE whose value is the same input pointer used by the field.",
         "The query materializes that exact root-value reference as a finite back-edge and keeps the open target set "
         "as a separate unresolved points-to route."},
        {"The cycle is a recursive candidate shape; it is not an unconditional nominal-class or layout-equality claim."},
        {"The graph expansion does not clone nodes indefinitely while following the self-pointer."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true, graph_section);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.regular_type_graph_recursive_component_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               });
    })) << "A recursive query must report its bounded SCC result in aggregate trace attributes.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Built a finite contextual type-shape graph";
    })) << "Recursive graph materialization emits one aggregate lifecycle log without binary payloads.";
}

/// Checks that node and edge limits preserve a visible frontier instead of returning an incomplete-looking graph.
/// A synthetic pointer field targets a second candidate group, while a sibling field ensures the edge budget can be
/// reached after at least one route has been retained; the test also verifies zero remains an invalid hard limit.
TEST(ClassRecoveryRegularTypeGraph, ReportsNodeAndEdgeBudgetFrontiersAndRejectsZeroBudget) {
    telemetry::SpanCaptureScope spans;
    auto service = recode::services::class_recovery::make_class_recovery_service();
    ProgramSemanticModel model;
    model.model_id = "synthetic-regular-type-budget-model";
    model.complete = true;
    SemanticObjectGroup group;
    group.id = 0U;
    model.object_groups.push_back(group);
    SemanticObjectGroup target_group;
    target_group.id = 1U;
    model.object_groups.push_back(target_group);
    model.occurrences.push_back(SemanticOccurrence{});
    SemanticPointsToFact points_to;
    points_to.pointer_occurrence = 0U;
    points_to.region_id = 7U;
    points_to.target_object_group = 1U;
    points_to.strength = SemanticEvidenceStrength::must;
    points_to.target_set_open = false;
    model.points_to_facts.push_back(points_to);
    for (std::uint32_t index = 0U; index < 2U; ++index) {
        SemanticFieldObservation field;
        field.owner_group = 0U;
        field.byte_offset = static_cast<std::int64_t>(index * 8U);
        field.access_width_bytes = 8U;
        if (index == 0U)
            field.content_occurrence = 0U;
        model.fields.push_back(field);
    }
    rebuild_semantic_query_index(model);

    const auto bounded = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 4U, 1U});
    ASSERT_TRUE(bounded) << bounded.error().message;
    EXPECT_FALSE(bounded->complete);
    EXPECT_EQ(bounded->truncation_reason, "edge_budget");
    EXPECT_EQ(bounded->edges.size(), 1U);
    EXPECT_EQ(bounded->traversed_group_states, 1U);
    EXPECT_EQ(bounded->nodes.size(), 2U);

    const auto node_limited = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 1U, 8U});
    ASSERT_TRUE(node_limited) << node_limited.error().message;
    EXPECT_FALSE(node_limited->complete);
    EXPECT_EQ(node_limited->truncation_reason, "node_budget");
    EXPECT_EQ(node_limited->nodes.size(), 1U);
    EXPECT_TRUE(std::ranges::any_of(node_limited->edges, [](const SemanticRegularTypeGraphEdge& edge) {
        return edge.kind == SemanticRegularTypeGraphEdgeKind::points_to_target &&
               edge.target_object_group == 1U && !edge.target_node_index && edge.target_region_id == 7U;
    })) << "The edge must expose the known but unexpanded candidate group and its source region.";

    const auto invalid = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 1U, 0U});
    EXPECT_FALSE(invalid);
    EXPECT_EQ(invalid.error().code, recode::core::DiagnosticCode::invalid_argument);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" && span.outcome == "error";
    })) << "Rejected budgets remain visible in the query span instead of silently changing bounds.";
}

} // namespace recode::services::class_recovery::regular_type_graph_tests
