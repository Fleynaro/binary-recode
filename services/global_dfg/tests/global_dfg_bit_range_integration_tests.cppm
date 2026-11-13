// Module purpose: This module verifies operation-transparent bit-range value flow on machine-derived Low P-code.
// It covers a 16-byte SIMD value stored to memory and later read through a four-byte lane, plus an unaligned packed
// field update whose three-bit and seven-bit fields cross ordinary byte boundaries. The canonical graph keeps every
// original operation; the range query hides only the intermediate operation nodes while exposing their witnesses.
module;

#include <gtest/gtest.h>

export module global_dfg.bit_range_integration_tests;

import std;
import recode.core.address;
import recode.core.contracts.global_dfg;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.global_dfg;
import recode.service.global_dfg.snapshot_codec;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::global_dfg::tests {

using namespace recode::core;
using namespace recode::core::contracts;
namespace telemetry = recode::observability::telemetry;

/// Converts an ordered Low P-code sequence into the immutable instruction snapshots accepted by Global DFG.
/// @param name Stable function entity and display label.
/// @param entry Address assigned to the first one-operation instruction.
/// @param operations Exact machine-derived P-code sequence; no call or return operands are synthesized.
/// @param memory_big_endian Target data byte order, absent when the fixture cannot prove it.
/// @return Standalone function input with one canonical operation per instruction.
[[nodiscard]] static GlobalDfgFunctionInput make_sequence_input(
    std::string name, std::uint64_t entry, std::vector<PcodeOp> operations,
    std::optional<bool> memory_big_endian = std::nullopt) {
    std::vector<Instruction> instructions;
    instructions.reserve(operations.size());
    for (std::size_t ordinal = 0U; ordinal < operations.size(); ++ordinal) {
        const auto address = entry + ordinal;
        // Separate instructions make every emitted operation and its address easy to audit in the report.
        instructions.push_back(instruction(
            name, Address{AddressSpaceId{"ram"}, address}, {std::move(operations[ordinal])}));
    }
    auto input = function_input(name, "ram", entry, std::move(instructions));
    input.memory_big_endian = memory_big_endian;
    return input;
}

/// Locates the SSA result produced by a specific canonical operation in a built graph.
/// @param graph Immutable local graph that owns the operation and value identities.
/// @param operation_id Stable local operation identifier.
/// @return Persistent output value identifier, or no value for a resultless or missing operation.
[[nodiscard]] static std::optional<GlobalDfgId> defined_value(const GlobalDfgLocalGraph& graph,
                                                              GlobalDfgId operation_id) {
    const auto operation = std::ranges::find(graph.operations, operation_id, &GlobalDfgOperation::id);
    if (operation == graph.operations.end() || !operation->output)
        return std::nullopt;
    const auto value = std::ranges::find_if(graph.values, [operation_id](const auto& candidate) {
        return candidate.defining_operation == operation_id;
    });
    return value == graph.values.end() ? std::nullopt : std::optional<GlobalDfgId>{value->id};
}

/// Finds one SSA value by the storage range exposed to Low P-code.
/// @param graph Immutable graph containing the selected register or temporary.
/// @param storage Exact address-space, offset, and width triple to locate.
/// @param kind Value category requested by the caller to distinguish an entry from a later version.
/// @return Matching persistent SSA identity, or no value when the fixture did not create that value.
[[nodiscard]] static std::optional<GlobalDfgId> value_at_storage(
    const GlobalDfgLocalGraph& graph, const StorageLocation& storage, GlobalDfgValueKind kind) {
    const auto value = std::ranges::find_if(graph.values, [&](const auto& candidate) {
        return candidate.storage == storage && candidate.kind == kind;
    });
    return value == graph.values.end() ? std::nullopt : std::optional<GlobalDfgId>{value->id};
}

/// Finds the operation-produced SSA value for one exact Low P-code output storage.
/// @param graph Immutable local graph containing the result and its defining operation.
/// @param storage Exact byte-addressed storage written by the expected operation.
/// @return Persistent output identity, or no value if no operation defines that storage.
[[nodiscard]] static std::optional<GlobalDfgId> output_for_storage(
    const GlobalDfgLocalGraph& graph, const StorageLocation& storage) {
    const auto operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == storage;
    });
    return operation == graph.operations.end() ? std::nullopt : defined_value(graph, operation->id);
}

/// Checks one semantic edge without confusing value identity, range precision, or operation provenance.
/// @param result Completed value-flow traversal returned by the service.
/// @param opcode Canonical P-code operation that must witness the transition.
/// @param source_id Persistent source value identity expected on the edge.
/// @param destination_id Persistent destination value or operation identity expected on the edge.
/// @param source_range Exact source interval in LSB-first value coordinates.
/// @param destination_range Exact destination interval in LSB-first value coordinates.
/// @param semantics Relation kind that distinguishes copies from computed influence.
/// @param precision Precision expected for this specific mapping.
/// @param destination_is_operation True when the selected sink is a memory or control operation.
/// @return True only when one returned transition matches every endpoint and semantic fact.
[[nodiscard]] static bool contains_value_flow_transition(
    const GlobalDfgValueFlowResult& result, PcodeOpcode opcode, GlobalDfgId source_id,
    GlobalDfgId destination_id, GlobalDfgBitRange source_range, GlobalDfgBitRange destination_range,
    GlobalDfgValueFlowSemantics semantics, GlobalDfgValueFlowPrecision precision,
    bool destination_is_operation = false) {
    return std::ranges::any_of(result.transitions, [&](const auto& transition) {
        return transition.source && !transition.source->is_operation &&
               transition.source->id == source_id && transition.destination.id == destination_id &&
               transition.destination.is_operation == destination_is_operation &&
               transition.operation == opcode &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{source_range} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{destination_range} &&
               transition.semantics == semantics && transition.precision == precision;
    });
}

/// Builds a vector-to-memory copy followed by a lane-sized read, arithmetic transform, and result STORE.
/// @param memory_big_endian Optional target byte order; empty models machine facts that do not define it.
/// @return Low P-code with explicit 16-byte and four-byte RAM accesses.
[[nodiscard]] static GlobalDfgFunctionInput simd_wide_store_narrow_load_fixture(
    std::optional<bool> memory_big_endian = false) {
    constexpr std::uint64_t entry = 0x1a000U;
    constexpr std::uint64_t source_address = 0x5000U;
    constexpr std::uint64_t copied_address = 0x6000U;
    constexpr std::uint64_t result_address = 0x7000U;
    const auto xmm0 = storage("register", 0x100U, 16U);
    const auto xmm1_db = storage("register", 0x10cU, 4U);
    std::vector<PcodeOp> operations;
    operations.push_back(operation(PcodeOpcode::load, xmm0,
                                   {storage("const", 1U, 8U), storage("const", source_address, 8U)},
                                   memory_space("ram")));
    operations.push_back(operation(PcodeOpcode::store, std::nullopt,
                                   {storage("const", 1U, 8U), storage("const", copied_address, 8U), xmm0},
                                   memory_space("ram")));
    operations.push_back(operation(PcodeOpcode::load, xmm1_db,
                                   {storage("const", 1U, 8U), storage("const", copied_address + 4U, 8U)},
                                   memory_space("ram")));
    operations.push_back(operation(PcodeOpcode::float_mult, xmm1_db,
                                   {xmm1_db, storage("const", 0x40000000U, 4U)}));
    operations.push_back(operation(PcodeOpcode::store, std::nullopt,
                                   {storage("const", 1U, 8U), storage("const", result_address, 8U), xmm1_db},
                                   memory_space("ram")));
    operations.push_back(operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}));
    return make_sequence_input("simd_wide_store_narrow_load", entry, std::move(operations), memory_big_endian);
}

/// Builds paired extracts, a PIECE composition, and a zero extension from one eight-byte symbolic entry value.
/// @return Low P-code fixture with independently addressable low/high halves and a zero-filled high extension.
[[nodiscard]] static GlobalDfgFunctionInput subpiece_piece_and_zext_fixture() {
    constexpr std::uint64_t entry = 0x1c000U;
    const auto source = storage("register", 0x300U, 8U);
    const auto low = storage("unique", 0x400U, 4U);
    const auto high = storage("unique", 0x404U, 4U);
    const auto joined = storage("unique", 0x408U, 8U);
    const auto zero_extended = storage("unique", 0x410U, 8U);
    std::vector<PcodeOp> operations;
    operations.push_back(operation(PcodeOpcode::subpiece, low, {source, storage("const", 0U, 4U)}));
    operations.push_back(operation(PcodeOpcode::subpiece, high, {source, storage("const", 4U, 4U)}));
    operations.push_back(operation(PcodeOpcode::piece, joined, {high, low}));
    operations.push_back(operation(PcodeOpcode::int_zext, zero_extended, {low}));
    operations.push_back(operation(PcodeOpcode::store, std::nullopt,
                                   {storage("const", 1U, 8U), storage("const", 0x9000U, 8U), joined},
                                   memory_space("ram")));
    operations.push_back(operation(PcodeOpcode::store, std::nullopt,
                                   {storage("const", 1U, 8U), storage("const", 0x9010U, 8U), zero_extended},
                                   memory_space("ram")));
    operations.push_back(operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}));
    return make_sequence_input("subpiece_piece_zext", entry, std::move(operations));
}

