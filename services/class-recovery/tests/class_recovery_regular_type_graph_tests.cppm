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
    const auto incremented_value = storage("unique", entry + 0x128U, 8U);
    const auto adjusted_slot = storage("unique", entry + 0x130U, 8U);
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
            operation(PcodeOpcode::int_add, incremented_value, {value, storage("const", 1U, 8U)})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::int_add, adjusted_slot,
                      {object, storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), adjusted_slot, incremented_value}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::return_op, std::nullopt, {incremented_value}), return_flow()),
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

/// Names the machine interpretation category carried by one type-use fact without formatting a source declaration.
/// @param kind Contract enum stored on the type-evidence row.
/// @return Stable short label safe for a Markdown Mermaid node.
[[nodiscard]] std::string_view graph_type_kind_label(SemanticTypeKind kind) {
    switch (kind) {
    case SemanticTypeKind::unknown_bits: return "unknown bits";
    case SemanticTypeKind::integer: return "integer use";
    case SemanticTypeKind::floating_point: return "floating point use";
    case SemanticTypeKind::data_pointer: return "data pointer use";
    case SemanticTypeKind::code_pointer: return "code pointer use";
    case SemanticTypeKind::vector_value: return "vector use";
    case SemanticTypeKind::aggregate: return "aggregate use";
    case SemanticTypeKind::boolean_value: return "boolean use";
    }
    return "unrecognized type use";
}

/// Names the direction of a machine type constraint while retaining legacy snapshot semantics explicitly.
/// @param bound Directional bound recorded with the evidence.
/// @return Stable short label suitable for a report annotation.
[[nodiscard]] std::string_view graph_type_bound_label(SemanticTypeBoundKind bound) {
    switch (bound) {
    case SemanticTypeBoundKind::legacy_symmetric: return "legacy symmetric";
    case SemanticTypeBoundKind::lower_alternative: return "lower alternative";
    case SemanticTypeBoundKind::upper_requirement: return "upper requirement";
    }
    return "unrecognized bound";
}

