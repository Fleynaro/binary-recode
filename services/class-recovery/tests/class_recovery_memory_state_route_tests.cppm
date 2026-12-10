// Module purpose: This integration module isolates current-memory route regressions from the main Class Recovery
// suite. It verifies that guarded calls and callee CFG branches preserve separate STORE/value/context facts at joined
// accesses, and writes paired semantic and raw Global DFG reports for exact memory and invocation routes.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.memory_state_route_tests;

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
import recode.service.class_recovery.bit_mapping;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::class_recovery::memory_state_route_tests {

using namespace recode::core::contracts;
using recode::core::AddressSpaceId;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::schema_v57_snapshot_from_v58;
using recode::services::class_recovery::tests::verify_semantic_reports;
namespace telemetry = recode::observability::telemetry;

TEST(ClassRecoveryMemoryBitMapping, ComposesBigEndianPhysicalScatterIntoLogicalIdentity) {
    const std::vector<SemanticMemoryValueBitMapping> store_to_memory{
        {{0U, 8U}, {24U, 32U}}, {{8U, 16U}, {16U, 24U}}, {{16U, 24U}, {8U, 16U}}, {{24U, 32U}, {0U, 8U}}};
    const std::vector<SemanticBitRangeMapping> load_to_memory{
        {{0U, 8U}, {24U, 32U}}, {{8U, 16U}, {16U, 24U}}, {{16U, 24U}, {8U, 16U}}, {{24U, 32U}, {0U, 8U}}};

    const auto composed = recode::services::class_recovery::compose_memory_value_bit_mappings(
        store_to_memory, load_to_memory, 64U, 32U, 32U);

    ASSERT_TRUE(composed);
    ASSERT_EQ(composed->size(), 1U);
    EXPECT_EQ(composed->front(),
              (recode::services::class_recovery::SemanticValueBitTransferMapping{{0U, 32U}, {0U, 32U}}));
}

TEST(ClassRecoveryMemoryBitMapping, KeepsNonAffineAndIncompleteCompositionsExplicit) {
    const std::vector<SemanticMemoryValueBitMapping> source_permutation{{{0U, 8U}, {8U, 16U}}, {{8U, 16U}, {0U, 8U}}};
    const std::vector<SemanticBitRangeMapping> little_endian_load{{{0U, 8U}, {0U, 8U}}, {{8U, 16U}, {8U, 16U}}};
    const auto non_affine = recode::services::class_recovery::compose_memory_value_bit_mappings(
        source_permutation, little_endian_load, 16U, 16U, 16U);
    ASSERT_TRUE(non_affine);
    ASSERT_EQ(non_affine->size(), 2U);
    EXPECT_EQ((*non_affine)[0],
              (recode::services::class_recovery::SemanticValueBitTransferMapping{{0U, 8U}, {8U, 16U}}));
    EXPECT_EQ((*non_affine)[1],
              (recode::services::class_recovery::SemanticValueBitTransferMapping{{8U, 16U}, {0U, 8U}}));

    const std::vector<SemanticMemoryValueBitMapping> gapped_source{{{0U, 8U}, {0U, 8U}}};
    EXPECT_FALSE(recode::services::class_recovery::compose_memory_value_bit_mappings(gapped_source, little_endian_load,
                                                                                     16U, 16U, 16U));
}

TEST(ClassRecoveryMemoryBitMapping, ComposesSparseStoreFragmentsWithoutInventingTheMissingBits) {
    const std::vector<SemanticMemoryValueBitMapping> surviving_outer_bytes{{{0U, 8U}, {0U, 8U}},
                                                                           {{24U, 32U}, {24U, 32U}}};
    const std::vector<SemanticMemoryValueBitMapping> surviving_middle_word{{{0U, 16U}, {8U, 24U}}};
    const std::vector<SemanticBitRangeMapping> little_endian_load{{{0U, 32U}, {0U, 32U}}};

    const auto outer = recode::services::class_recovery::compose_memory_value_bit_mapping_fragments(
        surviving_outer_bytes, little_endian_load, 32U, 32U, 32U);
    ASSERT_TRUE(outer);
    EXPECT_EQ(*outer, (std::vector<recode::services::class_recovery::SemanticValueBitTransferMapping>{
                          {{0U, 8U}, {0U, 8U}}, {{24U, 32U}, {24U, 32U}}}));

    const auto middle = recode::services::class_recovery::compose_memory_value_bit_mapping_fragments(
        surviving_middle_word, little_endian_load, 16U, 32U, 32U);
    ASSERT_TRUE(middle);
    EXPECT_EQ(*middle,
              (std::vector<recode::services::class_recovery::SemanticValueBitTransferMapping>{{{0U, 16U}, {8U, 24U}}}));

    const std::vector<SemanticMemoryValueBitMapping> overlapping_source{{{0U, 16U}, {0U, 16U}},
                                                                        {{8U, 24U}, {16U, 32U}}};
    EXPECT_FALSE(recode::services::class_recovery::compose_memory_value_bit_mapping_fragments(
        overlapping_source, little_endian_load, 24U, 32U, 32U));
}

/// Keeps original relation-producer provenance groups in compact arenas across concatenation and copy-on-write.
TEST(ProgramSemanticModelRelationSupportStorage, PreservesProducerGroupsAndUnknownLegacyCoverage) {
    SemanticRelationFact source_fact;
    source_fact.kind = SemanticRelationKind::exact_bits;
    source_fact.source_occurrence = 3U;
    source_fact.destination_occurrence = 4U;
    source_fact.source_bits = SemanticBitRange{0U, 32U};
    source_fact.destination_bits = SemanticBitRange{0U, 32U};
    source_fact.support_occurrences = {10U, 11U, 12U};
    source_fact.support_bundles = {{.occurrences = {10U, 12U}, .rule_id = SemanticRelationRuleId::local_exact_transfer,
         .rule_version = 1U, .premise_composition = SemanticPremiseComposition::all_of,
         .premise_occurrences = {3U, 10U}},
        {.occurrences = {11U, 12U}, .rule_id = SemanticRelationRuleId::memory_reaching_definition,
         .rule_version = 1U, .premise_composition = SemanticPremiseComposition::all_of,
         .premise_occurrences = {4U, 11U}}};

    SemanticRelationFactTable source;
    source.push_back(source_fact);
    ASSERT_EQ(source.size(), 1U);
    EXPECT_EQ(source.get(0U).support_occurrences, source_fact.support_occurrences);
    EXPECT_EQ(source.get(0U).support_bundles, source_fact.support_bundles);
    ASSERT_EQ(source.view(0U).support_bundle_rows.size(), 2U);
    EXPECT_TRUE(std::ranges::equal(source.view(0U).support_bundle(0U), std::vector<std::uint32_t>{10U, 12U}));
    EXPECT_TRUE(std::ranges::equal(source.view(0U).support_bundle(1U), std::vector<std::uint32_t>{11U, 12U}));
    EXPECT_EQ(source.view(0U).support_bundle_rule_id(0U), SemanticRelationRuleId::local_exact_transfer);
    EXPECT_EQ(source.view(0U).support_bundle_rule_version(0U), 1U);
    EXPECT_EQ(source.view(0U).support_bundle_premise_composition(0U), SemanticPremiseComposition::all_of);
    EXPECT_TRUE(std::ranges::equal(source.view(0U).support_bundle_premises(0U),
                                   std::vector<std::uint32_t>{3U, 10U}));
    EXPECT_EQ(source.view(0U).support_bundle_rule_id(1U), SemanticRelationRuleId::memory_reaching_definition);
    EXPECT_TRUE(std::ranges::equal(source.view(0U).support_bundle_premises(1U),
                                   std::vector<std::uint32_t>{4U, 11U}));

    const auto source_generation = source;
    SemanticRelationFactTable assembled;
    SemanticRelationFact prefix;
    prefix.kind = SemanticRelationKind::computed_dependency;
    prefix.support_occurrences = {5U};
    assembled.push_back(prefix);
    assembled.append_from(source);
    ASSERT_TRUE(source.empty());
    ASSERT_EQ(assembled.size(), 2U);
    const auto rebased_view = assembled.view(1U);
    EXPECT_TRUE(std::ranges::equal(rebased_view.support_occurrences, source_fact.support_occurrences));
    EXPECT_TRUE(rebased_view.support_bundles_complete);
    ASSERT_EQ(rebased_view.support_bundle_rows.size(), 2U);
    EXPECT_TRUE(std::ranges::equal(rebased_view.support_bundle(0U), std::vector<std::uint32_t>{10U, 12U}));
    EXPECT_TRUE(std::ranges::equal(rebased_view.support_bundle(1U), std::vector<std::uint32_t>{11U, 12U}));
    EXPECT_EQ(rebased_view.support_bundle_rule_id(0U), SemanticRelationRuleId::local_exact_transfer);
    EXPECT_EQ(rebased_view.support_bundle_rule_id(1U), SemanticRelationRuleId::memory_reaching_definition);
    EXPECT_TRUE(std::ranges::equal(rebased_view.support_bundle_premises(0U),
                                   std::vector<std::uint32_t>{3U, 10U}));
    EXPECT_TRUE(std::ranges::equal(rebased_view.support_bundle_premises(1U),
                                   std::vector<std::uint32_t>{4U, 11U}));
    EXPECT_EQ(rebased_view.to_value().support_bundles, source_fact.support_bundles);
    EXPECT_EQ(source_generation.get(0U).support_bundles, source_fact.support_bundles)
        << "The immutable source generation keeps its arena ranges after the assembled table rebases them.";
    EXPECT_THROW(static_cast<void>(rebased_view.support_bundle(2U)), std::out_of_range);

    SemanticRelationFact legacy_fact = source_fact;
    legacy_fact.support_bundles.clear();
    legacy_fact.support_bundles_complete = false;
    SemanticRelationFactTable legacy;
    legacy.push_back(legacy_fact);
    EXPECT_FALSE(legacy.view(0U).support_bundles_complete);
    EXPECT_TRUE(legacy.view(0U).support_bundle_rows.empty());
    EXPECT_EQ(legacy.get(0U).support_occurrences, legacy_fact.support_occurrences)
        << "Legacy support unions remain available without inventing their historical grouping.";
}

/// The compact row and payload arena must round-trip path alternatives, packed mappings, and every call-hop binding.
TEST(ProgramSemanticModelMemoryStateStorage, PreservesNestedAlternativesAndRebasesPayloadRanges) {
    SemanticMemoryStateFact fact;
    fact.owner_group = 3U;
    fact.byte_offset = -0x18;
    fact.access_width_bytes = 2U;
    fact.logical_bits = SemanticBitRange{3U, 11U};
    fact.bit_mappings = {{{0U, 8U}, {3U, 11U}}};
    fact.access_operation_occurrence = 20U;
    fact.context_id = 21U;
    fact.complete = true;
    fact.strength = SemanticEvidenceStrength::must;

    SemanticMemoryStateAlternative alternative;
    alternative.constant_value = 0x5aU;
    alternative.guard = "kind == 2";
    alternative.strength = SemanticEvidenceStrength::may;
    SemanticMemoryStateSourceFragment source;
    source.source_operation_occurrence = 22U;
    source.value_occurrence = 23U;
    source.context_ids = {24U, 25U};
    source.source_bit_mappings = {{{8U, 16U}, {0U, 8U}}};
    alternative.sources.push_back(source);

    SemanticMemoryInvocationRoute route;
    route.call_occurrence = 26U;
    route.guard = "caller-kind == 2";
    route.caller_context_id = 27U;
    route.caller_memory_base = StorageLocation{"register", 0x20U, 8U};
    route.caller_memory_offset = -0x10;
    route.callee_memory_base = StorageLocation{"register", 0x30U, 8U};
    route.callee_memory_offset = -0x8;
    route.argument_relation_indexes = {28U, 29U};
    route.caller_guard_field_bindings.push_back({0U, 1U, true, 30U, 31U, 32U});
    route.binding_complete = true;
    alternative.invocation_routes.push_back(route);
    alternative.invocation_routes_complete = true;
    fact.alternatives.push_back(alternative);

    SemanticMemoryStateFactTable first;
    first.push_back(fact);
    ASSERT_EQ(first.size(), 1U);
    EXPECT_EQ(first.get(0U), fact);
    EXPECT_GT(first.payload_segment().size(), 0U);

    SemanticMemoryStateFactTable second;
    const auto first_generation = first;
    SemanticMemoryStateFact prefix;
    prefix.owner_group = 1U;
    prefix.access_operation_occurrence = 1U;
    second.push_back(prefix);
    second.append_from(first);
    ASSERT_EQ(second.size(), 2U);
    EXPECT_EQ(second.get(0U), prefix);
    EXPECT_EQ(second.get(1U), fact)
        << "Rebasing a decoded batch must preserve exact nested bit ranges and route provenance.";
    auto fact_cursor = second.begin();
    ++fact_cursor;
    const auto alternative_cursor =
        std::ranges::find_if(fact_cursor->alternatives, [](const SemanticMemoryStateAlternative& candidate) {
            return candidate.guard == "kind == 2";
        });
    const auto alternative_end = fact_cursor->alternatives.end();
    ASSERT_NE(alternative_cursor, alternative_end)
        << "Repeated reads through one row cursor must not invalidate nested alternative references.";
    EXPECT_EQ(alternative_cursor->invocation_routes.front().call_occurrence, route.call_occurrence);

    auto replacement = second.get(1U);
    replacement.alternatives.front().invocation_routes.front().guard = "caller-kind != 2";
    second.replace(1U, replacement);
    EXPECT_EQ(second.get(1U), replacement);
    EXPECT_EQ(first_generation.get(0U), fact)
        << "Replacing a copied row must not alter its source generation.";
}

/// Verifies caller disjunctions and route conjunctions survive flat-arena rebasing and owner copy-on-write.
TEST(ProgramSemanticModelContextStorage, PreservesTypedGuardAndCallerRangesAcrossBatchRebase) {
    SemanticGuardPredicate atom;
    atom.left_occurrence = 3U;
    atom.right_occurrence = 4U;
    atom.branch_condition_occurrence = 5U;
    atom.comparison_operation_occurrence = 6U;
    atom.alternative_group = 0x77U;
    atom.controlling_edge = 0x88U;
    atom.strength = SemanticEvidenceStrength::must;
    atom.left_width_bits = 32U;
    atom.right_width_bits = 32U;
    atom.left_operand_mask = 0xffU;

    SemanticContextFact context;
    context.id = 4U;
    context.subject_occurrence = 3U;
    context.predicate = "entity_type == 1 || entity_type == 2";
    context.strength = SemanticEvidenceStrength::may;
    context.alternative_contexts = {1U, 2U};
    context.function_index = 7U;
    context.typed_predicates.push_back(atom);
    context.guard_alternatives.push_back(SemanticGuardAlternative{{atom}, true});
    context.guard_alternatives.push_back(SemanticGuardAlternative{{atom}, false});

    SemanticContextFactTable source;
    source.push_back(context);
    ASSERT_EQ(source.size(), 1U);
    EXPECT_EQ(source.get(0U).predicate, context.predicate);
    ASSERT_EQ(source.get(0U).guard_alternatives.size(), 2U);
    EXPECT_FALSE(source.get(0U).guard_alternatives.back().complete);

    const auto source_generation = source;
    SemanticContextFactTable assembled;
    SemanticContextFact prefix;
    prefix.id = 0U;
    prefix.predicate = "true";
    assembled.push_back(prefix);
    assembled.append_from(source);
    ASSERT_TRUE(source.empty()) << "Resident decode batches transfer ownership after range rebasing.";
    ASSERT_EQ(assembled.size(), 2U);
    const auto rebased = assembled.get(1U);
    EXPECT_EQ(rebased.id, context.id);
    EXPECT_EQ(rebased.subject_occurrence, context.subject_occurrence);
    EXPECT_EQ(rebased.predicate, context.predicate);
    EXPECT_EQ(rebased.alternative_contexts, context.alternative_contexts);
    EXPECT_EQ(rebased.function_index, context.function_index);
    ASSERT_EQ(rebased.typed_predicates.size(), 1U);
    EXPECT_EQ(rebased.typed_predicates.front().left_occurrence, atom.left_occurrence);
    EXPECT_EQ(rebased.typed_predicates.front().alternative_group, atom.alternative_group);
    EXPECT_EQ(rebased.typed_predicates.front().left_operand_mask, atom.left_operand_mask);
    ASSERT_EQ(rebased.guard_alternatives.size(), 2U);
    EXPECT_EQ(rebased.guard_alternatives[0U].predicates.front().controlling_edge, atom.controlling_edge);
    EXPECT_TRUE(rebased.guard_alternatives[0U].complete);
    EXPECT_FALSE(rebased.guard_alternatives[1U].complete);

    const auto flat_view = assembled.view(1U);
    EXPECT_EQ(flat_view.predicate, context.predicate);
    EXPECT_TRUE(std::ranges::equal(flat_view.alternative_contexts, context.alternative_contexts));
    ASSERT_EQ(flat_view.typed_predicates.size(), 1U);
    ASSERT_EQ(flat_view.guard_routes.size(), 2U);
    const auto flat_route = flat_view.guard_alternative(1U);
    ASSERT_EQ(flat_route.predicates.size(), 1U);
    EXPECT_EQ(flat_route.predicates.front().right_occurrence, atom.right_occurrence);
    EXPECT_FALSE(flat_route.complete);

    auto cursor = assembled.begin();
    ++cursor;
    const auto& nested_routes = cursor->guard_alternatives;
    const auto& caller_context_ids = cursor->alternative_contexts;
    const auto& display_guard = cursor->predicate;
    ASSERT_EQ(nested_routes.size(), 2U);
    EXPECT_EQ(nested_routes[1U].predicates.front().right_occurrence, atom.right_occurrence);
    EXPECT_FALSE(nested_routes[1U].complete);
    EXPECT_EQ(caller_context_ids, context.alternative_contexts);
    EXPECT_EQ(display_guard, context.predicate);
    EXPECT_EQ(source_generation.get(0U).guard_alternatives.size(), 2U);

    auto copied = assembled;
    copied.replace_predicate(1U, "entity_type in {1,2}");
    EXPECT_EQ(copied.get(1U).predicate, "entity_type in {1,2}");
    EXPECT_EQ(assembled.get(1U).predicate, context.predicate)
        << "Replacing presentation text in a copied generation must not modify the source.";

    copied.replace_alternative_contexts(1U, std::array<std::uint32_t, 1U>{9U});
    EXPECT_EQ(copied.get(1U).alternative_contexts, (std::vector<std::uint32_t>{9U}));
    EXPECT_EQ(assembled.get(1U).alternative_contexts, context.alternative_contexts);
}

/// Finds a graph operation by opcode for machine-only fixture assertions.
/// @param graph Immutable graph produced from the fixture's Low P-code.
/// @param opcode Required machine operation kind.
/// @return Matching operation pointer, or null when the graph does not contain the operation.
[[nodiscard]] const GlobalDfgOperation* find_graph_operation(const GlobalDfgLocalGraph& graph, PcodeOpcode opcode) {
    const auto found = std::ranges::find_if(graph.operations, [opcode](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == opcode;
    });
    return found == graph.operations.end() ? nullptr : &*found;
}

/// Finds one exact operation definition when several operations share an opcode.
/// @param graph Immutable local graph produced from the fixture's Low P-code input.
/// @param opcode Required machine operation kind.
/// @param output Exact output storage used to select the intended definition.
/// @return Matching operation pointer, or null when the graph has no such definition.
[[nodiscard]] const GlobalDfgOperation* find_graph_operation(const GlobalDfgLocalGraph& graph, PcodeOpcode opcode, const StorageLocation& output) {
    const auto found = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == opcode && operation.low_pcode.output == output;
    });
    return found == graph.operations.end() ? nullptr : &*found;
}

/// Finds a local SSA value by its exact category and byte-range storage identity.
/// @param graph Immutable local graph produced from the fixture's Low P-code input.
/// @param kind Required local value category, such as an operation output.
/// @param storage Exact address space, offset, and byte width to match.
/// @return Matching value pointer, or null when the graph has no such value.
[[nodiscard]] const GlobalDfgValue* find_graph_value(const GlobalDfgLocalGraph& graph, GlobalDfgValueKind kind, const StorageLocation& storage) {
    const auto found = std::ranges::find_if(
        graph.values, [&](const GlobalDfgValue& value) {
        return value.kind == kind && value.storage == storage;
    });
    return found == graph.values.end() ? nullptr : &*found;
}

/// Maps one function-local graph identity to its durable semantic-model occurrence.
/// @param model Published model that owns the occurrence table.
/// @param function Exact function identity whose local graph contains the requested node.
/// @param kind Value or operation identity namespace.
/// @param local_id Graph-local identity assigned by Global DFG.
/// @return Dense occurrence index, or no value if the node was not indexed.
[[nodiscard]] std::optional<std::uint32_t> find_model_occurrence(const ProgramSemanticModel& model, const recode::core::FunctionKey& function,
    SemanticNodeKind kind, GlobalDfgId local_id) {
    const auto manifest = std::ranges::find_if(
        model.functions, [&](const SemanticFunctionManifest& candidate) {
        return candidate.function == function;
    });
    if (manifest == model.functions.end())
        return std::nullopt;
    const auto function_index = static_cast<std::uint32_t>(manifest - model.functions.begin());
    const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
        return candidate.function_index == function_index && candidate.kind == kind && candidate.local_id == local_id;
    });
    if (occurrence == model.occurrences.end())
        return std::nullopt;
    return static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
}

/// Formats compact memory-state coordinates for failures in route-projection tests.
/// @param model Published model whose current-memory rows are under inspection.
/// @return One short line per fact, including its access occurrence and route count.
[[nodiscard]] std::string describe_memory_state_facts(const ProgramSemanticModel& model) {
    std::string description =
        std::format("memory-state fact count: {}; field observations: {}; object groups: {}; frontiers: {}; flow "
                    "queries: {}; complete: {}",
        model.memory_state_facts.size(), model.fields.size(), model.object_groups.size(), model.frontiers.size(),
        model.statistics.value_flow_queries, model.complete);
    for (std::size_t index = 0U; index < model.memory_state_facts.size(); ++index) {
        const auto fact = model.memory_state_facts.get(index);
        description += std::format(
            "\n  fact #{} access occurrence={} owner=G{} range=+0x{:x}/{}B context=C{} alternatives={} complete={}",
                                   index, fact.access_operation_occurrence, fact.owner_group,
                                   fact.byte_offset, fact.access_width_bytes, fact.context_id,
                                   fact.alternatives.size(), fact.complete);
    }
    const auto reported_frontiers = std::min<std::size_t>(model.frontiers.size(), 8U);
    for (std::size_t index = 0U; index < reported_frontiers; ++index)
        description += std::format("\n  frontier: {}", model.frontiers.get(index).reason);
    if (model.frontiers.size() > reported_frontiers)
        description += std::format("\n  ... {} additional frontiers", model.frontiers.size() - reported_frontiers);
    return description;
}

