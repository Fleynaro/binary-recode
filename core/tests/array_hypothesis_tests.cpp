// Module purpose: This translation unit verifies durable affine array-field candidates preserve exact access shape
// and uncertainty at an ordinary C++ consumer boundary. The synthetic graph uses one complete ABI pointer slot, so
// positive cases exercise endpoint and function-entry producers while negative cases keep constants and zero terms out.

#include <gtest/gtest.h>

import std;
import recode.core;

namespace recode::core::tests {
namespace {

/// Builds one exact complete pointer endpoint and a graph with a bounded affine address expression.
/// @param strides Signed byte coefficients applied to independent index values.
/// @param displacement Nonnegative base offset used before the index terms.
/// @param access_width Exact byte width of the final LOAD.
/// @param constant_index Whether the first index is a known constant that should fold into the base offset.
/// @param opaque_index_definition Whether the first index is an unsupported width-changing SSA extension.
/// @return Valid graph rows for endpoint inference or the first deterministic graph-binding diagnostic.
Result<std::pair<AbiCallEndpointBindingHypothesisPayload, FunctionDataFlowGraphPayload>>
make_array_endpoint_fixture(std::vector<std::int64_t> strides, std::uint64_t displacement,
                            std::uint32_t access_width, bool constant_index = false,
                            bool opaque_index_definition = false) {
    constexpr std::string_view profile_id{"array-fixture.v1"};
    constexpr std::uint32_t pointer_width{8U};
    constexpr std::uint32_t root_id{1U};
    FunctionDataFlowGraphPayload graph;
    graph.export_fingerprint = std::string(64U, 'c');
    graph.abi_register_inputs.body_instructions_complete = true;
    graph.abi_register_inputs.register_address_spaces.push_back("register");
    AbiCallingConventionProfile profile;
    profile.id = std::string{profile_id};
    profile.compiler_spec_id = "array-fixture";
    profile.stack_argument_alignment = 16U;
    profile.argument_register_slots.push_back(
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, StorageLocation{"register", 8U, pointer_width}});
    graph.abi_register_inputs.convention_profiles.push_back(profile);
    graph.abi_register_inputs.register_slot_observations.push_back(AbiRegisterSlotObservation{
        AbiRegisterSlotObservationSite::function_entry_input,
        std::string{profile_id},
        0U,
        AbiValueClass::integer_or_pointer,
        StorageLocation{"register", 8U, pointer_width},
        Address{AddressSpaceId{"ram"}, 0x2000U},
        0U,
        0U,
        StorageLocation{"register", 8U, pointer_width},
        {StorageLocation{"register", 8U, pointer_width}},
        false});
    const Address entry_input_address{AddressSpaceId{"ram"}, 0x2000U};
    const StorageLocation entry_pointer_storage{"register", 8U, pointer_width};
    graph.abi_register_inputs.observations.push_back(AbiRegisterInputObservation{
        entry_input_address, 0U, 0U, entry_pointer_storage, {entry_pointer_storage}, false});
    graph.raw_low_pcode.push_back(RawLowPcodeOperationObservation{
        entry_input_address,
        0U,
        PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x800U, pointer_width}, {entry_pointer_storage}}});

    constexpr std::uint32_t base_offset_id{2U};
    constexpr std::uint32_t base_address_id{3U};
    graph.values.push_back(HighPcodeValue{root_id, "register", 8U, pointer_width, std::nullopt, "pointer"});
    graph.values.push_back(
        HighPcodeValue{base_offset_id, "const", displacement, pointer_width, std::nullopt, "baseOffset"});
    graph.values.push_back(HighPcodeValue{base_address_id, "unique", 0x80U, pointer_width, 100U, "baseAddress"});
    graph.operations.push_back(HighPcodeOperation{100U,
                                                  "INT_ADD",
                                                  std::to_underlying(PcodeOpcode::int_add),
                                                  "ram",
                                                  0x2000U,
                                                  base_address_id,
                                                  {root_id, base_offset_id}});

    std::uint32_t next_value_id{10U};
    std::uint64_t next_operation_id{101U};
    std::uint32_t current_address_id{base_address_id};
    for (std::size_t dimension_index = 0U; dimension_index < strides.size(); ++dimension_index) {
        const auto index_id = next_value_id++;
        const auto stride_id = next_value_id++;
        const auto scaled_id = next_value_id++;
        const bool known_index = constant_index && dimension_index == 0U;
        if (known_index) {
            graph.values.push_back(
                HighPcodeValue{index_id, "const", 3U, pointer_width, std::nullopt, "knownIndex"});
        } else if (opaque_index_definition && dimension_index == 0U) {
            const auto narrow_index_id = next_value_id++;
            const auto extension_id = next_operation_id++;
            graph.values.push_back(
                HighPcodeValue{narrow_index_id, "register", 0x100U, pointer_width / 2U, std::nullopt, "narrowIndex"});
            graph.values.push_back(
                HighPcodeValue{index_id, "unique", 0x180U, pointer_width, extension_id, "extendedIndex"});
            graph.operations.push_back(HighPcodeOperation{extension_id,
                                                          "INT_SEXT",
                                                          std::to_underlying(PcodeOpcode::int_sext),
                                                          "ram",
                                                          0x2000U + dimension_index * 3U,
                                                          index_id,
                                                          {narrow_index_id}});
        } else {
            graph.values.push_back(HighPcodeValue{index_id, "register", 0x100U + dimension_index * 8U, pointer_width,
                                                  std::nullopt, "index"});
        }
        graph.values.push_back(HighPcodeValue{stride_id, "const", static_cast<std::uint64_t>(strides[dimension_index]),
                                             pointer_width, std::nullopt, "indexStride"});
        const auto multiply_id = next_operation_id++;
        graph.values.push_back(
            HighPcodeValue{scaled_id, "unique", 0x200U + dimension_index * 8U, pointer_width, multiply_id, "scaled"});
        graph.operations.push_back(HighPcodeOperation{multiply_id,
                                                      "INT_MULT",
                                                      std::to_underlying(PcodeOpcode::int_mult),
                                                      "ram",
                                                      0x2001U + dimension_index * 2U,
                                                      scaled_id,
                                                      {index_id, stride_id}});
        const auto added_id = next_value_id++;
        const auto add_id = next_operation_id++;
        graph.values.push_back(
            HighPcodeValue{added_id, "unique", 0x300U + dimension_index * 8U, pointer_width, add_id, "address"});
        graph.operations.push_back(HighPcodeOperation{add_id,
                                                      "INT_ADD",
                                                      std::to_underlying(PcodeOpcode::int_add),
                                                      "ram",
                                                      0x2002U + dimension_index * 2U,
                                                      added_id,
                                                      {current_address_id, scaled_id}});
        current_address_id = added_id;
    }

    const auto selector_id = next_value_id++;
    const auto loaded_id = next_value_id++;
    const auto load_id = next_operation_id++;
    graph.values.push_back(HighPcodeValue{selector_id, "const", 0U, 4U, std::nullopt, "spaceSelector"});
    graph.values.push_back(HighPcodeValue{loaded_id, "unique", 0x400U, access_width, load_id, "loaded"});
    graph.operations.push_back(HighPcodeOperation{load_id,
                                                  "LOAD",
                                                  std::to_underlying(PcodeOpcode::load),
                                                  "ram",
                                                  0x2100U,
                                                  loaded_id,
                                                  {selector_id, current_address_id},
                                                  std::nullopt,
                                                  {},
                                                  {},
                                                  AddressSpaceId{"ram"}});
    if (const auto derived = derive_abi_high_value_candidates(graph); !derived)
        return std::unexpected(derived.error());
    const auto root_candidate = std::ranges::find(graph.abi_high_value_candidates, root_id,
                                                   &AbiHighValueCandidate::high_value_id);
    if (root_candidate == graph.abi_high_value_candidates.end() ||
        root_candidate->matched_storage_pieces != (std::vector<StorageLocation>{{"register", 8U, pointer_width}}))
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "The array fixture failed to bind the complete pointer slot"));

    AbiCallEndpointBindingCandidate endpoint_candidate;
    endpoint_candidate.callee_high_value_candidate_index =
        static_cast<std::uint32_t>(std::distance(graph.abi_high_value_candidates.begin(), root_candidate));
    endpoint_candidate.profile_id = std::string{profile_id};
    endpoint_candidate.ordinal = 0U;
    endpoint_candidate.value_class = AbiValueClass::integer_or_pointer;
    endpoint_candidate.callee_operation_id = root_candidate->high_operation_id;
    endpoint_candidate.callee_input_ordinal = root_candidate->input_ordinal;
    endpoint_candidate.callee_value_id = root_candidate->high_value_id;
    endpoint_candidate.matched_storage_pieces = root_candidate->matched_storage_pieces;
    const AbiCallEndpointBindingHypothesisPayload endpoint{HypothesisId{"call-target:array-fixture"},
                                                           HypothesisId{"caller-body:array-fixture"},
                                                           HypothesisId{"caller-dfg:array-fixture"},
                                                           HypothesisId{"callee-body:array-fixture"},
                                                           HypothesisId{"callee-dfg:array-fixture"},
                                                           endpoint_candidate,
                                                           std::string{abi_call_endpoint_rule_version}};
    return std::pair{endpoint, graph};
}

} // namespace

