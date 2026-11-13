// Module purpose: This integration module exercises replaceable indirect-call target epochs and unresolved
// externally constructed dispatch shapes against isolated Global DFG graphs. It verifies that each fresh Program
// Semantic Model retracts stale callee-derived support, keeps open target remainders conservative, and emits paired
// reports that distinguish observed pointer-table access patterns from proven table contents or call targets.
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
import recode.observability.telemetry;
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
using recode::services::global_dfg::tests::branch_flow;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::instruction;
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
    recode::observability::telemetry::SpanCaptureScope spans;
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
            return std::ranges::any_of(span.attributes, [](const recode::observability::telemetry::Field& field) {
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

/// Verifies that an exact read-only table path remains useful when another reaching vptr STORE names an external
/// or corrupt table address. The known body must remain a candidate, but one unsupported alternative keeps the
/// CALLIND target set open and prevents the analyzer from claiming an exhaustive Vehicle target inventory.
TEST(ClassRecoveryStaticDispatchIntegration, KnownTableAndExternalVptrAlternativeRemainOpen) {
    recode::observability::telemetry::SpanCaptureScope spans;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t dispatcher_entry = 0xe32000U;
    constexpr std::uint64_t known_method_entry = 0xe32100U;
    constexpr std::uint64_t known_table = 0x930000U;
    constexpr std::uint64_t external_table = 0xfedc0000U;
    constexpr std::uint64_t runtime_vptr_slot = 0x920000U;
    constexpr std::uint64_t known_slot = known_table + 8U;
    const std::string dispatcher_name{"fx_known_or_external_vptr_dispatch"};
    const auto vptr_slot = storage("const", runtime_vptr_slot, 8U);
    const auto branch_condition = storage("unique", dispatcher_entry + 0x100U, 1U);
    const auto loaded_vptr = storage("unique", dispatcher_entry + 0x108U, 8U);
    const auto method_slot_address = storage("unique", dispatcher_entry + 0x110U, 8U);
    const auto loaded_method = storage("unique", dispatcher_entry + 0x118U, 8U);
    constexpr auto known_table_path = dispatcher_entry + 4U;
    constexpr auto join = dispatcher_entry + 6U;

    // Both branches write the same active-object vptr slot. Only the known path has a mapped table image and exact
    // relocation; the other path deliberately stores an external address whose selected slot cannot be read.
    auto dispatcher = function_input(dispatcher_name, "ram", dispatcher_entry, {
        one_operation_instruction(dispatcher_name, "ram", dispatcher_entry,
            operation(PcodeOpcode::int_equal, branch_condition,
                      {storage("register", 0x10U, 8U), storage("const", 1U, 8U)})),
        one_operation_instruction(dispatcher_name, "ram", dispatcher_entry + 1U,
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", known_table_path, 8U), branch_condition}),
            conditional_flow("ram", known_table_path)),
        one_operation_instruction(dispatcher_name, "ram", dispatcher_entry + 2U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), vptr_slot, storage("const", external_table, 8U)},
                      memory_space("ram"))),
        one_operation_instruction(dispatcher_name, "ram", dispatcher_entry + 3U,
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", join, 8U)}),
            branch_flow("ram", join)),
        one_operation_instruction(dispatcher_name, "ram", known_table_path,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), vptr_slot, storage("const", known_table, 8U)},
                      memory_space("ram"))),
        one_operation_instruction(dispatcher_name, "ram", known_table_path + 1U,
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", join, 8U)}),
            branch_flow("ram", join)),
        instruction(dispatcher_name, Address{AddressSpaceId{"ram"}, join}, {
            operation(PcodeOpcode::load, loaded_vptr,
                      {storage("const", 1U, 8U), vptr_slot}, memory_space("ram")),
            operation(PcodeOpcode::int_add, method_slot_address,
                      {loaded_vptr, storage("const", 8U, 8U)}),
            operation(PcodeOpcode::load, loaded_method,
                      {storage("const", 1U, 8U), method_slot_address}, memory_space("ram")),
        }),
        one_operation_instruction(dispatcher_name, "ram", join + 1U,
            operation(PcodeOpcode::call_ind, std::nullopt, {loaded_method})),
        one_operation_instruction(dispatcher_name, "ram", join + 2U,
            operation(PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}), return_flow()),
    });
    dispatcher.calling_convention_profile = profile;
    auto known_method = make_target_body("fx_known_vehicle_method", known_method_entry, 0x20U, false, profile);

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto dispatcher_graph = global_dfg->build_function(dispatcher);
    const auto method_graph = global_dfg->build_function(known_method);
    ASSERT_TRUE(dispatcher_graph) << dispatcher_graph.error().message;
    ASSERT_TRUE(method_graph) << method_graph.error().message;
    ASSERT_EQ((*dispatcher_graph)->call_boundaries.size(), 1U);
    ASSERT_EQ((*dispatcher_graph)->call_boundaries.front().kind, GlobalDfgCallKind::indirect);
    ASSERT_TRUE((*dispatcher_graph)->call_boundaries.front().target_value);

    const auto image_revision = global_dfg->replace_machine_data(
        {GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, known_table},
                                    std::vector<std::uint8_t>(16U, 0U), true, false, false}},
        {{Address{AddressSpaceId{"ram"}, known_slot}, 8U,
          Address{AddressSpaceId{"ram"}, known_method_entry}, 0, GlobalDfgRelocationKind::absolute}});
    ASSERT_TRUE(image_revision) << image_revision.error().message;
    const auto model_result = semantic_service->build(*global_dfg, "s3-11-known-plus-external-vptr-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_EQ(model.indirect_call_targets.size(), 1U);
    const auto call_occurrence = find_operation_occurrence(
        model, dispatcher.function.key, (*dispatcher_graph)->call_boundaries.front().operation);
    ASSERT_TRUE(call_occurrence);
    const auto& target = model.indirect_call_targets.front();
    EXPECT_EQ(target.call_occurrence, *call_occurrence);
    ASSERT_EQ(target.candidate_entries.size(), 1U);
    EXPECT_EQ(target.candidate_entries.front(), (Address{AddressSpaceId{"ram"}, known_method_entry}));
    ASSERT_EQ(target.candidate_function_indexes.size(), 1U);
    ASSERT_LT(target.candidate_function_indexes.front(), model.functions.size());
    EXPECT_EQ(model.functions[target.candidate_function_indexes.front()].function, known_method.function.key);
    EXPECT_TRUE(target.residual_unknown)
        << "The external vptr alternative prevents the known table candidate from becoming an exhaustive set.";
    EXPECT_FALSE(target.expression_resolution_complete)
        << "The alternative external table slot has no complete machine-data/relocation proof.";
    ASSERT_EQ(target.image_read_indexes.size(), 2U)
        << "Both the exact read-only table slot and failed external slot read must remain in provenance.";
    bool found_known_relocation = false;
    bool found_external_unresolved_slot = false;
    for (const auto read_index : target.image_read_indexes) {
        ASSERT_LT(read_index, model.machine_data_reads.size());
        const auto& image_read = model.machine_data_reads[read_index];
        if (image_read.address == Address{AddressSpaceId{"ram"}, known_slot}) {
            found_known_relocation =
                image_read.resolution == SemanticMachineDataReadResolution::absolute_relocation &&
                image_read.relocation_kind == GlobalDfgRelocationKind::absolute;
        } else if (image_read.address == Address{AddressSpaceId{"ram"}, external_table + 8U}) {
            found_external_unresolved_slot =
                image_read.resolution == SemanticMachineDataReadResolution::unresolved;
        }
    }
    EXPECT_TRUE(found_known_relocation)
        << "The one known candidate must retain provenance to its exact table relocation.";
    EXPECT_TRUE(found_external_unresolved_slot)
        << "The corrupt table's unmapped slot must stay explicit as unresolved image evidence.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "call_target_residual_unknown" &&
               frontier.occurrence == std::optional<std::uint32_t>{*call_occurrence};
    })) << "The open dispatch remainder must be visible as an explicit model frontier.";
    const auto method_manifest = std::ranges::find(
        model.functions, known_method.function.key, &SemanticFunctionManifest::function);
    ASSERT_NE(method_manifest, model.functions.end());
    const auto method_function_index = static_cast<std::uint32_t>(
        std::distance(model.functions.begin(), method_manifest));
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.byte_offset == 0x20 && field.access_width_bytes == 8U && !field.is_write &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == method_function_index;
    })) << "The installed candidate body must retain its own +0x20/8 read even with an open target remainder.";

    const auto telemetry_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build" &&
               std::ranges::any_of(span.attributes, [](const recode::observability::telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.static_dispatch_candidate_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 1;
               });
    });
    ASSERT_NE(telemetry_span, spans.spans().end())
        << "The build span should summarize the one known candidate without suppressing its unknown remainder.";

    const std::vector<SemanticReportFunction> report_functions{
        {dispatcher, *dispatcher_graph,
         "struct Vehicle { void **vptr; unsigned char reserved[0x18]; unsigned long long payload_0x20; };\n"
         "extern void **runtime_active_vptr; // The fixture's single mutable vptr slot.\n"
         "extern void **vehicle_table;\n"
         "extern void **external_or_corrupt_table;\n"
         "void dispatch(Vehicle *object, unsigned long long selector) {\n"
         "    if (selector == 1) runtime_active_vptr = vehicle_table;\n"
         "    else runtime_active_vptr = external_or_corrupt_table;\n"
         "    ((void (*)(Vehicle *))runtime_active_vptr[1])(object);\n"
         "}"},
        {known_method, *method_graph,
         "void fx_known_vehicle_method(Vehicle *object) {\n"
         "    observe64(object->payload_0x20);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "S3_11KnownTableAndExternalVptrAlternativeRemainOpen",
        "One CALLIND follows an active vptr slot that has two branch-local reaching STOREs. The exact branch points to "
        "a read-only table whose +0x08 relocation names the installed Vehicle method; the other branch writes an "
        "external/corrupt table address with no mapped slot bytes. Keep the exact candidate and its receiver-field "
        "evidence, while retaining an explicit unknown remainder instead of claiming a closed Vehicle target set.",
        report_functions, model,
        {"The caller CFG contains both vptr STORE paths and a join before the vptr/table-slot LOADs.",
         "The known table's exact +0x08 relocation resolves to the sole installed method candidate.",
         "The external alternative remains unresolved and is represented by `residual_unknown` and a call frontier.",
         "The known candidate body remains installed and retains its own receiver-relative +0x20/8 read."},
        {"A known candidate does not prove that all runtime vptr values or call targets are known."},
        {"The external table address is reported as an installed function target.",
         "The CALLIND target set is exhaustive or its residual unknown flag is cleared.",
         "The unresolved branch erases the exact known table relocation or the known method field observation."},
        {},
        {{dispatcher.function.key, *(*dispatcher_graph)->call_boundaries.front().target_value,
          false, (*dispatcher_graph)->graph_version}},
        {"The raw CFG shows the branch that installs the external table and the branch that installs the known table.",
         "The call-target occurrence is the shared post-join value, so the two table alternatives cannot be mistaken "
         "for separate callsites."});
}