/// Builds a caller-seeded dword and a callee whose two CFG arms overwrite different single bytes.
/// @param caller_entry Stable code address for the caller-side seed, direct call, and final LOAD.
/// @param callee_entry Stable code address for the two-branch partial writer.
/// @param profile Established ABI profile used to bind the caller's object pointer to the callee formal.
/// @return Caller and callee Low P-code bodies with one joined memory access after the call.
/// @pre The direct call target is installed before resolving the caller's post-call memory state.
/// @post The two feasible callee paths each preserve three caller bytes and one distinct callee-written byte.
[[nodiscard]] std::pair<GlobalDfgFunctionInput, GlobalDfgFunctionInput>
interprocedural_branching_partial_write_fixture(std::uint64_t caller_entry, std::uint64_t callee_entry,
    const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::branch_flow;
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const std::string caller_name{"branching_partial_memory_reader"};
    const std::string callee_name{"branching_partial_memory_writer"};
    const auto rsp = storage("register", 0x20U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto object = storage("unique", caller_entry + 0x120U, 8U);
    const auto seed_address = storage("unique", caller_entry + 0x100U, 8U);
    const auto read_address = storage("unique", caller_entry + 0x108U, 8U);
    const auto read_value = storage("unique", caller_entry + 0x110U, 4U);
    const auto condition = storage("unique", callee_entry + 0x100U, 1U);
    const auto first_address = storage("unique", callee_entry + 0x108U, 8U);
    const auto second_address = storage("unique", callee_entry + 0x110U, 8U);

    auto caller = function_input(
        caller_name, "ram", caller_entry, {
        instruction(caller_name, recode::core::Address{AddressSpaceId{"ram"}, caller_entry}, {
            operation(PcodeOpcode::int_add, object, {rsp, storage("const", 0x100U, 8U)}),
            operation(PcodeOpcode::int_add, seed_address, {rsp, storage("const", 0x104U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), seed_address, storage("const", 0x11223344U, 4U)},
                      memory_space("ram")),
            operation(PcodeOpcode::copy, rcx, {object}),
        }),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::call, std::nullopt,
                      {storage("const", callee_entry, 8U), rcx, rdx}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{AddressSpaceId{"ram"}, callee_entry},
                                   std::nullopt, true, false}),
        instruction(caller_name, recode::core::Address{AddressSpaceId{"ram"}, caller_entry + 2U}, {
            operation(PcodeOpcode::int_add, read_address, {rsp, storage("const", 0x104U, 8U)}),
            operation(PcodeOpcode::load, read_value,
                      {storage("const", 1U, 8U), read_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {read_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });

    auto callee = function_input(
        callee_name, "ram", callee_entry, {
            instruction(
                callee_name, recode::core::Address{AddressSpaceId{"ram"}, callee_entry}, {
            operation(PcodeOpcode::int_not_equal, condition,
                      {rdx, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", callee_entry + 3U, 8U), condition}),
        }, conditional_flow("ram", callee_entry + 3U)),
        instruction(callee_name, recode::core::Address{AddressSpaceId{"ram"}, callee_entry + 1U}, {
            operation(PcodeOpcode::int_add, first_address, {rcx, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), first_address, storage("const", 0x88U, 1U)},
                      memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", callee_entry + 5U, 8U)}),
        }, branch_flow("ram", callee_entry + 5U)),
        instruction(callee_name, recode::core::Address{AddressSpaceId{"ram"}, callee_entry + 3U}, {
            operation(PcodeOpcode::int_add, second_address, {rcx, storage("const", 6U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), second_address, storage("const", 0x99U, 1U)},
                      memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", callee_entry + 5U, 8U)}),
        }, branch_flow("ram", callee_entry + 5U)),
        one_operation_instruction(callee_name, "ram", callee_entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    caller.calling_convention_profile = profile;
    callee.calling_convention_profile = profile;
    caller.memory_big_endian = false;
    callee.memory_big_endian = false;
    return {std::move(caller), std::move(callee)};
}

/// Builds a caller with two mutually exclusive sites that invoke one relay and one discriminator writer.
/// @param caller_entry Stable caller code address used to scope local SSA and operation identities.
/// @param relay_entry Direct relay address embedded in both caller CALL operations.
/// @param writer_entry Direct writer address embedded in the relay CALL operation.
/// @param profile Established ABI profile used to preserve the object base through both call boundaries.
/// @return Caller, relay, and writer bodies that converge on one payload LOAD after either callsite writes the tag.
/// @pre The caller's two branches are complete and both direct call targets are installed before semantic analysis.
/// @post Each branch reaches the same payload access but carries a distinct exact invocation route to one STORE.
[[nodiscard]] std::tuple<GlobalDfgFunctionInput, GlobalDfgFunctionInput, GlobalDfgFunctionInput>
guarded_shared_callee_memory_state_fixture(std::uint64_t caller_entry, std::uint64_t relay_entry, std::uint64_t writer_entry,
    const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::branch_flow;
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const std::string caller_name{"guarded_shared_writer_caller"};
    const std::string relay_name{"guarded_shared_writer_relay"};
    const std::string writer_name{"guarded_shared_writer_leaf"};
    const auto object = storage("register", 0x38U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 4U);
    const auto discriminator_address = storage("unique", caller_entry + 0x100U, 8U);
    const auto discriminator = storage("unique", caller_entry + 0x108U, 4U);
    const auto condition = storage("unique", caller_entry + 0x10cU, 1U);
    const auto payload_address = storage("unique", caller_entry + 0x110U, 8U);
    const auto payload = storage("unique", caller_entry + 0x118U, 4U);
    const auto joined_field_address = storage("unique", caller_entry + 0x120U, 8U);
    const auto joined_field_value = storage("unique", caller_entry + 0x128U, 4U);
    const auto joined_float_use = storage("unique", caller_entry + 0x12cU, 4U);
    const auto false_call = caller_entry + 1U;
    const auto true_call = caller_entry + 4U;
    const auto join = caller_entry + 8U;

    auto caller = function_input(
        caller_name, "ram", caller_entry, {
        instruction(caller_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry}, {
            operation(recode::core::PcodeOpcode::copy, rcx, {object}),
            operation(recode::core::PcodeOpcode::int_add, discriminator_address,
                      {object, storage("const", 4U, 8U)}),
            operation(recode::core::PcodeOpcode::load, discriminator,
                      {storage("const", 1U, 8U), discriminator_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::int_equal, condition,
                      {discriminator, storage("const", 1U, 4U)}),
            operation(recode::core::PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", true_call, 8U), condition}),
        }, conditional_flow("ram", true_call)),
            one_operation_instruction(
                caller_name, "ram", false_call,
            operation(recode::core::PcodeOpcode::call, std::nullopt,
                      {storage("const", relay_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, relay_entry},
                                   std::nullopt, true, false}),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 2U,
            operation(recode::core::PcodeOpcode::branch, std::nullopt, {storage("const", join, 8U)}),
            branch_flow("ram", join)),
            one_operation_instruction(
                caller_name, "ram", true_call,
            operation(recode::core::PcodeOpcode::call, std::nullopt,
                      {storage("const", relay_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, relay_entry},
                                   std::nullopt, true, false}),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 5U,
            operation(recode::core::PcodeOpcode::branch, std::nullopt, {storage("const", join, 8U)}),
            branch_flow("ram", join)),
        instruction(caller_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, join}, {
            operation(recode::core::PcodeOpcode::int_add, payload_address,
                      {object, storage("const", 0x10U, 8U)}),
            operation(recode::core::PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {payload}),
                            operation(recode::core::PcodeOpcode::int_add, joined_field_address,
                                      {object, storage("const", 4U, 8U)}),
                            operation(recode::core::PcodeOpcode::load, joined_field_value,
                                      {storage("const", 1U, 8U), joined_field_address}, memory_space("ram")),
                            operation(recode::core::PcodeOpcode::float_add, joined_float_use,
                                      {joined_field_value, storage("const", 0x3f800000U, 4U)}),
                            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {joined_float_use}),
                            operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    auto relay = function_input(
        relay_name, "ram", relay_entry, {
            one_operation_instruction(
                relay_name, "ram", relay_entry,
            operation(recode::core::PcodeOpcode::call, std::nullopt,
                      {storage("const", writer_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry},
                                   std::nullopt, true, false}),
            one_operation_instruction(
                relay_name, "ram", relay_entry + 1U,
            operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}), return_flow()),
    });
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);
    const auto unrelated_argument_address = storage("unique", writer_entry + 0x108U, 8U);
    auto writer = function_input(
        writer_name, "ram", writer_entry, {
            instruction(
                writer_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry}, {
            operation(recode::core::PcodeOpcode::int_add, writer_address,
                      {rcx, storage("const", 4U, 8U)}),
            operation(recode::core::PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_address, storage("const", 2U, 4U)},
                      memory_space("ram")),
            operation(recode::core::PcodeOpcode::int_add, unrelated_argument_address,
                      {rcx, storage("const", 0x18U, 8U)}),
            operation(recode::core::PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), unrelated_argument_address, rdx},
                      memory_space("ram")),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    caller.calling_convention_profile = profile;
    relay.calling_convention_profile = profile;
    writer.calling_convention_profile = profile;
    caller.memory_big_endian = false;
    relay.memory_big_endian = false;
    writer.memory_big_endian = false;
    recode::core::contracts::GlobalDfgMachineEffectProfile caller_effect_profile;
    caller_effect_profile.id = "test.msvc_x64.rdi_preserved.v1";
    caller_effect_profile.return_address_size = 8U;
    caller_effect_profile.stack_pointer = storage("register", 0x20U, 8U);
    caller_effect_profile.preserved_storage = {object};
    caller_effect_profile.volatile_storage = {storage("register", 0x00U, 8U), storage("register", 0x08U, 8U),
        storage("register", 0x10U, 8U), storage("register", 0x40U, 8U),
        storage("register", 0x48U, 8U)};
    caller_effect_profile.convention_is_established = true;
    caller.effect_profile = std::move(caller_effect_profile);
    return {std::move(caller), std::move(relay), std::move(writer)};
}

/// Builds a direct caller/callee pair where a callee writes one ordinary field that the caller reads after return.
/// @param caller_entry Stable caller code address used to scope local SSA and operation identities.
/// @param writer_entry Direct writer address embedded in the caller's CALL operation.
/// @param profile Established ABI profile used to bind the caller's object pointer to the callee's RCX entry.
/// @param caller_name Optional caller label retained in the stable fixture identity and reports.
/// @param writer_name Optional writer label retained in the stable fixture identity and reports.
/// @return Caller and writer bodies whose exact four-byte memory route crosses one direct call boundary.
/// @pre Both function bodies are installed and the callsite target is published as complete before model building.
/// @post The caller read is address-equal to the callee's STORE and has one exact interprocedural source route.
[[nodiscard]] std::pair<GlobalDfgFunctionInput, GlobalDfgFunctionInput>
ordinary_field_store_across_direct_call_fixture(std::uint64_t caller_entry, std::uint64_t writer_entry,
    const recode::core::AbiCallingConventionProfile& profile,
    std::string caller_name = "ordinary_memory_route_caller",
    std::string writer_name = "ordinary_memory_route_writer") {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const auto object = storage("register", 0x38U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto payload_address = storage("unique", caller_entry + 0x100U, 8U);
    const auto payload = storage("unique", caller_entry + 0x108U, 4U);
    auto caller = function_input(
        caller_name, "ram", caller_entry, {
        instruction(caller_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry}, {
            operation(PcodeOpcode::copy, rcx, {object}),
        }),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", writer_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry},
                                   std::nullopt, true, false}),
        instruction(caller_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry + 2U}, {
            operation(PcodeOpcode::int_add, payload_address, {object, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {payload}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);
    auto writer = function_input(
        writer_name, "ram", writer_entry, {
        instruction(writer_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry}, {
            operation(PcodeOpcode::int_add, writer_address, {rcx, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_address, storage("const", 0x5a6b7c8dU, 4U)},
                      memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    caller.calling_convention_profile = profile;
    writer.calling_convention_profile = profile;
    caller.memory_big_endian = false;
    writer.memory_big_endian = false;
    recode::core::contracts::GlobalDfgMachineEffectProfile caller_effect_profile;
    caller_effect_profile.id = "test.msvc_x64.rdi_preserved.v1";
    caller_effect_profile.return_address_size = 8U;
    caller_effect_profile.stack_pointer = storage("register", 0x20U, 8U);
    caller_effect_profile.preserved_storage = {object};
    caller_effect_profile.volatile_storage = {storage("register", 0x00U, 8U), storage("register", 0x08U, 8U),
        storage("register", 0x10U, 8U), storage("register", 0x40U, 8U),
        storage("register", 0x48U, 8U)};
    caller_effect_profile.convention_is_established = true;
    caller.effect_profile = std::move(caller_effect_profile);
    return {std::move(caller), std::move(writer)};
}

/// Builds a CALLIND caller and a writer whose exact receiver-relative STORE feeds the caller's post-call LOAD.
/// @param caller_entry Stable address used to scope the caller's operation and SSA identities.
/// @param writer_entry Stable writer entry listed in the test's query-local target overlay.
/// @param profile Established ABI profile used for the receiver and floating-point value bindings.
/// @return Caller and writer bodies; the caller's indirect target is closed or left residual by its test overlay.
[[nodiscard]] std::pair<GlobalDfgFunctionInput, GlobalDfgFunctionInput>
indirect_field_store_fixture(std::uint64_t caller_entry, std::uint64_t writer_entry,
                             const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const std::string caller_name{"indirect_memory_type_reader"};
    const std::string writer_name{"indirect_memory_type_writer"};
    const auto object = storage("register", 0x38U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto xmm0 = storage("register", 0x100U, 4U);
    const auto target = storage("register", 0x50U, 8U);
    const auto field_address = storage("unique", caller_entry + 0x108U, 8U);
    const auto field_value = storage("unique", caller_entry + 0x110U, 4U);
    const auto multiplied_value = storage("unique", caller_entry + 0x118U, 4U);
    auto caller = function_input(
        caller_name, "ram", caller_entry,
        {
            instruction(caller_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry},
                        {
                            operation(PcodeOpcode::copy, rcx, {object}),
                        }),
            one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                      operation(PcodeOpcode::call_ind, std::nullopt, {target})),
            instruction(caller_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry + 2U},
                        {
                            operation(PcodeOpcode::int_add, field_address, {object, storage("const", 0x10U, 8U)}),
                            operation(PcodeOpcode::load, field_value, {storage("const", 1U, 8U), field_address},
                                      memory_space("ram")),
                            operation(PcodeOpcode::float_mult, multiplied_value,
                                      {field_value, storage("const", 0x40000000U, 4U)}),
                            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {multiplied_value}),
                            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
                        },
                        return_flow()),
        });
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);
    auto writer = function_input(
        writer_name, "ram", writer_entry,
        {
            instruction(writer_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry},
                        {
                            operation(PcodeOpcode::int_add, writer_address, {rcx, storage("const", 0x10U, 8U)}),
                            operation(PcodeOpcode::store, std::nullopt,
                                      {storage("const", 1U, 8U), writer_address, xmm0}, memory_space("ram")),
                            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
                        },
                        return_flow()),
        });
    caller.calling_convention_profile = profile;
    writer.calling_convention_profile = profile;
    caller.memory_big_endian = false;
    writer.memory_big_endian = false;
    recode::core::contracts::GlobalDfgMachineEffectProfile caller_effect_profile;
    caller_effect_profile.id = "test.msvc_x64.rdi_preserved.v1";
    caller_effect_profile.return_address_size = 8U;
    caller_effect_profile.stack_pointer = storage("register", 0x20U, 8U);
    caller_effect_profile.preserved_storage = {object};
    caller_effect_profile.volatile_storage = {storage("register", 0x00U, 8U), storage("register", 0x08U, 8U),
                                              storage("register", 0x10U, 8U), storage("register", 0x40U, 8U),
                                              storage("register", 0x48U, 8U)};
    caller_effect_profile.convention_is_established = true;
    caller.effect_profile = std::move(caller_effect_profile);
    return {std::move(caller), std::move(writer)};
}

/// Builds a second independent writer body for a multi-candidate CALLIND target set.
/// @param writer_entry Stable code address for this candidate writer.
/// @param writer_name Distinct fixture label used by report diagrams and operation identities.
/// @param profile Established ABI profile that binds RCX and XMM0 to the matching receiver and value inputs.
/// @return A writer with the same receiver-relative +0x10 STORE shape as the primary candidate.
[[nodiscard]] GlobalDfgFunctionInput
indirect_field_store_writer_fixture(std::uint64_t writer_entry, std::string writer_name,
                                    const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const auto rcx = storage("register", 0x08U, 8U);
    const auto xmm0 = storage("register", 0x100U, 4U);
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);
    auto writer = function_input(
        writer_name, "ram", writer_entry,
        {
            instruction(writer_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry},
                        {
                            operation(PcodeOpcode::int_add, writer_address, {rcx, storage("const", 0x10U, 8U)}),
                            operation(PcodeOpcode::store, std::nullopt,
                                      {storage("const", 1U, 8U), writer_address, xmm0}, memory_space("ram")),
                            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
                        },
                        return_flow()),
        });
    writer.calling_convention_profile = profile;
    writer.memory_big_endian = false;
    return writer;
}

/// Builds a reader -> relay -> writer chain where the leaf STORE updates the field later read by the reader.
/// @param reader_entry Stable code address for the function that observes the field after both calls return.
/// @param relay_entry Stable code address for the forwarding helper's single direct call.
/// @param writer_entry Stable code address for the leaf STORE function.
/// @param profile Established ABI profile used to preserve and bind the receiver through both call boundaries.
/// @return Three bodies with one exact four-byte STORE-to-LOAD route crossing two direct call edges.
/// @pre All three bodies are installed and both direct call targets are marked complete before analysis.
/// @post The reader and writer use the same receiver-relative offset and known little-endian byte order.
[[nodiscard]] std::tuple<GlobalDfgFunctionInput, GlobalDfgFunctionInput, GlobalDfgFunctionInput>
ordinary_field_store_across_transitive_calls_fixture(std::uint64_t reader_entry, std::uint64_t relay_entry, std::uint64_t writer_entry,
    const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const std::string reader_name{"ordinary_transitive_memory_reader"};
    const std::string relay_name{"ordinary_transitive_memory_relay"};
    const std::string writer_name{"ordinary_transitive_memory_writer"};
    const auto object = storage("register", 0x38U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto payload_address = storage("unique", reader_entry + 0x100U, 8U);
    const auto payload = storage("unique", reader_entry + 0x108U, 4U);
    auto reader = function_input(
        reader_name, "ram", reader_entry, {
        instruction(reader_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, reader_entry}, {
            operation(PcodeOpcode::copy, rcx, {object}),
        }),
            one_operation_instruction(
                reader_name, "ram", reader_entry + 1U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", relay_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, relay_entry},
                                   std::nullopt, true, false}),
        instruction(reader_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, reader_entry + 2U}, {
            operation(PcodeOpcode::int_add, payload_address, {object, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
                            operation(PcodeOpcode::float_add, storage("unique", reader_entry + 0x110U, 4U),
                                      {payload, storage("const", 0x3f800000U, 4U)}),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {payload}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    auto relay = function_input(
        relay_name, "ram", relay_entry, {
            one_operation_instruction(
                relay_name, "ram", relay_entry,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", writer_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry},
                                   std::nullopt, true, false}),
        one_operation_instruction(relay_name, "ram", relay_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);
    auto writer = function_input(
        writer_name, "ram", writer_entry, {
        instruction(writer_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry}, {
            operation(PcodeOpcode::int_add, writer_address, {rcx, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_address, storage("const", 0x4c3b2a19U, 4U)},
                      memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    reader.calling_convention_profile = profile;
    relay.calling_convention_profile = profile;
    writer.calling_convention_profile = profile;
    reader.memory_big_endian = false;
    relay.memory_big_endian = false;
    writer.memory_big_endian = false;
    recode::core::contracts::GlobalDfgMachineEffectProfile reader_effect_profile;
    reader_effect_profile.id = "test.msvc_x64.rdi_preserved.v1";
    reader_effect_profile.return_address_size = 8U;
    reader_effect_profile.stack_pointer = storage("register", 0x20U, 8U);
    reader_effect_profile.preserved_storage = {object};
    reader_effect_profile.volatile_storage = {storage("register", 0x00U, 8U), storage("register", 0x08U, 8U),
        storage("register", 0x10U, 8U), storage("register", 0x40U, 8U),
        storage("register", 0x48U, 8U)};
    reader_effect_profile.convention_is_established = true;
    reader.effect_profile = std::move(reader_effect_profile);
    return {std::move(reader), std::move(relay), std::move(writer)};
}

/// Builds one current-memory query whose bytes come from STOREs in both relay and leaf callees.
/// @param caller_entry Stable address for the nested call and final four-byte LOAD.
/// @param relay_entry Stable address for the pointer-adjusting forwarding function.
/// @param writer_entry Stable address for the two-byte partial overwrite.
/// @param profile Established ABI profile used to bind the object pointer at both call boundaries.
/// @param caller_seeds_dword Whether the caller initializes the queried range before invoking the relay.
/// @param relay_writes_one_byte Whether the relay writes byte zero before invoking the leaf.
/// @return Caller, relay, and writer bodies whose selected memory path has at most three STORE contributors.
/// @pre The caller and relay callsites are installed as complete direct targets before semantic projection.
/// @post The selected flags choose either two callee sources or three caller/relay/leaf sources on one nested path.
[[nodiscard]] std::tuple<GlobalDfgFunctionInput, GlobalDfgFunctionInput, GlobalDfgFunctionInput>
interprocedural_memory_fragment_composition_fixture(std::uint64_t caller_entry, std::uint64_t relay_entry, std::uint64_t writer_entry,
    const recode::core::AbiCallingConventionProfile& profile, bool caller_seeds_dword = false,
    bool relay_writes_one_byte = false,
                                                    bool caller_uses_loaded_dword = false) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const std::string caller_name{"fragmented_memory_reader"};
    const std::string relay_name{"fragmented_memory_relay"};
    const std::string writer_name{"fragmented_memory_writer"};
    const auto rsp = storage("register", 0x20U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto object = storage("unique", caller_entry + 0x120U, 8U);
    const auto seed_address = storage("unique", caller_entry + 0x100U, 8U);
    const auto relay_seed_address = storage("unique", relay_entry + 0x108U, 8U);
    const auto read_address = storage("unique", caller_entry + 0x108U, 8U);
    const auto read_value = storage("unique", caller_entry + 0x110U, 4U);
    const auto read_result = storage("unique", caller_entry + 0x118U, 4U);
    const auto adjusted_pointer = storage("unique", relay_entry + 0x100U, 8U);
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);
    std::vector<recode::core::PcodeOp> caller_entry_operations{
        operation(PcodeOpcode::int_add, object, {rsp, storage("const", 0x100U, 8U)})};
    if (caller_seeds_dword) {
        caller_entry_operations.push_back(
            operation(PcodeOpcode::int_add, seed_address, {rsp, storage("const", 0x104U, 8U)}));
        caller_entry_operations.push_back(operation(
            PcodeOpcode::store, std::nullopt,
            {storage("const", 1U, 8U), seed_address, storage("const", 0x11223344U, 4U)},
            memory_space("ram")));
    }
    caller_entry_operations.push_back(operation(PcodeOpcode::copy, rcx, {object}));
    std::vector<recode::core::PcodeOp> caller_read_operations{
        operation(PcodeOpcode::int_add, read_address, {rsp, storage("const", 0x104U, 8U)}),
        operation(PcodeOpcode::load, read_value, {storage("const", 1U, 8U), read_address}, memory_space("ram"))};
    auto caller_return_value = read_value;
    if (caller_uses_loaded_dword) {
        caller_read_operations.push_back(
            operation(PcodeOpcode::int_add, read_result, {read_value, storage("const", 1U, 4U)}));
        caller_return_value = read_result;
    }
    caller_read_operations.push_back(operation(PcodeOpcode::copy, storage("register", 0U, 4U), {caller_return_value}));
    caller_read_operations.push_back(operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}));
    auto caller = function_input(
        caller_name, "ram", caller_entry, {
        instruction(caller_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry},
                    std::move(caller_entry_operations)),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::call, std::nullopt,
                      {storage("const", relay_entry, 8U), rcx}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, relay_entry},
                                   std::nullopt, true, false}),
        instruction(caller_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry + 2U},
                        std::move(caller_read_operations), return_flow()),
    });
    const auto relay_store_size = relay_writes_one_byte ? 1U : 4U;
    const auto relay_store_value = relay_writes_one_byte ? 0x88U : 0x55667788U;
    auto relay = function_input(
        relay_name, "ram", relay_entry, {
        instruction(relay_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, relay_entry}, {
            operation(PcodeOpcode::int_add, relay_seed_address, {rcx, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), relay_seed_address,
                       storage("const", relay_store_value, relay_store_size)},
                      memory_space("ram")),
            operation(PcodeOpcode::int_add, adjusted_pointer, {rcx, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::copy, rdx, {adjusted_pointer}),
        }),
            one_operation_instruction(
                relay_name, "ram", relay_entry + 1U,
            operation(PcodeOpcode::call, std::nullopt,
                      {storage("const", writer_entry, 8U), rdx}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry},
                                   std::nullopt, true, false}),
        one_operation_instruction(relay_name, "ram", relay_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    auto writer = function_input(
        writer_name, "ram", writer_entry, {
        instruction(writer_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry}, {
            operation(PcodeOpcode::int_sub, writer_address, {rdx, storage("const", 0x0bU, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_address, storage("const", 0xaabbU, 2U)},
                      memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    caller.calling_convention_profile = profile;
    relay.calling_convention_profile = profile;
    writer.calling_convention_profile = profile;
    caller.memory_big_endian = false;
    relay.memory_big_endian = false;
    writer.memory_big_endian = false;
    recode::core::contracts::GlobalDfgMachineEffectProfile caller_effect_profile;
    caller_effect_profile.id = "test.msvc_x64.fragmented_memory.v1";
    caller_effect_profile.return_address_size = 8U;
    caller_effect_profile.stack_pointer = storage("register", 0x20U, 8U);
    caller_effect_profile.preserved_storage = {rsp};
    caller_effect_profile.volatile_storage = {storage("register", 0x00U, 8U), rcx, storage("register", 0x10U, 8U),
        storage("register", 0x40U, 8U), storage("register", 0x48U, 8U)};
    caller_effect_profile.convention_is_established = true;
    caller.effect_profile = std::move(caller_effect_profile);
    return {std::move(caller), std::move(relay), std::move(writer)};
}

/// Builds a packed reader that observes a dword fragment from a qword stored by its direct callee.
/// @param reader_entry Stable code address for the LOAD and bit-extraction operations.
/// @param writer_entry Stable code address for the wider source STORE.
/// @param profile Established ABI profile used to bind the object receiver through the direct call.
/// @return Reader and writer bodies with an exact upper-dword memory fragment and selected five-bit consumer.
/// @param memory_big_endian Provider byte order shared by the writer STORE and reader LOAD.
/// @pre Both bodies use the same known memory byte order and the installed direct target is complete.
/// @post The reader accesses object+0x14 while the writer stores one qword starting at object+0x10.
[[nodiscard]] std::pair<GlobalDfgFunctionInput, GlobalDfgFunctionInput>
packed_field_store_across_direct_call_fixture(std::uint64_t reader_entry, std::uint64_t writer_entry,
    const recode::core::AbiCallingConventionProfile& profile, bool memory_big_endian) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const std::string reader_name{"packed_interprocedural_memory_reader"};
    const std::string writer_name{"packed_interprocedural_memory_writer"};
    const auto object = storage("register", 0x38U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto address = storage("unique", reader_entry + 0x100U, 8U);
    const auto loaded_dword = storage("unique", reader_entry + 0x108U, 4U);
    const auto shifted = storage("unique", reader_entry + 0x110U, 4U);
    const auto selected = storage("unique", reader_entry + 0x118U, 4U);
    const auto consumed = storage("unique", reader_entry + 0x120U, 4U);
    auto reader = function_input(
        reader_name, "ram", reader_entry, {
        instruction(reader_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, reader_entry}, {
            operation(PcodeOpcode::copy, rcx, {object}),
        }),
            one_operation_instruction(
                reader_name, "ram", reader_entry + 1U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", writer_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry},
                                   std::nullopt, true, false}),
        instruction(reader_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, reader_entry + 2U}, {
            operation(PcodeOpcode::int_add, address, {object, storage("const", 0x14U, 8U)}),
            operation(PcodeOpcode::load, loaded_dword,
                      {storage("const", 1U, 8U), address}, memory_space("ram")),
            operation(PcodeOpcode::int_right, shifted,
                      {loaded_dword, storage("const", 3U, 4U)}),
            operation(PcodeOpcode::int_and, selected,
                      {shifted, storage("const", 0x1fU, 4U)}),
            operation(PcodeOpcode::int_add, consumed, {selected, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {consumed}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);
    auto writer = function_input(
        writer_name, "ram", writer_entry, {
            instruction(
                writer_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry}, {
            operation(PcodeOpcode::int_add, writer_address, {rcx, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_address,
                       storage("const", 0x1122334455667788ULL, 8U)}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    reader.calling_convention_profile = profile;
    writer.calling_convention_profile = profile;
    reader.memory_big_endian = memory_big_endian;
    writer.memory_big_endian = memory_big_endian;
    recode::core::contracts::GlobalDfgMachineEffectProfile reader_effect_profile;
    reader_effect_profile.id = "test.msvc_x64.rdi_preserved.v1";
    reader_effect_profile.return_address_size = 8U;
    reader_effect_profile.stack_pointer = storage("register", 0x20U, 8U);
    reader_effect_profile.preserved_storage = {object};
    reader_effect_profile.volatile_storage = {storage("register", 0x00U, 8U), storage("register", 0x08U, 8U),
        storage("register", 0x10U, 8U), storage("register", 0x40U, 8U),
        storage("register", 0x48U, 8U)};
    reader_effect_profile.convention_is_established = true;
    reader.effect_profile = std::move(reader_effect_profile);
    return {std::move(reader), std::move(writer)};
}


/// Verifies a shared writer's one STORE remains associated with both guarded callsites that reach a joined read.
/// The two branches use the same callee, store the same value, and meet at one payload LOAD, so only the invocation
/// route distinguishes their memory evidence after local STORE/value/context fields have been compared.
TEST(ClassRecoveryMemoryStateIntegration, KeepsSiblingCallRoutesToSharedStoreDistinct) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t caller_entry = 0x81e000U;
    constexpr std::uint64_t relay_entry = 0x81e800U;
    constexpr std::uint64_t writer_entry = 0x81f000U;
    auto [caller, relay, writer] =
        guarded_shared_callee_memory_state_fixture(caller_entry, relay_entry, writer_entry, **profile_result);

    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto relay_graph_result = global_dfg->build_function(relay);
    ASSERT_TRUE(relay_graph_result) << relay_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto& writer_graph = *writer_graph_result;
    const auto& relay_graph = *relay_graph_result;
    const auto& caller_graph = *caller_graph_result;
    ASSERT_EQ(caller_graph->call_boundaries.size(), 2U);
    const auto relay_call = relay_graph->call_boundaries.front();
    ASSERT_TRUE(global_dfg->update_call_targets(relay_call.id, {writer.function.key}, false));
    for (const auto& call : caller_graph->call_boundaries)
        ASSERT_TRUE(global_dfg->update_call_targets(call.id, {relay.function.key}, false));

    const auto payload_access = std::ranges::find_if(caller_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x10;
        });
    ASSERT_NE(payload_access, caller_graph->memory_accesses.end());
    const auto joined_field_access =
        std::ranges::find_if(caller_graph->memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
            if (access.is_write || access.normalized_offset != 4)
                return false;
            const auto operation =
                std::ranges::find(caller_graph->operations, access.operation, &GlobalDfgOperation::id);
            return operation != caller_graph->operations.end() &&
                   operation->instruction_address.offset == caller_entry + 8U;
        });
    ASSERT_NE(joined_field_access, caller_graph->memory_accesses.end());
    const auto discriminator_result = global_dfg->analyze_discriminator(GlobalDfgObjectFamilyCandidate{
        caller.function.key, recode::services::global_dfg::tests::storage("register", 0x38U, 8U),
        0x10, 0x14, caller_graph->graph_version});
    ASSERT_FALSE(discriminator_result.incomplete) << discriminator_result.incomplete_reason;
    const auto writer_store = find_graph_operation(*writer_graph, recode::core::PcodeOpcode::store);
    ASSERT_NE(writer_store, nullptr);
    const auto writer_store_access = std::ranges::find_if(writer_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return access.is_write && access.normalized_offset == 4;
        });
    ASSERT_NE(writer_store_access, writer_graph->memory_accesses.end());
    std::set<std::string> raw_call_sites;
    for (const auto& evidence : discriminator_result.evidence) {
        if (evidence.kind != GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store ||
            evidence.discriminator_access != writer_store_access->id)
            continue;
        ASSERT_EQ(evidence.state_call_context_guards.size(), 2U);
        raw_call_sites.insert(evidence.state_call_context_guards.back().call_site);
    }
    ASSERT_EQ(raw_call_sites.size(), 2U)
        << "Global DFG should preserve both guarded outer callsites to the one shared writer.";

    const auto model_result = service->build(*global_dfg, "guarded-shared-callee-memory-routes-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto payload_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, payload_access->operation);
    ASSERT_TRUE(payload_occurrence);
    const auto joined_field_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, joined_field_access->operation);
    ASSERT_TRUE(joined_field_occurrence);
    const auto state_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *payload_occurrence;
        });
    ASSERT_NE(state_fact, model.memory_state_facts.end())
        << describe_memory_state_facts(model);
    std::string joined_field_fact_candidates;
    for (std::size_t index = 0U; index < model.memory_state_facts.size(); ++index) {
        const auto fact = model.memory_state_facts.get(index);
        if (fact.access_operation_occurrence != *joined_field_occurrence || fact.byte_offset != 4 ||
            fact.access_width_bytes != 4U)
            continue;
        joined_field_fact_candidates += std::format(
            "\n  candidate #{} owner=G{} context=C{} strength={} complete={} alternatives={}", index, fact.owner_group,
            fact.context_id, std::to_underlying(fact.strength), fact.complete, fact.alternatives.size());
        for (const auto& alternative : fact.alternatives) {
            joined_field_fact_candidates +=
                std::format("\n    source_count={} route_count={}", alternative.sources.size(),
                            alternative.invocation_routes.size());
            for (const auto& source : alternative.sources)
                joined_field_fact_candidates +=
                    std::format(" source_op={} value={} map_count={}", source.source_operation_occurrence,
                                source.value_occurrence, source.source_bit_mappings.size());
        }
    }
    const auto joined_field_state_fact =
        std::ranges::find_if(model.memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *joined_field_occurrence && fact.byte_offset == 4 &&
                   fact.access_width_bytes == 4U && fact.complete && fact.strength == SemanticEvidenceStrength::must &&
                   std::ranges::all_of(fact.alternatives, [](const SemanticMemoryStateAlternative& alternative) {
                       return alternative.sources.size() == 1U &&
                              alternative.sources.front().source_bit_mappings.size() == 1U &&
                              alternative.sources.front().source_bit_mappings.front().memory_bits ==
                                  SemanticBitRange{0U, 32U};
                   });
        });
    ASSERT_NE(joined_field_state_fact, model.memory_state_facts.end())
        << "The type-use transfer must be checked against an exact post-join field fact with complete source-bit "
           "mappings. Candidate facts:"
        << joined_field_fact_candidates;
    const auto writer_store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
    ASSERT_TRUE(writer_store_occurrence);

    std::set<std::uint32_t> semantic_call_sites;
    std::set<std::uint32_t> semantic_caller_contexts;
    std::set<std::string> semantic_guards;
    std::size_t matching_alternative_count{};
    for (const auto& alternative : state_fact->alternatives) {
        if (alternative.sources.front().source_operation_occurrence != *writer_store_occurrence)
            continue;
        ++matching_alternative_count;
        ASSERT_TRUE(alternative.invocation_routes_complete);
        ASSERT_EQ(alternative.invocation_routes.size(), 2U);
        ASSERT_TRUE(alternative.invocation_routes.front().call_occurrence);
        ASSERT_TRUE(alternative.invocation_routes.back().call_occurrence);
        // The callsite CFG context is independent of ABI argument-relations, which may be absent for transit-only
        // memory routes even when Global DFG retains an exact address substitution.
        ASSERT_TRUE(alternative.invocation_routes.front().caller_context_id)
            << "A guarded outer call hop must link directly to its typed caller CFG context.";
        ASSERT_TRUE(alternative.invocation_routes.back().caller_context_id)
            << "The unconditional relay hop still carries a typed context for its caller scope.";
        semantic_call_sites.insert(*alternative.invocation_routes.front().call_occurrence);
        semantic_caller_contexts.insert(*alternative.invocation_routes.front().caller_context_id);
        semantic_guards.insert(alternative.invocation_routes.front().guard);
        const auto& caller_context = model.contexts[*alternative.invocation_routes.front().caller_context_id];
        EXPECT_NE(caller_context.predicate, "true");
        EXPECT_FALSE(caller_context.guard_alternatives.empty())
            << "The outer context must retain the branch-edge predicate that distinguishes this callsite.";
        EXPECT_EQ(caller_context.function_index,
                  model.occurrences[*alternative.invocation_routes.front().call_occurrence].function_index);
        const auto& relay_context = model.contexts[*alternative.invocation_routes.back().caller_context_id];
        EXPECT_EQ(relay_context.function_index,
                  model.occurrences[*alternative.invocation_routes.back().call_occurrence].function_index);
        EXPECT_TRUE(std::ranges::all_of(relay_context.guard_alternatives,
            [](const SemanticGuardAlternative& route) { return route.predicates.empty(); }))
            << "The relay's local CFG context must not inherit the outer caller's branch guard.";
        EXPECT_EQ(alternative.invocation_routes.back().call_occurrence,
                  find_model_occurrence(model, relay.function.key, SemanticNodeKind::operation,
                                        relay_call.operation));
        const auto& outer_route = alternative.invocation_routes.front();
        ASSERT_TRUE(outer_route.caller_memory_base);
        ASSERT_TRUE(outer_route.callee_memory_base);
        EXPECT_TRUE(std::ranges::all_of(outer_route.argument_relation_indexes, [&](std::uint32_t relation_index) {
            if (relation_index >= model.relations.size())
                return false;
            const auto& relation = model.relations[relation_index];
            if (relation.destination_occurrence >= model.occurrences.size())
                return false;
            const auto& destination = model.occurrences[relation.destination_occurrence];
            const auto value = std::ranges::find(relay_graph->values, destination.local_id, &GlobalDfgValue::id);
            std::optional<StorageLocation> destination_storage;
            if (value != relay_graph->values.end())
                destination_storage = value->storage;
            else if (destination.kind == SemanticNodeKind::implicit_entry_port)
                destination_storage = semantic_implicit_entry_port_storage(model, relation.destination_occurrence);
            return destination_storage && *destination_storage == *outer_route.callee_memory_base &&
                   relation.source_bits &&
                   relation.destination_bits && relation.source_bits->begin_bit == 0U &&
                   relation.destination_bits->begin_bit == 0U && relation.source_bits->end_bit == 64U &&
                   relation.destination_bits->end_bit == 64U;
        })) << "Only exact full-width arguments for the callee memory base can be attached to this route.";
        ASSERT_EQ(outer_route.caller_guard_field_bindings.size(), 1U)
            << "The typed caller predicate must point to the field read on the object passed at this callsite.";
        const auto& guard_binding = outer_route.caller_guard_field_bindings.front();
        ASSERT_LT(guard_binding.field_observation_index, model.fields.size());
        ASSERT_LT(guard_binding.object_base_root_occurrence, model.occurrences.size());
        ASSERT_LT(model.fields[guard_binding.field_observation_index].owner_group, model.object_groups.size());
        ASSERT_LT(guard_binding.guard_alternative_index, caller_context.guard_alternatives.size());
        ASSERT_LT(guard_binding.predicate_index,
                  caller_context.guard_alternatives[guard_binding.guard_alternative_index].predicates.size());
        EXPECT_TRUE(std::ranges::contains(
            model.object_groups[model.fields[guard_binding.field_observation_index].owner_group].root_occurrences,
                                          guard_binding.object_base_root_occurrence));
        const auto& base_root = model.occurrences[guard_binding.object_base_root_occurrence];
        ASSERT_EQ(base_root.function_index, caller_context.function_index);
        const auto root_value = std::ranges::find(caller_graph->values, base_root.local_id, &GlobalDfgValue::id);
        ASSERT_NE(root_value, caller_graph->values.end());
        ASSERT_TRUE(root_value->storage);
        EXPECT_EQ(*root_value->storage, *outer_route.caller_memory_base)
            << "A typed guard field may be projected only when its owner root is the exact caller-side memory base.";
        if (guard_binding.object_argument_relation_index)
            EXPECT_TRUE(std::ranges::contains(outer_route.argument_relation_indexes,
                                              *guard_binding.object_argument_relation_index));
        const auto& guard_predicate = caller_context.guard_alternatives[guard_binding.guard_alternative_index]
                                          .predicates[guard_binding.predicate_index];
        const auto& guarded_field = model.fields[guard_binding.field_observation_index];
        EXPECT_EQ(guarded_field.content_occurrence,
                  guard_binding.is_left_operand
                      ? std::optional<std::uint32_t>{guard_predicate.left_occurrence}
                      : guard_predicate.right_occurrence);
        ASSERT_TRUE(outer_route.binding_complete);
        ASSERT_TRUE(alternative.invocation_routes.back().argument_relation_indexes.size() <= 1U)
            << "The writer's unrelated RDX argument cannot certify its RCX-based memory effect.";
        EXPECT_TRUE(alternative.invocation_routes.back().caller_guard_field_bindings.empty())
            << "An unconditional relay-to-writer hop must not inherit the outer caller's guard field.";
    }
    EXPECT_EQ(matching_alternative_count, 2U)
        << "Equal STORE/value/context facts with different invocation bindings must remain separate alternatives.";
    EXPECT_EQ(semantic_call_sites.size(), 2U);
    EXPECT_EQ(semantic_caller_contexts.size(), 2U)
        << "The two mutually exclusive callsites must retain distinct typed caller CFG contexts.";
    EXPECT_EQ(semantic_guards.size(), 2U);
    EXPECT_EQ(std::ranges::count_if(joined_field_state_fact->alternatives,
                                    [&](const auto& alternative) {
                                        return !alternative.sources.empty() &&
                                               alternative.sources.front().source_operation_occurrence ==
                                                   *writer_store_occurrence &&
                                               alternative.invocation_routes.size() == 2U &&
                                               alternative.invocation_routes_complete;
                                    }),
              2U)
        << "The post-join type-field LOAD must retain both exact routes to the same writer STORE.";
    for (const auto& alternative : joined_field_state_fact->alternatives) {
        if (alternative.sources.empty() ||
            alternative.sources.front().source_operation_occurrence != *writer_store_occurrence)
            continue;
        ASSERT_EQ(alternative.sources.size(), 1U);
        const auto& source_fragment = alternative.sources.front();
        ASSERT_LT(source_fragment.value_occurrence, model.occurrences.size());
        ASSERT_LT(source_fragment.source_operation_occurrence, model.occurrences.size());
        const auto& source_value_occurrence = model.occurrences[source_fragment.value_occurrence];
        const auto& source_store_occurrence = model.occurrences[source_fragment.source_operation_occurrence];
        EXPECT_EQ(source_value_occurrence.kind, SemanticNodeKind::value);
        EXPECT_EQ(source_store_occurrence.kind, SemanticNodeKind::operation);
        EXPECT_EQ(source_value_occurrence.function_index, source_store_occurrence.function_index);
        EXPECT_NE(source_value_occurrence.function_index, model.occurrences[*joined_field_occurrence].function_index);
        const auto source_graph_value =
            std::ranges::find(writer_graph->values, source_value_occurrence.local_id, &GlobalDfgValue::id);
        ASSERT_NE(source_graph_value, writer_graph->values.end());
        ASSERT_TRUE(source_graph_value->storage);
        EXPECT_EQ(source_graph_value->storage->size, 4U);
        ASSERT_EQ(source_fragment.source_bit_mappings.size(), 1U);
        EXPECT_EQ(source_fragment.source_bit_mappings.front().source_value_bits, (SemanticBitRange{0U, 32U}));
        EXPECT_EQ(source_fragment.source_bit_mappings.front().memory_bits, (SemanticBitRange{0U, 32U}));
    }

    ASSERT_TRUE(joined_field_access->content_value);
    const auto joined_field_value =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::value, *joined_field_access->content_value);
    const auto writer_stored_value =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::value, writer_store->inputs[2]);
    ASSERT_TRUE(joined_field_value);
    ASSERT_TRUE(writer_stored_value);
    const auto payload_load_operation =
        std::ranges::find(caller_graph->operations, payload_access->operation, &GlobalDfgOperation::id);
    ASSERT_NE(payload_load_operation, caller_graph->operations.end());
    ASSERT_TRUE(payload_load_operation->output);
    const auto payload_load_value =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::value, *payload_load_operation->output);
    ASSERT_TRUE(payload_load_value);
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *writer_stored_value &&
               relation.destination_occurrence == *payload_load_value &&
               relation.transformation == SemanticTransformationKind::memory_load;
    })) << "The +0x4 discriminator STORE must not be connected to the unrelated +0x10 payload LOAD.";
    std::set<std::string> type_transfer_guards;
    std::set<std::uint32_t> type_transfer_contexts;
    std::size_t exact_type_transfer_count{};
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::exact_bits || relation.source_occurrence != *writer_stored_value ||
            relation.destination_occurrence != *joined_field_value ||
            relation.boundary_occurrence != joined_field_occurrence ||
            relation.transformation != SemanticTransformationKind::memory_load)
            continue;
        ++exact_type_transfer_count;
        type_transfer_guards.insert(relation.guard);
        type_transfer_contexts.insert(relation.context_id);
        EXPECT_EQ(relation.source_bits, (SemanticBitRange{0U, 32U}));
        EXPECT_EQ(relation.destination_bits, (SemanticBitRange{0U, 32U}));
        EXPECT_EQ(relation.strength, SemanticEvidenceStrength::may)
            << "The ABI argument hops are MAY and must weaken each exact range transfer.";
        EXPECT_NE(relation.guard, "true")
            << "A joined load's individual writer routes must retain their own call-path guard.";
        EXPECT_TRUE(std::ranges::contains(relation.support_occurrences, *writer_store_occurrence));
        const auto matching_alternative = std::ranges::find_if(
            joined_field_state_fact->alternatives, [&](const SemanticMemoryStateAlternative& alternative) {
                return !alternative.sources.empty() &&
                       alternative.sources.front().source_operation_occurrence == *writer_store_occurrence &&
                       alternative.guard == relation.guard;
            });
        ASSERT_NE(matching_alternative, joined_field_state_fact->alternatives.end());
        ASSERT_FALSE(matching_alternative->invocation_routes.empty());
        ASSERT_TRUE(matching_alternative->invocation_routes.front().call_occurrence);
        EXPECT_TRUE(std::ranges::contains(relation.support_occurrences,
                                          *matching_alternative->invocation_routes.front().call_occurrence));
        EXPECT_EQ(
            std::ranges::count_if(relation.support_occurrences,
                                  [&](std::uint32_t occurrence) { return semantic_call_sites.contains(occurrence); }),
            1U)
            << "Each MAY relation must retain its own caller callsite, not both sibling routes.";
    }
    EXPECT_EQ(exact_type_transfer_count, 2U)
        << "Each complete memory alternative must produce its own exact value-flow relation.";
    EXPECT_EQ(type_transfer_guards.size(), 2U)
        << "The exact transfers must preserve their mutually exclusive discriminator predicates.";
    EXPECT_EQ(type_transfer_contexts.size(), 2U)
        << "The exact transfers must retain the distinct caller contexts instead of a merged context.";
    std::set<std::uint32_t> float_requirement_contexts;
    std::size_t float_requirement_count{};
    for (const auto& evidence : model.type_evidence) {
        if (evidence.subject_occurrence != *writer_stored_value || evidence.kind != SemanticTypeKind::floating_point ||
            evidence.bit_width != 32U || evidence.bound_kind != SemanticTypeBoundKind::upper_requirement ||
            evidence.provenance_occurrence != joined_field_occurrence)
            continue;
        ++float_requirement_count;
        float_requirement_contexts.insert(evidence.context_id);
        EXPECT_EQ(evidence.strength, SemanticEvidenceStrength::may);
    }
    EXPECT_EQ(float_requirement_count, 2U)
        << "The post-join FLOAT_ADD use must reach the stored value through both guarded MAY routes.";
    EXPECT_EQ(float_requirement_contexts.size(), 2U)
        << "The two propagated type-use requirements must remain context-separated.";

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto decoded_fact = std::ranges::find_if((*decoded)->memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *payload_occurrence;
        });
    ASSERT_NE(decoded_fact, (*decoded)->memory_state_facts.end());
    for (const auto& alternative : state_fact->alternatives) {
        if (alternative.sources.front().source_operation_occurrence != *writer_store_occurrence)
            continue;
        const auto decoded_alternative =
            std::ranges::find_if(decoded_fact->alternatives, [&](const SemanticMemoryStateAlternative& candidate) {
                return candidate.sources.front().source_operation_occurrence == alternative.sources.front().source_operation_occurrence &&
                       candidate.invocation_routes.size() == alternative.invocation_routes.size() &&
                       !candidate.invocation_routes.empty() &&
                       candidate.invocation_routes.front().call_occurrence ==
                           alternative.invocation_routes.front().call_occurrence;
            });
        ASSERT_NE(decoded_alternative, decoded_fact->alternatives.end());
        ASSERT_TRUE(decoded_alternative->invocation_routes.front().caller_context_id);
        EXPECT_EQ(decoded_alternative->invocation_routes.front().caller_context_id,
                  alternative.invocation_routes.front().caller_context_id)
            << "The durable caller-context handle must survive snapshot round-trip unchanged.";
        EXPECT_EQ(decoded_alternative->invocation_routes.front().caller_guard_field_bindings,
                  alternative.invocation_routes.front().caller_guard_field_bindings)
            << "The predicate operand, field, and object-root proof must survive snapshot round-trip.";
    }
    EXPECT_EQ(std::ranges::count_if(decoded_fact->alternatives, [&](const auto& alternative) {
        return alternative.sources.front().source_operation_occurrence == *writer_store_occurrence &&
               alternative.invocation_routes.size() == 2U;
    }), 2U) << "Snapshot round-trip must retain both exact routes to the shared STORE.";
    const auto decoded_joined_fact =
        std::ranges::find_if((*decoded)->memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *joined_field_occurrence && fact.byte_offset == 4;
        });
    ASSERT_NE(decoded_joined_fact, (*decoded)->memory_state_facts.end());
    EXPECT_EQ(std::ranges::count_if(decoded_joined_fact->alternatives,
                                    [&](const auto& alternative) {
                                        return alternative.sources.front().source_operation_occurrence ==
                                                   *writer_store_occurrence &&
                                               alternative.invocation_routes.size() == 2U;
                                    }),
              2U)
        << "Snapshot round-trip must retain both source routes for the type-use LOAD too.";

    // Reject a corrupted context handle instead of letting a route point into another or nonexistent function scope.
    auto invalid_context_snapshot = *encoded;
    const auto context_property = invalid_context_snapshot.find("\"caller_context\":");
    ASSERT_NE(context_property, std::string::npos);
    const auto context_value_begin = context_property + std::string_view{"\"caller_context\":"}.size();
    const auto context_value_end = invalid_context_snapshot.find_first_of(",}", context_value_begin);
    ASSERT_NE(context_value_end, std::string::npos);
    invalid_context_snapshot.replace(context_value_begin, context_value_end - context_value_begin, "4294967295");
    EXPECT_FALSE(service->decode_snapshot(invalid_context_snapshot));

    // A malformed base-root proof must not let a caller guard attach to a value outside the durable occurrence table.
    auto invalid_guard_root_snapshot = *encoded;
    const auto root_property = invalid_guard_root_snapshot.find("\"base_root\":");
    ASSERT_NE(root_property, std::string::npos);
    const auto root_value_begin = root_property + std::string_view{"\"base_root\":"}.size();
    const auto root_value_end = invalid_guard_root_snapshot.find_first_of(",}", root_value_begin);
    ASSERT_NE(root_value_end, std::string::npos);
    invalid_guard_root_snapshot.replace(root_value_begin, root_value_end - root_value_begin, "4294967295");
    EXPECT_FALSE(service->decode_snapshot(invalid_guard_root_snapshot));

    verify_semantic_reports(
        *global_dfg, "GuardedSharedCalleeCallsiteMemoryRoutesRemainDistinct",
        "Mutually exclusive caller branches invoke the same relay and writer, which stores the same discriminator "
        "value on both routes. After the join, one load and FLOAT_ADD use must retain two separate guarded routes "
        "back to the writer value.",
        {{caller, caller_graph,
          "struct GuardedRecord { unsigned int type; unsigned int padding; unsigned int payload; "
          "unsigned int auxiliary; };\n"
          "float read_after_either(GuardedRecord *p, unsigned int salt) {\n"
          "    if (p->type == 1) relay_update(p, salt); else relay_update(p, salt);\n"
          "    // The fixture retains a payload LOAD to inspect a separate memory range.\n"
          "    (void)p->payload;\n"
          "    union { unsigned int bits; float value; } type_as_float;\n"
          "    type_as_float.bits = p->type;\n"
          "    return type_as_float.value + 1.0f;\n"
          "}"},
         {relay, relay_graph, "void relay_update(GuardedRecord *p, unsigned int salt) { update_type(p, salt); }"},
         {writer, writer_graph,
          "void update_type(GuardedRecord *p, unsigned int salt) { p->type = 2; p->auxiliary = salt; }"}},
        model,
        {"Both callsite routes point to one static writer STORE and remain separately queryable after the join.",
         "The two invocation guards retain their distinct caller branch conditions and address substitutions.",
         "Each route links the typed type-field predicate through the object argument and omits the unrelated scalar "
         "argument from memory-base evidence.",
         "The post-join FLOAT_ADD use reaches the writer's exact 32-bit stored value through two separate MAY "
         "ExactBits relations, each retaining its own target-qualified caller guard."},
        {},
        {"Equal source STORE identity does not collapse different invocation routes.",
         "The shared writer is not reported as one unconditional caller-memory fact.",
         "The two route contexts are not merged into one unguarded floating-point type requirement."},
        {},
        {GlobalDfgSliceOrigin{caller.function.key, *joined_field_access->content_value, false,
                              caller_graph->graph_version}},
        {}, std::numeric_limits<std::size_t>::max(), {}, true);
    const auto memory_type_transfer_span = std::ranges::find(
        spans.spans(), "class_recovery.interprocedural_memory_type_transfers", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(memory_type_transfer_span, spans.spans().end());
    const auto read_type_transfer_count = [&](std::string_view key) {
        const auto attribute = std::ranges::find(memory_type_transfer_span->attributes, key, &telemetry::Field::key);
        if (attribute == memory_type_transfer_span->attributes.end())
            return std::int64_t{-1};
        const auto* value = std::get_if<std::int64_t>(&attribute->value);
        return value ? *value : std::int64_t{-1};
    };
    EXPECT_GE(read_type_transfer_count(
                  "class_recovery.interprocedural_memory_type_transfer.accepted_guarded_alternative_count"),
              2)
        << "scanned_facts="
        << read_type_transfer_count("class_recovery.interprocedural_memory_type_transfer.scanned_fact_count")
        << ", scanned_alternatives="
        << read_type_transfer_count("class_recovery.interprocedural_memory_type_transfer.scanned_alternative_count")
        << ", candidates="
        << read_type_transfer_count("class_recovery.interprocedural_memory_type_transfer.candidate_count")
        << ", accepted="
        << read_type_transfer_count("class_recovery.interprocedural_memory_type_transfer.accepted_count")
        << ", rejected_route="
        << read_type_transfer_count("class_recovery.interprocedural_memory_type_transfer.rejected_route_count")
        << ", rejected_unconditionality="
        << read_type_transfer_count(
               "class_recovery.interprocedural_memory_type_transfer.rejected_unconditionality_count")
        << ", rejected_mapping="
        << read_type_transfer_count("class_recovery.interprocedural_memory_type_transfer.rejected_mapping_count")
        << ", rejected_source="
        << read_type_transfer_count("class_recovery.interprocedural_memory_type_transfer.rejected_source_count")
        << ", rejected_width="
        << read_type_transfer_count("class_recovery.interprocedural_memory_type_transfer.rejected_width_count");
    EXPECT_GE(read_type_transfer_count("class_recovery.interprocedural_memory_type_transfer.scanned_alternative_count"),
              2)
        << "The type-flow span exposes its bounded alternative work count.";
    EXPECT_GT(read_type_transfer_count(
                  "class_recovery.interprocedural_memory_type_transfer.rejected_memory_coordinate_count"),
              0)
        << "Type-flow telemetry records discriminator facts that describe a different field than the LOAD output.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.memory_state_invocation_route_count" &&
                       std::holds_alternative<std::int64_t>(attribute.value) &&
                       std::get<std::int64_t>(attribute.value) >= 4;
            });
    })) << "The aggregate span counts both call hops on each retained route.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.memory_state_invocation_typed_context_count" &&
                       std::holds_alternative<std::int64_t>(attribute.value) &&
                       std::get<std::int64_t>(attribute.value) >= 4;
            });
    })) << "Aggregate telemetry counts typed caller contexts without recording high-cardinality IDs.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.memory_state_invocation_guard_field_binding_count" &&
                       std::holds_alternative<std::int64_t>(attribute.value) &&
                       std::get<std::int64_t>(attribute.value) >= 2;
            });
    })) << "Aggregate telemetry reports the two independently checked caller guard-to-object proof links.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               (log.message == "Program Semantic Model build completed" ||
                log.message == "Program Semantic Model build has frontiers") &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "memory_state_invocation_guard_field_binding_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 2;
               });
    })) << "Structured build logs expose the independent caller guard-field-to-object links.";

    const auto memory_state_span = std::ranges::find(spans.spans(), "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(memory_state_span, spans.spans().end());
    const auto invocation_binding_span = std::ranges::find(
        spans.spans(), "class_recovery.memory_state_invocation_binding", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(invocation_binding_span, spans.spans().end());
    // The caller has two callsites to the same relay; the dense stamp must suppress the duplicate edge immediately.
    const auto read_memory_state_count = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find_if(
            memory_state_span->attributes, [&](const telemetry::Field& attribute) { return attribute.key == key; });
        if (field == memory_state_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    const auto read_invocation_binding_count = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find_if(invocation_binding_span->attributes,
            [&](const telemetry::Field& attribute) { return attribute.key == key; });
        if (field == invocation_binding_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    const auto candidate_rows = read_memory_state_count("class_recovery.memory_state.callee_candidate_row_count");
    const auto unique_edges = read_memory_state_count("class_recovery.memory_state.callee_edge_count");
    const auto duplicate_rows =
        read_memory_state_count("class_recovery.memory_state.callee_candidate_duplicate_row_count");
    const auto avoided_forward_rows =
        read_memory_state_count("class_recovery.memory_state.callee_membership_rows_avoided");
    const auto marker_bytes =
        read_memory_state_count("class_recovery.memory_state.callee_membership_marker_capacity_bytes");
    const auto avoided_entry_directory_rows = read_memory_state_count(
        "class_recovery.memory_state.function_entry_lookup.duplicate_directory_entries_avoided");
    const auto call_site_candidates =
        read_memory_state_count("class_recovery.memory_state.call_site_lookup.candidate_count");
    const auto call_site_index_rows =
        read_memory_state_count("class_recovery.memory_state.call_site_lookup.index_row_count");
    const auto call_site_duplicates =
        read_memory_state_count("class_recovery.memory_state.call_site_lookup.duplicate_rows_removed");
    const auto call_site_map_rows_avoided =
        read_memory_state_count("class_recovery.memory_state.call_site_lookup.map_rows_avoided");
    const auto call_site_index_capacity =
        read_memory_state_count("class_recovery.memory_state.call_site_lookup.vector_capacity_bytes_before_release");
    const auto indexed_call_argument_rows =
        read_invocation_binding_count("class_recovery.memory_state.invocation_binding.indexed_call_argument_rows");
    const auto callsite_range_lookups =
        read_invocation_binding_count("class_recovery.memory_state.invocation_binding.callsite_range_lookups");
    const auto candidate_rows_examined =
        read_invocation_binding_count("class_recovery.memory_state.invocation_binding.candidate_rows_examined");
    const auto invocation_index_capacity =
        read_invocation_binding_count("class_recovery.memory_state.invocation_binding.index_payload_capacity_bytes");
    ASSERT_TRUE(candidate_rows);
    ASSERT_TRUE(unique_edges);
    ASSERT_TRUE(duplicate_rows);
    ASSERT_TRUE(avoided_forward_rows);
    ASSERT_TRUE(marker_bytes);
    ASSERT_TRUE(avoided_entry_directory_rows);
    ASSERT_TRUE(call_site_candidates);
    ASSERT_TRUE(call_site_index_rows);
    ASSERT_TRUE(call_site_duplicates);
    ASSERT_TRUE(call_site_map_rows_avoided);
    ASSERT_TRUE(call_site_index_capacity);
    ASSERT_TRUE(indexed_call_argument_rows);
    ASSERT_TRUE(callsite_range_lookups);
    ASSERT_TRUE(candidate_rows_examined);
    ASSERT_TRUE(invocation_index_capacity);
    EXPECT_GE(*candidate_rows, 3)
        << "Both caller callsites and the relay-to-writer call must resolve a target candidate.";
    EXPECT_GT(*duplicate_rows, 0)
        << "The two caller callsites resolve to the same relay, which must appear once in reverse adjacency.";
    EXPECT_EQ(*unique_edges, 2)
        << "The three staged functions have exactly the caller-to-relay and relay-to-writer edges.";
    EXPECT_EQ(*duplicate_rows, *candidate_rows - *unique_edges);
    EXPECT_EQ(*avoided_forward_rows, *unique_edges);
    EXPECT_GE(*marker_bytes,
              static_cast<std::int64_t>(model.functions.size() * sizeof(std::size_t)));
    EXPECT_EQ(*avoided_entry_directory_rows, static_cast<std::int64_t>(model.functions.size()))
        << "The three unique function entries reuse the lifetime index instead of building a second directory.";
    const auto entry_lookup_strategy =
        std::ranges::find(memory_state_span->attributes, "class_recovery.memory_state.function_entry_lookup.strategy",
        &telemetry::Field::key);
    ASSERT_NE(entry_lookup_strategy, memory_state_span->attributes.end());
    const auto* entry_lookup_strategy_value = std::get_if<std::string>(&entry_lookup_strategy->value);
    ASSERT_NE(entry_lookup_strategy_value, nullptr);
    EXPECT_EQ(*entry_lookup_strategy_value, "reused_lifetime_address_index");
    const auto entry_lookup_released = std::ranges::find(
        memory_state_span->attributes, "class_recovery.memory_state.function_entry_lookup.released_after_use",
        &telemetry::Field::key);
    ASSERT_NE(entry_lookup_released, memory_state_span->attributes.end());
    const auto* entry_lookup_released_value = std::get_if<bool>(&entry_lookup_released->value);
    ASSERT_NE(entry_lookup_released_value, nullptr);
    EXPECT_TRUE(*entry_lookup_released_value)
        << "The shared address directory is released before memory field-query facts accumulate.";
    EXPECT_EQ(*call_site_candidates,
              static_cast<std::int64_t>(caller_graph->call_boundaries.size() +
                                        relay_graph->call_boundaries.size() +
                                        writer_graph->call_boundaries.size()));
    EXPECT_EQ(*call_site_index_rows, 3)
        << "The sorted borrowed index keeps one row per unique call-site ID in the three-function fixture.";
    EXPECT_EQ(*call_site_duplicates, 0);
    EXPECT_EQ(*call_site_map_rows_avoided, *call_site_index_rows)
        << "Every former tree-map row is replaced by one borrowed flat-index row.";
    EXPECT_GT(*call_site_index_capacity, 0);
    const auto call_site_strategy = std::ranges::find(
        memory_state_span->attributes, "class_recovery.memory_state.call_site_lookup.strategy",
        &telemetry::Field::key);
    ASSERT_NE(call_site_strategy, memory_state_span->attributes.end());
    const auto* call_site_strategy_value = std::get_if<std::string>(&call_site_strategy->value);
    ASSERT_NE(call_site_strategy_value, nullptr);
    EXPECT_EQ(*call_site_strategy_value, "occurrence_tiebroken_sorted_borrowed_string_views");
    const auto call_site_released =
        std::ranges::find(memory_state_span->attributes,
                          "class_recovery.memory_state.call_site_lookup.released_after_use",
        &telemetry::Field::key);
    ASSERT_NE(call_site_released, memory_state_span->attributes.end());
    const auto* call_site_released_value = std::get_if<bool>(&call_site_released->value);
    ASSERT_NE(call_site_released_value, nullptr);
    EXPECT_TRUE(*call_site_released_value)
        << "The borrowed callsite directory is released after all memory routes have been translated.";
    std::uint64_t expected_indexed_call_argument_rows{};
    for (const auto& relation : model.relations.views())
        expected_indexed_call_argument_rows +=
            relation.kind == SemanticRelationKind::call_argument && relation.boundary_occurrence &&
                    *relation.boundary_occurrence < model.occurrences.size()
                ? 1U : 0U;
    std::uint64_t expected_callsite_range_lookups{};
    std::uint64_t expected_candidate_rows_examined{};
    for (const auto& fact : model.memory_state_facts)
        for (const auto& alternative : fact.alternatives)
            for (const auto& route : alternative.invocation_routes) {
                if (!route.call_occurrence || *route.call_occurrence >= model.occurrences.size())
                    continue;
                ++expected_callsite_range_lookups;
                const bool exact_memory_range = route.caller_memory_base && route.callee_memory_base &&
                    route.caller_memory_base->size != 0U &&
                    route.caller_memory_base->size == route.callee_memory_base->size &&
                    route.caller_memory_offset && route.callee_memory_offset;
                if (!exact_memory_range || !route.binding_complete)
                    continue;
                expected_candidate_rows_examined += static_cast<std::uint64_t>(
                    std::ranges::count_if(model.relations.views(), [&](const auto& relation) {
                        return relation.kind == SemanticRelationKind::call_argument &&
                               relation.boundary_occurrence == route.call_occurrence;
                    }));
            }
    EXPECT_EQ(*indexed_call_argument_rows,
              static_cast<std::int64_t>(expected_indexed_call_argument_rows))
        << "The route binder indexes every durable call-argument row with a valid CALL boundary exactly once.";
    EXPECT_EQ(*callsite_range_lookups, static_cast<std::int64_t>(expected_callsite_range_lookups))
        << "Every valid retained call route performs one bounded CALL-boundary lookup.";
    EXPECT_EQ(*candidate_rows_examined, static_cast<std::int64_t>(expected_candidate_rows_examined))
        << "Candidate work is proportional to matching callsite arguments, not the whole relation table per route.";
    EXPECT_GE(*invocation_index_capacity,
              *indexed_call_argument_rows * static_cast<std::int64_t>(sizeof(std::uint32_t) * 2U));
    const auto invocation_lookup_strategy =
        std::ranges::find(invocation_binding_span->attributes,
        "class_recovery.memory_state.invocation_binding.lookup_strategy", &telemetry::Field::key);
    ASSERT_NE(invocation_lookup_strategy, invocation_binding_span->attributes.end());
    const auto* invocation_lookup_strategy_value = std::get_if<std::string>(&invocation_lookup_strategy->value);
    ASSERT_NE(invocation_lookup_strategy_value, nullptr);
    EXPECT_EQ(*invocation_lookup_strategy_value,
              "sorted_call_argument_boundary_range+indirect_target_occurrence_index");
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Bound memory-state callsite argument ranges")
            return false;
        const auto indexed_rows = std::ranges::find(log.fields, "indexed_call_argument_rows", &telemetry::Field::key);
        const auto lookups = std::ranges::find(log.fields, "callsite_range_lookups", &telemetry::Field::key);
        const auto candidates = std::ranges::find(log.fields, "candidate_rows_examined", &telemetry::Field::key);
        return indexed_rows != log.fields.end() && std::get_if<std::int64_t>(&indexed_rows->value) &&
               *std::get_if<std::int64_t>(&indexed_rows->value) == *indexed_call_argument_rows &&
               lookups != log.fields.end() && std::get_if<std::int64_t>(&lookups->value) &&
               *std::get_if<std::int64_t>(&lookups->value) == *callsite_range_lookups &&
               candidates != log.fields.end() && std::get_if<std::int64_t>(&candidates->value) &&
               *std::get_if<std::int64_t>(&candidates->value) == *candidate_rows_examined;
    })) << "The route-binding log mirrors the index build and bounded candidate-work counters.";
    EXPECT_TRUE(std::ranges::any_of(
        logs.logs(),
        [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Projected local and interprocedural field memory sources")
            return false;
        const auto field =
                std::ranges::find(log.fields, "callee_candidate_duplicate_row_count", &telemetry::Field::key);
        const auto avoided_entries = std::ranges::find(
            log.fields, "function_entry_lookup_duplicate_directory_entries_avoided", &telemetry::Field::key);
        const auto strategy =
                std::ranges::find(log.fields, "function_entry_lookup_strategy", &telemetry::Field::key);
        const auto callsite_strategy =
                std::ranges::find(log.fields, "call_site_occurrence_lookup_strategy", &telemetry::Field::key);
        const auto callsite_release =
                std::ranges::find(log.fields, "call_site_occurrence_lookup_released_after_use", &telemetry::Field::key);
        const auto callsite_rows =
                std::ranges::find(log.fields, "call_site_occurrence_lookup_index_row_count", &telemetry::Field::key);
        return field != log.fields.end() && std::get_if<std::int64_t>(&field->value) != nullptr &&
               *std::get_if<std::int64_t>(&field->value) == *duplicate_rows &&
               avoided_entries != log.fields.end() && std::get_if<std::int64_t>(&avoided_entries->value) != nullptr &&
               *std::get_if<std::int64_t>(&avoided_entries->value) == *avoided_entry_directory_rows &&
               strategy != log.fields.end() && std::get_if<std::string>(&strategy->value) != nullptr &&
               *std::get_if<std::string>(&strategy->value) == "reused_lifetime_address_index" &&
               callsite_strategy != log.fields.end() &&
               std::get_if<std::string>(&callsite_strategy->value) != nullptr &&
               *std::get_if<std::string>(&callsite_strategy->value) ==
                   "occurrence_tiebroken_sorted_borrowed_string_views" &&
               callsite_rows != log.fields.end() && std::get_if<std::int64_t>(&callsite_rows->value) != nullptr &&
               *std::get_if<std::int64_t>(&callsite_rows->value) == *call_site_index_rows &&
               callsite_release != log.fields.end() && std::get_if<bool>(&callsite_release->value) != nullptr &&
               *std::get_if<bool>(&callsite_release->value);
    })) << "The stage log must expose duplicate suppression, the reused address-index strategy, and the bounded "
           "callsite lookup result.";
}

