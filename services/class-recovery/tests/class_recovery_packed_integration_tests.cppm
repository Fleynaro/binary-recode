// Module purpose: This module keeps packed and wide-memory integration scenarios separate from broad class-recovery
// stress fixtures. It verifies that a word-sized copy remains intact while later SUBPIECE uses recover narrower
// logical lanes with exact Global DFG provenance and reviewable semantic/raw reports.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.packed_integration_tests;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.runtime.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::packed_integration_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
namespace telemetry = recode::runtime::telemetry;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Finds a fixture operation without depending on private helpers in the neighboring test module.
/// @param graph Immutable local graph built from this fixture's Low P-code.
/// @param opcode Required operation kind.
/// @param output Optional output storage used to disambiguate repeated opcodes.
/// @return Matching operation or null when the fixture did not produce it.
[[nodiscard]] const GlobalDfgOperation* find_local_graph_operation(
    const GlobalDfgLocalGraph& graph, PcodeOpcode opcode,
    const std::optional<StorageLocation>& output = std::nullopt) {
    const auto found = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == opcode && (!output || candidate.low_pcode.output == output);
    });
    return found == graph.operations.end() ? nullptr : &*found;
}

/// Finds the SSA output created by an operation in the local immutable graph.
/// @param graph Immutable local graph containing operation and value identity tables.
/// @param operation_id Stable graph-local identity of the defining operation.
/// @return The output value identity, or no value when the operation has no output.
[[nodiscard]] std::optional<GlobalDfgId> find_local_operation_output(
    const GlobalDfgLocalGraph& graph, GlobalDfgId operation_id) {
    const auto found = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& candidate) {
        return candidate.defining_operation == operation_id;
    });
    if (found == graph.values.end())
        return std::nullopt;
    return found->id;
}

