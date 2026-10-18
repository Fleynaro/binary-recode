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
using recode::services::global_dfg::tests::conditional_flow;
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

/// Builds a little-endian packed-wire reader with several physical spans over the same eight-byte prefix.
/// @param entry Stable function entry used for instruction and unique-space identities.
/// @return Machine-only function input reading +0/1B, +1/2B, +3/1B, +4/4B, and overlapping +0/8B.
/// @pre RCX is the wire-buffer base and the provider establishes little-endian memory order.
/// @post The flags value is shifted and masked so its logical bits [2,5) remain observable through value flow.
[[nodiscard]] GlobalDfgFunctionInput packed_wire_span_fixture(std::uint64_t entry) {
    const std::string name{"fx_packed_read"};
    const auto wire = storage("register", 0x08U, 8U);
    const auto opcode_address = storage("unique", entry + 0x100U, 8U);
    const auto opcode = storage("unique", entry + 0x108U, 1U);
    const auto length_address = storage("unique", entry + 0x110U, 8U);
    const auto length = storage("unique", entry + 0x118U, 2U);
    const auto flags_address = storage("unique", entry + 0x120U, 8U);
    const auto flags = storage("unique", entry + 0x128U, 1U);
    const auto shifted_state = storage("unique", entry + 0x130U, 1U);
    const auto state = storage("unique", entry + 0x138U, 1U);
    const auto payload_address = storage("unique", entry + 0x140U, 8U);
    const auto payload = storage("unique", entry + 0x148U, 4U);
    const auto raw_address = storage("unique", entry + 0x150U, 8U);
    const auto raw = storage("unique", entry + 0x158U, 8U);
    const auto opcode_wide = storage("unique", entry + 0x160U, 4U);
    const auto length_wide = storage("unique", entry + 0x168U, 4U);
    const auto state_wide = storage("unique", entry + 0x170U, 4U);
    const auto opcode_and_length = storage("unique", entry + 0x178U, 4U);
    const auto header_sum = storage("unique", entry + 0x180U, 4U);
    const auto payload_sum = storage("unique", entry + 0x188U, 4U);
    const auto payload_sum_wide = storage("unique", entry + 0x190U, 8U);
    const auto observed_sum = storage("unique", entry + 0x198U, 8U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, opcode_address, {wire, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, opcode,
                      {storage("const", 1U, 8U), opcode_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, length_address, {wire, storage("const", 1U, 8U)}),
            operation(PcodeOpcode::load, length,
                      {storage("const", 1U, 8U), length_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, flags_address, {wire, storage("const", 3U, 8U)}),
            operation(PcodeOpcode::load, flags,
                      {storage("const", 1U, 8U), flags_address}, memory_space("ram")),
            operation(PcodeOpcode::int_right, shifted_state, {flags, storage("const", 2U, 1U)}),
            operation(PcodeOpcode::int_and, state, {shifted_state, storage("const", 7U, 1U)}),
            operation(PcodeOpcode::int_add, payload_address, {wire, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, raw_address, {wire, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, raw,
                      {storage("const", 1U, 8U), raw_address}, memory_space("ram")),
            operation(PcodeOpcode::int_zext, opcode_wide, {opcode}),
            operation(PcodeOpcode::int_zext, length_wide, {length}),
            operation(PcodeOpcode::int_zext, state_wide, {state}),
            operation(PcodeOpcode::int_add, opcode_and_length, {opcode_wide, length_wide}),
            operation(PcodeOpcode::int_add, header_sum, {opcode_and_length, state_wide}),
            operation(PcodeOpcode::int_add, payload_sum, {header_sum, payload}),
            operation(PcodeOpcode::int_zext, payload_sum_wide, {payload_sum}),
            operation(PcodeOpcode::int_add, observed_sum, {raw, payload_sum_wide}),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {observed_sum}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 8U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    return input;
}

/// Builds conditional integer and floating-point interpretations of the same eight-byte object prefix.
/// @param entry Stable function entry used for instruction and unique-space identities.
/// @return Machine-only CFG with either one 64-bit floating load at +0 or 32-bit integer loads at +0/+4.
/// @pre RCX is the shared buffer base, RDX is a truthy view selector, and memory is little-endian.
/// @post The floating and integer reads occupy separate complete branch contexts over one receiver value.
[[nodiscard]] GlobalDfgFunctionInput conditional_overlap_view_fixture(std::uint64_t entry) {
    const std::string name{"fx_union_views"};
    const auto bytes = storage("register", 0x08U, 8U);
    const auto as_float = storage("register", 0x10U, 8U);
    const auto choose_float = storage("unique", entry + 0x100U, 1U);
    const auto integer_low_address = storage("unique", entry + 0x108U, 8U);
    const auto integer_low = storage("unique", entry + 0x110U, 4U);
    const auto integer_high_address = storage("unique", entry + 0x118U, 8U);
    const auto integer_high = storage("unique", entry + 0x120U, 4U);
    const auto integer_sum = storage("unique", entry + 0x128U, 4U);
    const auto integer_sum_wide = storage("unique", entry + 0x130U, 8U);
    const auto floating_address = storage("unique", entry + 0x138U, 8U);
    const auto floating_value = storage("unique", entry + 0x140U, 8U);
    const auto floating_observation = storage("unique", entry + 0x148U, 8U);
    const auto floating_target = entry + 0x10U;
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_not_equal, choose_float,
                      {as_float, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", floating_target, 8U), choose_float}),
        }, conditional_flow("ram", floating_target)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::int_add, integer_low_address, {bytes, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, integer_low,
                      {storage("const", 1U, 8U), integer_low_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, integer_high_address, {bytes, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, integer_high,
                      {storage("const", 1U, 8U), integer_high_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, integer_sum, {integer_low, integer_high}),
            operation(PcodeOpcode::int_zext, integer_sum_wide, {integer_sum}),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {integer_sum_wide}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 8U)}),
        }, return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, floating_target}, {
            operation(PcodeOpcode::int_add, floating_address, {bytes, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, floating_value,
                      {storage("const", 1U, 8U), floating_address}, memory_space("ram")),
            operation(PcodeOpcode::float_add, floating_observation,
                      {floating_value, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0x100U, 8U), {floating_observation}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0x100U, 8U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    return input;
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

/// Verifies unaligned byte spans, masked sub-byte uses, and guarded alternative widths remain independently visible.
/// The first function intentionally overlays a wide read on four smaller wire fields; the second reads the same
/// eight-byte prefix as either one floating value or two integer lanes, so no layout choice is justified globally.
TEST(ClassRecoveryPackedIntegration, PackedUnalignedOverlapRetainsByteSpans) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t wire_entry = 0x830000U;
    constexpr std::uint64_t view_entry = 0x831000U;
    const auto wire_input = packed_wire_span_fixture(wire_entry);
    const auto view_input = conditional_overlap_view_fixture(view_entry);

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto wire_graph_result = global_dfg->build_function(wire_input);
    ASSERT_TRUE(wire_graph_result) << wire_graph_result.error().message;
    const auto wire_graph = *wire_graph_result;
    const auto view_graph_result = global_dfg->build_function(view_input);
    ASSERT_TRUE(view_graph_result) << view_graph_result.error().message;
    const auto view_graph = *view_graph_result;
    EXPECT_EQ(wire_graph->memory_big_endian, std::optional<bool>{false});
    EXPECT_EQ(view_graph->memory_big_endian, std::optional<bool>{false});

    const auto model_result = class_recovery->build(*global_dfg, "S1.12_packed_wire_and_overlap_views_v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    /// Resolves a stable function key to its generation-local model function row.
    /// @param key Function identity retained from the corresponding immutable graph input.
    /// @return Dense function index, or no value when model construction omitted that function.
    const auto function_index = [&](const auto& key) -> std::optional<std::uint32_t> {
        const auto found = std::ranges::find_if(model.functions, [&](const SemanticFunctionManifest& function) {
            return function.function == key;
        });
        if (found == model.functions.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::ranges::distance(model.functions.begin(), found));
    };
    const auto wire_function = function_index(wire_input.function.key);
    const auto view_function = function_index(view_input.function.key);
    ASSERT_TRUE(wire_function);
    ASSERT_TRUE(view_function);
    EXPECT_EQ(model.functions[*wire_function].memory_big_endian, std::optional<bool>{false});
    EXPECT_EQ(model.functions[*view_function].memory_big_endian, std::optional<bool>{false});

    /// Finds the semantic observation produced by one function's exact byte span and optional packed-bit view.
    /// @param owner_function Dense function index from this immutable model generation.
    /// @param offset Signed byte offset relative to the receiver value.
    /// @param width Physical LOAD or STORE width in bytes.
    /// @param is_write True for a STORE observation and false for a LOAD observation.
    /// @param logical_bits Exact selected lane, or no value for a whole physical access.
    /// @return One matching field row, or null when the analyzer omitted that machine observation.
    const auto find_field = [&](std::uint32_t owner_function, std::int64_t offset, std::uint32_t width,
                                bool is_write, std::optional<SemanticBitRange> logical_bits)
        -> const SemanticFieldObservation* {
        const auto found = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            return field.operation_occurrence < model.occurrences.size() &&
                   model.occurrences[field.operation_occurrence].function_index == owner_function &&
                   field.byte_offset == offset && field.access_width_bytes == width &&
                   field.is_write == is_write && field.logical_bits == logical_bits;
        });
        return found == model.fields.end() ? nullptr : &*found;
    };
    /// Checks one physical LOAD against its receiver-relative address and exact byte width in the raw graph.
    /// @param graph Immutable function graph containing the Low P-code memory access.
    /// @param offset Expected signed byte displacement from the RCX receiver.
    /// @param width Expected physical memory access width in bytes.
    /// @return True when an exact normalized LOAD row exists for that span.
    const auto expect_raw_read = [&](const GlobalDfgLocalGraph& graph, std::int64_t offset,
                                     std::uint32_t width) {
        return std::ranges::any_of(graph.memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.size_bytes == width && access.normalized_base &&
                   access.normalized_base->space.name() == "register" &&
                   access.normalized_base->offset == 0x08U && access.normalized_base->size == 8U &&
                   access.normalized_offset && *access.normalized_offset == offset;
        });
    };

    // The machine oracle checks every physical interval independently, including the unaligned two-byte read and
    // the final eight-byte read that covers the smaller spans. This prevents a wide view from replacing them.
    const std::array<std::pair<std::int64_t, std::uint32_t>, 5> wire_spans{{
        {0, 1U}, {1, 2U}, {3, 1U}, {4, 4U}, {0, 8U}}};
    EXPECT_EQ(wire_graph->memory_accesses.size(), wire_spans.size());
    for (const auto [offset, width] : wire_spans) {
        EXPECT_TRUE(expect_raw_read(*wire_graph, offset, width))
            << "Missing raw wire LOAD at +" << offset << " with width " << width << ".";
        EXPECT_NE(find_field(*wire_function, offset, width, false, std::nullopt), nullptr)
            << "The semantic field inventory must retain the physical LOAD at +" << offset << ".";
    }
    const auto* opcode_field = find_field(*wire_function, 0, 1U, false, std::nullopt);
    const auto* length_field = find_field(*wire_function, 1, 2U, false, std::nullopt);
    const auto* flags_field = find_field(*wire_function, 3, 1U, false, std::nullopt);
    const auto* payload_field = find_field(*wire_function, 4, 4U, false, std::nullopt);
    const auto* raw_wire_field = find_field(*wire_function, 0, 8U, false, std::nullopt);
    const auto* state_field = find_field(*wire_function, 3, 1U, false, SemanticBitRange{2U, 5U});
    ASSERT_NE(opcode_field, nullptr);
    ASSERT_NE(length_field, nullptr);
    ASSERT_NE(flags_field, nullptr);
    ASSERT_NE(payload_field, nullptr);
    ASSERT_NE(raw_wire_field, nullptr);
    ASSERT_NE(state_field, nullptr);
    EXPECT_EQ(opcode_field->owner_group, length_field->owner_group);
    EXPECT_EQ(opcode_field->owner_group, flags_field->owner_group);
    EXPECT_EQ(opcode_field->owner_group, payload_field->owner_group);
    EXPECT_EQ(opcode_field->owner_group, raw_wire_field->owner_group);
    const std::optional<SemanticBitRange> expected_state_bits{SemanticBitRange{2U, 5U}};
    EXPECT_EQ(state_field->logical_bits, expected_state_bits);

    const auto* flags_load = find_local_graph_operation(
        *wire_graph, PcodeOpcode::load, StorageLocation{"unique", wire_entry + 0x128U, 1U});
    const auto* state_shift = find_local_graph_operation(
        *wire_graph, PcodeOpcode::int_right, StorageLocation{"unique", wire_entry + 0x130U, 1U});
    const auto* state_mask = find_local_graph_operation(
        *wire_graph, PcodeOpcode::int_and, StorageLocation{"unique", wire_entry + 0x138U, 1U});
    const auto* state_extension = find_local_graph_operation(
        *wire_graph, PcodeOpcode::int_zext, StorageLocation{"unique", wire_entry + 0x170U, 4U});
    ASSERT_NE(flags_load, nullptr);
    ASSERT_NE(state_shift, nullptr);
    ASSERT_NE(state_mask, nullptr);
    ASSERT_NE(state_extension, nullptr);
    const auto flags_value = find_local_operation_output(*wire_graph, flags_load->id);
    const auto shifted_state = find_local_operation_output(*wire_graph, state_shift->id);
    const auto state_value = find_local_operation_output(*wire_graph, state_mask->id);
    const auto state_wide_value = find_local_operation_output(*wire_graph, state_extension->id);
    ASSERT_TRUE(flags_value);
    ASSERT_TRUE(shifted_state);
    ASSERT_TRUE(state_value);
    ASSERT_TRUE(state_wide_value);
    const auto packed_flow = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        wire_input.function.key, *flags_value, wire_graph->graph_version, {{0U, 8U}}});
    EXPECT_TRUE(std::ranges::any_of(packed_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source && !transition.source->is_operation && transition.source->id == *flags_value &&
               !transition.destination.is_operation && transition.destination.id == *shifted_state &&
               transition.operation == PcodeOpcode::int_right &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{2U, 8U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 6U}};
    })) << "Shifting an eight-bit flags byte by two maps its available [2,8) bits to [0,6).";
    EXPECT_TRUE(std::ranges::any_of(packed_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source && !transition.source->is_operation && transition.source->id == *shifted_state &&
               !transition.destination.is_operation && transition.destination.id == *state_value &&
               transition.operation == PcodeOpcode::int_and &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 3U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 3U}};
    })) << "Bits selected by the constant 0x07 mask pass through unchanged; the other shifted bits are excluded.";
    const auto state_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == *wire_function && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == *state_wide_value;
    });
    ASSERT_NE(state_occurrence, model.occurrences.end());
    EXPECT_EQ(state_field->content_occurrence,
              std::optional<std::uint32_t>{static_cast<std::uint32_t>(
                  std::ranges::distance(model.occurrences.begin(), state_occurrence))});
    const auto extension_flow = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        wire_input.function.key, *state_value, wire_graph->graph_version, {{0U, 3U}}});
    EXPECT_TRUE(std::ranges::any_of(extension_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source && !transition.source->is_operation && transition.source->id == *state_value &&
               !transition.destination.is_operation && transition.destination.id == *state_wide_value &&
               transition.operation == PcodeOpcode::int_zext &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 3U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 3U}};
    })) << "The field row may name a widened carrier because the low three selected bits remain exact.";

    // The branch selects one full-width float interpretation or two adjacent integer interpretations. Each field
    // keeps its own route context so the evidence envelope never silently becomes a source-level union declaration.
    const auto* float_view = find_field(*view_function, 0, 8U, false, std::nullopt);
    const auto* low_integer_view = find_field(*view_function, 0, 4U, false, std::nullopt);
    const auto* high_integer_view = find_field(*view_function, 4, 4U, false, std::nullopt);
    ASSERT_NE(float_view, nullptr);
    ASSERT_NE(low_integer_view, nullptr);
    ASSERT_NE(high_integer_view, nullptr);
    EXPECT_EQ(low_integer_view->context_id, high_integer_view->context_id)
        << "Both integer lane reads execute under the same fallthrough choice.";
    EXPECT_NE(float_view->context_id, low_integer_view->context_id)
        << "The eight-byte and two-lane interpretations must remain separate branch alternatives.";
    ASSERT_LT(float_view->context_id, model.contexts.size());
    ASSERT_LT(low_integer_view->context_id, model.contexts.size());
    /// Checks one branch context for a complete alternative containing the requested typed predicate.
    /// @param context_id Dense context index attached to a selected field row.
    /// @param predicate Effective comparison operator expected from the corresponding CFG edge.
    /// @return True when the context retains a complete guard route containing that predicate.
    const auto context_has_predicate = [&](std::uint32_t context_id, GlobalDfgPredicateOperator predicate) {
        const auto& context = model.contexts[context_id];
        return !context.guard_alternatives.empty() &&
               std::ranges::all_of(context.guard_alternatives, [](const SemanticGuardAlternative& alternative) {
                   return alternative.complete;
               }) &&
               std::ranges::any_of(context.guard_alternatives, [&](const SemanticGuardAlternative& alternative) {
                   return std::ranges::any_of(alternative.predicates, [&](const SemanticGuardPredicate& atom) {
                       return atom.predicate == predicate;
                   });
               });
    };
    EXPECT_TRUE(context_has_predicate(float_view->context_id, GlobalDfgPredicateOperator::not_equal));
    EXPECT_TRUE(context_has_predicate(low_integer_view->context_id, GlobalDfgPredicateOperator::equal));

    const auto* float_load = find_local_graph_operation(
        *view_graph, PcodeOpcode::load, StorageLocation{"unique", view_entry + 0x140U, 8U});
    const auto* integer_low_load = find_local_graph_operation(
        *view_graph, PcodeOpcode::load, StorageLocation{"unique", view_entry + 0x110U, 4U});
    const auto* integer_high_load = find_local_graph_operation(
        *view_graph, PcodeOpcode::load, StorageLocation{"unique", view_entry + 0x120U, 4U});
    ASSERT_NE(float_load, nullptr);
    ASSERT_NE(integer_low_load, nullptr);
    ASSERT_NE(integer_high_load, nullptr);
    const auto float_value = find_local_operation_output(*view_graph, float_load->id);
    const auto integer_low_value = find_local_operation_output(*view_graph, integer_low_load->id);
    const auto integer_high_value = find_local_operation_output(*view_graph, integer_high_load->id);
    ASSERT_TRUE(float_value);
    ASSERT_TRUE(integer_low_value);
    ASSERT_TRUE(integer_high_value);
    /// Finds a function-scoped semantic occurrence for a local SSA value identity.
    /// @param value Local graph value produced by one of the three alternative memory reads.
    /// @return Dense occurrence index, or no value when the model omitted that SSA value.
    const auto occurrence_for_value = [&](GlobalDfgId value) -> std::optional<std::uint32_t> {
        const auto found = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == *view_function && occurrence.kind == SemanticNodeKind::value &&
                   occurrence.local_id == value;
        });
        if (found == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::ranges::distance(model.occurrences.begin(), found));
    };
    const auto float_occurrence = occurrence_for_value(*float_value);
    const auto low_occurrence = occurrence_for_value(*integer_low_value);
    const auto high_occurrence = occurrence_for_value(*integer_high_value);
    ASSERT_TRUE(float_occurrence);
    ASSERT_TRUE(low_occurrence);
    ASSERT_TRUE(high_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *float_occurrence && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bit_width == 64U;
    })) << "The FLOAT_ADD use belongs to the wide view's exact LOAD value.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return (evidence.subject_occurrence == *low_occurrence || evidence.subject_occurrence == *high_occurrence) &&
               evidence.kind == SemanticTypeKind::integer && evidence.bit_width == 32U;
    })) << "The integer alternative remains a pair of four-byte scalar uses.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        if (relation.kind != SemanticRelationKind::same_type)
            return false;
        const auto connects = [&](std::uint32_t left, std::uint32_t right) {
            return (relation.source_occurrence == left && relation.destination_occurrence == right) ||
                   (relation.source_occurrence == right && relation.destination_occurrence == left);
        };
        return connects(*float_occurrence, *low_occurrence) || connects(*float_occurrence, *high_occurrence);
    })) << "Overlapping accesses and branch selection cannot establish one source union or identical lane type.";

    const std::vector<SemanticReportFunction> report_functions{
        {wire_input, wire_graph,
         "struct fx_PackedWire {\n"
         "    unsigned char opcode;       // +0\n"
         "    unsigned short size_le;     // +1, unaligned\n"
         "    unsigned char flags;        // +3\n"
         "    unsigned int payload_bits;  // +4\n"
         "};\n"
         "unsigned long long fx_packed_read(fx_PackedWire *p) {\n"
         "    unsigned char kind = read8((char *)p + 0);\n"
         "    unsigned short len = read16_unaligned((char *)p + 1);\n"
         "    unsigned char state = (read8((char *)p + 3) >> 2) & 7;\n"
         "    unsigned int payload = read32((char *)p + 4);\n"
         "    unsigned long long raw = read64((char *)p + 0);\n"
         "    return raw + kind + len + state + payload;\n"
         "}"},
        {view_input, view_graph,
         "struct fx_OverlappedValue { unsigned long long raw; };\n"
         "unsigned long long fx_union_views(const void *p, bool as_float) {\n"
         "    if (as_float) {\n"
         "        double value = read_f64(p);\n"
         "        return bit_cast<unsigned long long>(value + 0.0);\n"
         "    } else {\n"
         "        unsigned int low = read32(p);\n"
         "        unsigned int high = read32((const char *)p + 4);\n"
         "        return low + high;\n"
         "    }\n"
         "}"},
    };
    const std::vector<GlobalDfgValueFlowOrigin> flow_origins{
        GlobalDfgValueFlowOrigin{wire_input.function.key, *flags_value, wire_graph->graph_version, {{0U, 8U}}},
        GlobalDfgValueFlowOrigin{wire_input.function.key, *state_value, wire_graph->graph_version, {{0U, 3U}}},
        GlobalDfgValueFlowOrigin{view_input.function.key, *float_value, view_graph->graph_version, {{0U, 64U}}},
        GlobalDfgValueFlowOrigin{view_input.function.key, *integer_low_value, view_graph->graph_version, {{0U, 32U}}},
        GlobalDfgValueFlowOrigin{view_input.function.key, *integer_high_value, view_graph->graph_version, {{0U, 32U}}},
    };
    verify_semantic_reports(
        *global_dfg, "PackedUnalignedOverlapRetainsByteSpans",
        "A little-endian packed wire view retains each unaligned byte span even when a wide read overlaps them. A "
        "masked flags use selects bits [2,5), and a second function reads one eight-byte floating view or two "
        "four-byte integer lanes under complete mutually exclusive branch contexts.",
        report_functions, model,
        {"The packed reader retains physical LOAD spans +0/1B, +1/2B, +3/1B, +4/4B, and overlapping +0/8B.",
         "The flags projection maps memory bits [2,5) to one three-bit logical value.",
         "The alternate-view reader keeps +0/8B floating and +0/4B plus +4/4B integer reads in different complete guard contexts."},
        {"The byte order is explicitly little-endian, but the model records byte spans separately from logical bit selections."},
        {"The wide read replaces the smaller observed spans.",
         "The wide read is necessarily one standalone source field or a proven tagged union.",
         "The masked state is byte-aligned despite occupying only bits [2,5)."},
        flow_origins);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.forward_value_flow";
    })) << "Packed extraction and guarded alternative reports must exercise transparent forward traversal.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.backward_value_flow";
    })) << "Packed extraction and guarded alternative reports must exercise transparent backward traversal.";
}

} // namespace recode::services::class_recovery::packed_integration_tests
