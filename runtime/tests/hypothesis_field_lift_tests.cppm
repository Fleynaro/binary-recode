// Module purpose: This module verifies stable field identity and proof independence when function-local memory
// observations are transferred to one explicitly nominated type subject. It exercises the hypothesis registry's
// exact-recipe validation and withdrawal closure, complementing project tests that validate durable event replay.
module;

#include <gtest/gtest.h>

export module recode.runtime.tests.hypothesis_field_lift;

import std;
import recode.core;
import recode.runtime.hypotheses.store;

namespace recode::runtime::tests {
namespace {

/// Creates a fixture proposition with the requested stable semantic identity and exact mandatory owners.
/// @param kind Versioned proposition kind used by the registry scenario.
/// @param subject Stable identity anchor for the proposition.
/// @param payload Canonical meaning bytes for this fixture record.
/// @param scope Applicability scope inherited by the proposition.
/// @param required_references Exact immutable owners that must remain applicable.
/// @return Canonical hypothesis record with its stable content-derived ID.
[[nodiscard]] core::HypothesisRecord make_lift_hypothesis(std::string kind, std::string subject, std::string payload,
                                                          const core::ScopeRef& scope,
                                                          std::vector<core::HypothesisId> required_references = {}) {
    return core::HypothesisRecord::create(
        core::HypothesisIdentity{std::move(kind), core::SubjectRef{std::move(subject)}, std::move(payload), scope,
                                 std::move(required_references)});
}

/// Adds an immutable proposition and one active proof recipe to the in-memory registry.
/// @param store Mutable hypothesis registry receiving the proposition and recipe.
/// @param record Immutable typed proposition to register.
/// @param recipe_key Stable rule key distinguishing this sufficient proof route.
/// @param premises Exact AND-premises that keep the recipe eligible.
/// @param activation_id Unique one-shot tag used by the lifecycle assertions.
/// @param scope Applicability scope under which the proof is sufficient.
/// @return Stable derivation ID, or the first typed registry diagnostic.
[[nodiscard]] core::Result<core::DerivationId>
add_lift_support(recode::runtime::hypotheses::HypothesisStore& store, const core::HypothesisRecord& record,
                 std::string recipe_key, std::vector<core::HypothesisId> premises, std::string activation_id,
                 const core::ScopeRef& scope) {
    const auto registered = store.add_hypothesis(record);
    if (!registered)
        return std::unexpected(registered.error());
    const auto derivation = store.add_derivation(
        core::DerivationRecord::create(record.id, std::move(recipe_key), std::move(premises), scope));
    if (!derivation)
        return std::unexpected(derivation.error());
    if (const auto activated = store.activate(*derivation, core::SupportActivationId{std::move(activation_id)});
        !activated)
        return std::unexpected(activated.error());
    return *derivation;
}

/// Writes one deterministic report and returns the reviewed repository baseline as canonical Markdown text.
/// @param filename Repository-relative report name, also used for the generated build-output copy.
/// @param generated_report Exact stable Markdown text assembled by the test's checked behavior.
/// @return Baseline UTF-8 text with platform newline conversion applied, or an I/O error when a path cannot be accessed.
[[nodiscard]] core::Result<std::string> compare_lift_report(std::string_view filename,
                                                            std::string_view generated_report) {
    const auto generated_directory = std::filesystem::path{RECODE_HYPOTHESIS_TEST_REPORT_DIR};
    std::error_code filesystem_error;
    std::filesystem::create_directories(generated_directory, filesystem_error);
    if (filesystem_error)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Could not create the generated hypothesis report directory"));
    const auto generated_path = generated_directory / filename;
    std::ofstream generated(generated_path, std::ios::binary | std::ios::trunc);
    if (!generated || !generated.write(generated_report.data(), static_cast<std::streamsize>(generated_report.size())))
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Could not write the generated field-lift report"));
    generated.close();

    const auto baseline_path = std::filesystem::path{RECODE_RUNTIME_TEST_SOURCE_DIR} / "reports" / filename;
    // The renderer emits LF; text mode prevents Git's Windows checkout conversion from changing the golden contract.
    std::ifstream baseline(baseline_path);
    if (!baseline)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The reviewed field-lift report baseline is missing"));
    return std::string{std::istreambuf_iterator<char>{baseline}, std::istreambuf_iterator<char>{}};
}

/// Verifies independent SameType bindings merge X and W's equal accesses into one T_ROOT field with OR support.
TEST(HypothesisStore, SameTypeLiftKeepsOneFieldAcrossIndependentDfgWithdrawal) {
    recode::runtime::hypotheses::HypothesisStore store;
    const core::ScopeRef scope{"resource:f06-lift"};
    const core::SubjectRef nominated{"type-root:T_ROOT"};
    const core::SubjectRef source_x{"type-root:X"};
    const core::SubjectRef source_w{"type-root:W"};
    const core::TypeOccurrenceRef nominated_type{nominated, core::TypeInterpretationLevel::pointee};

    const auto graph_x = make_lift_hypothesis("FunctionDfgEvidence.v1", "function:X", "dfg:X", scope);
    const auto graph_w = make_lift_hypothesis("FunctionDfgEvidence.v1", "function:W", "dfg:W", scope);
    const auto graph_x_export_a =
        add_lift_support(store, graph_x, "fixture-dfg-export.v1:X-A", {}, "X-export-A-active", scope);
    const auto graph_x_export_b =
        add_lift_support(store, graph_x, "fixture-dfg-export.v1:X-B", {}, "X-export-B-active", scope);
    const auto graph_w_export =
        add_lift_support(store, graph_w, "fixture-dfg-export.v1:W", {}, "W-export-active", scope);
    ASSERT_TRUE(graph_x_export_a) << (graph_x_export_a ? "" : graph_x_export_a.error().message);
    ASSERT_TRUE(graph_x_export_b) << (graph_x_export_b ? "" : graph_x_export_b.error().message);
    ASSERT_TRUE(graph_w_export) << (graph_w_export ? "" : graph_w_export.error().message);

    /// Builds one function-local field and a separately supported exact binding to the stable abstract root.
    /// @param subject Function-local type subject whose native access produced the field.
    /// @param label Stable X or W label used in its independent recipe and activation IDs.
    /// @param graph Exact function graph whose support owns both source observations.
    /// @return Source field and SameType proposition, or the first registry diagnostic.
    const auto make_source = [&](const core::SubjectRef& subject, std::string label,
                                 const core::HypothesisRecord& graph)
        -> core::Result<std::pair<core::HypothesisRecord, core::HypothesisRecord>> {
        const auto field = core::create_struct_field_hypothesis_record(
            core::StructFieldHypothesisPayload{
                subject, 0x20U, 4U, std::nullopt, std::nullopt, core::GuardPrecision::exact, {}},
            scope);
        if (!field)
            return std::unexpected(field.error());
        if (const auto field_proof = add_lift_support(store, *field, "fixture-field-access.v1:" + label, {graph.id},
                                                      label + "-field-active", scope);
            !field_proof)
            return std::unexpected(field_proof.error());
        const auto relation = core::create_same_type_hypothesis_record(
            core::SameTypeHypothesisPayload{core::TypeOccurrenceRef{subject, core::TypeInterpretationLevel::pointee},
                                            nominated_type},
            scope);
        if (!relation)
            return std::unexpected(relation.error());
        if (const auto binding_proof = add_lift_support(store, *relation, "fixture-type-binding.v1:" + label,
                                                        {graph.id}, label + "-binding-active", scope);
            !binding_proof)
            return std::unexpected(binding_proof.error());
        return std::pair{*field, *relation};
    };
    const auto source_x_records = make_source(source_x, "X", graph_x);
    const auto source_w_records = make_source(source_w, "W", graph_w);
    ASSERT_TRUE(source_x_records) << (source_x_records ? "" : source_x_records.error().message);
    ASSERT_TRUE(source_w_records) << (source_w_records ? "" : source_w_records.error().message);

    const auto lift_x = core::derive_struct_field_same_type_lift(
        core::StructFieldLiftEvidence{source_x_records->first, source_x_records->second, nominated});
    const auto lift_w = core::derive_struct_field_same_type_lift(
        core::StructFieldLiftEvidence{source_w_records->first, source_w_records->second, nominated});
    ASSERT_TRUE(lift_x) << (lift_x ? "" : lift_x.error().message);
    ASSERT_TRUE(lift_w) << (lift_w ? "" : lift_w.error().message);
    const auto mismatched_source = core::derive_struct_field_same_type_lift(
        core::StructFieldLiftEvidence{source_x_records->first, source_w_records->second, nominated});
    EXPECT_FALSE(mismatched_source) << "A binding for W cannot transfer a field whose immutable source belongs to X";
    EXPECT_EQ(lift_x->hypothesis.id, lift_w->hypothesis.id)
        << "Equal field meaning on one nominated subject must share an immutable identity";
    EXPECT_TRUE(lift_x->hypothesis.identity.required_references.empty())
        << "Neither source graph is a mandatory owner of the shared field";

    const auto lift_x_support = add_lift_support(store, lift_x->hypothesis, lift_x->derivation.recipe_key,
                                                 lift_x->derivation.premises, "lift-X-active", scope);
    const auto lift_w_support = add_lift_support(store, lift_w->hypothesis, lift_w->derivation.recipe_key,
                                                 lift_w->derivation.premises, "lift-W-active", scope);
    ASSERT_TRUE(lift_x_support) << (lift_x_support ? "" : lift_x_support.error().message);
    ASSERT_TRUE(lift_w_support) << (lift_w_support ? "" : lift_w_support.error().message);
    EXPECT_NE(*lift_x_support, *lift_w_support);

    // The registry is a trust boundary: a caller cannot replace the binding premise with an unrelated graph owner.
    const auto forged_lift = core::DerivationRecord::create(lift_x->hypothesis.id,
                                                            std::string{core::struct_field_same_type_lift_rule_version},
                                                            {source_x_records->first.id, graph_x.id}, scope);
    EXPECT_FALSE(store.add_derivation(forged_lift));

    core::StructFieldQueryOptions options;
    options.scope = scope;
    const core::StructFieldQueryTarget target{nominated_type};
    /// Copies a bounded field page before the temporary read lease is released.
    /// @return Stable query result from the store's current support revision.
    const auto query_fields = [&]() {
        const auto view = store.read_view();
        return view.struct_fields(target, options);
    };
    const auto before_fields = query_fields();
    ASSERT_TRUE(before_fields) << (before_fields ? "" : before_fields.error().message);
    const auto field_id = lift_x->hypothesis.id;
    const auto before_lifted =
        std::ranges::find(before_fields->fields, field_id, [](const auto& field) { return field.record.id; });
    ASSERT_NE(before_lifted, before_fields->fields.end());
    ASSERT_EQ(before_lifted->supports.size(), 2U);
    EXPECT_EQ(before_lifted->record.identity.subject, nominated);

    ASSERT_TRUE(store.withdraw(core::SupportActivationId{"X-export-A-active"}));
    const auto after_one_x_export = query_fields();
    ASSERT_TRUE(after_one_x_export) << (after_one_x_export ? "" : after_one_x_export.error().message);
    EXPECT_TRUE(std::ranges::contains(store.eligible_hypotheses(), graph_x.id))
        << "X remains eligible through its second independent graph-export recipe";
    const auto still_two_routes =
        std::ranges::find(after_one_x_export->fields, field_id, [](const auto& field) { return field.record.id; });
    ASSERT_NE(still_two_routes, after_one_x_export->fields.end());
    EXPECT_EQ(still_two_routes->supports.size(), 2U);
    EXPECT_EQ(before_lifted->supports.size(), 2U)
        << "The copied result remains unchanged after the current store advances";

    ASSERT_TRUE(store.withdraw(core::SupportActivationId{"X-export-B-active"}));
    const auto after_all_x_exports = query_fields();
    ASSERT_TRUE(after_all_x_exports) << (after_all_x_exports ? "" : after_all_x_exports.error().message);
    EXPECT_FALSE(std::ranges::contains(store.eligible_hypotheses(), graph_x.id));
    EXPECT_FALSE(std::ranges::contains(store.eligible_hypotheses(), source_x_records->first.id));
    const auto w_supported_field =
        std::ranges::find(after_all_x_exports->fields, field_id, [](const auto& field) { return field.record.id; });
    ASSERT_NE(w_supported_field, after_all_x_exports->fields.end());
    ASSERT_EQ(w_supported_field->supports.size(), 1U);
    EXPECT_EQ(w_supported_field->supports.front().derivation.id, *lift_w_support);
    EXPECT_FALSE(std::ranges::contains(store.read_view().eligible_derivations(), *lift_x_support))
        << "X's downstream activation remains in immutable history but its AND-recipe is no longer eligible";

    ASSERT_TRUE(store.withdraw(core::SupportActivationId{"W-export-active"}));
    const auto after_all_sources = query_fields();
    ASSERT_TRUE(after_all_sources) << (after_all_sources ? "" : after_all_sources.error().message);
    EXPECT_FALSE(std::ranges::contains(store.eligible_hypotheses(), field_id));
    EXPECT_TRUE(store.read_view().get(field_id)) << "An unsupported proposition remains in immutable history";
    EXPECT_FALSE(
        std::ranges::contains(after_all_sources->fields, field_id, [](const auto& field) { return field.record.id; }));
    EXPECT_EQ(w_supported_field->supports.size(), 1U)
        << "The copied result from after X withdrawal remains pinned to W's proof";

    const std::string report =
        "# F06 Independent SameType Field Support\n\n"
        "| Lifecycle state | X graph | H20 active proof routes | H20 eligible |\n"
        "|---|---|---:|---|\n"
        "| Initial | eligible, two export recipes | 2 (dX, dW) | yes |\n"
        "| One X export activation withdrawn | eligible, one export recipe | 2 (dX, dW) | yes |\n"
        "| Last X export activation withdrawn | ineligible | 1 (dW) | yes |\n"
        "| Last W export activation withdrawn | ineligible | 0 | no; immutable record retained |\n"
        "\nIndependent observations lift to one field identity on `T_ROOT`. Each recipe retains its own source field "
        "and binding relation; neither function graph is a mandatory owner of H20.\n";
    const auto expected_report = compare_lift_report("f06-independent-field-support.md", report);
    ASSERT_TRUE(expected_report) << (expected_report ? "" : expected_report.error().message);
    EXPECT_EQ(report, *expected_report);
}

} // namespace
} // namespace recode::runtime::tests
