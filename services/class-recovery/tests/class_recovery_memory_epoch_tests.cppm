// Module purpose: This module isolates memory-epoch invalidation fixtures from the broader stress suite. It checks
// byte-overlap kills, conditional aliases, volatile accesses, and atomic accesses using canonical Low P-code, then
// writes paired semantic and raw Global DFG reports so uncertainty remains directly inspectable.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.memory_epoch_tests;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.function;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::class_recovery::memory_epoch_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::FlowInfo;
using recode::core::FlowKind;
using recode::core::FunctionKey;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::branch_flow;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;
namespace telemetry = recode::observability::telemetry;

/// Builds a three-block branch fixture that updates one unaligned three-bit field inside a byte container.
/// @param entry Unique code entry used to qualify function and temporary identities.
/// @return Little-endian Low P-code where each branch performs a computed byte read-modify-write before a joined
///         packed-field LOAD and extraction.
/// @pre RCX is used as the object base and the provider explicitly establishes little-endian memory coordinates.
/// @post The joined memory read can have two guarded full-byte STORE sources, while neither source is a direct copy.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput packed_memory_epoch_fixture(std::uint64_t entry) {
    const std::string name{"packed_memory_epoch_rmw"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto condition = storage("unique", entry + 0x100U, 1U);
    // Use RCX directly as the stable object base so branch STOREs and the joined LOAD share one exact memory region.
    const auto field_address = receiver;
    const auto false_word = storage("unique", entry + 0x110U, 1U);
    const auto false_preserved = storage("unique", entry + 0x118U, 1U);
    const auto false_inserted = storage("unique", entry + 0x120U, 1U);
    const auto false_updated = storage("unique", entry + 0x128U, 1U);
    const auto true_word = storage("unique", entry + 0x130U, 1U);
    const auto true_preserved = storage("unique", entry + 0x138U, 1U);
    const auto true_inserted = storage("unique", entry + 0x140U, 1U);
    const auto true_updated = storage("unique", entry + 0x148U, 1U);
    const auto joined_word = storage("unique", entry + 0x150U, 1U);
    const auto shifted_field = storage("unique", entry + 0x158U, 1U);
    const auto packed_field = storage("unique", entry + 0x160U, 1U);
    const auto consumed_value = storage("unique", entry + 0x168U, 1U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_not_equal, condition,
                      {storage("register", 0x10U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 2U, 8U), condition}),
        }, conditional_flow("ram", entry + 2U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::load, false_word,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::int_and, false_preserved,
                      {false_word, storage("const", 0xC7U, 1U)}),
            operation(PcodeOpcode::int_left, false_inserted,
                      {storage("const", 5U, 1U), storage("const", 3U, 1U)}),
            operation(PcodeOpcode::int_or, false_updated, {false_preserved, false_inserted}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), field_address, false_updated}, memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 3U, 8U)}),
        }, branch_flow("ram", entry + 3U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::load, true_word,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::int_and, true_preserved,
                      {true_word, storage("const", 0xC7U, 1U)}),
            operation(PcodeOpcode::int_left, true_inserted,
                      {storage("const", 2U, 1U), storage("const", 3U, 1U)}),
            operation(PcodeOpcode::int_or, true_updated, {true_preserved, true_inserted}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), field_address, true_updated}, memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 3U, 8U)}),
        }, branch_flow("ram", entry + 3U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U}, {
            operation(PcodeOpcode::load, joined_word,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::int_right, shifted_field,
                      {joined_word, storage("const", 3U, 1U)}),
            operation(PcodeOpcode::int_and, packed_field,
                      {shifted_field, storage("const", 7U, 1U)}),
            operation(PcodeOpcode::int_add, consumed_value,
                      {packed_field, storage("const", 1U, 1U)}),
            operation(PcodeOpcode::copy, storage("register", 0U, 1U), {consumed_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 1U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    return input;
}

/// Builds two guarded ordinary field writes followed by one whole-byte read of their joined memory state.
/// @param entry Unique code entry used to qualify the function and temporary identities.
/// @return Little-endian Low P-code that writes one of two computed dwords to object offset 0x18 and reads it back.
/// @pre RCX supplies the object base, RDX supplies one dword operand, and RAX selects the branch.
/// @post Both branch-specific STORE operands remain separate exact memory-state alternatives.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput ordinary_memory_state_fixture(std::uint64_t entry) {
    const std::string name{"ordinary_memory_state_source"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto condition = storage("unique", entry + 0x108U, 1U);
    const auto false_value = storage("unique", entry + 0x110U, 4U);
    const auto true_value = storage("unique", entry + 0x118U, 4U);
    const auto loaded_value = storage("unique", entry + 0x120U, 4U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, field_address, {receiver, storage("const", 0x18U, 8U)}),
            operation(PcodeOpcode::int_not_equal, condition,
                      {storage("register", 0U, 4U), storage("const", 0U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 3U, 8U), condition}),
        }, conditional_flow("ram", entry + 3U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::int_add, false_value,
                      {storage("register", 0x10U, 4U), storage("const", 3U, 4U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), field_address, false_value}, memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 5U, 8U)}),
        }, branch_flow("ram", entry + 5U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U}, {
            operation(PcodeOpcode::int_add, true_value,
                      {storage("register", 0x10U, 4U), storage("const", 7U, 4U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), field_address, true_value}, memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 5U, 8U)}),
        }, branch_flow("ram", entry + 5U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 5U}, {
            operation(PcodeOpcode::load, loaded_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {loaded_value}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    return input;
}

/// Builds a tag-mutation fixture whose address, byte width, path guard, and access annotations are explicit.
/// @param entry Unique code entry used to qualify function and temporary identities.
/// @param width_bytes Number of bytes written to the discriminator.
/// @param unknown_value True when the STORE value comes from an unconstrained register input.
/// @param offset_bytes Byte offset from the discriminator start; nonzero values use explicit pointer arithmetic.
/// @param volatile_store True when the STORE is externally observable or externally mutable.
/// @param atomic_store True when the STORE is atomic but concurrent ordering is not modeled.
/// @param name Stable function identity used in paired report output.
/// @return Low P-code with a historical tag branch, a mutation, and guarded payload reads before and after it.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput tag_memory_epoch_fixture(
    std::uint64_t entry, std::uint32_t width_bytes, bool unknown_value, std::uint64_t offset_bytes,
    bool volatile_store, bool atomic_store, std::string name) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto initial_tag = storage("unique", entry + 0x108U, 4U);
    const auto initial_condition = storage("unique", entry + 0x10cU, 1U);
    const auto first_payload_address = storage("unique", entry + 0x110U, 8U);
    const auto first_payload = storage("unique", entry + 0x118U, 8U);
    const auto current_tag = storage("unique", entry + 0x120U, 4U);
    const auto current_condition = storage("unique", entry + 0x124U, 1U);
    const auto second_payload_address = storage("unique", entry + 0x128U, 8U);
    const auto second_payload = storage("unique", entry + 0x130U, 8U);
    auto write_address = tag_address;
    std::vector<recode::core::PcodeOp> mutation_operations;
    if (offset_bytes != 0U) {
        // Keep the displacement as Low P-code so overlap queries can verify the exact physical byte interval.
        write_address = storage("unique", entry + 0x138U, 8U);
        mutation_operations.push_back(operation(
            PcodeOpcode::int_add, write_address, {tag_address, storage("const", offset_bytes, 8U)}));
    }
    const auto written_value = unknown_value ? storage("register", 0x50U, width_bytes)
                                             : storage("const", 2U, width_bytes);
    mutation_operations.push_back(operation(
        PcodeOpcode::store, std::nullopt,
        {storage("const", 1U, 8U), write_address, written_value}, memory_space("ram"), volatile_store,
        atomic_store));
    mutation_operations.push_back(operation(
        PcodeOpcode::int_add, first_payload_address, {receiver, storage("const", 0x08U, 8U)}));
    mutation_operations.push_back(operation(
        PcodeOpcode::load, first_payload, {storage("const", 1U, 8U), first_payload_address}, memory_space("ram")));
    mutation_operations.push_back(operation(
        PcodeOpcode::load, current_tag, {storage("const", 1U, 8U), tag_address}, memory_space("ram")));
    mutation_operations.push_back(operation(
        PcodeOpcode::int_equal, current_condition, {current_tag, storage("const", 2U, 4U)}));
    mutation_operations.push_back(operation(
        PcodeOpcode::cbranch, std::nullopt, {storage("const", entry + 6U, 8U), current_condition}));

    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, tag_address, {receiver, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, initial_tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, initial_condition,
                      {initial_tag, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 3U, 8U), initial_condition}),
        }, conditional_flow("ram", entry + 3U)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U}, std::move(mutation_operations),
                    conditional_flow("ram", entry + 6U)),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 6U}, {
            operation(PcodeOpcode::int_add, second_payload_address,
                      {receiver, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, second_payload,
                      {storage("const", 1U, 8U), second_payload_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Returns the two payload reads that must survive an unknown discriminator update.
/// @param model Whole-program semantic model produced from the test's exact Global DFG snapshot.
/// @param function_index Dense manifest index of the fixture function being checked.
/// @param offset Expected owner-relative byte offset of one machine-observed payload read.
/// @return True if a read observation for this fixture and offset remains indexed.
[[nodiscard]] bool retains_payload_read(const ProgramSemanticModel& model, std::uint32_t function_index,
                                        std::int64_t offset) {
    return std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == function_index &&
               field.byte_offset == offset && !field.is_write;
    });
}

/// Verifies current packed-byte alternatives preserve bit coordinates across a branch join and a computed RMW.
/// The field projection selects bits [3,6), while each guarded STORE supplies an exactly mapped full byte whose
/// value was computed from the previous memory read and a different inserted constant.
TEST(ClassRecoveryStress, PackedCurrentMemoryAlternativesRetainBitRanges) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0xA21100U;
    const auto input = packed_memory_epoch_fixture(entry);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ASSERT_FALSE(graph->cfg_incomplete);
    ASSERT_EQ(graph->memory_big_endian, std::optional<bool>{false});

    const auto joined_load = std::ranges::find_if(graph->operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load && candidate.output &&
               std::ranges::any_of(graph->values, [&](const GlobalDfgValue& value) {
                   return value.id == *candidate.output &&
                          value.storage == storage("unique", entry + 0x150U, 1U);
               });
    });
    ASSERT_NE(joined_load, graph->operations.end());

    const auto model_result = semantic_service->build(*global_dfg, "packed-current-memory-rmw-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto function = std::ranges::find(model.functions, input.function.key,
                                            &SemanticFunctionManifest::function);
    ASSERT_NE(function, model.functions.end());
    const auto function_index = static_cast<std::uint32_t>(std::ranges::distance(model.functions.begin(), function));
    const auto joined_load_occurrence = std::ranges::find_if(
        model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == function_index && occurrence.kind == SemanticNodeKind::operation &&
                   occurrence.local_id == joined_load->id;
        });
    ASSERT_NE(joined_load_occurrence, model.occurrences.end());
    const auto joined_load_occurrence_index = static_cast<std::uint32_t>(
        std::ranges::distance(model.occurrences.begin(), joined_load_occurrence));
    const auto packed_read = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == joined_load_occurrence_index && !field.is_write &&
               field.byte_offset == 0 && field.access_width_bytes == 1U &&
               field.logical_bits == std::optional<SemanticBitRange>{SemanticBitRange{3U, 6U}};
    });
    std::string observed_join_fields;
    for (const auto& field : model.fields) {
        if (field.operation_occurrence != joined_load_occurrence_index)
            continue;
        observed_join_fields += std::format("offset=0x{:x}, width={}, logical_bits={}, scatter_count={}; ",
                                            field.byte_offset, field.access_width_bytes,
                                            field.logical_bits
                                                ? std::format("[{}, {})", field.logical_bits->begin_bit,
                                                              field.logical_bits->end_bit)
                                                : std::string{"none"},
                                            field.bit_mappings.size());
    }
    ASSERT_NE(packed_read, model.fields.end())
        << "The joined LOAD must retain the exact three-bit physical field projection. Observed: "
        << observed_join_fields;
    const auto state_fact = std::ranges::find_if(
        model.memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            // The fixture's explicit RCX+8 address expression becomes the owner anchor, so the access is byte 0
            // within that anchor even though its Low P-code address is eight bytes from RCX.
            return fact.owner_group == packed_read->owner_group && fact.byte_offset == 0 &&
                   fact.access_width_bytes == 1U && fact.access_operation_occurrence ==
                       joined_load_occurrence_index && fact.logical_bits == packed_read->logical_bits;
        });
    std::string memory_state_diagnostics;
    for (const auto& fact : model.memory_state_facts)
        memory_state_diagnostics += std::format(
            "fact offset=0x{:x}, width={}, logical_bits={}, access_occurrence={}, alternatives={}, complete={}; ",
            fact.byte_offset, fact.access_width_bytes,
            fact.logical_bits ? std::format("[{}, {})", fact.logical_bits->begin_bit, fact.logical_bits->end_bit)
                              : std::string{"none"},
            fact.access_operation_occurrence, fact.alternatives.size(), fact.complete);
    for (const auto& frontier : model.frontiers)
        if (frontier.occurrence && *frontier.occurrence == joined_load_occurrence_index)
            memory_state_diagnostics += std::format("frontier {}: {}; ", frontier.reason, frontier.explanation);
    const auto join_access = std::ranges::find(graph->memory_accesses, joined_load->id,
                                               &GlobalDfgMemoryAccess::operation);
    if (join_access != graph->memory_accesses.end()) {
        memory_state_diagnostics += std::format(
            "join memory access width={}, space={}, base={}, offset={}; ", join_access->size_bytes,
            join_access->memory_space ? join_access->memory_space->name() : std::string{"none"},
            join_access->normalized_base
                ? std::format("{}:0x{:x}:{}", join_access->normalized_base->space.name(),
                              join_access->normalized_base->offset, join_access->normalized_base->size)
                : std::string{"none"},
            join_access->normalized_offset ? std::to_string(*join_access->normalized_offset) : std::string{"none"});
    }
    for (const auto& access : graph->memory_accesses) {
        if (!access.is_write)
            continue;
        memory_state_diagnostics += std::format(
            "store op={} width={}, space={}, base={}, offset={}; ", access.operation, access.size_bytes,
            access.memory_space ? access.memory_space->name() : std::string{"none"},
            access.normalized_base
                ? std::format("{}:0x{:x}:{}", access.normalized_base->space.name(),
                              access.normalized_base->offset, access.normalized_base->size)
                : std::string{"none"},
            access.normalized_offset ? std::to_string(*access.normalized_offset) : std::string{"none"});
    }
    ASSERT_NE(state_fact, model.memory_state_facts.end())
        << "The current-memory query must be projected onto the same selected packed field bits. Observed: "
        << memory_state_diagnostics;
    ASSERT_TRUE(state_fact->complete)
        << "Both branch routes end in an exact full-width STORE; no entry or unknown memory path remains.";
    ASSERT_EQ(state_fact->strength, SemanticEvidenceStrength::must);
    ASSERT_EQ(state_fact->alternatives.size(), 2U);

    std::set<std::uint32_t> reaching_store_occurrences;
    for (const auto& alternative : state_fact->alternatives) {
        reaching_store_occurrences.insert(alternative.sources.front().source_operation_occurrence);
        ASSERT_FALSE(alternative.guard.empty());
        ASSERT_NE(alternative.guard, "unknown");
        ASSERT_EQ(alternative.sources.front().source_bit_mappings,
                  (std::vector<SemanticMemoryValueBitMapping>{{{0U, 8U}, {0U, 8U}}}));
        ASSERT_LT(alternative.sources.front().value_occurrence, model.occurrences.size());
        const auto& stored_value_occurrence = model.occurrences[alternative.sources.front().value_occurrence];
        ASSERT_EQ(stored_value_occurrence.function_index, function_index);
        const auto stored_value = std::ranges::find(graph->values, stored_value_occurrence.local_id,
                                                    &GlobalDfgValue::id);
        ASSERT_NE(stored_value, graph->values.end());
        ASSERT_TRUE(stored_value->defining_operation);
        const auto stored_value_definition = std::ranges::find(
            graph->operations, *stored_value->defining_operation, &GlobalDfgOperation::id);
        ASSERT_NE(stored_value_definition, graph->operations.end());
        EXPECT_EQ(stored_value_definition->low_pcode.opcode, PcodeOpcode::int_or)
            << "The exact STORE-to-memory byte mapping must not turn the computed RMW producer into a copy.";

        const auto producer_flow = global_dfg->backward_value_flow(GlobalDfgValueFlowOrigin{
            input.function.key, stored_value->id, graph->graph_version, {{0U, 8U}}});
        std::string producer_transitions;
        for (const auto& transition : producer_flow.transitions)
            producer_transitions += std::format(
                "op={}, semantics={}, precision={}, role={}, detail={}; ",
                static_cast<unsigned>(transition.operation), static_cast<unsigned>(transition.semantics),
                static_cast<unsigned>(transition.precision), static_cast<unsigned>(transition.role), transition.detail);
        EXPECT_TRUE(std::ranges::any_of(producer_flow.transitions, [](const GlobalDfgValueFlowTransition& transition) {
            return transition.operation == PcodeOpcode::int_or &&
                   transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
                   transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
        })) << "The preserve-mask branch of INT_OR must retain only the bit intervals it copies exactly. Observed: "
             << producer_transitions;
        EXPECT_TRUE(std::ranges::any_of(producer_flow.transitions, [](const GlobalDfgValueFlowTransition& transition) {
            return transition.operation == PcodeOpcode::int_or &&
                   transition.semantics == GlobalDfgValueFlowSemantics::constant_fill &&
                   transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
                   transition.constant_bit_value.has_value();
        })) << "Constant inserted bits must remain explicit fills, never an invented computed copy.";
        EXPECT_TRUE(std::ranges::any_of(producer_flow.transitions, [](const GlobalDfgValueFlowTransition& transition) {
            return transition.operation == PcodeOpcode::int_and || transition.operation == PcodeOpcode::int_left;
        })) << "The producer route must expose the preserve-mask or inserted-field calculation.";
    }
    EXPECT_EQ(reaching_store_occurrences.size(), 2U)
        << "Mutually exclusive CFG arms must remain separate reaching STORE alternatives.";

    const auto encoded = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":57"), std::string::npos);
    const auto decoded = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto decoded_fact = std::ranges::find_if(
        (*decoded)->memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == joined_load_occurrence_index &&
                   fact.logical_bits == std::optional<SemanticBitRange>{SemanticBitRange{3U, 6U}};
        });
    ASSERT_NE(decoded_fact, (*decoded)->memory_state_facts.end());
    EXPECT_EQ(*decoded_fact, *state_fact)
        << "Schema-v36 must round-trip selected packed bits, guarded source alternatives, and source mappings.";
    auto split_source_mapping = model;
    auto split_fact = std::ranges::find_if(
        split_source_mapping.memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == joined_load_occurrence_index &&
                   fact.logical_bits == std::optional<SemanticBitRange>{SemanticBitRange{3U, 6U}};
        });
    ASSERT_NE(split_fact, split_source_mapping.memory_state_facts.end());
    const auto split_fact_index = static_cast<std::size_t>(
        split_fact - split_source_mapping.memory_state_facts.begin());
    auto split_fact_value = split_source_mapping.memory_state_facts.get(split_fact_index);
    for (auto& alternative : split_fact_value.alternatives)
        alternative.sources.front().source_bit_mappings = {{{0U, 4U}, {0U, 4U}}, {{4U, 8U}, {4U, 8U}}};
    split_source_mapping.memory_state_facts.replace(split_fact_index, split_fact_value);
    const auto split_snapshot = semantic_service->encode_snapshot(split_source_mapping);
    ASSERT_TRUE(split_snapshot) << split_snapshot.error().message;
    EXPECT_TRUE(semantic_service->decode_snapshot(*split_snapshot))
        << "Selected field bits [3,6) may be completely covered by adjacent exact STORE fragments.";
    auto invalid_packed_range = model;
    auto invalid_range_fact = std::ranges::find_if(
        invalid_packed_range.memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == joined_load_occurrence_index &&
                   fact.logical_bits == std::optional<SemanticBitRange>{SemanticBitRange{3U, 6U}};
        });
    ASSERT_NE(invalid_range_fact, invalid_packed_range.memory_state_facts.end());
    const auto invalid_range_fact_index = static_cast<std::size_t>(
        invalid_range_fact - invalid_packed_range.memory_state_facts.begin());
    auto invalid_range_fact_value = invalid_packed_range.memory_state_facts.get(invalid_range_fact_index);
    invalid_range_fact_value.logical_bits = SemanticBitRange{6U, 9U};
    invalid_packed_range.memory_state_facts.replace(invalid_range_fact_index, invalid_range_fact_value);
    EXPECT_FALSE(semantic_service->encode_snapshot(invalid_packed_range))
        << "The durable contract must reject a selected packed range beyond its one-byte memory container.";
    auto missing_source_mapping = model;
    auto unmapped_fact = std::ranges::find_if(
        missing_source_mapping.memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == joined_load_occurrence_index &&
                   fact.logical_bits == std::optional<SemanticBitRange>{SemanticBitRange{3U, 6U}};
        });
    ASSERT_NE(unmapped_fact, missing_source_mapping.memory_state_facts.end());
    const auto unmapped_fact_index = static_cast<std::size_t>(
        unmapped_fact - missing_source_mapping.memory_state_facts.begin());
    auto unmapped_fact_value = missing_source_mapping.memory_state_facts.get(unmapped_fact_index);
    unmapped_fact_value.alternatives.front().sources.front().source_bit_mappings.clear();
    missing_source_mapping.memory_state_facts.replace(unmapped_fact_index, unmapped_fact_value);
    EXPECT_FALSE(semantic_service->encode_snapshot(missing_source_mapping))
        << "A complete packed memory-state route must cover every selected destination bit.";

    const auto packed_memory_span = std::ranges::find(
        spans.spans(), "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(packed_memory_span, spans.spans().end());
    const auto fact_count = std::ranges::find(packed_memory_span->attributes,
                                             "class_recovery.memory_state_fact_count",
                                             &telemetry::Field::key);
    ASSERT_NE(fact_count, packed_memory_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(fact_count->value));
    EXPECT_GE(std::get<std::int64_t>(fact_count->value), 1);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Projected local and interprocedural field memory sources" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "fact_count" && std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) > 0;
               });
    }));

    const std::vector<SemanticReportFunction> report_functions{
        {input, graph,
         "struct PackedFlagByte { unsigned char reserved_low : 3; unsigned char state : 3; "
         "unsigned char reserved_high : 2; };\n"
         "unsigned char update_and_read(PackedFlagByte *p, bool choose) {\n"
         "    if (choose) { p->state = 2; } else { p->state = 5; }\n"
         "    return (unsigned char)(p->state + 1);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "S3_10PackedCurrentMemoryAlternativesRetainBitRanges",
        "Two CFG branches each load, mask, insert a different three-bit constant into byte bits [3,6), and store "
        "the computed byte. A joined LOAD extracts the packed field. The semantic report separates the exact "
        "STORE-value-to-container mapping from the computed producer, and the raw report shows both guarded paths.",
        report_functions, model,
        {"The join retains two guarded reaching STORE alternatives with an exact full-byte source mapping.",
         "The packed state fact selects container bits [3,6) and survives schema-v57 round-trip.",
         "Backward transparent traversal separates INT_OR's exact preserved-bit mappings from its constant-filled bits."},
        {"Each branch's STORE operand is the computed INT_OR output, not a copy of the prior LOAD."},
        {"The selected three-bit range is widened into an unsupported whole-byte semantic field.",
         "The two mutually exclusive STORE routes are collapsed into one unconditional exact value."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Verifies an ordinary whole-byte field read keeps each exact computed STORE alternative from a CFG join.
/// The routes must remain a complete memory-state fact with full-width bit provenance, while each producer stays an
/// INT_ADD value rather than being relabeled as a copy of its input.
TEST(ClassRecoveryStress, OrdinaryFieldReadRetainsExactComputedStoreSource) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0xA21200U;
    const auto input = ordinary_memory_state_fixture(entry);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ASSERT_FALSE(graph->cfg_incomplete);
    ASSERT_EQ(graph->memory_big_endian, std::optional<bool>{false});

    const auto load_operation = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load && candidate.output;
    });
    ASSERT_NE(load_operation, graph->operations.end());
    const auto store_operations = std::ranges::count_if(graph->operations, [](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::store;
    });
    ASSERT_EQ(store_operations, 2U);
    const auto load_access = std::ranges::find(graph->memory_accesses, load_operation->id,
                                               &GlobalDfgMemoryAccess::operation);
    ASSERT_NE(load_access, graph->memory_accesses.end());
    ASSERT_EQ(load_access->normalized_offset, std::optional<std::int64_t>{0x18});
    for (const auto& access : graph->memory_accesses) {
        if (!access.is_write)
            continue;
        EXPECT_EQ(access.normalized_base, load_access->normalized_base)
            << "A CFG PHI whose incoming address values are identical must retain their common normalized base.";
        EXPECT_EQ(access.normalized_offset, load_access->normalized_offset);
    }
    const auto model_result = semantic_service->build(*global_dfg, "ordinary-current-memory-source-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto function = std::ranges::find(model.functions, input.function.key,
                                            &SemanticFunctionManifest::function);
    ASSERT_NE(function, model.functions.end());
    const auto function_index = static_cast<std::uint32_t>(std::ranges::distance(model.functions.begin(), function));
    const auto load_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == function_index && occurrence.kind == SemanticNodeKind::operation &&
               occurrence.local_id == load_operation->id;
    });
    ASSERT_NE(load_occurrence, model.occurrences.end());
    const auto load_occurrence_index = static_cast<std::uint32_t>(
        std::ranges::distance(model.occurrences.begin(), load_occurrence));
    const auto field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& observation) {
        return observation.operation_occurrence == load_occurrence_index && !observation.is_write &&
               observation.access_width_bytes == 4U && !observation.logical_bits &&
               observation.bit_mappings.empty();
    });
    ASSERT_NE(field, model.fields.end()) << "The ordinary dword LOAD must remain a whole-byte field observation.";
    const auto state_fact = std::ranges::find_if(model.memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
        return fact.owner_group == field->owner_group && fact.byte_offset == field->byte_offset &&
               fact.access_width_bytes == 4U && fact.access_operation_occurrence == load_occurrence_index &&
               !fact.logical_bits && fact.bit_mappings.empty();
    });
    std::string state_diagnostics;
    for (const auto& fact : model.memory_state_facts)
        state_diagnostics += std::format("fact owner={}, offset={}, width={}, access={}, bits={}, alternatives={}; ",
                                         fact.owner_group, fact.byte_offset, fact.access_width_bytes,
                                         fact.access_operation_occurrence, fact.logical_bits.has_value(),
                                         fact.alternatives.size());
    for (const auto& frontier : model.frontiers)
        state_diagnostics += std::format("frontier {} at {}: {}; ", frontier.reason,
                                         frontier.occurrence.value_or(std::numeric_limits<std::uint32_t>::max()),
                                         frontier.explanation);
    for (const auto& access : graph->memory_accesses)
        state_diagnostics += std::format("access op={} write={} width={} space={} base={} offset={}; ",
                                         access.operation, access.is_write, access.size_bytes,
                                         access.memory_space ? access.memory_space->name() : std::string{"none"},
                                         access.normalized_base
                                             ? std::format("{}:0x{:x}:{}", access.normalized_base->space.name(),
                                                           access.normalized_base->offset,
                                                           access.normalized_base->size)
                                             : std::string{"none"},
                                         access.normalized_offset ? std::to_string(*access.normalized_offset)
                                                                  : std::string{"none"});
    for (const auto& span : spans.spans()) {
        if (span.name != "class_recovery.memory_state_projection")
            continue;
        for (const auto& attribute : span.attributes)
            if (std::holds_alternative<std::int64_t>(attribute.value))
                state_diagnostics += std::format("{}={}; ", attribute.key, std::get<std::int64_t>(attribute.value));
    }
    ASSERT_NE(state_fact, model.memory_state_facts.end())
        << "Ordinary whole-container reads must retain a current-memory source fact when a local STORE may reach them. "
        << state_diagnostics;
    ASSERT_TRUE(state_fact->complete);
    ASSERT_EQ(state_fact->strength, SemanticEvidenceStrength::must);
    ASSERT_EQ(state_fact->alternatives.size(), 2U);
    std::set<std::uint32_t> reaching_store_occurrences;
    std::set<std::uint32_t> reaching_value_occurrences;
    for (const auto& alternative : state_fact->alternatives) {
        reaching_store_occurrences.insert(alternative.sources.front().source_operation_occurrence);
        reaching_value_occurrences.insert(alternative.sources.front().value_occurrence);
        EXPECT_FALSE(alternative.constant_value);
        EXPECT_NE(alternative.guard, "unknown");
        EXPECT_EQ(alternative.sources.front().source_bit_mappings,
                  (std::vector<SemanticMemoryValueBitMapping>{{{0U, 32U}, {0U, 32U}}}));
        ASSERT_LT(alternative.sources.front().source_operation_occurrence, model.occurrences.size());
        const auto& source_operation_occurrence = model.occurrences[alternative.sources.front().source_operation_occurrence];
        EXPECT_EQ(source_operation_occurrence.function_index, function_index);
        const auto store_operation = std::ranges::find(graph->operations, source_operation_occurrence.local_id,
                                                       &GlobalDfgOperation::id);
        ASSERT_NE(store_operation, graph->operations.end());
        EXPECT_EQ(store_operation->low_pcode.opcode, PcodeOpcode::store);
        ASSERT_LT(alternative.sources.front().value_occurrence, model.occurrences.size());
        const auto& source_value_occurrence = model.occurrences[alternative.sources.front().value_occurrence];
        const auto source_value = std::ranges::find(graph->values, source_value_occurrence.local_id,
                                                    &GlobalDfgValue::id);
        ASSERT_NE(source_value, graph->values.end());
        ASSERT_TRUE(source_value->defining_operation);
        const auto source_definition = std::ranges::find(graph->operations, *source_value->defining_operation,
                                                         &GlobalDfgOperation::id);
        ASSERT_NE(source_definition, graph->operations.end());
        EXPECT_EQ(source_definition->low_pcode.opcode, PcodeOpcode::int_add)
            << "Current-memory provenance must identify each computed STORE operand, not invent a copy to the input.";
    }
    EXPECT_EQ(reaching_store_occurrences.size(), 2U)
        << "Mutually exclusive write branches must remain independent current-memory alternatives.";
    EXPECT_EQ(reaching_value_occurrences.size(), 2U);

    const auto encoded = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto decoded_fact = std::ranges::find_if(
        (*decoded)->memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == load_occurrence_index && !fact.logical_bits;
        });
    ASSERT_NE(decoded_fact, (*decoded)->memory_state_facts.end());
    EXPECT_EQ(*decoded_fact, *state_fact)
        << "Durable validation must preserve exact nonconstant byte routes and their full-width source mapping.";
    auto missing_exact_source_mapping = model;
    auto invalid_fact = std::ranges::find_if(
        missing_exact_source_mapping.memory_state_facts, [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == load_occurrence_index && !fact.logical_bits;
        });
    ASSERT_NE(invalid_fact, missing_exact_source_mapping.memory_state_facts.end());
    const auto invalid_fact_index = static_cast<std::size_t>(
        invalid_fact - missing_exact_source_mapping.memory_state_facts.begin());
    auto invalid_fact_value = missing_exact_source_mapping.memory_state_facts.get(invalid_fact_index);
    invalid_fact_value.alternatives.front().sources.front().source_bit_mappings.clear();
    missing_exact_source_mapping.memory_state_facts.replace(invalid_fact_index, invalid_fact_value);
    EXPECT_FALSE(semantic_service->encode_snapshot(missing_exact_source_mapping))
        << "A complete ordinary-byte fact without exact source-bit coverage must fail durable validation.";

    const auto memory_state_span = std::ranges::find(
        spans.spans(), "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(memory_state_span, spans.spans().end());
    const auto ordinary_count = std::ranges::find(memory_state_span->attributes,
        "class_recovery.memory_state_ordinary_candidate_count", &telemetry::Field::key);
    ASSERT_NE(ordinary_count, memory_state_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(ordinary_count->value));
    EXPECT_GE(std::get<std::int64_t>(ordinary_count->value), 1);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Projected local and interprocedural field memory sources" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "fact_count" && std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) > 0;
               });
    }));

    verify_semantic_reports(
        *global_dfg, "OrdinaryFieldReadRetainsExactComputedStoreSource",
        "Two mutually exclusive branches store different computed dwords to the same ordinary object field at offset "
        "0x18 before a "
        "joined read. The current-memory index must retain both exact SSA sources with full-width bit provenance, "
        "without claiming either arithmetic producer copied its input.",
        {{input, graph,
          "struct Record { unsigned char reserved[0x18]; unsigned int value; };\n"
          "unsigned int read_after_write(Record *p, unsigned int input, bool choose) {\n"
          "    if (choose) p->value = input + 7;\n"
          "    else p->value = input + 3;\n"
          "    return p->value;\n"
          "}"}},
        model,
        {"The joined dword LOAD has two separate exact memory-state alternatives from its local STOREs.",
         "Both source-to-memory routes map value bits [0,32) to memory bits [0,32) and survive snapshot round-trip.",
         "The stored value remains the INT_ADD output, so the memory fact does not imply an identity copy."},
        {"The ordinary field read remains visible as a four-byte field observation.",
         "The aggregate memory-state span and structured log report an ordinary-field candidate and a fact."},
        {"The current-memory fact is missing for the ordinary whole-container LOAD.",
         "The computed INT_ADD producer is mislabeled as a direct copy of the input register."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Keeps a LOAD eligible for memory-state resolution when local stores use multiple symbolic pointer bases.
/// The flat summary may retain exact byte ranges only after proving there is one exact base for that address space;
/// otherwise it must conservatively preserve the candidate instead of treating the bases as disjoint.
TEST(ClassRecoveryStress, MultipleLocalStoreBasesKeepLoadCandidateConservative) {
    constexpr std::uint64_t entry = 0xA21400U;
    const std::string name{"multiple_local_store_bases"};
    const auto first_object = storage("register", 0x08U, 8U);
    const auto second_object = storage("register", 0x10U, 8U);
    const auto loaded_value = storage("unique", entry + 0x100U, 4U);
    const auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), first_object, storage("const", 0x11223344U, 4U)},
                      memory_space("ram")),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), second_object, storage("const", 0x55667788U, 4U)},
                      memory_space("ram")),
            operation(PcodeOpcode::load, loaded_value,
                      {storage("const", 1U, 8U), first_object}, memory_space("ram")),
        }),
        one_operation_instruction(
            name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {loaded_value}), return_flow()),
    });

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    ASSERT_EQ(std::ranges::count_if((*graph_result)->memory_accesses,
                                    [](const GlobalDfgMemoryAccess& access) { return access.is_write; }), 2U);
    const auto load_access = std::ranges::find_if((*graph_result)->memory_accesses,
                                                   [](const GlobalDfgMemoryAccess& access) {
                                                       return !access.is_write;
                                                   });
    ASSERT_NE(load_access, (*graph_result)->memory_accesses.end());
    ASSERT_TRUE(load_access->normalized_base);
    const auto first_store = std::ranges::find_if((*graph_result)->memory_accesses,
                                                   [](const GlobalDfgMemoryAccess& access) {
                                                       return access.is_write;
                                                   });
    ASSERT_NE(first_store, (*graph_result)->memory_accesses.end());
    auto second_store = std::ranges::find_if(std::next(first_store), (*graph_result)->memory_accesses.end(),
                                              [](const GlobalDfgMemoryAccess& access) {
                                                  return access.is_write;
                                              });
    ASSERT_NE(second_store, (*graph_result)->memory_accesses.end());
    ASSERT_TRUE(first_store->normalized_base);
    ASSERT_TRUE(second_store->normalized_base);
    EXPECT_NE(first_store->normalized_base, second_store->normalized_base)
        << "The fixture must exercise two distinct symbolic pointer bases in one memory space.";

    telemetry::SpanCaptureScope spans;
    const auto model_result = semantic_service->build(*global_dfg, "multiple-local-store-bases-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto memory_state_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.memory_state_projection";
    });
    ASSERT_NE(memory_state_span, spans.spans().end());
    const auto read_integer = [](const telemetry::CapturedSpanRecord& span,
                                 std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (attribute == span.attributes.end())
            return std::nullopt;
        if (const auto* value = std::get_if<std::int64_t>(&attribute->value))
            return *value;
        return std::nullopt;
    };
    const auto candidate_count = read_integer(*memory_state_span,
                                              "class_recovery.memory_state_ordinary_candidate_count");
    ASSERT_TRUE(candidate_count);
    EXPECT_GT(*candidate_count, 0)
        << "Multiple exact bases are not enough to prove that the LOAD has no reaching local STORE.";

    const auto store_summary_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.release_consumed_store_address_summaries";
    });
    ASSERT_NE(store_summary_span, spans.spans().end());
    const auto exact_base_count = read_integer(*store_summary_span,
                                                "class_recovery.store_address_summary_release.exact_range_base_entry_count");
    const auto exact_range_count = read_integer(*store_summary_span,
                                                 "class_recovery.store_address_summary_release.exact_range_row_count");
    ASSERT_TRUE(exact_base_count);
    ASSERT_TRUE(exact_range_count);
    EXPECT_GE(*exact_base_count, 2);
    EXPECT_EQ(*exact_range_count, 0)
        << "A multi-base space must not retain ranges that its conservative lookup path cannot use.";
}