/// Verifies that an object arriving from outside the analyzed program retains its observed dispatch shape without
/// inventing a constructor, table address, or closed set of virtual-looking callees.
/// The two dependent LOADs expose a vfptr-like field and a table-slot access, while the open target frontier records
/// that those machine facts alone cannot identify any runtime target family.
TEST(ClassRecoveryStaticDispatchIntegration, ExternalObjectDispatchShapeRemainsUnknown) {
    recode::observability::telemetry::SpanCaptureScope spans;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t dispatcher_entry = 0xe33000U;
    const std::string dispatcher_name{"fx_external_virtual_call"};
    const auto vptr_address = storage("unique", dispatcher_entry + 0x100U, 8U);
    const auto table_slot_address = storage("unique", dispatcher_entry + 0x108U, 8U);
    const auto loaded_vptr = storage("unique", dispatcher_entry + 0x110U, 8U);
    const auto loaded_target = storage("unique", dispatcher_entry + 0x118U, 8U);

    // No constructor, constant vptr STORE, static image, or target overlay is installed: the object and its table
    // both enter as runtime state, so only the pointer dereferences and indirect transfer are machine evidence.
    auto dispatcher = function_input(dispatcher_name, "ram", dispatcher_entry, {
        one_operation_instruction(dispatcher_name, "ram", dispatcher_entry,
            operation(PcodeOpcode::int_add, vptr_address,
                      {storage("register", 0x08U, 8U), storage("const", 0U, 8U)})),
        one_operation_instruction(dispatcher_name, "ram", dispatcher_entry + 1U,
            operation(PcodeOpcode::load, loaded_vptr,
                      {storage("const", 1U, 8U), vptr_address}, memory_space("ram"))),
        one_operation_instruction(dispatcher_name, "ram", dispatcher_entry + 2U,
            operation(PcodeOpcode::int_add, table_slot_address,
                      {loaded_vptr, storage("const", 8U, 8U)})),
        one_operation_instruction(dispatcher_name, "ram", dispatcher_entry + 3U,
            operation(PcodeOpcode::load, loaded_target,
                      {storage("const", 1U, 8U), table_slot_address}, memory_space("ram"))),
        one_operation_instruction(dispatcher_name, "ram", dispatcher_entry + 4U,
            operation(PcodeOpcode::call_ind, std::nullopt,
                      {loaded_target, storage("register", 0x08U, 8U)})),
        one_operation_instruction(dispatcher_name, "ram", dispatcher_entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}), return_flow()),
    });
    dispatcher.calling_convention_profile = profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(dispatcher);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto& graph = **graph_result;
    ASSERT_EQ(graph.call_boundaries.size(), 1U);
    ASSERT_EQ(graph.call_boundaries.front().kind, GlobalDfgCallKind::indirect);
    ASSERT_TRUE(graph.call_boundaries.front().target_value);
    ASSERT_EQ(graph.memory_accesses.size(), 2U)
        << "Only the object vfptr-like slot and the table method slot are read by this fixture.";
    EXPECT_TRUE(std::ranges::none_of(graph.memory_accesses, &GlobalDfgMemoryAccess::is_write));
    EXPECT_EQ(std::ranges::count_if(graph.operations, [](const GlobalDfgOperation& item) {
        return item.low_pcode.opcode == PcodeOpcode::load;
    }), 2);
    EXPECT_EQ(std::ranges::count_if(graph.operations, [](const GlobalDfgOperation& item) {
        return item.low_pcode.opcode == PcodeOpcode::call_ind;
    }), 1);

    const auto target_snapshot = global_dfg->get_call_site_snapshot(graph.call_boundaries.front().id);
    ASSERT_TRUE(target_snapshot) << target_snapshot.error().message;
    EXPECT_TRUE(target_snapshot->targets.functions.empty());
    EXPECT_TRUE(target_snapshot->targets.entries.empty());
    EXPECT_TRUE(target_snapshot->targets.residual_unknown)
        << "The call-site contract must retain the possible runtime target family as an open alternative.";

    const auto model_result = semantic_service->build(*global_dfg, "s3-13-external-object-unknown-table-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_EQ(model.functions.size(), 1U)
        << "Only the externally supplied dispatcher body exists; there is no analyzed constructor or method body.";
    EXPECT_FALSE(model.complete);
    EXPECT_TRUE(model.machine_data_reads.empty())
        << "No static-image read is available to fabricate a table address or relocation-backed method.";
    EXPECT_TRUE(model.indirect_call_targets.empty())
        << "No candidate target row may be manufactured from a virtual-looking access pattern alone.";
    EXPECT_TRUE(model.virtual_table_metadata.empty())
        << "Unknown table bytes cannot support an ABI table schema or RTTI conclusion.";

    const auto function_manifest = std::ranges::find(
        model.functions, dispatcher.function.key, &SemanticFunctionManifest::function);
    ASSERT_NE(function_manifest, model.functions.end());
    const auto function_index = static_cast<std::uint32_t>(
        std::distance(model.functions.begin(), function_manifest));
    const auto vptr_load = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& item) {
        return item.low_pcode.opcode == PcodeOpcode::load && item.low_pcode.output == loaded_vptr;
    });
    const auto table_slot_load = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& item) {
        return item.low_pcode.opcode == PcodeOpcode::load && item.low_pcode.output == loaded_target;
    });
    ASSERT_NE(vptr_load, graph.operations.end());
    ASSERT_NE(table_slot_load, graph.operations.end());
    const auto vptr_load_occurrence = find_operation_occurrence(model, dispatcher.function.key, vptr_load->id);
    const auto table_slot_load_occurrence = find_operation_occurrence(model, dispatcher.function.key,
                                                                       table_slot_load->id);
    const auto call_occurrence = find_operation_occurrence(model, dispatcher.function.key,
                                                           graph.call_boundaries.front().operation);
    ASSERT_TRUE(vptr_load_occurrence);
    ASSERT_TRUE(table_slot_load_occurrence);
    ASSERT_TRUE(call_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.byte_offset == 0 && field.access_width_bytes == 8U && !field.is_write &&
               field.operation_occurrence == *vptr_load_occurrence;
    })) << "The externally constructed object still contributes its exact +0x00 pointer-sized read.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.byte_offset == 8 && field.access_width_bytes == 8U && !field.is_write &&
               field.operation_occurrence == *table_slot_load_occurrence;
    })) << "The table-like value contributes an exact +0x08 method-slot read without proving table identity.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.kind == SemanticTypeKind::code_pointer &&
               evidence.strength == SemanticEvidenceStrength::must &&
               evidence.provenance_occurrence == *call_occurrence;
    })) << "CALLIND establishes a code-pointer use while leaving the target address and source role unknown.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "call_target_unresolved" &&
               frontier.occurrence == std::optional<std::uint32_t>{*call_occurrence};
    })) << "An explicit call-target frontier carries the possible runtime target families forward.";

    const auto loaded_vptr_value = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
        return value.storage == std::optional<StorageLocation>{loaded_vptr} &&
               value.defining_operation == std::optional<GlobalDfgId>{vptr_load->id};
    });
    const auto loaded_target_value = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
        return value.storage == std::optional<StorageLocation>{loaded_target} &&
               value.defining_operation == std::optional<GlobalDfgId>{table_slot_load->id};
    });
    ASSERT_NE(loaded_vptr_value, graph.values.end());
    ASSERT_NE(loaded_target_value, graph.values.end());

    const std::vector<SemanticReportFunction> report_functions{
        {dispatcher, *graph_result,
         "struct fx_ExternallyConstructed {\n"
         "    unsigned long long vfptr; // observed +0x00 pointer-sized slot\n"
         "    unsigned long long state; // not accessed in this fixture\n"
         "};\n"
         "void fx_external_virtual_call(fx_ExternallyConstructed *p) {\n"
         "    unsigned long long vt = read64((unsigned long long)p + 0x00);\n"
         "    unsigned long long target = read64(vt + 0x08);\n"
         "    call_indirect_void(target, p);\n"
         "}"},
    };
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {dispatcher.function.key, loaded_vptr_value->id, false, graph.graph_version},
        {dispatcher.function.key, loaded_target_value->id, false, graph.graph_version},
    };
    verify_semantic_reports(
        *global_dfg, "S3_13ExternalObjectDispatchShapeRemainsUnknown",
        "An externally supplied object is read at +0x00, the resulting pointer is dereferenced at +0x08, and that "
        "second LOAD feeds CALLIND. The program contains no constructor, static table bytes, relocation, or installed "
        "callee, so the model must preserve the observed dispatch-shaped route while keeping every target family "
        "unknown.",
        report_functions, model,
        {"The raw graph contains the exact +0x00 object LOAD, +0x08 table-slot LOAD, and their dependency path into CALLIND.",
         "The caller target snapshot has no candidate entry and retains residual unknown.",
         "The semantic model records the +0x00 and +0x08 read observations and an unresolved CALLIND frontier."},
        {"The access pattern is compatible with virtual dispatch, but it may also describe another runtime callback table."},
        {"A constructor, concrete vptr/table constant, virtual-table ABI schema, method entry, target family, or "
         "absence of virtual typing is inferred without machine evidence."},
        {}, traversal_origins,
        {"The backward and forward slices start at both loaded pointer values and follow the raw pointer-table route.",
         "The semantic +0x08 offset belongs to a runtime dereference through the loaded +0x00 value; it is not a "
         "static image address or a proven C++ vtable slot."});
}

} // namespace recode::services::class_recovery::target_overlay_tests
