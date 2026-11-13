// Module purpose: This suite pressures Global DFG at common interprocedural boundaries found in optimized binaries.
// Each fixture is built only from Low P-code and decoded flow facts, checks query semantics and traversal, and emits
// a reviewed Markdown report so call-site, memory, register, frame, tail-transfer, and loop behavior stays auditable.
module;

#include <gtest/gtest.h>

export module global_dfg.boundary_integration_tests;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.contracts.global_dfg;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.global_dfg;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::global_dfg::tests {

using namespace recode::core;
using namespace recode::core::contracts;
namespace report = recode::services::global_dfg::report;
namespace telemetry = recode::observability::telemetry;

/// Creates a decoded direct-call instruction whose flow fact and actual Low P-code target agree.
/// @param function_name Stable fixture function identity used by the core instruction snapshot.
/// @param code_address Address of this call instruction in the caller.
/// @param target_entry Direct callee entry encoded by the call operand and decoded flow.
/// @return One-instruction snapshot preserving the call's real target operand.
[[nodiscard]] Instruction call_instruction(std::string_view function_name, std::uint64_t code_address,
                                           std::uint64_t target_entry) {
    FlowInfo flow;
    flow.kind = FlowKind::call;
    flow.target = Address{AddressSpaceId{"ram"}, target_entry};
    flow.has_fallthrough = true;
    return one_operation_instruction(function_name, "ram", code_address,
                                     operation(PcodeOpcode::call, std::nullopt,
                                               {storage("const", target_entry)}), flow);
}

/// Creates a terminal return instruction without inventing a register result operand.
/// @param function_name Stable fixture function identity used by the core instruction snapshot.
/// @param code_address Address of the return instruction in its function.
/// @return One-instruction snapshot containing a raw Low P-code RETURN.
[[nodiscard]] Instruction return_instruction(std::string_view function_name, std::uint64_t code_address) {
    return one_operation_instruction(function_name, "ram", code_address,
                                     operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                     return_flow());
}

/// Finds the Nth direct call to one entry while retaining the call-site identity needed by contextual queries.
/// @param graph Immutable caller graph containing candidate call boundaries.
/// @param target_entry Direct target entry address to match.
/// @param ordinal Zero-based occurrence among calls to the same target in operation order.
/// @return Pointer to the selected call boundary, or null when that callsite is absent.
[[nodiscard]] const GlobalDfgCallBoundary* find_call(const GlobalDfgLocalGraph& graph,
                                                     std::uint64_t target_entry, std::size_t ordinal = 0U) {
    for (const auto& call : graph.call_boundaries) {
        if (call.direct_target != target_entry)
            continue;
        if (ordinal == 0U)
            return &call;
        --ordinal;
    }
    return nullptr;
}

/// Finds the local value written to one exact Low P-code output range.
/// @param graph Immutable local graph whose SSA values are searched.
/// @param output Exact register or unique-space storage written by the operation.
/// @return Matching SSA value, or graph.values.end() when no such output exists.
[[nodiscard]] std::vector<GlobalDfgValue>::const_iterator find_output(const GlobalDfgLocalGraph& graph,
                                                                      const StorageLocation& output) {
    return std::ranges::find_if(graph.values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == output;
    });
}

/// Follows only transparent COPY definitions to check a concrete source without requiring arithmetic folding.
/// @param graph Immutable graph that owns every referenced SSA value.
/// @param value_id Persistent local value identity to inspect.
/// @param expected Exact constant bits expected at the end of the COPY chain.
/// @param active Values already visited on this chain; cycles fail closed.
/// @return True only when the selected value is the expected constant or an unambiguous COPY of it.
[[nodiscard]] bool copy_chain_reaches_constant(const GlobalDfgLocalGraph& graph, GlobalDfgId value_id,
                                               std::uint64_t expected, std::set<GlobalDfgId>& active) {
    if (!active.insert(value_id).second)
        return false;
    const auto value = std::ranges::find(graph.values, value_id, &GlobalDfgValue::id);
    if (value == graph.values.end()) {
        active.erase(value_id);
        return false;
    }
    if (value->kind == GlobalDfgValueKind::constant) {
        const bool matches = value->constant_value == expected;
        active.erase(value_id);
        return matches;
    }
    if (value->kind != GlobalDfgValueKind::operation_output || !value->defining_operation) {
        active.erase(value_id);
        return false;
    }
    const auto operation = std::ranges::find(graph.operations, *value->defining_operation,
                                              &GlobalDfgOperation::id);
    const bool matches = operation != graph.operations.end() &&
                         operation->low_pcode.opcode == PcodeOpcode::copy && operation->inputs.size() == 1U &&
                         copy_chain_reaches_constant(graph, operation->inputs.front(), expected, active);
    active.erase(value_id);
    return matches;
}

/// Checks that a query result contains one exact value producer after transparent local copies.
/// @param result Bounded resolution result returned by the service.
/// @param graph Local owner graph used to interpret persistent result IDs.
/// @param expected Exact source constant to find.
/// @return True when an alternative is the constant or a local COPY chain to it.
[[nodiscard]] bool resolution_has_copy_constant(const GlobalDfgResolutionResult& result,
                                                const GlobalDfgLocalGraph& graph, std::uint64_t expected) {
    return std::ranges::any_of(result.alternatives, [&](const auto& alternative) {
        if (alternative.value.constant_value == expected)
            return true;
        if (alternative.value.function != graph.function || alternative.value.graph_version != graph.graph_version ||
            !alternative.value.value_id)
            return false;
        std::set<GlobalDfgId> active;
        return copy_chain_reaches_constant(graph, *alternative.value.value_id, expected, active);
    });
}

/// Checks memory-fragment sources as well as direct alternatives for one exact copy-chain constant.
/// @param result Bounded memory-content resolution result.
/// @param graph Graph that owns the STORE content values used by the result.
/// @param expected Exact source constant to find.
/// @return True when any returned byte component is supplied by that constant.
[[nodiscard]] bool memory_result_has_copy_constant(const GlobalDfgResolutionResult& result,
                                                   const GlobalDfgLocalGraph& graph, std::uint64_t expected) {
    if (resolution_has_copy_constant(result, graph, expected))
        return true;
    for (const auto& alternative : result.alternatives)
        for (const auto& component : alternative.value.memory_components) {
            if (component.source_value.function != graph.function ||
                component.source_value.graph_version != graph.graph_version)
                continue;
            std::set<GlobalDfgId> active;
            if (copy_chain_reaches_constant(graph, component.source_value.id, expected, active))
                return true;
        }
    return false;
}

/// Checks a bounded resolution for one exact constant without allowing a sibling value to satisfy the test.
/// @param result Typed query result produced by the service.
/// @param expected Exact constant expected on a feasible path.
/// @return True when one returned alternative is that constant.
[[nodiscard]] bool has_constant(const GlobalDfgResolutionResult& result, std::uint64_t expected) {
    return std::ranges::any_of(result.alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == expected;
    });
}

/// Builds the reusable setter that writes a 32-bit value through its first register argument.
/// @param entry Callee code entry address.
/// @param receiver Pointer argument storage supplied in RCX.
/// @return Low P-code function performing one pointer-relative STORE and a raw RETURN.
[[nodiscard]] GlobalDfgFunctionInput build_pointer_setter(std::uint64_t entry, StorageLocation receiver) {
    const std::string name{"boundary_pointer_setter"};
    const auto address = storage("unique", 0x100U, 8U);
    return function_input(name, "ram", entry,
                         {one_operation_instruction(name, "ram", entry,
                                                    operation(PcodeOpcode::int_add, address,
                                                              {receiver, storage("const", 0x20U, 8U)})),
                          one_operation_instruction(name, "ram", entry + 1U,
                                                    operation(PcodeOpcode::store, std::nullopt,
                                                              {storage("const", 1U), address,
                                                               storage("const", 42U, 4U)},
                                                              memory_space("ram"))),
                          return_instruction(name, entry + 2U)});
}