/// Verifies STOREs in an intermediate callee and its leaf compose into one complete nested-call memory path.
/// The relay's outer bytes survive the leaf's middle-byte overwrite in one shared alternative.
TEST(ClassRecoveryMemoryStateIntegration, ComposesNestedCalleeStoreFragmentsAcrossRoute) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t caller_entry = 0x827000U;
    constexpr std::uint64_t relay_entry = 0x827800U;
    constexpr std::uint64_t writer_entry = 0x828000U;
    auto [caller, relay, writer] = interprocedural_memory_fragment_composition_fixture(
        caller_entry, relay_entry, writer_entry, **profile_result, false, false, true);

    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto relay_graph_result = global_dfg->build_function(relay);
    ASSERT_TRUE(relay_graph_result) << relay_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto& writer_graph = *writer_graph_result;
    const auto& relay_graph = *relay_graph_result;
    const auto& caller_graph = *caller_graph_result;
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    ASSERT_EQ(relay_graph->call_boundaries.size(), 1U);
    const auto caller_call = caller_graph->call_boundaries.front();
    const auto relay_call = relay_graph->call_boundaries.front();
    ASSERT_TRUE(global_dfg->update_call_targets(caller_call.id, {relay.function.key}, false));
    ASSERT_TRUE(global_dfg->update_call_targets(relay_call.id, {writer.function.key}, false));

    const auto caller_load = std::ranges::find_if(caller_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x104 && access.size_bytes == 4U;
        });
    ASSERT_NE(caller_load, caller_graph->memory_accesses.end());
    const auto relay_seed_store = find_graph_operation(*relay_graph, PcodeOpcode::store);
    const auto writer_store = find_graph_operation(*writer_graph, PcodeOpcode::store);
    ASSERT_NE(relay_seed_store, nullptr);
    ASSERT_NE(writer_store, nullptr);
    GlobalDfgLocation memory_query{StorageLocation{"unique", 0U, caller_load->size_bytes},
                                   true, caller_load->memory_space};
    memory_query.memory_base = caller_load->normalized_base;
    memory_query.memory_offset = caller_load->normalized_offset;
    const auto raw_memory = global_dfg->resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{caller_load->operation, GlobalDfgPointPosition::before,
                              caller_graph->graph_version},
        memory_query);
    ASSERT_TRUE(raw_memory) << raw_memory.error().message;
    ASSERT_FALSE(raw_memory->has_unresolved_remainder) << raw_memory->incomplete_reason;
    ASSERT_EQ(raw_memory->alternatives.size(), 1U);
    const auto& raw_alternative = raw_memory->alternatives.front();
    ASSERT_EQ(raw_alternative.value.memory_components.size(), 3U);
    ASSERT_EQ(raw_alternative.call_context_guards.size(), 2U);
    EXPECT_EQ(raw_alternative.value.memory_components[0].destination_byte_offset, 0U);
    EXPECT_EQ(raw_alternative.value.memory_components[0].size_bytes, 1U);
    EXPECT_EQ(raw_alternative.value.memory_components[1].destination_byte_offset, 1U);
    EXPECT_EQ(raw_alternative.value.memory_components[1].size_bytes, 2U);
    EXPECT_EQ(raw_alternative.value.memory_components[2].destination_byte_offset, 3U);
    EXPECT_EQ(raw_alternative.value.memory_components[2].size_bytes, 1U);
    EXPECT_EQ(raw_alternative.value.memory_components[0].source_store->id, relay_seed_store->id);
    EXPECT_EQ(raw_alternative.value.memory_components[1].source_store->id, writer_store->id);
    EXPECT_EQ(raw_alternative.value.memory_components[2].source_store->id, relay_seed_store->id);

    const auto model_result = service->build(*global_dfg, "interprocedural-memory-fragment-composition-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto load_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_load->operation);
    const auto relay_store_occurrence =
        find_model_occurrence(model, relay.function.key, SemanticNodeKind::operation, relay_seed_store->id);
    const auto leaf_store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(relay_store_occurrence);
    ASSERT_TRUE(leaf_store_occurrence);
    const auto caller_load_operation =
        std::ranges::find(caller_graph->operations, caller_load->operation, &GlobalDfgOperation::id);
    ASSERT_NE(caller_load_operation, caller_graph->operations.end());
    ASSERT_TRUE(caller_load_operation->output);
    const auto load_value_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::value, *caller_load_operation->output);
    const auto relay_source_value_occurrence =
        find_model_occurrence(model, relay.function.key, SemanticNodeKind::value, relay_seed_store->inputs[2U]);
    const auto leaf_source_value_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::value, writer_store->inputs[2U]);
    ASSERT_TRUE(load_value_occurrence);
    ASSERT_TRUE(relay_source_value_occurrence);
    ASSERT_TRUE(leaf_source_value_occurrence);
    const auto state_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence;
        });
    ASSERT_NE(state_fact, model.memory_state_facts.end()) << describe_memory_state_facts(model);
    ASSERT_TRUE(state_fact->complete);
    ASSERT_EQ(state_fact->strength, SemanticEvidenceStrength::must);
    ASSERT_EQ(state_fact->alternatives.size(), 1U);
    const auto& alternative = state_fact->alternatives.front();
    ASSERT_EQ(alternative.sources.size(), 2U)
        << "The two callee STOREs must remain source rows on one path alternative.";
    ASSERT_EQ(alternative.strength, SemanticEvidenceStrength::must);
    EXPECT_EQ(alternative.constant_value, std::optional<std::uint64_t>{0x55aabb88U});
    const auto relay_source = std::ranges::find(alternative.sources, *relay_store_occurrence,
                                                &SemanticMemoryStateSourceFragment::source_operation_occurrence);
    const auto leaf_source = std::ranges::find(alternative.sources, *leaf_store_occurrence,
                                               &SemanticMemoryStateSourceFragment::source_operation_occurrence);
    ASSERT_NE(relay_source, alternative.sources.end());
    ASSERT_NE(leaf_source, alternative.sources.end());
    EXPECT_EQ(relay_source->source_bit_mappings,
              (std::vector<SemanticMemoryValueBitMapping>{{{0U, 8U}, {0U, 8U}},
                                                          {{24U, 32U}, {24U, 32U}}}));
    EXPECT_EQ(leaf_source->source_bit_mappings,
              (std::vector<SemanticMemoryValueBitMapping>{{{0U, 16U}, {8U, 24U}}}));
    /// Reconstructs the legacy per-STORE context list directly from original field rows as an independent oracle.
    /// @param operation_occurrence Durable occurrence ID of the STORE whose local contexts must be retained.
    /// @return Ascending unique original write-context IDs, excluding caller-projected field copies.
    /// @sideeffects None; this test oracle reads only the completed semantic model.
    const auto expected_original_store_contexts = [&](std::uint32_t operation_occurrence) {
        std::vector<std::uint32_t> contexts;
        for (const auto& field : model.fields) {
            if (field.is_write && !field.projection_source_field && !field.projection_call_occurrence &&
                field.operation_occurrence == operation_occurrence)
                contexts.push_back(field.context_id);
        }
        std::ranges::sort(contexts);
        contexts.erase(std::unique(contexts.begin(), contexts.end()), contexts.end());
        return contexts;
    };
    EXPECT_EQ(relay_source->context_ids, expected_original_store_contexts(*relay_store_occurrence));
    EXPECT_EQ(leaf_source->context_ids, expected_original_store_contexts(*leaf_store_occurrence));
    ASSERT_TRUE(alternative.invocation_routes_complete);
    ASSERT_EQ(alternative.invocation_routes.size(), 2U);
    const auto caller_call_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_call.operation);
    const auto relay_call_occurrence =
        find_model_occurrence(model, relay.function.key, SemanticNodeKind::operation, relay_call.operation);
    ASSERT_TRUE(caller_call_occurrence);
    ASSERT_TRUE(relay_call_occurrence);
    EXPECT_EQ(alternative.invocation_routes.front().call_occurrence, caller_call_occurrence);
    EXPECT_EQ(alternative.invocation_routes.back().call_occurrence, relay_call_occurrence);
    EXPECT_TRUE(std::ranges::all_of(alternative.invocation_routes, [](const auto& route) {
        return route.binding_complete && route.caller_context_id.has_value();
    }));

    using TransferSignature =
        std::tuple<std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t>;
    std::vector<TransferSignature> memory_type_transfers;
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::exact_bits ||
            relation.transformation != SemanticTransformationKind::memory_load ||
            relation.boundary_occurrence != *load_occurrence || !relation.source_bits || !relation.destination_bits)
            continue;
        memory_type_transfers.emplace_back(relation.source_occurrence, relation.source_bits->begin_bit,
                                           relation.source_bits->end_bit, relation.destination_occurrence,
                                           relation.destination_bits->begin_bit, relation.destination_bits->end_bit);
    }
    std::ranges::sort(memory_type_transfers);
    std::ostringstream memory_type_transfer_diagnostics;
    if (const auto span = std::ranges::find(spans.spans(), "class_recovery.interprocedural_memory_type_transfers",
                                           &telemetry::CapturedSpanRecord::name);
        span != spans.spans().end()) {
        for (const auto& attribute : span->attributes) {
            if (const auto value = std::get_if<std::int64_t>(&attribute.value))
                memory_type_transfer_diagnostics << attribute.key << '=' << *value << "; ";
        }
    }
    EXPECT_EQ(memory_type_transfers, (std::vector<TransferSignature>{
                                         {*leaf_source_value_occurrence, 0U, 16U, *load_value_occurrence, 8U, 24U},
                                         {*relay_source_value_occurrence, 0U, 8U, *load_value_occurrence, 0U, 8U},
                                         {*relay_source_value_occurrence, 24U, 32U, *load_value_occurrence, 24U, 32U}}))
        << "Each STORE fragment must remain an exact partial range of the loaded logical dword. Transfer counters: "
        << memory_type_transfer_diagnostics.str();

    const std::array expected_typed_fragments{
        std::tuple{*relay_source_value_occurrence, SemanticBitRange{0U, 8U}, 0U},
        std::tuple{*relay_source_value_occurrence, SemanticBitRange{24U, 32U}, 24U},
        std::tuple{*leaf_source_value_occurrence, SemanticBitRange{0U, 16U}, 8U}};
    for (const auto& [source_value, source_bits, logical_view_begin] : expected_typed_fragments) {
        const auto fragment_type = std::ranges::find_if(model.type_evidence, [&](const auto& evidence) {
            return evidence.subject_occurrence == source_value && evidence.kind == SemanticTypeKind::integer &&
                   evidence.bit_width == 32U && evidence.has_explicit_subject_bits() &&
                   evidence.subject_bits == source_bits && evidence.has_logical_view_anchor() &&
                   evidence.logical_view_anchor_occurrence == *load_value_occurrence &&
                   evidence.logical_view_begin_bit == logical_view_begin &&
                   evidence.bound_kind == SemanticTypeBoundKind::upper_requirement;
        });
        ASSERT_NE(fragment_type, model.type_evidence.end())
            << "The caller's 32-bit integer use must be projected to each STORE source with its original logical bit "
               "coordinates.";
        EXPECT_NE(fragment_type->strength, SemanticEvidenceStrength::unknown);
    }
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.value_type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.type_transfer_logical_view_derived_evidence_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               });
    })) << "At least one type-transfer pass must report projected rows with logical-view coordinates.";

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":58"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ((*decoded)->memory_state_facts, model.memory_state_facts)
        << "Serialization must preserve one alternative, two STORE sources, and the shared two-hop route.";
    EXPECT_TRUE(std::ranges::any_of((*decoded)->type_evidence, [&](const auto& evidence) {
        return evidence.subject_occurrence == *leaf_source_value_occurrence && evidence.bit_width == 32U &&
               evidence.has_logical_view_anchor() &&
               evidence.logical_view_anchor_occurrence == *load_value_occurrence &&
               evidence.logical_view_begin_bit == 8U && evidence.subject_bits == SemanticBitRange{0U, 16U};
    })) << "Snapshot round-trips must preserve both carrier and logical-view coordinates.";

    verify_semantic_reports(
        *global_dfg, "InterproceduralMemoryFragmentsComposeOneRead",
        "The relay writes a dword, and the nested leaf overwrites its middle two bytes. The post-call dword LOAD is "
        "one path whose relay and leaf STORE fragments jointly supply all bytes; an integer add consumes the loaded "
        "value so type-use traversal must preserve the three fragment-to-dword bit views.",
        {{caller, caller_graph,
          "unsigned int read_after_partial_update(void) {\n"
          "    Record local;\n"
          "    Record *p = &local;\n"
          "    relay_update(p);\n"
          "    unsigned int value = *(unsigned int *)((unsigned char *)p + 4);\n"
          "    return value + 1;\n"
          "}"},
         {relay, relay_graph,
          "void relay_update(Record *p) {\n"
          "    *(unsigned int *)((unsigned char *)p + 4) = 0x55667788;\n"
          "    write_middle_bytes((unsigned char *)p + 0x10);\n"
          "}"},
         {writer, writer_graph,
          "void write_middle_bytes(unsigned char *adjusted) {\n"
          "    *(unsigned short *)(adjusted - 0x0b) = 0xaabb;\n"
          "}"}},
        model,
        {"The raw resolver returns one complete memory alternative with byte components from two STORE operations.",
         "Class Recovery retains one source fragment for each contributing callee: relay bytes 0 and 3, and leaf "
         "bytes 1-2.",
         "The 32-bit constant is reconstructed from exact little-endian bit mappings, and both call hops remain "
         "bound.",
         "An integer use of the loaded dword propagates backward to three exact source ranges, each labeled with its "
         "logical [0,32) LOAD view and original destination-bit interval."},
        {"The relay STORE contributes source bits [0,8) to memory [0,8) and [24,32) to [24,32).",
         "The leaf STORE contributes source bits [0,16) to memory [8,24)."},
        {"The three fragments are represented as three mutually exclusive memory alternatives.",
         "The computed memory value is called an exact COPY instead of retaining its bit-range composition.",
         "The relay or writer call route is omitted from the composed memory result.",
         "A partial source fragment is described as if its STORE operand itself were a full 32-bit scalar."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);

    const auto build_span = std::ranges::find_if(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build";
    });
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.memory_state_composed_alternative_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) > 0;
    })) << "The aggregate build span reports the bounded count of composed current-memory paths.";
    const auto memory_state_span = std::ranges::find(spans.spans(), "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(memory_state_span, spans.spans().end());
    const auto read_lookup_count = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find_if(
            memory_state_span->attributes, [&](const telemetry::Field& candidate) { return candidate.key == key; });
        if (attribute == memory_state_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&attribute->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    const auto memory_writer_release_span = std::ranges::find(
        spans.spans(), "class_recovery.release_consumed_memory_writer_adjacency",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(memory_writer_release_span, spans.spans().end());
    /// Reads a signed count from the captured lifecycle span and rejects absent or mistyped telemetry.
    /// @param key Exact release attribute expected on the memory-writer adjacency span.
    /// @return The integer attribute value, or no value when capture omitted or mistyped the field.
    const auto memory_writer_attribute = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find_if(memory_writer_release_span->attributes,
            [&](const telemetry::Field& candidate) { return candidate.key == key; });
        if (attribute == memory_writer_release_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&attribute->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    const auto memory_writer_edge_count =
        memory_writer_attribute("class_recovery.memory_writer_adjacency_release.reverse_edge_count");
    const auto memory_writer_estimated_capacity =
        memory_writer_attribute("class_recovery.memory_writer_adjacency_release.estimated_capacity_bytes");
    const auto memory_writer_remaining_slots =
        memory_writer_attribute("class_recovery.memory_writer_adjacency_release.remaining_function_slot_count");
    const auto memory_writer_remaining_edges =
        memory_writer_attribute("class_recovery.memory_writer_adjacency_release.remaining_reverse_edge_count");
    const auto memory_writer_remaining_summaries =
        memory_writer_attribute("class_recovery.memory_writer_adjacency_release.remaining_summary_slot_count");
    ASSERT_TRUE(memory_writer_edge_count);
    ASSERT_TRUE(memory_writer_estimated_capacity);
    ASSERT_TRUE(memory_writer_remaining_slots);
    ASSERT_TRUE(memory_writer_remaining_edges);
    ASSERT_TRUE(memory_writer_remaining_summaries);
    EXPECT_EQ(*memory_writer_edge_count, 2)
        << "The two direct calls must survive reverse propagation before their temporary adjacency is released.";
    EXPECT_GT(*memory_writer_estimated_capacity, 0);
    EXPECT_EQ(*memory_writer_remaining_slots, 0);
    EXPECT_EQ(*memory_writer_remaining_edges, 0);
    EXPECT_EQ(*memory_writer_remaining_summaries, 0);
    const auto may_write_functions =
        memory_writer_attribute("class_recovery.memory_writer_adjacency_release.may_write_function_count");
    const auto worklist_entries_at_release =
        memory_writer_attribute("class_recovery.memory_writer_adjacency_release.worklist_entry_count_at_release");
    ASSERT_TRUE(may_write_functions);
    ASSERT_TRUE(worklist_entries_at_release);
    EXPECT_EQ(*may_write_functions, 3);
    EXPECT_EQ(*worklist_entries_at_release, 0);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Released memory-writer propagation adjacency")
            return false;
        const auto edges = std::ranges::find(log.fields, "reverse_edge_count", &telemetry::Field::key);
        const auto remaining = std::ranges::find(log.fields, "remaining_reverse_edge_count", &telemetry::Field::key);
        const auto last_consumer = std::ranges::find(log.fields, "last_consumer", &telemetry::Field::key);
        return edges != log.fields.end() && std::get_if<std::int64_t>(&edges->value) != nullptr &&
               *std::get_if<std::int64_t>(&edges->value) == *memory_writer_edge_count &&
               remaining != log.fields.end() && std::get_if<std::int64_t>(&remaining->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining->value) == *memory_writer_remaining_edges &&
               last_consumer != log.fields.end() && std::get_if<std::string>(&last_consumer->value) != nullptr &&
               *std::get_if<std::string>(&last_consumer->value) == "transitive_memory_writer_effect_propagation";
    })) << "The release log must match the measured edge count and its last-consumer boundary.";
    const auto store_summary_release_span = std::ranges::find(
        spans.spans(), "class_recovery.release_consumed_store_address_summaries",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(store_summary_release_span, spans.spans().end());
    /// Reads an integer store-summary release metric and rejects missing or mistyped telemetry.
    /// @param key Exact release attribute required by the local-store summary checks.
    /// @return The integer value captured on the release span, or no value if it is absent or mistyped.
    const auto store_summary_attribute = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find_if(store_summary_release_span->attributes,
            [&](const telemetry::Field& candidate) { return candidate.key == key; });
        if (attribute == store_summary_release_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&attribute->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    const auto store_summary_spaces =
        store_summary_attribute("class_recovery.store_address_summary_release.store_space_entry_count");
    const auto store_summary_ranges =
        store_summary_attribute("class_recovery.store_address_summary_release.exact_range_row_count");
    const auto store_summary_unknown_spaces =
        store_summary_attribute("class_recovery.store_address_summary_release.unknown_store_space_entry_count");
    const auto store_summary_unscoped_writers =
        store_summary_attribute("class_recovery.store_address_summary_release.unscoped_store_function_count");
    const auto store_summary_local_writers =
        store_summary_attribute("class_recovery.store_address_summary_release.local_store_function_count");
    const auto store_summary_interprocedural_writers =
        store_summary_attribute("class_recovery.store_address_summary_release.interprocedural_writer_function_count");
    const auto store_summary_bytes =
        store_summary_attribute("class_recovery.store_address_summary_release.estimated_staging_bytes");
    const auto store_summary_function_bytes =
        store_summary_attribute("class_recovery.store_address_summary_release.function_directory_bytes");
    const auto store_summary_space_bytes =
        store_summary_attribute("class_recovery.store_address_summary_release.address_space_directory_bytes");
    const auto store_summary_range_bytes =
        store_summary_attribute("class_recovery.store_address_summary_release.byte_range_directory_bytes");
    const auto store_summary_flag_bytes =
        store_summary_attribute("class_recovery.store_address_summary_release.interprocedural_flag_bytes");
    const auto store_summary_sort_scratch_bytes =
        store_summary_attribute("class_recovery.store_address_summary_release.sort_scratch_peak_bytes");
    const auto store_summary_remaining =
        store_summary_attribute("class_recovery.store_address_summary_release.remaining_slot_count");
    ASSERT_TRUE(store_summary_spaces);
    ASSERT_TRUE(store_summary_ranges);
    ASSERT_TRUE(store_summary_unknown_spaces);
    ASSERT_TRUE(store_summary_unscoped_writers);
    ASSERT_TRUE(store_summary_local_writers);
    ASSERT_TRUE(store_summary_interprocedural_writers);
    ASSERT_TRUE(store_summary_bytes);
    ASSERT_TRUE(store_summary_function_bytes);
    ASSERT_TRUE(store_summary_space_bytes);
    ASSERT_TRUE(store_summary_range_bytes);
    ASSERT_TRUE(store_summary_flag_bytes);
    ASSERT_TRUE(store_summary_sort_scratch_bytes);
    ASSERT_TRUE(store_summary_remaining);
    EXPECT_GT(*store_summary_spaces, 0);
    EXPECT_TRUE(*store_summary_ranges > 0 || *store_summary_unknown_spaces > 0 ||
                *store_summary_unscoped_writers > 0)
        << "The nonempty writer fixture must publish either an exact range or a conservative address-space summary.";
    EXPECT_GT(*store_summary_local_writers, 0);
    EXPECT_EQ(*store_summary_interprocedural_writers, 2)
        << "Only the caller and relay have an interprocedural writer; the leaf writes its own memory directly.";
    EXPECT_GT(*store_summary_bytes, 0);
    EXPECT_GT(*store_summary_function_bytes, 0);
    EXPECT_GT(*store_summary_space_bytes, 0);
    EXPECT_GT(*store_summary_range_bytes, 0);
    EXPECT_EQ(*store_summary_bytes, *store_summary_function_bytes + *store_summary_space_bytes +
                                        *store_summary_range_bytes + *store_summary_flag_bytes);
    EXPECT_GT(*store_summary_sort_scratch_bytes, 0);
    EXPECT_EQ(*store_summary_remaining, 0);
    const auto store_summary_last_consumer =
        std::ranges::find(store_summary_release_span->attributes,
                          "class_recovery.store_address_summary_release.last_consumer",
        &telemetry::Field::key);
    ASSERT_NE(store_summary_last_consumer, store_summary_release_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(store_summary_last_consumer->value));
    EXPECT_EQ(std::get<std::string>(store_summary_last_consumer->value), "field_memory_source_candidate_filter");
    const auto store_summary_strategy =
        std::ranges::find(store_summary_release_span->attributes,
                          "class_recovery.store_address_summary_release.strategy",
        &telemetry::Field::key);
    ASSERT_NE(store_summary_strategy, store_summary_release_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(store_summary_strategy->value));
    EXPECT_EQ(std::get<std::string>(store_summary_strategy->value), "sorted_flat_function_space_ranges");
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Released consumed local STORE address summaries")
            return false;
        const auto spaces = std::ranges::find(log.fields, "store_space_entry_count", &telemetry::Field::key);
        const auto estimated = std::ranges::find(log.fields, "estimated_staging_bytes", &telemetry::Field::key);
        const auto remaining = std::ranges::find(log.fields, "remaining_slot_count", &telemetry::Field::key);
        const auto last_consumer = std::ranges::find(log.fields, "last_consumer", &telemetry::Field::key);
        const auto strategy = std::ranges::find(log.fields, "strategy", &telemetry::Field::key);
        const auto estimate_scope = std::ranges::find(log.fields, "estimate_scope", &telemetry::Field::key);
        const auto range_bytes = std::ranges::find(log.fields, "byte_range_directory_bytes", &telemetry::Field::key);
        const auto sort_scratch = std::ranges::find(log.fields, "sort_scratch_peak_bytes", &telemetry::Field::key);
        return spaces != log.fields.end() && std::get_if<std::int64_t>(&spaces->value) != nullptr &&
               *std::get_if<std::int64_t>(&spaces->value) == *store_summary_spaces &&
               estimated != log.fields.end() && std::get_if<std::int64_t>(&estimated->value) != nullptr &&
               *std::get_if<std::int64_t>(&estimated->value) == *store_summary_bytes &&
               remaining != log.fields.end() && std::get_if<std::int64_t>(&remaining->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining->value) == *store_summary_remaining &&
               last_consumer != log.fields.end() && std::get_if<std::string>(&last_consumer->value) != nullptr &&
               *std::get_if<std::string>(&last_consumer->value) == "field_memory_source_candidate_filter" &&
               strategy != log.fields.end() && std::get_if<std::string>(&strategy->value) != nullptr &&
               *std::get_if<std::string>(&strategy->value) == "sorted_flat_function_space_ranges" &&
               range_bytes != log.fields.end() && std::get_if<std::int64_t>(&range_bytes->value) != nullptr &&
               *std::get_if<std::int64_t>(&range_bytes->value) == *store_summary_range_bytes &&
               sort_scratch != log.fields.end() && std::get_if<std::int64_t>(&sort_scratch->value) != nullptr &&
               *std::get_if<std::int64_t>(&sort_scratch->value) == *store_summary_sort_scratch_bytes &&
               estimate_scope != log.fields.end() && std::get_if<std::string>(&estimate_scope->value) != nullptr &&
               *std::get_if<std::string>(&estimate_scope->value) ==
                   "flat_vector_capacities_and_interprocedural_boolean_bits_excludes_allocator_metadata_and_shared_"
                   "space_pool";
    })) << "The lifecycle log must mirror the span after all local STORE summary rows are released.";
    const auto callsite_candidates = read_lookup_count("class_recovery.memory_state.call_site_lookup.candidate_count");
    const auto callsite_rows = read_lookup_count("class_recovery.memory_state.call_site_lookup.index_row_count");
    const auto callsite_matches = read_lookup_count("class_recovery.memory_state.call_site_lookup.route_match_count");
    const auto callsite_misses = read_lookup_count("class_recovery.memory_state.call_site_lookup.route_miss_count");
    const auto callsite_capacity =
        read_lookup_count("class_recovery.memory_state.call_site_lookup.vector_capacity_bytes_before_release");
    const auto store_context_candidates =
        read_lookup_count("class_recovery.memory_state.store_context_index.candidate_row_count");
    const auto store_context_rows =
        read_lookup_count("class_recovery.memory_state.store_context_index.index_row_count");
    const auto store_context_duplicates =
        read_lookup_count("class_recovery.memory_state.store_context_index.duplicate_rows_removed");
    const auto store_context_map_nodes_avoided =
        read_lookup_count("class_recovery.memory_state.store_context_index.map_node_rows_avoided");
    const auto store_context_capacity =
        read_lookup_count("class_recovery.memory_state.store_context_index.vector_capacity_bytes_before_release");
    const auto store_context_lookup_queries =
        read_lookup_count("class_recovery.memory_state.store_context_index.lookup_query_count");
    const auto store_context_lookup_hits =
        read_lookup_count("class_recovery.memory_state.store_context_index.lookup_hit_count");
    const auto store_context_lookup_misses =
        read_lookup_count("class_recovery.memory_state.store_context_index.lookup_miss_count");
    ASSERT_TRUE(callsite_candidates);
    ASSERT_TRUE(callsite_rows);
    ASSERT_TRUE(callsite_matches);
    ASSERT_TRUE(callsite_misses);
    ASSERT_TRUE(callsite_capacity);
    ASSERT_TRUE(store_context_candidates);
    ASSERT_TRUE(store_context_rows);
    ASSERT_TRUE(store_context_duplicates);
    ASSERT_TRUE(store_context_map_nodes_avoided);
    ASSERT_TRUE(store_context_capacity);
    ASSERT_TRUE(store_context_lookup_queries);
    ASSERT_TRUE(store_context_lookup_hits);
    ASSERT_TRUE(store_context_lookup_misses);
    EXPECT_EQ(*callsite_candidates, 2);
    EXPECT_EQ(*callsite_rows, 2);
    EXPECT_EQ(*callsite_matches, 2)
        << "The one complete two-hop resolver route must bind both call IDs through the borrowed index.";
    EXPECT_EQ(*callsite_misses, 0);
    EXPECT_GT(*callsite_capacity, 0);
    std::set<std::pair<std::uint32_t, std::uint32_t>> expected_store_context_pairs;
    std::set<std::uint32_t> expected_store_context_operations;
    std::uint64_t expected_store_context_candidates{};
    for (const auto& field : model.fields) {
        if (!field.is_write || field.projection_source_field || field.projection_call_occurrence)
            continue;
        ++expected_store_context_candidates;
        expected_store_context_pairs.emplace(field.operation_occurrence, field.context_id);
        expected_store_context_operations.insert(field.operation_occurrence);
    }
    EXPECT_EQ(*store_context_candidates, static_cast<std::int64_t>(expected_store_context_candidates));
    EXPECT_EQ(*store_context_rows, static_cast<std::int64_t>(expected_store_context_pairs.size()));
    EXPECT_EQ(*store_context_duplicates,
              *store_context_candidates - *store_context_rows);
    EXPECT_EQ(*store_context_map_nodes_avoided,
              static_cast<std::int64_t>(expected_store_context_operations.size()));
    EXPECT_GT(*store_context_capacity, 0);
    EXPECT_GE(*store_context_lookup_queries, 2);
    EXPECT_GE(*store_context_lookup_hits, 2)
        << "The two memory source STOREs must retain their original local context rows.";
    EXPECT_LE(*store_context_lookup_hits + *store_context_lookup_misses, *store_context_lookup_queries);
    const auto store_context_strategy =
        std::ranges::find(memory_state_span->attributes, "class_recovery.memory_state.store_context_index.strategy",
        &telemetry::Field::key);
    ASSERT_NE(store_context_strategy, memory_state_span->attributes.end());
    const auto* store_context_strategy_value = std::get_if<std::string>(&store_context_strategy->value);
    ASSERT_NE(store_context_strategy_value, nullptr);
    EXPECT_EQ(*store_context_strategy_value, "sorted_flat_operation_context_pairs");
    const auto store_context_released =
        std::ranges::find(memory_state_span->attributes,
                          "class_recovery.memory_state.store_context_index.released_after_use",
        &telemetry::Field::key);
    ASSERT_NE(store_context_released, memory_state_span->attributes.end());
    const auto* store_context_released_value = std::get_if<bool>(&store_context_released->value);
    ASSERT_NE(store_context_released_value, nullptr);
    EXPECT_TRUE(*store_context_released_value);
    const auto callsite_strategy = std::ranges::find(
        memory_state_span->attributes, "class_recovery.memory_state.call_site_lookup.strategy",
        &telemetry::Field::key);
    ASSERT_NE(callsite_strategy, memory_state_span->attributes.end());
    const auto* callsite_strategy_value = std::get_if<std::string>(&callsite_strategy->value);
    ASSERT_NE(callsite_strategy_value, nullptr);
    EXPECT_EQ(*callsite_strategy_value, "occurrence_tiebroken_sorted_borrowed_string_views");
    const auto callsite_released =
        std::ranges::find(memory_state_span->attributes,
                          "class_recovery.memory_state.call_site_lookup.released_after_use",
        &telemetry::Field::key);
    ASSERT_NE(callsite_released, memory_state_span->attributes.end());
    const auto* callsite_released_value = std::get_if<bool>(&callsite_released->value);
    ASSERT_NE(callsite_released_value, nullptr);
    EXPECT_TRUE(*callsite_released_value);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Projected local and interprocedural field memory sources")
            return false;
        const auto matches =
            std::ranges::find(log.fields, "call_site_occurrence_lookup_route_match_count", &telemetry::Field::key);
        const auto misses =
            std::ranges::find(log.fields, "call_site_occurrence_lookup_route_miss_count", &telemetry::Field::key);
        const auto context_hits =
            std::ranges::find(log.fields, "store_context_index_lookup_hit_count", &telemetry::Field::key);
        const auto context_misses =
            std::ranges::find(log.fields, "store_context_index_lookup_miss_count", &telemetry::Field::key);
        const auto context_strategy =
            std::ranges::find(log.fields, "store_context_index_strategy", &telemetry::Field::key);
        const auto context_release =
            std::ranges::find(log.fields, "store_context_index_released_after_use", &telemetry::Field::key);
        return matches != log.fields.end() && std::get_if<std::int64_t>(&matches->value) != nullptr &&
               *std::get_if<std::int64_t>(&matches->value) == *callsite_matches &&
               misses != log.fields.end() && std::get_if<std::int64_t>(&misses->value) != nullptr &&
               *std::get_if<std::int64_t>(&misses->value) == *callsite_misses &&
               context_hits != log.fields.end() && std::get_if<std::int64_t>(&context_hits->value) != nullptr &&
               *std::get_if<std::int64_t>(&context_hits->value) == *store_context_lookup_hits &&
               context_misses != log.fields.end() &&
               std::get_if<std::int64_t>(&context_misses->value) != nullptr &&
               *std::get_if<std::int64_t>(&context_misses->value) == *store_context_lookup_misses &&
               context_strategy != log.fields.end() &&
               std::get_if<std::string>(&context_strategy->value) != nullptr &&
               *std::get_if<std::string>(&context_strategy->value) == "sorted_flat_operation_context_pairs" &&
               context_release != log.fields.end() && std::get_if<bool>(&context_release->value) != nullptr &&
               *std::get_if<bool>(&context_release->value);
    })) << "The completion log must match both memory-route and STORE-context index results.";

    // Each route hop already owns its typed context ID, so the temporary callsite-to-context map should be empty
    // before later whole-model role indexes are built.
    const auto captured_release_spans = spans.spans();
    const auto invocation_context_release =
        std::ranges::find(captured_release_spans, "class_recovery.release_memory_route_callsite_contexts",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(invocation_context_release, captured_release_spans.end());
    const auto context_directory_entries =
        std::ranges::find(invocation_context_release->attributes,
                          "class_recovery.memory_route_context_release.entry_count",
        &telemetry::Field::key);
    ASSERT_NE(context_directory_entries, invocation_context_release->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(context_directory_entries->value));
    EXPECT_EQ(std::get<std::int64_t>(context_directory_entries->value), 2)
        << "The two-hop memory route contributes one unique callsite-context entry per hop.";
    const auto context_directory_bytes = std::ranges::find(
        invocation_context_release->attributes,
        "class_recovery.memory_route_context_release.estimated_payload_bytes", &telemetry::Field::key);
    ASSERT_NE(context_directory_bytes, invocation_context_release->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(context_directory_bytes->value));
    EXPECT_GT(std::get<std::int64_t>(context_directory_bytes->value), 0);
    const auto context_directory_remainder =
        std::ranges::find(invocation_context_release->attributes,
        "class_recovery.memory_route_context_release.remaining_entry_count", &telemetry::Field::key);
    ASSERT_NE(context_directory_remainder, invocation_context_release->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(context_directory_remainder->value));
    EXPECT_EQ(std::get<std::int64_t>(context_directory_remainder->value), 0);
    const auto use_observation_span = std::ranges::find(
        captured_release_spans, "class_recovery.derive_use_observations",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(use_observation_span, captured_release_spans.end());
    EXPECT_LT(std::ranges::distance(captured_release_spans.begin(), invocation_context_release),
              std::ranges::distance(captured_release_spans.begin(), use_observation_span));
    const auto captured_release_logs = logs.logs();
    const auto invocation_context_log =
        std::ranges::find_if(captured_release_logs, [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released memory-route callsite contexts";
        });
    ASSERT_NE(invocation_context_log, captured_release_logs.end());
    const auto logged_context_entry_count =
        std::ranges::find(invocation_context_log->fields, "entry_count", &telemetry::Field::key);
    ASSERT_NE(logged_context_entry_count, invocation_context_log->fields.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(logged_context_entry_count->value));
    EXPECT_EQ(std::get<std::int64_t>(context_directory_entries->value),
              std::get<std::int64_t>(logged_context_entry_count->value));
}

/// Verifies a sparse local relay write composes with both caller-entry and nested leaf bytes.
/// The explicit entry remainder is expected during the relay query, but the caller's prior dword closes that final
/// hole; treating the sparse-map remainder as an independent conflicting call effect would lose a provable value.
TEST(ClassRecoveryMemoryStateIntegration, ComposesCallerRelayAndLeafFragmentsAcrossNestedRoute) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t caller_entry = 0x829000U;
    constexpr std::uint64_t relay_entry = 0x829800U;
    constexpr std::uint64_t writer_entry = 0x82a000U;
    auto [caller, relay, writer] = interprocedural_memory_fragment_composition_fixture(
        caller_entry, relay_entry, writer_entry, **profile_result, true, true);

    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto relay_graph_result = global_dfg->build_function(relay);
    ASSERT_TRUE(relay_graph_result) << relay_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto& writer_graph = *writer_graph_result;
    const auto& relay_graph = *relay_graph_result;
    const auto& caller_graph = *caller_graph_result;
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    ASSERT_EQ(relay_graph->call_boundaries.size(), 1U);
    const auto caller_call = caller_graph->call_boundaries.front();
    const auto relay_call = relay_graph->call_boundaries.front();
    ASSERT_TRUE(global_dfg->update_call_targets(caller_call.id, {relay.function.key}, false));
    ASSERT_TRUE(global_dfg->update_call_targets(relay_call.id, {writer.function.key}, false));

    const auto caller_load = std::ranges::find_if(caller_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x104 && access.size_bytes == 4U;
        });
    ASSERT_NE(caller_load, caller_graph->memory_accesses.end());
    const auto caller_seed_store = find_graph_operation(*caller_graph, PcodeOpcode::store);
    const auto relay_store = find_graph_operation(*relay_graph, PcodeOpcode::store);
    const auto leaf_store = find_graph_operation(*writer_graph, PcodeOpcode::store);
    ASSERT_NE(caller_seed_store, nullptr);
    ASSERT_NE(relay_store, nullptr);
    ASSERT_NE(leaf_store, nullptr);
    GlobalDfgLocation memory_query{StorageLocation{"unique", 0U, caller_load->size_bytes},
                                   true, caller_load->memory_space};
    memory_query.memory_base = caller_load->normalized_base;
    memory_query.memory_offset = caller_load->normalized_offset;
    const auto raw_memory = global_dfg->resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{caller_load->operation, GlobalDfgPointPosition::before,
                              caller_graph->graph_version},
        memory_query);
    ASSERT_TRUE(raw_memory) << raw_memory.error().message;
    std::string raw_memory_details =
        std::format("reason={} unresolved={} alternatives={}; ", raw_memory->incomplete_reason,
        raw_memory->has_unresolved_remainder, raw_memory->alternatives.size());
    for (const auto& candidate : raw_memory->alternatives)
        raw_memory_details +=
            std::format("kind={} detail={} guard={} certainty={} components={} call_hops={}; ",
            static_cast<unsigned>(candidate.value.kind), candidate.value.detail, candidate.guard,
            static_cast<unsigned>(candidate.certainty), candidate.value.memory_components.size(),
            candidate.call_context_guards.size());
    ASSERT_FALSE(raw_memory->has_unresolved_remainder) << raw_memory_details;
    ASSERT_EQ(raw_memory->alternatives.size(), 1U);
    const auto& raw_alternative = raw_memory->alternatives.front();
    ASSERT_EQ(raw_alternative.value.memory_components.size(), 3U);
    ASSERT_EQ(raw_alternative.call_context_guards.size(), 2U);
    EXPECT_EQ(raw_alternative.value.memory_components[0].source_store->id, relay_store->id);
    EXPECT_EQ(raw_alternative.value.memory_components[0].destination_byte_offset, 0U);
    EXPECT_EQ(raw_alternative.value.memory_components[0].size_bytes, 1U);
    EXPECT_EQ(raw_alternative.value.memory_components[1].source_store->id, leaf_store->id);
    EXPECT_EQ(raw_alternative.value.memory_components[1].destination_byte_offset, 1U);
    EXPECT_EQ(raw_alternative.value.memory_components[1].size_bytes, 2U);
    EXPECT_EQ(raw_alternative.value.memory_components[2].source_store->id, caller_seed_store->id);
    EXPECT_EQ(raw_alternative.value.memory_components[2].destination_byte_offset, 3U);
    EXPECT_EQ(raw_alternative.value.memory_components[2].size_bytes, 1U);

    const auto model_result = service->build(*global_dfg, "caller-relay-leaf-memory-fragments-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto load_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_load->operation);
    const auto caller_seed_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_seed_store->id);
    const auto relay_store_occurrence =
        find_model_occurrence(model, relay.function.key, SemanticNodeKind::operation, relay_store->id);
    const auto leaf_store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, leaf_store->id);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(caller_seed_occurrence);
    ASSERT_TRUE(relay_store_occurrence);
    ASSERT_TRUE(leaf_store_occurrence);
    const auto state_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence;
        });
    ASSERT_NE(state_fact, model.memory_state_facts.end());
    ASSERT_TRUE(state_fact->complete);
    ASSERT_EQ(state_fact->strength, SemanticEvidenceStrength::must);
    ASSERT_EQ(state_fact->alternatives.size(), 1U);
    const auto& alternative = state_fact->alternatives.front();
    ASSERT_EQ(alternative.sources.size(), 3U);
    EXPECT_EQ(alternative.strength, SemanticEvidenceStrength::must);
    EXPECT_EQ(alternative.constant_value, std::optional<std::uint64_t>{0x11aabb88U});
    const auto caller_seed_source = std::ranges::find(alternative.sources, *caller_seed_occurrence,
        &SemanticMemoryStateSourceFragment::source_operation_occurrence);
    const auto relay_source = std::ranges::find(alternative.sources, *relay_store_occurrence,
        &SemanticMemoryStateSourceFragment::source_operation_occurrence);
    const auto leaf_source = std::ranges::find(alternative.sources, *leaf_store_occurrence,
        &SemanticMemoryStateSourceFragment::source_operation_occurrence);
    ASSERT_NE(caller_seed_source, alternative.sources.end());
    ASSERT_NE(relay_source, alternative.sources.end());
    ASSERT_NE(leaf_source, alternative.sources.end());
    EXPECT_EQ(caller_seed_source->source_bit_mappings,
              (std::vector<SemanticMemoryValueBitMapping>{{{24U, 32U}, {24U, 32U}}}));
    EXPECT_EQ(relay_source->source_bit_mappings,
              (std::vector<SemanticMemoryValueBitMapping>{{{0U, 8U}, {0U, 8U}}}));
    EXPECT_EQ(leaf_source->source_bit_mappings,
              (std::vector<SemanticMemoryValueBitMapping>{{{0U, 16U}, {8U, 24U}}}));
    ASSERT_TRUE(alternative.invocation_routes_complete);
    ASSERT_EQ(alternative.invocation_routes.size(), 2U);
    EXPECT_TRUE(std::ranges::all_of(alternative.invocation_routes, [](const auto& route) {
        return route.binding_complete && route.caller_context_id.has_value();
    }));

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ((*decoded)->memory_state_facts, model.memory_state_facts)
        << "The three source rows and their exact bit ranges must survive snapshot round-trip.";

    verify_semantic_reports(
        *global_dfg, "InterproceduralCallerRelayLeafFragmentsComposeOneRead",
        "The caller seeds a dword, the relay replaces byte zero, and the nested leaf replaces bytes one and two. "
        "The final byte still comes from the caller seed, so the complete value is `0x11aabb88`.",
        {{caller, caller_graph,
          "unsigned int read_after_nested_partial_updates(void) {\n"
          "    Record local;\n"
          "    Record *p = &local;\n"
          "    *(unsigned int *)((unsigned char *)p + 4) = 0x11223344;\n"
          "    relay_update(p);\n"
          "    return *(unsigned int *)((unsigned char *)p + 4);\n"
          "}"},
         {relay, relay_graph,
          "void relay_update(Record *p) {\n"
          "    *(unsigned char *)((unsigned char *)p + 4) = 0x88;\n"
          "    write_middle_bytes((unsigned char *)p + 0x10);\n"
          "}"},
         {writer, writer_graph,
          "void write_middle_bytes(unsigned char *adjusted) {\n"
          "    *(unsigned short *)(adjusted - 0x0b) = 0xaabb;\n"
          "}"}},
        model,
        {"The raw memory resolver closes the caller-entry remainder and returns one complete MUST path.",
         "Class Recovery retains three source rows: caller byte 3, relay byte 0, and leaf bytes 1-2.",
         "The reconstructed little-endian value is `0x11aabb88`; the exact two-hop route remains bound."},
        {"Caller STORE source bits [24,32) map to memory bits [24,32).",
         "Relay STORE source bits [0,8) map to memory bits [0,8).",
         "Leaf STORE source bits [0,16) map to memory bits [8,24)."},
        {"The caller-entry remainder is an independent Unknown after all four bytes are covered.",
         "The three STORE fragments are reported as mutually exclusive path alternatives.",
         "Any source is rewritten as an exact whole-value COPY."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);

    const auto build_span = std::ranges::find_if(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build";
    });
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.memory_state_source_fragment_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 3;
    })) << "The build span counts each source fragment on the composed memory path.";
}