/// Verifies unaligned one-, two-, and four-byte writes all invalidate a unique four-byte current discriminator.
/// The report compares physical overlap widths side by side and preserves historical branch and payload evidence.
TEST(ClassRecoveryStress, PartialTagOverlapWidthsKeepCurrentDiscriminatorOpen) {
    telemetry::SpanCaptureScope spans;
    struct OverlapCase final {
        /// Unique code entry for this machine graph.
        std::uint64_t entry{};
        /// Physical width of the partial STORE.
        std::uint32_t width{};
        /// Stable function label shown in the report.
        std::string name;
    };
    const std::vector<OverlapCase> cases{
        {0xA20C00U, 1U, "partial_tag_overlap_1_byte"},
        {0xA20D00U, 2U, "partial_tag_overlap_2_bytes"},
        {0xA20E00U, 4U, "partial_tag_overlap_4_bytes"},
    };
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    std::vector<SemanticReportFunction> report_functions;
    std::vector<FunctionKey> function_keys;

    for (const auto& overlap_case : cases) {
        auto input = tag_memory_epoch_fixture(overlap_case.entry, overlap_case.width, true, 1U, false, false,
                                              overlap_case.name);
        const auto graph_result = global_dfg->build_function(input);
        ASSERT_TRUE(graph_result) << graph_result.error().message;
        const auto graph = *graph_result;
        ASSERT_FALSE(graph->cfg_incomplete);
        const auto store = std::ranges::find_if(graph->memory_accesses, [](const auto& access) {
            return access.is_write;
        });
        ASSERT_NE(store, graph->memory_accesses.end());
        EXPECT_EQ(store->normalized_offset, std::optional<std::int64_t>{1});
        EXPECT_EQ(store->size_bytes, overlap_case.width);

        const auto receiver = storage("register", 0x08U, 8U);
        const auto discriminator = global_dfg->analyze_discriminator(
            GlobalDfgObjectFamilyCandidate{input.function.key, receiver, 8, 0x18, graph->graph_version});
        EXPECT_TRUE(discriminator.incomplete) << overlap_case.name;
        EXPECT_EQ(discriminator.incomplete_reason, "partial_memory_byte_coverage") << overlap_case.name;
        EXPECT_FALSE(std::ranges::any_of(discriminator.evidence, [](const auto& evidence) {
            return evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store &&
                   evidence.state_certainty == GlobalDfgProofState::must;
        })) << "A misaligned " << overlap_case.width
            << "-byte write cannot prove the current four-byte discriminator value.";

        const auto payload_access = std::ranges::find_if(graph->memory_accesses, [](const auto& access) {
            return !access.is_write && access.normalized_offset == std::optional<std::int64_t>{8};
        });
        ASSERT_NE(payload_access, graph->memory_accesses.end());
        const auto state = global_dfg->resolve_value_at(
            input.function.key,
            GlobalDfgProgramPoint{payload_access->operation, GlobalDfgPointPosition::before, graph->graph_version},
            GlobalDfgLocation{storage("unique", 0U, 4U), true, AddressSpaceId{"ram"}, receiver, 0});
        ASSERT_TRUE(state) << state.error().message;
        EXPECT_TRUE(state->has_unresolved_remainder);
        EXPECT_TRUE(std::ranges::any_of(state->alternatives, [](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::unknown;
        }));

        const auto source_sketch =
            "struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };\n"
            "void " + overlap_case.name + "(MutableTag *p) {\n"
            "    unsigned int observed = p->kind;\n"
            "    if (observed == 1) {\n"
            "        write_unknown(" + std::to_string(overlap_case.width) +
            " bytes, (unsigned char *)&p->kind + 1);\n"
            "        observe64(p->a);\n"
            "        if (p->kind == 2) observe64(p->b);\n"
            "    }\n"
            "}";
        function_keys.push_back(input.function.key);
        report_functions.push_back(SemanticReportFunction{input, graph, source_sketch});
    }

    const auto model_result = semantic_service->build(*global_dfg, "stress-partial-tag-overlap-widths-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_FALSE(model.complete);
    for (const auto& key : function_keys) {
        const auto function = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        ASSERT_NE(function, model.functions.end());
        const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
        EXPECT_TRUE(retains_payload_read(model, function_index, 8));
        EXPECT_TRUE(retains_payload_read(model, function_index, 16));
    }
    EXPECT_FALSE(std::ranges::any_of(model.memory_state_facts, [](const SemanticMemoryStateFact& fact) {
        return fact.byte_offset == 0U && fact.complete && fact.strength == SemanticEvidenceStrength::must &&
               std::ranges::any_of(fact.alternatives, [](const auto& alternative) {
                   return alternative.constant_value.has_value();
               });
    })) << "No unaligned partial overlap can publish a unique current discriminator value.";

    verify_semantic_reports(
        *global_dfg, "S3_9PartialTagOverlapWidthsKeepCurrentDiscriminatorOpen",
        "Three independent fixtures write one, two, or four bytes beginning at tag byte +1. Each write overlaps the "
        "four-byte discriminator without covering it exactly, so the previous kind == 1 branch remains historical "
        "context while the current tag state stays unresolved. The payload reads remain ordinary machine evidence.",
        report_functions, model,
        {"The report shows one-, two-, and four-byte STORE widths at the same unaligned +1 discriminator offset.",
         "Each current tag query remains incomplete and has no exact must-reaching STORE."},
        {"The earlier `kind == 1` guard remains attached to its historical route.",
         "The independent +0x08 and +0x10 payload reads remain present in every fixture."},
        {"An unaligned partial overlap is widened into a complete exact four-byte discriminator value.",
         "A partial overwrite removes unrelated payload memory observations."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Verifies volatile and atomic writes remain state barriers while retaining distinct machine annotations and reasons.
/// A constant write is intentionally insufficient to prove a current discriminator when external or concurrent
/// memory changes are outside the sequential resolver model.
TEST(ClassRecoveryStress, VolatileAndAtomicTagStoresKeepCurrentStateOpen) {
    telemetry::SpanCaptureScope spans;
    struct AccessCase final {
        /// Unique machine entry for one annotated operation.
        std::uint64_t entry{};
        /// Function label shown in the paired report.
        std::string name;
        /// Whether the STORE is externally observable and externally mutable.
        bool is_volatile{};
        /// Whether the STORE is atomic with unmodeled concurrent ordering.
        bool is_atomic{};
        /// Incomplete reason returned by the Global DFG resolver.
        std::string reason;
    };
    const std::vector<AccessCase> cases{
        {0xA20F00U, "volatile_tag_store", true, false, "volatile_memory_access"},
        {0xA21000U, "atomic_tag_store", false, true, "atomic_memory_access"},
    };
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    std::vector<SemanticReportFunction> report_functions;
    std::vector<FunctionKey> function_keys;

    for (const auto& access_case : cases) {
        auto input = tag_memory_epoch_fixture(access_case.entry, 4U, false, 0U, access_case.is_volatile,
                                              access_case.is_atomic, access_case.name);
        const auto graph_result = global_dfg->build_function(input);
        ASSERT_TRUE(graph_result) << graph_result.error().message;
        const auto graph = *graph_result;
        const auto store = std::ranges::find_if(graph->memory_accesses, [](const auto& access) {
            return access.is_write;
        });
        ASSERT_NE(store, graph->memory_accesses.end());
        EXPECT_EQ(store->size_bytes, 4U);
        EXPECT_EQ(store->volatile_access, access_case.is_volatile);
        EXPECT_EQ(store->atomic_access, access_case.is_atomic);

        const auto receiver = storage("register", 0x08U, 8U);
        const auto payload_access = std::ranges::find_if(graph->memory_accesses, [](const auto& access) {
            return !access.is_write && access.normalized_offset == std::optional<std::int64_t>{8};
        });
        ASSERT_NE(payload_access, graph->memory_accesses.end());
        const auto state = global_dfg->resolve_value_at(
            input.function.key,
            GlobalDfgProgramPoint{payload_access->operation, GlobalDfgPointPosition::before, graph->graph_version},
            GlobalDfgLocation{storage("unique", 0U, 4U), true, AddressSpaceId{"ram"}, receiver, 0});
        ASSERT_TRUE(state) << state.error().message;
        EXPECT_TRUE(state->has_unresolved_remainder);
        EXPECT_EQ(state->incomplete_reason, access_case.reason);
        EXPECT_TRUE(std::ranges::any_of(spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.query.resolve_value_at" &&
                   std::ranges::any_of(span.attributes, [&](const telemetry::Field& field) {
                       return field.key == "recode.global_dfg.incomplete_reason" &&
                              std::holds_alternative<std::string>(field.value) &&
                              std::get<std::string>(field.value) == access_case.reason;
                   });
        })) << "The memory query span must expose the reason the state proof stopped.";

        const auto discriminator = global_dfg->analyze_discriminator(
            GlobalDfgObjectFamilyCandidate{input.function.key, receiver, 8, 0x18, graph->graph_version});
        EXPECT_TRUE(discriminator.incomplete);
        EXPECT_EQ(discriminator.incomplete_reason, access_case.reason);
        EXPECT_FALSE(std::ranges::any_of(discriminator.evidence, [](const auto& evidence) {
            return evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store &&
                   evidence.state_certainty == GlobalDfgProofState::must;
        }));

        const auto access_name = access_case.is_atomic ? "atomic" : "volatile";
        const auto source_sketch =
            "struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long payload; };\n"
            "void " + access_case.name + "(MutableTag *p) {\n"
            "    unsigned int observed = p->kind;\n"
            "    if (observed == 1) {\n"
            "        " + access_name + "_store(&p->kind, 2);\n"
            "        observe64(p->payload);\n"
            "        if (p->kind == 2) observe64(p->payload);\n"
            "    }\n"
            "}";
        function_keys.push_back(input.function.key);
        report_functions.push_back(SemanticReportFunction{input, graph, source_sketch});
    }

    const auto model_result = semantic_service->build(*global_dfg, "stress-volatile-atomic-tag-stores-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_FALSE(model.complete);
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "volatile_memory_access";
    }));
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "atomic_memory_access";
    }));
    for (const auto& key : function_keys) {
        const auto function = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        ASSERT_NE(function, model.functions.end());
        const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
        EXPECT_TRUE(retains_payload_read(model, function_index, 8));
    }

    verify_semantic_reports(
        *global_dfg, "S3_9VolatileAndAtomicTagStoresKeepCurrentStateOpen",
        "The volatile and atomic fixtures each store the constant tag value 2 after a historical kind == 1 guard. "
        "Since externally mutable volatile memory and concurrent atomic memory are not modeled as stable sequential "
        "state, a later tag read remains unresolved. The raw graph labels the exact access annotation explicitly.",
        report_functions, model,
        {"The volatile and atomic access attributes remain distinct in the machine graph.",
         "Neither known constant STORE becomes a unique must-current tag across its external-state boundary."},
        {"The earlier branch and payload read remain represented independently of the current-state frontier."},
        {"Volatile or atomic memory is silently treated as an ordinary, stable local value.",
         "The access annotation is dropped while constructing the Global DFG or portable snapshot."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

} // namespace recode::services::class_recovery::memory_epoch_tests