/// Names a pointee access effect demanded by a use, separate from the pointer's data-address interpretation.
/// @param capability Pointee capability recorded by the type-use row.
/// @return Stable short label; none is rendered as no pointee access effect.
[[nodiscard]] std::string_view graph_pointer_capability_label(SemanticPointerAccessCapability capability) {
    switch (capability) {
    case SemanticPointerAccessCapability::none: return "no pointee effect";
    case SemanticPointerAccessCapability::read_pointee: return "reads pointee";
    case SemanticPointerAccessCapability::write_pointee: return "writes pointee";
    }
    return "unrecognized pointee effect";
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
              "candidate views without merging their identity. Dashed type-use arrows are annotations on a value, "
              "not value transfers; the connected field route supplies their context and certainty. A cycle is "
              "represented by a reference to an already drawn node, so recursive shapes remain finite.\n\n"
           << "Graph status: **" << (graph.complete ? "complete evidence slice" : "partial evidence slice")
           << "**; nodes: " << graph.nodes.size() << "; field routes: " << graph.edges.size()
           << "; type-use fact links: " << graph.attached_type_evidence_count
           << "; recursive components: " << graph.recursive_component_count;
    if (!graph.truncation_reason.empty())
        output << "; frontier: " << graph.truncation_reason;
    output << ".\n\n" << std::string(3U, static_cast<char>(96)) << "mermaid\ngraph TD\n";
    std::set<std::uint32_t> rendered_type_evidence_nodes;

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
            for (std::uint32_t evidence_ordinal = 0U;
                 evidence_ordinal < edge.type_evidence_indexes.size(); ++evidence_ordinal) {
                const auto evidence_index = edge.type_evidence_indexes[evidence_ordinal];
                if (evidence_index >= model.type_evidence.size())
                    continue;
                const auto& evidence = model.type_evidence[evidence_index];
                // One model fact can annotate several repeated memory routes; share its node while keeping each
                // route-specific link so the picture stays readable without losing provenance multiplicity.
                const auto annotation_id = "TE" + std::to_string(evidence_index);
                const auto strength = evidence.strength == SemanticEvidenceStrength::must ? "must"
                    : evidence.strength == SemanticEvidenceStrength::may ? "may"
                    : evidence.strength == SemanticEvidenceStrength::hypothesis ? "hypothesis" : "unknown";
                if (rendered_type_evidence_nodes.insert(evidence_index).second) {
                    output << "  " << annotation_id << "[\"machine type-use evidence, not a source declaration<br/>"
                           << graph_type_kind_label(evidence.kind) << " / ";
                    if (evidence.bit_width == 0U)
                        output << "width unknown";
                    else
                        output << evidence.bit_width << " bits";
                    output << "<br/>" << graph_type_bound_label(evidence.bound_kind) << " / "
                           << graph_pointer_capability_label(evidence.pointer_capability) << " / " << strength
                           << "<br/>provenance " << graph_occurrence_label(model, evidence.provenance_occurrence)
                           << " / " << graph_context_label(evidence.context_id) << "\"]\n";
                }
                output << "  V" << *edge.content_occurrence << " -.->|type-use evidence| " << annotation_id << "\n";
            }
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
    EXPECT_GT(type_graph.attached_type_evidence_count, 0U)
        << "Field routes retain compatible machine type-use annotations as references to model facts.";
    /// Finds a compatible type-use fact attached to an exact field-content route in the returned graph.
    /// @param offset Owner-relative byte offset of the observed field.
    /// @param kind Machine interpretation expected on the field contents.
    /// @param capability Pointee access effect expected for the same content occurrence.
    /// @return True only when the graph edge references a model fact whose subject is that edge's contents.
    const auto has_attached_evidence = [&](std::int64_t offset, SemanticTypeKind kind,
                                           SemanticPointerAccessCapability capability) {
        return std::ranges::any_of(type_graph.edges, [&](const SemanticRegularTypeGraphEdge& edge) {
            if (edge.field_index >= model.fields.size() || model.fields[edge.field_index].byte_offset != offset)
                return false;
            return std::ranges::any_of(edge.type_evidence_indexes, [&](std::uint32_t evidence_index) {
                return evidence_index < model.type_evidence.size() &&
                       model.type_evidence[evidence_index].kind == kind &&
                       model.type_evidence[evidence_index].pointer_capability == capability &&
                       edge.content_occurrence == model.type_evidence[evidence_index].subject_occurrence;
            });
        });
    };
    /// Formats bounded field and type-evidence handles so a mismatch can be diagnosed from one failing test log.
    /// @return Stable, binary-free evidence summary for the small synthetic machine fixture.
    const auto describe_attached_evidence = [&]() {
        std::ostringstream description;
        for (const auto& edge : type_graph.edges) {
            if (edge.field_index >= model.fields.size())
                continue;
            description << "offset=" << model.fields[edge.field_index].byte_offset
                        << " content=" << edge.content_occurrence.value_or(
                               std::numeric_limits<std::uint32_t>::max()) << " attached=";
            for (const auto evidence_index : edge.type_evidence_indexes) {
                if (evidence_index >= model.type_evidence.size())
                    continue;
                const auto& evidence = model.type_evidence[evidence_index];
                description << evidence_index << ":"
                            << static_cast<unsigned>(std::to_underlying(evidence.kind)) << "/"
                            << static_cast<unsigned>(std::to_underlying(evidence.pointer_capability)) << "/subject="
                            << evidence.subject_occurrence << ",";
            }
            description << "; ";
        }
        description << " model facts=";
        for (std::uint32_t index = 0U; index < model.type_evidence.size(); ++index) {
            const auto& evidence = model.type_evidence[index];
            description << index << ":"
                        << static_cast<unsigned>(std::to_underlying(evidence.kind)) << "/"
                        << static_cast<unsigned>(std::to_underlying(evidence.pointer_capability)) << "/subject="
                        << evidence.subject_occurrence << ",";
        }
        return description.str();
    };
    EXPECT_TRUE(has_attached_evidence(8, SemanticTypeKind::data_pointer,
                                     SemanticPointerAccessCapability::read_pointee))
        << "A loaded next pointer's dereference should annotate the +8-byte contents route.";
    EXPECT_TRUE(has_attached_evidence(32, SemanticTypeKind::integer,
                                     SemanticPointerAccessCapability::none))
        << "The integer result written to the +32-byte field should annotate that field-content route: "
        << describe_attached_evidence();
    EXPECT_FALSE(type_graph.complete);
    EXPECT_EQ(type_graph.truncation_reason, "source_model_partial");

    const std::vector<SemanticReportFunction> report_functions{
        {input, *graph_result,
         "struct Node { Node *next; unsigned long long value; unsigned long long adjusted; };\n"
         "unsigned long long read_next_value(Node *p) { p->next = p; p->adjusted = p->next->value + 1; "
         "return p->adjusted; }"}};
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
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [&](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" &&
               std::ranges::any_of(span.attributes, [&](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.regular_type_graph_attached_type_evidence_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == type_graph.attached_type_evidence_count;
               });
    })) << "The graph query span records the attached type-use annotation count as one bounded aggregate.";
}