/// Verifies two mutually exclusive partial callee writes each compose with the caller's own memory epoch.
/// Both traversal directions must preserve the guarded byte routes, including a forward query rooted at a callee value.
TEST(ClassRecoveryMemoryStateIntegration, KeepsInterproceduralBranchWriteAlternativesSeparate) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t caller_entry = 0x82b000U;
    constexpr std::uint64_t callee_entry = 0x82b800U;
    auto [caller, callee] =
        interprocedural_branching_partial_write_fixture(caller_entry, callee_entry, **profile_result);

    const auto callee_graph_result = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph_result) << callee_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto& callee_graph = *callee_graph_result;
    const auto& caller_graph = *caller_graph_result;
    ASSERT_FALSE(callee_graph->cfg_incomplete);
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    const auto call = caller_graph->call_boundaries.front();
    ASSERT_TRUE(global_dfg->update_call_targets(call.id, {callee.function.key}, false));

    const auto caller_load = std::ranges::find_if(caller_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x104 && access.size_bytes == 4U;
        });
    ASSERT_NE(caller_load, caller_graph->memory_accesses.end());
    const auto caller_seed_store = find_graph_operation(*caller_graph, PcodeOpcode::store);
    ASSERT_NE(caller_seed_store, nullptr);
    std::map<std::int64_t, GlobalDfgId> callee_store_by_offset;
    for (const auto& access : callee_graph->memory_accesses) {
        if (access.is_write && access.size_bytes == 1U && access.normalized_offset)
            callee_store_by_offset.emplace(*access.normalized_offset, access.operation);
    }
    ASSERT_EQ(callee_store_by_offset.size(), 2U);

    GlobalDfgLocation memory_query{StorageLocation{"unique", 0U, caller_load->size_bytes},
                                   true, caller_load->memory_space};
    memory_query.memory_base = caller_load->normalized_base;
    memory_query.memory_offset = caller_load->normalized_offset;
    const auto raw_memory = global_dfg->resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{caller_load->operation, GlobalDfgPointPosition::before,
                              caller_graph->graph_version},
        memory_query);
    ASSERT_TRUE(raw_memory) << raw_memory.error().message;
    std::string raw_memory_diagnostics =
        std::format("reason={} unresolved={} alternatives={}; ", raw_memory->incomplete_reason,
        raw_memory->has_unresolved_remainder, raw_memory->alternatives.size());
    for (const auto& alternative : raw_memory->alternatives)
        raw_memory_diagnostics +=
            std::format("kind={} detail={} guard={} certainty={} reaches_entry={} components={} call_hops={}; ",
            static_cast<unsigned>(alternative.value.kind), alternative.value.detail, alternative.guard,
            static_cast<unsigned>(alternative.certainty), alternative.value.memory_reaches_entry,
            alternative.value.memory_components.size(), alternative.call_context_guards.size());
    ASSERT_FALSE(raw_memory->has_unresolved_remainder) << raw_memory_diagnostics;
    ASSERT_EQ(raw_memory->alternatives.size(), 2U);
    std::set<std::string> raw_guards;
    std::set<GlobalDfgId> raw_branch_sources;
    for (const auto& alternative : raw_memory->alternatives) {
        raw_guards.insert(alternative.guard);
        ASSERT_EQ(alternative.call_context_guards.size(), 1U);
        std::vector<std::pair<std::uint32_t, std::uint32_t>> ranges;
        std::set<GlobalDfgId> source_stores;
        for (const auto& component : alternative.value.memory_components) {
            ASSERT_TRUE(component.source_store);
            source_stores.insert(component.source_store->id);
            ranges.emplace_back(component.destination_byte_offset,
                                 component.destination_byte_offset + component.size_bytes);
        }
        ASSERT_TRUE(source_stores.contains(caller_seed_store->id));
        std::vector<GlobalDfgId> branch_sources;
        for (const auto& [offset, store_id] : callee_store_by_offset) {
            static_cast<void>(offset);
            if (source_stores.contains(store_id))
                branch_sources.push_back(store_id);
        }
        ASSERT_EQ(branch_sources.size(), 1U)
            << "One path may include exactly one callee STORE, in addition to the caller's remaining bytes.";
        raw_branch_sources.insert(branch_sources.front());
        std::ranges::sort(ranges);
        std::uint32_t next_byte{};
        for (const auto& [begin, end] : ranges) {
            EXPECT_EQ(begin, next_byte) << "Fragments on one path must be contiguous without overlaps.";
            next_byte = end;
        }
        EXPECT_EQ(next_byte, 4U) << "Each branch must inherit all non-overwritten bytes from the caller seed.";
    }
    EXPECT_EQ(raw_guards.size(), 2U) << "Mutually exclusive callee CFG routes must retain distinct guards.";
    EXPECT_EQ(raw_branch_sources.size(), 2U) << "Each branch must retain its own reaching STORE identity.";
    const auto memory_query_span = std::ranges::find_if(spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.resolve_value_at" &&
               std::ranges::any_of(span.attributes, [&](const telemetry::Field& attribute) {
                   return attribute.key == "recode.global_dfg.query.operation_id" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) ==
                              static_cast<std::int64_t>(caller_load->operation);
               });
    });
    ASSERT_NE(memory_query_span, spans.spans().end());
    EXPECT_EQ(memory_query_span->outcome, "ok");
    EXPECT_TRUE(std::ranges::any_of(memory_query_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "recode.global_dfg.alternative_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 2;
    })) << "The query span must expose both complete guarded alternatives.";
    EXPECT_TRUE(std::ranges::any_of(memory_query_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "recode.global_dfg.unresolved" &&
               std::holds_alternative<bool>(attribute.value) && !std::get<bool>(attribute.value);
    })) << "The query span must distinguish a complete branch join from an unresolved memory remainder.";

    const auto load_operation = std::ranges::find(caller_graph->operations, caller_load->operation,
                                                   &GlobalDfgOperation::id);
    ASSERT_NE(load_operation, caller_graph->operations.end());
    ASSERT_TRUE(load_operation->output);
    const GlobalDfgSliceOrigin traversal_origin{caller.function.key, *load_operation->output, false, caller_graph->graph_version};
    std::vector<GlobalDfgSliceOrigin> traversal_origins{traversal_origin};
    const auto backward = global_dfg->backward_slice(traversal_origin);
    const auto forward = global_dfg->forward_slice(traversal_origin);
    ASSERT_FALSE(backward.nodes.empty());
    ASSERT_FALSE(forward.nodes.empty());
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const GlobalDfgSliceEdge& edge) {
        return edge.dependency.function == caller.function.key && edge.dependency.id == caller_seed_store->id;
    })) << "Backward traversal must retain the local caller STORE that supplies untouched bytes.";
    const auto branch_condition_operation = std::ranges::find_if(callee_graph->operations,
        [](const GlobalDfgOperation& operation) {
            return operation.low_pcode.opcode == PcodeOpcode::int_not_equal && operation.output.has_value();
        });
    ASSERT_NE(branch_condition_operation, callee_graph->operations.end());
    const GlobalDfgSliceOrigin branch_condition_origin{callee.function.key, *branch_condition_operation->output, false, callee_graph->graph_version};
    const auto conditional_branch_operation = std::ranges::find_if(callee_graph->operations,
        [](const GlobalDfgOperation& operation) {
            return operation.low_pcode.opcode == PcodeOpcode::cbranch;
        });
    ASSERT_NE(conditional_branch_operation, callee_graph->operations.end());
    const auto branch_condition_forward = global_dfg->forward_slice(branch_condition_origin);
    EXPECT_TRUE(std::ranges::any_of(branch_condition_forward.edges, [&](const GlobalDfgSliceEdge& edge) {
        return edge.dependent.function == callee.function.key && edge.dependent.is_operation &&
               edge.dependent.id == conditional_branch_operation->id;
    })) << "The callee condition must remain traversable to the CBRANCH that selects the memory alternatives.";
    traversal_origins.push_back(branch_condition_origin);

    // Resolved byte fragments remain authoritative when the ordinary slice exposes only the caller seed.
    // The query must cross the call boundary without turning a computed dependency into an exact copy.
    const GlobalDfgValueFlowOrigin memory_flow_origin{
        caller.function.key, *load_operation->output, caller_graph->graph_version, {{0U, 32U}}};
    const auto backward_memory_flow = global_dfg->backward_value_flow(memory_flow_origin);
    std::map<GlobalDfgId, std::vector<GlobalDfgBitRange>> traversed_callee_store_ranges;
    std::set<std::string> traversed_callee_store_guards;
    for (const auto& transition : backward_memory_flow.transitions) {
        if (transition.operation != PcodeOpcode::load || !transition.source ||
            transition.source->function != callee.function.key ||
            transition.destination != GlobalDfgNodeRef{caller.function.key, caller_graph->graph_version,
                                                       *load_operation->output, false} ||
            transition.call_chain != std::vector<GlobalDfgCallSiteId>{call.id} ||
            transition.semantics != GlobalDfgValueFlowSemantics::extraction_or_composition ||
            transition.precision != GlobalDfgValueFlowPrecision::exact_mapping)
            continue;
        for (const auto& [offset, store_id] : callee_store_by_offset) {
            static_cast<void>(offset);
            if (std::ranges::find(transition.witnesses,
                                  GlobalDfgNodeRef{callee.function.key, callee_graph->graph_version,
                                                   store_id, true}) == transition.witnesses.end())
                continue;
            const auto store_location = std::ranges::find_if(
                callee_store_by_offset, [&](const auto& entry) {
                return entry.second == store_id;
            });
            ASSERT_NE(store_location, callee_store_by_offset.end());
            const auto byte_offset = store_location->first - 4;
            EXPECT_EQ(transition.source_ranges, (std::vector<GlobalDfgBitRange>{{0U, 8U}}));
            EXPECT_EQ(transition.destination_ranges,
                      (std::vector<GlobalDfgBitRange>{{static_cast<std::uint32_t>(byte_offset * 8U),
                                                       static_cast<std::uint32_t>((byte_offset + 1U) * 8U)}}));
            EXPECT_FALSE(transition.guard.empty());
            EXPECT_FALSE(transition.guard.starts_with("unknown"));
            traversed_callee_store_ranges.insert_or_assign(store_id, transition.destination_ranges);
            traversed_callee_store_guards.insert(transition.guard);
        }
    }
    // The call overlay has enough frame and byte-range provenance to connect both callee stores and the caller's
    // preserved bytes. The address register selects the memory location but is not a value source for the loaded bits.
    EXPECT_FALSE(backward_memory_flow.incomplete) << backward_memory_flow.incomplete_reason;
    EXPECT_TRUE(std::ranges::none_of(backward_memory_flow.frontiers, [](const GlobalDfgTraversalFrontier& frontier) {
        return frontier.reason == "preserved_input_lookup_incomplete";
    })) << "A resolver-complete call overlay must not report the old symbolic stack-input frontier.";
    EXPECT_EQ(traversed_callee_store_ranges.size(), 2U)
        << "Transparent backward value flow must expose both guarded callee byte sources through the call. ";
    EXPECT_EQ(traversed_callee_store_guards.size(), 2U)
        << "The two byte sources must remain separate under their exact CFG guards.";

    std::vector<GlobalDfgValueFlowOrigin> memory_flow_origins{memory_flow_origin};
    // Forward flow from the caller seed must preserve only the byte ranges left untouched by each callee branch.
    const auto caller_seed_operation = find_graph_operation(*caller_graph, PcodeOpcode::store);
    ASSERT_NE(caller_seed_operation, nullptr);
    ASSERT_GE(caller_seed_operation->inputs.size(), 3U);
    const GlobalDfgValueFlowOrigin caller_seed_flow_origin{
        caller.function.key, caller_seed_operation->inputs[2], caller_graph->graph_version, {{0U, 32U}}};
    memory_flow_origins.push_back(caller_seed_flow_origin);
    const auto forward_seed_flow = global_dfg->forward_value_flow(caller_seed_flow_origin);
    EXPECT_FALSE(forward_seed_flow.incomplete) << forward_seed_flow.incomplete_reason;
    std::map<std::string, std::set<std::pair<std::uint32_t, std::uint32_t>>> forwarded_seed_ranges;
    for (const auto& transition : forward_seed_flow.transitions) {
        if (transition.source != GlobalDfgNodeRef{caller.function.key, caller_graph->graph_version,
                                                  caller_seed_operation->inputs[2], false} ||
            transition.destination != GlobalDfgNodeRef{caller.function.key, caller_graph->graph_version,
                                                       *load_operation->output, false} ||
            transition.operation != PcodeOpcode::load ||
            transition.semantics != GlobalDfgValueFlowSemantics::extraction_or_composition ||
            transition.precision != GlobalDfgValueFlowPrecision::exact_mapping ||
            transition.source_ranges.size() != 1U || transition.destination_ranges.size() != 1U ||
            transition.call_chain != std::vector<GlobalDfgCallSiteId>{call.id} ||
            std::ranges::find(transition.witnesses,
                              GlobalDfgNodeRef{caller.function.key, caller_graph->graph_version, call.operation, true}) ==
                transition.witnesses.end())
            continue;
        EXPECT_FALSE(transition.guard.starts_with("unknown"));
        forwarded_seed_ranges[transition.guard].emplace(transition.destination_ranges.front().begin_bit,
                                                        transition.destination_ranges.front().end_bit);
    }
    ASSERT_EQ(forwarded_seed_ranges.size(), 2U)
        << "The caller's seed contribution must stay separate under both callee branch guards.";
    const std::set<std::pair<std::uint32_t, std::uint32_t>> true_branch_seed_ranges{{0U, 16U}, {24U, 32U}};
    const std::set<std::pair<std::uint32_t, std::uint32_t>> false_branch_seed_ranges{{8U, 32U}};
    EXPECT_TRUE(std::ranges::any_of(
        forwarded_seed_ranges, [&](const auto& alternative) {
        return alternative.second == true_branch_seed_ranges;
    }));
    EXPECT_TRUE(std::ranges::any_of(forwarded_seed_ranges, [&](const auto& alternative) {
        return alternative.second == false_branch_seed_ranges;
    }));
    // A callee-origin query must discover caller memory consumers through the reverse call index, then reuse the
    // same resolver route so branch-local store witnesses and projected bit ranges remain authoritative.
    std::map<GlobalDfgId, std::uint32_t> callee_origin_destinations;
    for (const auto& [offset, store_id] : callee_store_by_offset) {
        const auto store = std::ranges::find(callee_graph->operations, store_id, &GlobalDfgOperation::id);
        ASSERT_NE(store, callee_graph->operations.end());
        ASSERT_EQ(store->low_pcode.opcode, PcodeOpcode::store);
        ASSERT_GE(store->inputs.size(), 3U);
        const auto source_value = store->inputs[2];
        const GlobalDfgValueFlowOrigin callee_store_value_origin{
            callee.function.key, source_value, callee_graph->graph_version, {{0U, 8U}}};
        memory_flow_origins.push_back(callee_store_value_origin);
        const auto callee_forward_flow = global_dfg->forward_value_flow(callee_store_value_origin);
        EXPECT_FALSE(callee_forward_flow.incomplete) << callee_forward_flow.incomplete_reason;
        const GlobalDfgNodeRef source_ref{callee.function.key, callee_graph->graph_version, source_value, false};
        const GlobalDfgNodeRef destination_ref{caller.function.key, caller_graph->graph_version,
                                               *load_operation->output, false};
        const GlobalDfgNodeRef store_ref{callee.function.key, callee_graph->graph_version, store_id, true};
        const GlobalDfgNodeRef call_ref{caller.function.key, caller_graph->graph_version, call.operation, true};
        std::vector<const GlobalDfgValueFlowTransition*> matching_transitions;
        for (const auto& transition : callee_forward_flow.transitions) {
            if (transition.source == source_ref && transition.destination == destination_ref &&
                transition.operation == PcodeOpcode::load &&
                transition.call_chain == std::vector<GlobalDfgCallSiteId>{call.id} &&
                transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
                transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
                transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 8U}} &&
                transition.destination_ranges ==
                    std::vector<GlobalDfgBitRange>{{static_cast<std::uint32_t>((offset - 4) * 8U),
                     static_cast<std::uint32_t>((offset - 3) * 8U)}} &&
                std::ranges::find(transition.witnesses, store_ref) != transition.witnesses.end() &&
                std::ranges::find(transition.witnesses, call_ref) != transition.witnesses.end())
                matching_transitions.push_back(&transition);
        }
        ASSERT_EQ(matching_transitions.size(), 1U)
            << "A forward query from each callee STORE value must reach exactly its caller LOAD byte.";
        ASSERT_FALSE(matching_transitions.front()->guard.empty());
        EXPECT_FALSE(matching_transitions.front()->guard.starts_with("unknown"));
        callee_origin_destinations.emplace(store_id,
                                           matching_transitions.front()->destination_ranges.front().begin_bit);
    }
    ASSERT_EQ(callee_origin_destinations.size(), 2U);
    EXPECT_EQ(callee_origin_destinations.at(callee_store_by_offset.begin()->second), 0U);
    EXPECT_EQ(callee_origin_destinations.at(callee_store_by_offset.rbegin()->second), 16U);
    // Both directions emit exact branch-aware transitions and report the completed resolver result.
    const auto has_value_flow_span = [&](std::string_view span_name, bool expected_incomplete) {
        return std::ranges::any_of(spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            if (span.name != span_name)
                return false;
            const bool has_transitions = std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                return field.key == "recode.global_dfg.value_flow.transition_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) > 0;
            });
            const bool reports_incomplete_flag = std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                return field.key == "recode.global_dfg.incomplete" &&
                       std::holds_alternative<bool>(field.value);
            });
            if (!has_transitions || !reports_incomplete_flag)
                return false;
            const auto incomplete = std::ranges::find(span.attributes, "recode.global_dfg.incomplete",
                                                       &telemetry::Field::key);
            return std::get<bool>(incomplete->value) == expected_incomplete;
        });
    };
    EXPECT_TRUE(has_value_flow_span("global_dfg.query.backward_value_flow", false))
        << "Backward flow reports the resolved frame boundary beside all known callee byte transitions.";
    EXPECT_TRUE(has_value_flow_span("global_dfg.query.forward_value_flow", false));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.value_flow.reverse_memory_consumers" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.value_flow.reverse_memory.resolved_load_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) > 0;
               });
    })) << "Reverse memory consumer discovery must expose bounded aggregate load counts.";
    const auto model_result = service->build(*global_dfg, "interprocedural-branch-memory-epochs-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto load_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_load->operation);
    const auto caller_seed_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_seed_store->id);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(caller_seed_occurrence);
    const auto state_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence;
        });
    ASSERT_NE(state_fact, model.memory_state_facts.end());
    ASSERT_TRUE(state_fact->complete);
    ASSERT_EQ(state_fact->strength, SemanticEvidenceStrength::must);
    ASSERT_EQ(state_fact->alternatives.size(), 2U);
    std::set<std::uint64_t> recovered_values;
    std::set<std::string> semantic_guards;
    std::set<std::uint32_t> semantic_branch_sources;
    for (const auto& alternative : state_fact->alternatives) {
        ASSERT_TRUE(alternative.constant_value);
        recovered_values.insert(*alternative.constant_value);
        semantic_guards.insert(alternative.guard);
        ASSERT_TRUE(alternative.invocation_routes_complete);
        ASSERT_EQ(alternative.invocation_routes.size(), 1U);
        EXPECT_TRUE(alternative.invocation_routes.front().binding_complete);
        std::set<std::uint32_t> source_occurrences;
        std::vector<std::pair<std::uint32_t, std::uint32_t>> memory_bit_ranges;
        for (const auto& source : alternative.sources) {
            ASSERT_FALSE(source.source_bit_mappings.empty());
            source_occurrences.insert(source.source_operation_occurrence);
            for (const auto& mapping : source.source_bit_mappings)
                memory_bit_ranges.emplace_back(mapping.memory_bits.begin_bit, mapping.memory_bits.end_bit);
        }
        std::ranges::sort(memory_bit_ranges);
        std::uint32_t next_memory_bit{};
        for (const auto& [begin, end] : memory_bit_ranges) {
            EXPECT_EQ(begin, next_memory_bit)
                << "Source mappings from the branch STORE and caller seed must partition the LOAD range.";
            next_memory_bit = end;
        }
        EXPECT_EQ(next_memory_bit, 32U);
        EXPECT_TRUE(source_occurrences.contains(*caller_seed_occurrence));
        std::vector<std::uint32_t> writer_sources;
        for (const auto& [offset, store_id] : callee_store_by_offset) {
            static_cast<void>(offset);
            const auto source_occurrence =
                find_model_occurrence(model, callee.function.key, SemanticNodeKind::operation, store_id);
            ASSERT_TRUE(source_occurrence);
            if (source_occurrences.contains(*source_occurrence))
                writer_sources.push_back(*source_occurrence);
        }
        ASSERT_EQ(writer_sources.size(), 1U);
        semantic_branch_sources.insert(writer_sources.front());
    }
    EXPECT_EQ(recovered_values, (std::set<std::uint64_t>{0x11223388U, 0x11993344U}));
    EXPECT_EQ(semantic_guards.size(), 2U);
    EXPECT_EQ(semantic_branch_sources.size(), 2U);

    verify_semantic_reports(
        *global_dfg, "InterproceduralBranchingPartialWritesRetainAlternatives",
        "The caller stores `0x11223344`, then invokes a callee that writes `0x88` to byte 0 or `0x99` to byte 2. "
        "The post-call dword has two guarded values; every untouched byte comes from the caller's prior STORE.",
        {{caller, caller_graph,
          "unsigned int read_after_branching_write(void) {\n"
          "    Record local;\n"
          "    Record *p = &local;\n"
          "    *(unsigned int *)((unsigned char *)p + 4) = 0x11223344;\n"
          "    branching_partial_write(p, selector);\n"
          "    return *(unsigned int *)((unsigned char *)p + 4);\n"
          "}"},
         {callee, callee_graph,
          "void branching_partial_write(Record *p, unsigned long long selector) {\n"
          "    if (selector != 0) {\n"
          "        *((unsigned char *)p + 6) = 0x99;\n"
          "    } else {\n"
          "        *((unsigned char *)p + 4) = 0x88;\n"
          "    }\n"
          "}"}},
        model,
        {"The memory fact is complete at the join and has two guarded alternatives.",
         "The alternatives reconstruct `0x11223388` and `0x11993344` from one callee byte and the caller's seed.",
         "The caller LOAD and callee branch condition have forward/backward DFG traversals beside the explicit "
         "interprocedural memory-route visualization."},
        {"Each alternative preserves one callee STORE plus exactly the caller bytes not overwritten on that path."},
        {"The mutually exclusive byte writes are combined into one value or reported as two unrelated call routes.",
         "The branch-local guard is erased or cross-combined with the other STORE."},
        memory_flow_origins, traversal_origins, {}, std::numeric_limits<std::size_t>::max(), {}, true,
        "\n## Branch-specific memory composition\n\n"
        "The graph below shows the exact byte sources for each complete post-call value. Caller bytes outside the "
        "callee's one-byte STORE remain from the original dword.\n\n"
        "```mermaid\n"
        "flowchart LR\n"
        "  Seed[\"Caller STORE<br/>+0x104 / 4 bytes<br/>0x11223344\"]\n"
        "  Selector{\"selector != 0?\"}\n"
        "  WriteHigh[\"Callee STORE<br/>+0x106 / 1 byte<br/>0x99\"]\n"
        "  WriteLow[\"Callee STORE<br/>+0x104 / 1 byte<br/>0x88\"]\n"
        "  HighValue[\"Guard: true<br/>bytes 0,1,3 from caller; byte 2 from callee<br/>LOAD = 0x11993344\"]\n"
        "  LowValue[\"Guard: false<br/>bytes 1,2,3 from caller; byte 0 from callee<br/>LOAD = 0x11223388\"]\n"
        "  Load[\"Caller LOAD<br/>+0x104 / 4 bytes\"]\n"
        "  Selector -->|true| WriteHigh\n"
        "  Selector -->|false| WriteLow\n"
        "  Seed -->|bytes 0,1,3| HighValue\n"
        "  WriteHigh -->|byte 2| HighValue\n"
        "  Seed -->|bytes 1,2,3| LowValue\n"
        "  WriteLow -->|byte 0| LowValue\n"
        "  HighValue -->|guarded memory alternative| Load\n"
        "  LowValue -->|guarded memory alternative| Load\n"
        "```\n\n"
        "## Forward traversal from callee STORE values\n\n"
        "The transparent-flow diagrams also start separately at each callee byte value (`0x88` and `0x99`). Each "
        "route crosses its witnessed STORE and CALL, reaches only the matching caller LOAD byte, and retains the "
        "branch condition that selected that write. The exact projected destinations are bits `[0,8)` and `[16,24)` "
        "of the loaded dword.\n");
}

