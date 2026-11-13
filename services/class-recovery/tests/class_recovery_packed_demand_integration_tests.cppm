// Module purpose: This integration suite checks that Class Recovery carries packed-field demand backward across
// exact value copies before asking Global DFG for transparent bit-range flow. The fixture keeps physical memory
// spans intact while making each consumed lane and its provenance visible in paired reports.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.packed_demand_integration_tests;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.packed_value_flow;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::packed_demand_integration_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
namespace telemetry = recode::observability::telemetry;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Builds a wide memory LOAD whose packed lanes are consumed only after an exact eight-byte COPY.
/// @param entry Stable function entry used for instruction and temporary-space identities.
/// @return Machine-only Low P-code input with separate floating and integer SUBPIECE consumers.
/// @pre RCX is the object pointer and the fixture uses little-endian memory.
/// @post The only path from the memory value to a lane operation crosses one same-width COPY.
[[nodiscard]] GlobalDfgFunctionInput copied_word_then_extract_lanes_fixture(std::uint64_t entry) {
    const std::string name{"packed_copy_chain_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto source_address = storage("unique", entry + 0x100U, 8U);
    const auto loaded_word = storage("unique", entry + 0x108U, 8U);
    const auto copied_word = storage("unique", entry + 0x110U, 8U);
    const auto low_lane = storage("unique", entry + 0x118U, 4U);
    const auto high_lane = storage("unique", entry + 0x120U, 4U);
    const auto scaled_low = storage("unique", entry + 0x128U, 4U);
    const auto incremented_high = storage("unique", entry + 0x130U, 4U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, source_address, {receiver, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, loaded_word,
                      {storage("const", 1U, 8U), source_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, copied_word, {loaded_word}),
            operation(PcodeOpcode::subpiece, low_lane, {copied_word, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::subpiece, high_lane, {copied_word, storage("const", 4U, 4U)}),
            operation(PcodeOpcode::float_mult, scaled_low,
                      {low_lane, storage("const", 0x40000000U, 4U)}),
            operation(PcodeOpcode::int_add, incremented_high,
                      {high_lane, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {incremented_high}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 4U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    const auto profile = microsoft_x64_test_profile();
    if (profile && *profile)
        input.calling_convention_profile = **profile;
    return input;
}

/// Resolves an operation output by its exact Low P-code identity in one immutable graph.
/// @param graph Local graph containing the produced values.
/// @param operation_id Operation whose SSA output is requested.
/// @return Output value ID, or no value for a side-effect-only operation.
[[nodiscard]] std::optional<GlobalDfgId> output_value_for(
    const GlobalDfgLocalGraph& graph, GlobalDfgId operation_id) {
    const auto output = std::ranges::find_if(graph.values, [operation_id](const GlobalDfgValue& value) {
        return value.defining_operation == operation_id;
    });
    return output == graph.values.end() ? std::nullopt : std::optional<GlobalDfgId>{output->id};
}

/// Resolves an exact operation by opcode and output storage for fixture assertions.
/// @param graph Local graph that owns the operation.
/// @param opcode Expected Low P-code operation.
/// @param output Exact output storage used to distinguish similar operations.
/// @return Matching operation or nullptr when absent.
[[nodiscard]] const GlobalDfgOperation* operation_with_output(
    const GlobalDfgLocalGraph& graph, PcodeOpcode opcode, const StorageLocation& output) {
    const auto operation = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == opcode && candidate.low_pcode.output == output;
    });
    return operation == graph.operations.end() ? nullptr : &*operation;
}

/// Requires a copied wide LOAD to retain both independently consumed logical lanes and exact provenance.
/// The old direct-use prefilter would skip the LOAD because COPY is its only immediate consumer; this test proves
/// that demand propagation reaches backward through COPY and that the later lane arithmetic remains computed.
TEST(ClassRecoveryPackedDemandIntegration, ProjectsAllConsumersThroughExactCopyBeforeSubpiece) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0x82f000U;
    auto input = copied_word_then_extract_lanes_fixture(entry);
    const auto graph_service = recode::services::global_dfg::make_global_dfg_service();
    const auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = graph_service->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto load = operation_with_output(*graph, PcodeOpcode::load,
                                            StorageLocation{"unique", entry + 0x108U, 8U});
    const auto copy = operation_with_output(*graph, PcodeOpcode::copy,
                                            StorageLocation{"unique", entry + 0x110U, 8U});
    const auto low_extract = operation_with_output(*graph, PcodeOpcode::subpiece,
                                                   StorageLocation{"unique", entry + 0x118U, 4U});
    const auto high_extract = operation_with_output(*graph, PcodeOpcode::subpiece,
                                                    StorageLocation{"unique", entry + 0x120U, 4U});
    ASSERT_NE(load, nullptr);
    ASSERT_NE(copy, nullptr);
    ASSERT_NE(low_extract, nullptr);
    ASSERT_NE(high_extract, nullptr);
    const auto loaded_value = output_value_for(*graph, load->id);
    const auto copied_value = output_value_for(*graph, copy->id);
    const auto low_value = output_value_for(*graph, low_extract->id);
    const auto high_value = output_value_for(*graph, high_extract->id);
    ASSERT_TRUE(loaded_value);
    ASSERT_TRUE(copied_value);
    ASSERT_TRUE(low_value);
    ASSERT_TRUE(high_value);

    // The reverse prefilter must demand both ranges' shared copied container and then its LOAD producer only once.
    const auto packed_demand = recode::services::class_recovery::discover_packed_value_flow_demand(*graph, 64U);
    EXPECT_TRUE(packed_demand.complete);
    EXPECT_EQ(packed_demand.consumer_input_seed_count, 2U);
    EXPECT_EQ(packed_demand.transparent_transfer_edge_count, 1U);
    EXPECT_TRUE(packed_demand.value_ids.contains(*copied_value));
    EXPECT_TRUE(packed_demand.value_ids.contains(*loaded_value));
    const auto bounded_demand = recode::services::class_recovery::discover_packed_value_flow_demand(*graph, 1U);
    EXPECT_FALSE(bounded_demand.complete);
    EXPECT_EQ(bounded_demand.value_ids.size(), 1U);
    EXPECT_GE(bounded_demand.omitted_value_count, 1U);

    const auto model_result = class_recovery->build(*graph_service, "packed-copy-demand-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto function = std::ranges::find(model.functions, input.function.key,
                                            &SemanticFunctionManifest::function);
    ASSERT_NE(function, model.functions.end());
    const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
    /// Maps one graph-local value to its owning semantic occurrence so assertions cannot confuse function-local IDs.
    /// @param value_id Stable value identity from this fixture's immutable local graph.
    /// @return Matching value occurrence, or the model's end iterator when it was not indexed.
    const auto occurrence_for = [&](GlobalDfgId value_id) {
        return std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == function_index && occurrence.kind == SemanticNodeKind::value &&
                   occurrence.local_id == value_id;
        });
    };
    const auto low_occurrence = occurrence_for(*low_value);
    const auto high_occurrence = occurrence_for(*high_value);
    ASSERT_NE(low_occurrence, model.occurrences.end());
    ASSERT_NE(high_occurrence, model.occurrences.end());
    const auto low_index = static_cast<std::uint32_t>(low_occurrence - model.occurrences.begin());
    const auto high_index = static_cast<std::uint32_t>(high_occurrence - model.occurrences.begin());

    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10U && field.access_width_bytes == 8U &&
               !field.logical_bits;
    })) << "The physical LOAD stays one eight-byte memory access.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10U && field.access_width_bytes == 8U &&
               field.logical_bits == SemanticBitRange{0U, 32U} && field.content_occurrence == low_index;
    })) << "The low lane is recovered even though the LOAD reaches SUBPIECE through COPY.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10U && field.access_width_bytes == 8U &&
               field.logical_bits == SemanticBitRange{32U, 64U} && field.content_occurrence == high_index;
    })) << "The second consumer keeps its independent high-lane mapping.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == low_index && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bit_width == 32U;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == high_index && evidence.kind == SemanticTypeKind::integer &&
               evidence.bit_width == 32U;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits && relation.source_occurrence < model.occurrences.size() &&
               relation.destination_occurrence < model.occurrences.size() &&
               model.occurrences[relation.source_occurrence].local_id == *loaded_value &&
               model.occurrences[relation.destination_occurrence].local_id == *copied_value &&
               relation.source_bits == SemanticBitRange{0U, 64U} &&
               relation.destination_bits == SemanticBitRange{0U, 64U};
    })) << "The carrier COPY is exact only for its complete eight-byte value.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::computed_dependency &&
               relation.source_occurrence == low_index &&
               relation.transformation == SemanticTransformationKind::computed;
    })) << "Floating arithmetic remains a computed dependency from the extracted low lane.";

    const auto flow = graph_service->forward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, *loaded_value, graph->graph_version, {{0U, 64U}}});
    EXPECT_FALSE(flow.incomplete) << flow.incomplete_reason;
    /// Checks one transparent value-flow step without conflating endpoint IDs or bit-coordinate systems.
    /// @param source Exact source SSA value identity.
    /// @param destination Exact destination SSA value identity.
    /// @param opcode P-code operation that defines the transition.
    /// @param source_range Selected interval in the original source value.
    /// @param destination_range Selected interval in the operation's output value.
    /// @return True when one exact mapping transition matches both endpoint and range expectations.
    const auto has_transition = [&](GlobalDfgId source, GlobalDfgId destination,
                                    PcodeOpcode opcode, GlobalDfgBitRange source_range,
                                    GlobalDfgBitRange destination_range) {
        return std::ranges::any_of(flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
            return transition.source && !transition.source->is_operation &&
                   transition.source->id == source && !transition.destination.is_operation &&
                   transition.destination.id == destination && transition.operation == opcode &&
                   transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
                   transition.source_ranges == std::vector<GlobalDfgBitRange>{source_range} &&
                   transition.destination_ranges == std::vector<GlobalDfgBitRange>{destination_range};
        });
    };
    EXPECT_TRUE(has_transition(*loaded_value, *copied_value, PcodeOpcode::copy, {0U, 64U}, {0U, 64U}))
        << "The whole-width copy keeps the container provenance.";
    EXPECT_TRUE(has_transition(*copied_value, *low_value, PcodeOpcode::subpiece, {0U, 32U}, {0U, 32U}));
    EXPECT_TRUE(has_transition(*copied_value, *high_value, PcodeOpcode::subpiece, {32U, 64U}, {0U, 32U}));

    const auto packed_span = std::ranges::find(spans.spans(), "class_recovery.packed_value_projection",
                                               &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(packed_span, spans.spans().end());
    const auto read_queries = std::ranges::find(
        packed_span->attributes, "class_recovery.read_query_count", &telemetry::Field::key);
    const auto transfer_edges = std::ranges::find(
        packed_span->attributes, "class_recovery.demand_transfer_edge_count", &telemetry::Field::key);
    ASSERT_NE(read_queries, packed_span->attributes.end());
    ASSERT_NE(transfer_edges, packed_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(read_queries->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(transfer_edges->value));
    EXPECT_EQ(std::get<std::int64_t>(read_queries->value), 1);
    EXPECT_GE(std::get<std::int64_t>(transfer_edges->value), 1);
    EXPECT_EQ(packed_span->outcome, "ok");
    EXPECT_TRUE(std::ranges::any_of(packed_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.result" && std::get_if<std::string>(&field.value) &&
               *std::get_if<std::string>(&field.value) == "complete";
    })) << "The span keeps its exact domain completeness result separately from the metric-safe outcome bucket.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Packed value-flow projection completed" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "read_query_count" && std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 1;
               });
    })) << "One structured stage record summarizes all demanded read queries without logging per-operation data.";

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct WidePair { unsigned char prefix[0x10]; unsigned int low; unsigned int high; };\n"
        "void read_copied_lanes(WidePair *p) {\n"
        "    unsigned long long loaded = *(unsigned long long *)((char *)p + 0x10);\n"
        "    unsigned long long copied = loaded;\n"
        "    float low = bit_cast<float>((unsigned int)copied) * 2.0f;\n"
        "    unsigned int high = (unsigned int)(copied >> 32) + 1U;\n"
        "    (void)low; (void)high;\n"
        "}"}};
    const std::vector<GlobalDfgValueFlowOrigin> flow_origins{
        GlobalDfgValueFlowOrigin{input.function.key, *loaded_value, graph->graph_version, {{0U, 64U}}},
        GlobalDfgValueFlowOrigin{input.function.key, *copied_value, graph->graph_version, {{0U, 64U}}},
        GlobalDfgValueFlowOrigin{input.function.key, *low_value, graph->graph_version, {{0U, 32U}}},
        GlobalDfgValueFlowOrigin{input.function.key, *high_value, graph->graph_version, {{0U, 32U}}},
    };
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{input.function.key, *loaded_value, false, graph->graph_version},
        GlobalDfgSliceOrigin{input.function.key, *low_value, false, graph->graph_version},
        GlobalDfgSliceOrigin{input.function.key, *high_value, false, graph->graph_version},
    };
    verify_semantic_reports(
        *graph_service, "PackedDemandAcrossExactCopyBeforeSubpiece",
        "One eight-byte LOAD reaches two independent SUBPIECE consumers only after a width-preserving COPY. The low "
        "lane feeds floating arithmetic, the high lane feeds integer arithmetic, and the physical memory access stays "
        "one word. The report traces both lanes and shows the exact COPY as a transparent value-flow step.",
        report_functions, model,
        {"The physical source access remains one eight-byte LOAD at object offset +0x10.",
         "The semantic model recovers exact logical ranges [0,32) and [32,64) through the intermediate COPY.",
         "The two consumer lanes retain separate floating-point and integer use evidence."},
        {"The word may be a packed record, union, or transport container; the lane uses do not select source names."},
        {"The arithmetic outputs are exact copies of their lane inputs.",
         "The wide memory access is split into fabricated four-byte LOADs."},
        flow_origins, traversal_origins);
}

} // namespace recode::services::class_recovery::packed_demand_integration_tests
