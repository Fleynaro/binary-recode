// Module purpose: This focused integration fixture exercises one machine handler reached through two different
// indirect-call mechanisms: an ordinary Task callback member and a virtual-table slot. It verifies that shared
// implementation code preserves each receiver's callsite provenance and never turns callback data into a vfptr.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.shared_handler_tests;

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
import recode.service.class_recovery.fixture_oracle;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::shared_handler_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using namespace recode::services::class_recovery::tests::fixture_oracle;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Builds the shared implementation body that observes the same receiver-relative payload for either callsite.
/// @param entry Code address anchoring this handler's function and unique Low P-code temporaries.
/// @param profile Established Microsoft x64 ABI profile that maps the first argument to RCX.
/// @return ABI-profiled machine body that reads one eight-byte receiver field and returns normally.
/// @pre Both callsites supply their object pointer in the profile's first integer/pointer argument slot.
/// @post The body contains no table, callback, source type, or invocation-specific information.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput make_shared_handler(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"shared_handler_machine"};
    const auto address = storage("unique", entry + 0x100U, 8U);
    const auto value = storage("unique", entry + 0x108U, 8U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, address,
                      {storage("register", 0x08U, 8U), storage("const", 8U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, value,
                      {storage("const", 1U, 8U), address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a callsite whose object begins with an ordinary code pointer rather than a table pointer.
/// @param entry Code address anchoring this callback dispatcher and its temporary storage.
/// @param task_address Address of the fixture's immutable Task image with callback at byte offset zero.
/// @param profile ABI profile used to bind the same Task pointer in RCX at the indirect call.
/// @return Low P-code function that loads Task.callback, passes Task as argument zero, and performs CALLIND.
/// @pre The machine image contains a relocation from task_address directly to the shared handler entry.
/// @post The loaded callback is consumed as a code target; no table dereference is implied by this function.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput make_callback_dispatcher(
    std::uint64_t entry, std::uint64_t task_address,
    const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"ordinary_callback_dispatch_machine"};
    const auto callback_address = storage("unique", entry + 0x100U, 8U);
    const auto callback_target = storage("unique", entry + 0x108U, 8U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("const", task_address, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, callback_address,
                      {storage("register", 0x08U, 8U), storage("const", 0U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::load, callback_target,
                      {storage("const", 1U, 8U), callback_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::call_ind, std::nullopt, {callback_target}),
            recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt,
                                   callback_target, true, false}),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a callsite whose receiver begins with a data pointer to a function table.
/// @param entry Code address anchoring this virtual-dispatch fixture and its temporary storage.
/// @param object_address Address of the immutable VirtualEntity image containing its vfptr at offset zero.
/// @param profile ABI profile used to bind the same object pointer in RCX at the selected table call.
/// @return Low P-code that loads the vfptr, reads its +0x08 code slot, passes the object, and performs CALLIND.
/// @pre object_address relocates to a table whose +0x08 slot names the shared handler implementation.
/// @post The object field and table slot remain separate reads with independent address provenance.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput make_virtual_dispatcher(
    std::uint64_t entry, std::uint64_t object_address,
    const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"virtual_slot_dispatch_machine"};
    const auto vptr_address = storage("unique", entry + 0x100U, 8U);
    const auto vptr = storage("unique", entry + 0x108U, 8U);
    const auto slot_address = storage("unique", entry + 0x110U, 8U);
    const auto target = storage("unique", entry + 0x118U, 8U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("const", object_address, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, vptr_address,
                      {storage("register", 0x08U, 8U), storage("const", 0U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::load, vptr,
                      {storage("const", 1U, 8U), vptr_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::int_add, slot_address, {vptr, storage("const", 8U, 8U)})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::load, target,
                      {storage("const", 1U, 8U), slot_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::call_ind, std::nullopt, {target}),
            recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt,
                                   target, true, false}),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Finds an operation only when both its machine instruction address and Low P-code opcode agree.
/// @param graph Function-local graph that owns the operation namespace.
/// @param address Exact instruction address assigned by the fixture builder.
/// @param opcode Expected canonical Low P-code operation.
/// @return Matching operation row, or null when graph construction did not preserve the anchor.
[[nodiscard]] const GlobalDfgOperation* find_operation(
    const GlobalDfgLocalGraph& graph, std::uint64_t address, PcodeOpcode opcode) {
    const auto found = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.instruction_address == Address{AddressSpaceId{"ram"}, address} &&
               candidate.low_pcode.opcode == opcode;
    });
    return found == graph.operations.end() ? nullptr : &*found;
}

/// Finds a graph value by its exact value kind and complete storage slice.
/// @param graph Function-local graph whose SSA values are searched.
/// @param kind Required value category, such as an operation result.
/// @param location Exact storage space, offset, and width expected at the value.
/// @return Matching immutable value row, or null when the expected value is absent.
[[nodiscard]] const GlobalDfgValue* find_value(
    const GlobalDfgLocalGraph& graph, GlobalDfgValueKind kind, const StorageLocation& location) {
    const auto found = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& candidate) {
        return candidate.kind == kind && candidate.storage == std::optional<StorageLocation>{location};
    });
    return found == graph.values.end() ? nullptr : &*found;
}

/// Resolves one exact function-local node to its durable occurrence in the completed semantic model.
/// @param model Immutable semantic generation containing all four fixture functions.
/// @param function Stable function identity that scopes local node IDs.
/// @param kind Value or operation namespace for local_id.
/// @param local_id Graph-local identity assigned by Global DFG.
/// @return Dense durable occurrence index, or no value when the node was not indexed.
[[nodiscard]] std::optional<std::uint32_t> find_occurrence(
    const ProgramSemanticModel& model, const recode::core::FunctionKey& function,
    SemanticNodeKind kind, GlobalDfgId local_id) {
    const auto manifest = std::ranges::find(model.functions, function,
                                            &SemanticFunctionManifest::function);
    if (manifest == model.functions.end())
        return std::nullopt;
    const auto function_index = static_cast<std::uint32_t>(manifest - model.functions.begin());
    const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
        return candidate.function_index == function_index && candidate.kind == kind &&
               candidate.local_id == local_id;
    });
    if (occurrence == model.occurrences.end())
        return std::nullopt;
    return static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
}