/// Builds a 3-bit plus 7-bit packed field, then extracts, increments, masks, and reinserts the seven-bit field.
/// @return Low P-code fixture whose seven-bit field starts at bit three and crosses the byte boundary.
[[nodiscard]] static GlobalDfgFunctionInput packed_three_and_seven_bit_fixture() {
    constexpr std::uint64_t entry = 0x1b000U;
    const auto field_a = storage("register", 0x200U, 2U);
    const auto field_b = storage("register", 0x202U, 2U);
    const auto old_container = storage("register", 0x204U, 2U);
    const auto masked_a = storage("unique", 0x300U, 2U);
    const auto masked_b = storage("unique", 0x302U, 2U);
    const auto shifted_b = storage("unique", 0x304U, 2U);
    const auto a_and_b = storage("unique", 0x306U, 2U);
    const auto old_high = storage("unique", 0x308U, 2U);
    const auto packed = storage("unique", 0x30aU, 2U);
    const auto extracted_wide = storage("unique", 0x30cU, 2U);
    const auto extracted_b = storage("unique", 0x30eU, 2U);
    const auto incremented_b = storage("unique", 0x310U, 2U);
    const auto wrapped_b = storage("unique", 0x312U, 2U);
    const auto shifted_back = storage("unique", 0x314U, 2U);
    const auto preserved = storage("unique", 0x316U, 2U);
    const auto updated = storage("unique", 0x318U, 2U);
    std::vector<PcodeOp> operations;
    operations.push_back(operation(PcodeOpcode::int_and, masked_a, {field_a, storage("const", 0x7U, 2U)}));
    operations.push_back(operation(PcodeOpcode::int_and, masked_b, {field_b, storage("const", 0x7fU, 2U)}));
    operations.push_back(operation(PcodeOpcode::int_left, shifted_b, {masked_b, storage("const", 3U, 2U)}));
    operations.push_back(operation(PcodeOpcode::int_or, a_and_b, {masked_a, shifted_b}));
    operations.push_back(operation(PcodeOpcode::int_and, old_high,
                                   {old_container, storage("const", 0xfc00U, 2U)}));
    operations.push_back(operation(PcodeOpcode::int_or, packed, {a_and_b, old_high}));
    operations.push_back(operation(PcodeOpcode::int_right, extracted_wide,
                                   {packed, storage("const", 3U, 2U)}));
    operations.push_back(operation(PcodeOpcode::int_and, extracted_b,
                                   {extracted_wide, storage("const", 0x7fU, 2U)}));
    operations.push_back(operation(PcodeOpcode::int_add, incremented_b,
                                   {extracted_b, storage("const", 1U, 2U)}));
    operations.push_back(operation(PcodeOpcode::int_and, wrapped_b,
                                   {incremented_b, storage("const", 0x7fU, 2U)}));
    operations.push_back(operation(PcodeOpcode::int_left, shifted_back,
                                   {wrapped_b, storage("const", 3U, 2U)}));
    operations.push_back(operation(PcodeOpcode::int_and, preserved,
                                   {packed, storage("const", 0xfc07U, 2U)}));
    operations.push_back(operation(PcodeOpcode::int_or, updated, {preserved, shifted_back}));
    operations.push_back(operation(PcodeOpcode::store, std::nullopt,
                                   {storage("const", 1U, 8U), storage("const", 0x8000U, 8U), updated},
                                   memory_space("ram")));
    operations.push_back(operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}));
    return make_sequence_input("packed_three_and_seven_bit_fields", entry, std::move(operations), false);
}

/// Verifies that optional target byte order remains explicit across the portable snapshot boundary.
/// @return No value; GoogleTest reports a codec contract failure when reload changes or invents endianness.
TEST(GlobalDfgBitRangeIntegration, SnapshotPreservesExplicitAndUnknownDataByteOrder) {
    auto little_endian = packed_three_and_seven_bit_fixture();
    GlobalDfgPortableSnapshot snapshot;
    snapshot.functions.push_back(little_endian);
    const auto encoded = encode_global_dfg_snapshot(snapshot);
    ASSERT_TRUE(encoded);
    const auto decoded = decode_global_dfg_snapshot(*encoded);
    ASSERT_TRUE(decoded);
    ASSERT_EQ(decoded->functions.size(), 1U);
    const std::optional<bool> expected_little_endian{false};
    EXPECT_EQ(decoded->functions.front().memory_big_endian, expected_little_endian);

    auto unknown_order = std::move(little_endian);
    unknown_order.memory_big_endian.reset();
    snapshot.functions.assign(1U, std::move(unknown_order));
    const auto unknown_encoded = encode_global_dfg_snapshot(snapshot);
    ASSERT_TRUE(unknown_encoded);
    const auto unknown_decoded = decode_global_dfg_snapshot(*unknown_encoded);
    ASSERT_TRUE(unknown_decoded);
    ASSERT_EQ(unknown_decoded->functions.size(), 1U);
    EXPECT_FALSE(unknown_decoded->functions.front().memory_big_endian);

    // Schema v1 predates byte-order facts, machine-data image arrays, and digest-only body provenance.
    auto legacy_encoded = *unknown_encoded;
    const auto schema_field = legacy_encoded.find("\"schemaVersion\":6");
    ASSERT_NE(schema_field, std::string::npos);
    legacy_encoded.replace(schema_field, std::string{"\"schemaVersion\":6"}.size(), "\"schemaVersion\":1");
    for (const auto property : {std::string{",\"machineDataRegions\":[]"},
                                std::string{",\"machineDataRelocations\":[]"},
                                std::string{",\"sourceBodyManifest\":null"}}) {
        const auto image_property = legacy_encoded.find(property);
        ASSERT_NE(image_property, std::string::npos);
        legacy_encoded.erase(image_property, property.size());
    }
    const auto optional_field = legacy_encoded.find(",\"memoryBigEndian\":null");
    ASSERT_NE(optional_field, std::string::npos);
    legacy_encoded.erase(optional_field, std::string{",\"memoryBigEndian\":null"}.size());
    const auto legacy_decoded = decode_global_dfg_snapshot(legacy_encoded);
    ASSERT_TRUE(legacy_decoded);
    ASSERT_EQ(legacy_decoded->functions.size(), 1U);
    EXPECT_FALSE(legacy_decoded->functions.front().memory_big_endian);

    // A malformed non-boolean byte-order fact must fail instead of being coerced to a target layout.
    auto malformed_encoded = *unknown_encoded;
    const auto null_field = malformed_encoded.find("\"memoryBigEndian\":null");
    ASSERT_NE(null_field, std::string::npos);
    malformed_encoded.replace(null_field, std::string{"\"memoryBigEndian\":null"}.size(),
                              "\"memoryBigEndian\":1");
    EXPECT_FALSE(decode_global_dfg_snapshot(malformed_encoded));
}