/// Checks that node, edge, and type-use limits preserve visible frontiers instead of returning an incomplete-looking graph.
/// A synthetic pointer field targets a second candidate group, while a sibling field ensures the edge budget can be
/// reached after at least one route has been retained. Two interpretations of the contents exercise annotation
/// truncation independently, and zero remains invalid for every configured hard limit.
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
    model.contexts.push_back(SemanticContextFact{.id = 0U});
    model.contexts.push_back(SemanticContextFact{.id = 1U});
    model.occurrences.push_back(SemanticOccurrence{});
    for (const auto kind : {SemanticTypeKind::integer, SemanticTypeKind::floating_point,
                            SemanticTypeKind::boolean_value}) {
        SemanticTypeEvidence evidence;
        evidence.subject_occurrence = 0U;
        evidence.kind = kind;
        evidence.bit_width = 64U;
        evidence.provenance_occurrence = 0U;
        evidence.context_id = kind == SemanticTypeKind::boolean_value ? 1U : 0U;
        evidence.bound_kind = SemanticTypeBoundKind::upper_requirement;
        model.type_evidence.push_back(evidence);
    }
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
        if (index == 0U) {
            field.content_occurrence = 0U;
            field.context_id = 0U;
        }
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
    ASSERT_EQ(bounded->edges.front().type_evidence_indexes.size(), 2U);
    EXPECT_FALSE(std::ranges::any_of(bounded->edges.front().type_evidence_indexes, [&](std::uint32_t evidence_index) {
        return model.type_evidence[evidence_index].kind == SemanticTypeKind::boolean_value;
    })) << "A sibling context's use fact must not contaminate the field route selected by context zero.";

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

    const auto type_evidence_limited = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 4U, 8U, 1U});
    ASSERT_TRUE(type_evidence_limited) << type_evidence_limited.error().message;
    EXPECT_FALSE(type_evidence_limited->complete);
    EXPECT_EQ(type_evidence_limited->truncation_reason, "type_evidence_budget");
    EXPECT_EQ(type_evidence_limited->attached_type_evidence_count, 1U);
    const auto annotated_edge = std::ranges::find_if(type_evidence_limited->edges,
        [](const SemanticRegularTypeGraphEdge& edge) { return !edge.type_evidence_indexes.empty(); });
    ASSERT_NE(annotated_edge, type_evidence_limited->edges.end());
    ASSERT_EQ(annotated_edge->type_evidence_indexes.size(), 1U);
    EXPECT_EQ(model.type_evidence[annotated_edge->type_evidence_indexes.front()].kind,
              SemanticTypeKind::integer);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   const auto* reason = std::get_if<std::string>(&attribute.value);
                   return attribute.key == "class_recovery.regular_type_graph_truncation_reason" &&
                          reason && *reason == "type_evidence_budget";
               });
    })) << "A type-evidence frontier is machine-readable telemetry, not only a report label.";

    const auto invalid = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 1U, 0U});
    EXPECT_FALSE(invalid);
    EXPECT_EQ(invalid.error().code, recode::core::DiagnosticCode::invalid_argument);
    const auto invalid_type_evidence_budget = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 1U, 8U, 0U});
    EXPECT_FALSE(invalid_type_evidence_budget);
    EXPECT_EQ(invalid_type_evidence_budget.error().code, recode::core::DiagnosticCode::invalid_argument);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" && span.outcome == "error";
    })) << "Rejected budgets remain visible in the query span instead of silently changing bounds.";
}

} // namespace recode::services::class_recovery::regular_type_graph_tests
