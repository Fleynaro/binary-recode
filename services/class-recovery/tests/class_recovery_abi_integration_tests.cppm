// Module purpose: This module verifies that Program Semantic Model call bindings honor exact machine ABI ports.
// It combines partial-register effects, an explicitly modeled vector-register argument convention, Win64 stack
// argument coordinates, hidden structure-result storage, and an unassigned-register negative control.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.abi_integration_tests;

import std;
import recode.core.abi_calling_convention;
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
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::abi_integration_tests {

namespace telemetry = recode::observability::telemetry;

using namespace recode::core::contracts;
using recode::core::AbiCallingConventionProfile;
using recode::core::AbiRegisterSlot;
using recode::core::AbiValueClass;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::FlowInfo;
using recode::core::FlowKind;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Creates a direct call instruction whose machine flow and Low P-code target agree exactly.
/// @param function_name Caller identity used to derive the instruction key.
/// @param instruction_address Address of the call instruction in the caller body.
/// @param target_address Exact callee entry encoded by the direct call operand.
/// @return One-instruction snapshot with a direct-call flow edge and canonical CALL operation.
[[nodiscard]] recode::core::Instruction direct_call_instruction(
    std::string_view function_name, std::uint64_t instruction_address, std::uint64_t target_address) {
    FlowInfo flow{FlowKind::call, Address{AddressSpaceId{"ram"}, target_address}, std::nullopt, true, false};
    return one_operation_instruction(function_name, "ram", instruction_address,
                                     operation(PcodeOpcode::call, std::nullopt,
                                               {storage("const", target_address, 8U)}),
                                     std::move(flow));
}

/// Creates established Win64 stack effects while retaining the profile's preserved-register set.
/// @param profile Exact machine convention whose stack and callee-preserved ranges apply to this body.
/// @param profile_id Stable fixture identity differentiating caller and callee frame facts.
/// @return Machine effect profile with entry RSP, return-address width, and established preservation rules.
[[nodiscard]] GlobalDfgMachineEffectProfile win64_effects(
    const AbiCallingConventionProfile& profile, std::string profile_id) {
    GlobalDfgMachineEffectProfile effects;
    effects.id = std::move(profile_id);
    effects.stack_pointer = storage("register", 0x20U, 8U);
    effects.return_address_size = 8U;
    effects.preserved_storage = profile.callee_preserved_registers;
    effects.convention_is_established = true;
    return effects;
}

/// Finds a direct call by its exact callee entry in one immutable local graph.
/// @param graph Caller graph containing the direct call boundary.
/// @param target_entry Callee entry address that must match the boundary target.
/// @return Matching boundary or the graph's end iterator when no such call exists.
[[nodiscard]] auto find_direct_call(
    const GlobalDfgLocalGraph& graph, std::uint64_t target_entry) {
    return std::ranges::find_if(graph.call_boundaries, [&](const GlobalDfgCallBoundary& call) {
        return call.direct_target == target_entry;
    });
}

/// Finds a function-local SSA output by its complete physical register or temporary storage.
/// @param graph Immutable function graph containing the output.
/// @param exact_storage Full byte range that identifies the output value.
/// @return Matching value iterator or the graph's end iterator when no output has that storage.
[[nodiscard]] auto find_value_by_storage(
    const GlobalDfgLocalGraph& graph, const StorageLocation& exact_storage) {
    return std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
        return value.storage == std::optional<StorageLocation>{exact_storage} && value.defining_operation.has_value();
    });
}

/// Finds one exact field observation in a named function's semantic-model view.
/// @param model Immutable model containing function, occurrence, and field indexes.
/// @param function_key Function identity that owns the observed memory operation.
/// @param operation_id Global-DFG operation identity of the LOAD or STORE.
/// @param offset Expected signed byte offset from the recovered owner view.
/// @param width Exact physical access width in bytes.
/// @return Matching field row or the model's end iterator when the operation has no such field.
[[nodiscard]] auto find_field_access(
    const ProgramSemanticModel& model, const recode::core::FunctionKey& function_key,
    GlobalDfgId operation_id, std::int64_t offset, std::uint32_t width) {
    const auto function = std::ranges::find(model.functions, function_key, &SemanticFunctionManifest::function);
    if (function == model.functions.end())
        return model.fields.end();
    const auto function_index = static_cast<std::uint32_t>(std::distance(model.functions.begin(), function));
    const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
        return candidate.function_index == function_index && candidate.kind == SemanticNodeKind::operation &&
               candidate.local_id == operation_id;
    });
    if (occurrence == model.occurrences.end())
        return model.fields.end();
    const auto occurrence_index = static_cast<std::uint32_t>(
        std::distance(model.occurrences.begin(), occurrence));
    return std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == occurrence_index && field.byte_offset == offset &&
               field.access_width_bytes == width;
    });
}

/// Builds a callee that changes one register slice and demands a later full RAX read.
/// @param name Stable function identity used by the Global DFG registry and report.
/// @param entry Unique code address that scopes the callee's operation and temporary identities.
/// @param written_slice Exact AL or EAX storage changed by the Low P-code COPY.
/// @param write_value Constant bits written to the narrow register slice.
/// @param write_rule Optional processor rule describing preservation or zero-extension of other RAX bits.
/// @return Machine-only callee whose RAX state is observed after the narrow write and before RETURN.
[[nodiscard]] GlobalDfgFunctionInput partial_register_callee(
    std::string name, std::uint64_t entry, StorageLocation written_slice, std::uint64_t write_value,
    std::optional<GlobalDfgRegisterWriteRule> write_rule) {
    const auto full_rax = storage("register", 0x00U, 8U);
    const auto observed_rax = storage("unique", entry + 0x100U, 8U);
    GlobalDfgMachineEffectProfile effects;
    effects.id = name + ".register-write-effects.v1";
    effects.convention_is_established = true;
    if (write_rule)
        effects.register_write_rules.push_back(*write_rule);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::copy, written_slice, {storage("const", write_value, written_slice.size)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::copy, observed_rax, {full_rax})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    }, std::move(effects));
}

