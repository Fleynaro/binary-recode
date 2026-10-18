// Module purpose: This integration module exercises replaceable indirect-call target epochs against one fixed set
// of Global DFG graphs. It verifies that each fresh Program Semantic Model retracts stale callee-derived support,
// keeps open target remainders conservative, and produces stage-specific reports for the same machine fixture.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.target_overlay_tests;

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
import global_dfg.test_support;

namespace recode::services::class_recovery::target_overlay_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Builds a callee that optionally writes the discriminator and then reads one fixed object field.
/// @param name Stable function name used only for graph identity and report explanation.
/// @param entry Machine entry address that qualifies the Low P-code body.
/// @param read_offset Object-relative byte displacement of the eight-byte observed field.
/// @param discriminator_write True when this body writes the four-byte tag value three at +0x08.
/// @param profile Established Microsoft x64 argument convention that maps the object to RCX.
/// @return ABI-profiled Low P-code body with one optional STORE, one LOAD, and a normal return.
/// @pre `profile` describes the first integer argument as an eight-byte pointer-sized RCX input.
/// @post The body carries no source-language type, field name, or class-family annotation.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput make_target_body(
    std::string name, std::uint64_t entry, std::uint64_t read_offset, bool discriminator_write,
    const recode::core::AbiCallingConventionProfile& profile) {
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto loaded_value = storage("unique", entry + 0x108U, 8U);
    std::vector<recode::core::Instruction> instructions;
    auto next = entry;
    if (discriminator_write) {
        const auto tag_address = storage("unique", entry + 0x110U, 8U);
        instructions.push_back(one_operation_instruction(
            name, "ram", next++, operation(PcodeOpcode::int_add, tag_address,
                                             {storage("register", 0x08U, 8U),
                                              storage("const", 0x08U, 8U)})));
        instructions.push_back(one_operation_instruction(
            name, "ram", next++, operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U, 8U), tag_address,
                                              storage("const", 3U, 4U)}, memory_space("ram"))));
    }
    instructions.push_back(one_operation_instruction(
        name, "ram", next++, operation(PcodeOpcode::int_add, field_address,
                                         {storage("register", 0x08U, 8U),
                                          storage("const", read_offset, 8U)})));
    instructions.push_back(one_operation_instruction(
        name, "ram", next++, operation(PcodeOpcode::load, loaded_value,
                                         {storage("const", 1U, 8U), field_address}, memory_space("ram"))));
    instructions.push_back(one_operation_instruction(
        name, "ram", next, operation(PcodeOpcode::return_op, std::nullopt,
                                      {storage("const", 0U, 8U)}), return_flow()));
    auto input = function_input(name, "ram", entry, std::move(instructions));
    input.calling_convention_profile = profile;
    return input;
}