/// Verifies ordinary whole-byte field reads retain exact STORE provenance from an installed direct callee.
/// The fixture uses matching caller and callee offsets so the test checks address substitution and route binding,
/// rather than relying on a source declaration or an inferred class layout.
TEST(ClassRecoveryMemoryStateIntegration, ProjectsOrdinaryFieldStoreAcrossDirectCall) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t caller_entry = 0x822000U;
    constexpr std::uint64_t writer_entry = 0x822800U;
    auto [caller, writer] =
        ordinary_field_store_across_direct_call_fixture(caller_entry, writer_entry, **profile_result);

    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto& writer_graph = *writer_graph_result;
    const auto& caller_graph = *caller_graph_result;
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    ASSERT_TRUE(
        global_dfg->update_call_targets(caller_graph->call_boundaries.front().id, {writer.function.key}, false));
    const auto caller_load = std::ranges::find_if(caller_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x10 && access.size_bytes == 4U;
        });
    ASSERT_NE(caller_load, caller_graph->memory_accesses.end());
    const auto writer_store = find_graph_operation(*writer_graph, PcodeOpcode::store);
    ASSERT_NE(writer_store, nullptr);
    GlobalDfgLocation memory_query{StorageLocation{"unique", 0U, caller_load->size_bytes},
                                   true, caller_load->memory_space};
    memory_query.memory_base = caller_load->normalized_base;
    memory_query.memory_offset = caller_load->normalized_offset;
    const auto raw_memory_result = global_dfg->resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{caller_load->operation, GlobalDfgPointPosition::before,
                              caller_graph->graph_version},
        memory_query);
    ASSERT_TRUE(raw_memory_result) << raw_memory_result.error().message;
    std::string raw_memory_diagnostic =
        std::format("raw unresolved={} reason={} alternatives={}; ", raw_memory_result->has_unresolved_remainder,
        raw_memory_result->incomplete_reason, raw_memory_result->alternatives.size());
    for (const auto& alternative : raw_memory_result->alternatives)
        raw_memory_diagnostic +=
            std::format("kind={} function={} components={} call_guards={} certainty={} detail={}; ",
            std::to_underlying(alternative.value.kind),
            alternative.value.function
                ? std::format("0x{:x}", alternative.value.function->entry.offset)
                : std::string{"none"},
            alternative.value.memory_components.size(), alternative.call_context_guards.size(),
            std::to_underlying(alternative.certainty), alternative.value.detail);
    if (!raw_memory_result->alternatives.empty()) {
        const auto& alternative = raw_memory_result->alternatives.front();
        raw_memory_diagnostic += std::format("value_id={} provenance={}; ",
            alternative.value.value_id.value_or(0U), alternative.provenance.size());
        for (const auto& node : alternative.provenance)
            raw_memory_diagnostic += std::format("{}:{}:{} ", node.is_operation, node.id, node.function.entry.offset);
    }

    const auto model_result = service->build(*global_dfg, "ordinary-call-field-source-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto load_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_load->operation);
    ASSERT_TRUE(load_occurrence);
    const auto state_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence;
        });
    std::string memory_projection_diagnostic;
    for (const auto& span : spans.spans()) {
        if (span.name != "class_recovery.memory_state_projection")
            continue;
        for (const auto& attribute : span.attributes)
            if (attribute.key.starts_with("class_recovery.memory_state_"))
                if (const auto* value = std::get_if<std::int64_t>(&attribute.value))
                    memory_projection_diagnostic += std::format("{}={}, ", attribute.key, *value);
    }
    ASSERT_NE(state_fact, model.memory_state_facts.end())
        << "fields=" << model.fields.size() << ", memory facts=" << model.memory_state_facts.size()
        << ", frontiers=" << model.frontiers.size() << "; " << memory_projection_diagnostic
        << raw_memory_diagnostic << [&]() {
               std::string reasons;
               for (const auto& frontier : model.frontiers)
                   reasons += std::format("frontier={} ", frontier.reason);
               return reasons;
           }();
    const auto source_store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
    ASSERT_TRUE(source_store_occurrence);
    const auto source_alternative = std::ranges::find_if(state_fact->alternatives,
        [&](const SemanticMemoryStateAlternative& alternative) {
            return alternative.sources.front().source_operation_occurrence == *source_store_occurrence;
        });
    ASSERT_NE(source_alternative, state_fact->alternatives.end())
        << "The field read must point to the callee's exact STORE, not only to caller entry memory.";
    EXPECT_TRUE(state_fact->complete);
    EXPECT_EQ(state_fact->strength, SemanticEvidenceStrength::must);
    EXPECT_EQ(source_alternative->strength, SemanticEvidenceStrength::must);
    EXPECT_EQ(source_alternative->constant_value, 0x5a6b7c8dU);
    ASSERT_EQ(source_alternative->sources.front().source_bit_mappings.size(), 1U);
    EXPECT_EQ(source_alternative->sources.front().source_bit_mappings.front().source_value_bits, (SemanticBitRange{0U, 32U}));
    EXPECT_EQ(source_alternative->sources.front().source_bit_mappings.front().memory_bits, (SemanticBitRange{0U, 32U}));
    ASSERT_TRUE(source_alternative->invocation_routes_complete);
    ASSERT_EQ(source_alternative->invocation_routes.size(), 1U);
    const auto& route = source_alternative->invocation_routes.front();
    ASSERT_TRUE(route.call_occurrence);
    EXPECT_EQ(route.call_occurrence, find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation,
        caller_graph->call_boundaries.front().operation));
    EXPECT_TRUE(route.binding_complete);
    ASSERT_TRUE(route.caller_memory_base);
    ASSERT_TRUE(route.callee_memory_base);
    EXPECT_EQ(route.caller_memory_offset, 0x10);
    EXPECT_EQ(route.callee_memory_offset, 0x10);
    ASSERT_TRUE(route.caller_context_id);
    EXPECT_EQ(model.contexts[*route.caller_context_id].function_index,
              model.occurrences[*route.call_occurrence].function_index);

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto decoded_fact = std::ranges::find_if((*decoded)->memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence;
        });
    ASSERT_NE(decoded_fact, (*decoded)->memory_state_facts.end());
    EXPECT_TRUE(decoded_fact->complete);
    EXPECT_TRUE(std::ranges::any_of(decoded_fact->alternatives, [&](const auto& alternative) {
        return alternative.sources.front().source_operation_occurrence == *source_store_occurrence &&
               alternative.invocation_routes.size() == 1U &&
               alternative.invocation_routes.front().binding_complete &&
               alternative.invocation_routes.front().caller_context_id == route.caller_context_id;
    })) << "The exact callee STORE and its typed invocation binding must survive snapshot round-trip.";

    verify_semantic_reports(
        *global_dfg, "OrdinaryFieldStoreAcrossDirectCall",
        "A direct callee stores a 32-bit field at object offset +0x10. After return, the caller reads that same "
        "field; the semantic memory fact must retain the source STORE, byte mapping, and exact call binding.",
        {{caller, caller_graph,
          "unsigned int read_after_update(Record *p) {\n"
          "    write_payload(p);\n"
          "    return p->payload;\n"
          "}"},
         {writer, writer_graph,
          "void write_payload(Record *p) {\n"
          "    p->payload = 0x5a6b7c8d;\n"
          "}"}},
        model,
        {"The caller LOAD is linked to the callee's exact full-width STORE operand.",
         "Caller/callee address substitution, callsite context, and source-to-memory bit mapping are retained."},
        {},
        {"The callee value is replaced with caller entry memory or an invented COPY.",
         "The exact caller/callee offset pair or source bit map is lost."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.memory_state_projection" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.memory_state_query_count" &&
                       std::holds_alternative<std::int64_t>(attribute.value) &&
                       std::get<std::int64_t>(attribute.value) > 0;
            });
    })) << "The memory-projection span must include the interprocedural field query.";
}

/// Verifies callee volatile and atomic field writes invalidate caller-seeded current-memory proofs.
/// The paired cases must preserve their distinct uncertainty reasons across a complete direct-call route.
TEST(ClassRecoveryMemoryStateIntegration, KeepsInterproceduralVolatileAndAtomicWritesOpen) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;

    /// Describes one externally mutable or concurrently visible callee write.
    struct AccessCase final {
        /// Stable caller entry used to scope the fixture's local identities.
        std::uint64_t caller_entry{};
        /// Stable writer entry encoded in the caller's direct CALL.
        std::uint64_t writer_entry{};
        /// Whether the writer's STORE is externally observable and mutable.
        bool is_volatile{};
        /// Whether the writer's STORE requires an unmodeled concurrency order.
        bool is_atomic{};
        /// Incomplete-state reason the raw resolver must preserve.
        std::string_view expected_reason;
        /// Constant value that must not become a must-current post-call fact.
        std::uint64_t written_value{};
    };
    const std::array access_cases{
        AccessCase{0x82D000U, 0x82D800U, true, false, "volatile_memory_access", 0xA1B2C3D4U},
        AccessCase{0x82E000U, 0x82E800U, false, true, "atomic_memory_access", 0xD4C3B2A1U},
    };
    std::vector<SemanticReportFunction> report_functions;
    std::vector<std::string> raw_observations;

    for (const auto& access_case : access_cases) {
        auto [caller, writer] = ordinary_field_store_across_direct_call_fixture(
            access_case.caller_entry, access_case.writer_entry, **profile_result,
            access_case.is_atomic ? "atomic_memory_reader" : "volatile_memory_reader",
            access_case.is_atomic ? "atomic_memory_writer" : "volatile_memory_writer");
        using recode::services::global_dfg::tests::memory_space;
        using recode::services::global_dfg::tests::operation;
        using recode::services::global_dfg::tests::storage;
        const auto receiver = storage("register", 0x38U, 8U);
        const auto seed_address = storage("unique", access_case.caller_entry + 0x120U, 8U);
        auto& caller_entry_operations = caller.instructions.front().pcode.operations;
        caller_entry_operations.push_back(
            operation(PcodeOpcode::int_add, seed_address, {receiver, storage("const", 0x10U, 8U)}));
        caller_entry_operations.push_back(operation(
            PcodeOpcode::store, std::nullopt,
            {storage("const", 1U, 8U), seed_address,
             storage("const", access_case.written_value ^ 0xffffffffU, 4U)},
            memory_space("ram")));
        ASSERT_FALSE(writer.instructions.empty());
        ASSERT_GE(writer.instructions.front().pcode.operations.size(), 2U);
        auto& source_store = writer.instructions.front().pcode.operations[1];
        ASSERT_EQ(source_store.opcode, PcodeOpcode::store);
        ASSERT_GE(source_store.inputs.size(), 3U);
        source_store.inputs[2] = storage("const", access_case.written_value, 4U);
        source_store.volatile_access = access_case.is_volatile;
        source_store.atomic_access = access_case.is_atomic;

        const auto writer_graph_result = global_dfg->build_function(writer);
        ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
        const auto caller_graph_result = global_dfg->build_function(caller);
        ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
        const auto& writer_graph = *writer_graph_result;
        const auto& caller_graph = *caller_graph_result;
        ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
        ASSERT_TRUE(
            global_dfg->update_call_targets(caller_graph->call_boundaries.front().id, {writer.function.key}, false));
        const auto caller_call_operation = caller_graph->call_boundaries.front().operation;

        const auto writer_access = std::ranges::find_if(
            writer_graph->memory_accesses, [](const GlobalDfgMemoryAccess& access) { return access.is_write; });
        ASSERT_NE(writer_access, writer_graph->memory_accesses.end());
        EXPECT_EQ(writer_access->normalized_offset, std::optional<std::int64_t>{0x10});
        EXPECT_EQ(writer_access->size_bytes, 4U);
        EXPECT_EQ(writer_access->volatile_access, access_case.is_volatile);
        EXPECT_EQ(writer_access->atomic_access, access_case.is_atomic);

        const auto caller_load = std::ranges::find_if(caller_graph->memory_accesses,
            [](const GlobalDfgMemoryAccess& access) {
                return !access.is_write && access.normalized_offset == 0x10 && access.size_bytes == 4U;
            });
        ASSERT_NE(caller_load, caller_graph->memory_accesses.end());
        EXPECT_TRUE(std::ranges::any_of(caller_graph->memory_accesses,
            [](const GlobalDfgMemoryAccess& access) {
                return access.is_write && access.normalized_offset == 0x10 && access.size_bytes == 4U;
            })) << "The caller must establish a known prior value before entering the annotated writer.";
        GlobalDfgLocation memory_query{StorageLocation{"unique", 0U, caller_load->size_bytes},
                                       true, caller_load->memory_space};
        memory_query.memory_base = caller_load->normalized_base;
        memory_query.memory_offset = caller_load->normalized_offset;
        const auto raw_state = global_dfg->resolve_value_at(
            caller.function.key,
            GlobalDfgProgramPoint{caller_load->operation, GlobalDfgPointPosition::before,
                                  caller_graph->graph_version},
            memory_query);
        ASSERT_TRUE(raw_state) << raw_state.error().message;
        EXPECT_TRUE(raw_state->has_unresolved_remainder);
        EXPECT_EQ(raw_state->incomplete_reason, access_case.expected_reason);
        EXPECT_FALSE(std::ranges::any_of(raw_state->alternatives, [&](const auto& alternative) {
            const auto stable_value = alternative.value.constant_value;
            return alternative.certainty == GlobalDfgProofState::must && stable_value &&
                   (*stable_value == access_case.written_value ||
                    *stable_value == (access_case.written_value ^ 0xffffffffU));
        })) << "An annotated callee write cannot become an exact stable current value.";
        EXPECT_TRUE(std::ranges::any_of(raw_state->alternatives, [&](const auto& alternative) {
            return std::ranges::any_of(alternative.provenance, [&](const GlobalDfgNodeRef& node) {
                return node.function == caller.function.key && node.is_operation &&
                       node.id == caller_call_operation;
            });
        })) << "The unresolved effect must retain the exact caller CALL as provenance.";
        raw_observations.push_back(std::format(
            "{} writer at 0x{:x}: post-call LOAD has {} alternatives, unresolved={}, reason={}; "
            "caller CALL provenance retained.",
            access_case.is_atomic ? "Atomic" : "Volatile", access_case.writer_entry,
            raw_state->alternatives.size(), raw_state->has_unresolved_remainder, raw_state->incomplete_reason));

        const auto writer_store = find_graph_operation(*writer_graph, PcodeOpcode::store);
        ASSERT_NE(writer_store, nullptr);
        const auto model_result = service->build(
            *global_dfg, access_case.is_atomic ? "atomic-callee-memory-state-v1" : "volatile-callee-memory-state-v1");
        ASSERT_TRUE(model_result) << model_result.error().message;
        const auto& model = **model_result;
        const auto load_occurrence =
            find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_load->operation);
        ASSERT_TRUE(load_occurrence);
        const auto state_fact = std::ranges::find_if(model.memory_state_facts,
            [&](const SemanticMemoryStateFact& fact) {
                return fact.access_operation_occurrence == *load_occurrence;
            });
        // An all-Unknown memory result is represented by its explicit frontier; do not invent a source row merely
        // to make the state-fact table nonempty. If a future resolver keeps known MAY alternatives, audit them here.
        if (state_fact != model.memory_state_facts.end()) {
            EXPECT_FALSE(state_fact->complete);
            EXPECT_NE(state_fact->strength, SemanticEvidenceStrength::must);
            EXPECT_FALSE(std::ranges::any_of(state_fact->alternatives, [&](const auto& alternative) {
                return alternative.strength == SemanticEvidenceStrength::must &&
                       alternative.constant_value == access_case.written_value;
            }));
        }
        const auto state_frontier = std::ranges::find_if(model.frontiers, [&](const SemanticFrontier& frontier) {
            return frontier.occurrence == *load_occurrence && frontier.reason == access_case.expected_reason;
        });
        ASSERT_NE(state_frontier, model.frontiers.end())
            << "The semantic frontier should explain why this call route cannot prove a stable field value. "
            << "facts=" << model.memory_state_facts.size() << ", fields=" << model.fields.size()
            << ", frontiers=" << model.frontiers.size();

        report_functions.push_back(SemanticReportFunction{caller, caller_graph,
            std::format("unsigned int read_after_{}_write(Record *p) {{\n"
                        "    p->payload = 0x{:08x};\n"
                        "    write_{}(p);\n"
                        "    return p->payload;\n"
                        "}}",
                        access_case.is_atomic ? "atomic" : "volatile",
                        access_case.written_value ^ 0xffffffffU,
                        access_case.is_atomic ? "atomic" : "volatile")});
        report_functions.push_back(
            SemanticReportFunction{writer, writer_graph,
            std::format("void write_{}(Record *p) {{\n"
                        "    p->payload = 0x{:08x}; // {} STORE\n"
                        "}}",
                        access_case.is_atomic ? "atomic" : "volatile", access_case.written_value,
                        access_case.is_atomic ? "atomic" : "volatile")});
        EXPECT_TRUE(std::ranges::any_of(spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.query.resolve_value_at" &&
                   std::ranges::any_of(span.attributes, [&](const telemetry::Field& field) {
                       return field.key == "recode.global_dfg.incomplete_reason" &&
                              std::holds_alternative<std::string>(field.value) &&
                              std::get<std::string>(field.value) == access_case.expected_reason;
                   });
        })) << "The raw query span must expose the reason its current-memory proof stopped.";
    }

    const auto final_model_result = service->build(*global_dfg, "interprocedural-volatile-atomic-memory-v1");
    ASSERT_TRUE(final_model_result) << final_model_result.error().message;
    const auto& final_model = **final_model_result;
    EXPECT_FALSE(final_model.complete);
    for (const auto& expected_reason : {"volatile_memory_access", "atomic_memory_access"})
        EXPECT_TRUE(std::ranges::any_of(final_model.frontiers, [&](const SemanticFrontier& frontier) {
            return frontier.reason == expected_reason;
        }));

    verify_semantic_reports(
        *global_dfg, "InterproceduralVolatileAndAtomicMemoryBarriers",
        "Each caller seeds Record::payload, calls a direct writer whose STORE is annotated volatile or atomic, and "
        "reads the same field after return. The current-memory route must retain the matching incomplete reason and "
        "must not promote the callee's written constant to a stable exact value.",
        report_functions, final_model,
        {"Both direct writer targets and receiver-relative +0x10 dword accesses are machine-backed.",
         "The volatile and atomic STORE annotations remain distinct in their callee graphs and paired reports."},
        {"The caller LOAD retains an explicit semantic frontier with its specific volatility or concurrency reason."},
        {"Either annotated callee STORE is reported as a must-current exact value after returning to the caller.",
         "Volatile and atomic uncertainty collapse into one generic or missing reason."},
        {}, {}, std::move(raw_observations), std::numeric_limits<std::size_t>::max(), {}, true);

    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               (log.message == "Program Semantic Model build completed" ||
                log.message == "Program Semantic Model build has frontiers");
    })) << "The semantic build must retain a structured lifecycle log while reporting these effect frontiers.";
}