/// Verifies canonical serialization retains signed strides and unknown dimensions without asserting element type.
TEST(ArrayFieldHypothesis, PreservesCanonicalStridesAndUnknownExtents) {
    const ArrayFieldHypothesisPayload payload{SubjectRef{"type-root:array-candidate"},
                                              0x40U,
                                              8U,
                                              16U,
                                              {{4, std::nullopt}, {16, std::nullopt}},
                                              ConditionContextRef{"abi-call-endpoint-pointee.v1:endpoint"}};
    const auto encoded = encode_array_field_hypothesis_payload(payload);
    ASSERT_TRUE(encoded);
    const auto decoded = decode_array_field_hypothesis_payload(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    ASSERT_EQ(decoded->dimensions.size(), 2U);
    EXPECT_EQ(decoded->dimensions[0U].stride_bytes, 16);
    EXPECT_FALSE(decoded->dimensions[0U].extent);
    EXPECT_EQ(decoded->dimensions[1U].stride_bytes, 4);
    EXPECT_FALSE(decoded->dimensions[1U].extent);
    EXPECT_EQ(decoded->access_width_bytes, 16U);
    EXPECT_EQ(decoded->byte_offset, 0x40U);

    const auto record = create_array_field_hypothesis_record(*decoded, ScopeRef{"resource:array-fixture"});
    ASSERT_TRUE(record);
    EXPECT_TRUE(record->identity.kind == array_field_hypothesis_kind);
    EXPECT_TRUE(validate_array_field_hypothesis_record(*record));
    auto forged = *record;
    forged.identity.subject = SubjectRef{"type-root:other-array"};
    EXPECT_FALSE(validate_array_field_hypothesis_record(forged));
}

/// Verifies unit, scaled, and multi-index observations retain exact widths, unknown extents, and revalidatable recipes.
TEST(AbiCallEndpointArrayField, DerivesSingleAndMultipleIndexCandidates) {
    const ScopeRef scope{"resource:array-fixture"};
    const HypothesisId endpoint_id{"abi-endpoint:array-fixture"};
    const auto fixture = make_array_endpoint_fixture({4}, 0x20U, 4U);
    ASSERT_TRUE(fixture);
    const auto inference =
        derive_abi_call_endpoint_array_fields(endpoint_id, fixture->first, fixture->second, scope, 8U);
    ASSERT_TRUE(inference);
    ASSERT_EQ(inference->candidates.size(), 1U);
    const auto& candidate = inference->candidates.front();
    const auto payload = decode_array_field_hypothesis_payload(candidate.hypothesis.identity.payload_key);
    ASSERT_TRUE(payload) << (payload ? "" : payload.error().message);
    EXPECT_EQ(payload->byte_offset, 0x20U);
    EXPECT_EQ(payload->access_width_bytes, 4U);
    ASSERT_EQ(payload->dimensions.size(), 1U);
    EXPECT_EQ(payload->dimensions.front().stride_bytes, 4);
    EXPECT_FALSE(payload->dimensions.front().extent);
    ASSERT_EQ(candidate.derivations.size(), 1U);
    EXPECT_TRUE(validate_abi_call_endpoint_array_field_derivation_against_graph(
        candidate.hypothesis, candidate.derivations.front(), endpoint_id, fixture->first, fixture->second, scope));
    EXPECT_TRUE(validate_abi_call_endpoint_array_field_hypothesis_against_graph(
        candidate.hypothesis, endpoint_id, fixture->first, fixture->second, scope));

    // A unit stride is a real byte-index dimension and must not collapse into a fixed-offset observation.
    const auto unit_stride = make_array_endpoint_fixture({1}, 0x20U, 1U);
    ASSERT_TRUE(unit_stride);
    const auto unit_result =
        derive_abi_call_endpoint_array_fields(endpoint_id, unit_stride->first, unit_stride->second, scope, 8U);
    ASSERT_TRUE(unit_result);
    ASSERT_EQ(unit_result->candidates.size(), 1U);
    const auto unit_payload =
        decode_array_field_hypothesis_payload(unit_result->candidates.front().hypothesis.identity.payload_key);
    ASSERT_TRUE(unit_payload);
    ASSERT_EQ(unit_payload->dimensions.size(), 1U);
    EXPECT_EQ(unit_payload->dimensions.front().stride_bytes, 1);

    // A width-changing index remains an opaque SSA atom, while its exact outer scale still establishes a candidate.
    const auto opaque_index = make_array_endpoint_fixture({4}, 0x20U, 4U, false, true);
    ASSERT_TRUE(opaque_index);
    const auto opaque_result =
        derive_abi_call_endpoint_array_fields(endpoint_id, opaque_index->first, opaque_index->second, scope, 8U);
    ASSERT_TRUE(opaque_result);
    ASSERT_EQ(opaque_result->candidates.size(), 1U);
    const auto opaque_payload =
        decode_array_field_hypothesis_payload(opaque_result->candidates.front().hypothesis.identity.payload_key);
    ASSERT_TRUE(opaque_payload);
    ASSERT_EQ(opaque_payload->dimensions.size(), 1U);
    EXPECT_EQ(opaque_payload->dimensions.front().stride_bytes, 4);
    EXPECT_FALSE(opaque_payload->dimensions.front().extent);
    EXPECT_TRUE(validate_abi_call_endpoint_array_field_derivation_against_graph(
        opaque_result->candidates.front().hypothesis, opaque_result->candidates.front().derivations.front(),
        endpoint_id, opaque_index->first, opaque_index->second, scope));

    // Rederivation rejects a payload width that differs from the exact endpoint pointer value width.
    auto forged_payload = *payload;
    forged_payload.pointer_width_bytes = 4U;
    const auto forged_record = create_array_field_hypothesis_record(forged_payload, scope);
    ASSERT_TRUE(forged_record);
    EXPECT_FALSE(validate_abi_call_endpoint_array_field_hypothesis_against_graph(
        *forged_record, endpoint_id, fixture->first, fixture->second, scope));

    const auto multiple = make_array_endpoint_fixture({4, 16}, 0x40U, 16U);
    ASSERT_TRUE(multiple);
    const auto multi = derive_abi_call_endpoint_array_fields(endpoint_id, multiple->first, multiple->second, scope, 8U);
    ASSERT_TRUE(multi);
    ASSERT_EQ(multi->candidates.size(), 1U);
    const auto multi_payload =
        decode_array_field_hypothesis_payload(multi->candidates.front().hypothesis.identity.payload_key);
    ASSERT_TRUE(multi_payload) << (multi_payload ? "" : multi_payload.error().message);
    ASSERT_EQ(multi_payload->dimensions.size(), 2U);
    EXPECT_EQ(multi_payload->dimensions[0U].stride_bytes, 16);
    EXPECT_EQ(multi_payload->dimensions[1U].stride_bytes, 4);
    EXPECT_EQ(multi_payload->access_width_bytes, 16U);
}

/// Verifies folded constants disappear as index dimensions and negative byte strides stay explicit.
TEST(AbiCallEndpointArrayField, FoldsKnownAndZeroIndexesAndRetainsNegativeStride) {
    const ScopeRef scope{"resource:array-fixture"};
    const HypothesisId endpoint_id{"abi-endpoint:array-variants"};
    const auto zero = make_array_endpoint_fixture({0}, 0x20U, 4U);
    ASSERT_TRUE(zero);
    const auto zero_result = derive_abi_call_endpoint_array_fields(endpoint_id, zero->first, zero->second, scope, 8U);
    ASSERT_TRUE(zero_result);
    EXPECT_TRUE(zero_result->candidates.empty());

    const auto constant = make_array_endpoint_fixture({4}, 0x20U, 4U, true);
    ASSERT_TRUE(constant);
    const auto constant_result =
        derive_abi_call_endpoint_array_fields(endpoint_id, constant->first, constant->second, scope, 8U);
    ASSERT_TRUE(constant_result);
    EXPECT_TRUE(constant_result->candidates.empty());

    const auto negative = make_array_endpoint_fixture({-4}, 0x20U, 4U);
    ASSERT_TRUE(negative);
    const auto negative_result =
        derive_abi_call_endpoint_array_fields(endpoint_id, negative->first, negative->second, scope, 8U);
    ASSERT_TRUE(negative_result);
    ASSERT_EQ(negative_result->candidates.size(), 1U);
    const auto negative_payload =
        decode_array_field_hypothesis_payload(negative_result->candidates.front().hypothesis.identity.payload_key);
    ASSERT_TRUE(negative_payload) << (negative_payload ? "" : negative_payload.error().message);
    ASSERT_EQ(negative_payload->dimensions.size(), 1U);
    EXPECT_EQ(negative_payload->dimensions.front().stride_bytes, -4);
    EXPECT_FALSE(negative_payload->dimensions.front().extent);
}

/// Verifies an uncalled entry pointer supports an indexed-member candidate only in its exact entry CFG block.
TEST(FunctionEntryArrayField, DerivesAndRevalidatesAnExactEntrySlotCandidate) {
    const ScopeRef scope{"resource:entry-array-fixture"};
    const HypothesisId body_id{"function-body:entry-array-fixture"};
    const HypothesisId data_flow_id{"function-dfg:entry-array-fixture"};
    const auto endpoint_fixture = make_array_endpoint_fixture({4}, 0x20U, 4U);
    ASSERT_TRUE(endpoint_fixture);
    auto graph = endpoint_fixture->second;
    for (auto& operation : graph.operations)
        operation.parent_block = 1U;

    HighControlFlowGraphPayload cfg{graph.export_fingerprint, {{1U, "ram", 0x2000U}}, {}};
    const auto cfg_bytes = encode_high_control_flow_graph_payload(cfg);
    ASSERT_TRUE(cfg_bytes) << (cfg_bytes ? "" : cfg_bytes.error().message);
    const auto cfg_digest = graph_payload_sha256(*cfg_bytes);
    ASSERT_TRUE(cfg_digest) << (cfg_digest ? "" : cfg_digest.error().message);
    graph.high_cfg_digest = *cfg_digest;
    const FunctionBodyHypothesisPayload body{Address{AddressSpaceId{"ram"}, 0x2000U},
                                             {{0x2000U, 0x2200U}},
                                             {0x2000U},
                                             {{0x2000U, {0x90U}}}};

    const auto bundle_validation = validate_high_pcode_graph_bundle(cfg, graph);
    ASSERT_TRUE(bundle_validation) << (bundle_validation ? "" : bundle_validation.error().message);
    const auto inferred = derive_function_entry_array_fields(body_id, body, data_flow_id, cfg, graph, scope, 32U);
    ASSERT_TRUE(inferred) << (inferred ? "" : inferred.error().message);
    ASSERT_TRUE(inferred->evidence_complete);
    ASSERT_FALSE(inferred->budget_exceeded);
    ASSERT_EQ(inferred->candidates.size(), 1U);
    const auto& candidate = inferred->candidates.front();
    const auto payload = decode_array_field_hypothesis_payload(candidate.hypothesis.identity.payload_key);
    ASSERT_TRUE(payload) << (payload ? "" : payload.error().message);
    EXPECT_EQ(payload->byte_offset, 0x20U);
    EXPECT_EQ(payload->pointer_width_bytes, 8U);
    EXPECT_EQ(payload->access_width_bytes, 4U);
    EXPECT_EQ(payload->condition_context, function_entry_array_field_context(body_id, data_flow_id));
    ASSERT_EQ(payload->dimensions.size(), 1U);
    EXPECT_EQ(payload->dimensions.front().stride_bytes, 4);
    EXPECT_FALSE(payload->dimensions.front().extent);
    ASSERT_EQ(candidate.derivations.size(), 1U);
    EXPECT_TRUE(validate_function_entry_array_field_hypothesis_against_graph(
        candidate.hypothesis, body_id, body, data_flow_id, cfg, graph, scope));
    EXPECT_TRUE(validate_function_entry_array_field_derivation_against_graph(
        candidate.hypothesis, candidate.derivations.front(), body_id, body, data_flow_id, cfg, graph, scope));

    // An exact native CBRANCH may justify a later-block candidate, but the Boolean path remains part of its identity.
    auto guarded_graph = graph;
    for (auto& operation : guarded_graph.operations)
        operation.parent_block = 2U;
    const auto index_value = std::ranges::find(guarded_graph.values, std::string{"index"},
                                               &HighPcodeValue::high_variable_name);
    ASSERT_NE(index_value, guarded_graph.values.end());
    HighControlFlowGraphPayload guarded_cfg;
    guarded_cfg.export_fingerprint = guarded_graph.export_fingerprint;
    guarded_cfg.blocks = {{1U, "ram", 0x2000U}, {2U, "ram", 0x2100U}, {3U, "ram", 0x2150U}};
    guarded_cfg.edges = {
        DecompilationHighControlFlowEdge{.source_block = 1U,
                                         .target_block = 2U,
                                         .outgoing_ordinal = 0U,
                                         .incoming_ordinal = 0U,
                                         .condition_state = DecompilationHighControlFlowConditionState::cbranch,
                                         .branch_condition_value = index_value->id,
                                         .native_true_edge = true,
                                         .condition_boolean_flip = false,
                                         .fallthrough_when_true = false},
        DecompilationHighControlFlowEdge{.source_block = 1U,
                                         .target_block = 3U,
                                         .outgoing_ordinal = 1U,
                                         .incoming_ordinal = 0U,
                                         .condition_state = DecompilationHighControlFlowConditionState::cbranch,
                                         .branch_condition_value = index_value->id,
                                         .native_true_edge = false,
                                         .condition_boolean_flip = false,
                                         .fallthrough_when_true = false}};
    const auto guarded_cfg_bytes = encode_high_control_flow_graph_payload(guarded_cfg);
    ASSERT_TRUE(guarded_cfg_bytes) << (guarded_cfg_bytes ? "" : guarded_cfg_bytes.error().message);
    const auto guarded_cfg_digest = graph_payload_sha256(*guarded_cfg_bytes);
    ASSERT_TRUE(guarded_cfg_digest);
    guarded_graph.high_cfg_digest = *guarded_cfg_digest;
    const auto guarded_inference = derive_function_entry_array_fields(body_id, body, data_flow_id, guarded_cfg,
                                                                      guarded_graph, scope, 32U);
    ASSERT_TRUE(guarded_inference) << (guarded_inference ? "" : guarded_inference.error().message);
    ASSERT_EQ(guarded_inference->candidates.size(), 1U);
    const auto guarded_candidate = guarded_inference->candidates.front();
    const auto guarded_payload =
        decode_array_field_hypothesis_payload(guarded_candidate.hypothesis.identity.payload_key);
    ASSERT_TRUE(guarded_payload) << (guarded_payload ? "" : guarded_payload.error().message);
    ASSERT_TRUE(guarded_payload->path_guard);
    const auto* guarded_root = guarded_payload->path_guard->find(guarded_payload->path_guard->root());
    ASSERT_NE(guarded_root, nullptr);
    EXPECT_EQ(guarded_root->kind, ConditionExpressionKind::atom);
    ASSERT_EQ(guarded_candidate.derivations.size(), 1U);
    EXPECT_TRUE(guarded_candidate.derivations.front().recipe_key.starts_with(
        function_entry_array_path_guard_rule_version));
    EXPECT_TRUE(validate_function_entry_array_field_hypothesis_against_graph(
        guarded_candidate.hypothesis, body_id, body, data_flow_id, guarded_cfg, guarded_graph, scope));
    EXPECT_TRUE(validate_function_entry_array_field_derivation_against_graph(
        guarded_candidate.hypothesis, guarded_candidate.derivations.front(), body_id, body, data_flow_id,
        guarded_cfg, guarded_graph, scope));

    // The inverse CFG edge must retain an explicit negation instead of reusing the positive-branch proposition.
    auto inverse_graph = guarded_graph;
    for (auto& operation : inverse_graph.operations)
        operation.parent_block = 3U;
    const auto inverse_inference = derive_function_entry_array_fields(body_id, body, data_flow_id, guarded_cfg,
                                                                      inverse_graph, scope, 32U);
    ASSERT_TRUE(inverse_inference) << (inverse_inference ? "" : inverse_inference.error().message);
    ASSERT_EQ(inverse_inference->candidates.size(), 1U);
    const auto inverse_payload = decode_array_field_hypothesis_payload(
        inverse_inference->candidates.front().hypothesis.identity.payload_key);
    ASSERT_TRUE(inverse_payload);
    ASSERT_TRUE(inverse_payload->path_guard);
    const auto* inverse_root = inverse_payload->path_guard->find(inverse_payload->path_guard->root());
    ASSERT_NE(inverse_root, nullptr);
    EXPECT_EQ(inverse_root->kind, ConditionExpressionKind::negate);

    // Missing branch polarity cannot be converted into an unguarded candidate or a widened path assertion.
    auto unknown_cfg = guarded_cfg;
    unknown_cfg.edges.front().native_true_edge.reset();
    const auto unknown_cfg_bytes = encode_high_control_flow_graph_payload(unknown_cfg);
    ASSERT_TRUE(unknown_cfg_bytes);
    const auto unknown_cfg_digest = graph_payload_sha256(*unknown_cfg_bytes);
    ASSERT_TRUE(unknown_cfg_digest);
    auto unknown_graph = guarded_graph;
    unknown_graph.high_cfg_digest = *unknown_cfg_digest;
    const auto unknown_inference = derive_function_entry_array_fields(body_id, body, data_flow_id, unknown_cfg,
                                                                      unknown_graph, scope, 32U);
    ASSERT_TRUE(unknown_inference) << (unknown_inference ? "" : unknown_inference.error().message);
    EXPECT_TRUE(unknown_inference->candidates.empty());

    // Separate ABI profiles are interpretations, while repeated raw uses of one profile/slot are one logical subject.
    auto alternative_profile_graph = graph;
    auto alternative_profile = alternative_profile_graph.abi_register_inputs.convention_profiles.front();
    alternative_profile.id = "array-fixture-alternative.v1";
    alternative_profile.compiler_spec_id = "array-fixture-alternative";
    alternative_profile_graph.abi_register_inputs.convention_profiles.push_back(alternative_profile);
    std::ranges::sort(alternative_profile_graph.abi_register_inputs.convention_profiles, {},
                      &AbiCallingConventionProfile::id);
    auto alternative_slot = alternative_profile_graph.abi_register_inputs.register_slot_observations.front();
    alternative_slot.profile_id = alternative_profile.id;
    alternative_profile_graph.abi_register_inputs.register_slot_observations.push_back(alternative_slot);
    std::ranges::sort(alternative_profile_graph.abi_register_inputs.register_slot_observations,
                      [](const auto& left, const auto& right) {
                          return std::tie(left.profile_id, left.site, left.instruction_address.space,
                                          left.instruction_address.offset, left.operation_ordinal, left.input_ordinal,
                                          left.ordinal, left.value_class, left.slot_storage.space,
                                          left.slot_storage.offset, left.slot_storage.size) <
                                 std::tie(right.profile_id, right.site, right.instruction_address.space,
                                          right.instruction_address.offset, right.operation_ordinal,
                                          right.input_ordinal, right.ordinal, right.value_class,
                                          right.slot_storage.space, right.slot_storage.offset,
                                          right.slot_storage.size);
                      });
    ASSERT_TRUE(derive_abi_high_value_candidates(alternative_profile_graph));
    const auto alternative_profile_result = derive_function_entry_array_fields(
        body_id, body, data_flow_id, cfg, alternative_profile_graph, scope, 32U);
    ASSERT_TRUE(alternative_profile_result)
        << (alternative_profile_result ? "" : alternative_profile_result.error().message);
    ASSERT_EQ(alternative_profile_result->candidates.size(), 2U);
    EXPECT_NE(alternative_profile_result->candidates[0U].hypothesis.identity.subject,
              alternative_profile_result->candidates[1U].hypothesis.identity.subject);

    // Moving the exact access away from the function-entry block removes its unconditional candidate support.
    auto out_of_entry_graph = graph;
    const auto load = std::ranges::find_if(out_of_entry_graph.operations, [](const auto& operation) {
        return operation.opcode_value == std::to_underlying(PcodeOpcode::load);
    });
    ASSERT_NE(load, out_of_entry_graph.operations.end());
    load->parent_block = 2U;
    HighControlFlowGraphPayload two_block_cfg{out_of_entry_graph.export_fingerprint,
                                               {{1U, "ram", 0x2000U}, {2U, "ram", 0x2100U}},
                                               {}};
    const auto two_block_cfg_bytes = encode_high_control_flow_graph_payload(two_block_cfg);
    ASSERT_TRUE(two_block_cfg_bytes);
    const auto two_block_digest = graph_payload_sha256(*two_block_cfg_bytes);
    ASSERT_TRUE(two_block_digest);
    out_of_entry_graph.high_cfg_digest = *two_block_digest;
    const auto out_of_entry = derive_function_entry_array_fields(body_id, body, data_flow_id, two_block_cfg,
                                                                 out_of_entry_graph, scope, 32U);
    ASSERT_TRUE(out_of_entry) << (out_of_entry ? "" : out_of_entry.error().message);
    EXPECT_TRUE(out_of_entry->candidates.empty());
}

} // namespace recode::core::tests