/// Builds the sole dispatcher with a caller-established tag, a pre-call guard, one indirect call, and a post-call field read.
/// @param entry Dispatcher entry used to qualify its graph-local temporary identities.
/// @param profile Established calling convention for RCX object and RDX code-pointer inputs.
/// @return Machine input containing one unresolved-at-ingestion CALLIND between the tag guard and the +0x00 field read.
/// @pre The caller and all callees use the same function-pointer address space and ABI profile.
/// @post No call-target facts are embedded in the local graph; each test stage supplies a separate query overlay.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput make_dispatcher(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"fx_dynamic_action_dispatch"};
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto id_address = storage("unique", entry + 0x108U, 8U);
    const auto id_value = storage("unique", entry + 0x118U, 8U);
    const auto tag_value = storage("unique", entry + 0x120U, 4U);
    const auto condition = storage("unique", entry + 0x128U, 1U);
    const auto call_block = entry + 7U;
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::copy, storage("register", 0x38U, 8U),
                      {storage("register", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, tag_address,
                      {storage("register", 0x38U, 8U), storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), tag_address, storage("const", 3U, 4U)}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::load, tag_value,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::int_equal, condition,
                      {tag_value, storage("const", 3U, 4U)})),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", call_block, 8U), condition}),
            conditional_flow("ram", call_block)),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}), return_flow()),
        one_operation_instruction(name, "ram", call_block,
            operation(PcodeOpcode::call_ind, std::nullopt, {storage("register", 0x10U, 8U)})),
        one_operation_instruction(name, "ram", call_block + 1U,
            operation(PcodeOpcode::int_add, id_address,
                      {storage("register", 0x38U, 8U), storage("const", 0U, 8U)})),
        one_operation_instruction(name, "ram", call_block + 2U,
            operation(PcodeOpcode::load, id_value,
                      {storage("const", 1U, 8U), id_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", call_block + 3U,
            operation(PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    GlobalDfgMachineEffectProfile effects;
    effects.id = "s3-1-dispatcher-x64-effects-v1";
    effects.preserved_storage = profile.callee_preserved_registers;
    effects.convention_is_established = true;
    input.effect_profile = std::move(effects);
    return input;
}

/// Resolves one operation occurrence while respecting per-function graph-local ID namespaces.
/// @param model Immutable semantic generation under test.
/// @param function Exact function key owning the local operation.
/// @param operation Graph-local operation identity retained by the installed immutable graph.
/// @return Dense model occurrence index, or no value if the operation was not indexed.
/// @pre `operation` is an operation ID from the graph identified by `function`.
/// @post A result is safe to compare with call-boundary and field-provenance handles in this model only.
[[nodiscard]] std::optional<std::uint32_t> find_operation_occurrence(
    const ProgramSemanticModel& model, const recode::core::FunctionKey& function,
    GlobalDfgId operation) {
    const auto function_manifest = std::ranges::find(model.functions, function,
                                                      &SemanticFunctionManifest::function);
    if (function_manifest == model.functions.end())
        return std::nullopt;
    const auto function_index = static_cast<std::uint32_t>(function_manifest - model.functions.begin());
    const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
        return candidate.function_index == function_index && candidate.kind == SemanticNodeKind::operation &&
               candidate.local_id == operation;
    });
    return occurrence == model.occurrences.end()
        ? std::nullopt : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
}

/// Verifies the S3.1 add, widen, replace, close, shrink, and retract target-overlay sequence.
/// Every stage builds a new semantic model from the same four installed local graphs and writes a paired report that
/// exposes target-specific call bindings, field projections, discriminator certainty, and open-effect frontiers.
TEST(ClassRecoveryTargetOverlayIntegration, TargetMutationEpochsRetractStaleSupportOnFixedGraphs) {
    recode::runtime::telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t dispatcher_entry = 0xe31000U;
    constexpr std::uint64_t action_a_entry = 0xe31100U;
    constexpr std::uint64_t action_b_entry = 0xe31200U;
    constexpr std::uint64_t action_c_entry = 0xe31300U;
    auto dispatcher = make_dispatcher(dispatcher_entry, profile);
    auto action_a = make_target_body("fx_action_A", action_a_entry, 0x10U, false, profile);
    auto action_b = make_target_body("fx_action_B", action_b_entry, 0x18U, false, profile);
    auto action_c = make_target_body("fx_action_C", action_c_entry, 0x10U, true, profile);
    const auto dispatcher_graph = global_dfg->build_function(dispatcher);
    const auto action_a_graph = global_dfg->build_function(action_a);
    const auto action_b_graph = global_dfg->build_function(action_b);
    const auto action_c_graph = global_dfg->build_function(action_c);
    ASSERT_TRUE(dispatcher_graph) << dispatcher_graph.error().message;
    ASSERT_TRUE(action_a_graph) << action_a_graph.error().message;
    ASSERT_TRUE(action_b_graph) << action_b_graph.error().message;
    ASSERT_TRUE(action_c_graph) << action_c_graph.error().message;
    ASSERT_EQ((*dispatcher_graph)->call_boundaries.size(), 1U);
    ASSERT_EQ((*dispatcher_graph)->call_boundaries.front().kind, GlobalDfgCallKind::indirect);
    const auto call_site = (*dispatcher_graph)->call_boundaries.front().id;
    const auto call_operation = (*dispatcher_graph)->call_boundaries.front().operation;
    ASSERT_TRUE((*dispatcher_graph)->call_boundaries.front().target_value);

    const auto initial_inventory = global_dfg->get_function_inventory_snapshot();
    const auto original_graph_revisions = std::array{
        (*dispatcher_graph)->graph_version, (*action_a_graph)->graph_version,
        (*action_b_graph)->graph_version, (*action_c_graph)->graph_version};
    const std::array<std::string_view, 7> stage_names{
        "T0_Unknown", "T1_ActionA", "T2_ActionAAndB", "T3_ActionBAndCOpen",
        "T4_ActionBAndCClosed", "T5_ActionBOnly", "T6_UnknownAgain"};
    const std::array<std::vector<recode::core::FunctionKey>, 7> stage_targets{{
        {}, {action_a.function.key}, {action_a.function.key, action_b.function.key},
        {action_b.function.key, action_c.function.key}, {action_b.function.key, action_c.function.key},
        {action_b.function.key}, {}}};
    const std::array<bool, 7> stage_residuals{true, true, true, true, false, false, true};
    const std::array<std::string, 7> expected_descriptions{
        "T0 begins with no known candidate and an open remainder.",
        "T1 adds action_A; only its +0x10 field is projected through the call.",
        "T2 adds action_B while preserving action_A support and adding +0x18.",
        "T3 removes action_A and adds action_C; its call binding and write/read body evidence replace A's target support, but the open remainder prevents a must-current tag.",
        "T4 closes the same {action_B, action_C} set; both preserve or write kind=3, so the pre-call kind guard remains valid for the post-call id read.",
        "T5 removes action_C; its write and +0x10 read disappear while action_B's +0x18 read remains and the caller-established tag is preserved.",
        "T6 retracts every candidate and reopens the residual; target-only projections disappear and no current-tag proof survives."};
    std::vector<std::string> model_identities;
    const std::vector<SemanticReportFunction> report_functions{
        {dispatcher, *dispatcher_graph,
         "struct fx_ActionCtx { unsigned long long id; unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };\n"
         "void fx_dynamic_action_dispatch(fx_ActionCtx *p, void (*fn)(fx_ActionCtx *)) {\n"
         "    ActionCtx *saved_p = p;\n"
         "    saved_p->kind = 3;\n"
         "    if (saved_p->kind == 3) {\n"
         "        fn(p); // One static CALLIND; targets change only in the query-local overlay.\n"
         "        observe64(saved_p->id);\n"
         "    }\n"
         "}"},
        {action_a, *action_a_graph,
         "void fx_action_A(fx_ActionCtx *p) { observe64(p->a); }"},
        {action_b, *action_b_graph,
         "void fx_action_B(fx_ActionCtx *p) { observe64(p->b); }"},
        {action_c, *action_c_graph,
         "void fx_action_C(fx_ActionCtx *p) { p->kind = 3; observe64(p->a); }"}};

    for (std::size_t stage = 0; stage < stage_names.size(); ++stage) {
        ClassRecoveryBuildPolicy policy;
        policy.initial_analysis_call_targets.push_back(GlobalDfgAnalysisCallTargetFact{
            call_site, stage_targets[stage], {}, stage_residuals[stage]});
        const auto previous_span_count = spans.spans().size();
        const auto model_result = service->build(
            *global_dfg, "s3-1-target-mutation-epochs-v1", policy);
        ASSERT_TRUE(model_result) << model_result.error().message << " at " << stage_names[stage];
        const auto& model = **model_result;
        model_identities.push_back(model.model_id);
        EXPECT_EQ(model.target_snapshot_version, initial_inventory.target_snapshot_version)
            << "Overlay replacement is analysis input and must not mutate Global DFG target state.";
        EXPECT_EQ((*dispatcher_graph)->graph_version, original_graph_revisions[0]);
        EXPECT_EQ((*action_a_graph)->graph_version, original_graph_revisions[1]);
        EXPECT_EQ((*action_b_graph)->graph_version, original_graph_revisions[2]);
        EXPECT_EQ((*action_c_graph)->graph_version, original_graph_revisions[3]);

        const auto dispatch_occurrence = find_operation_occurrence(model, dispatcher.function.key, call_operation);
        ASSERT_TRUE(dispatch_occurrence) << "The fixed dispatcher CALLIND must be indexed in every epoch.";
        const auto target_fact = std::ranges::find(model.indirect_call_targets, *dispatch_occurrence,
                                                    &SemanticIndirectCallTargetFact::call_occurrence);
        ASSERT_NE(target_fact, model.indirect_call_targets.end()) << stage_names[stage];
        EXPECT_EQ(target_fact->residual_unknown, stage_residuals[stage]) << stage_names[stage];
        EXPECT_EQ(target_fact->candidate_function_indexes.size(), stage_targets[stage].size()) << stage_names[stage];
        using FunctionIdentity = std::tuple<std::string, std::uint64_t, std::string>;
        std::set<FunctionIdentity> actual_targets;
        for (const auto function_index : target_fact->candidate_function_indexes) {
            ASSERT_LT(function_index, model.functions.size());
            const auto& target = model.functions[function_index].function;
            actual_targets.emplace(target.entry.space.name(), target.entry.offset, target.entity.value());
        }
        std::set<FunctionIdentity> expected_targets;
        for (const auto& target : stage_targets[stage])
            expected_targets.emplace(target.entry.space.name(), target.entry.offset, target.entity.value());
        EXPECT_EQ(actual_targets, expected_targets) << stage_names[stage];

        // With a zero-displacement receiver, callee observations remain owned by their local object roots. The
        // call-argument relation is the contextual evidence that must follow target replacement in this fixture.
        std::set<FunctionIdentity> bound_argument_targets;
        for (const auto& relation : model.relations) {
            if (relation.kind != SemanticRelationKind::call_argument ||
                relation.boundary_occurrence != dispatch_occurrence ||
                relation.destination_occurrence >= model.occurrences.size())
                continue;
            const auto function_index = model.occurrences[relation.destination_occurrence].function_index;
            if (function_index >= model.functions.size())
                continue;
            const auto& target = model.functions[function_index].function;
            bound_argument_targets.emplace(target.entry.space.name(), target.entry.offset, target.entity.value());
        }
        EXPECT_EQ(bound_argument_targets, expected_targets)
            << "Only selected candidates receive contextual argument bindings at " << stage_names[stage];
        const auto id_load = std::ranges::find_if((*dispatcher_graph)->memory_accesses,
            [](const GlobalDfgMemoryAccess& access) {
                return !access.is_write && access.normalized_offset == std::optional<std::int64_t>{0} &&
                       access.size_bytes == 8U;
            });
        ASSERT_NE(id_load, (*dispatcher_graph)->memory_accesses.end());
        const auto id_load_occurrence = find_operation_occurrence(model, dispatcher.function.key, id_load->operation);
        ASSERT_TRUE(id_load_occurrence);
        EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
            return field.byte_offset == 0 && !field.is_write &&
                   field.operation_occurrence == *id_load_occurrence;
        })) << "The dispatcher's independent +0x00 read remains present at every stage.";

        // The guarded +0x00 read asks Global DFG for the current +0x08 discriminator at this exact access point.
        const bool must_current_kind_three = std::ranges::any_of(model.memory_state_facts,
            [&](const SemanticMemoryStateFact& state) {
                return state.access_operation_occurrence == *id_load_occurrence && state.byte_offset == 8 &&
                       state.complete && state.strength == SemanticEvidenceStrength::must &&
                       !state.alternatives.empty() &&
                       std::ranges::all_of(state.alternatives, [](const SemanticMemoryStateAlternative& alternative) {
                           // Each route is an OR alternative and can individually be only `may`; the complete
                           // enclosing state fact carries the must-current proof when every route agrees.
                           return alternative.constant_value == std::optional<std::uint64_t>{3U};
                       });
            });
        if (stage_residuals[stage]) {
            EXPECT_FALSE(must_current_kind_three)
                << "An open target remainder cannot establish the post-call must-current tag at "
                << stage_names[stage];
        } else {
            EXPECT_TRUE(must_current_kind_three)
                << "Every closed candidate either preserves or writes kind=3 at " << stage_names[stage];
        }
        if (stage == 3U)
            EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
                return field.byte_offset == 8 && field.is_write && field.access_width_bytes == 4U;
            })) << "The action_C mutator becomes visible in T3 even while its target set remains open.";
        const auto first_new_span = spans.spans().begin() + static_cast<std::ptrdiff_t>(previous_span_count);
        const auto call_target_span = std::ranges::find_if(first_new_span, spans.spans().end(), [&](const auto& span) {
            if (span.name != "class_recovery.build")
                return false;
            return std::ranges::any_of(span.attributes, [](const recode::runtime::telemetry::Field& field) {
                return field.key == "class_recovery.seeded_call_target_site_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 1;
            });
        });
        ASSERT_NE(call_target_span, spans.spans().end()) << "Each seeded build records its target-overlay boundary.";

        const auto report_name = std::string{"S3_1TargetMutationEpoch"} + std::to_string(stage) + "_" +
                                 std::string{stage_names[stage]};
        verify_semantic_reports(
            *global_dfg, report_name,
            "S3.1 stage " + std::string{stage_names[stage]} + ": " + expected_descriptions[stage] +
                " The four canonical local graphs and their revisions are fixed; only the immutable analysis target "
                "overlay changes between fresh model generations.",
            report_functions, model,
            {"The model records exactly the installed target candidates for this stage.",
             "The independent caller read at +0x00 remains present across all seven overlay revisions."},
            {stage_residuals[stage] ? "The target row has an open residual alternative."
                                    : "The target row is closed and every selected body is indexed."},
            {"A removed candidate's call-projected fields or discriminator write survive into a later stage.",
             "An open residual is treated as proof that the current discriminator is exactly three."},
            {}, {{dispatcher.function.key, *(*dispatcher_graph)->call_boundaries.front().target_value,
                  false, (*dispatcher_graph)->graph_version}},
            {"This report stage uses the same fixed CALLIND operation and local graph revisions as every other S3.1 stage.",
             "The semantic target row and projected field evidence are rebuilt from this stage's query-local overlay."});

        if (stage == 4U) {
            const auto encoded = service->encode_snapshot(model);
            ASSERT_TRUE(encoded) << encoded.error().message;
            const auto decoded = service->decode_snapshot(*encoded);
            ASSERT_TRUE(decoded) << decoded.error().message;
            const auto decoded_target = std::ranges::find((*decoded)->indirect_call_targets,
                *dispatch_occurrence, &SemanticIndirectCallTargetFact::call_occurrence);
            ASSERT_NE(decoded_target, (*decoded)->indirect_call_targets.end());
            EXPECT_EQ(decoded_target->candidate_entries, target_fact->candidate_entries);
            EXPECT_EQ(decoded_target->candidate_function_indexes, target_fact->candidate_function_indexes);
            EXPECT_EQ(decoded_target->residual_unknown, target_fact->residual_unknown)
                << "The current snapshot schema must preserve the target outcome produced by the closed overlay.";
        }
    }
    EXPECT_EQ(model_identities.size(), stage_names.size());
    EXPECT_EQ(model_identities.front(), model_identities.back())
        << "T0 and T6 have identical final semantic facts, even though they are separate overlay epochs.";
    const std::set<std::string> unique_model_identities(model_identities.begin(), model_identities.end());
    EXPECT_EQ(unique_model_identities.size(), 6U)
        << "Distinct final semantic facts must have distinct content identities; repeated final facts may reuse one ID.";
    const auto final_inventory = global_dfg->get_function_inventory_snapshot();
    EXPECT_EQ(final_inventory.target_snapshot_version, initial_inventory.target_snapshot_version);
    EXPECT_EQ(final_inventory.functions.size(), initial_inventory.functions.size());
}

} // namespace recode::services::class_recovery::target_overlay_tests