/// Verifies two callsites to one helper retain independent RCX inputs and call-effect provenance.
/// Both helper invocations share one local body; only their caller contexts differ.
TEST(GlobalDfgBoundaryIntegration, RepeatedCallsitesKeepArgumentsAndReturnsSeparate) {
    constexpr std::uint64_t caller_entry = 0x1a000U;
    constexpr std::uint64_t helper_entry = 0x1a100U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto first_saved = storage("unique", 0x20U, 8U);
    const auto second_saved = storage("unique", 0x28U, 8U);
    const auto sum = storage("unique", 0x30U, 8U);
    const std::string caller_name{"repeated_callsite_caller"};
    const std::string helper_name{"repeated_callsite_helper"};
    const auto caller = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x111U, 8U)})),
         call_instruction(caller_name, caller_entry + 1U, helper_entry),
         one_operation_instruction(caller_name, "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, first_saved, {rax})),
         one_operation_instruction(caller_name, "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 0x222U, 8U)})),
         call_instruction(caller_name, caller_entry + 4U, helper_entry),
         one_operation_instruction(caller_name, "ram", caller_entry + 5U,
                                   operation(PcodeOpcode::copy, second_saved, {rax})),
         one_operation_instruction(caller_name, "ram", caller_entry + 6U,
                                   operation(PcodeOpcode::int_add, sum, {first_saved, second_saved})),
         one_operation_instruction(caller_name, "ram", caller_entry + 7U, operation(PcodeOpcode::copy, rax, {sum})),
         return_instruction(caller_name, caller_entry + 8U)});
    const auto helper_result = storage("unique", 0x40U, 8U);
    const auto helper = function_input(
        helper_name, "ram", helper_entry,
        {one_operation_instruction(helper_name, "ram", helper_entry,
                                   operation(PcodeOpcode::int_add, helper_result,
                                             {rcx, storage("const", 1U, 8U)})),
         one_operation_instruction(helper_name, "ram", helper_entry + 1U,
                                   operation(PcodeOpcode::copy, rax, {helper_result})),
         return_instruction(helper_name, helper_entry + 2U)});

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto helper_graph = service.build_function(helper);
    ASSERT_TRUE(helper_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto* first_call = find_call(**caller_graph, helper_entry, 0U);
    const auto* second_call = find_call(**caller_graph, helper_entry, 1U);
    ASSERT_NE(first_call, nullptr);
    ASSERT_NE(second_call, nullptr);

    const auto first_input = service.resolve_call_input(first_call->id, GlobalDfgLocation{rcx, false, {}});
    const auto second_input = service.resolve_call_input(second_call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(first_input);
    ASSERT_TRUE(second_input);
    ASSERT_FALSE(first_input->has_unresolved_remainder) << first_input->incomplete_reason;
    ASSERT_FALSE(second_input->has_unresolved_remainder) << second_input->incomplete_reason;
    ASSERT_EQ(first_input->alternatives.size(), 1U);
    ASSERT_EQ(second_input->alternatives.size(), 1U);
    EXPECT_TRUE(resolution_has_copy_constant(*first_input, **caller_graph, 0x111U));
    EXPECT_TRUE(resolution_has_copy_constant(*second_input, **caller_graph, 0x222U));

    // High-volume clients may replace one span per callsite with an enclosing batch span and stable counters.
    const auto detailed_site_snapshot = service.get_call_site_snapshot(first_call->id);
    ASSERT_TRUE(detailed_site_snapshot);
    const auto detailed_targets = service.get_call_targets(first_call->id);
    ASSERT_TRUE(detailed_targets);
    telemetry::Span batch_span{"test.global_dfg.resolve_call_input_batch", telemetry::current_operation_id(),
                               telemetry::SpanKind::internal, "global_dfg_test"};
    GlobalDfgQueryPolicy aggregate_query_policy;
    aggregate_query_policy.aggregate_call_boundary_query_telemetry = true;
    const auto batched_site_snapshot = service.get_call_site_snapshot(first_call->id, aggregate_query_policy);
    ASSERT_TRUE(batched_site_snapshot);
    const auto batched_targets = service.get_call_targets(first_call->id, aggregate_query_policy);
    ASSERT_TRUE(batched_targets);
    EXPECT_EQ(batched_targets->functions, detailed_targets->functions);
    EXPECT_EQ(batched_targets->entries, detailed_targets->entries);
    EXPECT_EQ(batched_targets->explicit_overlay, detailed_targets->explicit_overlay);
    EXPECT_EQ(batched_targets->residual_unknown, detailed_targets->residual_unknown);
    EXPECT_EQ(batched_targets->version, detailed_targets->version);
    EXPECT_EQ(batched_targets->source_change_sequence, detailed_targets->source_change_sequence);
    const auto batched_input = service.resolve_call_input(
        first_call->id, GlobalDfgLocation{rcx, false, {}}, aggregate_query_policy);
    ASSERT_TRUE(batched_input);
    EXPECT_EQ(batched_input->alternatives.size(), first_input->alternatives.size());
    EXPECT_TRUE(resolution_has_copy_constant(*batched_input, **caller_graph, 0x111U));
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_input";
    }), 2) << "The explicit aggregate mode must not create an additional per-query span.";
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.service.get_call_site_snapshot";
    }), 1) << "The aggregate call-boundary policy must also suppress per-site snapshot spans.";
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.service.get_call_targets";
    }), 1) << "The aggregate call-boundary policy must suppress per-site target-query spans.";

    const auto first_output = service.resolve_call_output(first_call->id, GlobalDfgLocation{rax, false, {}});
    const auto second_output = service.resolve_call_output(second_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(first_output);
    ASSERT_TRUE(second_output);
    ASSERT_FALSE(first_output->has_unresolved_remainder) << first_output->incomplete_reason;
    ASSERT_FALSE(second_output->has_unresolved_remainder) << second_output->incomplete_reason;
    ASSERT_EQ(first_output->alternatives.size(), 1U);
    ASSERT_EQ(second_output->alternatives.size(), 1U);
    EXPECT_EQ(first_output->alternatives.front().value.function, helper.function.key);
    EXPECT_EQ(second_output->alternatives.front().value.function, helper.function.key);
    EXPECT_NE(first_output->alternatives.front().value.value_id,
              std::optional<GlobalDfgId>{});
    const auto batched_output = service.resolve_call_output(
        first_call->id, GlobalDfgLocation{rax, false, {}}, aggregate_query_policy);
    ASSERT_TRUE(batched_output);
    EXPECT_EQ(batched_output->alternatives.size(), first_output->alternatives.size());
    EXPECT_EQ(batched_output->alternatives.front().value.function, helper.function.key);
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_output";
    }), 2) << "The aggregate call-boundary policy must suppress per-site return-query spans too.";
    batch_span.attribute("recode.global_dfg.call_boundary_query_count", std::int64_t{3});
    batch_span.result("ok");

    const auto first_saved_value = find_output(**caller_graph, first_saved);
    const auto second_saved_value = find_output(**caller_graph, second_saved);
    const auto sum_value = find_output(**caller_graph, sum);
    ASSERT_NE(first_saved_value, (*caller_graph)->values.end());
    ASSERT_NE(second_saved_value, (*caller_graph)->values.end());
    ASSERT_NE(sum_value, (*caller_graph)->values.end());
    const std::vector<GlobalDfgSliceOrigin> origins{
        {caller.function.key, first_saved_value->id, false, (*caller_graph)->graph_version},
        {caller.function.key, second_saved_value->id, false, (*caller_graph)->graph_version},
        {caller.function.key, sum_value->id, false, (*caller_graph)->graph_version}};
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_input" && span.outcome == "ok";
    }));
    report::verify_function_report(
        service, "RepeatedCallsitesKeepArgumentsAndReturnsSeparate",
        "Two direct callsites invoke one helper with distinct RCX constants, save the returned values independently, "
        "and add them. Query and traversal results must retain the selected callsite rather than cross-wire contexts.",
        {{caller, *caller_graph, {{"register:0x8:8", "RCX"}},
          R"c(uint64_t repeated_callsite_caller(void) {
    uint64_t first = repeated_callsite_helper(0x111);
    uint64_t second = repeated_callsite_helper(0x222);
    return first + second;
})c"},
         {helper, *helper_graph, {{"register:0x0:8", "RAX"}, {"register:0x8:8", "RCX"}},
          R"c(uint64_t repeated_callsite_helper(uint64_t value) {
    return value + 1;
})c"}},
        {"The two call-input queries return only their own constants: 0x111 and 0x222.",
         "Both call-output queries reach the same helper body while retaining separate caller callsite identities."},
        false,
        {},
        {{"first helper call", helper_name, GlobalDfgLocation{rcx, false, {}}, *first_input, std::nullopt},
         {"second helper call", helper_name, GlobalDfgLocation{rcx, false, {}}, *second_input, std::nullopt}},
        origins);
}

/// Verifies a disconnected terminal block cannot contribute return-register or global-memory effects.
/// The dead instructions remain in the input and report so CFG reachability, rather than fixture omission, protects the result.
TEST(GlobalDfgBoundaryIntegration, UnreachableCalleeExitsDoNotPolluteReturnOrMemory) {
    constexpr std::uint64_t caller_entry = 0x1b000U;
    constexpr std::uint64_t callee_entry = 0x1b100U;
    constexpr std::uint64_t global_cell = 0x9000U;
    const auto rax = storage("register", 0x00U, 8U);
    const auto saved = storage("unique", 0x20U, 8U);
    const auto loaded = storage("unique", 0x28U, 4U);
    const std::string callee_name{"reachable_exit_callee"};
    const auto callee = function_input(
        callee_name, "ram", callee_entry,
        {one_operation_instruction(callee_name, "ram", callee_entry,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", callee_entry + 0x10U)}),
                                   branch_flow("ram", callee_entry + 0x10U)),
         one_operation_instruction(callee_name, "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::copy, rax, {storage("const", 0xdeadU, 8U)})),
         one_operation_instruction(callee_name, "ram", callee_entry + 2U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", global_cell, 8U),
                                              storage("const", 0xdeadU, 4U)},
                                             memory_space("ram"))),
         return_instruction(callee_name, callee_entry + 3U),
         one_operation_instruction(callee_name, "ram", callee_entry + 0x10U,
                                   operation(PcodeOpcode::copy, rax, {storage("const", 0x11U, 8U)})),
         one_operation_instruction(callee_name, "ram", callee_entry + 0x11U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", global_cell, 8U),
                                              storage("const", 0x11U, 4U)},
                                             memory_space("ram"))),
         return_instruction(callee_name, callee_entry + 0x12U)});
    const std::string caller_name{"reachable_exit_caller"};
    const auto caller = function_input(
        caller_name, "ram", caller_entry,
        {call_instruction(caller_name, caller_entry, callee_entry),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::copy, saved, {rax})),
         one_operation_instruction(caller_name, "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::load, loaded,
                                             {storage("const", 1U), storage("const", global_cell, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction(caller_name, "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::copy, rax, {loaded})),
         return_instruction(caller_name, caller_entry + 4U)});

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto* call = find_call(**caller_graph, callee_entry);
    ASSERT_NE(call, nullptr);
    const auto returned = service.resolve_call_output(call->id, GlobalDfgLocation{rax, false, {}});
    const auto memory = service.resolve_call_output(
        call->id, GlobalDfgLocation{storage("const", global_cell, 4U), true, AddressSpaceId{"ram"}});
    ASSERT_TRUE(returned);
    ASSERT_TRUE(memory);
    ASSERT_FALSE(returned->has_unresolved_remainder) << returned->incomplete_reason;
    ASSERT_FALSE(memory->has_unresolved_remainder) << memory->incomplete_reason;
    auto output_at = [&](std::uint64_t address) {
        return std::ranges::find_if((*callee_graph)->values, [&](const auto& value) {
            if (value.storage != rax || !value.defining_operation)
                return false;
            const auto operation = std::ranges::find((*callee_graph)->operations, *value.defining_operation,
                                                      &GlobalDfgOperation::id);
            return operation != (*callee_graph)->operations.end() &&
                   operation->instruction_address.offset == address;
        });
    };
    const auto dead_return = output_at(callee_entry + 1U);
    const auto live_return = output_at(callee_entry + 0x10U);
    ASSERT_NE(dead_return, (*callee_graph)->values.end());
    ASSERT_NE(live_return, (*callee_graph)->values.end());
    EXPECT_TRUE(std::ranges::any_of(returned->alternatives, [&](const auto& alternative) {
        return alternative.value.function == callee.function.key && alternative.value.graph_version ==
                   (*callee_graph)->graph_version && alternative.value.value_id == live_return->id;
    }));
    EXPECT_FALSE(std::ranges::any_of(returned->alternatives, [&](const auto& alternative) {
        return alternative.value.function == callee.function.key && alternative.value.graph_version ==
                   (*callee_graph)->graph_version && alternative.value.value_id == dead_return->id;
    }));
    EXPECT_TRUE(memory_result_has_copy_constant(*memory, **callee_graph, 0x11U));
    EXPECT_FALSE(memory_result_has_copy_constant(*memory, **callee_graph, 0xdeadU));
    EXPECT_FALSE((*callee_graph)->dominance_complete)
        << "The dead block remains represented and must be distinguished from reachable exits.";

    const auto saved_value = find_output(**caller_graph, saved);
    const auto loaded_value = find_output(**caller_graph, loaded);
    ASSERT_NE(saved_value, (*caller_graph)->values.end());
    ASSERT_NE(loaded_value, (*caller_graph)->values.end());
    const auto call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax && value.call_site == call->id;
    });
    ASSERT_NE(call_effect, (*caller_graph)->values.end());
    report::verify_function_report(
        service, "UnreachableCalleeExitsDoNotPolluteReturnOrMemory",
        "The callee input contains a disconnected block that writes 0xdead to RAX and a global cell before RETURN. "
        "The only reachable exit writes 0x11; neither return nor memory resolution may include the dead producer.",
        {{caller, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint32_t reachable_exit_caller(void) {
    uint64_t returned = reachable_exit_callee();
    return global_cell;
})c"},
         {callee, *callee_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint32_t reachable_exit_callee(void) {
    goto live;
dead:
    global_cell = 0xdead;
    return 0xdead;
live:
    global_cell = 0x11;
    return 0x11;
})c"}},
        {"RAX and the queried global cell resolve to the reachable 0x11 producer only.",
         "The disconnected 0xdead STORE and RETURN stay visible in the callee's local report but do not cross the call boundary."},
        false, {}, {},
        {{caller.function.key, call_effect->id, false, (*caller_graph)->graph_version},
         {caller.function.key, loaded_value->id, false, (*caller_graph)->graph_version}});
}