/// Verifies partial AL preservation, explicit EAX zero-extension, unsupported high-byte state, and truncation.
/// The caller's seeded RAX value provides visible provenance for preserved bytes, while a narrowed SUBPIECE
/// pointer is required to become an opaque object root rather than an exact field path from the original pointer.
TEST(ClassRecoveryAbiIntegration, PartialEaxWritesAndTruncatedAddressesRemainQualified) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0xA51000U;
    constexpr std::uint64_t al_callee_entry = 0xA51100U;
    constexpr std::uint64_t eax_callee_entry = 0xA51200U;
    constexpr std::uint64_t unspecified_eax_entry = 0xA51300U;
    constexpr std::uint64_t truncated_reader_entry = 0xA51400U;
    const StorageLocation rax{"register", 0x00U, 8U};
    const StorageLocation al{"register", 0x00U, 1U};
    const StorageLocation eax{"register", 0x00U, 4U};

    auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    const auto al_callee = partial_register_callee(
        "s1_14_al_preserving_callee", al_callee_entry, al, 0xaaU,
        GlobalDfgRegisterWriteRule{al, rax, GlobalDfgRegisterWriteMode::preserve_unwritten_bits});
    const auto eax_callee = partial_register_callee(
        "s1_14_eax_zero_extend_callee", eax_callee_entry, eax, 0xa1b2c3d4U,
        GlobalDfgRegisterWriteRule{eax, rax, GlobalDfgRegisterWriteMode::zero_extend_high_bits});
    const auto unspecified_eax_callee = partial_register_callee(
        "s1_14_eax_without_write_rule", unspecified_eax_entry, eax, 0xa1b2c3d4U, std::nullopt);

    const std::string caller_name{"s1_14_partial_register_caller"};
    constexpr std::uint64_t recognizable_seed{0x1122334455667788ULL};
    const auto saved_al = storage("unique", caller_entry + 0x100U, 8U);
    const auto saved_eax = storage("unique", caller_entry + 0x108U, 8U);
    const auto saved_unknown = storage("unique", caller_entry + 0x110U, 8U);
    auto caller = function_input(caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::copy, rax, {storage("const", recognizable_seed, 8U)})),
        direct_call_instruction(caller_name, caller_entry + 1U, al_callee_entry),
        one_operation_instruction(caller_name, "ram", caller_entry + 2U, operation(PcodeOpcode::copy, saved_al, {rax})),
        one_operation_instruction(caller_name, "ram", caller_entry + 3U,
            operation(PcodeOpcode::copy, rax, {storage("const", recognizable_seed, 8U)})),
        direct_call_instruction(caller_name, caller_entry + 4U, eax_callee_entry),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::copy, saved_eax, {rax})),
        one_operation_instruction(caller_name, "ram", caller_entry + 6U,
            operation(PcodeOpcode::copy, rax, {storage("const", recognizable_seed, 8U)})),
        direct_call_instruction(caller_name, caller_entry + 7U, unspecified_eax_entry),
        one_operation_instruction(caller_name, "ram", caller_entry + 8U,
            operation(PcodeOpcode::copy, saved_unknown, {rax})),
        one_operation_instruction(caller_name, "ram", caller_entry + 9U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    caller.calling_convention_profile = profile;

    const std::string truncated_name{"s1_14_truncated_pointer_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto precise_address = storage("unique", truncated_reader_entry + 0x100U, 8U);
    const auto precise_value = storage("unique", truncated_reader_entry + 0x108U, 4U);
    const auto low_pointer = storage("unique", truncated_reader_entry + 0x110U, 4U);
    const auto widened_low_pointer = storage("unique", truncated_reader_entry + 0x118U, 8U);
    const auto truncated_address = storage("unique", truncated_reader_entry + 0x120U, 8U);
    const auto truncated_value = storage("unique", truncated_reader_entry + 0x128U, 4U);
    auto truncated_reader = function_input(truncated_name, "ram", truncated_reader_entry, {
        instruction(truncated_name, Address{AddressSpaceId{"ram"}, truncated_reader_entry}, {
            operation(PcodeOpcode::int_add, precise_address, {receiver, storage("const", 0x18U, 8U)}),
            operation(PcodeOpcode::load, precise_value,
                      {storage("const", 1U, 8U), precise_address}, memory_space("ram")),
            operation(PcodeOpcode::subpiece, low_pointer,
                      {receiver, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::int_zext, widened_low_pointer, {low_pointer}),
            operation(PcodeOpcode::int_add, truncated_address,
                      {widened_low_pointer, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, truncated_value,
                      {storage("const", 1U, 8U), truncated_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    truncated_reader.calling_convention_profile = profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto al_graph_result = global_dfg->build_function(al_callee);
    ASSERT_TRUE(al_graph_result) << al_graph_result.error().message;
    const auto eax_graph_result = global_dfg->build_function(eax_callee);
    ASSERT_TRUE(eax_graph_result) << eax_graph_result.error().message;
    const auto unspecified_graph_result = global_dfg->build_function(unspecified_eax_callee);
    ASSERT_TRUE(unspecified_graph_result) << unspecified_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto truncated_graph_result = global_dfg->build_function(truncated_reader);
    ASSERT_TRUE(truncated_graph_result) << truncated_graph_result.error().message;
    const auto al_graph = *al_graph_result;
    const auto eax_graph = *eax_graph_result;
    const auto unspecified_graph = *unspecified_graph_result;
    const auto caller_graph = *caller_graph_result;
    const auto truncated_graph = *truncated_graph_result;

    const auto al_call = find_direct_call(*caller_graph, al_callee_entry);
    const auto eax_call = find_direct_call(*caller_graph, eax_callee_entry);
    const auto unspecified_call = find_direct_call(*caller_graph, unspecified_eax_entry);
    ASSERT_NE(al_call, caller_graph->call_boundaries.end());
    ASSERT_NE(eax_call, caller_graph->call_boundaries.end());
    ASSERT_NE(unspecified_call, caller_graph->call_boundaries.end());
    GlobalDfgQueryPolicy query_policy;
    query_policy.expected_graph_version = caller_graph->graph_version;
    const auto al_result = global_dfg->resolve_call_output(
        al_call->id, GlobalDfgLocation{rax, false, {}}, query_policy);
    const auto eax_result = global_dfg->resolve_call_output(
        eax_call->id, GlobalDfgLocation{rax, false, {}}, query_policy);
    const auto unspecified_result = global_dfg->resolve_call_output(
        unspecified_call->id, GlobalDfgLocation{rax, false, {}}, query_policy);
    ASSERT_TRUE(al_result) << al_result.error().message;
    ASSERT_TRUE(eax_result) << eax_result.error().message;
    ASSERT_TRUE(unspecified_result) << unspecified_result.error().message;
    ASSERT_FALSE(al_result->has_unresolved_remainder) << al_result->incomplete_reason;
    ASSERT_FALSE(eax_result->has_unresolved_remainder) << eax_result->incomplete_reason;
    ASSERT_EQ(al_result->alternatives.size(), 1U);
    ASSERT_EQ(eax_result->alternatives.size(), 1U);
    ASSERT_TRUE(al_result->alternatives.front().value.value_id);
    ASSERT_TRUE(eax_result->alternatives.front().value.value_id);
    const auto al_composition = std::ranges::find(
        al_graph->values, *al_result->alternatives.front().value.value_id, &GlobalDfgValue::id);
    const auto eax_composition = std::ranges::find(
        eax_graph->values, *eax_result->alternatives.front().value.value_id, &GlobalDfgValue::id);
    ASSERT_NE(al_composition, al_graph->values.end());
    ASSERT_NE(eax_composition, eax_graph->values.end());
    ASSERT_EQ(al_composition->kind, GlobalDfgValueKind::register_composition);
    ASSERT_EQ(eax_composition->kind, GlobalDfgValueKind::register_composition);
    ASSERT_TRUE(al_composition->register_composition);
    ASSERT_TRUE(eax_composition->register_composition);
    EXPECT_EQ(al_composition->register_composition->mode,
              GlobalDfgRegisterWriteMode::preserve_unwritten_bits);
    EXPECT_EQ(al_composition->register_composition->written_storage, al);
    EXPECT_EQ(eax_composition->register_composition->mode,
              GlobalDfgRegisterWriteMode::zero_extend_high_bits);
    EXPECT_EQ(eax_composition->register_composition->written_storage, eax);
    EXPECT_TRUE(unspecified_result->has_unresolved_remainder ||
                std::ranges::any_of(unspecified_result->alternatives, [](const auto& alternative) {
                    return alternative.value.kind == GlobalDfgValueKind::unknown;
                })) << "The four-byte EAX result cannot reuse a caller's unrelated high RAX bytes without a rule.";
    const auto stale_seed = std::ranges::find_if(caller_graph->operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.instruction_address.offset == caller_entry + 6U &&
               candidate.low_pcode.output == std::optional<StorageLocation>{rax};
    });
    ASSERT_NE(stale_seed, caller_graph->operations.end());
    ASSERT_TRUE(stale_seed->output);
    EXPECT_FALSE(std::ranges::any_of(unspecified_result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<recode::core::FunctionKey>{caller.function.key} &&
               alternative.value.value_id == stale_seed->output;
    })) << "The caller's old full-width RAX value must not survive an unsupported EAX write.";

    const auto precise_load = std::ranges::find_if(truncated_graph->operations, [&](const GlobalDfgOperation& op) {
        return op.low_pcode.opcode == PcodeOpcode::load && op.low_pcode.output == precise_value;
    });
    const auto truncated_load = std::ranges::find_if(truncated_graph->operations, [&](const GlobalDfgOperation& op) {
        return op.low_pcode.opcode == PcodeOpcode::load && op.low_pcode.output == truncated_value;
    });
    ASSERT_NE(precise_load, truncated_graph->operations.end());
    ASSERT_NE(truncated_load, truncated_graph->operations.end());
    const auto model_result = class_recovery->build(*global_dfg, "s1_14_partial_and_truncated_checked_v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    // LOAD and partial-register rows exercise memory-space interning and exact P-code/SSA output elision. The
    // descriptor can be omitted only after the graph confirms that its output range is represented exactly.
    const auto graph_handoff = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.compact_graph_handoff";
    });
    ASSERT_NE(graph_handoff, spans.spans().end());
    const auto elided_output_rows = std::ranges::find(
        graph_handoff->attributes, "class_recovery.graph_handoff.pcode_output_storage_rows_elided",
        &telemetry::Field::key);
    ASSERT_NE(elided_output_rows, graph_handoff->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(elided_output_rows->value));
    const std::array source_graphs{al_graph, eax_graph, unspecified_graph, caller_graph, truncated_graph};
    std::uint64_t source_pcode_output_count{};
    for (const auto& graph : source_graphs)
        for (const auto& operation : graph->operations)
            source_pcode_output_count += static_cast<std::uint64_t>(operation.low_pcode.output.has_value());
    EXPECT_EQ(static_cast<std::uint64_t>(std::get<std::int64_t>(elided_output_rows->value)),
              source_pcode_output_count)
        << "The fixture's P-code output ranges must be preserved by the exact SSA rows before projection elision.";
    const auto precise_observation = find_field_access(model, truncated_reader.function.key,
                                                       precise_load->id, 0x18, 4U);
    const auto truncated_observation = find_field_access(model, truncated_reader.function.key,
                                                         truncated_load->id, 0x10, 4U);
    ASSERT_NE(precise_observation, model.fields.end());
    ASSERT_NE(truncated_observation, model.fields.end());
    EXPECT_NE(precise_observation->owner_group, truncated_observation->owner_group)
        << "Zero-extending a truncated pointer slice does not prove identity with the original object.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "opaque_address_root" &&
               frontier.occurrence && *frontier.occurrence < model.occurrences.size() &&
               model.occurrences[*frontier.occurrence].local_id == truncated_load->id;
    })) << "The narrowed address remains a distinct opaque view with an explicit unresolved parent frontier.";
    ASSERT_EQ(model.functions.size(), 5U);

    const auto operation_output = [&](const GlobalDfgLocalGraph& graph, const StorageLocation& exact_storage) {
        const auto value = find_value_by_storage(graph, exact_storage);
        return value == graph.values.end() ? std::optional<GlobalDfgId>{} : std::optional<GlobalDfgId>{value->id};
    };
    const auto low_pointer_value = operation_output(*truncated_graph, low_pointer);
    ASSERT_TRUE(low_pointer_value);
    const auto al_effect = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == al_call->id && value.storage == rax;
    });
    const auto eax_effect = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == eax_call->id && value.storage == rax;
    });
    const auto unknown_effect = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == unspecified_call->id &&
               value.storage == rax;
    });
    ASSERT_NE(al_effect, caller_graph->values.end());
    ASSERT_NE(eax_effect, caller_graph->values.end());
    ASSERT_NE(unknown_effect, caller_graph->values.end());
    std::vector<SemanticReportFunction> report_functions{
        {caller, caller_graph,
         "void s1_14_partial_register_caller(void) {\n"
         "    RAX = 0x1122334455667788; s1_14_al_preserving_callee();\n"
         "    RAX = 0x1122334455667788; s1_14_eax_zero_extend_callee();\n"
         "    RAX = 0x1122334455667788; s1_14_eax_without_write_rule();\n"
         "}"},
        {al_callee, al_graph,
         "uint64_t s1_14_al_preserving_callee(void) {\n"
         "    // Low P-code writes AL; the explicit machine effect preserves RAX bits [8,64).\n"
         "    return (old_RAX & ~0xffULL) | 0xaa;\n"
         "}"},
        {eax_callee, eax_graph,
         "uint64_t s1_14_eax_zero_extend_callee(void) {\n"
         "    // The machine profile specifies that a 32-bit EAX write clears RAX bits [32,64).\n"
         "    return (uint64_t)0xa1b2c3d4U;\n"
         "}"},
        {unspecified_eax_callee, unspecified_graph,
         "uint64_t s1_14_eax_without_write_rule(void) {\n"
         "    EAX = 0xa1b2c3d4U;\n"
         "    // Full RAX high bits stay unknown because this fixture supplies no write rule.\n"
         "    return unknown_RAX;\n"
         "}"},
        {truncated_reader, truncated_graph,
         "void s1_14_truncated_pointer_reader(Wide *p) {\n"
         "    (void)*(uint32_t *)((uintptr_t)p + 0x18);\n"
         "    uint32_t low = (uint32_t)(uintptr_t)p;\n"
         "    (void)*(uint32_t *)(uintptr_t)(low + 0x10);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "S1_14PartialEaxAndTruncatedPointerKeepMachineRanges",
        "Partial AL writes preserve high RAX bytes only under an explicit rule. An EAX write zero-extends only when "
        "the machine profile says so; without that rule the caller's old upper half is Unknown. A pointer narrowed "
        "to 32 bits and widened again stays an opaque, separate owner view.",
        report_functions, model,
        {"AL composition keeps the callee's one-byte definition and the caller's seven high bytes.",
         "The declared EAX rule produces a full RAX composition whose high 32 bits are zero-extension bits.",
         "The unmodeled EAX case retains an Unknown remainder and excludes the caller's stale full-width value.",
         "The precise +0x18 read and truncated-pointer +0x10 read belong to distinct object groups."},
        {"The narrowed address has a locally exact +0x10 field offset, but its parent-object relationship remains "
         "unresolved."},
        {"An EAX write preserves the caller's old high RAX bytes without a machine write rule.",
         "Truncating and re-extending a pointer proves identity with the original pointer."},
        {GlobalDfgValueFlowOrigin{caller.function.key, al_effect->id, caller_graph->graph_version, {{0U, 64U}}},
         GlobalDfgValueFlowOrigin{caller.function.key, eax_effect->id, caller_graph->graph_version, {{0U, 64U}}},
         GlobalDfgValueFlowOrigin{caller.function.key, unknown_effect->id, caller_graph->graph_version, {{0U, 64U}}},
         GlobalDfgValueFlowOrigin{truncated_reader.function.key, *low_pointer_value,
                                  truncated_graph->graph_version, {{0U, 32U}}}});
}