/// Verifies an eight-byte memory copy preserves its full payload while SUBPIECE consumers expose typed four-byte
/// lanes. A later four-byte access confirms that field observations keep byte address and logical bit range distinct.
TEST(ClassRecoveryPackedIntegration, PreservesWideWordCopyAndReportsSubpieceFieldLanes) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x821000U;
    const std::string function_name{"wide_word_copy_and_subpiece"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto source_address = storage("unique", entry + 0x100U, 8U);
    const auto loaded_word = storage("unique", entry + 0x108U, 8U);
    const auto low_lane = storage("unique", entry + 0x110U, 4U);
    const auto high_lane = storage("unique", entry + 0x114U, 4U);
    const auto scaled_low_lane = storage("unique", entry + 0x118U, 4U);
    const auto incremented_high_lane = storage("unique", entry + 0x11cU, 4U);
    const auto destination_address = storage("unique", entry + 0x120U, 8U);
    const auto reread_base = storage("unique", entry + 0x128U, 8U);
    const auto reread_address = storage("unique", entry + 0x12cU, 8U);
    const auto reread_high_lane = storage("unique", entry + 0x130U, 4U);
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, source_address,
                      {receiver, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, loaded_word,
                      {storage("const", 1U, 8U), source_address}, memory_space("ram")),
            operation(PcodeOpcode::subpiece, low_lane,
                      {loaded_word, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::subpiece, high_lane,
                      {loaded_word, storage("const", 4U, 4U)}),
            operation(PcodeOpcode::float_mult, scaled_low_lane,
                      {low_lane, storage("const", 0x40000000U, 4U)}),
            operation(PcodeOpcode::int_add, incremented_high_lane,
                      {high_lane, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::int_add, destination_address,
                      {receiver, storage("const", 0x18U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), destination_address, loaded_word}, memory_space("ram")),
            operation(PcodeOpcode::int_add, reread_base,
                      {receiver, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::int_sub, reread_address,
                      {reread_base, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, reread_high_lane,
                      {storage("const", 1U, 8U), reread_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {reread_high_lane}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto wide_load = find_local_graph_operation(
        *graph, PcodeOpcode::load, StorageLocation{"unique", entry + 0x108U, 8U});
    const auto wide_store = find_local_graph_operation(*graph, PcodeOpcode::store);
    const auto low_extract = find_local_graph_operation(
        *graph, PcodeOpcode::subpiece, StorageLocation{"unique", entry + 0x110U, 4U});
    const auto high_extract = find_local_graph_operation(
        *graph, PcodeOpcode::subpiece, StorageLocation{"unique", entry + 0x114U, 4U});
    ASSERT_NE(wide_load, nullptr);
    ASSERT_NE(wide_store, nullptr);
    ASSERT_NE(low_extract, nullptr);
    ASSERT_NE(high_extract, nullptr);
    const auto loaded_value = find_local_operation_output(*graph, wide_load->id);
    const auto low_value = find_local_operation_output(*graph, low_extract->id);
    const auto high_value = find_local_operation_output(*graph, high_extract->id);
    const auto reread_operation = find_local_graph_operation(
        *graph, PcodeOpcode::load, StorageLocation{"unique", entry + 0x130U, 4U});
    ASSERT_NE(reread_operation, nullptr);
    const auto reread_value = find_local_operation_output(*graph, reread_operation->id);
    ASSERT_TRUE(loaded_value);
    ASSERT_TRUE(low_value);
    ASSERT_TRUE(high_value);
    ASSERT_TRUE(reread_value);
    const auto reread_access = std::ranges::find_if(graph->memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.operation == reread_operation->id;
    });
    ASSERT_NE(reread_access, graph->memory_accesses.end());
    ASSERT_TRUE(reread_access->normalized_base);
    EXPECT_EQ(reread_access->normalized_base->space.name(), "register");
    EXPECT_EQ(reread_access->normalized_base->offset, 0x08U);
    EXPECT_EQ(reread_access->normalized_base->size, 8U);
    EXPECT_EQ(reread_access->normalized_offset, std::optional<std::int64_t>{0x1c});

    const auto model_result = class_recovery->build(*global_dfg, "wide-word-copy-subpiece-fixture-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto occurrence_for = [&](GlobalDfgId value) {
        return std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.kind == SemanticNodeKind::value && occurrence.local_id == value &&
                   occurrence.function_index < model.functions.size() &&
                   model.functions[occurrence.function_index].function == input.function.key;
        });
    };
    const auto low_occurrence = occurrence_for(*low_value);
    const auto high_occurrence = occurrence_for(*high_value);
    ASSERT_NE(low_occurrence, model.occurrences.end());
    ASSERT_NE(high_occurrence, model.occurrences.end());
    const auto low_index = static_cast<std::uint32_t>(
        std::ranges::distance(model.occurrences.cbegin(), low_occurrence));
    const auto high_index = static_cast<std::uint32_t>(
        std::ranges::distance(model.occurrences.cbegin(), high_occurrence));

    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.access_width_bytes == 8U &&
               !field.logical_bits;
    })) << "The physical source read remains one eight-byte memory operation.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return field.is_write && field.byte_offset == 0x18 && field.access_width_bytes == 8U &&
               !field.logical_bits;
    })) << "Copying the unchanged word remains one eight-byte write instead of two invented stores.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.access_width_bytes == 8U &&
               field.logical_bits == SemanticBitRange{0U, 32U} && field.content_occurrence == low_index;
    })) << "The low SUBPIECE lane is a four-byte logical view over the original wide read.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.access_width_bytes == 8U &&
               field.logical_bits == SemanticBitRange{32U, 64U} && field.content_occurrence == high_index;
    })) << "The high SUBPIECE lane retains its source bit offset and exact narrow value.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x1c && field.access_width_bytes == 4U;
    })) << "A later dword read remains a four-byte access at the copied word's high-half address.";

    const auto forward = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, *loaded_value, graph->graph_version, {{0U, 64U}}});
    /// Matches one exact extraction edge while keeping source and destination bit coordinates explicit.
    /// @param source Source SSA value ID expected at the wide container.
    /// @param destination Destination SSA value ID produced by SUBPIECE.
    /// @param source_range Selected interval inside the original eight-byte value.
    /// @return True if the forward query exposes the exact range-preserving extraction.
    const auto has_exact_extract = [&](GlobalDfgId source, GlobalDfgId destination,
                                      GlobalDfgBitRange source_range) {
        return std::ranges::any_of(forward.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
            return transition.source && !transition.source->is_operation && transition.source->id == source &&
                   !transition.destination.is_operation && transition.destination.id == destination &&
                   transition.operation == PcodeOpcode::subpiece &&
                   transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
                   transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
                   transition.source_ranges == std::vector<GlobalDfgBitRange>{source_range} &&
                   transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}};
        });
    };
    EXPECT_TRUE(has_exact_extract(*loaded_value, *low_value, {0U, 32U}));
    EXPECT_TRUE(has_exact_extract(*loaded_value, *high_value, {32U, 64U}));
    const auto copied_lane_flow = global_dfg->backward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, *reread_value, graph->graph_version, {{0U, 32U}}});
    EXPECT_TRUE(std::ranges::any_of(copied_lane_flow.transitions, [&](const auto& transition) {
        return transition.source && !transition.source->is_operation &&
               transition.source->id == *loaded_value && !transition.destination.is_operation &&
               transition.destination.id == *reread_value && transition.operation == PcodeOpcode::load &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{32U, 64U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}};
    })) << "The narrow reread at +0x1c must trace through the +0x18 wide STORE to bits [32,64) of the original LOAD."
         << " Backward flow was incomplete=" << copied_lane_flow.incomplete
         << ", reason=" << copied_lane_flow.incomplete_reason << ", transitions="
         << copied_lane_flow.transitions.size();
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::computed_dependency &&
               relation.source_occurrence == low_index && relation.transformation ==
                   SemanticTransformationKind::computed && relation.source_bits == SemanticBitRange{0U, 32U};
    })) << "FLOAT_MULT may depend on the low lane but cannot make its output an exact copy.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::computed_dependency &&
               relation.source_occurrence == high_index && relation.transformation ==
                   SemanticTransformationKind::computed && relation.source_bits == SemanticBitRange{0U, 32U};
    })) << "The integer update remains computed influence from the extracted high lane.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == low_index && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bit_width == 32U;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == high_index && evidence.kind == SemanticTypeKind::integer &&
               evidence.bit_width == 32U;
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.forward_value_flow";
    }));

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct WideRecord { unsigned char prefix[0x10]; unsigned long long packed_word; "
        "unsigned long long copied_word; };\n"
        "void copy_and_inspect(WideRecord *p) {\n"
        "    unsigned long long word = *(unsigned long long *)((char *)p + 0x10);\n"
        "    *(unsigned long long *)((char *)p + 0x18) = word;\n"
        "    float low = bit_cast<float>((unsigned int)word) * 2.0f;\n"
        "    unsigned int high = (unsigned int)(word >> 32) + 1;\n"
        "    unsigned int reread = *(unsigned int *)((char *)p + 0x1c);\n"
        "    (void)low; (void)high; (void)reread;\n"
        "}"}};
    const std::vector<GlobalDfgValueFlowOrigin> flow_origins{
        GlobalDfgValueFlowOrigin{input.function.key, *loaded_value, graph->graph_version, {{0U, 64U}}},
        GlobalDfgValueFlowOrigin{input.function.key, *high_value, graph->graph_version, {{0U, 32U}}},
        GlobalDfgValueFlowOrigin{input.function.key, *reread_value, graph->graph_version, {{0U, 32U}}}};
    verify_semantic_reports(*global_dfg, "WideWordCopyAndSubpieceFieldLanes",
                            "An eight-byte memory word is copied intact to a second offset. Later SUBPIECE users "
                            "interpret the source word as separate four-byte low and high lanes, while an independent "
                            "four-byte LOAD observes the copied high-half address.",
                            report_functions, model,
                            {"The physical copy is one eight-byte LOAD and one eight-byte STORE.",
                             "SUBPIECE exposes source intervals [0,32) and [32,64) as distinct four-byte values.",
                             "The later memory access remains four bytes at object offset +0x1c."},
                            {"The low lane has floating-point use evidence and the high lane has integer use evidence."},
                            {"Neither arithmetic result is an exact copy of its input lane.",
                             "The wide STORE is not split into two fictional four-byte writes."},
                            flow_origins);
}

} // namespace recode::services::class_recovery::packed_integration_tests