/// Verifies the exact ordinary-memory source route survives a reader -> relay -> writer call chain.
/// Every hop must bind the same receiver-relative field while the final LOAD still names the leaf STORE and value.
TEST(ClassRecoveryMemoryStateIntegration, ProjectsOrdinaryFieldStoreAcrossTransitiveCalls) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t reader_entry = 0x824000U;
    constexpr std::uint64_t relay_entry = 0x824800U;
    constexpr std::uint64_t writer_entry = 0x825000U;
    auto [reader, relay, writer] =
        ordinary_field_store_across_transitive_calls_fixture(reader_entry, relay_entry, writer_entry, **profile_result);

    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto relay_graph_result = global_dfg->build_function(relay);
    ASSERT_TRUE(relay_graph_result) << relay_graph_result.error().message;
    const auto reader_graph_result = global_dfg->build_function(reader);
    ASSERT_TRUE(reader_graph_result) << reader_graph_result.error().message;
    const auto& writer_graph = *writer_graph_result;
    const auto& relay_graph = *relay_graph_result;
    const auto& reader_graph = *reader_graph_result;
    ASSERT_EQ(reader_graph->call_boundaries.size(), 1U);
    ASSERT_EQ(relay_graph->call_boundaries.size(), 1U);
    const auto& reader_call = reader_graph->call_boundaries.front();
    const auto& relay_call = relay_graph->call_boundaries.front();
    ASSERT_TRUE(global_dfg->update_call_targets(reader_call.id, {relay.function.key}, false));
    ASSERT_TRUE(global_dfg->update_call_targets(relay_call.id, {writer.function.key}, false));

    const auto reader_load = std::ranges::find_if(reader_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x10 && access.size_bytes == 4U;
        });
    ASSERT_NE(reader_load, reader_graph->memory_accesses.end());
    const auto writer_store = find_graph_operation(*writer_graph, PcodeOpcode::store);
    ASSERT_NE(writer_store, nullptr);
    const auto model_result = service->build(*global_dfg, "ordinary-transitive-call-field-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto load_occurrence =
        find_model_occurrence(model, reader.function.key, SemanticNodeKind::operation, reader_load->operation);
    const auto store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(store_occurrence);
    const auto state_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence;
        });
    ASSERT_NE(state_fact, model.memory_state_facts.end())
        << "fields=" << model.fields.size() << ", memory facts=" << model.memory_state_facts.size()
        << ", frontiers=" << model.frontiers.size();
    EXPECT_TRUE(state_fact->complete);
    EXPECT_EQ(state_fact->strength, SemanticEvidenceStrength::must);
    const auto source = std::ranges::find_if(state_fact->alternatives,
        [&](const SemanticMemoryStateAlternative& alternative) {
            return alternative.sources.front().source_operation_occurrence == *store_occurrence;
        });
    ASSERT_NE(source, state_fact->alternatives.end())
        << "The post-call read must retain the leaf function's STORE as its source.";
    EXPECT_EQ(source->strength, SemanticEvidenceStrength::must);
    EXPECT_EQ(source->constant_value, 0x4c3b2a19U);
    ASSERT_EQ(source->sources.front().source_bit_mappings.size(), 1U);
    EXPECT_EQ(source->sources.front().source_bit_mappings.front().source_value_bits, (SemanticBitRange{0U, 32U}));
    EXPECT_EQ(source->sources.front().source_bit_mappings.front().memory_bits, (SemanticBitRange{0U, 32U}));
    ASSERT_TRUE(source->invocation_routes_complete);
    ASSERT_EQ(source->invocation_routes.size(), 2U);
    const auto reader_call_occurrence =
        find_model_occurrence(model, reader.function.key, SemanticNodeKind::operation, reader_call.operation);
    const auto relay_call_occurrence =
        find_model_occurrence(model, relay.function.key, SemanticNodeKind::operation, relay_call.operation);
    ASSERT_TRUE(reader_call_occurrence);
    ASSERT_TRUE(relay_call_occurrence);
    EXPECT_EQ(source->invocation_routes.front().call_occurrence, reader_call_occurrence);
    EXPECT_EQ(source->invocation_routes.back().call_occurrence, relay_call_occurrence);
    for (const auto& route : source->invocation_routes) {
        EXPECT_TRUE(route.binding_complete);
        ASSERT_TRUE(route.caller_memory_base);
        ASSERT_TRUE(route.callee_memory_base);
        EXPECT_EQ(route.caller_memory_offset, 0x10);
        EXPECT_EQ(route.callee_memory_offset, 0x10);
        ASSERT_TRUE(route.caller_context_id);
    }
    EXPECT_EQ(model.contexts[*source->invocation_routes.front().caller_context_id].function_index,
              model.occurrences[*reader_call_occurrence].function_index);
    EXPECT_EQ(model.contexts[*source->invocation_routes.back().caller_context_id].function_index,
              model.occurrences[*relay_call_occurrence].function_index);

    const auto reader_load_operation =
        std::ranges::find(reader_graph->operations, reader_load->operation, &GlobalDfgOperation::id);
    ASSERT_NE(reader_load_operation, reader_graph->operations.end());
    ASSERT_TRUE(reader_load_operation->output);
    const auto reader_load_value =
        find_model_occurrence(model, reader.function.key, SemanticNodeKind::value, *reader_load_operation->output);
    const auto writer_source_value =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::value, writer_store->inputs[2]);
    ASSERT_TRUE(reader_load_value);
    ASSERT_TRUE(writer_source_value);
    const auto transitive_transfer = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *writer_source_value &&
               relation.destination_occurrence == *reader_load_value &&
               relation.source_bits == SemanticBitRange{0U, 32U} &&
               relation.destination_bits == SemanticBitRange{0U, 32U} &&
               relation.boundary_occurrence == *load_occurrence &&
               relation.transformation == SemanticTransformationKind::memory_load &&
               std::ranges::find(relation.support_occurrences, *store_occurrence) !=
                   relation.support_occurrences.end() &&
               std::ranges::find(relation.support_occurrences, *reader_call_occurrence) !=
                   relation.support_occurrences.end() &&
               std::ranges::find(relation.support_occurrences, *relay_call_occurrence) !=
                   relation.support_occurrences.end();
    });
    ASSERT_NE(transitive_transfer, model.relations.end())
        << "The leaf STORE must link to the reader LOAD with both direct-call hops in the proof.";
    EXPECT_EQ(transitive_transfer->strength, SemanticEvidenceStrength::may)
        << "Each ABI hop is MAY, so composing the two hops must remain MAY.";
    EXPECT_EQ(transitive_transfer->guard, source->guard)
        << "The full target-qualified transitive memory guard must remain attached to the relation.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence,
                                    [&](const SemanticTypeEvidence& evidence) {
                                        return evidence.subject_occurrence == *writer_source_value &&
                                               evidence.kind == SemanticTypeKind::floating_point &&
                                               evidence.bit_width == 32U &&
                                               evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
                                               !evidence.has_explicit_subject_bits() &&
                                               evidence.strength == SemanticEvidenceStrength::may &&
                                               evidence.provenance_occurrence == *load_occurrence;
                                    }))
        << "The 32-bit reader FLOAT_ADD requirement must reach the complete 32-bit leaf STORE value through both "
           "calls.";
    const auto transfer_span = std::ranges::find(spans.spans(), "class_recovery.interprocedural_memory_type_transfers",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(transfer_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(transfer_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.interprocedural_memory_type_transfer.accepted_transitive_route_count" &&
               std::get_if<std::int64_t>(&attribute.value) && std::get<std::int64_t>(attribute.value) >= 1;
    }));
    EXPECT_TRUE(std::ranges::any_of(transfer_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.interprocedural_memory_type_transfer.maximum_accepted_route_depth" &&
               std::get_if<std::int64_t>(&attribute.value) && std::get<std::int64_t>(attribute.value) >= 2;
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.message == "Projected exact interprocedural memory value transfers into type constraints" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "accepted_transitive_route_count" && std::get_if<std::int64_t>(&field.value) &&
                          *std::get_if<std::int64_t>(&field.value) >= 1;
               });
    })) << "Structured logs must report accepted multi-hop memory type flow.";

    // Forward traversal starts at the leaf value and must climb two caller levels before reaching the reader LOAD.
    ASSERT_GE(writer_store->inputs.size(), 3U);
    const GlobalDfgValueFlowOrigin writer_value_origin{
        writer.function.key, writer_store->inputs[2], writer_graph->graph_version, {{0U, 32U}}};
    const auto forward_writer_value = global_dfg->forward_value_flow(writer_value_origin);
    EXPECT_FALSE(forward_writer_value.incomplete) << forward_writer_value.incomplete_reason;
    const GlobalDfgNodeRef writer_value_ref{writer.function.key, writer_graph->graph_version, writer_store->inputs[2], false};
    const GlobalDfgNodeRef reader_load_ref{reader.function.key, reader_graph->graph_version, *reader_load_operation->output, false};
    const GlobalDfgNodeRef writer_store_ref{writer.function.key, writer_graph->graph_version, writer_store->id, true};
    const GlobalDfgNodeRef reader_call_ref{reader.function.key, reader_graph->graph_version, reader_call.operation, true};
    const GlobalDfgNodeRef relay_call_ref{relay.function.key, relay_graph->graph_version, relay_call.operation, true};
    std::string forward_route_diagnostics =
        std::format("incomplete={} reason={} transitions={}; ", forward_writer_value.incomplete,
        forward_writer_value.incomplete_reason, forward_writer_value.transitions.size());
    for (const auto& transition : forward_writer_value.transitions) {
        std::string call_route;
        for (const auto& site : transition.call_chain)
            call_route += std::format("{}{}", call_route.empty() ? "" : " -> ", site);
        forward_route_diagnostics += std::format(
            "source={} destination={} operation={} call_depth={} call_route={} witnesses={} semantics={} precision={} "
            "guard={}; ",
            transition.source ? std::format("{}:{}", transition.source->function.entry.offset,
                                            transition.source->id) : "unknown",
            std::format("{}:{}", transition.destination.function.entry.offset, transition.destination.id),
            pcode_opcode_name(transition.operation), transition.call_chain.size(), call_route,
            transition.witnesses.size(),
            static_cast<unsigned>(transition.semantics), static_cast<unsigned>(transition.precision),
            transition.guard);
    }
    for (const auto& span : spans.spans()) {
        if (span.name != "global_dfg.value_flow.reverse_memory_consumers")
            continue;
        forward_route_diagnostics += "reverse_scan{";
        for (const auto& attribute : span.attributes) {
            if (attribute.key.find("reverse_memory.") == std::string::npos)
                continue;
            if (std::holds_alternative<std::int64_t>(attribute.value))
                forward_route_diagnostics += std::format("{}={},", attribute.key,
                                                          std::get<std::int64_t>(attribute.value));
            else if (std::holds_alternative<bool>(attribute.value))
                forward_route_diagnostics += std::format("{}={},", attribute.key,
                                                          std::get<bool>(attribute.value));
        }
        forward_route_diagnostics += "}; ";
    }
    const auto forward_writer_route =
        std::ranges::find_if(forward_writer_value.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
            return transition.source == writer_value_ref && transition.operation == PcodeOpcode::load &&
                   transition.call_chain == std::vector<GlobalDfgCallSiteId>{reader_call.id, relay_call.id};
        });
    ASSERT_NE(forward_writer_route, forward_writer_value.transitions.end())
        << "A leaf STORE source must reach the caller LOAD through the complete reader-to-relay call chain. "
        << forward_route_diagnostics;
    ASSERT_EQ(forward_writer_route->destination_ranges,
              (std::vector<GlobalDfgBitRange>{{0U, 32U}}));
    EXPECT_EQ(forward_writer_route->destination, reader_load_ref);
    EXPECT_EQ(forward_writer_route->source_ranges, (std::vector<GlobalDfgBitRange>{{0U, 32U}}));
    EXPECT_EQ(forward_writer_route->semantics, GlobalDfgValueFlowSemantics::exact_identity);
    EXPECT_EQ(forward_writer_route->precision, GlobalDfgValueFlowPrecision::exact_mapping);
    EXPECT_FALSE(forward_writer_route->guard.starts_with("unknown"));
    EXPECT_NE(std::ranges::find(forward_writer_route->witnesses, writer_store_ref),
              forward_writer_route->witnesses.end());
    EXPECT_NE(std::ranges::find(forward_writer_route->witnesses, reader_call_ref),
              forward_writer_route->witnesses.end());
    EXPECT_NE(std::ranges::find(forward_writer_route->witnesses, relay_call_ref),
              forward_writer_route->witnesses.end());
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "global_dfg.value_flow.reverse_memory_consumers")
            return false;
        // The reverse-index span must report both the ancestor graph walk and at least one resolved caller LOAD.
        const auto attribute_value = [&](std::string_view name) -> std::optional<std::int64_t> {
            const auto attribute = std::ranges::find_if(span.attributes, [&](const telemetry::Field& field) {
                return field.key == name && std::holds_alternative<std::int64_t>(field.value);
            });
            return attribute == span.attributes.end()
                       ? std::nullopt
                       : std::optional<std::int64_t>{std::get<std::int64_t>(attribute->value)};
        };
        return attribute_value("recode.global_dfg.value_flow.reverse_memory.function_count").value_or(0) >= 2 &&
               attribute_value("recode.global_dfg.value_flow.reverse_memory.resolved_load_count").value_or(0) >= 1 &&
               attribute_value("recode.global_dfg.value_flow.reverse_memory.call_path_count").value_or(0) >= 2 &&
               attribute_value("recode.global_dfg.value_flow.reverse_memory.max_call_path_depth").value_or(0) >= 2;
    })) << "Reverse caller discovery must report both bounded caller levels and the resolved reader LOAD.";

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto decoded_fact = std::ranges::find_if((*decoded)->memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence;
        });
    ASSERT_NE(decoded_fact, (*decoded)->memory_state_facts.end());
    EXPECT_TRUE(std::ranges::any_of(decoded_fact->alternatives, [&](const auto& alternative) {
        return alternative.sources.front().source_operation_occurrence == *store_occurrence &&
               alternative.invocation_routes.size() == 2U &&
               alternative.invocation_routes.front().call_occurrence == reader_call_occurrence &&
               alternative.invocation_routes.back().call_occurrence == relay_call_occurrence &&
               std::ranges::all_of(alternative.invocation_routes, [](const auto& route) {
                   return route.binding_complete && route.caller_context_id.has_value();
               });
    })) << "Both typed call hops and the exact leaf STORE must survive snapshot serialization.";

    verify_semantic_reports(
        *global_dfg, "OrdinaryFieldStoreAcrossTransitiveCalls",
        "A reader calls a forwarding helper, which calls a leaf writer. The reader then loads the same 32-bit "
        "field that the leaf stored and uses it as an f32 operand; the model must retain the complete two-hop route "
        "and exact bit mapping through the type-use constraint.",
        {{reader, reader_graph,
          "float read_after_update(Record *p) {\n"
          "    relay_update(p);\n"
          "    return *(float *)((unsigned char *)p + 0x10) + 1.0f;\n"
          "}"},
         {relay, relay_graph,
          "void relay_update(Record *p) {\n"
          "    write_payload(p);\n"
          "}"},
         {writer, writer_graph,
          "void write_payload(Record *p) {\n"
          "    p->payload = 0x4c3b2a19;\n"
          "}"}},
        model,
        {"The reader LOAD resolves to the exact STORE in the leaf writer.",
         "Both receiver-relative +0x10 routes and the full 32-bit source-to-memory mapping are preserved.",
         "The reader's f32 upper requirement reaches the leaf STORE value only as MAY and retains both call hops.",
         "Forward transparent traversal from the leaf value reaches the reader LOAD through both call sites.",
         "Snapshot reload retains the ordered reader-to-relay and relay-to-writer invocation bindings."},
        {},
        {"The resolver stops at the forwarding function or replaces the source with entry memory.",
         "Either invocation hop, its typed caller context, or exact source bit range is lost.",
         "The f32 type use is promoted to MUST despite MAY ABI bindings."},
        {writer_value_origin}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.memory_state_invocation_route_count" &&
                       std::holds_alternative<std::int64_t>(attribute.value) &&
                       std::get<std::int64_t>(attribute.value) >= 2;
            });
    })) << "Aggregate telemetry counts both hops in the interprocedural memory route.";
}