/// Verifies byte-accurate projection from a 16-byte XMM STORE into the second four-byte lane of a later LOAD.
/// The backward route must recover source bits [32,64), and the forward route must keep FLOAT_MULT marked as a
/// computed dependency while preserving the original LOAD, STORE, and arithmetic witnesses in the canonical graph.
TEST(GlobalDfgBitRangeIntegration, SimdWideStoreProjectsSecondLaneIntoNarrowLoad) {
    telemetry::SpanCaptureScope spans;
    auto input = simd_wide_store_narrow_load_fixture();
    const auto xmm0 = storage("register", 0x100U, 16U);
    const auto xmm1_db = storage("register", 0x10cU, 4U);
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    ASSERT_EQ(graph.memory_accesses.size(), 4U);
    EXPECT_EQ(std::ranges::count(graph.memory_accesses, 16U, &GlobalDfgMemoryAccess::size_bytes), 2);
    EXPECT_EQ(std::ranges::count(graph.memory_accesses, 4U, &GlobalDfgMemoryAccess::size_bytes), 2);

    const auto wide_load = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load && candidate.low_pcode.output == xmm0;
    });
    const auto lane_load = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load && candidate.low_pcode.output == xmm1_db;
    });
    const auto multiply = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::float_mult && candidate.low_pcode.output == xmm1_db;
    });
    ASSERT_NE(wide_load, graph.operations.end());
    ASSERT_NE(lane_load, graph.operations.end());
    ASSERT_NE(multiply, graph.operations.end());
    const auto wide_value = defined_value(graph, wide_load->id);
    const auto lane_value = defined_value(graph, lane_load->id);
    const auto multiplied_value = defined_value(graph, multiply->id);
    ASSERT_TRUE(wide_value);
    ASSERT_TRUE(lane_value);
    ASSERT_TRUE(multiplied_value);

    const GlobalDfgValueFlowOrigin source_lane{input.function.key, *wide_value, graph.graph_version, {{32U, 64U}}};
    const GlobalDfgValueFlowOrigin result_lane{input.function.key, *multiplied_value, graph.graph_version,
                                               {{0U, 32U}}};
    const auto backward = service.backward_value_flow(result_lane);
    const auto forward = service.forward_value_flow(source_lane);
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    const auto wide_reference = GlobalDfgNodeRef{graph.function, graph.graph_version, *wide_value, false};
    EXPECT_NE(std::ranges::find(backward.nodes, wide_reference), backward.nodes.end())
        << "The 4-byte read at destination+4 must map back to bits [32,64) of the 16-byte value.";
    const auto projected_lane = std::ranges::find_if(backward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::load && transition.source_ranges ==
                   std::vector<GlobalDfgBitRange>{{32U, 64U}} && transition.destination_ranges ==
                   std::vector<GlobalDfgBitRange>{{0U, 32U}} &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    });
    ASSERT_NE(projected_lane, backward.transitions.end());
    EXPECT_EQ(projected_lane->certainty, GlobalDfgProofState::must)
        << "The single constant-address STORE precedes the LOAD with no intervening write or branch.";
    EXPECT_TRUE(std::ranges::any_of(projected_lane->witnesses, [&](const auto& witness) {
        return witness.is_operation && witness.id == lane_load->id;
    }));
    EXPECT_TRUE(std::ranges::any_of(projected_lane->witnesses, [&](const auto& witness) {
        const auto operation = std::ranges::find(graph.operations, witness.id, &GlobalDfgOperation::id);
        return witness.is_operation && operation != graph.operations.end() &&
               operation->low_pcode.opcode == PcodeOpcode::store;
    })) << "The range transition must retain the 16-byte STORE that connects the vector to the narrow load.";
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::float_mult &&
               transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency &&
               transition.precision == GlobalDfgValueFlowPrecision::conservative_support;
    })) << "FLOAT_MULT is an arithmetic transform; the route must never label it an exact copy.";
    const auto forward_projected_lane = std::ranges::find_if(forward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::load && transition.source_ranges ==
                   std::vector<GlobalDfgBitRange>{{32U, 64U}} && transition.destination_ranges ==
                   std::vector<GlobalDfgBitRange>{{0U, 32U}} &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    });
    ASSERT_NE(forward_projected_lane, forward.transitions.end());
    EXPECT_EQ(forward_projected_lane->certainty, GlobalDfgProofState::must)
        << "Forward and backward queries must agree on the same single-store, non-aliased byte projection.";

    const auto source_origin = GlobalDfgSliceOrigin{input.function.key, *wide_value, false, graph.graph_version};
    std::map<std::string, std::string> register_names{
        {"register:0x100:16", "XMM0_vector"}, {"register:0x10c:4", "XMM1_Db"}};
    register_names.emplace("register:0x10c:4", "XMM1_Db");
    report::verify_function_report(
        service, "SimdWideStoreProjectsSecondLaneIntoNarrowLoad",
        "Projects one 32-bit lane from a later narrow memory read back into the second lane of a 16-byte SIMD value.",
        {{input, built.value(), std::move(register_names),
          "void transform_second_lane(float4 *source, float4 *destination) {\n"
          "    __m128 wide = load_16_bytes(source);\n"
          "    store_16_bytes(destination, wide);\n"
          "    float lane_1 = load_4_bytes((char *)destination + 4);\n"
          "    store_4_bytes((char *)destination + 0x1000, lane_1 * 2.0f);\n"
          "}"}},
        {"The 16-byte XMM0 value is stored at 0x6000; the later 4-byte LOAD at 0x6004 selects source bits [32,64).",
         "The explicit little-endian machine fact allows the memory byte interval to map to value bits without guessing.",
         "Backward traversal from the FLOAT_MULT result reaches the original 16-byte LOAD through the exact lane projection.",
         "FLOAT_MULT remains a computed dependency and is shown with its canonical P-code witness."},
        false, {}, {}, {source_origin}, false, {source_lane, result_lane});

    bool saw_backward_span = false;
    bool saw_forward_span = false;
    bool saw_transition_count = false;
    for (const auto& span : spans.spans()) {
        if (span.name == "global_dfg.query.backward_value_flow") {
            saw_backward_span = true;
            saw_transition_count = saw_transition_count || std::ranges::any_of(span.attributes, [](const auto& field) {
                return field.key == "recode.global_dfg.value_flow.transition_count";
            });
        }
        if (span.name == "global_dfg.query.forward_value_flow")
            saw_forward_span = true;
    }
    EXPECT_TRUE(saw_backward_span);
    EXPECT_TRUE(saw_forward_span);
    EXPECT_TRUE(saw_transition_count);
}

/// Verifies that explicit big-endian layout maps a memory lane from [64,96), rather than the little-endian [32,64).
/// @return No value; failures identify a wrong byte-to-bit projection or a disagreement between query directions.
TEST(GlobalDfgBitRangeIntegration, BigEndianWideStoreProjectsFourthMemoryLanePrecisely) {
    auto input = simd_wide_store_narrow_load_fixture(true);
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    const auto xmm0 = storage("register", 0x100U, 16U);
    const auto xmm1_db = storage("register", 0x10cU, 4U);
    const auto wide_load = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load && candidate.low_pcode.output == xmm0;
    });
    const auto lane_load = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load && candidate.low_pcode.output == xmm1_db;
    });
    ASSERT_NE(wide_load, graph.operations.end());
    ASSERT_NE(lane_load, graph.operations.end());
    const auto wide_value = defined_value(graph, wide_load->id);
    const auto lane_value = defined_value(graph, lane_load->id);
    ASSERT_TRUE(wide_value);
    ASSERT_TRUE(lane_value);
    const GlobalDfgValueFlowOrigin source{input.function.key, *wide_value, graph.graph_version, {{64U, 96U}}};
    const GlobalDfgValueFlowOrigin destination{input.function.key, *lane_value, graph.graph_version, {{0U, 32U}}};
    const auto forward = service.forward_value_flow(source);
    const auto backward = service.backward_value_flow(destination);
    const auto is_expected_lane = [](const auto& transition) {
        return transition.operation == PcodeOpcode::load &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{64U, 96U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}} &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.certainty == GlobalDfgProofState::must;
    };
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, is_expected_lane));
    EXPECT_TRUE(std::ranges::any_of(backward.transitions, is_expected_lane));
    EXPECT_FALSE(std::ranges::any_of(forward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::load &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{32U, 64U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}} &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    })) << "Big-endian memory byte four must map to value bits [64,96), not [32,64).";

    report::verify_function_report(
        service, "SimdWideStoreProjectsFourthMemoryLaneBigEndian",
        "Uses explicit big-endian machine facts to map a memory lane into its 16-byte value bits.",
        {{input, built.value(), {{"register:0x100:16", "XMM0_vector"}, {"register:0x10c:4", "XMM1_Db"}},
          "void transform_fourth_memory_lane_big_endian(float4 *source, float4 *destination) {\n"
          "    __m128 wide = load_16_bytes(source);\n"
          "    store_16_bytes(destination, wide);\n"
          "    float lane = load_4_bytes((char *)destination + 4);\n"
          "    consume(lane);\n"
          "}"}},
        {"A big-endian LOAD4 at memory offset +4 selects value bits [64,96) from the 16-byte STORE source.",
         "The exact mapping is must in both directions because one known-address STORE reaches the LOAD.",
         "Little-endian [32,64) is explicitly rejected for the same memory offset."},
        false, {}, {}, {}, false, {source, destination});
}