/// Verifies explicit XMM argument slots, Win64 stack argument rebasing, hidden sret separation, and profile demand.
/// The custom direct-vector profile is deliberately distinct from ordinary Microsoft x64, whose vector arguments
/// are not modeled as direct register slots by the standard profile factory.
TEST(ClassRecoveryAbiIntegration, XmmFifthStackAndHiddenSretPortsRequireExplicitProfiles) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t vector_caller_entry = 0xA52000U;
    constexpr std::uint64_t vector_callee_entry = 0xA52100U;
    constexpr std::uint64_t stack_caller_entry = 0xA52200U;
    constexpr std::uint64_t stack_callee_entry = 0xA52300U;
    constexpr std::uint64_t sret_caller_entry = 0xA52400U;
    constexpr std::uint64_t sret_callee_entry = 0xA52500U;
    constexpr std::uint64_t register_caller_entry = 0xA52600U;
    constexpr std::uint64_t register_callee_entry = 0xA52700U;
    const StorageLocation xmm0{"register", 0x100U, 16U};
    const StorageLocation xmm1{"register", 0x108U, 16U};
    const StorageLocation rcx{"register", 0x08U, 8U};
    const StorageLocation rdx{"register", 0x10U, 8U};
    const StorageLocation rsp{"register", 0x20U, 8U};

    const auto standard_profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(standard_profile_result) << standard_profile_result.error().message;
    ASSERT_TRUE(standard_profile_result->has_value());
    const auto standard_profile = **standard_profile_result;
    AbiCallingConventionProfile vector_profile = standard_profile;
    vector_profile.id = "fixture-windows-x64-explicit-xmm-vector.v1";
    vector_profile.compiler_spec_id = "fixture-windows-x64-explicit-xmm-vector";
    vector_profile.argument_register_slots.push_back(AbiRegisterSlot{0U, AbiValueClass::vector, xmm0});
    vector_profile.argument_register_slots.push_back(AbiRegisterSlot{1U, AbiValueClass::vector, xmm1});
    const auto vector_profile_valid = recode::core::validate_abi_calling_convention_profile(vector_profile);
    ASSERT_TRUE(vector_profile_valid) << vector_profile_valid.error().message;
    EXPECT_FALSE(std::ranges::any_of(standard_profile.argument_register_slots, [](const AbiRegisterSlot& slot) {
        return slot.value_class == AbiValueClass::vector;
    })) << "The standard Windows profile must not silently claim direct vector argument slots.";

    const std::string vector_callee_name{"s1_14_vector_argument_callee"};
    const auto vector_input = storage("unique", vector_callee_entry + 0x100U, 16U);
    const auto vector_float_lane = storage("unique", vector_callee_entry + 0x110U, 4U);
    const auto vector_integer_lane = storage("unique", vector_callee_entry + 0x118U, 4U);
    const auto vector_float_use = storage("unique", vector_callee_entry + 0x120U, 4U);
    const auto vector_integer_use = storage("unique", vector_callee_entry + 0x128U, 4U);
    auto vector_callee = function_input(vector_callee_name, "ram", vector_callee_entry, {
        instruction(vector_callee_name, Address{AddressSpaceId{"ram"}, vector_callee_entry}, {
            operation(PcodeOpcode::copy, vector_input, {xmm0}),
            operation(PcodeOpcode::subpiece, vector_float_lane,
                      {vector_input, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::subpiece, vector_integer_lane,
                      {vector_input, storage("const", 4U, 4U)}),
            operation(PcodeOpcode::float_mult, vector_float_use,
                      {vector_float_lane, storage("const", 0x40000000U, 4U)}),
            operation(PcodeOpcode::int_add, vector_integer_use,
                      {vector_integer_lane, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    vector_callee.calling_convention_profile = vector_profile;
    const std::string vector_caller_name{"s1_14_vector_argument_caller"};
    auto vector_caller = function_input(vector_caller_name, "ram", vector_caller_entry, {
        one_operation_instruction(vector_caller_name, "ram", vector_caller_entry,
            operation(PcodeOpcode::copy, xmm0, {xmm1})),
        direct_call_instruction(vector_caller_name, vector_caller_entry + 1U, vector_callee_entry),
        one_operation_instruction(vector_caller_name, "ram", vector_caller_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    vector_caller.calling_convention_profile = vector_profile;

    const auto stack_effects_caller = win64_effects(standard_profile, "s1_14.stack-caller-frame.v1");
    const auto stack_effects_callee = win64_effects(standard_profile, "s1_14.stack-callee-frame.v1");
    const std::string stack_callee_name{"s1_14_fifth_stack_callee"};
    const auto fifth_slot_address = storage("unique", stack_callee_entry + 0x100U, 8U);
    const auto fifth_pointer = storage("unique", stack_callee_entry + 0x108U, 8U);
    const auto fifth_field_address = storage("unique", stack_callee_entry + 0x110U, 8U);
    const auto fifth_field = storage("unique", stack_callee_entry + 0x118U, 4U);
    auto stack_callee = function_input(stack_callee_name, "ram", stack_callee_entry, {
        instruction(stack_callee_name, Address{AddressSpaceId{"ram"}, stack_callee_entry}, {
            operation(PcodeOpcode::int_add, fifth_slot_address, {rsp, storage("const", 0x28U, 8U)}),
            operation(PcodeOpcode::load, fifth_pointer,
                      {storage("const", 1U, 8U), fifth_slot_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, fifth_field_address,
                      {fifth_pointer, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, fifth_field,
                      {storage("const", 1U, 8U), fifth_field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    }, stack_effects_callee);
    stack_callee.calling_convention_profile = standard_profile;
    const std::string stack_caller_name{"s1_14_fifth_stack_caller"};
    const auto fifth_actual = storage("unique", stack_caller_entry + 0x100U, 8U);
    const auto outgoing_slot_address = storage("unique", stack_caller_entry + 0x108U, 8U);
    auto stack_caller = function_input(stack_caller_name, "ram", stack_caller_entry, {
        instruction(stack_caller_name, Address{AddressSpaceId{"ram"}, stack_caller_entry}, {
            operation(PcodeOpcode::copy, fifth_actual, {storage("const", 0xA53000U, 8U)}),
            operation(PcodeOpcode::int_add, outgoing_slot_address, {rsp, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), outgoing_slot_address, fifth_actual}, memory_space("ram")),
        }),
        direct_call_instruction(stack_caller_name, stack_caller_entry + 1U, stack_callee_entry),
        one_operation_instruction(stack_caller_name, "ram", stack_caller_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    }, stack_effects_caller);
    stack_caller.calling_convention_profile = standard_profile;

    const auto sret_effects_caller = win64_effects(standard_profile, "s1_14.sret-caller-frame.v1");
    const auto sret_effects_callee = win64_effects(standard_profile, "s1_14.sret-callee-frame.v1");
    const std::string sret_callee_name{"s1_14_hidden_sret_callee"};
    const auto sret_field_address = storage("unique", sret_callee_entry + 0x100U, 8U);
    const auto receiver_field_address = storage("unique", sret_callee_entry + 0x108U, 8U);
    const auto receiver_field_value = storage("unique", sret_callee_entry + 0x110U, 4U);
    auto sret_callee = function_input(sret_callee_name, "ram", sret_callee_entry, {
        instruction(sret_callee_name, Address{AddressSpaceId{"ram"}, sret_callee_entry}, {
            operation(PcodeOpcode::int_add, sret_field_address, {rcx, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), sret_field_address, storage("const", 0x2aU, 4U)},
                      memory_space("ram")),
            operation(PcodeOpcode::int_add, receiver_field_address, {rdx, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, receiver_field_value,
                      {storage("const", 1U, 8U), receiver_field_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {rcx}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    }, sret_effects_callee);
    sret_callee.calling_convention_profile = standard_profile;
    const std::string sret_caller_name{"s1_14_hidden_sret_and_receiver_caller"};
    const auto result_buffer = storage("unique", sret_caller_entry + 0x100U, 8U);
    const auto saved_receiver = storage("unique", sret_caller_entry + 0x108U, 8U);
    auto sret_caller = function_input(sret_caller_name, "ram", sret_caller_entry, {
        instruction(sret_caller_name, Address{AddressSpaceId{"ram"}, sret_caller_entry}, {
            operation(PcodeOpcode::int_sub, rsp, {rsp, storage("const", 0x40U, 8U)}),
            operation(PcodeOpcode::int_add, result_buffer, {rsp, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::copy, saved_receiver, {rcx}),
            operation(PcodeOpcode::copy, rdx, {saved_receiver}),
            operation(PcodeOpcode::copy, rcx, {result_buffer}),
        }),
        direct_call_instruction(sret_caller_name, sret_caller_entry + 1U, sret_callee_entry),
        instruction(sret_caller_name, Address{AddressSpaceId{"ram"}, sret_caller_entry + 2U}, {
            operation(PcodeOpcode::int_add, rsp, {rsp, storage("const", 0x40U, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    }, sret_effects_caller);
    sret_caller.calling_convention_profile = standard_profile;

    const std::string register_callee_name{"s1_14_unassigned_register_callee"};
    const auto register_field_address = storage("unique", register_callee_entry + 0x100U, 8U);
    const auto register_field = storage("unique", register_callee_entry + 0x108U, 4U);
    auto register_callee = function_input(register_callee_name, "ram", register_callee_entry, {
        instruction(register_callee_name, Address{AddressSpaceId{"ram"}, register_callee_entry}, {
            operation(PcodeOpcode::int_add, register_field_address,
                      {storage("register", 0x60U, 8U), storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, register_field,
                      {storage("const", 1U, 8U), register_field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    }, win64_effects(standard_profile, "s1_14.unassigned-register-frame.v1"));
    register_callee.calling_convention_profile = standard_profile;
    const std::string register_caller_name{"s1_14_unassigned_register_caller"};
    auto register_caller = function_input(register_caller_name, "ram", register_caller_entry, {
        one_operation_instruction(register_caller_name, "ram", register_caller_entry,
            operation(PcodeOpcode::copy, storage("register", 0x60U, 8U), {storage("const", 0xA54000U, 8U)})),
        direct_call_instruction(register_caller_name, register_caller_entry + 1U, register_callee_entry),
        one_operation_instruction(register_caller_name, "ram", register_caller_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    register_caller.calling_convention_profile = standard_profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{
        vector_caller, vector_callee, stack_caller, stack_callee,
        sret_caller, sret_callee, register_caller, register_callee};
    std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> graphs;
    graphs.reserve(inputs.size());
    for (const auto& input : inputs) {
        const auto graph = global_dfg->build_function(input);
        ASSERT_TRUE(graph) << graph.error().message;
        graphs.push_back(*graph);
    }
    const auto& vector_caller_graph = graphs[0];
    const auto& vector_callee_graph = graphs[1];
    const auto& stack_caller_graph = graphs[2];
    const auto& stack_callee_graph = graphs[3];
    const auto& sret_caller_graph = graphs[4];
    const auto& sret_callee_graph = graphs[5];
    const auto& register_caller_graph = graphs[6];
    const auto& register_callee_graph = graphs[7];

    const auto vector_call = find_direct_call(*vector_caller_graph, vector_callee_entry);
    const auto stack_call = find_direct_call(*stack_caller_graph, stack_callee_entry);
    const auto sret_call = find_direct_call(*sret_caller_graph, sret_callee_entry);
    const auto register_call = find_direct_call(*register_caller_graph, register_callee_entry);
    ASSERT_NE(vector_call, vector_caller_graph->call_boundaries.end());
    ASSERT_NE(stack_call, stack_caller_graph->call_boundaries.end());
    ASSERT_NE(sret_call, sret_caller_graph->call_boundaries.end());
    ASSERT_NE(register_call, register_caller_graph->call_boundaries.end());
    GlobalDfgQueryPolicy vector_query_policy;
    vector_query_policy.expected_graph_version = vector_caller_graph->graph_version;
    const auto vector_input_result = global_dfg->resolve_call_input(
        vector_call->id, GlobalDfgLocation{xmm0, false, {}}, vector_query_policy);
    ASSERT_TRUE(vector_input_result) << vector_input_result.error().message;
    ASSERT_FALSE(vector_input_result->has_unresolved_remainder) << vector_input_result->incomplete_reason;
    ASSERT_EQ(vector_input_result->alternatives.size(), 1U);
    EXPECT_EQ(vector_input_result->alternatives.front().value.storage,
              std::optional<StorageLocation>{xmm0})
        << "The custom vector port must bind the full caller-side XMM0 value, not only a scalar lane.";

    GlobalDfgQueryPolicy stack_query_policy;
    stack_query_policy.expected_graph_version = stack_caller_graph->graph_version;
    const auto fifth_argument_result = global_dfg->resolve_call_input(
        stack_call->id, GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}}, stack_query_policy);
    ASSERT_TRUE(fifth_argument_result) << fifth_argument_result.error().message;
    ASSERT_FALSE(fifth_argument_result->has_unresolved_remainder) << fifth_argument_result->incomplete_reason;
    ASSERT_FALSE(fifth_argument_result->alternatives.empty());
    EXPECT_TRUE(std::ranges::any_of(fifth_argument_result->alternatives, [](const auto& alternative) {
        return !alternative.provenance.empty() || !alternative.value.memory_components.empty();
    })) << "The callee-entry stack slot must retain the caller STORE route.";
    const auto outgoing_store = std::ranges::find_if(stack_caller_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return access.is_write && access.normalized_offset == 0x20;
        });
    const auto incoming_load = std::ranges::find_if(stack_callee_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x28;
        });
    ASSERT_NE(outgoing_store, stack_caller_graph->memory_accesses.end());
    ASSERT_NE(incoming_load, stack_callee_graph->memory_accesses.end());

    const auto sret_actual = global_dfg->resolve_call_input(
        sret_call->id, GlobalDfgLocation{rcx, false, {}}, GlobalDfgQueryPolicy{});
    const auto receiver_actual = global_dfg->resolve_call_input(
        sret_call->id, GlobalDfgLocation{rdx, false, {}}, GlobalDfgQueryPolicy{});
    ASSERT_TRUE(sret_actual) << sret_actual.error().message;
    ASSERT_TRUE(receiver_actual) << receiver_actual.error().message;
    ASSERT_FALSE(sret_actual->has_unresolved_remainder) << sret_actual->incomplete_reason;
    ASSERT_FALSE(receiver_actual->has_unresolved_remainder) << receiver_actual->incomplete_reason;
    ASSERT_EQ(sret_actual->alternatives.size(), 1U);
    ASSERT_EQ(receiver_actual->alternatives.size(), 1U);
    ASSERT_TRUE(sret_actual->alternatives.front().value.value_id);
    ASSERT_TRUE(receiver_actual->alternatives.front().value.value_id);
    EXPECT_NE(sret_actual->alternatives.front().value.value_id,
              receiver_actual->alternatives.front().value.value_id)
        << "RCX's hidden result buffer and RDX's explicit receiver are distinct machine values.";

    const auto model_result = class_recovery->build(*global_dfg, "s1_14_explicit_abi_ports_v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_EQ(model.functions.size(), inputs.size());
    const auto find_function_index = [&](const recode::core::FunctionKey& key) -> std::optional<std::uint32_t> {
        const auto found = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        if (found == model.functions.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::distance(model.functions.begin(), found));
    };
    const auto vector_callee_index = find_function_index(vector_callee.function.key);
    const auto vector_caller_index = find_function_index(vector_caller.function.key);
    ASSERT_TRUE(vector_callee_index);
    ASSERT_TRUE(vector_caller_index);
    const auto vector_formal_value = std::ranges::find_if(vector_callee_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == xmm0;
    });
    ASSERT_NE(vector_formal_value, vector_callee_graph->values.end());
    const auto vector_formal = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == *vector_callee_index && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == vector_formal_value->id;
    });
    ASSERT_NE(vector_formal, model.occurrences.end());
    const auto vector_call_copy = std::ranges::find_if(vector_caller_graph->operations,
        [&](const GlobalDfgOperation& operation_value) {
            return operation_value.low_pcode.opcode == PcodeOpcode::copy &&
                   operation_value.low_pcode.output == std::optional<StorageLocation>{xmm0};
        });
    ASSERT_NE(vector_call_copy, vector_caller_graph->operations.end());
    ASSERT_TRUE(vector_call_copy->output);
    const auto vector_actual_occurrence = std::ranges::find_if(model.occurrences,
        [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == *vector_caller_index &&
                   occurrence.kind == SemanticNodeKind::value && occurrence.local_id == *vector_call_copy->output;
        });
    ASSERT_NE(vector_actual_occurrence, model.occurrences.end());
    const auto vector_formal_index = static_cast<std::uint32_t>(
        std::distance(model.occurrences.begin(), vector_formal));
    const auto vector_actual_index = static_cast<std::uint32_t>(
        std::distance(model.occurrences.begin(), vector_actual_occurrence));
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.source_occurrence == vector_actual_index &&
               relation.destination_occurrence == vector_formal_index && relation.source_bits &&
               relation.destination_bits && relation.source_bits->end_bit == 128U &&
               relation.destination_bits->end_bit == 128U;
    })) << "The explicit vector profile must create an exact whole-register argument relation.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.kind == SemanticTypeKind::vector_value && evidence.bit_width == 128U &&
               evidence.subject_occurrence == vector_actual_index && evidence.provenance_occurrence &&
               evidence.provenance_occurrence < model.occurrences.size() &&
               model.occurrences[evidence.provenance_occurrence].function_index == *vector_caller_index;
    })) << "An explicit direct vector-class ABI port supplies vector-value evidence at its actual.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.kind == SemanticTypeKind::vector_value && evidence.bit_width == 128U &&
               evidence.subject_occurrence == vector_formal_index;
    })) << "The same exact evidence is visible at the callee's demanded vector input.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.build")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.vector_argument_binding_count" &&
                   std::holds_alternative<std::int64_t>(field.value) &&
                   std::get<std::int64_t>(field.value) == 1;
        });
    })) << "The model-build span must count exact vector argument bindings.";

    const auto sret_store = std::ranges::find_if(sret_callee_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) { return access.is_write && access.normalized_offset == 0x08; });
    const auto receiver_load = std::ranges::find_if(sret_callee_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) { return !access.is_write && access.normalized_offset == 0x20; });
    ASSERT_NE(sret_store, sret_callee_graph->memory_accesses.end());
    ASSERT_NE(receiver_load, sret_callee_graph->memory_accesses.end());
    const auto sret_field = find_field_access(model, sret_callee.function.key, sret_store->operation, 0x08, 4U);
    const auto receiver_field = find_field_access(model, sret_callee.function.key, receiver_load->operation, 0x20, 4U);
    ASSERT_NE(sret_field, model.fields.end());
    ASSERT_NE(receiver_field, model.fields.end());
    EXPECT_NE(sret_field->owner_group, receiver_field->owner_group)
        << "The hidden result-buffer object must not be merged with the explicit receiver object.";

    const auto unassigned_index = find_function_index(register_callee.function.key);
    ASSERT_TRUE(unassigned_index);
    const auto unassigned_entry = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == *unassigned_index && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == std::ranges::find_if(register_callee_graph->values,
                   [](const GlobalDfgValue& value) {
                       return value.kind == GlobalDfgValueKind::local_entry &&
                              value.storage == std::optional<StorageLocation>{storage("register", 0x60U, 8U)};
                   })->id;
    });
    ASSERT_NE(unassigned_entry, model.occurrences.end());
    const auto unassigned_entry_index = static_cast<std::uint32_t>(
        std::distance(model.occurrences.begin(), unassigned_entry));
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.destination_occurrence == unassigned_entry_index;
    })) << "R12 is preserved machine state, not a formal argument under this profile.";

    const auto vector_entry_value = std::ranges::find_if(vector_callee_graph->values,
        [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry &&
                   value.storage == std::optional<StorageLocation>{storage("register", 0x100U, 16U)};
        });
    ASSERT_NE(vector_entry_value, vector_callee_graph->values.end());
    const auto fifth_pointer_value = find_value_by_storage(*stack_callee_graph, fifth_pointer);
    ASSERT_NE(fifth_pointer_value, stack_callee_graph->values.end());
    const auto unassigned_register_value = std::ranges::find_if(register_callee_graph->values,
        [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry &&
                   value.storage == std::optional<StorageLocation>{storage("register", 0x60U, 8U)};
        });
    ASSERT_NE(unassigned_register_value, register_callee_graph->values.end());
    const auto float_lane_value = find_value_by_storage(*vector_callee_graph, vector_float_lane);
    const auto integer_lane_value = find_value_by_storage(*vector_callee_graph, vector_integer_lane);
    ASSERT_NE(float_lane_value, vector_callee_graph->values.end());
    ASSERT_NE(integer_lane_value, vector_callee_graph->values.end());
    std::vector<SemanticReportFunction> report_functions{
        {vector_caller, vector_caller_graph,
         "void s1_14_vector_argument_caller(vector_bits_128 source) {\n"
         "    s1_14_vector_argument_callee(source);\n"
         "}"},
        {vector_callee, vector_callee_graph,
         "void s1_14_vector_argument_callee(vector_bits_128 input) {\n"
         "    float lane0 = bit_cast<float>(input.low32) * 2.0f;\n"
         "    unsigned int lane1 = input.bits32_63 + 1;\n"
         "    observe(lane0, lane1);\n"
         "}"},
        {stack_caller, stack_caller_graph,
         "void s1_14_fifth_stack_caller(void) {\n"
         "    Object *fifth = (Object *)0xA53000;\n"
         "    s1_14_fifth_stack_callee(1, 2, 3, 4, fifth);\n"
         "}"},
        {stack_callee, stack_callee_graph,
         "void s1_14_fifth_stack_callee(uint64_t a, uint64_t b, uint64_t c, uint64_t d, Object *fifth) {\n"
         "    observe(fifth->payload);\n"
         "}"},
        {sret_caller, sret_caller_graph,
         "Result s1_14_hidden_sret_and_receiver_caller(Owner *owner) {\n"
         "    Result result;\n"
         "    // RCX carries the hidden result buffer and RDX carries the explicit Owner receiver.\n"
         "    s1_14_hidden_sret_callee(&result, owner);\n"
         "    return result;\n"
         "}"},
        {sret_callee, sret_callee_graph,
         "Result *s1_14_hidden_sret_callee(Result *hidden_result, Owner *owner) {\n"
         "    hidden_result->payload = 0x2a;\n"
         "    observe(owner->field_0x20);\n"
         "    return hidden_result;\n"
         "}"},
        {register_caller, register_caller_graph,
         "void s1_14_unassigned_register_caller(void) {\n"
         "    // R12 is machine state here; the standard profile does not assign it as an argument port.\n"
         "    R12 = 0xA54000; s1_14_unassigned_register_callee();\n"
         "}"},
        {register_callee, register_callee_graph,
         "void s1_14_unassigned_register_callee(void) {\n"
         "    observe(*(uint32_t *)(R12 + 0x10));\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "S1_14VectorArgumentFifthStackAndHiddenSretPorts",
        "A custom, explicit machine profile carries a whole XMM0 vector argument and its scalar lanes. The standard "
        "Win64 profile separately maps caller RSP+0x20 to callee entry RSP+0x28, while RCX hidden-result storage "
        "and RDX's explicit receiver remain distinct. A use of preserved R12 does not create a formal argument.",
        report_functions, model,
        {"The declared vector-class XMM0 port carries an exact 128-bit call-argument relation and vector-use evidence.",
         "The caller outgoing STORE at entry-SP+0x20 binds to the callee fifth-argument LOAD at entry-SP+0x28.",
         "The hidden result pointer in RCX and explicit receiver in RDX remain separate exact call inputs and field owners.",
         "The standard ABI profile does not turn a demanded R12 read into a formal argument."},
        {"The XMM argument's low 32 bits are used as floating-point and bits [32,64) as integer; the full input "
         "still has vector-class ABI evidence."},
        {"Every 16-byte XMM-looking value is a vector argument without a matching direct vector-class profile slot.",
         "RCX is always `this` when a method also has a hidden result buffer.",
         "A preserved or scratch register becomes a formal parameter merely because the callee reads it."},
        {GlobalDfgValueFlowOrigin{vector_callee.function.key, vector_entry_value->id,
                                  vector_callee_graph->graph_version, {{0U, 128U}}},
         GlobalDfgValueFlowOrigin{vector_caller.function.key, *vector_call_copy->output,
                                  vector_caller_graph->graph_version, {{0U, 128U}}},
         GlobalDfgValueFlowOrigin{stack_callee.function.key, fifth_pointer_value->id,
                                  stack_callee_graph->graph_version, {{0U, 64U}}},
         GlobalDfgValueFlowOrigin{register_callee.function.key, unassigned_register_value->id,
                                  register_callee_graph->graph_version, {{0U, 64U}}}});
}

} // namespace recode::services::class_recovery::abi_integration_tests