/// Finds the target row for one caller by following its durable CALLIND occurrence back to the function manifest.
/// @param model Immutable semantic generation with static target evaluation results.
/// @param caller Stable function key whose indirect call is being inspected.
/// @return The caller's target row, or null when no indexed CALLIND belongs to that function.
[[nodiscard]] std::shared_ptr<const SemanticIndirectCallTargetFact> find_call_target(
    const ProgramSemanticModel& model, const recode::core::FunctionKey& caller) {
    const auto target = std::ranges::find_if(model.indirect_call_targets, [&](const auto& candidate) {
        return candidate.call_occurrence < model.occurrences.size() &&
               model.occurrences[candidate.call_occurrence].function_index < model.functions.size() &&
               model.functions[model.occurrences[candidate.call_occurrence].function_index].function == caller;
    });
    return target == model.indirect_call_targets.end()
        ? std::shared_ptr<const SemanticIndirectCallTargetFact>{}
        : std::make_shared<const SemanticIndirectCallTargetFact>(*target);
}

/// Verifies one handler can be reached as both Task.callback and a virtual slot without conflating their objects.
/// The independent image gives the two receiver paths the same code address but distinct data/slot provenance.
TEST(ClassRecoverySharedHandlerIntegration, PreservesCallbackAndVirtualReceiverPathsForOneHandler) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t callback_entry = 0xe41000U;
    constexpr std::uint64_t virtual_entry = 0xe42000U;
    constexpr std::uint64_t handler_entry = 0xe43000U;
    constexpr std::uint64_t task_image = 0xe50000U;
    constexpr std::uint64_t virtual_entity_image = 0xe50100U;
    constexpr std::uint64_t virtual_table = 0xe51000U;

    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    const std::vector<GlobalDfgFunctionInput> inputs{
        make_callback_dispatcher(callback_entry, task_image, profile),
        make_virtual_dispatcher(virtual_entry, virtual_entity_image, profile),
        make_shared_handler(handler_entry, profile),
    };
    EXPECT_TRUE(std::ranges::none_of(inputs, [](const GlobalDfgFunctionInput& input) {
        return input.function.name.find("fx_") != std::string::npos;
    })) << "Source type and fixture names must remain report-only, not analyzer-visible labels.";

    // The fixture oracle pins two different receiver records and two different ways to load the same handler.
    const std::vector<GlobalDfgMachineDataRegion> regions{
        {Address{AddressSpaceId{"ram"}, task_image}, std::vector<std::uint8_t>(16U, 0U), true, false, false},
        {Address{AddressSpaceId{"ram"}, virtual_entity_image},
         std::vector<std::uint8_t>(16U, 0U), true, false, false},
        {Address{AddressSpaceId{"ram"}, virtual_table},
         std::vector<std::uint8_t>(16U, 0U), true, false, false},
    };
    const std::vector<GlobalDfgMachineDataRelocation> relocations{
        {Address{AddressSpaceId{"ram"}, task_image}, 8U,
         Address{AddressSpaceId{"ram"}, handler_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, virtual_entity_image}, 8U,
         Address{AddressSpaceId{"ram"}, virtual_table}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, virtual_table + 8U}, 8U,
         Address{AddressSpaceId{"ram"}, handler_entry}, 0, GlobalDfgRelocationKind::absolute},
    };

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), inputs.size());
    std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> graphs;
    graphs.reserve(graph_batch->size());
    for (const auto& graph : *graph_batch) {
        ASSERT_TRUE(graph);
        graphs.push_back(graph);
    }
    const auto image_revision = global_dfg->replace_machine_data(regions, relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    FixtureOracleManifest machine_manifest;
    machine_manifest.case_id = "S3.2_shared_callback_and_virtual_handler";
    machine_manifest.abi_profile_id = profile.id;
    machine_manifest.pointer_width_bits = 64U;
    machine_manifest.machine_accesses = {
        {FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, callback_entry + 2U}, 0U},
         8U, false, 0, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        {FixtureOperationAnchor{inputs[1].function.key, Address{AddressSpaceId{"ram"}, virtual_entry + 2U}, 0U},
         8U, false, 0, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        {FixtureOperationAnchor{inputs[1].function.key, Address{AddressSpaceId{"ram"}, virtual_entry + 4U}, 0U},
         8U, false, 8, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        {FixtureOperationAnchor{inputs[2].function.key, Address{AddressSpaceId{"ram"}, handler_entry + 1U}, 0U},
         8U, false, 8, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
    };
    machine_manifest.machine_calls = {
        {FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, callback_entry + 3U}, 0U},
         GlobalDfgCallKind::indirect, std::nullopt},
        {FixtureOperationAnchor{inputs[1].function.key, Address{AddressSpaceId{"ram"}, virtual_entry + 5U}, 0U},
         GlobalDfgCallKind::indirect, std::nullopt},
    };
    const std::vector<FixtureOracleFunctionGraph> oracle_graphs{
        {inputs[0].function.key, graphs[0]}, {inputs[1].function.key, graphs[1]},
        {inputs[2].function.key, graphs[2]},
    };
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, oracle_graphs));

    const auto model_result = class_recovery->build(*global_dfg, machine_manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(machine_manifest, model, oracle_graphs);
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);
    ASSERT_EQ(model.indirect_call_targets.size(), 2U);

    const auto callback_target = find_call_target(model, inputs[0].function.key);
    const auto virtual_target = find_call_target(model, inputs[1].function.key);
    ASSERT_NE(callback_target, nullptr);
    ASSERT_NE(virtual_target, nullptr);
    const auto expected_handler = std::ranges::find(model.functions, inputs[2].function.key,
                                                     &SemanticFunctionManifest::function);
    ASSERT_NE(expected_handler, model.functions.end());
    const auto handler_index = static_cast<std::uint32_t>(expected_handler - model.functions.begin());
    for (const auto& target : {callback_target, virtual_target}) {
        ASSERT_EQ(target->candidate_entries,
                  (std::vector<Address>{Address{AddressSpaceId{"ram"}, handler_entry}}));
        EXPECT_EQ(target->candidate_function_indexes, (std::vector<std::uint32_t>{handler_index}));
        EXPECT_TRUE(target->expression_resolution_complete);
        EXPECT_TRUE(target->residual_unknown)
            << "An immutable image candidate does not prove all runtime callback/virtual targets are known.";
    }
    ASSERT_EQ(callback_target->image_read_indexes.size(), 1U);
    ASSERT_EQ(virtual_target->image_read_indexes.size(), 2U);
    std::set<Address> callback_reads;
    std::set<Address> virtual_reads;
    for (const auto read_index : callback_target->image_read_indexes) {
        ASSERT_LT(read_index, model.machine_data_reads.size());
        callback_reads.insert(model.machine_data_reads[read_index].address);
    }
    for (const auto read_index : virtual_target->image_read_indexes) {
        ASSERT_LT(read_index, model.machine_data_reads.size());
        virtual_reads.insert(model.machine_data_reads[read_index].address);
    }
    EXPECT_EQ(callback_reads, (std::set<Address>{Address{AddressSpaceId{"ram"}, task_image}}));
    EXPECT_EQ(virtual_reads, (std::set<Address>{Address{AddressSpaceId{"ram"}, virtual_entity_image},
                                                Address{AddressSpaceId{"ram"}, virtual_table + 8U}}));

    const auto* callback_load = find_operation(*graphs[0], callback_entry + 2U, PcodeOpcode::load);
    const auto* virtual_vptr_load = find_operation(*graphs[1], virtual_entry + 2U, PcodeOpcode::load);
    const auto* virtual_target_load = find_operation(*graphs[1], virtual_entry + 4U, PcodeOpcode::load);
    const auto* shared_field_load = find_operation(*graphs[2], handler_entry + 1U, PcodeOpcode::load);
    ASSERT_NE(callback_load, nullptr);
    ASSERT_NE(virtual_vptr_load, nullptr);
    ASSERT_NE(virtual_target_load, nullptr);
    ASSERT_NE(shared_field_load, nullptr);
    const auto callback_target_value = find_value(
        *graphs[0], GlobalDfgValueKind::operation_output, storage("unique", callback_entry + 0x108U, 8U));
    const auto virtual_vptr_value = find_value(
        *graphs[1], GlobalDfgValueKind::operation_output, storage("unique", virtual_entry + 0x108U, 8U));
    const auto virtual_target_value = find_value(
        *graphs[1], GlobalDfgValueKind::operation_output, storage("unique", virtual_entry + 0x118U, 8U));
    const auto handler_receiver = find_value(
        *graphs[2], GlobalDfgValueKind::local_entry, storage("register", 0x08U, 8U));
    ASSERT_NE(callback_target_value, nullptr);
    ASSERT_NE(virtual_vptr_value, nullptr);
    ASSERT_NE(virtual_target_value, nullptr);
    ASSERT_NE(handler_receiver, nullptr);
    const auto callback_target_occurrence = find_occurrence(
        model, inputs[0].function.key, SemanticNodeKind::value, callback_target_value->id);
    const auto virtual_vptr_occurrence = find_occurrence(
        model, inputs[1].function.key, SemanticNodeKind::value, virtual_vptr_value->id);
    const auto virtual_target_occurrence = find_occurrence(
        model, inputs[1].function.key, SemanticNodeKind::value, virtual_target_value->id);
    const auto handler_receiver_occurrence = find_occurrence(
        model, inputs[2].function.key, SemanticNodeKind::value, handler_receiver->id);
    const auto callback_call = find_operation(*graphs[0], callback_entry + 3U, PcodeOpcode::call_ind);
    const auto virtual_call = find_operation(*graphs[1], virtual_entry + 5U, PcodeOpcode::call_ind);
    ASSERT_NE(callback_call, nullptr);
    ASSERT_NE(virtual_call, nullptr);
    const auto callback_call_occurrence = find_occurrence(
        model, inputs[0].function.key, SemanticNodeKind::operation, callback_call->id);
    const auto virtual_call_occurrence = find_occurrence(
        model, inputs[1].function.key, SemanticNodeKind::operation, virtual_call->id);
    ASSERT_TRUE(callback_target_occurrence);
    ASSERT_TRUE(virtual_vptr_occurrence);
    ASSERT_TRUE(virtual_target_occurrence);
    ASSERT_TRUE(handler_receiver_occurrence);
    ASSERT_TRUE(callback_call_occurrence);
    ASSERT_TRUE(virtual_call_occurrence);

    // Keep pointer-use assertions tied to the exact value occurrence consumed by the machine operation.
    const auto has_type_use = [&](std::uint32_t occurrence, SemanticTypeKind type) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence && evidence.kind == type;
        });
    };
    EXPECT_TRUE(has_type_use(*callback_target_occurrence, SemanticTypeKind::code_pointer));
    EXPECT_FALSE(has_type_use(*callback_target_occurrence, SemanticTypeKind::data_pointer))
        << "Task.callback is consumed as code, not reused as an object-base/vfptr data pointer.";
    EXPECT_TRUE(has_type_use(*virtual_vptr_occurrence, SemanticTypeKind::data_pointer));
    EXPECT_TRUE(has_type_use(*virtual_target_occurrence, SemanticTypeKind::code_pointer));

    const auto callback_argument = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.boundary_occurrence == callback_call_occurrence &&
               relation.destination_occurrence == *handler_receiver_occurrence;
    });
    const auto virtual_argument = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.boundary_occurrence == virtual_call_occurrence &&
               relation.destination_occurrence == *handler_receiver_occurrence;
    });
    ASSERT_NE(callback_argument, model.relations.end());
    ASSERT_NE(virtual_argument, model.relations.end());
    EXPECT_NE(callback_argument->source_occurrence, virtual_argument->source_occurrence);
    EXPECT_EQ(model.occurrences[callback_argument->source_occurrence].function_index,
              static_cast<std::uint32_t>(std::ranges::find(model.functions, inputs[0].function.key,
                  &SemanticFunctionManifest::function) - model.functions.begin()));
    EXPECT_EQ(model.occurrences[virtual_argument->source_occurrence].function_index,
              static_cast<std::uint32_t>(std::ranges::find(model.functions, inputs[1].function.key,
                  &SemanticFunctionManifest::function) - model.functions.begin()));
    EXPECT_FALSE(std::ranges::any_of(model.virtual_table_metadata, [&](const auto& metadata) {
        return std::ranges::find(metadata.call_occurrences, *callback_call_occurrence) !=
               metadata.call_occurrences.end();
    })) << "A direct callback relocation is not a table[-1] or virtual-table metadata observation.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        const bool links_receivers =
            (relation.source_occurrence == callback_argument->source_occurrence &&
             relation.destination_occurrence == virtual_argument->source_occurrence) ||
            (relation.source_occurrence == virtual_argument->source_occurrence &&
             relation.destination_occurrence == callback_argument->source_occurrence);
        return links_receivers && (relation.kind == SemanticRelationKind::same_type ||
                                   relation.kind == SemanticRelationKind::same_object);
    })) << "Sharing one implementation body does not prove Task and VirtualEntity are one type or object.";

    for (const auto& group : model.object_groups) {
        bool contains_callback_view{};
        bool contains_virtual_view{};
        for (const auto root : group.root_occurrences) {
            if (root >= model.occurrences.size())
                continue;
            const auto function_index = model.occurrences[root].function_index;
            ASSERT_LT(function_index, model.functions.size())
                << "Every durable object root must reference an installed function manifest.";
            contains_callback_view = contains_callback_view ||
                model.functions[function_index].function == inputs[0].function.key;
            contains_virtual_view = contains_virtual_view ||
                model.functions[function_index].function == inputs[1].function.key;
        }
        EXPECT_FALSE(contains_callback_view && contains_virtual_view)
            << "One object group must not combine the independent callback receiver and virtual receiver roots.";
    }

    const auto build_span = std::ranges::find(
        spans.spans(), "class_recovery.build",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end())
        << "Whole-program target discovery and model publication must be observable as a build span.";
    const auto candidate_count = std::ranges::find(
        build_span->attributes, "class_recovery.static_dispatch_candidate_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(candidate_count, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(candidate_count->value));
    EXPECT_EQ(std::get<std::int64_t>(candidate_count->value), 2)
        << "Telemetry must count both independently resolved image-backed CALLIND candidates.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& log) {
        return log.component == "class_recovery";
    })) << "The semantic build should emit its structured lifecycle diagnostic.";

    const std::vector<SemanticReportFunction> report_functions{
        {inputs[0], graphs[0],
         "struct fx_Task { void (*callback)(void *); unsigned long long value; };\n"
         "void fx_call_as_callback(void) {\n"
         "    // The fixture pins a receiver address so the callback slot has a concrete image relocation.\n"
         "    fx_Task *p = (fx_Task *)0xe50000;\n"
         "    p->callback(p);\n"
         "}"},
        {inputs[1], graphs[1],
         "struct fx_VirtualEntityImage { void **vfptr; unsigned long long value; };\n"
         "void fx_call_as_virtual(void) {\n"
         "    // This fixed image object makes both vptr and function-slot relocations independently auditable.\n"
         "    fx_VirtualEntityImage *p = (fx_VirtualEntityImage *)0xe50100;\n"
         "    p->vfptr[1](p);\n"
         "}"},
        {inputs[2], graphs[2],
         "void fx_universal_handler(void *p) { observe64(*(unsigned long long *)((char *)p + 8)); }"},
    };
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {graphs[0]->function, callback_target_value->id, false, graphs[0]->graph_version},
        {graphs[1]->function, virtual_vptr_value->id, false, graphs[1]->graph_version},
        {graphs[1]->function, virtual_target_value->id, false, graphs[1]->graph_version},
        {graphs[2]->function, handler_receiver->id, false, graphs[2]->graph_version},
    };
    const std::vector<GlobalDfgValueFlowOrigin> value_flow_origins{
        {graphs[0]->function, callback_target_value->id, graphs[0]->graph_version, {{0U, 64U}}},
        {graphs[1]->function, virtual_vptr_value->id, graphs[1]->graph_version, {{0U, 64U}}},
        {graphs[1]->function, virtual_target_value->id, graphs[1]->graph_version, {{0U, 64U}}},
    };
    verify_semantic_reports(
        *global_dfg, "S3_2SharedHandlerCallbackAndVirtualReceivers",
        "The same installed machine handler is a supported target of an ordinary Task callback field and a virtual "
        "table slot. Their receiver roots and target-load routes remain callsite-specific; a code-address match alone "
        "does not establish that the two source-level receiver types are equal.",
        report_functions, model,
        {"Both CALLINDs resolve to the same installed shared handler entry.",
         "The callback callsite reads one code pointer directly from Task +0x00.",
         "The virtual callsite separately reads VirtualEntity +0x00 as a data pointer and then reads a code pointer "
         "from table +0x08.",
         "Both call-argument relations bind their own caller receiver occurrence to the same handler RCX entry."},
        {"Each immutable image relocation supplies one candidate, while residual runtime targets remain open.",
         "The shared handler's +0x08 payload observation is reusable through both receiver contexts."},
        {"Task.callback is unconditionally classified as a vfptr or table address point.",
         "The shared handler address proves Task and VirtualEntity have the same nominal type or runtime object.",
         "The callback slot and virtual table slot are collapsed into one data-memory path."},
        value_flow_origins, traversal_origins,
        {"The raw image oracle contains exactly three relocations: Task.callback -> handler, VirtualEntity.vfptr -> "
         "table, and table[1] -> handler.",
         "The callback target has one image read; the virtual target has two independent image reads.",
         "The handler body is installed once and receives distinct callsite-qualified argument routes."});
}

} // namespace recode::services::class_recovery::shared_handler_tests