/// Verifies an upper-dword fragment from a callee's qword STORE reaches a selected packed bitfield in the caller.
/// This protects the distinction between a partial memory projection and an exact same-width COPY relation.
TEST(ClassRecoveryMemoryStateIntegration, ProjectsPackedFieldFromWiderCalleeStore) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t reader_entry = 0x826000U;
    constexpr std::uint64_t writer_entry = 0x826800U;
    auto [reader, writer] =
        packed_field_store_across_direct_call_fixture(reader_entry, writer_entry, **profile_result, false);

    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto reader_graph_result = global_dfg->build_function(reader);
    ASSERT_TRUE(reader_graph_result) << reader_graph_result.error().message;
    const auto& writer_graph = *writer_graph_result;
    const auto& reader_graph = *reader_graph_result;
    ASSERT_EQ(reader_graph->call_boundaries.size(), 1U);
    ASSERT_TRUE(
        global_dfg->update_call_targets(reader_graph->call_boundaries.front().id, {writer.function.key}, false));
    const auto reader_load = std::ranges::find_if(reader_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x14 && access.size_bytes == 4U;
        });
    ASSERT_NE(reader_load, reader_graph->memory_accesses.end());
    const auto writer_store = find_graph_operation(*writer_graph, PcodeOpcode::store);
    ASSERT_NE(writer_store, nullptr);

    GlobalDfgLocation memory_query{StorageLocation{"unique", 0U, reader_load->size_bytes},
                                   true, reader_load->memory_space};
    memory_query.memory_base = reader_load->normalized_base;
    memory_query.memory_offset = reader_load->normalized_offset;
    const auto raw_memory = global_dfg->resolve_value_at(
        reader.function.key,
        GlobalDfgProgramPoint{reader_load->operation, GlobalDfgPointPosition::before,
                              reader_graph->graph_version},
        memory_query);
    ASSERT_TRUE(raw_memory) << raw_memory.error().message;
    ASSERT_FALSE(raw_memory->alternatives.empty());
    const auto& raw_components = raw_memory->alternatives.front().value.memory_components;
    ASSERT_EQ(raw_components.size(), 1U)
        << "The dword LOAD must be represented by its single exact component of the callee's qword STORE.";
    EXPECT_EQ(raw_components.front().source_store,
              (std::optional<GlobalDfgNodeRef>{
                  GlobalDfgNodeRef{writer.function.key, writer_graph->graph_version, writer_store->id, true}}));
    EXPECT_EQ(raw_components.front().source_byte_offset, 4U);
    EXPECT_EQ(raw_components.front().destination_byte_offset, 0U);
    EXPECT_EQ(raw_components.front().size_bytes, 4U);

    const auto model_result = service->build(*global_dfg, "packed-interprocedural-fragment-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto load_occurrence =
        find_model_occurrence(model, reader.function.key, SemanticNodeKind::operation, reader_load->operation);
    const auto store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(store_occurrence);
    const auto packed_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence &&
                   fact.logical_bits == SemanticBitRange{3U, 8U};
        });
    ASSERT_NE(packed_fact, model.memory_state_facts.end())
        << "fields=" << model.fields.size() << ", memory facts=" << model.memory_state_facts.size()
        << ", frontiers=" << model.frontiers.size();
    EXPECT_TRUE(packed_fact->complete);
    EXPECT_EQ(packed_fact->strength, SemanticEvidenceStrength::must);
    ASSERT_EQ(packed_fact->bit_mappings.size(), 1U);
    EXPECT_EQ(packed_fact->bit_mappings.front().memory_bits, (SemanticBitRange{3U, 8U}));
    const auto source = std::ranges::find_if(packed_fact->alternatives,
        [&](const SemanticMemoryStateAlternative& alternative) {
            return alternative.sources.front().source_operation_occurrence == *store_occurrence;
        });
    ASSERT_NE(source, packed_fact->alternatives.end())
        << "The selected five-bit observation must retain the wider source STORE.";
    EXPECT_EQ(source->strength, SemanticEvidenceStrength::must);
    ASSERT_EQ(source->sources.front().source_bit_mappings.size(), 1U);
    EXPECT_EQ(source->sources.front().source_bit_mappings.front().source_value_bits, (SemanticBitRange{32U, 64U}));
    EXPECT_EQ(source->sources.front().source_bit_mappings.front().memory_bits, (SemanticBitRange{0U, 32U}));
    ASSERT_EQ(source->invocation_routes.size(), 1U);
    EXPECT_TRUE(source->invocation_routes.front().binding_complete);
    EXPECT_EQ(source->invocation_routes.front().caller_memory_offset, 0x14);
    EXPECT_EQ(source->invocation_routes.front().callee_memory_offset, 0x14);
    const auto load_operation =
        std::ranges::find(reader_graph->operations, reader_load->operation, &GlobalDfgOperation::id);
    ASSERT_NE(load_operation, reader_graph->operations.end());
    ASSERT_TRUE(load_operation->output);
    const auto load_value_occurrence =
        find_model_occurrence(model, reader.function.key, SemanticNodeKind::value, *load_operation->output);
    ASSERT_TRUE(load_value_occurrence);
    const auto source_value_occurrence = source->sources.front().value_occurrence;
    const auto partial_transfer = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == source_value_occurrence &&
               relation.destination_occurrence == *load_value_occurrence &&
               relation.source_bits == SemanticBitRange{32U, 64U} &&
               relation.destination_bits == SemanticBitRange{0U, 32U} &&
               relation.boundary_occurrence == *load_occurrence &&
               relation.transformation == SemanticTransformationKind::memory_load &&
               std::ranges::find(relation.support_occurrences, *store_occurrence) != relation.support_occurrences.end();
    });
    ASSERT_NE(partial_transfer, model.relations.end())
        << "The exact upper-dword fragment must connect only source bits [32,64) to LOAD bits [0,32).";
    EXPECT_EQ(partial_transfer->strength, SemanticEvidenceStrength::may)
        << "The caller/callee ABI binding is MAY, so the partial transfer must keep the weaker certainty.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == source_value_occurrence && evidence.kind == SemanticTypeKind::integer &&
               evidence.bit_width == 32U && evidence.has_explicit_subject_bits() &&
               evidence.subject_bits == SemanticBitRange{32U, 64U} &&
               evidence.strength == SemanticEvidenceStrength::may && evidence.provenance_occurrence == *load_occurrence;
    })) << "The caller's dword integer use must constrain only the matching upper dword of the callee value.";
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == source_value_occurrence && evidence.kind == SemanticTypeKind::integer &&
               evidence.provenance_occurrence == *load_occurrence && !evidence.has_explicit_subject_bits();
    })) << "The 32-bit integer use must not be widened to the full 64-bit STORE value.";
    const auto memory_type_span = std::ranges::find(
        spans.spans(), "class_recovery.interprocedural_memory_type_transfers", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(memory_type_span, spans.spans().end());
    const auto partial_source_count = std::ranges::find(
        memory_type_span->attributes,
        "class_recovery.interprocedural_memory_type_transfer.accepted_partial_source_count", &telemetry::Field::key);
    ASSERT_NE(partial_source_count, memory_type_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(partial_source_count->value));
    EXPECT_GE(std::get<std::int64_t>(partial_source_count->value), 1);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.message == "Projected exact interprocedural memory value transfers into type constraints" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "accepted_partial_source_count" && std::get_if<std::int64_t>(&field.value) &&
                          *std::get_if<std::int64_t>(&field.value) >= 1;
               });
    })) << "Structured logs should distinguish accepted partial-source transfers.";
    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto decoded_fact = std::ranges::find_if((*decoded)->memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence &&
                   fact.logical_bits == SemanticBitRange{3U, 8U};
        });
    ASSERT_NE(decoded_fact, (*decoded)->memory_state_facts.end());
    EXPECT_TRUE(std::ranges::any_of(decoded_fact->alternatives, [&](const auto& alternative) {
        return alternative.sources.front().source_operation_occurrence == *store_occurrence &&
               alternative.sources.front().source_bit_mappings == source->sources.front().source_bit_mappings &&
               alternative.invocation_routes.size() == 1U &&
               alternative.invocation_routes.front().binding_complete;
    })) << "The sliced qword source coordinates and exact call route must survive snapshot reload.";

    verify_semantic_reports(
        *global_dfg, "PackedFieldSourceFragmentAcrossDirectCall",
        "The callee writes a qword at object+0x10. The caller reads the upper dword at object+0x14, then extracts "
        "bits [3,8). The memory fact must map source bits [32,64) to the dword container [0,32), while the selected "
        "field remains only [3,8) of that container.",
        {{reader, reader_graph,
          "unsigned int read_flag(Record *p) {\n"
          "    write_wide_word(p);\n"
          "    unsigned int upper = *(unsigned int *)((unsigned char *)p + 0x14);\n"
          "    return (upper >> 3) & 0x1f;\n"
          "}"},
         {writer, writer_graph,
          "void write_wide_word(Record *p) {\n"
          "    *(unsigned long long *)((unsigned char *)p + 0x10) = 0x1122334455667788;\n"
          "}"}},
        model,
        {"The dword LOAD resolves to the upper four bytes of the callee's exact qword STORE.",
         "The source-value bits [32,64) map to memory-container bits [0,32), while the packed field selects only "
         "[3,8).",
         "The direct invocation route and its exact +0x14 address binding remain complete."},
        {"The reader's integer use reaches source bits [32,64) as a MAY constraint because the ABI binding is MAY."},
        {"A partial fragment is mislabeled as a full-width COPY or same-offset source mapping.",
         "The reader loses the exact callee STORE or the selected packed bit interval."},
        {GlobalDfgValueFlowOrigin{
             writer.function.key, writer_store->inputs[2], writer_graph->graph_version, {{32U, 64U}}},
         GlobalDfgValueFlowOrigin{
             reader.function.key, *load_operation->output, reader_graph->graph_version, {{0U, 32U}}}},
        {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Verifies a big-endian dword LOAD composes the source STORE's physical byte scatter with the LOAD's byte order.
/// The resulting logical transfer is one exact low-dword range, never a whole-qword COPY.
TEST(ClassRecoveryMemoryStateIntegration, ProjectsPackedBigEndianFieldFromWiderCalleeStore) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t reader_entry = 0x827000U;
    constexpr std::uint64_t writer_entry = 0x827800U;
    auto [reader, writer] =
        packed_field_store_across_direct_call_fixture(reader_entry, writer_entry, **profile_result, true);
    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto reader_graph_result = global_dfg->build_function(reader);
    ASSERT_TRUE(reader_graph_result) << reader_graph_result.error().message;
    const auto& writer_graph = *writer_graph_result;
    const auto& reader_graph = *reader_graph_result;
    ASSERT_EQ(reader_graph->call_boundaries.size(), 1U);
    ASSERT_TRUE(
        global_dfg->update_call_targets(reader_graph->call_boundaries.front().id, {writer.function.key}, false));
    const auto reader_load = std::ranges::find_if(reader_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x14 && access.size_bytes == 4U;
        });
    ASSERT_NE(reader_load, reader_graph->memory_accesses.end());
    const auto writer_store = find_graph_operation(*writer_graph, PcodeOpcode::store);
    ASSERT_NE(writer_store, nullptr);
    ASSERT_EQ(writer_store->inputs.size(), 3U);
    const auto model_result = service->build(*global_dfg, "packed-big-endian-interprocedural-fragment-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto load_occurrence =
        find_model_occurrence(model, reader.function.key, SemanticNodeKind::operation, reader_load->operation);
    const auto store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(store_occurrence);
    const auto packed_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence &&
                   fact.logical_bits == SemanticBitRange{27U, 32U};
        });
    ASSERT_NE(packed_fact, model.memory_state_facts.end())
        << "fields=" << model.fields.size() << ", memory facts=" << model.memory_state_facts.size()
        << ", frontiers=" << model.frontiers.size();
    EXPECT_TRUE(packed_fact->complete);
    EXPECT_EQ(packed_fact->strength, SemanticEvidenceStrength::must);
    ASSERT_EQ(packed_fact->bit_mappings.size(), 1U);
    EXPECT_EQ(packed_fact->bit_mappings.front().value_bits, (SemanticBitRange{0U, 5U}));
    EXPECT_EQ(packed_fact->bit_mappings.front().memory_bits, (SemanticBitRange{27U, 32U}));
    const auto source = std::ranges::find_if(packed_fact->alternatives,
        [&](const SemanticMemoryStateAlternative& alternative) {
            return alternative.sources.front().source_operation_occurrence == *store_occurrence;
        });
    ASSERT_NE(source, packed_fact->alternatives.end());
    EXPECT_EQ(source->constant_value, 0x55667788U);
    const std::vector<SemanticMemoryValueBitMapping> expected_source_mapping{
        {{0U, 8U}, {24U, 32U}}, {{8U, 16U}, {16U, 24U}},
        {{16U, 24U}, {8U, 16U}}, {{24U, 32U}, {0U, 8U}}};
    EXPECT_EQ(source->sources.front().source_bit_mappings, expected_source_mapping);
    ASSERT_EQ(source->invocation_routes.size(), 1U);
    EXPECT_TRUE(source->invocation_routes.front().binding_complete);
    EXPECT_EQ(source->invocation_routes.front().caller_memory_offset, 0x14);
    EXPECT_EQ(source->invocation_routes.front().callee_memory_offset, 0x14);
    const auto load_operation =
        std::ranges::find(reader_graph->operations, reader_load->operation, &GlobalDfgOperation::id);
    ASSERT_NE(load_operation, reader_graph->operations.end());
    ASSERT_TRUE(load_operation->output);
    const auto load_value_occurrence =
        find_model_occurrence(model, reader.function.key, SemanticNodeKind::value, *load_operation->output);
    ASSERT_TRUE(load_value_occurrence);
    const auto writer_source_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::value, writer_store->inputs[2]);
    ASSERT_TRUE(writer_source_occurrence);
    const auto composed_transfer = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *writer_source_occurrence &&
               relation.destination_occurrence == *load_value_occurrence &&
               relation.boundary_occurrence == *load_occurrence &&
               relation.transformation == SemanticTransformationKind::memory_load;
    });
    ASSERT_NE(composed_transfer, model.relations.end())
        << "The source and LOAD byte-order maps should cancel into one logical [0,32) transfer.";
    EXPECT_EQ(composed_transfer->source_bits, (SemanticBitRange{0U, 32U}));
    EXPECT_EQ(composed_transfer->destination_bits, (SemanticBitRange{0U, 32U}));
    EXPECT_EQ(composed_transfer->transformation, SemanticTransformationKind::memory_load);
    EXPECT_TRUE(std::ranges::contains(composed_transfer->support_occurrences, *store_occurrence));
    EXPECT_TRUE(std::ranges::contains(composed_transfer->support_occurrences, *load_occurrence));
    const auto source_integer_use =
        std::ranges::find_if(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == *writer_source_occurrence &&
                   evidence.kind == SemanticTypeKind::integer && evidence.bit_width == 32U &&
                   evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
                   evidence.provenance_occurrence == *load_occurrence &&
                   evidence.subject_bits == SemanticBitRange{0U, 32U};
        });
    ASSERT_NE(source_integer_use, model.type_evidence.end())
        << "The caller's integer use must reach only the low-significance dword of the qword STORE value.";
    const auto memory_type_span = std::ranges::find(
        spans.spans(), "class_recovery.interprocedural_memory_type_transfers", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(memory_type_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(memory_type_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key ==
                   "class_recovery.interprocedural_memory_type_transfer.accepted_composed_segment_mapping_count" &&
               std::get_if<std::int64_t>(&attribute.value) && *std::get_if<std::int64_t>(&attribute.value) >= 1;
    })) << "The transfer span must report that multi-segment physical mappings composed into a logical range.";
    EXPECT_TRUE(std::ranges::any_of(memory_type_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key ==
                   "class_recovery.interprocedural_memory_type_transfer.rejected_scattered_mapping_count" &&
               std::get_if<std::int64_t>(&attribute.value) && *std::get_if<std::int64_t>(&attribute.value) == 0;
    })) << "A scatter that composes to an affine value mapping must not be reported as rejected.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Projected exact interprocedural memory value transfers into type constraints" &&
               std::ranges::any_of(log.fields,
                                   [](const telemetry::Field& field) {
                                       return field.key == "accepted_composed_segment_mapping_count" &&
                                              std::get_if<std::int64_t>(&field.value) &&
                                              *std::get_if<std::int64_t>(&field.value) >= 1;
                                   }) &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "rejected_scattered_mapping_count" && std::get_if<std::int64_t>(&field.value) &&
                          *std::get_if<std::int64_t>(&field.value) == 0;
               });
    })) << "Structured logs must expose successful endian composition and residual scatter counts.";

    verify_semantic_reports(
        *global_dfg, "PackedFieldSourceFragmentAcrossBigEndianDirectCall",
        "A big-endian callee writes a qword at object+0x10. The caller reads the dword at object+0x14, which is "
        "the low-significance half of that qword, and extracts value bits [3,8), occupying address-ordered "
        "container bits [27,32). The report must preserve all four reversed physical mappings and show their "
        "composition into an exact source [0,32) to LOAD [0,32) value transfer.",
        {{reader, reader_graph,
          "unsigned int read_flag(Record *p) {\n"
          "    write_wide_word(p);\n"
          "    unsigned int low_significance = *(unsigned int *)((unsigned char *)p + 0x14);\n"
          "    return (low_significance >> 3) & 0x1f;\n"
          "}"},
         {writer, writer_graph,
          "void write_wide_word(Record *p) {\n"
          "    *(unsigned long long *)((unsigned char *)p + 0x10) = 0x1122334455667788;\n"
          "}"}},
        model,
        {"The dword LOAD resolves to the higher-address, low-significance fragment of the qword STORE.",
         "Big-endian source bytes map in reverse significance order while preserving the selected physical [27,32) bit "
         "lane.",
         "The exact direct-call route remains complete alongside the four byte-level source mappings.",
         "The STORE and LOAD endian maps compose into source bits [0,32) to LOAD bits [0,32); the caller's 32-bit "
         "integer requirement applies to only that low-significance source dword."},
        {},
        {"Physical address-order mappings are mistaken for four unrelated logical source-to-LOAD fragments.",
         "The caller's 32-bit upper requirement is attached to all 64 source bits rather than the selected [0,32) "
         "lane.",
         "The selected five-bit field is assigned to the wrong address-ordered byte lane."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Verifies a known exact callee STORE stays useful when the same CALL retains an unresolved target alternative.
/// The exact route must be weakened to MAY and accompanied by a frontier rather than promoted to exhaustive state.
TEST(ClassRecoveryMemoryStateIntegration, KeepsOrdinaryCalleeStoreBesideResidualTarget) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t caller_entry = 0x823000U;
    constexpr std::uint64_t writer_entry = 0x823800U;
    auto [caller, writer] =
        ordinary_field_store_across_direct_call_fixture(caller_entry, writer_entry, **profile_result);

    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto& writer_graph = *writer_graph_result;
    const auto& caller_graph = *caller_graph_result;
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    ASSERT_TRUE(global_dfg->update_call_targets(caller_graph->call_boundaries.front().id, {writer.function.key}, true));
    const auto caller_load = std::ranges::find_if(caller_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x10 && access.size_bytes == 4U;
        });
    ASSERT_NE(caller_load, caller_graph->memory_accesses.end());
    const auto writer_store = find_graph_operation(*writer_graph, PcodeOpcode::store);
    ASSERT_NE(writer_store, nullptr);

    const auto model_result = service->build(*global_dfg, "ordinary-call-field-residual-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto load_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_load->operation);
    ASSERT_TRUE(load_occurrence);
    const auto source_store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
    ASSERT_TRUE(source_store_occurrence);
    const auto state_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence;
        });
    ASSERT_NE(state_fact, model.memory_state_facts.end())
        << "fields=" << model.fields.size() << ", memory facts=" << model.memory_state_facts.size()
        << ", frontiers=" << model.frontiers.size();
    EXPECT_FALSE(model.complete);
    EXPECT_FALSE(state_fact->complete);
    EXPECT_EQ(state_fact->strength, SemanticEvidenceStrength::may);
    const auto known_source = std::ranges::find_if(state_fact->alternatives,
        [&](const SemanticMemoryStateAlternative& alternative) {
            return alternative.sources.front().source_operation_occurrence == *source_store_occurrence;
        });
    ASSERT_NE(known_source, state_fact->alternatives.end())
        << "The listed callee must remain a visible memory source despite the residual target.";
    EXPECT_EQ(known_source->strength, SemanticEvidenceStrength::may);
    ASSERT_TRUE(known_source->invocation_routes_complete);
    ASSERT_EQ(known_source->invocation_routes.size(), 1U);
    EXPECT_TRUE(known_source->invocation_routes.front().binding_complete)
        << "The known route can be exact even though the complete call target set is open.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.occurrence == *load_occurrence || frontier.object_group == state_fact->owner_group;
    })) << "The unresolved target must remain visible beside the known STORE route.";

    verify_semantic_reports(
        *global_dfg, "OrdinaryFieldStoreWithResidualTarget",
        "A caller reads a field after a call with one known writer and one unresolved target. The known STORE is "
        "retained as a guarded MAY source, and the state fact remains incomplete because another callee may write.",
        {{caller, caller_graph,
          "unsigned int read_after_open_update(Record *p) {\n"
          "    write_payload_or_unknown(p);\n"
          "    return p->payload;\n"
          "}"},
         {writer, writer_graph,
          "void write_payload(Record *p) {\n"
          "    p->payload = 0x5a6b7c8d;\n"
          "}"}},
        model,
        {"The exact listed writer STORE remains linked to the post-call field LOAD.",
         "The known source is MAY and carries a complete binding for its listed call route."},
        {"The target set has a residual unknown alternative, so the memory fact remains incomplete."},
        {"The known target is incorrectly treated as exhaustive or dropped with the unknown target."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Verifies a residual target stays open beside exact writer routes that share one joined memory access.
/// The known writer must remain useful evidence for both guarded paths, while the unknown candidate must prevent
/// the joined current-state fact from claiming complete or MUST coverage.
TEST(ClassRecoveryMemoryStateIntegration, KeepsResidualTargetUnknownBesideKnownStoreRoutes) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t caller_entry = 0x820000U;
    constexpr std::uint64_t relay_entry = 0x820800U;
    constexpr std::uint64_t writer_entry = 0x821000U;
    auto [caller, relay, writer] =
        guarded_shared_callee_memory_state_fixture(caller_entry, relay_entry, writer_entry, **profile_result);

    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto relay_graph_result = global_dfg->build_function(relay);
    ASSERT_TRUE(relay_graph_result) << relay_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto& writer_graph = *writer_graph_result;
    const auto& relay_graph = *relay_graph_result;
    const auto& caller_graph = *caller_graph_result;
    ASSERT_EQ(caller_graph->call_boundaries.size(), 2U);
    ASSERT_EQ(relay_graph->call_boundaries.size(), 1U);
    const auto relay_call = relay_graph->call_boundaries.front();
    ASSERT_TRUE(global_dfg->update_call_targets(relay_call.id, {writer.function.key}, true));
    for (const auto& call : caller_graph->call_boundaries)
        ASSERT_TRUE(global_dfg->update_call_targets(call.id, {relay.function.key}, false));

    const auto payload_access = std::ranges::find_if(caller_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x10;
        });
    ASSERT_NE(payload_access, caller_graph->memory_accesses.end());
    const auto writer_store = find_graph_operation(*writer_graph, PcodeOpcode::store);
    ASSERT_NE(writer_store, nullptr);
    const auto discriminator_result = global_dfg->analyze_discriminator(GlobalDfgObjectFamilyCandidate{
        caller.function.key, recode::services::global_dfg::tests::storage("register", 0x38U, 8U),
        0x10, 0x14, caller_graph->graph_version});
    ASSERT_TRUE(discriminator_result.incomplete)
        << "The unresolved target must keep the Global DFG discriminator query incomplete.";
    const auto known_raw_evidence = std::ranges::find_if(discriminator_result.evidence,
        [&](const GlobalDfgDiscriminatorEvidence& evidence) {
            return evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store &&
                   evidence.discriminator_function == writer.function.key &&
                   evidence.state_call_context_guards.size() == 2U;
        });
    ASSERT_NE(known_raw_evidence, discriminator_result.evidence.end())
        << "The resolver must keep its exact known writer route even when the callsite has a residual target.";
    EXPECT_FALSE(known_raw_evidence->state_alternatives_complete);
    EXPECT_EQ(known_raw_evidence->state_certainty, GlobalDfgProofState::may);
    EXPECT_EQ(known_raw_evidence->state_alternative_certainty, GlobalDfgProofState::may);

    const auto model_result = service->build(*global_dfg, "guarded-residual-shared-writer-routes-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto payload_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, payload_access->operation);
    ASSERT_TRUE(payload_occurrence);
    const auto writer_store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
    ASSERT_TRUE(writer_store_occurrence);
    const auto state_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *payload_occurrence;
        });
    ASSERT_NE(state_fact, model.memory_state_facts.end());
    EXPECT_FALSE(model.complete);
    EXPECT_FALSE(state_fact->complete)
        << "One residual target leaves the joined field-state query open even with exact known STORE routes.";
    EXPECT_EQ(state_fact->strength, SemanticEvidenceStrength::may);

    std::set<std::uint32_t> known_call_sites;
    std::set<std::string> known_guards;
    std::size_t known_route_count{};
    for (const auto& alternative : state_fact->alternatives) {
        if (alternative.sources.front().source_operation_occurrence != *writer_store_occurrence)
            continue;
        ++known_route_count;
        ASSERT_EQ(alternative.strength, SemanticEvidenceStrength::may);
        ASSERT_TRUE(alternative.invocation_routes_complete);
        ASSERT_EQ(alternative.invocation_routes.size(), 2U);
        ASSERT_TRUE(alternative.invocation_routes.front().call_occurrence);
        ASSERT_TRUE(alternative.invocation_routes.front().caller_context_id)
            << "The known route remains linked to the caller's typed context beside residual uncertainty.";
        known_call_sites.insert(*alternative.invocation_routes.front().call_occurrence);
        known_guards.insert(alternative.invocation_routes.front().guard);
    }
    EXPECT_EQ(known_route_count, 2U);
    EXPECT_EQ(known_call_sites.size(), 2U);
    EXPECT_EQ(known_guards.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.object_group == state_fact->owner_group || frontier.occurrence == *payload_occurrence;
    })) << "The residual alternative must remain visible as an explicit semantic frontier.";
    const auto joined_field_access =
        std::ranges::find_if(caller_graph->memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
            if (access.is_write || access.normalized_offset != 4)
                return false;
            const auto operation =
                std::ranges::find(caller_graph->operations, access.operation, &GlobalDfgOperation::id);
            return operation != caller_graph->operations.end() &&
                   operation->instruction_address.offset == caller_entry + 8U;
        });
    ASSERT_NE(joined_field_access, caller_graph->memory_accesses.end());
    const auto joined_field_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, joined_field_access->operation);
    ASSERT_TRUE(joined_field_occurrence);
    const auto joined_field_fact =
        std::ranges::find_if(model.memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *joined_field_occurrence && fact.byte_offset == 4 &&
                   fact.access_width_bytes == 4U;
        });
    ASSERT_NE(joined_field_fact, model.memory_state_facts.end());
    EXPECT_FALSE(joined_field_fact->complete);
    EXPECT_EQ(joined_field_fact->strength, SemanticEvidenceStrength::may);
    const auto joined_operation =
        std::ranges::find(caller_graph->operations, joined_field_access->operation, &GlobalDfgOperation::id);
    ASSERT_NE(joined_operation, caller_graph->operations.end());
    ASSERT_TRUE(joined_operation->output);
    const auto joined_field_value =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::value, *joined_operation->output);
    const auto writer_stored_value =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::value, writer_store->inputs[2]);
    ASSERT_TRUE(joined_field_value);
    ASSERT_TRUE(writer_stored_value);
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *writer_stored_value &&
               relation.destination_occurrence == *joined_field_value &&
               relation.boundary_occurrence == joined_field_occurrence &&
               relation.transformation == SemanticTransformationKind::memory_load;
    })) << "Known writer routes cannot authorize an exact transfer while the residual memory alternative is open.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.frontier_count" &&
                       std::holds_alternative<std::int64_t>(attribute.value) &&
                       std::get<std::int64_t>(attribute.value) > 0;
            });
    })) << "The aggregate build span must expose bounded incompleteness without dropping the known routes.";

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto decoded_fact = std::ranges::find_if((*decoded)->memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *payload_occurrence;
        });
    ASSERT_NE(decoded_fact, (*decoded)->memory_state_facts.end());
    EXPECT_FALSE(decoded_fact->complete);
    EXPECT_EQ(std::ranges::count_if(decoded_fact->alternatives, [&](const auto& alternative) {
        return alternative.sources.front().source_operation_occurrence == *writer_store_occurrence &&
               alternative.strength == SemanticEvidenceStrength::may &&
               alternative.invocation_routes.size() == 2U;
    }), 2U) << "Snapshot reconstruction must retain known routes and their incomplete certainty.";

    verify_semantic_reports(
        *global_dfg, "KnownAndResidualSharedCalleeMemoryRoutesRemainOpen",
        "Two guarded caller branches reach a known writer through one relay, but the relay also has an unresolved "
        "target. The exact writer STORE remains visible on both routes while the current state stays incomplete.",
        {{caller, caller_graph,
          "struct GuardedRecord { unsigned int type; unsigned int padding; unsigned int payload; };\n"
          "float read_after_unknown_target(GuardedRecord *p) {\n"
          "    if (p->type == 1) relay_update(p); else relay_update(p);\n"
          "    // The fixture retains a payload LOAD to inspect a separate memory range.\n"
          "    (void)p->payload;\n"
          "    union { unsigned int bits; float value; } type_as_float;\n"
          "    type_as_float.bits = p->type;\n"
          "    return type_as_float.value + 1.0f;\n"
          "}"},
         {relay, relay_graph, "void relay_update(GuardedRecord *p) { update_type(p); /* one target unresolved */ }"},
         {writer, writer_graph, "void update_type(GuardedRecord *p) { p->type = 2; }"}},
        model,
        {"Both known caller callsites preserve a separate exact route to the shared writer STORE.",
         "Known route guards and full-width object substitutions survive beside an unresolved target."},
        {"The joined current-state fact remains MAY and incomplete because the relay has a residual target."},
        {"A known candidate suppresses the residual unknown alternative or makes the STORE unconditional.",
         "Known STORE routes create an exact-bit or type-use transfer while the joined LOAD state remains open."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Carries an f32 field-use requirement through one exhaustively resolved CALLIND memory route.
/// The target set is closed by the query overlay and the relation must retain the exact call boundary and STORE.
TEST(ClassRecoveryMemoryStateIntegration, ProjectsTypeUseAcrossClosedIndirectMemoryRoute) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    constexpr std::uint64_t caller_entry = 0x830000U;
    constexpr std::uint64_t writer_entry = 0x830800U;
    auto [caller, writer] = indirect_field_store_fixture(caller_entry, writer_entry, **profile_result);

    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto& writer_graph = *writer_graph_result;
    const auto& caller_graph = *caller_graph_result;
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    const auto& indirect_call = caller_graph->call_boundaries.front();
    ASSERT_EQ(indirect_call.kind, GlobalDfgCallKind::indirect);
    const auto indirect_call_operation = find_graph_operation(*caller_graph, PcodeOpcode::call_ind);
    ASSERT_NE(indirect_call_operation, nullptr);
    ASSERT_EQ(indirect_call.operation, indirect_call_operation->id);
    ASSERT_TRUE(global_dfg->update_call_targets(indirect_call.id, {writer.function.key}, false));

    const auto writer_store = find_graph_operation(*writer_graph, PcodeOpcode::store);
    const auto caller_load = find_graph_operation(*caller_graph, PcodeOpcode::load);
    const auto caller_float_use = find_graph_operation(*caller_graph, PcodeOpcode::float_mult);
    ASSERT_NE(writer_store, nullptr);
    ASSERT_NE(caller_load, nullptr);
    ASSERT_NE(caller_float_use, nullptr);
    ASSERT_EQ(writer_store->inputs.size(), 3U);
    ASSERT_TRUE(caller_load->output);
    ASSERT_EQ(caller_float_use->inputs.front(), *caller_load->output);

    const auto model_result = service->build(*global_dfg, "closed-indirect-memory-type-flow-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto call_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, indirect_call.operation);
    const auto store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
    const auto source_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::value, writer_store->inputs[2]);
    const auto load_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_load->id);
    const auto destination_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::value, *caller_load->output);
    ASSERT_TRUE(call_occurrence);
    ASSERT_TRUE(store_occurrence);
    ASSERT_TRUE(source_occurrence);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(destination_occurrence);

    const auto target_fact = std::ranges::find_if(model.indirect_call_targets, [&](const auto& candidate) {
        return candidate.call_occurrence == *call_occurrence;
    });
    ASSERT_NE(target_fact, model.indirect_call_targets.end());
    EXPECT_FALSE(target_fact->residual_unknown);
    EXPECT_FALSE(target_fact->expression_resolution_complete)
        << "The explicit closed target overlay supplies an exhaustive set for this unresolved entry register.";
    ASSERT_EQ(target_fact->candidate_function_indexes.size(), 1U);
    EXPECT_EQ(model.functions[target_fact->candidate_function_indexes.front()].function, writer.function.key);

    const auto memory_fact = std::ranges::find_if(model.memory_state_facts, [&](const auto& candidate) {
        return candidate.access_operation_occurrence == *load_occurrence;
    });
    ASSERT_NE(memory_fact, model.memory_state_facts.end()) << describe_memory_state_facts(model);
    ASSERT_TRUE(memory_fact->complete);
    ASSERT_EQ(memory_fact->strength, SemanticEvidenceStrength::must);
    ASSERT_EQ(memory_fact->alternatives.size(), 1U);
    const auto& alternative = memory_fact->alternatives.front();
    ASSERT_EQ(alternative.sources.size(), 1U);
    ASSERT_EQ(alternative.sources.front().source_operation_occurrence, *store_occurrence);
    ASSERT_EQ(alternative.invocation_routes.size(), 1U);
    ASSERT_TRUE(alternative.invocation_routes_complete);
    ASSERT_TRUE(alternative.invocation_routes.front().call_occurrence);
    EXPECT_EQ(*alternative.invocation_routes.front().call_occurrence, *call_occurrence);
    ASSERT_EQ(alternative.invocation_routes.front().argument_relation_indexes.size(), 1U);

    const auto exact_memory_relation = std::ranges::find_if(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::exact_bits && relation.source_occurrence == *source_occurrence &&
               relation.destination_occurrence == *destination_occurrence &&
               relation.source_bits == SemanticBitRange{0U, 32U} &&
               relation.destination_bits == SemanticBitRange{0U, 32U} &&
               relation.boundary_occurrence == *load_occurrence &&
               relation.transformation == SemanticTransformationKind::memory_load;
    });
    ASSERT_NE(exact_memory_relation, model.relations.end())
        << "A closed target-qualified CALLIND route should carry the exact STORE value into the LOAD result.";
    const auto& pointer_binding =
        model.relations[alternative.invocation_routes.front().argument_relation_indexes.front()];
    const auto expected_strength = static_cast<SemanticEvidenceStrength>(
        std::max(std::to_underlying(memory_fact->strength),
                 std::max(std::to_underlying(alternative.strength), std::to_underlying(pointer_binding.strength))));
    EXPECT_EQ(expected_strength, SemanticEvidenceStrength::may)
        << "A listed CALLIND candidate and its ABI binding keep this interprocedural evidence at MAY strength.";
    EXPECT_EQ(exact_memory_relation->strength, expected_strength)
        << "Indirect dispatch certainty must remain bounded by the memory, target, and ABI-binding premises.";
    EXPECT_TRUE(std::ranges::find(exact_memory_relation->support_occurrences, *call_occurrence) !=
                exact_memory_relation->support_occurrences.end());
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *source_occurrence && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bit_width == 32U && evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.provenance_occurrence == *load_occurrence && evidence.strength == expected_strength;
    })) << "The caller's FLOAT_MULT requirement should reach the value written by the selected callee.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.interprocedural_memory_type_transfers" &&
               std::ranges::any_of(span.attributes,
                                   [](const telemetry::Field& attribute) {
                                       return attribute.key == "class_recovery.interprocedural_memory_type_transfer."
                                                               "validated_indirect_route_hop_count" &&
                                              std::holds_alternative<std::int64_t>(attribute.value) &&
                                              std::get<std::int64_t>(attribute.value) == 1;
                                   }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.interprocedural_memory_type_transfer.accepted_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 1;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Projected exact interprocedural memory value transfers into type constraints";
    }));

    verify_semantic_reports(
        *global_dfg, "ClosedIndirectMemoryRouteCarriesTypeUse",
        "A CALLIND target overlay closes one writer candidate. That function stores a four-byte value to object "
        "offset +0x10; after the call, the caller loads and multiplies the same field as f32. The model should retain "
        "the target-qualified call route and propagate the type use to the exact STORE value.",
        {{caller, caller_graph,
          "struct Sample { float field_0x10; };\n"
          "float read_after_indirect_write(Sample *p, float value) {\n"
          "    indirect_writer(p, value); // query-local overlay closes the unresolved CALLIND target\n"
          "    return p->field_0x10 * 2.0f;\n"
          "}"},
         {writer, writer_graph,
          "struct Sample { float field_0x10; };\n"
          "void indirect_writer(Sample *p, float value) {\n"
          "    p->field_0x10 = value;\n"
          "}"}},
        model,
        {"The CALLIND target fact names the writer and has no residual unknown target.",
         "The exact receiver-relative STORE-to-LOAD route retains the CALLIND occurrence and ABI argument evidence.",
         "The caller's f32 upper requirement reaches the writer's stored value at MAY strength."},
        {},
        {"A direct-call-only gate drops an otherwise exhaustive indirect memory route.",
         "A selected CALLIND candidate is reported as an unconditional exact copy without preserving its proof."},
        {}, {GlobalDfgSliceOrigin{caller.function.key, *caller_load->output, false, caller_graph->graph_version}}, {},
        std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Keeps two exhaustively known CALLIND writer alternatives distinct while transferring the reader's f32 use.
/// Each candidate must retain its own target-qualified MAY relation and STORE provenance.
TEST(ClassRecoveryMemoryStateIntegration, ProjectsTypeUseAcrossClosedIndirectMemoryRouteAlternatives) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    constexpr std::uint64_t caller_entry = 0x832000U;
    constexpr std::uint64_t writer_a_entry = 0x832800U;
    constexpr std::uint64_t writer_b_entry = 0x833000U;
    auto [caller, writer_a] = indirect_field_store_fixture(caller_entry, writer_a_entry, **profile_result);
    auto writer_b =
        indirect_field_store_writer_fixture(writer_b_entry, "indirect_memory_type_writer_b", **profile_result);

    const auto writer_a_graph_result = global_dfg->build_function(writer_a);
    ASSERT_TRUE(writer_a_graph_result) << writer_a_graph_result.error().message;
    const auto writer_b_graph_result = global_dfg->build_function(writer_b);
    ASSERT_TRUE(writer_b_graph_result) << writer_b_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto& writer_a_graph = *writer_a_graph_result;
    const auto& writer_b_graph = *writer_b_graph_result;
    const auto& caller_graph = *caller_graph_result;
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    const auto& indirect_call = caller_graph->call_boundaries.front();
    ASSERT_EQ(indirect_call.kind, GlobalDfgCallKind::indirect);
    const auto indirect_call_operation = find_graph_operation(*caller_graph, PcodeOpcode::call_ind);
    ASSERT_NE(indirect_call_operation, nullptr);
    ASSERT_EQ(indirect_call.operation, indirect_call_operation->id);
    ASSERT_TRUE(
        global_dfg->update_call_targets(indirect_call.id, {writer_a.function.key, writer_b.function.key}, false));

    const auto writer_a_store = find_graph_operation(*writer_a_graph, PcodeOpcode::store);
    const auto writer_b_store = find_graph_operation(*writer_b_graph, PcodeOpcode::store);
    const auto caller_load = find_graph_operation(*caller_graph, PcodeOpcode::load);
    ASSERT_NE(writer_a_store, nullptr);
    ASSERT_NE(writer_b_store, nullptr);
    ASSERT_NE(caller_load, nullptr);
    ASSERT_TRUE(caller_load->output);
    ASSERT_EQ(writer_a_store->inputs.size(), 3U);
    ASSERT_EQ(writer_b_store->inputs.size(), 3U);

    const auto model_result = service->build(*global_dfg, "closed-indirect-memory-type-flow-alternatives-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto call_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, indirect_call.operation);
    const auto load_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_load->id);
    const auto destination_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::value, *caller_load->output);
    const auto writer_a_store_occurrence =
        find_model_occurrence(model, writer_a.function.key, SemanticNodeKind::operation, writer_a_store->id);
    const auto writer_b_store_occurrence =
        find_model_occurrence(model, writer_b.function.key, SemanticNodeKind::operation, writer_b_store->id);
    const auto writer_a_source_occurrence =
        find_model_occurrence(model, writer_a.function.key, SemanticNodeKind::value, writer_a_store->inputs[2]);
    const auto writer_b_source_occurrence =
        find_model_occurrence(model, writer_b.function.key, SemanticNodeKind::value, writer_b_store->inputs[2]);
    ASSERT_TRUE(call_occurrence);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(destination_occurrence);
    ASSERT_TRUE(writer_a_store_occurrence);
    ASSERT_TRUE(writer_b_store_occurrence);
    ASSERT_TRUE(writer_a_source_occurrence);
    ASSERT_TRUE(writer_b_source_occurrence);
    EXPECT_NE(*writer_a_source_occurrence, *writer_b_source_occurrence);

    const auto target_fact = std::ranges::find_if(model.indirect_call_targets, [&](const auto& candidate) {
        return candidate.call_occurrence == *call_occurrence;
    });
    ASSERT_NE(target_fact, model.indirect_call_targets.end());
    EXPECT_FALSE(target_fact->residual_unknown);
    ASSERT_EQ(target_fact->candidate_function_indexes.size(), 2U);
    std::vector<recode::core::FunctionKey> target_functions;
    for (const auto candidate_index : target_fact->candidate_function_indexes) {
        ASSERT_LT(candidate_index, model.functions.size());
        target_functions.push_back(model.functions[candidate_index].function);
    }
    EXPECT_EQ(std::ranges::count(target_functions, writer_a.function.key), 1U);
    EXPECT_EQ(std::ranges::count(target_functions, writer_b.function.key), 1U);

    const auto memory_fact = std::ranges::find_if(model.memory_state_facts, [&](const auto& candidate) {
        return candidate.access_operation_occurrence == *load_occurrence;
    });
    ASSERT_NE(memory_fact, model.memory_state_facts.end()) << describe_memory_state_facts(model);
    ASSERT_TRUE(memory_fact->complete)
        << "The overlay closes the full two-target set; each concrete target route must still stay separate.";
    ASSERT_EQ(memory_fact->alternatives.size(), 2U);
    for (const auto [store_occurrence, source_occurrence] :
         {std::pair{*writer_a_store_occurrence, *writer_a_source_occurrence},
          std::pair{*writer_b_store_occurrence, *writer_b_source_occurrence}}) {
        const auto alternative = std::ranges::find_if(memory_fact->alternatives, [&](const auto& candidate) {
            return candidate.sources.size() == 1U &&
                   candidate.sources.front().source_operation_occurrence == store_occurrence;
        });
        ASSERT_NE(alternative, memory_fact->alternatives.end()) << "Each target must retain its own STORE alternative.";
        ASSERT_EQ(alternative->invocation_routes.size(), 1U);
        EXPECT_TRUE(alternative->invocation_routes_complete);
        ASSERT_TRUE(alternative->invocation_routes.front().call_occurrence);
        EXPECT_EQ(*alternative->invocation_routes.front().call_occurrence, *call_occurrence);
        EXPECT_NE(alternative->guard.find("target("), std::string::npos)
            << "The alternative must retain its selected target marker.";

        const auto exact_memory_relation = std::ranges::find_if(model.relations, [&](const auto& relation) {
            return relation.kind == SemanticRelationKind::exact_bits &&
                   relation.source_occurrence == source_occurrence &&
                   relation.destination_occurrence == *destination_occurrence &&
                   relation.source_bits == SemanticBitRange{0U, 32U} &&
                   relation.destination_bits == SemanticBitRange{0U, 32U} &&
                   relation.boundary_occurrence == *load_occurrence &&
                   relation.transformation == SemanticTransformationKind::memory_load;
        });
        ASSERT_NE(exact_memory_relation, model.relations.end())
            << "The selected candidate's exact bit mapping must reach the joined caller LOAD.";
        EXPECT_EQ(exact_memory_relation->strength, SemanticEvidenceStrength::may)
            << "Even an exhaustive candidate set represents alternatives, not one unconditional writer.";
        EXPECT_TRUE(std::ranges::find(exact_memory_relation->support_occurrences, *call_occurrence) !=
                    exact_memory_relation->support_occurrences.end());
        EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == source_occurrence &&
                   evidence.kind == SemanticTypeKind::floating_point && evidence.bit_width == 32U &&
                   evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
                   evidence.provenance_occurrence == *load_occurrence &&
                   evidence.strength == SemanticEvidenceStrength::may;
        })) << "The caller's f32 use should reach each candidate's STORE value independently.";
    }
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::same_type &&
               ((relation.source_occurrence == *writer_a_source_occurrence &&
                 relation.destination_occurrence == *writer_b_source_occurrence) ||
                (relation.source_occurrence == *writer_b_source_occurrence &&
                 relation.destination_occurrence == *writer_a_source_occurrence));
    })) << "Sharing one consumer does not prove the two candidate values have one nominal type.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.interprocedural_memory_type_transfers" &&
               std::ranges::any_of(span.attributes,
                                   [](const telemetry::Field& attribute) {
                                       return attribute.key == "class_recovery.interprocedural_memory_type_transfer."
                                                               "validated_indirect_route_hop_count" &&
                                              std::holds_alternative<std::int64_t>(attribute.value) &&
                                              std::get<std::int64_t>(attribute.value) == 2;
                                   }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.interprocedural_memory_type_transfer.accepted_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 2;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Projected exact interprocedural memory value transfers into type constraints";
    }));

    verify_semantic_reports(
        *global_dfg, "ClosedIndirectMemoryRouteAlternativesCarryTypeUse",
        "An unresolved CALLIND expression has two exhaustively supplied writer targets. Both write the same "
        "receiver-relative +0x10 field, and the caller reads it as f32. Each STORE alternative should receive the "
        "reader's type-use evidence with its own route, support, and MAY certainty.",
        {{caller, caller_graph,
          "struct Sample { float field_0x10; };\n"
          "float read_after_dispatch(Sample *p, float value) {\n"
          "    dispatch_writer_a_or_b(p, value);\n"
          "    return p->field_0x10 * 2.0f;\n"
          "}"},
         {writer_a, writer_a_graph,
          "struct Sample { float field_0x10; };\n"
          "void indirect_memory_type_writer(Sample *p, float value) { p->field_0x10 = value; }"},
         {writer_b, writer_b_graph,
          "struct Sample { float field_0x10; };\n"
          "void indirect_memory_type_writer_b(Sample *p, float value) { p->field_0x10 = value; }"}},
        model,
        {"The CALLIND fact contains exactly two known candidates and no residual target.",
         "Each candidate contributes a separate target-qualified STORE-to-LOAD route.",
         "The caller's f32 upper requirement reaches both STORE values with MAY strength and independent provenance."},
        {},
        {"The two writer values are merged into one unconditional source or promoted to MUST certainty.",
         "The shared f32 consumer is mistaken for proof that both candidate values have one nominal type."},
        {}, {GlobalDfgSliceOrigin{caller.function.key, *caller_load->output, false, caller_graph->graph_version}}, {},
        std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Keeps a known CALLIND writer route from creating type flow while an unknown target remains possible.
/// The memory alternative may still name the known STORE, but incomplete target coverage cannot authorize it.
TEST(ClassRecoveryMemoryStateIntegration, RejectsTypeUseAcrossResidualIndirectMemoryRoute) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    constexpr std::uint64_t caller_entry = 0x831000U;
    constexpr std::uint64_t writer_entry = 0x831800U;
    auto [caller, writer] = indirect_field_store_fixture(caller_entry, writer_entry, **profile_result);

    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto& writer_graph = *writer_graph_result;
    const auto& caller_graph = *caller_graph_result;
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    const auto& indirect_call = caller_graph->call_boundaries.front();
    ASSERT_EQ(indirect_call.kind, GlobalDfgCallKind::indirect);
    ASSERT_TRUE(global_dfg->update_call_targets(indirect_call.id, {writer.function.key}, true));

    const auto writer_store = find_graph_operation(*writer_graph, PcodeOpcode::store);
    const auto caller_load = find_graph_operation(*caller_graph, PcodeOpcode::load);
    ASSERT_NE(writer_store, nullptr);
    ASSERT_NE(caller_load, nullptr);
    ASSERT_TRUE(caller_load->output);
    const auto model_result = service->build(*global_dfg, "residual-indirect-memory-type-flow-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto call_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, indirect_call.operation);
    const auto store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
    const auto source_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::value, writer_store->inputs[2]);
    const auto load_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_load->id);
    const auto destination_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::value, *caller_load->output);
    ASSERT_TRUE(call_occurrence);
    ASSERT_TRUE(store_occurrence);
    ASSERT_TRUE(source_occurrence);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(destination_occurrence);

    const auto target_fact = std::ranges::find_if(model.indirect_call_targets, [&](const auto& candidate) {
        return candidate.call_occurrence == *call_occurrence;
    });
    ASSERT_NE(target_fact, model.indirect_call_targets.end());
    EXPECT_TRUE(target_fact->residual_unknown);
    const auto writer_function_fact = std::ranges::find_if(
        model.functions, [&](const auto& candidate) { return candidate.function == writer.function.key; });
    ASSERT_NE(writer_function_fact, model.functions.end());
    const auto writer_function_index = static_cast<std::uint32_t>(writer_function_fact - model.functions.begin());
    EXPECT_TRUE(std::ranges::find(target_fact->candidate_function_indexes, writer_function_index) !=
                target_fact->candidate_function_indexes.end());

    const auto memory_fact = std::ranges::find_if(model.memory_state_facts, [&](const auto& candidate) {
        return candidate.access_operation_occurrence == *load_occurrence;
    });
    ASSERT_NE(memory_fact, model.memory_state_facts.end()) << describe_memory_state_facts(model);
    EXPECT_FALSE(memory_fact->complete);
    EXPECT_EQ(memory_fact->strength, SemanticEvidenceStrength::may);
    ASSERT_EQ(writer_store->inputs.size(), 3U);
    EXPECT_TRUE(std::ranges::any_of(memory_fact->alternatives, [&](const auto& alternative) {
        return std::ranges::any_of(
                   alternative.sources,
                   [&](const auto& source) { return source.source_operation_occurrence == *store_occurrence; }) &&
               alternative.strength == SemanticEvidenceStrength::may;
    })) << "The listed writer remains useful as MAY evidence beside the residual target.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits && relation.source_occurrence == *source_occurrence &&
               relation.destination_occurrence == *destination_occurrence &&
               relation.boundary_occurrence == *load_occurrence &&
               relation.transformation == SemanticTransformationKind::memory_load;
    })) << "The residual CALLIND target must block an exact STORE-to-LOAD type-flow relation.";
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *source_occurrence && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bit_width == 32U && evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.provenance_occurrence == *load_occurrence;
    })) << "The caller's f32 requirement must not reach a callee value through the incomplete target set.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.interprocedural_memory_type_transfers" &&
               std::ranges::any_of(
                   span.attributes,
                   [](const telemetry::Field& attribute) {
                       return attribute.key == "class_recovery.interprocedural_memory_type_transfer.accepted_count" &&
                              std::holds_alternative<std::int64_t>(attribute.value) &&
                              std::get<std::int64_t>(attribute.value) == 0;
                   }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.interprocedural_memory_type_transfer.rejected_route_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               });
    }));

    verify_semantic_reports(
        *global_dfg, "ResidualIndirectMemoryRouteKeepsTypeFlowOpen",
        "A known CALLIND target writes the reader's receiver-relative field, but the callsite also retains an "
        "unresolved target. The known STORE remains visible as a MAY memory alternative; it must not become an exact "
        "bit relation or carry the caller's f32 use as though the target set were exhaustive.",
        {{caller, caller_graph,
          "struct Sample { float field_0x10; };\n"
          "float read_after_open_indirect_write(Sample *p, float value) {\n"
          "    indirect_writer_or_unknown(p, value);\n"
          "    return p->field_0x10 * 2.0f;\n"
          "}"},
         {writer, writer_graph,
          "struct Sample { float field_0x10; };\n"
          "void known_indirect_writer(Sample *p, float value) {\n"
          "    p->field_0x10 = value;\n"
          "}"}},
        model, {"The known writer STORE remains a MAY alternative with its target and call provenance."},
        {"The target fact retains a residual unknown alternative and the post-call memory fact stays incomplete.",
         "No exact STORE-to-LOAD relation is emitted while the indirect target set remains open."},
        {"A known CALLIND candidate suppresses its residual unknown target.",
         "The known STORE's value inherits the caller's f32 requirement through an exact memory relation."},
        {}, {GlobalDfgSliceOrigin{caller.function.key, *caller_load->output, false, caller_graph->graph_version}}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}