/// Verifies that a partial vector-to-lane projection stays unresolved without target byte-order metadata.
/// @return No value; assertions forbid exact claims when the byte-to-bit coordinate system is unknown.
TEST(GlobalDfgBitRangeIntegration, MissingByteOrderKeepsPartialLaneProjectionUnresolved) {
    auto input = simd_wide_store_narrow_load_fixture(std::nullopt);
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    const auto xmm0 = storage("register", 0x100U, 16U);
    const auto xmm1_db = storage("register", 0x10cU, 4U);
    const auto wide_load = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load && candidate.low_pcode.output == xmm0;
    });
    const auto lane_load = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load && candidate.low_pcode.output == xmm1_db;
    });
    ASSERT_NE(wide_load, graph.operations.end());
    ASSERT_NE(lane_load, graph.operations.end());
    const auto wide_value = defined_value(graph, wide_load->id);
    const auto lane_value = defined_value(graph, lane_load->id);
    ASSERT_TRUE(wide_value);
    ASSERT_TRUE(lane_value);
    const GlobalDfgValueFlowOrigin source{input.function.key, *wide_value, graph.graph_version, {{32U, 64U}}};
    const GlobalDfgValueFlowOrigin destination{input.function.key, *lane_value, graph.graph_version, {{0U, 32U}}};
    const auto forward = service.forward_value_flow(source);
    const auto backward = service.backward_value_flow(destination);
    EXPECT_TRUE(forward.incomplete);
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::load &&
               transition.semantics == GlobalDfgValueFlowSemantics::unresolved_dependency &&
               transition.precision == GlobalDfgValueFlowPrecision::unresolved;
    })) << "Without an explicit byte order, the query must show a frontier, not an exact lane map.";
    EXPECT_TRUE(std::ranges::any_of(forward.frontiers, [&](const auto& frontier) {
        return frontier.node && frontier.node->id == *wide_value &&
               frontier.ranges == std::vector<GlobalDfgBitRange>{{32U, 64U}};
    })) << "The unresolved route must retain the selected XMM lane on its frontier.";
    EXPECT_FALSE(std::ranges::any_of(forward.frontiers, [](const auto& frontier) {
        return frontier.ranges.empty();
    })) << "An unknown byte layout still has a known selected source lane.";
    EXPECT_FALSE(std::ranges::any_of(forward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::load &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{32U, 64U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}} &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::load &&
               transition.semantics == GlobalDfgValueFlowSemantics::unresolved_dependency &&
               transition.precision == GlobalDfgValueFlowPrecision::unresolved;
    }));

    report::verify_function_report(
        service, "SimdWideStoreProjectsLaneWithoutKnownByteOrder",
        "Shows an unresolved wide-to-narrow lane route when byte order is absent from the machine facts.",
        {{input, built.value(), {{"register:0x100:16", "XMM0_vector"}, {"register:0x10c:4", "XMM1_Db"}},
          "void transform_lane_without_layout_facts(float4 *source, float4 *destination) {\n"
          "    __m128 wide = load_16_bytes(source);\n"
          "    store_16_bytes(destination, wide);\n"
          "    float lane = load_4_bytes((char *)destination + 4);\n"
          "    consume(lane);\n"
          "}"}},
        {"The input omits target byte order, so memory byte +4 has no proven scalar bit-coordinate mapping.",
         "Both directions expose unresolved ranges rather than claiming [32,64) or [64,96) as exact.",
         "The canonical LOAD and STORE operations remain visible as transition witnesses."},
        false, {}, {}, {}, false, {source, destination});
}

