// Module purpose: This integration suite checks dispatch-related pointer transformations that cross function
// boundaries. Its fixtures provide only Low P-code, ABI profiles, and machine-image facts; source sketches are
// report oracles and never enter Program Semantic Model construction.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.dispatch_tests;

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
import recode.runtime.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::dispatch_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::AbiCallingConventionProfile;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::branch_flow;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Builds a machine implementation that returns its incoming complete-object pointer unchanged in RAX.
/// @param entry Function entry used to qualify its Low P-code operation and temporary identities.
/// @param profile Established Microsoft x64 register/return convention shared with its callers.
/// @return Function input whose only returned pointer value is copied from RCX.
/// @pre The supplied ABI profile declares RCX as an argument and RAX as a pointer-sized return location.
/// @post No source-level type or prototype information is embedded in the function input.
[[nodiscard]] GlobalDfgFunctionInput covariant_return_implementation(
    std::uint64_t entry, const AbiCallingConventionProfile& profile) {
    const std::string name{"covariant_derived_implementation"};
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {storage("register", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a null-preserving covariant-return thunk for a secondary base at complete-object offset +0x10.
/// @param entry Thunk entry used for its machine identity and unique temporaries.
/// @param implementation_entry Direct target that returns the unadjusted derived-object pointer in RAX.
/// @param profile Established ABI contract used to resolve both the thunk input and call return.
/// @return Low P-code with a non-null-only +0x10 adjustment and a merge before the ABI return.
/// @pre The implementation body is registered at implementation_entry and uses the same return ABI.
/// @post The zero result reaches the merge unchanged; only the non-null branch executes INT_ADD +0x10.
[[nodiscard]] GlobalDfgFunctionInput covariant_return_thunk(
    std::uint64_t entry, std::uint64_t implementation_entry,
    const AbiCallingConventionProfile& profile) {
    const std::string name{"covariant_secondary_base_return_thunk"};
    const auto non_null_block = entry + 3U;
    const auto merge_block = entry + 2U;
    const auto adjusted = storage("unique", entry + 0x100U, 8U);
    const auto non_null = storage("unique", entry + 0x108U, 1U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::call, std::nullopt, {storage("const", implementation_entry, 8U)}),
            operation(PcodeOpcode::int_not_equal, non_null,
                      {storage("register", 0U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", non_null_block, 8U), non_null}),
        }, conditional_flow("ram", non_null_block)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", merge_block, 8U)}),
            branch_flow("ram", merge_block)),
        one_operation_instruction(name, "ram", merge_block,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, non_null_block}, {
            operation(PcodeOpcode::int_add, adjusted,
                      {storage("register", 0U, 8U), storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {adjusted}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", merge_block, 8U)}),
        }, branch_flow("ram", merge_block)),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a caller that dereferences one field through the covariantly adjusted Base pointer returned in RAX.
/// @param entry Caller entry used for its Low P-code and unique temporaries.
/// @param thunk_entry Direct target whose return is conditionally rebased to the secondary-base view.
/// @param profile Established ABI contract that identifies the call input and pointer return locations.
/// @return Function input that reads the Base field at +0x08 and returns its four-byte value.
/// @pre The thunk body is registered at thunk_entry.
/// @post The read address is derived from the thunk's returned RAX value, not from the original RCX argument.
[[nodiscard]] GlobalDfgFunctionInput covariant_return_caller(
    std::uint64_t entry, std::uint64_t thunk_entry,
    const AbiCallingConventionProfile& profile) {
    const std::string name{"covariant_secondary_base_return_caller"};
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field_value = storage("unique", entry + 0x108U, 4U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::call, std::nullopt, {storage("const", thunk_entry, 8U)}),
            operation(PcodeOpcode::int_add, field_address,
                      {storage("register", 0U, 8U), storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {field_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Resolves a function-local value or operation into the dense occurrence table used by durable semantic facts.
/// @param model Immutable model containing the complete function and occurrence manifests.
/// @param function Function identity whose body revision scopes the local ID.
/// @param kind Value or operation namespace for local_id, preventing cross-kind ID collisions.
/// @param local_id Graph-local ID assigned to the selected value or operation.
/// @return Dense occurrence index when the exact function/kind/local-ID tuple is present.
[[nodiscard]] std::optional<std::uint32_t> dispatch_model_occurrence(
    const ProgramSemanticModel& model, const recode::core::FunctionKey& function,
    SemanticNodeKind kind, GlobalDfgId local_id) {
    const auto manifest = std::ranges::find_if(model.functions, [&](const auto& candidate) {
        return candidate.function == function;
    });
    if (manifest == model.functions.end())
        return std::nullopt;
    const auto function_index = static_cast<std::uint32_t>(manifest - model.functions.begin());
    const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
        return candidate.function_index == function_index && candidate.kind == kind &&
               candidate.local_id == local_id;
    });
    return occurrence == model.occurrences.end()
        ? std::nullopt
        : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
}

/// Verifies a covariant return is adjusted only on its non-null path and remains matched to the caller's field read.
/// The oracle uses two direct calls and a real zero test so an unconditional pointer addition or cross-call return
/// would violate an explicit machine-backed assertion.
TEST(ClassRecoveryDispatchIntegration, PreservesNullOnCovariantSecondaryBaseReturn) {
    recode::runtime::telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t implementation_entry = 0xd20000U;
    constexpr std::uint64_t thunk_entry = 0xd21000U;
    constexpr std::uint64_t caller_entry = 0xd22000U;
    auto implementation = covariant_return_implementation(implementation_entry, profile);
    auto thunk = covariant_return_thunk(thunk_entry, implementation_entry, profile);
    auto caller = covariant_return_caller(caller_entry, thunk_entry, profile);
    const auto implementation_graph = global_dfg->build_function(implementation);
    ASSERT_TRUE(implementation_graph) << implementation_graph.error().message;
    const auto thunk_graph = global_dfg->build_function(thunk);
    ASSERT_TRUE(thunk_graph) << thunk_graph.error().message;
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;

    const auto thunk_call = std::ranges::find_if((*thunk_graph)->call_boundaries, [&](const auto& call) {
        return call.direct_target == std::optional<std::uint64_t>{implementation_entry};
    });
    ASSERT_NE(thunk_call, (*thunk_graph)->call_boundaries.end());
    const auto caller_call = std::ranges::find_if((*caller_graph)->call_boundaries, [&](const auto& call) {
        return call.direct_target == std::optional<std::uint64_t>{thunk_entry};
    });
    ASSERT_NE(caller_call, (*caller_graph)->call_boundaries.end());

    const auto implementation_return = global_dfg->resolve_call_output(
        thunk_call->id, GlobalDfgLocation{storage("register", 0U, 8U), false, {}});
    ASSERT_TRUE(implementation_return) << implementation_return.error().message;
    EXPECT_FALSE(implementation_return->has_unresolved_remainder) << implementation_return->incomplete_reason;
    ASSERT_EQ(implementation_return->alternatives.size(), 1U);
    EXPECT_EQ(implementation_return->alternatives.front().value.function,
              std::optional<recode::core::FunctionKey>{implementation.function.key});

    const auto output_value = std::ranges::find_if((*caller_graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == caller_call->id &&
               value.storage == storage("register", 0U, 8U);
    });
    ASSERT_NE(output_value, (*caller_graph)->values.end());

    const auto thunk_return = global_dfg->resolve_call_output(
        caller_call->id, GlobalDfgLocation{storage("register", 0U, 8U), false, {}});
    ASSERT_TRUE(thunk_return) << thunk_return.error().message;
    EXPECT_FALSE(thunk_return->has_unresolved_remainder) << thunk_return->incomplete_reason;
    ASSERT_EQ(thunk_return->alternatives.size(), 2U)
        << "The caller must receive one unchanged null return and one independently guarded adjusted return.";
    const auto returned_implementation_value = std::ranges::find_if(
        thunk_return->alternatives, [&](const GlobalDfgResolutionAlternative& alternative) {
            return alternative.value.function == std::optional<recode::core::FunctionKey>{implementation.function.key};
        });
    ASSERT_NE(returned_implementation_value, thunk_return->alternatives.end());
    EXPECT_NE(returned_implementation_value->guard.find("=="), std::string::npos)
        << "The implementation's original pointer is returned only on the null branch.";
    EXPECT_EQ(returned_implementation_value->guard.find("unknown"), std::string::npos);
    const auto returned_adjusted_copy = std::ranges::find_if((*thunk_graph)->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::copy && operation.low_pcode.output &&
               operation.low_pcode.output->space == "register" && operation.low_pcode.output->offset == 0U;
    });
    ASSERT_NE(returned_adjusted_copy, (*thunk_graph)->operations.end());
    ASSERT_TRUE(returned_adjusted_copy->output);
    const auto adjusted_return_value = std::ranges::find_if(
        thunk_return->alternatives, [&](const GlobalDfgResolutionAlternative& alternative) {
            return alternative.value.function == std::optional<recode::core::FunctionKey>{thunk.function.key} &&
                   alternative.value.value_id == returned_adjusted_copy->output;
        });
    ASSERT_NE(adjusted_return_value, thunk_return->alternatives.end());
    EXPECT_NE(adjusted_return_value->guard.find("!="), std::string::npos)
        << "The adjusted pointer must remain confined to the non-null branch.";
    EXPECT_EQ(adjusted_return_value->guard.find("unknown"), std::string::npos);

    const auto load = std::ranges::find_if((*caller_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.size_bytes == 4U && access.normalized_offset == 0x08;
    });
    ASSERT_NE(load, (*caller_graph)->memory_accesses.end());

    const auto model_result = service->build(*global_dfg, "covariant-null-preserving-return-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto adjustment = std::ranges::find_if((*thunk_graph)->operations, [](const auto& op) {
        return op.low_pcode.opcode == PcodeOpcode::int_add && op.low_pcode.output &&
               op.low_pcode.output->space == "unique" && op.low_pcode.output->offset == thunk_entry + 0x100U;
    });
    ASSERT_NE(adjustment, (*thunk_graph)->operations.end());
    const auto local_guard = global_dfg->get_local_guard(
        thunk.function.key, adjustment->id, (*thunk_graph)->graph_version);
    ASSERT_TRUE(local_guard) << local_guard.error().message;
    ASSERT_TRUE(local_guard->typed_alternatives);
    ASSERT_TRUE(local_guard->typed_alternatives_complete);
    ASSERT_EQ(local_guard->typed_alternatives->size(), 1U);
    ASSERT_EQ(local_guard->typed_alternatives->front().atoms.size(), 1U);
    EXPECT_EQ(local_guard->typed_alternatives->front().atoms.front().predicate.predicate,
              GlobalDfgPredicateOperator::not_equal)
        << "The adjustment must retain the branch condition that the implementation result differs from null.";

    const auto source_value = std::ranges::find_if((*thunk_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == thunk_call->id &&
               value.storage == storage("register", 0U, 8U);
    });
    const auto adjusted_value = std::ranges::find_if((*thunk_graph)->values, [&](const auto& value) {
        return value.defining_operation == adjustment->id;
    });
    ASSERT_NE(source_value, (*thunk_graph)->values.end());
    ASSERT_NE(adjusted_value, (*thunk_graph)->values.end());
    const auto source_occurrence = dispatch_model_occurrence(
        model, thunk.function.key, SemanticNodeKind::value, source_value->id);
    const auto adjusted_occurrence = dispatch_model_occurrence(
        model, thunk.function.key, SemanticNodeKind::value, adjusted_value->id);
    ASSERT_TRUE(source_occurrence);
    ASSERT_TRUE(adjusted_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::subobject &&
               relation.source_occurrence == *source_occurrence &&
               relation.destination_occurrence == *adjusted_occurrence &&
               relation.byte_displacement == 0x10 && relation.guard.find("!=") != std::string::npos;
    })) << "The +0x10 view must be conditional on the typed non-null path.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *source_occurrence &&
               relation.destination_occurrence == *adjusted_occurrence;
    })) << "A computed covariant pointer adjustment is not bit identity.";

    const auto load_occurrence = dispatch_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, load->operation);
    ASSERT_TRUE(load_occurrence);
    const auto field_observation = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& evidence) {
        return evidence.operation_occurrence == *load_occurrence;
    });
    ASSERT_NE(field_observation, model.fields.end());
    constexpr std::int64_t expected_base_field_offset = 8;
    constexpr std::uint32_t expected_field_width = 4U;
    EXPECT_EQ(field_observation->byte_offset, expected_base_field_offset)
        << "The caller's read is relative to the returned Base subobject, whose own field begins at +0x08.";
    EXPECT_EQ(field_observation->access_width_bytes, expected_field_width);

    const std::vector<SemanticReportFunction> report_functions{
        {implementation, *implementation_graph,
         "struct fx_Derived { unsigned long long primary; unsigned long long prefix; unsigned long long base_id; };\n"
         "fx_Derived *derived_factory(fx_Derived *complete) { return complete; }"},
        {thunk, *thunk_graph,
         "struct fx_Base { unsigned long long reserved; unsigned int id; };\n"
         "struct fx_Derived { unsigned long long primary; unsigned long long prefix; fx_Base base; };\n"
         "fx_Base *covariant_thunk(fx_Derived *complete) {\n"
         "    fx_Derived *result = derived_factory(complete);\n"
         "    return result != nullptr ? (fx_Base *)((char *)result + 0x10) : nullptr;\n"
         "}"},
        {caller, *caller_graph,
         "unsigned int read_covariant_id(fx_Derived *complete) {\n"
         "    fx_Base *base = covariant_thunk(complete);\n"
         "    return base->id;\n"
         "}"},
    };
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{{
        caller.function.key, output_value->id, false, (*caller_graph)->graph_version}};
    verify_semantic_reports(
        *global_dfg, "CovariantPointerReturnPreservesNullBeforeSecondaryBaseAdjustment",
        "A covariant-return thunk converts a derived pointer to a secondary-base view. The raw Low P-code tests "
        "the pointer for zero, adjusts only the non-null path by +0x10, merges both paths, and lets the caller read "
        "the base field at +0x08.",
        report_functions, model,
        {"The thunk's implementation return is matched to its own callsite and the caller's field read is based on "
         "the thunk's returned RAX value.",
         "The caller's return query retains two guarded alternatives: the unchanged implementation result for null "
         "and the +0x10 COPY result only for the non-null arm.",
         "The secondary-base view carries a +0x10 byte displacement under a typed non-null guard."},
        {"A may-strength view can remain when interprocedural target coverage is open."},
        {"The null alternative is not adjusted by +0x10.",
         "The computed return pointer is not ExactBits with the derived pointer.",
         "The caller's Base-relative +0x08 access is not rebased as a complete-object +0x18 declaration."},
        {}, traversal_origins);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build";
    }));
}

} // namespace recode::services::class_recovery::dispatch_tests