/// Verifies a counted loop keeps its zero-iteration seed possible while rebinding the repeated callee receiver exactly.
/// The entry count can skip the body, and repeated writes remain open even though RDI-to-RCX points at one exact field.
TEST(ClassRecoveryMemoryStateIntegration, LoopCarriedCalleeWriteKeepsZeroAndRepeatedUpdatesOpen) {
    using recode::services::global_dfg::tests::branch_flow;
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());

    constexpr std::uint64_t caller_entry = 0x82C000U;
    constexpr std::uint64_t writer_entry = 0x82C800U;
    const std::string caller_name{"counted_loop_memory_driver"};
    const std::string writer_name{"counted_loop_memory_increment"};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto rbx = storage("register", 0x18U, 8U);
    const auto rdi = storage("register", 0x38U, 8U);
    const auto seed_address = storage("unique", caller_entry + 0x100U, 8U);
    const auto initial_condition = storage("unique", caller_entry + 0x108U, 1U);
    const auto next_condition = storage("unique", caller_entry + 0x110U, 1U);
    const auto result_address = storage("unique", caller_entry + 0x118U, 8U);
    const auto loaded_field = storage("unique", caller_entry + 0x120U, 4U);
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);
    const auto previous_field = storage("unique", writer_entry + 0x108U, 4U);
    const auto incremented_field = storage("unique", writer_entry + 0x110U, 4U);

    // Keep the receiver in RDI and the count in RBX; both are nonvolatile under the Windows x64 profile.
    auto caller = function_input(
        caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::copy, rdi, {rcx})),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::copy, rbx, {rdx})),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 2U,
            operation(PcodeOpcode::int_add, seed_address, {rdi, storage("const", 0x10U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 3U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U), seed_address, storage("const", 0U, 4U)}, memory_space("ram"))),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 4U,
            operation(PcodeOpcode::int_not_equal, initial_condition, {rbx, storage("const", 0U, 8U)})),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", caller_entry + 7U), initial_condition}),
            conditional_flow("ram", caller_entry + 7U)),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 6U,
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", caller_entry + 13U)}),
            branch_flow("ram", caller_entry + 13U)),
        one_operation_instruction(caller_name, "ram", caller_entry + 7U,
            operation(PcodeOpcode::copy, rcx, {rdi})),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 8U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", writer_entry, 8U), rcx}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{AddressSpaceId{"ram"}, writer_entry},
                                   std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 9U,
            operation(PcodeOpcode::int_sub, rbx, {rbx, storage("const", 1U, 8U)})),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 10U,
            operation(PcodeOpcode::int_not_equal, next_condition, {rbx, storage("const", 0U, 8U)})),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 11U,
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", caller_entry + 7U), next_condition}),
            conditional_flow("ram", caller_entry + 7U)),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 12U,
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", caller_entry + 13U)}),
            branch_flow("ram", caller_entry + 13U)),
            one_operation_instruction(
                caller_name, "ram", caller_entry + 13U,
            operation(PcodeOpcode::int_add, result_address, {rdi, storage("const", 0x10U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 14U,
            operation(PcodeOpcode::load, loaded_field,
                      {storage("const", 1U, 8U), result_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 15U,
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {loaded_field})),
        one_operation_instruction(caller_name, "ram", caller_entry + 16U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    auto writer = function_input(
        writer_name, "ram", writer_entry, {
            one_operation_instruction(
                writer_name, "ram", writer_entry,
            operation(PcodeOpcode::int_add, writer_address, {rcx, storage("const", 0x10U, 8U)})),
        one_operation_instruction(writer_name, "ram", writer_entry + 1U,
            operation(PcodeOpcode::load, previous_field,
                      {storage("const", 1U, 8U), writer_address}, memory_space("ram"))),
            one_operation_instruction(
                writer_name, "ram", writer_entry + 2U,
            operation(PcodeOpcode::int_add, incremented_field,
                      {previous_field, storage("const", 1U, 4U)})),
        one_operation_instruction(writer_name, "ram", writer_entry + 3U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U), writer_address, incremented_field}, memory_space("ram"))),
        one_operation_instruction(writer_name, "ram", writer_entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    caller.calling_convention_profile = **profile_result;
    writer.calling_convention_profile = **profile_result;
    caller.memory_big_endian = false;
    writer.memory_big_endian = false;
    recode::core::contracts::GlobalDfgMachineEffectProfile caller_effect_profile;
    caller_effect_profile.id = "test.microsoft_x64.counted_loop.v1";
    caller_effect_profile.return_address_size = 8U;
    caller_effect_profile.stack_pointer = storage("register", 0x20U, 8U);
    caller_effect_profile.preserved_storage = {rbx, rdi};
    caller_effect_profile.volatile_storage = {storage("register", 0x00U, 8U), rcx, rdx,
        storage("register", 0x40U, 8U), storage("register", 0x48U, 8U)};
    caller_effect_profile.convention_is_established = true;
    caller.effect_profile = std::move(caller_effect_profile);

    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto writer_graph_result = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph_result) << writer_graph_result.error().message;
    const auto& caller_graph = *caller_graph_result;
    const auto& writer_graph = *writer_graph_result;
    ASSERT_FALSE(caller_graph->cfg_incomplete);
    ASSERT_TRUE(std::ranges::any_of(caller_graph->cfg_edges, [](const GlobalDfgCfgEdge& edge) {
        return edge.is_back_edge;
    })) << "The repeated invocation must be represented by a real CFG cycle.";
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    const auto call = caller_graph->call_boundaries.front();
    ASSERT_TRUE(global_dfg->update_call_targets(call.id, {writer.function.key}, false));

    const auto caller_load = std::ranges::find_if(caller_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x10 && access.size_bytes == 4U;
        });
    ASSERT_NE(caller_load, caller_graph->memory_accesses.end());
    ASSERT_TRUE(caller_load->normalized_base);
    const auto seed_store = std::ranges::find_if(caller_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return access.is_write && access.normalized_offset == 0x10 && access.size_bytes == 4U;
        });
    ASSERT_NE(seed_store, caller_graph->memory_accesses.end());
    const auto writer_store = std::ranges::find_if(writer_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return access.is_write && access.normalized_offset == 0x10 && access.size_bytes == 4U;
        });
    ASSERT_NE(writer_store, writer_graph->memory_accesses.end());
    EXPECT_EQ(writer_store->normalized_base, std::optional<StorageLocation>{rcx})
        << "The loop-binding fixture's writer STORE must expose its RCX pointer port as the symbolic memory base.";
    EXPECT_EQ(writer_store->normalized_offset, std::optional<std::int64_t>{0x10})
        << "The writer STORE must retain the field's exact +0x10 displacement.";

    GlobalDfgLocation memory_query{StorageLocation{"unique", 0U, caller_load->size_bytes},
                                   true, caller_load->memory_space};
    memory_query.memory_base = caller_load->normalized_base;
    memory_query.memory_offset = caller_load->normalized_offset;
    const auto raw_state = global_dfg->resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{caller_load->operation, GlobalDfgPointPosition::before,
                              caller_graph->graph_version},
        memory_query);
    ASSERT_TRUE(raw_state) << raw_state.error().message;
    const auto direct_call_state = global_dfg->resolve_call_output(call.id, memory_query);
    ASSERT_TRUE(direct_call_state) << direct_call_state.error().message;
    const auto call_receiver_state = global_dfg->resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{call.operation, GlobalDfgPointPosition::before, caller_graph->graph_version},
        GlobalDfgLocation{rdi, false, {}});
    ASSERT_TRUE(call_receiver_state) << call_receiver_state.error().message;
    ASSERT_LE(raw_state->visited_states, 512U)
        << "Loop-carried memory resolution must terminate under a finite state budget.";
    ASSERT_FALSE(call_receiver_state->alternatives.empty());
    EXPECT_TRUE(std::ranges::none_of(call_receiver_state->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "The receiver's loop-carried register value is stable even though the call predicate is incomplete.";
    EXPECT_TRUE(std::ranges::all_of(
        call_receiver_state->alternatives,
        [&](const auto& alternative) {
        return alternative.value.kind == call_receiver_state->alternatives.front().value.kind &&
               alternative.value.function == call_receiver_state->alternatives.front().value.function &&
               alternative.value.graph_version == call_receiver_state->alternatives.front().value.graph_version &&
               alternative.value.value_id == call_receiver_state->alternatives.front().value.value_id &&
               alternative.value.storage == call_receiver_state->alternatives.front().value.storage;
    })) << "Every concrete loop route must agree on the exact receiver SSA source before its guard can be ignored for "
           "aliasing.";
    const auto has_exact_call_memory_binding = [&](const GlobalDfgResolutionResult& state) {
        return std::ranges::any_of(state.alternatives, [&](const auto& alternative) {
            return std::ranges::any_of(alternative.call_context_guards,
                [&](const GlobalDfgInvocationGuard& context) {
                    return context.call_site == call.id && context.caller_memory_base == rdi &&
                           context.caller_memory_offset == std::optional<std::int64_t>{0x10} &&
                           context.callee_memory_base == rcx &&
                           context.callee_memory_offset == std::optional<std::int64_t>{0x10};
                });
        });
    };
    EXPECT_TRUE(std::ranges::any_of(raw_state->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == std::optional<std::uint64_t>{0U};
    })) << "The raw memory query must keep the initializer as a feasible zero-iteration source.";
    EXPECT_FALSE(raw_state->alternatives.size() == 1U &&
                 raw_state->alternatives.front().value.constant_value == std::optional<std::uint64_t>{0U} &&
                 !raw_state->has_unresolved_remainder)
        << "The initializer cannot describe every positive-count exit.";
    EXPECT_TRUE(raw_state->has_unresolved_remainder || raw_state->alternatives.size() > 1U ||
                std::ranges::any_of(raw_state->alternatives, [](const auto& alternative) {
                    return alternative.value.kind == GlobalDfgValueKind::unknown ||
                           alternative.value.kind == GlobalDfgValueKind::phi ||
                           alternative.value.kind == GlobalDfgValueKind::register_composition;
                })) << "Repeated updates must remain an alternative or explicit frontier.";

    const auto model_result = service->build(*global_dfg, "p4-loop-carried-callee-memory-state-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto load_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, caller_load->operation);
    const auto seed_store_occurrence =
        find_model_occurrence(model, caller.function.key, SemanticNodeKind::operation, seed_store->operation);
    const auto writer_store_occurrence =
        find_model_occurrence(model, writer.function.key, SemanticNodeKind::operation, writer_store->operation);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(seed_store_occurrence);
    ASSERT_TRUE(writer_store_occurrence);
    const auto state_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *load_occurrence;
        });
    ASSERT_NE(state_fact, model.memory_state_facts.end());
    EXPECT_FALSE(state_fact->complete)
        << "The loop exit state cannot be represented as one exact write epoch.";
    EXPECT_EQ(state_fact->strength, SemanticEvidenceStrength::may);
    EXPECT_TRUE(has_exact_call_memory_binding(*direct_call_state))
        << "The direct call-output query must preserve its exact RDI-to-RCX receiver substitution.";
    EXPECT_TRUE(has_exact_call_memory_binding(*raw_state))
        << "A repeated call may stay guard-incomplete while its exact RDI-to-RCX memory-base substitution is retained.";
    EXPECT_TRUE(std::ranges::any_of(state_fact->alternatives, [&](const auto& alternative) {
        return alternative.constant_value == std::optional<std::uint64_t>{0U} &&
               alternative.strength == SemanticEvidenceStrength::may &&
               std::ranges::any_of(alternative.sources, [&](const auto& source) {
                   return source.source_operation_occurrence == *seed_store_occurrence;
               });
    })) << "The zero-iteration path must retain the exact caller STORE as a possible alternative.";
    EXPECT_TRUE(std::ranges::any_of(state_fact->alternatives, [&](const auto& alternative) {
        return std::ranges::any_of(alternative.sources, [&](const SemanticMemoryStateSourceFragment& source) {
            return source.source_operation_occurrence == *writer_store_occurrence;
        });
    })) << "The exact receiver binding must let the callee STORE appear as a possible reaching source.";
    const auto writer_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *writer_store_occurrence && field.byte_offset == 0x10 &&
               field.access_width_bytes == 4U;
    });
    ASSERT_NE(writer_field, model.fields.end())
        << "The callee write remains field evidence even when its reaching history is open.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.object_group == state_fact->owner_group || frontier.occurrence == *load_occurrence;
    })) << "The model must name why the repeated memory state cannot be proven complete.";

    const auto memory_span = std::ranges::find_if(
        spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.memory_state_projection";
    });
    ASSERT_NE(memory_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(memory_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.memory_state_unresolved_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) > 0;
    })) << "Aggregate memory telemetry must account for the unresolved loop-carried state.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        if (span.name != "global_dfg.call_memory_base_binding")
            return false;
        const auto status = std::ranges::find(span.attributes, "recode.global_dfg.memory_base.binding_status",
                                              &telemetry::Field::key);
        return status != span.attributes.end() && std::get_if<std::string>(&status->value) &&
               *std::get_if<std::string>(&status->value) == "exact";
    })) << "Call-memory rebinding telemetry must expose the exact-address proof stage.";

    ASSERT_TRUE(caller_load->content_value);
    const std::vector<SemanticReportFunction> report_functions{
        {caller, caller_graph,
         "struct CounterRecord { unsigned int value_0x10; };\n"
         "unsigned int counted_loop_memory_driver(CounterRecord *record, unsigned int count) {\n"
         "    record->value_0x10 = 0;\n"
         "    while (count != 0) {\n"
         "        counted_loop_memory_increment(record);\n"
         "        --count;\n"
         "    }\n"
         "    return record->value_0x10;\n"
         "}"},
        {writer, writer_graph,
         "void counted_loop_memory_increment(CounterRecord *record) {\n"
         "    ++record->value_0x10;\n"
         "}"},
    };
    constexpr std::array<std::string_view, 8> value_kind_names{
        "constant", "operation_output", "local_entry", "phi", "call_effect", "register_composition",
        "memory_result", "unknown"};
    constexpr std::array<std::string_view, 4> certainty_names{"proven_no", "may", "must", "unknown"};
    // Keep address substitution separate from value uncertainty so report readers can see which call hop failed to
    // bind.
    const auto memory_base_text = [](const std::optional<StorageLocation>& base,
                                     const std::optional<std::int64_t>& offset) {
        if (!base)
            return std::string{"unbound"};
        const auto displacement = offset ? std::format("{}", *offset) : std::string{"unknown"};
        return std::format("{}:0x{:x}:{} + {}", base->space.name(), base->offset, base->size, displacement);
    };
    std::vector<std::string> raw_query_observations{
        std::format("Pre-LOAD memory query: visited {} states, returned {} listed alternatives, unresolved remainder: "
                    "{}, reason: {}.",
        raw_state->visited_states, raw_state->alternatives.size(), raw_state->has_unresolved_remainder,
        raw_state->incomplete_reason.empty() ? "none" : raw_state->incomplete_reason)};
    raw_query_observations.push_back(
        std::format("Caller LOAD memory base: {}; callee STORE memory base: {}.",
        memory_base_text(caller_load->normalized_base, caller_load->normalized_offset),
        memory_base_text(writer_store->normalized_base, writer_store->normalized_offset)));
    raw_query_observations.push_back(
        std::format("Direct call-output memory query: returned {} alternatives, unresolved remainder: {}, reason: {}.",
        direct_call_state->alternatives.size(), direct_call_state->has_unresolved_remainder,
        direct_call_state->incomplete_reason.empty() ? "none" : direct_call_state->incomplete_reason));
    const auto append_call_context_observations = [&](const GlobalDfgResolutionResult& state,
                                                      std::string_view source) {
        for (const auto& alternative : state.alternatives) {
            for (const auto& invocation : alternative.call_context_guards) {
                if (invocation.call_site != call.id)
                    continue;
                raw_query_observations.push_back(
                    std::format("{} call context {} guard {}; caller memory base {}; callee memory base {}.", source,
                    invocation.call_site, invocation.expression,
                    memory_base_text(invocation.caller_memory_base, invocation.caller_memory_offset),
                    memory_base_text(invocation.callee_memory_base, invocation.callee_memory_offset)));
            }
        }
    };
    append_call_context_observations(*direct_call_state, "Direct call-output");
    std::size_t memory_binding_span_count{};
    std::size_t emitted_memory_binding_spans{};
    for (const auto& span : spans.spans()) {
        if (span.name != "global_dfg.call_memory_base_binding")
            continue;
        ++memory_binding_span_count;
        if (emitted_memory_binding_spans >= 8U)
            continue;
        const auto attribute_text = [&](std::string_view key) {
            const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
            if (attribute == span.attributes.end())
                return std::string{"missing"};
            return std::visit([](const auto& value) { return std::format("{}", value); }, attribute->value);
        };
        raw_query_observations.push_back(
            std::format("Memory-base binding span: status {}, caller alternatives {}, unresolved {}, reason {}, "
            "pointer routes agree {}, callee candidates {}, exact input matches {}, ambiguous {}.",
            attribute_text("recode.global_dfg.memory_base.binding_status"),
            attribute_text("recode.global_dfg.memory_base.caller_alternative_count"),
            attribute_text("recode.global_dfg.memory_base.caller_unresolved"),
            attribute_text("recode.global_dfg.memory_base.caller_incomplete_reason"),
            attribute_text("recode.global_dfg.memory_base.caller_pointer_routes_agree"),
            attribute_text("recode.global_dfg.memory_base.callee_candidate_count"),
            attribute_text("recode.global_dfg.memory_base.exact_candidate_input_count"),
            attribute_text("recode.global_dfg.memory_base.ambiguous_callee_base")));
        ++emitted_memory_binding_spans;
    }
    EXPECT_GT(memory_binding_span_count, 0U)
        << "Every symbolic call-memory rebase attempt must expose a bounded diagnostic span.";
    raw_query_observations.push_back(
        std::format("Caller RDI state before the loop call: visited {} states, returned {} alternatives, unresolved "
                    "remainder: {}, reason: {}.",
        call_receiver_state->visited_states, call_receiver_state->alternatives.size(),
        call_receiver_state->has_unresolved_remainder,
        call_receiver_state->incomplete_reason.empty() ? "none" : call_receiver_state->incomplete_reason));
    for (const auto& alternative : call_receiver_state->alternatives) {
        const auto kind_index = static_cast<std::size_t>(std::to_underlying(alternative.value.kind));
        ASSERT_LT(kind_index, value_kind_names.size());
        const auto source_id = alternative.value.value_id
                                   ? std::format("V{}", *alternative.value.value_id)
                                   : std::string{"no local SSA ID"};
        raw_query_observations.push_back(std::format("Caller RDI alternative: {} value {}, guard {}.", value_kind_names[kind_index], source_id,
            alternative.guard.empty() ? "true" : alternative.guard));
    }
    for (const auto& alternative : raw_state->alternatives) {
        const auto kind_index = static_cast<std::size_t>(std::to_underlying(alternative.value.kind));
        const auto certainty_index = static_cast<std::size_t>(std::to_underlying(alternative.certainty));
        ASSERT_LT(kind_index, value_kind_names.size());
        ASSERT_LT(certainty_index, certainty_names.size());
        const auto constant = alternative.value.constant_value
                                  ? std::format("0x{:x}", *alternative.value.constant_value)
                                  : std::string{"unknown"};
        raw_query_observations.push_back(std::format(
            "Raw alternative: {} value, constant {}, certainty {}, guard {}.",
            value_kind_names[kind_index], constant, certainty_names[certainty_index],
            alternative.guard.empty() ? "true" : alternative.guard));
        for (const auto& invocation : alternative.call_context_guards)
            raw_query_observations.push_back(std::format(
                "Call context {} guard {}; caller memory base {}; callee memory base {}.",
                invocation.call_site, invocation.expression,
                memory_base_text(invocation.caller_memory_base, invocation.caller_memory_offset),
                memory_base_text(invocation.callee_memory_base, invocation.callee_memory_offset)));
    }
    verify_semantic_reports(
        *global_dfg, "LoopCarriedCalleeWriteKeepsZeroAndRepeatedUpdatesOpen",
        "The caller seeds record+0x10 with zero, skips the loop when the incoming count is zero, and otherwise invokes "
        "one direct increment helper repeatedly before reading the field. The model keeps zero as a possible "
        "zero-iteration source while leaving repeated update history open.",
        report_functions, model,
        {"The counted loop has a real back edge and a direct call to the field writer.",
         "The caller's zero initializer remains a MAY source for the zero-iteration path.",
         "The callee's +0x10 four-byte STORE remains field evidence while telemetry records an open state."},
        {"The loop may execute any positive number of times; one increment is not an exact post-loop value."},
        {"The seed value zero is reported as the complete must-current state after an arbitrary number of iterations.",
         "One repeated callee STORE is treated as the only possible field update."},
        {},
        {{caller.function.key, *caller_load->content_value, false, caller_graph->graph_version}},
        std::move(raw_query_observations));
}

/// Verifies a trusted external no-write contract closes PSM memory queries and survives overlay export and reload.
/// The same machine graph first builds without the fact, so the known memory value is retained as unresolved by default.
TEST(ClassRecoveryMemoryStateIntegration, ExternalMemoryNoWriteContractPreservesAndExportsCurrentState) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t caller_entry = 0x82A000U;
    constexpr std::uint64_t external_target = 0x82B000U;
    const std::string function_name{"external_memory_no_write_reader"};
    const auto receiver = recode::services::global_dfg::tests::storage("register", 0x08U, 8U);
    const auto field_address = recode::services::global_dfg::tests::storage("unique", caller_entry + 0x100U, 8U);
    const auto read_value = recode::services::global_dfg::tests::storage("unique", 0x20U, 4U);
    const auto return_value = recode::services::global_dfg::tests::storage("register", 0x00U, 4U);
    auto input = recode::services::global_dfg::tests::function_input(
        function_name, "ram", caller_entry,
        {recode::services::global_dfg::tests::one_operation_instruction(
             function_name, "ram", caller_entry,
             recode::services::global_dfg::tests::operation(
                 PcodeOpcode::int_add, field_address,
                 {receiver, recode::services::global_dfg::tests::storage("const", 0x10U, 8U)})),
          recode::services::global_dfg::tests::one_operation_instruction(
              function_name, "ram", caller_entry + 1U,
             recode::services::global_dfg::tests::operation(
                 PcodeOpcode::store, std::nullopt,
                 {recode::services::global_dfg::tests::storage("const", 1U),
                  field_address,
                  recode::services::global_dfg::tests::storage("const", 0x5a6b7c8dU, 4U)},
                 recode::services::global_dfg::tests::memory_space("ram"))),
         recode::services::global_dfg::tests::one_operation_instruction(
              function_name, "ram", caller_entry + 2U,
             recode::services::global_dfg::tests::operation(
                 PcodeOpcode::call, std::nullopt,
                 {recode::services::global_dfg::tests::storage("const", external_target, 8U)}),
             recode::core::FlowInfo{recode::core::FlowKind::call,
                                    recode::core::Address{AddressSpaceId{"ram"}, external_target},
                                    std::nullopt, true, false}),
         recode::services::global_dfg::tests::one_operation_instruction(
              function_name, "ram", caller_entry + 3U,
             recode::services::global_dfg::tests::operation(
                 PcodeOpcode::load, read_value,
                 {recode::services::global_dfg::tests::storage("const", 1U),
                   field_address},
                 recode::services::global_dfg::tests::memory_space("ram"))),
         recode::services::global_dfg::tests::one_operation_instruction(
              function_name, "ram", caller_entry + 4U,
             recode::services::global_dfg::tests::operation(PcodeOpcode::copy, return_value, {read_value})),
         recode::services::global_dfg::tests::one_operation_instruction(
              function_name, "ram", caller_entry + 5U,
             recode::services::global_dfg::tests::operation(PcodeOpcode::return_op, std::nullopt, {return_value}),
             recode::services::global_dfg::tests::return_flow())});
    input.memory_big_endian = false;
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto& graph = *graph_result;
    ASSERT_EQ(graph->call_boundaries.size(), 1U);
    ASSERT_EQ(graph->call_boundaries.front().direct_target,
              std::optional<std::uint64_t>{external_target});
    const auto load = find_graph_operation(*graph, PcodeOpcode::load, read_value);
    ASSERT_NE(load, nullptr);
    const auto store = find_graph_operation(*graph, PcodeOpcode::store);
    ASSERT_NE(store, nullptr);
    const auto load_access = std::ranges::find(graph->memory_accesses, load->id,
                                                &GlobalDfgMemoryAccess::operation);
    ASSERT_NE(load_access, graph->memory_accesses.end());
    ASSERT_TRUE(load_access->normalized_base);
    ASSERT_TRUE(load_access->normalized_offset);

    // The default generation has no provider effect fact and therefore must retain an open memory frontier.
    const auto open_model_result = service->build(*global_dfg, "external-memory-no-write-model-v1");
    ASSERT_TRUE(open_model_result) << open_model_result.error().message;
    GlobalDfgLocation memory_location{StorageLocation{"unique", 0U, load_access->size_bytes},
                                      true, load_access->memory_space};
    memory_location.memory_base = load_access->normalized_base;
    memory_location.memory_offset = load_access->normalized_offset;
    GlobalDfgQueryPolicy open_policy;
    open_policy.expected_graph_version = graph->graph_version;
    open_policy.expected_target_snapshot_version =
        global_dfg->get_function_inventory_snapshot().target_snapshot_version;
    const auto open_memory = global_dfg->resolve_value_at(
        input.function.key,
        GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before, graph->graph_version},
        memory_location, open_policy);
    ASSERT_TRUE(open_memory) << open_memory.error().message;
    EXPECT_TRUE(open_memory->has_unresolved_remainder)
        << "An absent direct callee remains a possible memory writer until a trusted contract is supplied.";
    EXPECT_FALSE(std::ranges::any_of(open_memory->alternatives, [](const GlobalDfgResolutionAlternative& alternative) {
        return alternative.value.constant_value == 0x5a6b7c8dU &&
               alternative.certainty == GlobalDfgProofState::must;
    })) << "The prior STORE cannot be reported as a complete MUST result across an uncontracted external call.";

    ClassRecoveryBuildPolicy policy;
    policy.external_memory_no_write_contracts.push_back(SemanticExternalMemoryNoWriteContract{
        "vendor-helper-no-memory-writes-v1",
        recode::core::Address{AddressSpaceId{"ram"}, external_target}});
    const auto model_result = service->build(*global_dfg, "external-memory-no-write-model-v1", policy);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_EQ(model.external_memory_no_write_contracts.size(), 1U);
    EXPECT_EQ(model.external_memory_no_write_contracts.front(), policy.external_memory_no_write_contracts.front());
    EXPECT_NE(model.model_id, (*open_model_result)->model_id)
        << "The explicit memory-effect input must contribute to the durable semantic generation identity.";
    auto direct_contract_overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
    direct_contract_overlay->session_identity = "external-memory-contract-direct-query-v1";
    direct_contract_overlay->source_target_snapshot_version =
        global_dfg->get_function_inventory_snapshot().target_snapshot_version;
    direct_contract_overlay->epoch = 1U;
    direct_contract_overlay->no_write_call_targets.push_back(
        policy.external_memory_no_write_contracts.front().target_entry);
    GlobalDfgQueryPolicy direct_contract_policy;
    direct_contract_policy.expected_graph_version = graph->graph_version;
    direct_contract_policy.expected_target_snapshot_version =
        global_dfg->get_function_inventory_snapshot().target_snapshot_version;
    direct_contract_policy.memory_region_overlay = direct_contract_overlay;
    ClassRecoveryBuildPolicy unowned_overlay_policy;
    unowned_overlay_policy.query.memory_region_overlay = direct_contract_overlay;
    const auto unowned_overlay_model =
        service->build(*global_dfg, "external-memory-no-write-overlay-without-contract-v1", unowned_overlay_policy);
    ASSERT_FALSE(unowned_overlay_model)
        << "A query overlay must not inject an effect fact that the persisted semantic model cannot identify.";
    EXPECT_EQ(unowned_overlay_model.error().code, recode::core::DiagnosticCode::invalid_argument);
    EXPECT_NE(unowned_overlay_model.error().message.find("matching typed Program Semantic Model contracts"),
              std::string::npos);

    const auto directly_contracted_memory = global_dfg->resolve_value_at(
        input.function.key,
        GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before, graph->graph_version},
        memory_location, direct_contract_policy);
    ASSERT_TRUE(directly_contracted_memory) << directly_contracted_memory.error().message;
    EXPECT_FALSE(directly_contracted_memory->has_unresolved_remainder)
        << directly_contracted_memory->incomplete_reason;
    ASSERT_EQ(directly_contracted_memory->alternatives.size(), 1U);
    EXPECT_EQ(directly_contracted_memory->alternatives.front().value.constant_value, 0x5a6b7c8dU);
    const auto load_occurrence = find_model_occurrence(model, input.function.key, SemanticNodeKind::operation, load->id);
    ASSERT_TRUE(load_occurrence);
    const auto fact = std::ranges::find_if(model.memory_state_facts, [&](const SemanticMemoryStateFact& candidate) {
        return candidate.access_operation_occurrence == *load_occurrence;
    });
    std::string state_diagnostics;
    for (const auto& frontier : model.frontiers)
        state_diagnostics += std::format("frontier {}: {}; ", frontier.reason, frontier.explanation);
    for (const auto& span : spans.spans()) {
        if (span.name != "class_recovery.memory_state_projection")
            continue;
        for (const auto& attribute : span.attributes)
            if (attribute.key.starts_with("class_recovery.memory_state_"))
                state_diagnostics += std::format("{}={}; ", attribute.key,
                    std::holds_alternative<std::int64_t>(attribute.value)
                        ? std::to_string(std::get<std::int64_t>(attribute.value))
                        : std::string{"non-integer"});
    }
    ASSERT_NE(fact, model.memory_state_facts.end())
        << "Expected a current-memory fact for the contracted receiver-field LOAD; fields="
        << model.fields.size() << ", memory facts=" << model.memory_state_facts.size()
        << ", diagnostics=" << state_diagnostics;
    ASSERT_TRUE(fact->complete) << "PSM queries must use the scoped no-write contract while resolving current memory.";
    EXPECT_EQ(fact->strength, SemanticEvidenceStrength::must);
    ASSERT_EQ(fact->alternatives.size(), 1U);
    EXPECT_EQ(fact->alternatives.front().constant_value, 0x5a6b7c8dU);
    ASSERT_EQ(fact->alternatives.front().sources.size(), 1U);
    const auto store_occurrence =
        find_model_occurrence(model, input.function.key, SemanticNodeKind::operation, store->id);
    ASSERT_TRUE(store_occurrence);
    EXPECT_EQ(fact->alternatives.front().sources.front().source_operation_occurrence, *store_occurrence);

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_EQ((*decoded)->external_memory_no_write_contracts.size(), 1U);
    EXPECT_EQ((*decoded)->external_memory_no_write_contracts.front(), model.external_memory_no_write_contracts.front());
    EXPECT_EQ((*decoded)->model_id, model.model_id);

    // Schema 44 predates both this optional table and grouped relation provenance. The migration must therefore
    // rebuild an identity for the older, less informative model instead of reusing the current generation's ID.
    const auto open_encoded = service->encode_snapshot(**open_model_result);
    ASSERT_TRUE(open_encoded) << open_encoded.error().message;
    const auto schema_v57 = schema_v57_snapshot_from_v58(*open_encoded);
    ASSERT_TRUE(schema_v57);
    auto schema_44 = *schema_v57;
    const auto schema_marker = schema_44.find("\"schema\":57");
    const auto empty_contracts = schema_44.find(",\"external_memory_no_write_contracts\":[]");
    ASSERT_NE(schema_marker, std::string::npos);
    ASSERT_NE(empty_contracts, std::string::npos);
    schema_44.replace(schema_marker, std::string_view{"\"schema\":57"}.size(), "\"schema\":44");
    schema_44.erase(empty_contracts, std::string_view{",\"external_memory_no_write_contracts\":[]"}.size());
    const auto migrated = service->decode_snapshot(schema_44);
    ASSERT_TRUE(migrated) << migrated.error().message;
    EXPECT_TRUE((*migrated)->external_memory_no_write_contracts.empty());
    EXPECT_NE((*migrated)->model_id, (*open_model_result)->model_id);
    EXPECT_TRUE((*migrated)->model_id.starts_with("psm-model-sha256-v29-"));
    EXPECT_EQ((*migrated)->memory_state_epoch_identity,
              semantic_memory_state_epoch_identity((*migrated)->model_id));

    const auto exported_overlay = service->create_memory_region_overlay(model, *global_dfg,
                                                                          "external-memory-contract-report-v1");
    ASSERT_TRUE(exported_overlay) << exported_overlay.error().message;
    ASSERT_EQ((*exported_overlay)->no_write_call_targets.size(), 1U);
    EXPECT_EQ((*exported_overlay)->no_write_call_targets.front(), policy.external_memory_no_write_contracts.front().target_entry);
    GlobalDfgQueryPolicy exported_policy;
    exported_policy.expected_graph_version = graph->graph_version;
    exported_policy.expected_target_snapshot_version = global_dfg->get_function_inventory_snapshot().target_snapshot_version;
    exported_policy.memory_region_overlay = *exported_overlay;
    const auto exported_memory = global_dfg->resolve_value_at(
        input.function.key, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before, graph->graph_version},
        memory_location, exported_policy);
    ASSERT_TRUE(exported_memory) << exported_memory.error().message;
    EXPECT_FALSE(exported_memory->has_unresolved_remainder) << exported_memory->incomplete_reason;
    ASSERT_EQ(exported_memory->alternatives.size(), 1U);
    EXPECT_EQ(exported_memory->alternatives.front().value.constant_value, 0x5a6b7c8dU);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.external_memory_no_write_contract_count" &&
                       std::holds_alternative<std::int64_t>(attribute.value) &&
                       std::get<std::int64_t>(attribute.value) == 1;
            });
    })) << "The PSM build span must report how many trusted external memory contracts it applies.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.create_memory_region_overlay" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.memory_overlay.no_write_target_count" &&
                       std::holds_alternative<std::int64_t>(attribute.value) &&
                       std::get<std::int64_t>(attribute.value) == 1;
            });
    })) << "The exported query overlay span must report its memory no-write target count.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Materialized an isolated Global DFG memory-region overlay" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "no_write_target_count" && std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 1;
               });
    })) << "The structured lifecycle log must identify how many no-write targets were exported.";

    const auto loaded_value = find_graph_value(*graph, GlobalDfgValueKind::operation_output, read_value);
    ASSERT_NE(loaded_value, nullptr);
    verify_semantic_reports(
        *global_dfg, "ExternalMemoryNoWriteContractPreservesCurrentState",
         "A function stores 0x5a6b7c8d to receiver field +0x10, calls an unavailable exact direct target, and reads "
         "the field again. The default semantic generation keeps the call as an open writer; an explicit "
         "provider-owned contract proves only that target performs no program-memory writes and lets the prior "
         "STORE remain current.",
        {{input, graph,
          "uint32_t read_after_no_memory_write(uint8_t *receiver) {\n"
          "    *(uint32_t *)(receiver + 0x10) = 0x5a6b7c8d;\n"
          "    vendor_helper();\n"
          "    return *(uint32_t *)(receiver + 0x10);\n"
          "}"}},
        model,
        {"Without a provider fact, the absent direct target keeps the post-call receiver-field read incomplete.",
         "The contracted model retains the exact earlier STORE as a complete MUST memory-state source.",
         "The contract is serialized with stable model identity and exported into the session's Global DFG memory "
         "overlay."},
        {"The target may still have register, return, exception, or object-lifetime effects outside this memory "
         "claim."},
        {"The no-write fact closes indirect or unrelated target effects.",
         "A contract silently overrides an installed body at the same target address."},
        {},
        {{input.function.key, loaded_value->id, false, graph->graph_version}},
        {"The raw post-call point query resolves 0x5a6b7c8d as one MUST value after the exported overlay is applied."},
        std::numeric_limits<std::size_t>::max(), {}, true);
}

} // namespace recode::services::class_recovery::memory_state_route_tests