/// Verifies exact unaligned field placement, mask pruning, arithmetic support, and re-insertion provenance.
/// The 3-bit field occupies [0,3), the 7-bit field occupies [3,10), and unrelated field-A bits must not leak into
/// the selected seven-bit output range after the mask/shift/OR sequence.
TEST(GlobalDfgBitRangeIntegration, PackedThreeAndSevenBitFieldsTraverseMasksAndArithmetic) {
    telemetry::SpanCaptureScope spans;
    auto input = packed_three_and_seven_bit_fixture();
    const auto field_a = storage("register", 0x200U, 2U);
    const auto field_b = storage("register", 0x202U, 2U);
    const auto updated_storage = storage("unique", 0x318U, 2U);
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    const auto updated_operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::int_or &&
               candidate.low_pcode.output == updated_storage;
    });
    ASSERT_NE(updated_operation, graph.operations.end());
    const auto updated_value = defined_value(graph, updated_operation->id);
    const auto masked_a_operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::int_and &&
               candidate.low_pcode.output == storage("unique", 0x300U, 2U);
    });
    ASSERT_NE(masked_a_operation, graph.operations.end());
    const auto masked_a_value = defined_value(graph, masked_a_operation->id);
    const auto entry_a = value_at_storage(graph, field_a, GlobalDfgValueKind::local_entry);
    const auto entry_b = value_at_storage(graph, field_b, GlobalDfgValueKind::local_entry);
    // Resolve each intermediate by its declared unique-space output so the route oracle remains independent of
    // traversal order and can name every expected source/destination pair.
    /// @param output_storage Exact Low P-code destination storage whose SSA output is needed in the route oracle.
    /// @return Persistent SSA result for that storage, or no value if the fixture is malformed.
    const auto output_for = [&](const StorageLocation& output_storage) -> std::optional<GlobalDfgId> {
        const auto operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.low_pcode.output == output_storage;
        });
        return operation == graph.operations.end() ? std::nullopt : defined_value(graph, operation->id);
    };
    const auto masked_b_value = output_for(storage("unique", 0x302U, 2U));
    const auto shifted_b_value = output_for(storage("unique", 0x304U, 2U));
    const auto merged_value = output_for(storage("unique", 0x306U, 2U));
    const auto packed_value = output_for(storage("unique", 0x30aU, 2U));
    const auto extracted_wide_value = output_for(storage("unique", 0x30cU, 2U));
    const auto extracted_b_value = output_for(storage("unique", 0x30eU, 2U));
    const auto incremented_b_value = output_for(storage("unique", 0x310U, 2U));
    const auto wrapped_b_value = output_for(storage("unique", 0x312U, 2U));
    const auto shifted_back_value = output_for(storage("unique", 0x314U, 2U));
    const auto store_operation = std::ranges::find_if(graph.operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::store;
    });
    ASSERT_TRUE(updated_value);
    ASSERT_TRUE(masked_a_value);
    ASSERT_TRUE(entry_a);
    ASSERT_TRUE(entry_b);
    ASSERT_TRUE(masked_b_value);
    ASSERT_TRUE(shifted_b_value);
    ASSERT_TRUE(merged_value);
    ASSERT_TRUE(packed_value);
    ASSERT_TRUE(extracted_wide_value);
    ASSERT_TRUE(extracted_b_value);
    ASSERT_TRUE(incremented_b_value);
    ASSERT_TRUE(wrapped_b_value);
    ASSERT_TRUE(shifted_back_value);
    ASSERT_NE(store_operation, graph.operations.end());

    const GlobalDfgValueFlowOrigin packed_field{input.function.key, *updated_value, graph.graph_version,
                                                {{3U, 10U}}};
    const GlobalDfgValueFlowOrigin source_field{input.function.key, *entry_b, graph.graph_version, {{0U, 7U}}};
    const GlobalDfgValueFlowOrigin masked_a_field{input.function.key, *masked_a_value, graph.graph_version,
                                                  {{3U, 10U}}};
    const auto backward = service.backward_value_flow(packed_field);
    const auto forward = service.forward_value_flow(source_field);
    const auto masked_a_backward = service.backward_value_flow(masked_a_field);
    EXPECT_TRUE(backward.incomplete);
    EXPECT_EQ(backward.incomplete_reason, "no_caller_for_implicit_entry")
        << "The only unresolved frontier is the stand-alone fixture's callerless function-entry input.";
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_FALSE(masked_a_backward.incomplete) << masked_a_backward.incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(masked_a_backward.transitions, [](const auto& transition) {
        return !transition.source && transition.semantics == GlobalDfgValueFlowSemantics::constant_fill &&
               transition.constant_bit_value == false &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{3U, 10U}};
    })) << "Masking field A with 0x7 produces explicit zero bits outside [0,3), not a dependency on field A.";
    EXPECT_TRUE(std::ranges::none_of(masked_a_backward.transitions, [](const auto& transition) {
        return transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency;
    })) << "A known mask result is a zero fill, not a computed flow from the discarded operand.";
    const GlobalDfgNodeRef input_a_ref{graph.function, graph.graph_version, *entry_a, false};
    const GlobalDfgNodeRef input_b_ref{graph.function, graph.graph_version, *entry_b, false};
    EXPECT_EQ(std::ranges::find(backward.nodes, input_a_ref), backward.nodes.end())
        << "Known zeroes from the field-A mask and preserved-field mask must prune unrelated bits [3,10).";
    EXPECT_NE(std::ranges::find(backward.nodes, input_b_ref), backward.nodes.end());
    EXPECT_TRUE(std::ranges::any_of(backward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::int_add &&
               transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency &&
               transition.precision == GlobalDfgValueFlowPrecision::conservative_support;
    })) << "Incrementing the seven-bit field creates carry-aware computed dependence.";
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::int_left &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 7U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{3U, 10U}} &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    })) << "The bit-position translation must preserve the exact [0,7) to [3,10) lane map.";
    EXPECT_TRUE(std::ranges::all_of(backward.transitions, [](const auto& transition) {
        return transition.semantics != GlobalDfgValueFlowSemantics::computed_dependency ||
               transition.precision != GlobalDfgValueFlowPrecision::exact_mapping;
    }));

    // This independent route oracle checks every hop in both directions, so a graph that merely contains the right
    // entry and result nodes cannot pass while skipping a mask, lane shift, carry-producing ADD, or reinsertion step.
    /// @param route Result whose returned transitions must contain the expected connected packed-field path.
    /// @param forward_query Whether the query starts at the field input and therefore reaches the terminal STORE.
    /// @return No value; reports each missing exact/computed hop as an independent assertion failure.
    const auto verify_complete_field_route = [&](const GlobalDfgValueFlowResult& route, bool forward_query) {
        const auto exact = GlobalDfgValueFlowSemantics::exact_identity;
        const auto selected = GlobalDfgValueFlowSemantics::extraction_or_composition;
        const auto exact_map = GlobalDfgValueFlowPrecision::exact_mapping;
        const auto computed = GlobalDfgValueFlowSemantics::computed_dependency;
        const auto conservative = GlobalDfgValueFlowPrecision::conservative_support;
        std::vector expected_edges{
            std::tuple{PcodeOpcode::int_and, *entry_b, *masked_b_value, GlobalDfgBitRange{0U, 7U},
                       GlobalDfgBitRange{0U, 7U}, exact, exact_map, false},
            std::tuple{PcodeOpcode::int_left, *masked_b_value, *shifted_b_value, GlobalDfgBitRange{0U, 7U},
                       GlobalDfgBitRange{3U, 10U}, selected, exact_map, false},
            std::tuple{PcodeOpcode::int_or, *shifted_b_value, *merged_value, GlobalDfgBitRange{3U, 10U},
                       GlobalDfgBitRange{3U, 10U}, exact, exact_map, false},
            std::tuple{PcodeOpcode::int_or, *merged_value, *packed_value, GlobalDfgBitRange{3U, 10U},
                       GlobalDfgBitRange{3U, 10U}, exact, exact_map, false},
            std::tuple{PcodeOpcode::int_right, *packed_value, *extracted_wide_value,
                       GlobalDfgBitRange{3U, 10U}, GlobalDfgBitRange{0U, 7U}, selected, exact_map, false},
            std::tuple{PcodeOpcode::int_and, *extracted_wide_value, *extracted_b_value,
                       GlobalDfgBitRange{0U, 7U}, GlobalDfgBitRange{0U, 7U}, exact, exact_map, false},
            std::tuple{PcodeOpcode::int_add, *extracted_b_value, *incremented_b_value,
                       GlobalDfgBitRange{0U, 7U},
                       forward_query ? GlobalDfgBitRange{0U, 16U} : GlobalDfgBitRange{0U, 7U},
                       computed, conservative, false},
            std::tuple{PcodeOpcode::int_and, *incremented_b_value, *wrapped_b_value,
                       GlobalDfgBitRange{0U, 7U}, GlobalDfgBitRange{0U, 7U}, exact, exact_map, false},
            std::tuple{PcodeOpcode::int_left, *wrapped_b_value, *shifted_back_value,
                       GlobalDfgBitRange{0U, 7U}, GlobalDfgBitRange{3U, 10U}, selected, exact_map, false},
            std::tuple{PcodeOpcode::int_or, *shifted_back_value, *updated_value,
                       GlobalDfgBitRange{3U, 10U}, GlobalDfgBitRange{3U, 10U}, exact, exact_map, false},
        };
        // The forward query demonstrates the final memory consumer; a backward query from the stored value has no
        // reason to include that downstream STORE in its dependency path.
        if (forward_query)
            expected_edges.push_back(std::tuple{PcodeOpcode::store, *updated_value, store_operation->id,
                                                GlobalDfgBitRange{3U, 10U}, GlobalDfgBitRange{3U, 10U}, exact,
                                                exact_map, true});
        for (const auto& [opcode, source_id, destination_id, source_range, destination_range,
                          semantics, precision, destination_is_operation] : expected_edges) {
            EXPECT_TRUE(contains_value_flow_transition(route, opcode, source_id, destination_id,
                                                       source_range, destination_range, semantics, precision,
                                                       destination_is_operation))
                << "Missing route hop " << pcode_opcode_name(opcode) << " from V" << source_id << " to "
                << (destination_is_operation ? "O" : "V") << destination_id << ".";
        }
    };
    verify_complete_field_route(forward, true);
    verify_complete_field_route(backward, false);

    const auto output_origin = GlobalDfgSliceOrigin{input.function.key, *updated_value, false, graph.graph_version};
    report::verify_function_report(
        service, "UnalignedThreeAndSevenBitFieldUpdate",
        "Traces an unaligned three-bit and seven-bit field through construction, extraction, increment, masking, and re-insertion.",
        {{input, built.value(), {},
          "uint16_t update_fields(uint16_t old, uint16_t a, uint16_t b) {\n"
          "    uint16_t packed = (old & 0xfc00u) | (a & 0x7u) | ((b & 0x7fu) << 3);\n"
          "    uint16_t field_b = (packed >> 3) & 0x7fu;\n"
          "    uint16_t next_b = (field_b + 1u) & 0x7fu;\n"
          "    return (packed & 0xfc07u) | (next_b << 3);\n"
          "}"}},
        {"Field A occupies bits [0,3), and field B occupies unaligned bits [3,10), crossing the byte boundary.",
         "AND/OR known-bit propagation removes the masked field-A dependency from the selected B-field route.",
         "INT_ADD is rendered as computed carry support; the output is not described as a copied field.",
        "The final shift maps source bits [0,7) exactly to packed bits [3,10).",
        "A backward query on the field-A mask reports a zero-fill frontier for [3,10) and never routes those bits from field A."},
        false, {}, {}, {output_origin}, false, {source_field, packed_field, masked_a_field});

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.backward_value_flow" &&
               std::ranges::any_of(span.attributes, [](const auto& field) {
                   return field.key == "recode.global_dfg.value_flow.computed_transition_count";
               });
    })) << "The instrumented query span must expose its computed-relation count.";
}

