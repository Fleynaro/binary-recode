// Module purpose: This integration module isolates shared-callee memory-route regressions from the main Class Recovery
// suite. It verifies that identical STORE/value/context facts remain distinct when separate guarded callsites reach
// one joined access, and writes paired semantic and raw Global DFG reports for the exact invocation routes.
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
import recode.runtime.telemetry;
import recode.service.class_recovery;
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
using recode::services::class_recovery::tests::verify_semantic_reports;
namespace telemetry = recode::runtime::telemetry;

/// Finds a graph operation by opcode for machine-only fixture assertions.
/// @param graph Immutable graph produced from the fixture's Low P-code.
/// @param opcode Required machine operation kind.
/// @return Matching operation pointer, or null when the graph does not contain the operation.
[[nodiscard]] const GlobalDfgOperation* find_graph_operation(
    const GlobalDfgLocalGraph& graph, PcodeOpcode opcode) {
    const auto found = std::ranges::find_if(graph.operations, [opcode](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == opcode;
    });
    return found == graph.operations.end() ? nullptr : &*found;
}

/// Maps one function-local graph identity to its durable semantic-model occurrence.
/// @param model Published model that owns the occurrence table.
/// @param function Exact function identity whose local graph contains the requested node.
/// @param kind Value or operation identity namespace.
/// @param local_id Graph-local identity assigned by Global DFG.
/// @return Dense occurrence index, or no value if the node was not indexed.
[[nodiscard]] std::optional<std::uint32_t> find_model_occurrence(
    const ProgramSemanticModel& model, const recode::core::FunctionKey& function,
    SemanticNodeKind kind, GlobalDfgId local_id) {
    const auto manifest = std::ranges::find_if(model.functions, [&](const SemanticFunctionManifest& candidate) {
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
/// Builds a caller with two mutually exclusive sites that invoke one relay and one discriminator writer.
/// @param caller_entry Stable caller code address used to scope local SSA and operation identities.
/// @param relay_entry Direct relay address embedded in both caller CALL operations.
/// @param writer_entry Direct writer address embedded in the relay CALL operation.
/// @param profile Established ABI profile used to preserve the object base through both call boundaries.
/// @return Caller, relay, and writer bodies that converge on one payload LOAD after either callsite writes the tag.
/// @pre The caller's two branches are complete and both direct call targets are installed before semantic analysis.
/// @post Each branch reaches the same payload access but carries a distinct exact invocation route to one STORE.
[[nodiscard]] std::tuple<GlobalDfgFunctionInput, GlobalDfgFunctionInput, GlobalDfgFunctionInput>
guarded_shared_callee_memory_state_fixture(
    std::uint64_t caller_entry, std::uint64_t relay_entry, std::uint64_t writer_entry,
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
    const auto discriminator_address = storage("unique", caller_entry + 0x100U, 8U);
    const auto discriminator = storage("unique", caller_entry + 0x108U, 4U);
    const auto condition = storage("unique", caller_entry + 0x10cU, 1U);
    const auto payload_address = storage("unique", caller_entry + 0x110U, 8U);
    const auto payload = storage("unique", caller_entry + 0x118U, 4U);
    const auto false_call = caller_entry + 1U;
    const auto true_call = caller_entry + 4U;
    const auto join = caller_entry + 8U;

    auto caller = function_input(caller_name, "ram", caller_entry, {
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
        one_operation_instruction(caller_name, "ram", false_call,
            operation(recode::core::PcodeOpcode::call, std::nullopt,
                      {storage("const", relay_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, relay_entry},
                                   std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 2U,
            operation(recode::core::PcodeOpcode::branch, std::nullopt, {storage("const", join, 8U)}),
            branch_flow("ram", join)),
        one_operation_instruction(caller_name, "ram", true_call,
            operation(recode::core::PcodeOpcode::call, std::nullopt,
                      {storage("const", relay_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, relay_entry},
                                   std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(recode::core::PcodeOpcode::branch, std::nullopt, {storage("const", join, 8U)}),
            branch_flow("ram", join)),
        instruction(caller_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, join}, {
            operation(recode::core::PcodeOpcode::int_add, payload_address,
                      {object, storage("const", 0x10U, 8U)}),
            operation(recode::core::PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {payload}),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    auto relay = function_input(relay_name, "ram", relay_entry, {
        one_operation_instruction(relay_name, "ram", relay_entry,
            operation(recode::core::PcodeOpcode::call, std::nullopt,
                      {storage("const", writer_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry},
                                   std::nullopt, true, false}),
        one_operation_instruction(relay_name, "ram", relay_entry + 1U,
            operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}), return_flow()),
    });
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);
    auto writer = function_input(writer_name, "ram", writer_entry, {
        instruction(writer_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, writer_entry}, {
            operation(recode::core::PcodeOpcode::int_add, writer_address,
                      {rcx, storage("const", 4U, 8U)}),
            operation(recode::core::PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_address, storage("const", 2U, 4U)},
                      memory_space("ram")),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    caller.calling_convention_profile = profile;
    relay.calling_convention_profile = profile;
    writer.calling_convention_profile = profile;
    recode::core::contracts::GlobalDfgMachineEffectProfile caller_effect_profile;
    caller_effect_profile.id = "test.msvc_x64.rdi_preserved.v1";
    caller_effect_profile.return_address_size = 8U;
    caller_effect_profile.stack_pointer = storage("register", 0x20U, 8U);
    caller_effect_profile.preserved_storage = {object};
    caller_effect_profile.volatile_storage = {
        storage("register", 0x00U, 8U), storage("register", 0x08U, 8U),
        storage("register", 0x10U, 8U), storage("register", 0x40U, 8U),
        storage("register", 0x48U, 8U)};
    caller_effect_profile.convention_is_established = true;
    caller.effect_profile = std::move(caller_effect_profile);
    return {std::move(caller), std::move(relay), std::move(writer)};
}


/// Verifies a shared writer's one STORE remains associated with both guarded callsites that reach a joined read.
/// The two branches use the same callee, store the same value, and meet at one payload LOAD, so only the invocation
/// route distinguishes their memory evidence after local STORE/value/context fields have been compared.
TEST(ClassRecoveryMemoryStateIntegration, KeepsSiblingCallRoutesToSharedStoreDistinct) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t caller_entry = 0x81e000U;
    constexpr std::uint64_t relay_entry = 0x81e800U;
    constexpr std::uint64_t writer_entry = 0x81f000U;
    auto [caller, relay, writer] = guarded_shared_callee_memory_state_fixture(
        caller_entry, relay_entry, writer_entry, **profile_result);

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
    const auto payload_occurrence = find_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, payload_access->operation);
    ASSERT_TRUE(payload_occurrence);
    const auto state_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *payload_occurrence;
        });
    ASSERT_NE(state_fact, model.memory_state_facts.end());
    const auto writer_store_occurrence = find_model_occurrence(
        model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
    ASSERT_TRUE(writer_store_occurrence);

    std::set<std::uint32_t> semantic_call_sites;
    std::set<std::uint32_t> semantic_caller_contexts;
    std::set<std::string> semantic_guards;
    std::size_t matching_alternative_count{};
    for (const auto& alternative : state_fact->alternatives) {
        if (alternative.source_operation_occurrence != *writer_store_occurrence)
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
    }
    EXPECT_EQ(matching_alternative_count, 2U)
        << "Equal STORE/value/context facts with different invocation bindings must remain separate alternatives.";
    EXPECT_EQ(semantic_call_sites.size(), 2U);
    EXPECT_EQ(semantic_caller_contexts.size(), 2U)
        << "The two mutually exclusive callsites must retain distinct typed caller CFG contexts.";
    EXPECT_EQ(semantic_guards.size(), 2U);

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
        if (alternative.source_operation_occurrence != *writer_store_occurrence)
            continue;
        const auto decoded_alternative = std::ranges::find_if(
            decoded_fact->alternatives, [&](const SemanticMemoryStateAlternative& candidate) {
                return candidate.source_operation_occurrence == alternative.source_operation_occurrence &&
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
    }
    EXPECT_EQ(std::ranges::count_if(decoded_fact->alternatives, [&](const auto& alternative) {
        return alternative.source_operation_occurrence == *writer_store_occurrence &&
               alternative.invocation_routes.size() == 2U;
    }), 2U) << "Snapshot round-trip must retain both exact routes to the shared STORE.";

    // Reject a corrupted context handle instead of letting a route point into another or nonexistent function scope.
    auto invalid_context_snapshot = *encoded;
    const auto context_property = invalid_context_snapshot.find("\"caller_context\":");
    ASSERT_NE(context_property, std::string::npos);
    const auto context_value_begin = context_property + std::string_view{"\"caller_context\":"}.size();
    const auto context_value_end = invalid_context_snapshot.find_first_of(",}", context_value_begin);
    ASSERT_NE(context_value_end, std::string::npos);
    invalid_context_snapshot.replace(context_value_begin, context_value_end - context_value_begin, "4294967295");
    EXPECT_FALSE(service->decode_snapshot(invalid_context_snapshot));

    verify_semantic_reports(
        *global_dfg, "GuardedSharedCalleeCallsiteMemoryRoutesRemainDistinct",
        "Mutually exclusive caller branches invoke the same relay and writer, which stores the same discriminator "
        "value on both routes. After the join, one payload LOAD must keep both exact caller guards and callsites.",
        {{caller, caller_graph,
          "struct GuardedRecord { unsigned int type; unsigned int padding; unsigned int payload; };\n"
          "unsigned int read_after_either(GuardedRecord *p) {\n"
          "    if (p->type == 1) relay_update(p); else relay_update(p);\n"
          "    return p->payload;\n"
          "}"},
         {relay, relay_graph, "void relay_update(GuardedRecord *p) { update_type(p); }"},
         {writer, writer_graph, "void update_type(GuardedRecord *p) { p->type = 2; }"}},
        model,
        {"Both callsite routes point to one static writer STORE and remain separately queryable after the join.",
         "The two invocation guards retain their distinct caller branch conditions and address substitutions."},
        {},
        {"Equal source STORE identity does not collapse different invocation routes.",
         "The shared writer is not reported as one unconditional caller-memory fact."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.memory_state_invocation_route_count" &&
                       std::holds_alternative<std::int64_t>(attribute.value) &&
                       std::get<std::int64_t>(attribute.value) >= 4;
            });
    })) << "The aggregate span counts both call hops on each retained route.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.memory_state_invocation_typed_context_count" &&
                       std::holds_alternative<std::int64_t>(attribute.value) &&
                       std::get<std::int64_t>(attribute.value) >= 4;
            });
    })) << "Aggregate telemetry counts typed caller contexts without recording high-cardinality IDs.";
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
    auto [caller, relay, writer] = guarded_shared_callee_memory_state_fixture(
        caller_entry, relay_entry, writer_entry, **profile_result);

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
    const auto payload_occurrence = find_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, payload_access->operation);
    ASSERT_TRUE(payload_occurrence);
    const auto writer_store_occurrence = find_model_occurrence(
        model, writer.function.key, SemanticNodeKind::operation, writer_store->id);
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
        if (alternative.source_operation_occurrence != *writer_store_occurrence)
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
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& attribute) {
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
        return alternative.source_operation_occurrence == *writer_store_occurrence &&
               alternative.strength == SemanticEvidenceStrength::may &&
               alternative.invocation_routes.size() == 2U;
    }), 2U) << "Snapshot reconstruction must retain known routes and their incomplete certainty.";

    verify_semantic_reports(
        *global_dfg, "KnownAndResidualSharedCalleeMemoryRoutesRemainOpen",
        "Two guarded caller branches reach a known writer through one relay, but the relay also has an unresolved "
        "target. The exact writer STORE remains visible on both routes while the current state stays incomplete.",
        {{caller, caller_graph,
          "struct GuardedRecord { unsigned int type; unsigned int padding; unsigned int payload; };\n"
          "unsigned int read_after_unknown_target(GuardedRecord *p) {\n"
          "    if (p->type == 1) relay_update(p); else relay_update(p);\n"
          "    return p->payload;\n"
          "}"},
         {relay, relay_graph, "void relay_update(GuardedRecord *p) { update_type(p); /* one target unresolved */ }"},
         {writer, writer_graph, "void update_type(GuardedRecord *p) { p->type = 2; }"}},
        model,
        {"Both known caller callsites preserve a separate exact route to the shared writer STORE.",
         "Known route guards and full-width object substitutions survive beside an unresolved target."},
        {"The joined current-state fact remains MAY and incomplete because the relay has a residual target."},
        {"A known candidate suppresses the residual unknown alternative or makes the STORE unconditional."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}


} // namespace recode::services::class_recovery::memory_state_route_tests
