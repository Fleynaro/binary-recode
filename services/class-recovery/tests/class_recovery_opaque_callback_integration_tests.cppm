// Module purpose: This integration fixture distinguishes opaque callback registration from immediate static calls.
// It proves that the default semantic model keeps external callback boundaries unknown and that a narrowly scoped
// environment contract can connect one captured object and one later event to a callback without binding unrelated
// registrations or manufacturing a synchronous call frame.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.opaque_callback_integration_tests;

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
import recode.service.class_recovery.service_call_test_helpers;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::opaque_callback_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::FlowInfo;
using recode::core::FlowKind;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Builds a registry caller with two registrations of one callback but different captured object contexts.
/// @param entry Machine entry that scopes unique storage and callsite instruction addresses.
/// @param callback_entry Exact code address passed to each opaque registration call.
/// @param registration_target Opaque external registry routine; it deliberately has no installed graph body.
/// @param profile Established Microsoft x64 profile used to preserve ABI slots for callback and context inputs.
/// @return Low P-code body that registers p at the first callsite and q at the second callsite.
/// @post No callback body is called synchronously by either registration instruction.
[[nodiscard]] GlobalDfgFunctionInput make_registration_function(
    std::uint64_t entry, std::uint64_t callback_entry, std::uint64_t registration_target,
    const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"opaque_callback_registry_registration_machine"};
    const auto first_context = storage("unique", entry + 0x100U, 8U);
    const auto second_context = storage("unique", entry + 0x108U, 8U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::copy, first_context, {storage("register", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::copy, second_context, {storage("register", 0x10U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("const", callback_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::copy, storage("register", 0x10U, 8U), {first_context})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", registration_target, 8U)}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, registration_target}, std::nullopt, true, false}),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("const", callback_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::copy, storage("register", 0x10U, 8U), {second_context})),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", registration_target, 8U)}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, registration_target}, std::nullopt, true, false}),
        one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a dispatcher that materializes its incoming event before forwarding it to an opaque external source.