/// Verifies transparent traversal through SUBPIECE extraction, PIECE composition, and INT_ZEXT constant fill.
/// Both query directions retain their semantic bit coordinates while the graph preserves each original opcode.
TEST(GlobalDfgBitRangeIntegration, SubpiecePieceAndZeroExtensionPreserveBitCoordinates) {
    auto input = subpiece_piece_and_zext_fixture();
    const auto source_storage = storage("register", 0x300U, 8U);
    const auto low_storage = storage("unique", 0x400U, 4U);
    const auto high_storage = storage("unique", 0x404U, 4U);
    const auto joined_storage = storage("unique", 0x408U, 8U);
    const auto zext_storage = storage("unique", 0x410U, 8U);
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    const auto source_value = value_at_storage(graph, source_storage, GlobalDfgValueKind::local_entry);
    const auto joined_operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::piece && candidate.low_pcode.output == joined_storage;
    });
    const auto zext_operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::int_zext && candidate.low_pcode.output == zext_storage;
    });
    const auto low_operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::subpiece && candidate.low_pcode.output == low_storage;
    });
    const auto high_operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::subpiece && candidate.low_pcode.output == high_storage;
    });
    ASSERT_TRUE(source_value);
    ASSERT_NE(joined_operation, graph.operations.end());
    ASSERT_NE(zext_operation, graph.operations.end());
    ASSERT_NE(low_operation, graph.operations.end());
    ASSERT_NE(high_operation, graph.operations.end());
    const auto joined_value = defined_value(graph, joined_operation->id);
    const auto zext_value = defined_value(graph, zext_operation->id);
    const auto low_value = defined_value(graph, low_operation->id);
    const auto high_value = defined_value(graph, high_operation->id);
    ASSERT_TRUE(joined_value);
    ASSERT_TRUE(zext_value);
    ASSERT_TRUE(low_value);
    ASSERT_TRUE(high_value);

    const GlobalDfgValueFlowOrigin source_origin{input.function.key, *source_value, graph.graph_version,
                                                 {{0U, 64U}}};
    const GlobalDfgValueFlowOrigin joined_origin{input.function.key, *joined_value, graph.graph_version,
                                                 {{0U, 64U}}};
    const GlobalDfgValueFlowOrigin zext_high_origin{input.function.key, *zext_value, graph.graph_version,
                                                   {{32U, 64U}}};
    const auto forward = service.forward_value_flow(source_origin);
    const auto backward = service.backward_value_flow(joined_origin);
    const auto zext_backward = service.backward_value_flow(zext_high_origin);
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::subpiece &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}} &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    }));
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::subpiece &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{32U, 64U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}} &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    }));
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::piece &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{32U, 64U}} &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.transitions, [&](const auto& transition) {
        return transition.operation == PcodeOpcode::piece && transition.source &&
               transition.source->id == *high_value &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{32U, 64U}};
    }));
    EXPECT_TRUE(std::ranges::any_of(zext_backward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::int_zext && !transition.source &&
               transition.semantics == GlobalDfgValueFlowSemantics::constant_fill &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.constant_bit_value == false &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{32U, 64U}};
    })) << "INT_ZEXT high bits are a known zero fill, not dependencies on the input's low half.";
    EXPECT_FALSE(std::ranges::any_of(zext_backward.transitions, [&](const auto& transition) {
        return transition.source && transition.source->id == *low_value;
    }));

    report::verify_function_report(
        service, "SubpiecePieceAndZeroExtensionPreserveBitCoordinates",
        "Shows exact low/high extraction and recomposition, then distinguishes INT_ZEXT zero fill from copied input bits.",
        {{input, built.value(), {{"register:0x300:8", "RAX_source"}},
          "uint64_t compose_halves(uint64_t source) {\n"
          "    uint32_t low = (uint32_t)source;\n"
          "    uint32_t high = (uint32_t)(source >> 32);\n"
          "    uint64_t joined = ((uint64_t)high << 32) | low;\n"
          "    uint64_t widened_low = (uint64_t)low;\n"
          "    store64(0x9000, joined);\n"
          "    store64(0x9010, widened_low);\n"
          "    return joined;\n"
          "}"}},
        {"SUBPIECE at byte offset 0 maps input bits [0,32) and offset 4 maps input bits [32,64) to each result's [0,32).",
         "PIECE places the high operand in [32,64) and low operand in [0,32) without changing their contents.",
         "INT_ZEXT preserves low bits and supplies high bits [32,64) as known zero.",
         "Both the source-to-consumer and result-to-origin diagrams preserve these exact intervals."},
        false, {}, {},
        {GlobalDfgSliceOrigin{input.function.key, *source_value, false, graph.graph_version}}, false,
        {source_origin, joined_origin, zext_high_origin});
}

/// Verifies that P-code INSERT preserves the base around a selected lane and places inserted bits exactly.
/// The assertions guard against the former whole-result computed dependency model, which obscured packed updates.
TEST(GlobalDfgBitRangeIntegration, InsertMapsReplacedAndPreservedBitRangesExactly) {
    constexpr std::uint64_t entry = 0x1c800U;
    const auto base_storage = storage("register", 0x100U, 16U);
    const auto lane_storage = storage("register", 0x120U, 4U);
    const auto result_storage = storage("unique", 0x600U, 16U);
    auto input = make_sequence_input(
        "insert_exact_lane_mapping", entry,
        {operation(PcodeOpcode::insert, result_storage,
                   {base_storage, lane_storage, storage("const", 32U, 4U), storage("const", 32U, 4U)}),
         operation(PcodeOpcode::store, std::nullopt,
                   {storage("const", 1U, 8U), storage("const", 0x9100U, 8U), result_storage},
                   memory_space("ram")),
         operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)})});
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    const auto base_value = value_at_storage(graph, base_storage, GlobalDfgValueKind::local_entry);
    const auto lane_value = value_at_storage(graph, lane_storage, GlobalDfgValueKind::local_entry);
    const auto result_value = output_for_storage(graph, result_storage);
    ASSERT_TRUE(base_value);
    ASSERT_TRUE(lane_value);
    ASSERT_TRUE(result_value);

    const GlobalDfgValueFlowOrigin base_origin{input.function.key, *base_value, graph.graph_version,
                                                {{0U, 128U}}};
    const GlobalDfgValueFlowOrigin lane_origin{input.function.key, *lane_value, graph.graph_version,
                                                {{0U, 32U}}};
    const GlobalDfgValueFlowOrigin inserted_origin{input.function.key, *result_value, graph.graph_version,
                                                    {{32U, 64U}}};
    const auto base_forward = service.forward_value_flow(base_origin);
    const auto lane_forward = service.forward_value_flow(lane_origin);
    const auto inserted_backward = service.backward_value_flow(inserted_origin);
    /// Compares one emitted edge with the exact INSERT endpoints and bit-coordinate mapping.
    /// @param transition Range-aware edge returned by either traversal direction.
    /// @param source Expected input value ID, never inferred from display names.
    /// @param destination Expected result value ID.
    /// @param source_bits Half-open input bit interval.
    /// @param destination_bits Half-open output bit interval.
    /// @return True only when the edge is an exact INSERT composition with every expected field.
    const auto is_insert_mapping = [](const auto& transition, GlobalDfgId source, GlobalDfgId destination,
                                      GlobalDfgBitRange source_bits, GlobalDfgBitRange destination_bits) {
        return transition.operation == PcodeOpcode::insert && transition.source &&
               transition.source->id == source && transition.destination.id == destination &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{source_bits} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{destination_bits} &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    };
    EXPECT_TRUE(std::ranges::any_of(lane_forward.transitions, [&](const auto& transition) {
        return is_insert_mapping(transition, *lane_value, *result_value, {0U, 32U}, {32U, 64U});
    }));
    EXPECT_TRUE(std::ranges::any_of(inserted_backward.transitions, [&](const auto& transition) {
        return is_insert_mapping(transition, *lane_value, *result_value, {0U, 32U}, {32U, 64U});
    }));
    EXPECT_TRUE(std::ranges::any_of(base_forward.transitions, [&](const auto& transition) {
        return is_insert_mapping(transition, *base_value, *result_value, {0U, 32U}, {0U, 32U});
    }));
    EXPECT_TRUE(std::ranges::any_of(base_forward.transitions, [&](const auto& transition) {
        return is_insert_mapping(transition, *base_value, *result_value, {64U, 128U}, {64U, 128U});
    }));
    EXPECT_FALSE(std::ranges::any_of(lane_forward.transitions, [&](const auto& transition) {
        return transition.operation == PcodeOpcode::insert && transition.source &&
               transition.source->id == *lane_value &&
               transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency;
    })) << "A fixed bit-range INSERT is a composition, not arithmetic influence.";

    report::verify_function_report(
        service, "InsertMapsReplacedAndPreservedBitRangesExactly",
        "Maps a four-byte source lane into a 128-bit value while retaining exact identity ranges from the base.",
        {{input, built.value(), {{"register:0x100:16", "XMM0_base"},
                                 {"register:0x120:4", "lane_Da"}},
          "struct Vector4 { float lane_0; float lane_1; float lane_2; float lane_3; };\n"
          "void replace_lane_1(Vector4 *base, float lane) {\n"
          "    Vector4 result = *base;\n"
          "    result.lane_1 = lane;\n"
          "    store_16_bytes(0x9100, result);\n"
          "}"}},
        {"INSERT replaces result bits [32,64) with input bits [0,32).",
         "The base retains exact identity ranges [0,32) and [64,128).",
         "Forward and backward queries agree on the same range mappings; arithmetic influence is not fabricated."},
        false, {}, {}, {GlobalDfgSliceOrigin{input.function.key, *lane_value, false, graph.graph_version}}, false,
        {base_origin, lane_origin, inserted_origin});
}