/// Verifies callee pointer writes replace only a must-alias caller field and preserve uncertainty for unknown aliases.
/// Exact alias and disjoint controls ensure the symbolic receiver substitution cannot overreach.
TEST(GlobalDfgBoundaryIntegration, OutParameterWritesRespectKnownAndUnknownAliases) {
    constexpr std::uint64_t setter_entry = 0x1c100U;
    constexpr std::uint64_t alias_entry = 0x1c200U;
    constexpr std::uint64_t disjoint_entry = 0x1c300U;
    constexpr std::uint64_t unknown_entry = 0x1c400U;
    constexpr std::uint64_t object_p = 0xa000U;
    constexpr std::uint64_t object_q = 0xb000U;
    constexpr std::uint64_t field_p = object_p + 0x20U;
    constexpr std::uint64_t disjoint_local_field = field_p + 0x100U;
    constexpr std::uint64_t unknown_local_field = field_p + 0x200U;
    const auto receiver = storage("register", 0x08U, 8U);
    const auto loaded = storage("unique", 0x20U, 4U);
    const auto arithmetic = storage("unique", 0x28U, 4U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto setter = build_pointer_setter(setter_entry, receiver);
    /// Builds one source-function context with a unique simulated local address and an optional setter argument.
    /// @param name Function identity used by its graph and report.
    /// @param entry Entry address used to produce deterministic Low P-code locations.
    /// @param pointer Optional absolute address placed in RCX before the setter call; absence models an unknown input.
    /// @param local_field Address used only for this caller's local test object, separate from pointer's target.
    /// @return Portable Low P-code function input for the initialized local, call, and observed value.
    const auto build_caller = [&](std::string name, std::uint64_t entry, std::optional<std::uint64_t> pointer,
                                  std::uint64_t local_field) {
        std::vector<Instruction> instructions;
        instructions.push_back(one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U), storage("const", local_field, 8U), storage("const", 10U, 4U)},
                      memory_space("ram"))));
        if (pointer)
            instructions.push_back(one_operation_instruction(name, "ram", entry + 1U,
                operation(PcodeOpcode::copy, receiver, {storage("const", *pointer, 8U)})));
        const auto call_address = entry + static_cast<std::uint64_t>(instructions.size());
        instructions.push_back(call_instruction(name, call_address, setter_entry));
        instructions.push_back(one_operation_instruction(name, "ram", call_address + 1U,
            operation(PcodeOpcode::load, loaded,
                      {storage("const", 1U), storage("const", local_field, 8U)}, memory_space("ram"))));
        instructions.push_back(one_operation_instruction(name, "ram", call_address + 2U,
            operation(PcodeOpcode::int_add, arithmetic, {loaded, storage("const", 1U, 4U)})));
        instructions.push_back(one_operation_instruction(name, "ram", call_address + 3U,
            operation(PcodeOpcode::copy, rax, {arithmetic})));
        instructions.push_back(return_instruction(name, call_address + 4U));
        return function_input(std::move(name), "ram", entry, std::move(instructions));
    };
    const auto alias = build_caller("out_parameter_alias", alias_entry, object_p, field_p);
    const auto disjoint = build_caller("out_parameter_disjoint", disjoint_entry, object_q, disjoint_local_field);
    const auto unknown = build_caller("out_parameter_unknown_alias", unknown_entry, std::nullopt, unknown_local_field);

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(setter));
    const auto alias_graph = service.build_function(alias);
    const auto disjoint_graph = service.build_function(disjoint);
    const auto unknown_graph = service.build_function(unknown);
    ASSERT_TRUE(alias_graph);
    ASSERT_TRUE(disjoint_graph);
    ASSERT_TRUE(unknown_graph);
    const auto alias_call = find_call(**alias_graph, setter_entry);
    const auto disjoint_call = find_call(**disjoint_graph, setter_entry);
    const auto unknown_call = find_call(**unknown_graph, setter_entry);
    ASSERT_NE(alias_call, nullptr);
    ASSERT_NE(disjoint_call, nullptr);
    ASSERT_NE(unknown_call, nullptr);
    const GlobalDfgLocation alias_contents{storage("const", field_p, 4U), true, AddressSpaceId{"ram"}};
    const GlobalDfgLocation disjoint_contents{storage("const", disjoint_local_field, 4U), true,
                                              AddressSpaceId{"ram"}};
    const GlobalDfgLocation unknown_contents{storage("const", unknown_local_field, 4U), true,
                                             AddressSpaceId{"ram"}};
    const auto alias_effect = service.resolve_call_output(alias_call->id, alias_contents);
    const auto disjoint_effect = service.resolve_call_output(disjoint_call->id, disjoint_contents);
    const auto unknown_effect = service.resolve_call_output(unknown_call->id, unknown_contents);
    ASSERT_TRUE(alias_effect);
    ASSERT_TRUE(disjoint_effect);
    ASSERT_TRUE(unknown_effect);
    EXPECT_TRUE(has_constant(*alias_effect, 42U)) << alias_effect->incomplete_reason;
    EXPECT_FALSE(alias_effect->has_unresolved_remainder) << alias_effect->incomplete_reason;
    EXPECT_FALSE(has_constant(*disjoint_effect, 42U))
        << "The setter writes q+0x20 and cannot change the known-disjoint p field.";
    EXPECT_TRUE(unknown_effect->has_unresolved_remainder ||
                std::ranges::any_of(unknown_effect->alternatives, [](const auto& alternative) {
                    return alternative.value.kind == GlobalDfgValueKind::unknown;
                })) << "An unresolved pointer may alias p, so the result cannot be an exact unchanged value.";

    const auto alias_load = std::ranges::find_if((*alias_graph)->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    const auto disjoint_load = std::ranges::find_if((*disjoint_graph)->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(alias_load, (*alias_graph)->operations.end());
    ASSERT_NE(disjoint_load, (*disjoint_graph)->operations.end());
    const auto alias_after = service.resolve_value_at(
        alias.function.key, GlobalDfgProgramPoint{alias_load->id, GlobalDfgPointPosition::before,
                                                  (*alias_graph)->graph_version}, alias_contents);
    const auto disjoint_after = service.resolve_value_at(
        disjoint.function.key, GlobalDfgProgramPoint{disjoint_load->id, GlobalDfgPointPosition::before,
                                                     (*disjoint_graph)->graph_version}, disjoint_contents);
    ASSERT_TRUE(alias_after);
    ASSERT_TRUE(disjoint_after);
    EXPECT_TRUE(has_constant(*alias_after, 42U));
    EXPECT_TRUE(has_constant(*disjoint_after, 10U));
    EXPECT_FALSE(has_constant(*disjoint_after, 42U));

    const auto setter_graph = service.get_local_graph(setter.function.key);
    ASSERT_TRUE(setter_graph);
    const auto alias_value = find_output(**alias_graph, arithmetic);
    const auto disjoint_value = find_output(**disjoint_graph, arithmetic);
    ASSERT_NE(alias_value, (*alias_graph)->values.end());
    ASSERT_NE(disjoint_value, (*disjoint_graph)->values.end());
    report::verify_function_report(
        service, "OutParameterWritesRespectKnownAndUnknownAliases",
        "A pointer-based setter writes 42 through RCX+0x20. Three caller contexts establish same-address, "
        "known-disjoint, and unresolved pointer relationships to a field initialized to 10.",
        {{setter, *setter_graph, {{"register:0x8:8", "RCX_receiver"}},
          R"c(void set_field(uint32_t *object) { object[8] = 42; })c"},
         {alias, *alias_graph, {{"register:0x8:8", "RCX_pointer"}},
          R"c(uint32_t out_parameter_alias(void) { uint32_t p = 10; set_field(&p); return p + 1; })c"},
         {disjoint, *disjoint_graph, {{"register:0x8:8", "RCX_pointer"}},
          R"c(uint32_t out_parameter_disjoint(void) { uint32_t p = 10; set_field(q); return p + 1; })c"},
         {unknown, *unknown_graph, {},
          R"c(uint32_t out_parameter_unknown_alias(uint32_t *q) { uint32_t p = 10; set_field(q); return p + 1; })c"}},
        {"Same-address substitution returns the setter's value 42 for p+0x20.",
         "The disjoint control retains the caller value 10 and excludes the setter's store.",
         "The unresolved pointer control retains a bounded unknown alias effect."},
        false, {}, {},
        {{alias.function.key, alias_value->id, false, (*alias_graph)->graph_version},
         {disjoint.function.key, disjoint_value->id, false, (*disjoint_graph)->graph_version}});
}

/// Verifies a Windows x64 aggregate return is implemented through a hidden RCX pointer to caller stack storage.
/// The callee writes a 12-byte Ped through that pointer and returns the same address in RAX; the caller then reads
/// the stack-local fields as a value object, while query results preserve the distinction between pointer ABI state
/// and the source-level structure value.
TEST(GlobalDfgBoundaryIntegration, FastcallReturnsPedIntoCallerStackBuffer) {
    constexpr std::uint64_t caller_entry = 0x1c800U;
    constexpr std::uint64_t callee_entry = 0x1c900U;
    constexpr std::uint64_t frame_reservation = 0x38U;
    constexpr std::uint64_t shadow_space_size = 0x20U;
    constexpr std::uint64_t ped_stack_offset = 0x20U;
    static_assert(ped_stack_offset == shadow_space_size,
                  "The returned Ped begins immediately after the caller-reserved Win64 shadow-space range.");
    const auto rax = storage("register", 0x00U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rsp = storage("register", 0x20U, 8U);
    const auto sret_address = storage("unique", 0x20U, 8U);
    const auto ped_type_address = storage("unique", 0x28U, 8U);
    const auto ped_health_address = storage("unique", 0x30U, 8U);
    const auto ped_flags_address = storage("unique", 0x38U, 8U);
    const auto type_value = storage("unique", 0x40U, 4U);
    const auto health_value = storage("unique", 0x48U, 4U);
    const auto flags_value = storage("unique", 0x50U, 4U);
    const auto first_sum = storage("unique", 0x58U, 4U);
    const auto final_sum = storage("unique", 0x60U, 4U);

    const auto abi_result = microsoft_x64_test_profile();
    ASSERT_TRUE(abi_result) << (abi_result ? "" : abi_result.error().message);
    ASSERT_TRUE(abi_result->has_value());
    auto abi_profile = abi_result->value();
    GlobalDfgServiceOptions service_options;
    service_options.default_calling_convention_profile = abi_profile;

    // Both snapshots identify RSP as their stack coordinate and use the same ABI-preserved register facts.
    GlobalDfgMachineEffectProfile stack_effects;
    stack_effects.id = "microsoft-x64-sret-stack-frame-fixture";
    stack_effects.return_address_size = 8U;
    stack_effects.stack_pointer = rsp;
    stack_effects.preserved_storage = abi_profile.callee_preserved_registers;
    stack_effects.convention_is_established = true;

    const std::string callee_name{"create_ped"};
    const auto callee = function_input(
        callee_name, "ram", callee_entry,
        {one_operation_instruction(callee_name, "ram", callee_entry,
                                   operation(PcodeOpcode::int_add, ped_type_address,
                                             {rcx, storage("const", 0U, 8U)})),
         one_operation_instruction(callee_name, "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), ped_type_address, storage("const", 2U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction(callee_name, "ram", callee_entry + 2U,
                                   operation(PcodeOpcode::int_add, ped_health_address,
                                             {rcx, storage("const", 4U, 8U)})),
         one_operation_instruction(callee_name, "ram", callee_entry + 3U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), ped_health_address,
                                              storage("const", 100U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction(callee_name, "ram", callee_entry + 4U,
                                   operation(PcodeOpcode::int_add, ped_flags_address,
                                             {rcx, storage("const", 8U, 8U)})),
         one_operation_instruction(callee_name, "ram", callee_entry + 5U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), ped_flags_address,
                                              storage("const", 0x15U, 4U)},
                                             memory_space("ram"))),
         one_operation_instruction(callee_name, "ram", callee_entry + 6U,
                                   operation(PcodeOpcode::copy, rax, {rcx})),
         return_instruction(callee_name, callee_entry + 7U)},
        stack_effects);

    const std::string caller_name{"ped_value_caller"};
    const auto caller = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::int_sub, rsp, {rsp, storage("const", frame_reservation, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::int_add, sret_address,
                                             {rsp, storage("const", ped_stack_offset, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, rcx, {sret_address})),
         call_instruction(caller_name, caller_entry + 3U, callee_entry),
         one_operation_instruction(caller_name, "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::int_add, ped_type_address,
                                             {rsp, storage("const", ped_stack_offset, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 5U,
                                   operation(PcodeOpcode::load, type_value,
                                             {storage("const", 1U), ped_type_address}, memory_space("ram"))),
         one_operation_instruction(caller_name, "ram", caller_entry + 6U,
                                   operation(PcodeOpcode::int_add, ped_health_address,
                                             {rsp, storage("const", ped_stack_offset + 4U, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 7U,
                                   operation(PcodeOpcode::load, health_value,
                                             {storage("const", 1U), ped_health_address}, memory_space("ram"))),
         one_operation_instruction(caller_name, "ram", caller_entry + 8U,
                                   operation(PcodeOpcode::int_add, ped_flags_address,
                                             {rsp, storage("const", ped_stack_offset + 8U, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 9U,
                                   operation(PcodeOpcode::load, flags_value,
                                             {storage("const", 1U), ped_flags_address}, memory_space("ram"))),
         one_operation_instruction(caller_name, "ram", caller_entry + 10U,
                                   operation(PcodeOpcode::int_add, first_sum, {type_value, health_value})),
         one_operation_instruction(caller_name, "ram", caller_entry + 11U,
                                   operation(PcodeOpcode::int_add, final_sum, {first_sum, flags_value})),
         one_operation_instruction(caller_name, "ram", caller_entry + 12U,
                                   operation(PcodeOpcode::copy, rax, {final_sum})),
         one_operation_instruction(caller_name, "ram", caller_entry + 13U,
                                   operation(PcodeOpcode::int_add, rsp, {rsp, storage("const", frame_reservation, 8U)})),
         return_instruction(caller_name, caller_entry + 14U)},
        stack_effects);

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service{std::move(service_options)};
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE((*caller_graph)->calling_convention_profile);
    ASSERT_TRUE((*callee_graph)->calling_convention_profile);
    ASSERT_EQ((*caller_graph)->calling_convention_profile->id, "microsoft-x64.windows.v1");
    ASSERT_EQ((*callee_graph)->calling_convention_profile->id, "microsoft-x64.windows.v1");
    const auto* call = find_call(**caller_graph, callee_entry);
    ASSERT_NE(call, nullptr);

    const auto sret_input = service.resolve_call_input(call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(sret_input);
    ASSERT_FALSE(sret_input->has_unresolved_remainder) << sret_input->incomplete_reason;
    ASSERT_EQ(sret_input->alternatives.size(), 1U);
    ASSERT_EQ(sret_input->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(sret_input->alternatives.front().value.function,
              std::optional<FunctionKey>{caller.function.key});
    ASSERT_TRUE(sret_input->alternatives.front().value.value_id);
    const auto incoming_register_write = std::ranges::find_if((*caller_graph)->operations, [&](const auto& item) {
        return item.low_pcode.output == std::optional<StorageLocation>{rcx} &&
               item.low_pcode.inputs == std::vector<StorageLocation>{sret_address};
    });
    ASSERT_NE(incoming_register_write, (*caller_graph)->operations.end());
    const auto caller_stack_address = find_output(**caller_graph, sret_address);
    ASSERT_NE(caller_stack_address, (*caller_graph)->values.end());
    ASSERT_TRUE(caller_stack_address->defining_operation);
    const auto stack_address_operation = std::ranges::find(
        (*caller_graph)->operations, *caller_stack_address->defining_operation, &GlobalDfgOperation::id);
    ASSERT_NE(stack_address_operation, (*caller_graph)->operations.end());
    EXPECT_EQ(stack_address_operation->low_pcode.opcode, PcodeOpcode::int_add);
    EXPECT_EQ(stack_address_operation->low_pcode.inputs.front(), rsp);
    EXPECT_EQ(stack_address_operation->low_pcode.inputs.back().offset, ped_stack_offset);

    const auto pointer_return = service.resolve_call_output(call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(pointer_return);
    ASSERT_FALSE(pointer_return->has_unresolved_remainder) << pointer_return->incomplete_reason;
    ASSERT_EQ(pointer_return->alternatives.size(), 1U);
    ASSERT_EQ(pointer_return->alternatives.front().value.function,
              std::optional<FunctionKey>{callee.function.key});
    ASSERT_TRUE(pointer_return->alternatives.front().value.value_id);
    const auto returned_pointer = std::ranges::find(
        (*callee_graph)->values, *pointer_return->alternatives.front().value.value_id, &GlobalDfgValue::id);
    ASSERT_NE(returned_pointer, (*callee_graph)->values.end());
    ASSERT_TRUE(returned_pointer->defining_operation);
    const auto pointer_copy = std::ranges::find((*callee_graph)->operations, *returned_pointer->defining_operation,
                                                &GlobalDfgOperation::id);
    ASSERT_NE(pointer_copy, (*callee_graph)->operations.end());
    EXPECT_EQ(pointer_copy->low_pcode.opcode, PcodeOpcode::copy);
    ASSERT_EQ(pointer_copy->low_pcode.inputs.size(), 1U);
    EXPECT_EQ(pointer_copy->low_pcode.inputs.front(), rcx)
        << "The ABI returns the hidden structure-result address in RAX; it is not a source-level pointer result.";

    // Query fields through the hidden callee-entry pointer so each assertion checks a real interprocedural STORE.
    const std::array ped_fields{
        std::tuple{std::int64_t{0}, std::uint64_t{2U}},
        std::tuple{std::int64_t{4}, std::uint64_t{100U}},
        std::tuple{std::int64_t{8}, std::uint64_t{0x15U}},
    };
    std::vector<std::string> field_observations;
    for (const auto& [offset, expected] : ped_fields) {
        GlobalDfgLocation field_contents{storage("const", 0U, 4U), true, memory_space("ram")};
        field_contents.memory_base = rcx;
        field_contents.memory_offset = offset;
        const auto field_value = service.resolve_call_output(call->id, field_contents);
        ASSERT_TRUE(field_value) << "Failed to resolve Ped field at byte offset " << offset;
        ASSERT_FALSE(field_value->has_unresolved_remainder)
            << "Ped field at byte offset " << offset << " remained unresolved: " << field_value->incomplete_reason;
        EXPECT_TRUE(has_constant(*field_value, expected)) << "Ped field offset " << offset;
        field_observations.push_back("The sret memory effect resolves Ped+" + std::to_string(offset) + " to " +
                                     std::to_string(expected) + " from create_ped's STORE.");
    }

    const auto caller_type_load = std::ranges::find_if((*caller_graph)->operations, [&](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load && item.low_pcode.output == type_value;
    });
    const auto caller_health_load = std::ranges::find_if((*caller_graph)->operations, [&](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load && item.low_pcode.output == health_value;
    });
    const auto caller_flags_load = std::ranges::find_if((*caller_graph)->operations, [&](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load && item.low_pcode.output == flags_value;
    });
    ASSERT_NE(caller_type_load, (*caller_graph)->operations.end());
    ASSERT_NE(caller_health_load, (*caller_graph)->operations.end());
    ASSERT_NE(caller_flags_load, (*caller_graph)->operations.end());
    EXPECT_EQ(caller_type_load->instruction_address.offset, caller_entry + 5U);
    EXPECT_EQ(caller_health_load->instruction_address.offset, caller_entry + 7U);
    EXPECT_EQ(caller_flags_load->instruction_address.offset, caller_entry + 9U);

    // Match each caller-side LOAD address to the same local Ped range passed as the hidden result destination.
    const std::array caller_field_loads{
        std::pair{&*caller_type_load, ped_stack_offset},
        std::pair{&*caller_health_load, ped_stack_offset + 4U},
        std::pair{&*caller_flags_load, ped_stack_offset + 8U},
    };
    for (const auto& [load, expected_stack_offset] : caller_field_loads) {
        ASSERT_GE(load->low_pcode.inputs.size(), 2U);
        const auto load_address = find_output(**caller_graph, load->low_pcode.inputs[1]);
        ASSERT_NE(load_address, (*caller_graph)->values.end());
        ASSERT_TRUE(load_address->defining_operation);
        const auto address_operation = std::ranges::find(
            (*caller_graph)->operations, *load_address->defining_operation, &GlobalDfgOperation::id);
        ASSERT_NE(address_operation, (*caller_graph)->operations.end());
        ASSERT_EQ(address_operation->low_pcode.opcode, PcodeOpcode::int_add);
        ASSERT_EQ(address_operation->low_pcode.inputs.size(), 2U);
        EXPECT_EQ(address_operation->low_pcode.inputs[0], rsp);
        EXPECT_EQ(address_operation->low_pcode.inputs[1].space.name(), "const");
        EXPECT_EQ(address_operation->low_pcode.inputs[1].offset, expected_stack_offset);
    }

    const auto caller_sret_value = find_output(**caller_graph, sret_address);
    const auto callee_receiver_entry = std::ranges::find_if((*callee_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    ASSERT_NE(caller_sret_value, (*caller_graph)->values.end());
    ASSERT_NE(callee_receiver_entry, (*callee_graph)->values.end());
    const auto caller_sret_origin = GlobalDfgSliceOrigin{
        caller.function.key, caller_sret_value->id, false, (*caller_graph)->graph_version};
    const auto callee_receiver_origin = GlobalDfgSliceOrigin{
        callee.function.key, callee_receiver_entry->id, false, (*callee_graph)->graph_version};
    const auto caller_pointer_forward = service.forward_slice(caller_sret_origin);
    const auto callee_pointer_backward = service.backward_slice(callee_receiver_origin);
    EXPECT_TRUE(std::ranges::any_of(caller_pointer_forward.edges, [](const auto& edge) {
        return edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "The caller's stack-buffer address must cross the hidden RCX argument boundary.";
    EXPECT_TRUE(std::ranges::any_of(callee_pointer_backward.edges, [](const auto& edge) {
        return edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "The callee's hidden result pointer must lead back to the caller's stack allocation.";

    const auto call_input_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_input" && span.outcome == "ok";
    });
    EXPECT_NE(call_input_span, spans.spans().end());
    const auto call_output_spans = std::ranges::count_if(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_output" && span.outcome == "ok";
    });
    EXPECT_GE(call_output_spans, 4U)
        << "One pointer return and the three structure fields should each cross the call-effect boundary.";

    std::vector<report::GlobalDfgCallInputReportObservation> call_inputs{
        report::GlobalDfgCallInputReportObservation{
            call->id, callee_name, GlobalDfgLocation{rcx, false, {}}, *sret_input, std::nullopt}};
    std::vector<std::string> observations{
        "create_ped's RCX input resolves to the caller's RSP-derived stack address at local offset +0x20.",
        "The returned RAX value is the exact hidden result-buffer address and does not turn the source signature into a pointer return.",
        "The caller's three four-byte LOADs address the same Ped stack object at offsets +0, +4, and +8. Their local memory facts remain separate from the query-time callee effect results; the report does not claim a direct LOAD-to-STORE SSA edge."};
    observations.insert(observations.end(), std::make_move_iterator(field_observations.begin()),
                        std::make_move_iterator(field_observations.end()));
    auto sret_report_register_names = microsoft_x64_report_register_names();
    // Keep ABI alternatives named in the report, but do not declare scalar low lanes that this graph never reads.
    sret_report_register_names.erase("register:0x100:4");
    sret_report_register_names.erase("register:0x108:4");
    report::verify_function_report(
        service, "FastcallReturnsPedIntoCallerStackBuffer",
        "ped_value_caller evaluates `Ped ped = create_ped()` under the standard Windows x64 fastcall ABI. Ped is a "
        "12-byte value object allocated at caller RSP+0x20, after the 32-byte shadow area. The hidden result-buffer "
        "pointer is passed in RCX; create_ped writes three fields through it and returns that same address in RAX.",
        {{caller, *caller_graph,
          sret_report_register_names,
          R"c(#include <stdint.h>

typedef struct Ped { uint32_t type; uint32_t health; uint32_t flags; } Ped;

Ped create_ped(void);

uint32_t ped_value_caller(void) {
    // The compiler reserves shadow space and a 12-byte local Ped in its aligned stack frame.
    Ped ped = create_ped();
    return ped.type + ped.health + ped.flags;
})c"},
         {callee, *callee_graph,
          sret_report_register_names,
          R"c(#include <stdint.h>

typedef struct Ped { uint32_t type; uint32_t health; uint32_t flags; } Ped;

Ped create_ped(void) {
    // RCX is the ABI-hidden destination, not an explicit source-level pointer parameter.
    extern uintptr_t RCX;
    Ped *hidden_result = (Ped *)RCX;
    hidden_result->type = 2;
    hidden_result->health = 100;
    hidden_result->flags = 0x15;
    return *hidden_result;
})c"}},
        std::move(observations), false, {}, std::move(call_inputs),
        {caller_sret_origin, callee_receiver_origin});
}

/// Verifies a one-branch RAX write does not erase the separate exit that preserves the caller's entry value.
/// The Unknown alternative is allowed only as an explicit conservative result for an unmodeled preservation edge.
TEST(GlobalDfgBoundaryIntegration, ConditionalRaxWriteKeepsPreservedPathSeparate) {
    constexpr std::uint64_t caller_entry = 0x1d000U;
    constexpr std::uint64_t callee_entry = 0x1d100U;
    const auto rax = storage("register", 0x00U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto condition = storage("register", 0x90U, 1U);
    const auto observed = storage("unique", 0x20U, 8U);
    const std::string callee_name{"conditional_rax_callee"};
    const auto callee = function_input(
        callee_name, "ram", callee_entry,
        {one_operation_instruction(callee_name, "ram", callee_entry,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", callee_entry + 2U), condition}),
                                   conditional_flow("ram", callee_entry + 2U)),
         return_instruction(callee_name, callee_entry + 1U),
         one_operation_instruction(callee_name, "ram", callee_entry + 2U,
                                   operation(PcodeOpcode::copy, rax, {storage("const", 0x2222U, 8U)})),
         return_instruction(callee_name, callee_entry + 3U)});
    const std::string caller_name{"conditional_rax_caller"};
    const auto caller = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rax, {storage("const", 0x1111U, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", 1U, 8U)})),
         call_instruction(caller_name, caller_entry + 2U, callee_entry),
         one_operation_instruction(caller_name, "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::copy, observed, {rax})),
         return_instruction(caller_name, caller_entry + 4U)});

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto* call = find_call(**caller_graph, callee_entry);
    ASSERT_NE(call, nullptr);
    const auto result = service.resolve_call_output(call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(result);
    EXPECT_TRUE(resolution_has_copy_constant(*result, **callee_graph, 0x2222U))
        << "The taken branch writes the new value and must remain one explicit feasible result.";
    EXPECT_TRUE(resolution_has_copy_constant(*result, **caller_graph, 0x1111U))
        << "The nonwriting exit must rebind to the caller's pre-call RAX value.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_output";
    }));
    const auto call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax && value.call_site == call->id;
    });
    ASSERT_NE(call_effect, (*caller_graph)->values.end());
    report::verify_function_report(
        service, "ConditionalRaxWriteKeepsPreservedPathSeparate",
        "A callee returns along two CFG exits: one writes RAX=0x2222 and one performs no RAX write. The caller's "
        "pre-call RAX=0x1111 remains a separate feasible path, or an explicit Unknown if preservation is unresolved.",
        {{caller, *caller_graph, {{"register:0x0:8", "RAX"}, {"register:0x8:8", "RCX"}},
          R"c(uint64_t conditional_rax_caller(void) {
    uint64_t old = 0x1111;
    return conditional_rax_callee(1);
})c"},
         {callee, *callee_graph, {{"register:0x0:8", "RAX"}, {"register:0x90:1", "write_condition"}},
          R"c(uint64_t conditional_rax_callee(bool write) {
    if (write) return 0x2222;
    return old_rax;
})c"}},
        {"The writing exit contributes 0x2222.",
         "The nonwriting exit is retained separately as caller preservation or a documented Unknown frontier."},
        false, {}, {},
        {{caller.function.key, call_effect->id, false, (*caller_graph)->graph_version}});
}

/// Verifies an explicit one-byte AL write composes with the caller's seven preserved high RAX bytes.
/// An unannotated control ensures the service does not guess preservation or silently zero-extend the byte.
TEST(GlobalDfgBoundaryIntegration, PartialAlCalleeWritePreservesCallerHighBytes) {
    constexpr std::uint64_t caller_entry = 0x1e000U;
    constexpr std::uint64_t exact_entry = 0x1e100U;
    constexpr std::uint64_t unknown_entry = 0x1e200U;
    const auto rax = storage("register", 0x00U, 8U);
    const auto al = storage("register", 0x00U, 1U);
    const auto saved = storage("unique", 0x20U, 8U);
    const auto combined = storage("unique", 0x28U, 8U);
    GlobalDfgMachineEffectProfile effect_profile;
    effect_profile.id = "fixture-al-preserves-high-rax";
    effect_profile.register_write_rules.push_back(
        GlobalDfgRegisterWriteRule{al, rax, GlobalDfgRegisterWriteMode::preserve_unwritten_bits});
    const std::string exact_name{"al_preserving_callee"};
    const auto exact = function_input(
        exact_name, "ram", exact_entry,
        {one_operation_instruction(exact_name, "ram", exact_entry,
                                   operation(PcodeOpcode::copy, al, {storage("const", 0xaaU, 1U)})),
         return_instruction(exact_name, exact_entry + 1U)}, effect_profile);
    const std::string unknown_name{"al_unmodeled_callee"};
    const auto unknown = function_input(
        unknown_name, "ram", unknown_entry,
        {one_operation_instruction(unknown_name, "ram", unknown_entry,
                                   operation(PcodeOpcode::copy, al, {storage("const", 0xaaU, 1U)})),
         return_instruction(unknown_name, unknown_entry + 1U)});
    const std::string caller_name{"al_call_output_caller"};
    const auto caller = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rax,
                                             {storage("const", 0x1122334455667788ULL, 8U)})),
         call_instruction(caller_name, caller_entry + 1U, exact_entry),
         one_operation_instruction(caller_name, "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, saved, {rax})),
         call_instruction(caller_name, caller_entry + 3U, unknown_entry),
         one_operation_instruction(caller_name, "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::int_add, combined, {saved, rax})),
         one_operation_instruction(caller_name, "ram", caller_entry + 5U,
                                   operation(PcodeOpcode::copy, rax, {combined})),
         return_instruction(caller_name, caller_entry + 6U)});

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto exact_graph = service.build_function(exact);
    const auto unknown_graph = service.build_function(unknown);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(exact_graph);
    ASSERT_TRUE(unknown_graph);
    ASSERT_TRUE(caller_graph);
    const auto* exact_call = find_call(**caller_graph, exact_entry);
    const auto* unknown_call = find_call(**caller_graph, unknown_entry);
    ASSERT_NE(exact_call, nullptr);
    ASSERT_NE(unknown_call, nullptr);
    const auto exact_result = service.resolve_call_output(exact_call->id, GlobalDfgLocation{rax, false, {}});
    const auto unknown_result = service.resolve_call_output(unknown_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(exact_result);
    ASSERT_TRUE(unknown_result);
    EXPECT_FALSE(exact_result->has_unresolved_remainder) << exact_result->incomplete_reason;
    ASSERT_EQ(exact_result->alternatives.size(), 1U);
    ASSERT_TRUE(exact_result->alternatives.front().value.value_id);
    const auto composition = std::ranges::find((*exact_graph)->values,
                                                *exact_result->alternatives.front().value.value_id,
                                                &GlobalDfgValue::id);
    ASSERT_NE(composition, (*exact_graph)->values.end());
    EXPECT_EQ(composition->kind, GlobalDfgValueKind::register_composition);
    ASSERT_TRUE(composition->register_composition);
    EXPECT_EQ(composition->register_composition->mode, GlobalDfgRegisterWriteMode::preserve_unwritten_bits);
    EXPECT_TRUE(unknown_result->has_unresolved_remainder ||
                std::ranges::any_of(unknown_result->alternatives, [](const auto& alternative) {
                    return alternative.value.kind == GlobalDfgValueKind::unknown;
                }));
    EXPECT_FALSE(has_constant(*exact_result, 0xaaU))
        << "A low byte result cannot replace or zero-extend the complete 64-bit return state.";

    const auto saved_value = find_output(**caller_graph, saved);
    ASSERT_NE(saved_value, (*caller_graph)->values.end());
    report::verify_function_report(
        service, "PartialAlCalleeWritePreservesCallerHighBytes",
        "The caller seeds RAX with a recognizable 64-bit value. One callee writes only AL and declares the "
        "preserve-unwritten-bits rule; a second callee omits the rule and must remain explicitly uncertain.",
        {{caller, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t al_call_output_caller(void) {
    uint64_t value = 0x1122334455667788;
    value = al_preserving_callee();
    value = al_unmodeled_callee();
    return value;
})c"},
         {exact, *exact_graph, {{"register:0x0:8", "RAX"}, {"register:0x0:1", "AL"}},
          R"c(uint64_t al_preserving_callee(void) { return (old_rax & ~0xff) | 0xaa; })c"},
         {unknown, *unknown_graph, {{"register:0x0:1", "AL"}},
          R"c(uint64_t al_unmodeled_callee(void) { AL = 0xaa; return unknown; })c"}},
        {"The exact callee result is a preserve-unwritten-bits composition, with the caller's high seven bytes retained.",
         "The no-rule control carries an Unknown remainder and is never treated as a full-width constant 0xaa."},
        false, {}, {},
        {{caller.function.key, saved_value->id, false, (*caller_graph)->graph_version}});
}

/// Verifies frame-pointer-derived stores and repeated stack argument slots retain their call-specific lifetimes.
/// A callee prologue shifts RSP before reading the fifth incoming argument.
TEST(GlobalDfgBoundaryIntegration, ReusedFifthArgumentSlotsFollowRbpFrameAliases) {
    constexpr std::uint64_t caller_entry = 0x1f000U;
    constexpr std::uint64_t callee_entry = 0x1f100U;
    constexpr std::uint64_t first_pointer = 0xc000U;
    constexpr std::uint64_t second_pointer = 0xd000U;
    const auto rsp = storage("register", 0x20U, 8U);
    const auto rbp = storage("register", 0x28U, 8U);
    const auto slot = storage("unique", 0x40U, 8U);
    const auto first_pointer_source = storage("unique", 0x70U, 8U);
    const auto second_pointer_source = storage("unique", 0x78U, 8U);
    const auto incoming = storage("unique", 0x48U, 8U);
    const auto pointer = storage("unique", 0x50U, 8U);
    const auto field_address = storage("unique", 0x58U, 8U);
    const auto field = storage("unique", 0x60U, 4U);
    const auto rax = storage("register", 0x00U, 8U);
    GlobalDfgMachineEffectProfile caller_profile;
    caller_profile.id = "rbp-reused-fifth-slot-caller";
    caller_profile.return_address_size = 8U;
    caller_profile.stack_pointer = rsp;
    // The second call reconstructs RSP from this nonvolatile frame base after the first call.
    caller_profile.preserved_storage.push_back(rbp);
    caller_profile.convention_is_established = true;
    GlobalDfgMachineEffectProfile callee_profile = caller_profile;
    callee_profile.id = "rbp-reused-fifth-slot-callee";

    const std::string caller_name{"rbp_fifth_slot_caller"};
    const auto caller = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rbp, {rsp})),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::int_sub, rsp, {rsp, storage("const", 0x40U, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::int_add, slot,
                                             {rbp, storage("const", 0xffffffffffffffe0ULL, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::copy, first_pointer_source,
                                             {storage("const", first_pointer, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), slot, first_pointer_source},
                                             memory_space("ram"))),
         call_instruction(caller_name, caller_entry + 5U, callee_entry),
         one_operation_instruction(caller_name, "ram", caller_entry + 6U,
                                  operation(PcodeOpcode::copy, rsp, {rbp})),
         one_operation_instruction(caller_name, "ram", caller_entry + 7U,
                                   operation(PcodeOpcode::int_sub, rsp, {rsp, storage("const", 0x40U, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 8U,
                                   operation(PcodeOpcode::copy, second_pointer_source,
                                             {storage("const", second_pointer, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 9U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), slot, second_pointer_source},
                                             memory_space("ram"))),
         call_instruction(caller_name, caller_entry + 10U, callee_entry),
         one_operation_instruction(caller_name, "ram", caller_entry + 11U,
                                   operation(PcodeOpcode::copy, rsp, {rbp})),
         return_instruction(caller_name, caller_entry + 12U)}, caller_profile);
    const std::string callee_name{"rbp_fifth_slot_reader"};
    const auto callee = function_input(
        callee_name, "ram", callee_entry,
        {one_operation_instruction(callee_name, "ram", callee_entry,
                                   operation(PcodeOpcode::int_sub, rsp, {rsp, storage("const", 0x30U, 8U)})),
         one_operation_instruction(callee_name, "ram", callee_entry + 1U,
                                   operation(PcodeOpcode::int_add, incoming,
                                             {rsp, storage("const", 0x58U, 8U)})),
         one_operation_instruction(callee_name, "ram", callee_entry + 2U,
                                   operation(PcodeOpcode::load, pointer,
                                             {storage("const", 1U), incoming}, memory_space("ram"))),
         one_operation_instruction(callee_name, "ram", callee_entry + 3U,
                                   operation(PcodeOpcode::int_add, field_address,
                                             {pointer, storage("const", 0x20U, 8U)})),
         one_operation_instruction(callee_name, "ram", callee_entry + 4U,
                                   operation(PcodeOpcode::load, field,
                                             {storage("const", 1U), field_address}, memory_space("ram"))),
         one_operation_instruction(callee_name, "ram", callee_entry + 5U,
                                   operation(PcodeOpcode::copy, rax, {field})),
         return_instruction(callee_name, callee_entry + 6U)}, callee_profile);

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto* first_call = find_call(**caller_graph, callee_entry, 0U);
    const auto* second_call = find_call(**caller_graph, callee_entry, 1U);
    ASSERT_NE(first_call, nullptr);
    ASSERT_NE(second_call, nullptr);
    const GlobalDfgLocation fifth_argument{storage("stack", 0x28U, 8U), false, {}};
    const auto first_input = service.resolve_call_input(first_call->id, fifth_argument);
    const auto second_input = service.resolve_call_input(second_call->id, fifth_argument);
    ASSERT_TRUE(first_input);
    ASSERT_TRUE(second_input);
    ASSERT_FALSE(first_input->has_unresolved_remainder) << first_input->incomplete_reason;
    std::ostringstream second_stack_state;
    const auto second_rsp_state = service.resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{second_call->operation, GlobalDfgPointPosition::before,
                              (*caller_graph)->graph_version},
        GlobalDfgLocation{rsp, false, {}});
    if (second_rsp_state)
        for (const auto& alternative : second_rsp_state->alternatives) {
            second_stack_state << "kind=" << static_cast<unsigned>(alternative.value.kind);
            if (alternative.value.storage)
                second_stack_state << ", storage=" << alternative.value.storage->space.name() << ":0x"
                                   << std::hex << alternative.value.storage->offset << std::dec << ":"
                                   << alternative.value.storage->size;
            if (alternative.value.value_id)
                second_stack_state << ", value=" << *alternative.value.value_id;
            if (!alternative.value.detail.empty())
                second_stack_state << ", detail=" << alternative.value.detail;
            second_stack_state << "; ";
        }
    ASSERT_FALSE(second_input->has_unresolved_remainder)
        << second_input->incomplete_reason << "; second-call RSP state: " << second_stack_state.str();
    ASSERT_EQ(first_input->alternatives.size(), 1U);
    ASSERT_EQ(second_input->alternatives.size(), 1U);
    EXPECT_TRUE(memory_result_has_copy_constant(*first_input, **caller_graph, first_pointer));
    EXPECT_TRUE(memory_result_has_copy_constant(*second_input, **caller_graph, second_pointer));
    const auto first_source_value = find_output(**caller_graph, first_pointer_source);
    const auto second_source_value = find_output(**caller_graph, second_pointer_source);
    ASSERT_NE(first_source_value, (*caller_graph)->values.end());
    ASSERT_NE(second_source_value, (*caller_graph)->values.end());
    const auto pointer_value = find_output(**callee_graph, pointer);
    ASSERT_NE(pointer_value, (*callee_graph)->values.end());
    ASSERT_TRUE(pointer_value->defining_operation);
    std::vector<const GlobalDfgMemoryAccess*> caller_stores;
    for (const auto& access : (*caller_graph)->memory_accesses)
        if (access.is_write)
            caller_stores.push_back(&access);
    ASSERT_EQ(caller_stores.size(), 2U);
    const auto first_source_ref = GlobalDfgNodeRef{caller.function.key, (*caller_graph)->graph_version,
                                                   first_source_value->id, false};
    const auto second_source_ref = GlobalDfgNodeRef{caller.function.key, (*caller_graph)->graph_version,
                                                    second_source_value->id, false};
    const auto first_store_ref = GlobalDfgNodeRef{caller.function.key, (*caller_graph)->graph_version,
                                                  caller_stores[0]->operation, true};
    const auto second_store_ref = GlobalDfgNodeRef{caller.function.key, (*caller_graph)->graph_version,
                                                   caller_stores[1]->operation, true};
    const auto first_call_ref = GlobalDfgNodeRef{caller.function.key, (*caller_graph)->graph_version,
                                                 first_call->operation, true};
    const auto second_call_ref = GlobalDfgNodeRef{caller.function.key, (*caller_graph)->graph_version,
                                                  second_call->operation, true};
    const auto callee_load_ref = GlobalDfgNodeRef{callee.function.key, (*callee_graph)->graph_version,
                                                  *pointer_value->defining_operation, true};
    const auto first_forward = service.forward_slice(
        GlobalDfgSliceOrigin{caller.function.key, first_source_value->id, false, (*caller_graph)->graph_version});
    const auto second_forward = service.forward_slice(
        GlobalDfgSliceOrigin{caller.function.key, second_source_value->id, false, (*caller_graph)->graph_version});
    // The same callee LOAD is reached through distinct call frames, so each source must retain its own STORE/CALL route.
    const auto has_edge = [](const GlobalDfgSliceResult& slice, const GlobalDfgNodeRef& dependency,
                             const GlobalDfgNodeRef& dependent, GlobalDfgEdgeKind kind) {
        return std::ranges::any_of(slice.edges, [&](const auto& edge) {
            return edge.dependency == dependency && edge.dependent == dependent && edge.kind == kind;
        });
    };
    EXPECT_TRUE(has_edge(first_forward, first_source_ref, first_store_ref, GlobalDfgEdgeKind::value_def_use));
    EXPECT_TRUE(has_edge(first_forward, first_store_ref, first_call_ref,
                         GlobalDfgEdgeKind::call_argument_binding));
    EXPECT_TRUE(has_edge(first_forward, first_call_ref, callee_load_ref,
                         GlobalDfgEdgeKind::call_argument_binding));
    EXPECT_FALSE(std::ranges::any_of(first_forward.edges, [&](const auto& edge) {
        return edge.dependency == second_store_ref || edge.dependent == second_call_ref;
    })) << "The first pointer's traversal must not cross into the later lifetime of the same stack slot.";
    EXPECT_TRUE(has_edge(second_forward, second_source_ref, second_store_ref, GlobalDfgEdgeKind::value_def_use));
    EXPECT_TRUE(has_edge(second_forward, second_store_ref, second_call_ref,
                         GlobalDfgEdgeKind::call_argument_binding));
    EXPECT_TRUE(has_edge(second_forward, second_call_ref, callee_load_ref,
                         GlobalDfgEdgeKind::call_argument_binding));
    EXPECT_FALSE(std::ranges::any_of(second_forward.edges, [&](const auto& edge) {
        return edge.dependency == first_store_ref || edge.dependent == first_call_ref;
    })) << "The second pointer's traversal must not regress to the earlier value in the reused slot.";
    report::verify_function_report(
        service, "ReusedFifthArgumentSlotsFollowRbpFrameAliases",
        "The caller establishes RBP from entry RSP, reserves 0x40 bytes, writes one pointer into an RBP-relative "
        "slot, and re-establishes RSP from RBP before reusing that slot for a second call. The callee reserves 0x30 "
        "bytes before loading the incoming slot through RSP+0x58.",
        {{caller, *caller_graph, {{"register:0x20:8", "RSP"}, {"register:0x28:8", "RBP"}},
          R"c(uint32_t rbp_fifth_slot_caller(void) {
    uint8_t *frame = (uint8_t *)__read_rsp();
    frame -= 0x40;
    *(void **)(frame + 0x20) = (void *)0xc000;
    uint32_t first = rbp_fifth_slot_reader();
    rsp = rbp;
    rsp -= 0x40; // Re-establish the proven frame after the call boundary.
    *(void **)(frame + 0x20) = (void *)0xd000;
    rsp = rbp;
    rsp -= 0x40;
    return rbp_fifth_slot_reader() + first;
})c"},
         {callee, *callee_graph, {{"register:0x20:8", "RSP"}},
          R"c(uint32_t rbp_fifth_slot_reader(void) {
    uint8_t *local_rsp = (uint8_t *)__read_rsp() - 0x30;
    void *argument_five = *(void **)(local_rsp + 0x58);
    return *(uint32_t *)((uint8_t *)argument_five + 0x20);
})c"}},
        {"The first call binds the first STORE's pointer and the second call binds the later STORE at the reused slot.",
         "The callee's 0x30-byte prologue is accounted for once when mapping its RSP+0x58 LOAD to entry RSP+0x28.",
         "Traversal 1 starts from u_70:8, the first 0xc000 pointer value, and reaches only its STORE, first CALL, and callee LOAD.",
         "Traversal 2 starts from u_78:8, the later 0xd000 value, and reaches only its replacement STORE, second CALL, and the same callee LOAD; its unknown_store_aliases marker retains the dynamic frame's remaining alias uncertainty."},
        false, {},
        {{"first fifth-argument read", callee_name, fifth_argument, *first_input,
          GlobalDfgNodeRef{callee.function.key, (*callee_graph)->graph_version,
                           *pointer_value->defining_operation, true}},
         {"second fifth-argument read", callee_name, fifth_argument, *second_input,
          GlobalDfgNodeRef{callee.function.key, (*callee_graph)->graph_version,
                           *pointer_value->defining_operation, true}}},
        {{caller.function.key, first_source_value->id, false, (*caller_graph)->graph_version},
         {caller.function.key, second_source_value->id, false, (*caller_graph)->graph_version}});
}

/// Verifies a receiver-adjusting tail thunk forwards its existing argument frame and child return value.
/// The out-of-body branch from B to C must not create another normal-call return-address shift.
TEST(GlobalDfgBoundaryIntegration, TailAdjustorThunkPreservesArgumentsAndReturnFrame) {
    constexpr std::uint64_t caller_entry = 0x20000U;
    constexpr std::uint64_t thunk_entry = 0x20100U;
    constexpr std::uint64_t target_entry = 0x20200U;
    constexpr std::uint64_t object_address = 0xe000U;
    constexpr std::uint64_t extra_pointer = 0xf000U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rsp = storage("register", 0x20U, 8U);
    const auto stack_slot = storage("unique", 0x40U, 8U);
    const auto incoming_stack = storage("unique", 0x48U, 8U);
    const auto extra = storage("unique", 0x50U, 8U);
    const auto receiver_address = storage("unique", 0x58U, 8U);
    const auto receiver_value = storage("unique", 0x60U, 8U);
    const auto extra_address = storage("unique", 0x68U, 8U);
    const auto extra_value = storage("unique", 0x70U, 8U);
    const auto sum = storage("unique", 0x78U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    GlobalDfgMachineEffectProfile profile;
    profile.id = "adjustor-tail-win64";
    profile.return_address_size = 8U;
    profile.stack_pointer = rsp;
    profile.convention_is_established = true;

    const std::string caller_name{"adjustor_tail_caller"};
    const auto caller = function_input(
        caller_name, "ram", caller_entry,
        {one_operation_instruction(caller_name, "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx,
                                             {storage("const", object_address + 0x10U, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::int_add, stack_slot,
                                             {rsp, storage("const", 0x20U, 8U)})),
         one_operation_instruction(caller_name, "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), stack_slot,
                                              storage("const", extra_pointer, 8U)}, memory_space("ram"))),
         call_instruction(caller_name, caller_entry + 3U, thunk_entry),
         one_operation_instruction(caller_name, "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x80U, 8U), {rax})),
         return_instruction(caller_name, caller_entry + 5U)}, profile);
    const std::string thunk_name{"adjustor_tail_thunk"};
    const auto thunk = function_input(
        thunk_name, "ram", thunk_entry,
        {one_operation_instruction(thunk_name, "ram", thunk_entry,
                                   operation(PcodeOpcode::int_sub, rcx,
                                             {rcx, storage("const", 0x10U, 8U)})),
         one_operation_instruction(thunk_name, "ram", thunk_entry + 1U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", target_entry)}),
                                   branch_flow("ram", target_entry))}, profile);
    const std::string target_name{"adjusted_target_method"};
    const auto target = function_input(
        target_name, "ram", target_entry,
        {one_operation_instruction(target_name, "ram", target_entry,
                                   operation(PcodeOpcode::int_add, incoming_stack,
                                             {rsp, storage("const", 0x28U, 8U)})),
         one_operation_instruction(target_name, "ram", target_entry + 1U,
                                   operation(PcodeOpcode::load, extra,
                                             {storage("const", 1U), incoming_stack}, memory_space("ram"))),
         one_operation_instruction(target_name, "ram", target_entry + 2U,
                                   operation(PcodeOpcode::int_add, receiver_address,
                                             {rcx, storage("const", 0x20U, 8U)})),
         one_operation_instruction(target_name, "ram", target_entry + 3U,
                                   operation(PcodeOpcode::load, receiver_value,
                                             {storage("const", 1U), receiver_address}, memory_space("ram"))),
         one_operation_instruction(target_name, "ram", target_entry + 4U,
                                   operation(PcodeOpcode::int_add, extra_address,
                                             {extra, storage("const", 0x40U, 8U)})),
         one_operation_instruction(target_name, "ram", target_entry + 5U,
                                   operation(PcodeOpcode::load, extra_value,
                                             {storage("const", 1U), extra_address}, memory_space("ram"))),
         one_operation_instruction(target_name, "ram", target_entry + 6U,
                                   operation(PcodeOpcode::int_add, sum, {receiver_value, extra_value})),
         one_operation_instruction(target_name, "ram", target_entry + 7U,
                                   operation(PcodeOpcode::copy, rax, {sum})),
         return_instruction(target_name, target_entry + 8U)}, profile);

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto target_graph = service.build_function(target);
    ASSERT_TRUE(target_graph);
    const auto thunk_graph = service.build_function(thunk);
    ASSERT_TRUE(thunk_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto* caller_call = find_call(**caller_graph, thunk_entry);
    ASSERT_NE(caller_call, nullptr);
    const auto tail = std::ranges::find_if((*thunk_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::tail;
    });
    ASSERT_NE(tail, (*thunk_graph)->call_boundaries.end());
    const auto tail_stack = service.resolve_call_input(
        tail->id, GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}});
    ASSERT_TRUE(tail_stack);
    ASSERT_FALSE(tail_stack->has_unresolved_remainder) << tail_stack->incomplete_reason;
    ASSERT_EQ(tail_stack->alternatives.size(), 1U);
    EXPECT_TRUE(memory_result_has_copy_constant(*tail_stack, **caller_graph, extra_pointer));
    const auto returned = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(returned);
    EXPECT_TRUE(std::ranges::any_of(returned->alternatives, [&](const auto& alternative) {
        return alternative.value.function == target.function.key && alternative.value.value_id.has_value();
    })) << returned->incomplete_reason;
    // Tail JMP forwarding has no normal return continuation, so it must remain on the tail-aware general path.
    EXPECT_FALSE(std::ranges::any_of(spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain";
    }));
    const auto target_result = find_output(**target_graph, sum);
    ASSERT_NE(target_result, (*target_graph)->values.end());
    const auto fifth_argument_load = std::ranges::find_if(
        (*target_graph)->memory_accesses, [](const auto& access) {
            return !access.is_write && access.normalized_offset == 0x28;
        });
    ASSERT_NE(fifth_argument_load, (*target_graph)->memory_accesses.end());
    const auto caller_store = std::ranges::find_if(
        (*caller_graph)->memory_accesses, [](const auto& access) { return access.is_write; });
    ASSERT_NE(caller_store, (*caller_graph)->memory_accesses.end());
    const auto caller_store_ref = GlobalDfgNodeRef{caller.function.key, (*caller_graph)->graph_version,
                                                   caller_store->operation, true};
    const auto caller_call_ref = GlobalDfgNodeRef{caller.function.key, (*caller_graph)->graph_version,
                                                  caller_call->operation, true};
    const auto tail_ref = GlobalDfgNodeRef{thunk.function.key, (*thunk_graph)->graph_version,
                                           tail->operation, true};
    const auto fifth_argument_load_ref = GlobalDfgNodeRef{target.function.key,
                                                          (*target_graph)->graph_version,
                                                          fifth_argument_load->operation, true};
    const auto backward = service.backward_slice(
        GlobalDfgSliceOrigin{target.function.key, target_result->id, false,
                             (*target_graph)->graph_version});
    // The resolved stack argument must remain connected across both the normal call and the tail transfer.
    const auto has_argument_route = [&](const GlobalDfgNodeRef& dependency,
                                        const GlobalDfgNodeRef& dependent) {
        return std::ranges::any_of(backward.edges, [&](const auto& edge) {
            return edge.dependency == dependency && edge.dependent == dependent &&
                   edge.kind == GlobalDfgEdgeKind::call_argument_binding;
        });
    };
    EXPECT_TRUE(has_argument_route(caller_store_ref, caller_call_ref));
    EXPECT_TRUE(has_argument_route(caller_call_ref, tail_ref));
    EXPECT_TRUE(has_argument_route(tail_ref, fifth_argument_load_ref));
    report::verify_function_report(
        service, "TailAdjustorThunkPreservesArgumentsAndReturnFrame",
        "A calls an adjustor thunk with an RCX subobject pointer and an explicit fifth stack argument. B subtracts "
        "0x10 from RCX and tail-branches to C. C reads both object fields, returns their sum in RAX, and consumes "
        "the original stack slot without an additional return-address push.",
        {{caller, *caller_graph, {{"register:0x8:8", "RCX"}, {"register:0x20:8", "RSP"}},
          R"c(uint64_t caller(Object *complete, Payload *extra) {
    return adjustor((char *)complete + 0x10, extra);
})c"},
         {thunk, *thunk_graph, {{"register:0x8:8", "RCX"}, {"register:0x20:8", "RSP"}},
          R"c(uint64_t adjustor(char *base_subobject) {
    return target_method(base_subobject - 0x10); // tail transfer
})c"},
         {target, *target_graph, {{"register:0x8:8", "RCX"}, {"register:0x20:8", "RSP"}},
          R"c(uint64_t target_method(Object *self, Payload *extra) {
    return self->field_0x20 + extra->field_0x40;
})c"}},
        {"The C receiver is adjusted back to the complete object before its +0x20 access.",
         "The tail boundary maps the caller's fifth argument directly to C entry RSP+0x28, with no second stack shift.",
         "The caller call-output result is supplied by C's RAX producer through the B tail transfer."},
        false, {},
        {{"B tail transfer -> C entry", target_name, GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}},
          *tail_stack, GlobalDfgNodeRef{target.function.key, (*target_graph)->graph_version,
                                        fifth_argument_load->operation, true}}},
        {{target.function.key, target_result->id, false, (*target_graph)->graph_version}});
}

/// Verifies a loop-carried callee memory update retains zero-iteration and repeated-call uncertainty within budget.
/// The back edge remains a real CFG edge, so neither an exact zero nor one increment is a sound complete answer.
TEST(GlobalDfgBoundaryIntegration, LoopCarriedCalleeMemoryUpdateRetainsZeroAndRepeatedPaths) {
    constexpr std::uint64_t driver_entry = 0x21000U;
    constexpr std::uint64_t increment_entry = 0x21100U;
    constexpr std::uint64_t counter_address = 0x12000U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto condition = storage("register", 0x90U, 1U);
    const auto old_value = storage("unique", 0x30U, 4U);
    const auto next_value = storage("unique", 0x38U, 4U);
    const auto loaded = storage("unique", 0x40U, 4U);
    const auto rax = storage("register", 0x00U, 8U);
    const std::string increment_name{"loop_memory_increment"};
    const auto increment = function_input(
        increment_name, "ram", increment_entry,
        {one_operation_instruction(increment_name, "ram", increment_entry,
                                   operation(PcodeOpcode::load, old_value,
                                             {storage("const", 1U), rcx}, memory_space("ram"))),
         one_operation_instruction(increment_name, "ram", increment_entry + 1U,
                                   operation(PcodeOpcode::int_add, next_value,
                                             {old_value, storage("const", 1U, 4U)})),
         one_operation_instruction(increment_name, "ram", increment_entry + 2U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), rcx, next_value}, memory_space("ram"))),
         return_instruction(increment_name, increment_entry + 3U)});
    const std::string driver_name{"loop_memory_driver"};
    const auto driver = function_input(
        driver_name, "ram", driver_entry,
        {one_operation_instruction(driver_name, "ram", driver_entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", counter_address, 8U),
                                              storage("const", 0U, 4U)}, memory_space("ram"))),
         one_operation_instruction(driver_name, "ram", driver_entry + 1U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", driver_entry + 3U), condition}),
                                   conditional_flow("ram", driver_entry + 3U)),
         one_operation_instruction(driver_name, "ram", driver_entry + 2U,
                                   operation(PcodeOpcode::branch, std::nullopt,
                                             {storage("const", driver_entry + 6U)}),
                                   branch_flow("ram", driver_entry + 6U)),
         one_operation_instruction(driver_name, "ram", driver_entry + 3U,
                                   operation(PcodeOpcode::copy, rcx,
                                             {storage("const", counter_address, 8U)})),
         call_instruction(driver_name, driver_entry + 4U, increment_entry),
         one_operation_instruction(driver_name, "ram", driver_entry + 5U,
                                   operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", driver_entry + 3U), condition}),
                                   conditional_flow("ram", driver_entry + 3U)),
         one_operation_instruction(driver_name, "ram", driver_entry + 6U,
                                   operation(PcodeOpcode::load, loaded,
                                             {storage("const", 1U), storage("const", counter_address, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction(driver_name, "ram", driver_entry + 7U,
                                   operation(PcodeOpcode::copy, rax, {loaded})),
         return_instruction(driver_name, driver_entry + 8U)});

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto increment_graph = service.build_function(increment);
    ASSERT_TRUE(increment_graph);
    const auto driver_graph = service.build_function(driver);
    ASSERT_TRUE(driver_graph);
    const auto* call = find_call(**driver_graph, increment_entry);
    ASSERT_NE(call, nullptr);
    const auto loaded_operation = std::ranges::find_if((*driver_graph)->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(loaded_operation, (*driver_graph)->operations.end());
    const GlobalDfgLocation counter_contents{storage("const", counter_address, 4U), true,
                                             AddressSpaceId{"ram"}};
    GlobalDfgQueryPolicy bounded_policy;
    bounded_policy.maximum_visited_states = 128U;
    const auto result = service.resolve_value_at(
        driver.function.key,
        GlobalDfgProgramPoint{loaded_operation->id, GlobalDfgPointPosition::before,
                              (*driver_graph)->graph_version},
        counter_contents, bounded_policy);
    ASSERT_TRUE(result);
    EXPECT_LE(result->visited_states, bounded_policy.maximum_visited_states);
    EXPECT_FALSE(result->alternatives.size() == 1U && has_constant(*result, 0U) &&
                 !result->has_unresolved_remainder)
        << "The zero-iteration initializer is only one feasible path when the loop condition can call the updater.";
    EXPECT_FALSE(result->alternatives.size() == 1U && has_constant(*result, 1U) &&
                 !result->has_unresolved_remainder)
        << "One call cannot stand for every repeated iteration of the same callsite.";
    EXPECT_TRUE(result->has_unresolved_remainder || result->alternatives.size() > 1U ||
                std::ranges::any_of(result->alternatives, [](const auto& alternative) {
                    return alternative.value.kind == GlobalDfgValueKind::unknown ||
                           alternative.value.kind == GlobalDfgValueKind::phi ||
                           alternative.value.kind == GlobalDfgValueKind::register_composition;
                })) << "The recurrence must retain alternatives or an explicit bounded frontier.";
    const auto loaded_value = find_output(**driver_graph, loaded);
    ASSERT_NE(loaded_value, (*driver_graph)->values.end());
    report::verify_function_report(
        service, "LoopCarriedCalleeMemoryUpdateRetainsZeroAndRepeatedPaths",
        "The driver initializes a memory counter to zero, conditionally calls an increment helper in a loop, and "
        "reloads it after the exit. The graph must preserve the zero-iteration path and a bounded repeated-update "
        "frontier instead of claiming one exact counter value.",
        {{driver, *driver_graph, {{"register:0x8:8", "RCX_counter_address"},
                                  {"register:0x90:1", "loop_condition"}},
          R"c(uint32_t loop_memory_driver(bool run) {
    uint32_t counter = 0;
    while (run) loop_memory_increment(&counter);
    return counter;
})c"},
         {increment, *increment_graph, {{"register:0x8:8", "RCX_counter_address"}},
          R"c(void loop_memory_increment(uint32_t *counter) { *counter += 1; })c"}},
        {"The queried result stays within 128 visited states.",
         "The zero-iteration initializer remains one feasible source.",
         "A repeated callee STORE remains an alternative or a documented Unknown frontier; it is never collapsed to one increment."},
        false, {}, {},
        {{driver.function.key, loaded_value->id, false, (*driver_graph)->graph_version}});
}

} // namespace recode::services::global_dfg::tests