/// @param entry Code address anchoring the dispatcher and its single callsite.
/// @param dispatch_target Opaque event source that may invoke registered callbacks in the future.
/// @param profile ABI facts identifying the event argument in the first integer/pointer slot.
/// @return Low P-code containing a durable event read, an external CALL, and a normal return.
/// @post The call remains an unknown external effect unless a separate callback relation is supplied.
[[nodiscard]] GlobalDfgFunctionInput make_dispatch_function(
    std::uint64_t entry, std::uint64_t dispatch_target,
    const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"opaque_event_dispatch_machine"};
    const auto event_snapshot = storage("unique", entry + 0x80U, 4U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::copy, event_snapshot, {storage("register", 0x08U, 4U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", dispatch_target, 8U)}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, dispatch_target}, std::nullopt, true, false}),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a callback that reads its captured payload only on the event-equals-one branch.
/// @param entry Callback code entry used for Low P-code addresses and unique-space temporaries.
/// @param profile ABI profile identifying the object context and event formals.
/// @return Machine body with RCX as context, EDX as event, one guarded eight-byte LOAD, and two exits.
/// @post The field observation remains guarded by the callback event formal until an environment relation is added.
[[nodiscard]] GlobalDfgFunctionInput make_callback_function(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"registered_callback_machine"};
    const auto event_matches = storage("unique", entry + 0x100U, 1U);
    const auto branch_target = entry + 3U;
    const auto payload_address = storage("unique", entry + 0x108U, 8U);
    const auto payload_value = storage("unique", entry + 0x110U, 8U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_equal, event_matches,
                      {storage("register", 0x10U, 4U), storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", branch_target, 8U), event_matches}),
        }, conditional_flow("ram", branch_target)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, branch_target}, {
            operation(PcodeOpcode::int_add, payload_address,
                      {storage("register", 0x08U, 8U), storage("const", 8U, 8U)}),
            operation(PcodeOpcode::load, payload_value,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Finds one canonical operation at an exact fixture instruction address.
/// @param graph Immutable local graph whose operation namespace is queried.
/// @param address Instruction address fixed by the Low P-code fixture.
/// @param opcode Required machine operation kind.
/// @return Matching operation or null when graph construction changed the expected fixture shape.
[[nodiscard]] const GlobalDfgOperation* operation_at(
    const GlobalDfgLocalGraph& graph, std::uint64_t address, PcodeOpcode opcode) {
    const auto found = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& operation_row) {
        return operation_row.instruction_address == Address{AddressSpaceId{"ram"}, address} &&
               operation_row.low_pcode.opcode == opcode;
    });
    return found == graph.operations.end() ? nullptr : &*found;
}

/// Selects one exact integer/pointer argument register slice from the established ABI profile.
/// @param profile Resolved machine calling convention attached to all fixture functions.
/// @param ordinal Zero-based ABI argument position.
/// @return Exact profile storage for that position, or no value when the requested slot is unsupported.
[[nodiscard]] std::optional<StorageLocation> integer_argument_storage(
    const recode::core::AbiCallingConventionProfile& profile, std::uint32_t ordinal) {
    const auto found = std::ranges::find_if(profile.argument_register_slots, [&](const auto& slot) {
        return slot.ordinal == ordinal && slot.value_class == recode::core::AbiValueClass::integer_or_pointer;
    });
    return found == profile.argument_register_slots.end()
        ? std::nullopt : std::optional<StorageLocation>{found->storage};
}

/// Exercises default unknown behavior and one explicit opaque callback registration/dispatch contract.
/// The fixture registers the same callback with two object contexts, then installs a contract for only the first
/// registration. Assertions protect against treating registration as an immediate call or fanning out the context.
TEST(ClassRecoveryOpaqueCallbackIntegration, KeepsRegistryUnknownUntilOneScopedRelationIsInstalled) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t registration_entry = 0xf61000U;
    constexpr std::uint64_t dispatch_entry = 0xf62000U;
    constexpr std::uint64_t callback_entry = 0xf63000U;
    constexpr std::uint64_t registration_target = 0xf71000U;
    constexpr std::uint64_t dispatch_target = 0xf72000U;

    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    const std::vector<GlobalDfgFunctionInput> inputs{
        make_registration_function(registration_entry, callback_entry, registration_target, profile),
        make_dispatch_function(dispatch_entry, dispatch_target, profile),
        make_callback_function(callback_entry, profile),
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
    // Resolve model-local indexes from stable function identity because durable-anchor sorting is not address ordered.
    const auto function_index_for = [](const ProgramSemanticModel& model,
                                       const recode::core::FunctionKey& function) {
        const auto found = std::ranges::find(model.functions, function, &SemanticFunctionManifest::function);
        return static_cast<std::uint32_t>(found - model.functions.begin());
    };
    const auto* registration_call = operation_at(*graphs[0], registration_entry + 4U, PcodeOpcode::call);
    const auto* unmodeled_second_registration = operation_at(*graphs[0], registration_entry + 7U,
                                                              PcodeOpcode::call);
    const auto* dispatch_call = operation_at(*graphs[1], dispatch_entry + 1U, PcodeOpcode::call);
    const auto* guarded_payload_load = operation_at(*graphs[2], callback_entry + 3U, PcodeOpcode::load);
    ASSERT_NE(registration_call, nullptr);
    ASSERT_NE(unmodeled_second_registration, nullptr);
    ASSERT_NE(dispatch_call, nullptr);
    ASSERT_NE(guarded_payload_load, nullptr);

    const auto default_model_result = recode::services::class_recovery::tests::build_semantic_model_for_test(
        *class_recovery, *global_dfg, "S3.3_opaque_callback_registry");
    ASSERT_TRUE(default_model_result) << default_model_result.error().message;
    const auto& default_model = **default_model_result;
    const auto default_registration_index = function_index_for(default_model, graphs[0]->function);
    const auto default_callback_index = function_index_for(default_model, graphs[2]->function);
    EXPECT_FALSE(default_model.complete)
        << "Opaque external registry and event calls must retain unknown effect frontiers by default.";
    EXPECT_TRUE(std::ranges::none_of(default_model.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::external_callback_capture ||
               relation.kind == SemanticRelationKind::external_callback_event;
    }));
    EXPECT_TRUE(std::ranges::none_of(default_model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.destination_occurrence < default_model.occurrences.size() &&
               default_model.occurrences[relation.destination_occurrence].function_index == default_callback_index &&
               relation.boundary_occurrence &&
               *relation.boundary_occurrence < default_model.occurrences.size() &&
               default_model.occurrences[*relation.boundary_occurrence].function_index == default_registration_index;
    })) << "A registry CALL is not a synchronous invocation edge to its callback body.";

    const auto callback_argument = integer_argument_storage(profile, 0U);
    const auto context_argument = integer_argument_storage(profile, 1U);
    ASSERT_TRUE(callback_argument);
    ASSERT_TRUE(context_argument);
    const auto registration_boundary = std::ranges::find(
        graphs[0]->call_boundaries, registration_call->id, &GlobalDfgCallBoundary::operation);
    const auto dispatch_boundary = std::ranges::find(
        graphs[1]->call_boundaries, dispatch_call->id, &GlobalDfgCallBoundary::operation);
    ASSERT_NE(registration_boundary, graphs[0]->call_boundaries.end());
    ASSERT_NE(dispatch_boundary, graphs[1]->call_boundaries.end());

    ClassRecoveryBuildPolicy policy;
    policy.external_callback_relation_contracts.push_back(SemanticExternalCallbackRelationContract{
        "s3.3-register-first-context-only",
        GlobalDfgNodeRef{graphs[0]->function, graphs[0]->graph_version, registration_call->id, true},
        graphs[2]->function,
        *callback_argument,
        *context_argument,
        GlobalDfgNodeRef{graphs[1]->function, graphs[1]->graph_version, dispatch_call->id, true},
        StorageLocation{"register", 0x08U, 4U},
        StorageLocation{"register", 0x08U, 8U},
        StorageLocation{"register", 0x10U, 4U},
    });
    const auto contracted_model_result = class_recovery->build(
        *global_dfg, "S3.3_opaque_callback_registry", policy, SemanticProgramSourceManifest{});
    ASSERT_TRUE(contracted_model_result) << contracted_model_result.error().message;
    const auto& contracted_model = **contracted_model_result;
    const auto registration_index = function_index_for(contracted_model, graphs[0]->function);
    const auto dispatch_index = function_index_for(contracted_model, graphs[1]->function);
    const auto callback_index = function_index_for(contracted_model, graphs[2]->function);
    EXPECT_FALSE(contracted_model.complete)
        << "A callback hypothesis adds a possible relation but cannot close the opaque library's other effects.";

    const auto context_entry = std::ranges::find_if(graphs[2]->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry &&
               value.storage == std::optional<StorageLocation>{StorageLocation{"register", 0x08U, 8U}};
    });
    const auto event_entry = std::ranges::find_if(graphs[2]->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry &&
               value.storage == std::optional<StorageLocation>{StorageLocation{"register", 0x10U, 4U}};
    });
    ASSERT_NE(context_entry, graphs[2]->values.end());
    ASSERT_NE(event_entry, graphs[2]->values.end());
    const auto context_occurrence = std::ranges::find_if(contracted_model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == callback_index && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == context_entry->id;
    });
    const auto event_occurrence = std::ranges::find_if(contracted_model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == callback_index && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == event_entry->id;
    });
    ASSERT_NE(context_occurrence, contracted_model.occurrences.end());
    ASSERT_NE(event_occurrence, contracted_model.occurrences.end());
    const auto context_occurrence_id = static_cast<std::uint32_t>(context_occurrence - contracted_model.occurrences.begin());
    const auto event_occurrence_id = static_cast<std::uint32_t>(event_occurrence - contracted_model.occurrences.begin());
    const auto callback_capture = std::ranges::find_if(contracted_model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::external_callback_capture &&
               relation.destination_occurrence == context_occurrence_id;
    });
    const auto callback_event = std::ranges::find_if(contracted_model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::external_callback_event &&
               relation.destination_occurrence == event_occurrence_id;
    });
    std::string callback_event_diagnostics;
    for (const auto& frontier : contracted_model.frontiers)
        if (frontier.reason.starts_with("external_callback"))
            callback_event_diagnostics += frontier.reason + ": " + frontier.explanation + "\n";
    if (callback_event == contracted_model.relations.end())
        for (const auto& relation : contracted_model.relations)
            if (relation.environment_contract_id == "s3.3-register-first-context-only")
                callback_event_diagnostics += "emitted relation kind=" +
                    std::to_string(std::to_underlying(relation.kind)) + " destination=" +
                    std::to_string(relation.destination_occurrence) + "\n";
    ASSERT_NE(callback_capture, contracted_model.relations.end());
    ASSERT_NE(callback_event, contracted_model.relations.end()) << callback_event_diagnostics;
    EXPECT_EQ(callback_capture->strength, SemanticEvidenceStrength::hypothesis);
    EXPECT_EQ(callback_event->strength, SemanticEvidenceStrength::hypothesis);
    EXPECT_EQ(callback_capture->environment_contract_id, "s3.3-register-first-context-only");
    EXPECT_EQ(callback_event->environment_contract_id, "s3.3-register-first-context-only");
    EXPECT_EQ(callback_capture->boundary_occurrence,
              std::optional<std::uint32_t>{static_cast<std::uint32_t>(
                  std::ranges::find_if(contracted_model.occurrences, [&](const auto& occurrence) {
                      return occurrence.function_index == registration_index &&
                             occurrence.kind == SemanticNodeKind::operation &&
                             occurrence.local_id == registration_call->id;
                  }) - contracted_model.occurrences.begin())});
    EXPECT_EQ(contracted_model.occurrences[callback_capture->source_occurrence].function_index, registration_index);
    EXPECT_EQ(contracted_model.occurrences[callback_event->source_occurrence].function_index, dispatch_index);
    EXPECT_EQ(callback_capture->source_bits, callback_capture->destination_bits);
    EXPECT_EQ(callback_event->source_bits, callback_event->destination_bits);
    EXPECT_EQ(callback_capture->support_occurrences.size(), 2U);
    EXPECT_EQ(callback_event->support_occurrences.size(), 2U);
    EXPECT_TRUE(std::ranges::none_of(contracted_model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::external_callback_capture &&
               relation.destination_occurrence == context_occurrence_id &&
               relation.source_occurrence < contracted_model.occurrences.size() &&
               contracted_model.occurrences[relation.source_occurrence].function_index == registration_index &&
               contracted_model.occurrences[relation.source_occurrence].local_id ==
                   unmodeled_second_registration->id;
    })) << "The contract selects one registration site and cannot bind every captured object to the callback.";

    const auto callback_field = std::ranges::find_if(contracted_model.fields, [&](const auto& field) {
        return field.operation_occurrence < contracted_model.occurrences.size() &&
               contracted_model.occurrences[field.operation_occurrence].function_index == callback_index &&
               contracted_model.occurrences[field.operation_occurrence].local_id == guarded_payload_load->id;
    });
    ASSERT_NE(callback_field, contracted_model.fields.end());
    ASSERT_LT(callback_field->context_id, contracted_model.contexts.size());
    const auto& callback_context = contracted_model.contexts[callback_field->context_id];
    EXPECT_TRUE(std::ranges::any_of(callback_context.typed_predicates, [&](const auto& predicate) {
        return predicate.left_occurrence == event_occurrence_id &&
               predicate.predicate == GlobalDfgPredicateOperator::equal && predicate.right_occurrence.has_value();
    })) << "The payload field stays under the callback's event == 1 guard, now connected to the dispatch event input.";
    EXPECT_TRUE(std::ranges::any_of(contracted_model.type_evidence, [&](const auto& evidence) {
        return evidence.subject_occurrence == context_occurrence_id &&
               evidence.kind == SemanticTypeKind::data_pointer &&
               evidence.strength == SemanticEvidenceStrength::hypothesis;
    }));

    // Schema 25 must retain provider provenance because these edges have no synchronous machine call frame.
    const auto encoded_callback_model = class_recovery->encode_snapshot(contracted_model);
    ASSERT_TRUE(encoded_callback_model) << encoded_callback_model.error().message;
    EXPECT_NE(encoded_callback_model->find("\"schema\":58"), std::string::npos);
    const auto decoded_callback_model = class_recovery->decode_snapshot(*encoded_callback_model);
    ASSERT_TRUE(decoded_callback_model) << decoded_callback_model.error().message;
    for (const auto kind : {SemanticRelationKind::external_callback_capture,
                            SemanticRelationKind::external_callback_event}) {
        const auto relation = std::ranges::find_if((*decoded_callback_model)->relations, [&](const auto& candidate) {
            return candidate.kind == kind && candidate.environment_contract_id ==
                       "s3.3-register-first-context-only";
        });
        EXPECT_NE(relation, (*decoded_callback_model)->relations.end());
    }

    const auto build_span = std::ranges::find_if(spans.spans(), [](const auto& candidate) {
        if (candidate.name != "class_recovery.build")
            return false;
        const auto binding = std::ranges::find(candidate.attributes,
                                               "class_recovery.external_callback_context_binding_count",
                                               &recode::observability::telemetry::Field::key);
        return binding != candidate.attributes.end() &&
               std::holds_alternative<std::int64_t>(binding->value) &&
               std::get<std::int64_t>(binding->value) > 0;
    });
    ASSERT_NE(build_span, spans.spans().end());
    const auto context_bindings = std::ranges::find(
        build_span->attributes, "class_recovery.external_callback_context_binding_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(context_bindings, build_span->attributes.end());
    EXPECT_EQ(std::get<std::int64_t>(context_bindings->value), 1);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& log) {
        return log.component == "class_recovery" &&
               log.message == "Applied explicit asynchronous callback environment relations";
    }));

    const std::vector<SemanticReportFunction> report_functions{
        {inputs[0], graphs[0],
         "struct fx_CallbackUser { unsigned long long id; unsigned long long payload; };\n"
         "void fx_register_callback(fx_CallbackUser *p, fx_CallbackUser *q) {\n"
         "    external_register(fx_registered_callback, p);\n"
         "    external_register(fx_registered_callback, q);\n"
         "}"},
        {inputs[1], graphs[1],
         "void fx_dispatch_external_event(unsigned int event) {\n"
         "    external_dispatch(event); // May invoke a registered callback later.\n"
         "}"},
        {inputs[2], graphs[2],
         "struct fx_CallbackUser { unsigned long long id; unsigned long long payload; };\n"
         "void fx_registered_callback(fx_CallbackUser *context, unsigned int event) {\n"
         "    if (event == 1) observe64(context->payload);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "S3_3OpaqueCallbackCallsiteUnknownBoundary",
        "An opaque registration routine receives the same callback with two different object contexts. Without an "
        "environment relation, neither registration is connected to the callback body or a later event dispatcher.",
        report_functions, default_model,
        {"Both registry calls and the event-dispatch call remain direct opaque external boundaries.",
         "The callback-local payload LOAD at +0x08 remains guarded by its event == 1 branch."},
        {"Either registration may be retained by the opaque registry, but the model does not choose which callback "
         "context can reach a future dispatch."},
        {"Registration is treated as an immediate call to the callback.",
         "The registry or dispatch routine is considered fully modeled despite unknown effects.",
         "The two object contexts are merged into one proven callback receiver."});
    verify_semantic_reports(
        *global_dfg, "S3_3OpaqueCallbackCallsiteExplicitContract",
        "A provider installs one explicit relation between the first registry call and one later event dispatch. "
        "The semantic graph records the captured context and event argument as separate hypothesis-strength edges.",
        report_functions, contracted_model,
        {"Only the first registration's captured context is related to the callback context entry.",
         "The later dispatch event is separately related to the callback event entry.",
         "The callback's +0x08 payload read remains guarded by event == 1."},
        {"The callback may read the captured payload when the explicit environment relation and local event guard "
         "both hold."},
        {"The callback relation is upgraded to a proven synchronous call.",
         "The second registration's context is bound by the first registration's contract.",
         "An explicit callback relation closes other opaque registry, dispatch, or memory effects."});
}

} // namespace recode::services::class_recovery::opaque_callback_tests