/// Verifies that range-aware routes keep their bit map while crossing a matched argument and return boundary.
/// The source's low seven bits are masked and shifted to [3,10), returned in RAX, and observed by the caller.
TEST(GlobalDfgBitRangeIntegration, SevenBitFieldRangeTraversesCallReturn) {
    constexpr std::uint64_t caller_entry = 0x1d000U;
    constexpr std::uint64_t callee_entry = 0x1e000U;
    const auto rdi = storage("register", 0x38U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto masked = storage("unique", 0x500U, 8U);
    const auto shifted = storage("unique", 0x508U, 8U);
    const auto observed = storage("unique", 0x510U, 8U);

    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = Address{AddressSpaceId{"ram"}, callee_entry};
    call_flow.has_fallthrough = true;
    std::vector<Instruction> caller_instructions;
    caller_instructions.push_back(one_operation_instruction(
        "bitfield_return_A", "ram", caller_entry, operation(PcodeOpcode::copy, rcx, {rdi})));
    caller_instructions.push_back(one_operation_instruction(
        "bitfield_return_A", "ram", caller_entry + 1U,
        operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry)}), call_flow));
    caller_instructions.push_back(one_operation_instruction(
        "bitfield_return_A", "ram", caller_entry + 2U, operation(PcodeOpcode::copy, observed, {rax})));
    caller_instructions.push_back(one_operation_instruction(
        "bitfield_return_A", "ram", caller_entry + 3U,
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), return_flow()));
    auto caller_input = function_input("bitfield_return_A", "ram", caller_entry,
                                       std::move(caller_instructions));

    std::vector<Instruction> callee_instructions;
    callee_instructions.push_back(one_operation_instruction(
        "bitfield_return_B", "ram", callee_entry,
        operation(PcodeOpcode::int_and, masked, {rcx, storage("const", 0x7fU, 8U)})));
    callee_instructions.push_back(one_operation_instruction(
        "bitfield_return_B", "ram", callee_entry + 1U,
        operation(PcodeOpcode::int_left, shifted, {masked, storage("const", 3U, 8U)})));
    callee_instructions.push_back(one_operation_instruction(
        "bitfield_return_B", "ram", callee_entry + 2U, operation(PcodeOpcode::copy, rax, {shifted})));
    callee_instructions.push_back(one_operation_instruction(
        "bitfield_return_B", "ram", callee_entry + 3U,
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), return_flow()));
    auto callee_input = function_input("bitfield_return_B", "ram", callee_entry,
                                       std::move(callee_instructions));

    GlobalDataFlowService service;
    // Install the target body before the caller so the interprocedural edge is a concrete, revisioned relation.
    const auto callee_graph = service.build_function(callee_input);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [&](const auto& boundary) {
        return boundary.direct_target == callee_entry;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    const auto callee_entry_value = value_at_storage(**callee_graph, rcx, GlobalDfgValueKind::local_entry);
    const auto callee_masked_value = output_for_storage(**callee_graph, masked);
    const auto callee_shifted_value = output_for_storage(**callee_graph, shifted);
    const auto callee_return_value = output_for_storage(**callee_graph, rax);
    const auto caller_call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax && value.call_site == call->id;
    });
    const auto caller_argument_value = output_for_storage(**caller_graph, rcx);
    const auto caller_observed_value = output_for_storage(**caller_graph, observed);
    ASSERT_TRUE(callee_entry_value);
    ASSERT_TRUE(callee_masked_value);
    ASSERT_TRUE(callee_shifted_value);
    ASSERT_TRUE(callee_return_value);
    ASSERT_NE(caller_call_effect, (*caller_graph)->values.end());
    ASSERT_TRUE(caller_argument_value);
    ASSERT_TRUE(caller_observed_value);

    const GlobalDfgValueFlowOrigin source_origin{caller_input.function.key, *caller_argument_value,
                                                 (*caller_graph)->graph_version, {{0U, 7U}}};
    const GlobalDfgValueFlowOrigin return_origin{caller_input.function.key, caller_call_effect->id,
                                                 (*caller_graph)->graph_version, {{3U, 10U}}};
    const auto forward = service.forward_value_flow(source_origin);
    const auto backward = service.backward_value_flow(return_origin);
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_TRUE(backward.incomplete);
    EXPECT_EQ(backward.incomplete_reason, "no_caller_for_implicit_entry")
        << "The route should reach the explicit caller-side RDI input frontier after crossing the call return.";
    EXPECT_TRUE(contains_value_flow_transition(
        forward, PcodeOpcode::int_and, *callee_entry_value, *callee_masked_value,
        {0U, 7U}, {0U, 7U}, GlobalDfgValueFlowSemantics::exact_identity,
        GlobalDfgValueFlowPrecision::exact_mapping));
    EXPECT_TRUE(contains_value_flow_transition(
        forward, PcodeOpcode::int_left, *callee_masked_value, *callee_shifted_value,
        {0U, 7U}, {3U, 10U}, GlobalDfgValueFlowSemantics::extraction_or_composition,
        GlobalDfgValueFlowPrecision::exact_mapping));
    EXPECT_TRUE(contains_value_flow_transition(
        forward, PcodeOpcode::copy, *callee_shifted_value, *callee_return_value,
        {3U, 10U}, {3U, 10U}, GlobalDfgValueFlowSemantics::exact_identity,
        GlobalDfgValueFlowPrecision::exact_mapping));
    const GlobalDfgNodeRef call_witness{caller_input.function.key, (*caller_graph)->graph_version,
                                        call->operation, true};
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [&](const auto& transition) {
        return transition.source && transition.source->function == caller_input.function.key &&
               transition.source->id == *caller_argument_value &&
               transition.destination.function == callee_input.function.key &&
               transition.destination.id == *callee_entry_value &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 7U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 7U}} &&
               std::ranges::find(transition.call_chain, call->id) != transition.call_chain.end() &&
               std::ranges::find(transition.witnesses, call_witness) != transition.witnesses.end();
    })) << "The argument value must cross into the callee with the call-site provenance intact.";
    std::string transition_diagnostics;
    for (const auto& transition : forward.transitions) {
        transition_diagnostics += "\n  ";
        transition_diagnostics += transition.source
                                      ? transition.source->function.entity.value() + "/" +
                                            std::to_string(transition.source->id)
                                      : std::string{"<frontier>"};
        transition_diagnostics += " -> " + transition.destination.function.entity.value() + "/" +
                                 std::to_string(transition.destination.id) + " ranges " +
                                 (transition.source_ranges.empty() ? "[]" :
                                      std::format("[{}, {})", transition.source_ranges.front().begin_bit,
                                                  transition.source_ranges.front().end_bit)) + " -> " +
                                 (transition.destination_ranges.empty() ? "[]" :
                                      std::format("[{}, {})", transition.destination_ranges.front().begin_bit,
                                                  transition.destination_ranges.front().end_bit)) + " witnesses=" +
                                 std::to_string(transition.witnesses.size()) + " calls=" +
                                 std::to_string(transition.call_chain.size());
    }
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [&](const auto& transition) {
        return transition.source && transition.source->function == callee_input.function.key &&
               transition.source->id == *callee_return_value &&
               transition.destination.function == caller_input.function.key &&
               transition.destination.id == caller_call_effect->id &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{3U, 10U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{3U, 10U}} &&
               !transition.call_chain.empty();
    })) << "A resolved callee return must preserve the selected RAX bits across the call boundary."
        << transition_diagnostics;
    EXPECT_TRUE(contains_value_flow_transition(
        forward, PcodeOpcode::copy, caller_call_effect->id, *caller_observed_value,
        {3U, 10U}, {3U, 10U}, GlobalDfgValueFlowSemantics::exact_identity,
        GlobalDfgValueFlowPrecision::exact_mapping));
    EXPECT_TRUE(std::ranges::any_of(backward.transitions, [&](const auto& transition) {
        return transition.source && transition.source->function == callee_input.function.key &&
               transition.source->id == *callee_return_value &&
               transition.destination.id == caller_call_effect->id &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{3U, 10U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{3U, 10U}};
    })) << "Backward flow must cross the same exact return mapping rather than stopping at caller RAX.";

    report::verify_function_report(
        service, "SevenBitFieldRangeTraversesCallReturn",
        "Carries an unaligned seven-bit field from RCX through a masked shift, returns it in RAX, and observes it in the caller.",
        {{callee_input, *callee_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          "uint64_t bitfield_return_B(uint64_t value) {\n"
          "    return (value & 0x7fu) << 3;\n"
          "}"},
         {caller_input, *caller_graph, {{"register:0x38:8", "RDI"}, {"register:0x8:8", "RCX"},
                                        {"register:0x0:8", "RAX"}},
          "void bitfield_return_A(uint64_t value) {\n"
          "    RCX = RDI;\n"
          "    uint64_t field = bitfield_return_B(value);\n"
          "    consume(field);\n"
          "}"}},
        {"The callee transports only input bits [0,7) and places them in return bits [3,10).",
         "The RAX call effect must preserve that same selected interval with a matched call-site provenance route.",
         "Forward and backward diagrams must cross the same callee return boundary and continue to the caller use."},
        false, {}, {}, {}, false,
        {source_origin, return_origin});
}

/// Verifies that a constant XOR mask is exposed as exact inversion only on its one-bits.
/// The unchanged ranges must remain identity flows, and no changed bit may be called a copied value.
TEST(GlobalDfgBitRangeIntegration, XorMaskInvertsOnlySelectedBitRanges) {
    constexpr std::uint64_t entry = 0x1f000U;
    const auto input_storage = storage("register", 0x80U, 1U);
    const auto toggled_storage = storage("unique", 0x520U, 1U);
    auto input = make_sequence_input(
        "xor_mask_ranges", entry,
        {operation(PcodeOpcode::int_xor, toggled_storage,
                   {input_storage, storage("const", 0x3cU, 1U)}),
         operation(PcodeOpcode::store, std::nullopt,
                   {storage("const", 1U), storage("const", 0x9000U), toggled_storage}, memory_space("ram")),
         operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)})});
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    const auto input_value = value_at_storage(graph, input_storage, GlobalDfgValueKind::local_entry);
    const auto toggled_value = output_for_storage(graph, toggled_storage);
    ASSERT_TRUE(input_value);
    ASSERT_TRUE(toggled_value);
    const auto xor_operation = std::ranges::find_if(graph.operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::int_xor;
    });
    ASSERT_NE(xor_operation, graph.operations.end());

    const GlobalDfgValueFlowOrigin input_origin{input.function.key, *input_value, graph.graph_version,
                                                {{0U, 8U}}};
    const GlobalDfgValueFlowOrigin toggled_origin{input.function.key, *toggled_value, graph.graph_version,
                                                  {{2U, 6U}}};
    const auto forward = service.forward_value_flow(input_origin);
    const auto backward = service.backward_value_flow(toggled_origin);
    /// @param result Traversal whose canonical XOR transition is checked.
    /// @param range Exact source and destination interval expected for this run.
    /// @param semantics Inversion for mask one-bits or identity for mask zero-bits.
    /// @return True only for the exact transition from the original input to the XOR output.
    const auto matching_xor = [&](const auto& result, GlobalDfgBitRange range,
                                  GlobalDfgValueFlowSemantics semantics) {
        return std::ranges::any_of(result.transitions, [&](const auto& transition) {
            return transition.operation == PcodeOpcode::int_xor && transition.source &&
                   transition.source->id == *input_value && transition.destination.id == *toggled_value &&
                   transition.source_ranges == std::vector<GlobalDfgBitRange>{range} &&
                   transition.destination_ranges == std::vector<GlobalDfgBitRange>{range} &&
                   transition.semantics == semantics &&
                   transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
        });
    };
    EXPECT_TRUE(matching_xor(forward, {0U, 2U}, GlobalDfgValueFlowSemantics::exact_identity));
    EXPECT_TRUE(matching_xor(forward, {2U, 6U}, GlobalDfgValueFlowSemantics::inversion));
    EXPECT_TRUE(matching_xor(forward, {6U, 8U}, GlobalDfgValueFlowSemantics::exact_identity));
    EXPECT_TRUE(matching_xor(backward, {2U, 6U}, GlobalDfgValueFlowSemantics::inversion));
    EXPECT_TRUE(std::ranges::none_of(forward.transitions, [&](const auto& transition) {
        return transition.operation == PcodeOpcode::int_xor &&
               transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency;
    })) << "A constant XOR one-bit toggles its source bit; it is inversion, never an identity or generic copy.";

    report::verify_function_report(
        service, "XorMaskBitRangeSemantics",
        "Separates unchanged byte bits from the four bits toggled by a constant XOR mask.",
        {{input, *built, {{"register:0x80:1", "input_byte"}},
          "uint8_t toggle_middle_bits(uint8_t input) {\n"
          "    uint8_t result = input ^ 0x3cu;\n"
          "    store8(0x9000, result);\n"
          "    return result;\n"
          "}"}},
        {"Mask 0x3c sets bits [2,6), so those bits are inverted.",
         "Bits [0,2) and [6,8) are unchanged identity mappings.",
         "The canonical INT_XOR operation remains available as each transition's witness."},
        false, {}, {},
        {GlobalDfgSliceOrigin{input.function.key, *input_value, false, graph.graph_version}}, false,
        {input_origin, toggled_origin});
}

/// Verifies that P-code INT_NEGATE is an exact bitwise inversion, distinct from arithmetic INT_2COMP.
/// The two-way assertions prevent clients from receiving an inexact arithmetic-dependency edge for a bitwise NOT.
TEST(GlobalDfgBitRangeIntegration, BitwiseNegateHasExactInversionFlow) {
    constexpr std::uint64_t entry = 0x1f100U;
    const auto input_storage = storage("register", 0xa0U, 2U);
    const auto inverted_storage = storage("unique", 0x540U, 2U);
    const auto twos_complement_storage = storage("unique", 0x548U, 2U);
    auto input = make_sequence_input(
        "bitwise_negate_range", entry,
        {operation(PcodeOpcode::int_negate, inverted_storage, {input_storage}),
         operation(PcodeOpcode::int_two_comp, twos_complement_storage, {input_storage}),
         operation(PcodeOpcode::store, std::nullopt,
                   {storage("const", 1U), storage("const", 0x9020U), inverted_storage}, memory_space("ram")),
         operation(PcodeOpcode::store, std::nullopt,
                   {storage("const", 1U), storage("const", 0x9022U), twos_complement_storage}, memory_space("ram")),
         operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)})});
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    const auto source_value = value_at_storage(graph, input_storage, GlobalDfgValueKind::local_entry);
    const auto result_value = output_for_storage(graph, inverted_storage);
    const auto twos_complement_value = output_for_storage(graph, twos_complement_storage);
    ASSERT_TRUE(source_value);
    ASSERT_TRUE(result_value);
    ASSERT_TRUE(twos_complement_value);

    const GlobalDfgValueFlowOrigin source{input.function.key, *source_value, graph.graph_version, {{3U, 10U}}};
    const GlobalDfgValueFlowOrigin result{input.function.key, *result_value, graph.graph_version, {{3U, 10U}}};
    const GlobalDfgValueFlowOrigin twos_complement{input.function.key, *twos_complement_value,
                                                   graph.graph_version, {{3U, 10U}}};
    const auto forward = service.forward_value_flow(source);
    const auto backward = service.backward_value_flow(result);
    const auto arithmetic_backward = service.backward_value_flow(twos_complement);
    const auto semantics = GlobalDfgValueFlowSemantics::inversion;
    const auto precision = GlobalDfgValueFlowPrecision::exact_mapping;
    EXPECT_TRUE(contains_value_flow_transition(forward, PcodeOpcode::int_negate, *source_value, *result_value,
                                               {3U, 10U}, {3U, 10U}, semantics, precision));
    EXPECT_TRUE(contains_value_flow_transition(backward, PcodeOpcode::int_negate, *source_value, *result_value,
                                               {3U, 10U}, {3U, 10U}, semantics, precision));
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_EQ(backward.incomplete_reason, "no_caller_for_implicit_entry");
    EXPECT_TRUE(contains_value_flow_transition(forward, PcodeOpcode::int_two_comp, *source_value,
                                               *twos_complement_value, {3U, 10U}, {3U, 16U},
                                               GlobalDfgValueFlowSemantics::computed_dependency,
                                               GlobalDfgValueFlowPrecision::conservative_support));
    EXPECT_TRUE(contains_value_flow_transition(arithmetic_backward, PcodeOpcode::int_two_comp, *source_value,
                                               *twos_complement_value, {0U, 10U}, {3U, 10U},
                                               GlobalDfgValueFlowSemantics::computed_dependency,
                                               GlobalDfgValueFlowPrecision::conservative_support));
    EXPECT_TRUE(std::ranges::none_of(forward.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::int_negate &&
               transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency;
    })) << "INT_NEGATE changes each selected bit independently and has no carry dependency.";

    report::verify_function_report(
        service, "BitwiseNegateHasExactInversionFlow",
        "Distinguishes P-code bitwise inversion from arithmetic two's-complement negation.",
        {{input, *built, {{"register:0xa0:2", "source_word"}},
          "uint16_t invert_selected_bits(uint16_t source) {\n"
          "    uint16_t result = (uint16_t)~source;\n"
          "    uint16_t arithmetic_negation = (uint16_t)(0u - source);\n"
          "    store16(0x9020, result);\n"
          "    store16(0x9022, arithmetic_negation);\n"
          "    return result;\n"
          "}"}},
        {"P-code INT_NEGATE maps each source bit to the same destination bit with inversion semantics.",
         "The selected unaligned range [3,10) is exact in both forward and backward queries.",
         "INT_2COMP remains computed carry support: an output bit depends on the input prefix through that bit.",
         "The route must not be reduced to a copy or confused with INT_NEGATE."},
        false, {}, {}, {}, false, {source, result, twos_complement});
}

} // namespace recode::services::global_dfg::tests
