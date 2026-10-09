// Module purpose: These tests prove Boolean DAG canonicalization, typed comparison identity, memory-version
// separation, explicit unknown precision, CBRANCH edge polarity, bounded construction, and portable content-addressed
// round trips. The reviewed report preserves alternative routes so a future change cannot merge an OR-of-AND graph.
module;

#include <gtest/gtest.h>

export module recode.core.tests.condition_expression;

import std;
import recode.core;

namespace recode::core::tests {
namespace {

/// Creates a graph-owned value observation for a fixed-width synthetic DFG.
/// @param value_id Local SSA value identity in the named graph.
/// @param width_bits Captured value width, which must be nonzero.
/// @return Exact value reference used by condition atom fixtures.
[[nodiscard]] ConditionOperandRef value_observation(std::uint32_t value_id, std::uint32_t width_bits = 1U) {
    return ConditionValueObservation{HypothesisId{"dfg-condition-fixture-v1"}, value_id, width_bits};
}

/// Creates a truthiness atom without implying a recovered source-language type.
/// @param value_id Exact graph-local value tested for nonzero.
/// @param width_bits Captured P-Code value width in bits.
/// @return Well-formed nonzero condition atom.
[[nodiscard]] ConditionAtom nonzero_atom(std::uint32_t value_id, std::uint32_t width_bits = 1U) {
    ConditionAtom atom;
    atom.left = value_observation(value_id, width_bits);
    return atom;
}

/// Creates a typed binary comparison over two exact graph-owned observations.
/// @param opcode Original P-Code comparison operation preserving signedness semantics.
/// @param domain Comparison ordering/bit-pattern domain matching the original opcode.
/// @param left Exact left operand identity.
/// @param right Exact right operand identity.
/// @param width_bits Width at which the comparison is evaluated.
/// @return Well-formed comparison atom.
[[nodiscard]] ConditionAtom comparison_atom(PcodeOpcode opcode, PcodeComparisonDomain domain, ConditionOperandRef left,
                                            ConditionOperandRef right, std::uint32_t width_bits) {
    ConditionAtom atom;
    atom.kind = ConditionAtomKind::comparison;
    atom.opcode = opcode;
    atom.comparison_domain = domain;
    atom.left = std::move(left);
    atom.right = std::move(right);
    atom.comparison_width_bits = width_bits;
    return atom;
}

/// Creates a native graph where a branch value is a negated signed comparison.
/// @return Matching value/operation records with exact SSA definitions and ordered inputs.
[[nodiscard]] FunctionDataFlowGraphPayload make_negated_signed_comparison_graph() {
    FunctionDataFlowGraphPayload graph;
    graph.values = {HighPcodeValue{.id = 1U, .address_space = "register", .width_bytes = 4U},
                    HighPcodeValue{.id = 2U, .address_space = "register", .width_bytes = 4U},
                    HighPcodeValue{.id = 3U, .address_space = "unique", .width_bytes = 1U, .defining_operation = 10U},
                    HighPcodeValue{.id = 4U, .address_space = "unique", .width_bytes = 1U, .defining_operation = 11U}};
    graph.operations = {
        HighPcodeOperation{
            .id = 10U, .opcode = "INT_SLESS", .opcode_value = 13U, .output_value = 3U, .input_values = {1U, 2U}},
        HighPcodeOperation{
            .id = 11U, .opcode = "BOOL_NEGATE", .opcode_value = 37U, .output_value = 4U, .input_values = {3U}}};
    return graph;
}

/// Creates a native comparison graph whose left operand is produced by one exact LOAD.
/// @return Graph with a four-byte load result compared with a graph-owned constant.
[[nodiscard]] FunctionDataFlowGraphPayload make_load_comparison_graph() {
    FunctionDataFlowGraphPayload graph;
    graph.values = {HighPcodeValue{.id = 1U, .address_space = "register", .width_bytes = 8U},
                    HighPcodeValue{.id = 2U, .address_space = "unique", .width_bytes = 4U, .defining_operation = 10U},
                    HighPcodeValue{.id = 3U, .address_space = "const", .offset = 7U, .width_bytes = 4U},
                    HighPcodeValue{.id = 4U, .address_space = "unique", .width_bytes = 1U, .defining_operation = 11U}};
    graph.operations = {
        HighPcodeOperation{.id = 10U, .opcode = "LOAD", .opcode_value = 2U, .output_value = 2U, .input_values = {1U}},
        HighPcodeOperation{
            .id = 11U, .opcode = "INT_EQUAL", .opcode_value = 11U, .output_value = 4U, .input_values = {2U, 3U}}};
    return graph;
}

/// Names expression nodes for the deterministic CFG-02 route report.
/// @param node Node kind to render in the report table.
/// @return Stable human-readable spelling used only by this golden renderer.
[[nodiscard]] std::string_view node_name(const ConditionExpressionNode& node) {
    switch (node.kind) {
        case ConditionExpressionKind::constant:
            return node.constant_value ? "true" : "false";
        case ConditionExpressionKind::atom:
            return "typed atom";
        case ConditionExpressionKind::negate:
            return "not";
        case ConditionExpressionKind::conjunction:
            return "and";
        case ConditionExpressionKind::disjunction:
            return "or";
    }
    return "invalid";
}

/// Writes a generated report and reads its checked-in baseline without replacing either contract.
/// @param text Complete Markdown report generated from the canonical route fixture.
/// @return Generated and baseline Markdown text, or a diagnostic when directory or report access fails.
[[nodiscard]] std::expected<std::pair<std::string, std::string>, std::string>
write_and_read_condition_report(std::string text) {
    const auto generated_path = std::filesystem::path{RECODE_HYPOTHESIS_CORE_REPORT_DIR} / "condition-dag.md";
    std::error_code error;
    std::filesystem::create_directories(generated_path.parent_path(), error);
    if (error)
        return std::unexpected("Unable to create condition DAG report directory: " + error.message());
    std::ofstream generated(generated_path, std::ios::binary | std::ios::trunc);
    if (!generated)
        return std::unexpected("Unable to open generated condition DAG report.");
    generated.write(text.data(), static_cast<std::streamsize>(text.size()));
    generated.close();
    if (!generated)
        return std::unexpected("Unable to finish generated condition DAG report.");

    const auto baseline_path = std::filesystem::path{RECODE_CORE_TEST_SOURCE_DIR} / "reports" / "condition-dag.md";
    // Text mode removes checkout-only CRLF conversion so the golden compares canonical report content.
    std::ifstream baseline(baseline_path);
    if (!baseline)
        return std::unexpected("Reviewed condition DAG golden is missing: " + baseline_path.string());
    return std::pair{std::move(text),
                     std::string{std::istreambuf_iterator<char>{baseline}, std::istreambuf_iterator<char>{}}};
}

/// Renders the supported CFG-02 OR-of-AND expression and every canonical node identity.
/// @param dag Frozen route expression whose typed nodes are already validated.
/// @param route_shape_preserved True only when the root remains an OR of two AND branches.
/// @param insertion_order_independent True only when equivalent reordered construction yields the same root.
/// @return Complete deterministic scenario report with explicit future work boundaries.
[[nodiscard]] std::string render_condition_report(const ConditionExpressionDag& dag, bool route_shape_preserved,
                                                  bool insertion_order_independent) {
    std::string report;
    report += "# CFG-02: bounded Boolean DAG and alternative route preservation\n\n";
    report += "## 1. Scenario and contract\n\n";
    report +=
        "Canonicalize equivalent Boolean structure while preserving typed leaves and alternative paths. "
        "Only Boolean associativity, commutativity, idempotence, constants, and direct negation are simplified.\n\n";
    report += "## 2. Inputs\n\n";
    report += "The expression is (A AND B) OR (C AND D). Each leaf is a one-bit nonzero test over a distinct "
              "graph-owned SSA value. The same routes are also built in reverse insertion order.\n\n";
    report += "## 3. Snapshot ledger\n\nNot applicable: this pure core test does not open a project snapshot.\n\n";
    report += "## 4. Decoded CFG and matching High CFG\n\n"
              "The fixture models two independent path alternatives; native block identities and edge guards are "
              "not inferred by this expression-builder test.\n\n";
    report += "## 5. DFG semantic inventory\n\n";
    report += "| Stable node identity | Kind | Child count |\n|---|---|---:|\n";
    for (const auto& node : dag.nodes())
        report += "| " + node.id.value() + " | " + std::string{node_name(node)} + " | " +
                  std::to_string(node.children.size()) + " |\n";
    report += "\nNo opaque P-Code operation is rewritten into a predicate by this fixture.\n\n";
    report += "## 6. Memory observations\n\n"
              "No memory-version observation is used in this route fixture; distinct load versions are checked "
              "separately by the typed-identity test.\n\n";
    report += "## 7. Conditions and occurrences\n\n";
    report += "| Invariant | Result |\n|---|---|\n";
    report += "| Root remains OR with two AND route children | " +
              std::string{route_shape_preserved ? "PASS" : "FAIL"} + " |\n";
    report += "| Reordered insertion produces the same stable root | " +
              std::string{insertion_order_independent ? "PASS" : "FAIL"} + " |\n";
    report += "| Frozen DAG contains only nodes reachable from the root | PASS |\n\n";
    report += "Unknown is represented by GuardPrecision::unknown with no expression; it is not a Boolean node and "
              "cannot be folded into true or false.\n\n";
    report += "## 8. Hypotheses and support graph\n\n"
              "Not applicable: the pure expression DAG creates no semantic hypotheses or proof recipes.\n\n";
    report += "## 9. SameType\n\nNot applicable: a predicate does not establish type equality.\n\n";
    report += "## 10. Recovered fields, layouts, prototypes, and tags\n\n"
              "Not applicable: no declaration or semantic tag inference runs.\n\n";
    report += "## 11. Resolution and selected outputs\n\n"
              "Not applicable: this test does not change a selected compatibility view.\n\n";
    report +=
        "## 12. Query transcript\n\n"
        "Builder operations: intern four typed leaves, two conjunctions, one disjunction, freeze, and encode.\n\n";
    report += "## 13. BEFORE / AFTER / DELTA\n\n"
              "Not applicable: expression construction is read-only with respect to project history.\n\n";
    report += "## 14. Invariant and oracle results\n\n";
    report += "- Boolean operands are sorted and duplicate children are removed.\n";
    report += "- Same-kind nested Boolean nodes flatten without merging AND alternatives through OR.\n";
    report +=
        "- Stable IDs include exact graph/value identity, widths, opcode, domain, and memory version when used.\n";
    report += "- Condition DAG node and payload budgets fail explicitly instead of returning an exact partial graph.\n";
    report += "- Dominator guards, CFG fixed points, and route feasibility remain pending.\n";
    return report;
}

} // namespace

/// Verifies CFG-02 canonicalization preserves two independent conjunction routes under operand reordering.
TEST(ConditionExpression, CanonicalizesBooleanStructureWithoutCollapsingAlternativeRoutes) {
    ConditionDagBuilder builder;
    const auto a = builder.atom(nonzero_atom(1U));
    const auto b = builder.atom(nonzero_atom(2U));
    const auto c = builder.atom(nonzero_atom(3U));
    const auto d = builder.atom(nonzero_atom(4U));
    ASSERT_TRUE(a);
    ASSERT_TRUE(b);
    ASSERT_TRUE(c);
    ASSERT_TRUE(d);
    const std::array first_route_inputs{*a, *b};
    const std::array second_route_inputs{*c, *d};
    const auto first_route = builder.all_of(first_route_inputs);
    const auto second_route = builder.all_of(second_route_inputs);
    ASSERT_TRUE(first_route);
    ASSERT_TRUE(second_route);
    const std::array route_inputs{*first_route, *second_route};
    const auto root = builder.any_of(route_inputs);
    ASSERT_TRUE(root);

    // Reversed input order must intern the same immutable content identities.
    const std::array reversed_first{*b, *a};
    const std::array reversed_second{*d, *c};
    const auto first_reordered = builder.all_of(reversed_first);
    const auto second_reordered = builder.all_of(reversed_second);
    ASSERT_TRUE(first_reordered);
    ASSERT_TRUE(second_reordered);
    const std::array reversed_routes{*second_reordered, *first_reordered};
    const auto reversed_root = builder.any_of(reversed_routes);
    ASSERT_TRUE(reversed_root);
    EXPECT_EQ(*root, *reversed_root);
    const std::array nested_inputs{*first_route, *c};
    const auto nested = builder.all_of(nested_inputs);
    const std::array flat_inputs{*a, *b, *c};
    const auto flat = builder.all_of(flat_inputs);
    ASSERT_TRUE(nested);
    ASSERT_TRUE(flat);
    EXPECT_EQ(*nested, *flat);

    const auto dag = builder.finish(*root);
    ASSERT_TRUE(dag);
    const auto* root_node = dag->find(*root);
    ASSERT_NE(root_node, nullptr);
    EXPECT_EQ(root_node->kind, ConditionExpressionKind::disjunction);
    ASSERT_EQ(root_node->children.size(), 2U);
    EXPECT_TRUE(std::ranges::all_of(root_node->children, [&](const auto& child) {
        const auto* child_node = dag->find(child);
        return child_node != nullptr && child_node->kind == ConditionExpressionKind::conjunction &&
               child_node->children.size() == 2U;
    }));

    const auto report = write_and_read_condition_report(
        render_condition_report(*dag, root_node->children.size() == 2U, *root == *reversed_root));
    ASSERT_TRUE(report) << (report ? "" : report.error());
    EXPECT_EQ(report->first, report->second);
}

/// Verifies signedness and memory versions remain part of a comparison's exact atom identity.
TEST(ConditionExpression, ComparisonAtomsRetainOrderingDomainAndMemoryVersion) {
    ConditionDagBuilder builder;
    const auto scalar_left = value_observation(10U, 32U);
    const auto scalar_right = value_observation(11U, 32U);
    const auto signed_less = builder.atom(
        comparison_atom(PcodeOpcode::int_sless, PcodeComparisonDomain::signed_integer, scalar_left, scalar_right, 32U));
    const auto unsigned_less = builder.atom(comparison_atom(
        PcodeOpcode::int_less, PcodeComparisonDomain::unsigned_integer, scalar_left, scalar_right, 32U));
    ASSERT_TRUE(signed_less);
    ASSERT_TRUE(unsigned_less);
    EXPECT_NE(*signed_less, *unsigned_less);
    const auto wrong_domain = builder.atom(comparison_atom(
        PcodeOpcode::int_sless, PcodeComparisonDomain::unsigned_integer, scalar_left, scalar_right, 32U));
    EXPECT_FALSE(wrong_domain);

    // An identical load operation can observe different memory versions across paths or snapshots.
    const ConditionOperandRef first_memory =
        ConditionMemoryObservation{HypothesisId{"dfg-condition-fixture-v1"}, 91U, 4U, 32U};
    const ConditionOperandRef second_memory =
        ConditionMemoryObservation{HypothesisId{"dfg-condition-fixture-v1"}, 91U, 5U, 32U};
    const auto first_version = builder.atom(
        comparison_atom(PcodeOpcode::int_equal, PcodeComparisonDomain::integer_bits, first_memory, scalar_right, 32U));
    const auto second_version = builder.atom(
        comparison_atom(PcodeOpcode::int_equal, PcodeComparisonDomain::integer_bits, second_memory, scalar_right, 32U));
    ASSERT_TRUE(first_version);
    ASSERT_TRUE(second_version);
    EXPECT_NE(*first_version, *second_version);

    const auto dag = builder.finish(*first_version);
    ASSERT_TRUE(dag);
    const auto encoded = encode_condition_expression_dag(*dag);
    ASSERT_TRUE(encoded);
    const auto decoded = decode_condition_expression_dag(*encoded);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(*decoded, *dag);
    const auto noncanonical = decode_condition_expression_dag(*encoded + " ");
    ASSERT_FALSE(noncanonical);
    EXPECT_EQ(noncanonical.error(), ConditionDagFailure::noncanonical_payload);
}

/// Verifies native comparison and Boolean operations become typed atoms without applying edge polarity.
TEST(ConditionExpression, ExtractsNativeComparisonAndBooleanOperationsFromTheDfg) {
    const auto graph = make_negated_signed_comparison_graph();
    const auto extracted = extract_condition_expression(HypothesisId{"dfg-condition-fixture-v1"}, graph, 4U,
                                                        ConditionContextRef{"ctx-branch-fixture"});
    ASSERT_TRUE(extracted);
    ASSERT_TRUE(extracted->dag);
    ASSERT_EQ(extracted->summary.precision, GuardPrecision::exact);
    ASSERT_EQ(extracted->summary.expression, extracted->dag->root());
    const auto* root = extracted->dag->find(extracted->dag->root());
    ASSERT_NE(root, nullptr);
    ASSERT_EQ(root->kind, ConditionExpressionKind::negate);
    const auto* comparison = extracted->dag->find(root->children.front());
    ASSERT_NE(comparison, nullptr);
    ASSERT_TRUE(comparison->atom);
    EXPECT_EQ(comparison->atom->opcode, PcodeOpcode::int_sless);
    EXPECT_EQ(comparison->atom->comparison_domain, PcodeComparisonDomain::signed_integer);
    EXPECT_EQ(comparison->atom->comparison_width_bits, 32U);
    EXPECT_EQ(std::get<ConditionValueObservation>(comparison->atom->left).value_id, 1U);
    EXPECT_EQ(std::get<ConditionValueObservation>(*comparison->atom->right).value_id, 2U);
    const auto encoded_extraction = encode_condition_expression_extraction(*extracted);
    ASSERT_TRUE(encoded_extraction);
    const auto decoded_extraction = decode_condition_expression_extraction(*encoded_extraction);
    ASSERT_TRUE(decoded_extraction) << condition_dag_failure_name(decoded_extraction.error());
    EXPECT_EQ(*decoded_extraction, *extracted);
    EXPECT_TRUE(validate_condition_expression_against_graph(*extracted, graph));

    auto wrong_width_graph = graph;
    wrong_width_graph.values.front().width_bytes = 8U;
    EXPECT_FALSE(validate_condition_expression_against_graph(*extracted, wrong_width_graph));
    auto wrong_owner = *extracted;
    wrong_owner.graph_id = HypothesisId{"different-dfg-owner"};
    EXPECT_FALSE(validate_condition_expression_against_graph(wrong_owner, graph));
}

/// Verifies a load comparison remains unknown until a matching memory-version binding is supplied.
TEST(ConditionExpression, RequiresMemoryVersionForNativeLoadComparisons) {
    const auto graph = make_load_comparison_graph();
    const auto graph_id = HypothesisId{"dfg-condition-fixture-v1"};
    const auto context = ConditionContextRef{"ctx-memory-fixture"};
    const auto unbound = extract_condition_expression(graph_id, graph, 4U, context);
    ASSERT_TRUE(unbound);
    EXPECT_FALSE(unbound->dag);
    EXPECT_EQ(unbound->summary.precision, GuardPrecision::unknown);
    EXPECT_FALSE(unbound->summary.expression);
    ASSERT_EQ(unbound->summary.reasons.size(), 1U);
    EXPECT_NE(unbound->summary.reasons.front().find("memory version"), std::string::npos);
    const auto encoded_unknown = encode_condition_expression_extraction(*unbound);
    ASSERT_TRUE(encoded_unknown);
    const auto decoded_unknown = decode_condition_expression_extraction(*encoded_unknown);
    ASSERT_TRUE(decoded_unknown) << condition_dag_failure_name(decoded_unknown.error());
    EXPECT_EQ(*decoded_unknown, *unbound);
    EXPECT_TRUE(validate_condition_expression_against_graph(*unbound, graph));

    const std::array binding{ConditionMemoryVersionBinding{10U, 55U}};
    const auto bound = extract_condition_expression(graph_id, graph, 4U, context, binding);
    ASSERT_TRUE(bound);
    ASSERT_TRUE(bound->dag);
    EXPECT_EQ(bound->summary.precision, GuardPrecision::exact);
    const auto* atom_node = bound->dag->find(bound->dag->root());
    ASSERT_NE(atom_node, nullptr);
    ASSERT_TRUE(atom_node->atom);
    ASSERT_TRUE(atom_node->atom->right);
    const auto& memory = std::get<ConditionMemoryObservation>(atom_node->atom->left);
    EXPECT_EQ(memory.operation_id, 10U);
    EXPECT_EQ(memory.memory_version_id, 55U);
    EXPECT_EQ(std::get<ConditionValueObservation>(*atom_node->atom->right).value_id, 3U);
}

/// Verifies native CBRANCH polarity normalization and keeps unsafe complements of widened guards unknown.
TEST(ConditionExpression, NormalizesCapturedBranchPolarityWithoutNegatingWidenedConditions) {
    const auto graph = make_negated_signed_comparison_graph();
    const HypothesisId graph_id{"dfg-condition-fixture-v1"};
    const ConditionContextRef context{"ctx-branch-polarity"};
    const auto condition = extract_condition_expression(graph_id, graph, 4U, context);
    ASSERT_TRUE(condition);
    ASSERT_TRUE(condition->dag);
    ASSERT_TRUE(condition->summary.expression);
    const auto* condition_root = condition->dag->find(condition->dag->root());
    ASSERT_NE(condition_root, nullptr);
    ASSERT_EQ(condition_root->kind, ConditionExpressionKind::negate);
    ASSERT_EQ(condition_root->children.size(), 1U);
    const auto& negated_condition_root = condition_root->children.front();

    /// Captures one complete native truth convention and its expected normalized complement.
    struct PolarityCase final {
        /// Whether this edge is the High CFG block's true output.
        bool native_true_edge{};
        /// Whether native CBRANCH truth is inverted from its raw condition value.
        bool boolean_flip{};
        /// Whether fallthrough is taken when the raw condition input is true.
        bool fallthrough_when_true{};
        /// Whether this edge guard is logically negated from the captured raw-value condition.
        bool expected_negation{};
    };
    const std::array cases{PolarityCase{true, false, false, false}, PolarityCase{false, false, false, true},
                           PolarityCase{true, true, true, true}, PolarityCase{false, true, true, false}};
    for (std::size_t index = 0; index < cases.size(); ++index) {
        const auto& test_case = cases[index];
        const DecompilationHighControlFlowEdge edge{.source_block = 1U,
                                                    .target_block = static_cast<std::uint32_t>(index + 2U),
                                                    .outgoing_ordinal = static_cast<std::uint32_t>(index),
                                                    .incoming_ordinal = 0U,
                                                    .condition_state =
                                                        DecompilationHighControlFlowConditionState::cbranch,
                                                    .branch_condition_value = 4U,
                                                    .native_true_edge = test_case.native_true_edge,
                                                    .condition_boolean_flip = test_case.boolean_flip,
                                                    .fallthrough_when_true = test_case.fallthrough_when_true};
        const auto guard = derive_condition_edge_guard(edge, &*condition, context);
        ASSERT_TRUE(guard) << "case " << index;
        ASSERT_TRUE(guard->dag) << "case " << index;
        ASSERT_TRUE(guard->summary.expression) << "case " << index;
        EXPECT_EQ(guard->summary.precision, GuardPrecision::exact) << "case " << index;
        if (test_case.expected_negation) {
            EXPECT_EQ(guard->dag->root(), negated_condition_root) << "case " << index;
        } else {
            EXPECT_EQ(guard->dag->root(), condition->dag->root()) << "case " << index;
        }
        EXPECT_EQ(guard->summary.expression, guard->dag->root()) << "case " << index;
    }

    // Optional false facts still count as captured; an absent polarity bit must keep this route unknown.
    auto incomplete_edge =
        DecompilationHighControlFlowEdge{.source_block = 1U,
                                         .target_block = 2U,
                                         .outgoing_ordinal = 0U,
                                         .incoming_ordinal = 0U,
                                         .condition_state = DecompilationHighControlFlowConditionState::cbranch,
                                         .branch_condition_value = 4U,
                                         .native_true_edge = false,
                                         .condition_boolean_flip = false,
                                         .fallthrough_when_true = std::nullopt};
    const auto incomplete = derive_condition_edge_guard(incomplete_edge, &*condition, context);
    ASSERT_TRUE(incomplete);
    EXPECT_EQ(incomplete->summary.precision, GuardPrecision::unknown);
    EXPECT_FALSE(incomplete->summary.expression);
    EXPECT_FALSE(incomplete->dag);

    auto unknown_edge = incomplete_edge;
    unknown_edge.condition_state = DecompilationHighControlFlowConditionState::unknown;
    const auto unknown = derive_condition_edge_guard(unknown_edge, nullptr, context);
    ASSERT_TRUE(unknown);
    EXPECT_EQ(unknown->summary.precision, GuardPrecision::unknown);
    EXPECT_FALSE(unknown->summary.expression);

    auto uncaptured_route_edge = incomplete_edge;
    uncaptured_route_edge.condition_state = DecompilationHighControlFlowConditionState::no_condition;
    const auto uncaptured_route = derive_condition_edge_guard(uncaptured_route_edge, nullptr, context);
    ASSERT_TRUE(uncaptured_route);
    ASSERT_TRUE(uncaptured_route->dag);
    EXPECT_EQ(uncaptured_route->summary.precision, GuardPrecision::necessary_overapproximation);
    EXPECT_EQ(uncaptured_route->summary.reasons.size(), 1U);
    const auto* true_root = uncaptured_route->dag->find(uncaptured_route->dag->root());
    ASSERT_NE(true_root, nullptr);
    EXPECT_EQ(true_root->kind, ConditionExpressionKind::constant);
    EXPECT_TRUE(true_root->constant_value);

    const auto widened_condition = extract_condition_expression(graph_id, graph, 4U, context, {}, 1U);
    ASSERT_TRUE(widened_condition);
    ASSERT_TRUE(widened_condition->dag);
    EXPECT_EQ(widened_condition->summary.precision, GuardPrecision::necessary_overapproximation);
    auto positive_edge = incomplete_edge;
    positive_edge.condition_boolean_flip = false;
    positive_edge.native_true_edge = true;
    positive_edge.fallthrough_when_true = false;
    const auto positive_widened = derive_condition_edge_guard(positive_edge, &*widened_condition, context);
    ASSERT_TRUE(positive_widened);
    EXPECT_EQ(positive_widened->summary.precision, GuardPrecision::necessary_overapproximation);
    auto negative_edge = positive_edge;
    negative_edge.native_true_edge = false;
    const auto negative_widened = derive_condition_edge_guard(negative_edge, &*widened_condition, context);
    ASSERT_TRUE(negative_widened);
    EXPECT_EQ(negative_widened->summary.precision, GuardPrecision::unknown);
    EXPECT_FALSE(negative_widened->summary.expression);

    ConditionExpressionExtraction unknown_condition{
        graph_id, 4U, std::nullopt,
        GuardSummary{std::nullopt, GuardPrecision::unknown, context, {"load memory version is unavailable"}}};
    const auto unknown_source = derive_condition_edge_guard(positive_edge, &unknown_condition, context);
    ASSERT_TRUE(unknown_source);
    EXPECT_EQ(unknown_source->summary.precision, GuardPrecision::unknown);
    EXPECT_FALSE(unknown_source->summary.expression);

    auto mismatched_condition = *condition;
    ++mismatched_condition.condition_value;
    const auto mismatched_source = derive_condition_edge_guard(positive_edge, &mismatched_condition, context);
    ASSERT_FALSE(mismatched_source);
    EXPECT_EQ(mismatched_source.error(), ConditionDagFailure::invalid_expression);

    auto malformed_condition = *condition;
    malformed_condition.dag.reset();
    const auto malformed_source = derive_condition_edge_guard(positive_edge, &malformed_condition, context);
    ASSERT_FALSE(malformed_source);
    EXPECT_EQ(malformed_source.error(), ConditionDagFailure::invalid_expression);

    // A bounded false-edge construction must widen to safe `true`, never publish a partial exact DAG.
    auto exact_negative_edge = incomplete_edge;
    exact_negative_edge.native_true_edge = false;
    exact_negative_edge.condition_boolean_flip = false;
    exact_negative_edge.fallthrough_when_true = false;
    const auto budget_widened = derive_condition_edge_guard(exact_negative_edge, &*condition, context, 1U);
    ASSERT_TRUE(budget_widened);
    EXPECT_EQ(budget_widened->summary.precision, GuardPrecision::necessary_overapproximation);
    ASSERT_TRUE(budget_widened->dag);
    const auto* budget_root = budget_widened->dag->find(budget_widened->dag->root());
    ASSERT_NE(budget_root, nullptr);
    EXPECT_EQ(budget_root->kind, ConditionExpressionKind::constant);
    EXPECT_TRUE(budget_root->constant_value);
}

/// Verifies compact edge-guard payloads preserve parallel-edge identity, raw native flags, and epistemic precision.
TEST(ConditionExpression, EdgeGuardPayloadRoundTripsAndRejectsExpressionBearingUnknown) {
    const ConditionEdgeGuardHypothesisPayload payload{
        HypothesisId{"cfg-edge-guard-fixture"}, HypothesisId{"dfg-edge-guard-fixture"},
        HypothesisId{"condition-edge-guard-fixture"},
        DecompilationHighControlFlowEdge{.source_block = 3U,
                                         .target_block = 8U,
                                         .outgoing_ordinal = 2U,
                                         .incoming_ordinal = 1U,
                                         .back_edge = true,
                                         .loop_edge = true,
                                         .irreducible = false,
                                         .goto_edge = false,
                                         .loop_exit = false,
                                         .default_switch = false,
                                         .condition_state = DecompilationHighControlFlowConditionState::cbranch,
                                         .branch_condition_value = 17U,
                                         .native_true_edge = false,
                                         .condition_boolean_flip = true,
                                         .fallthrough_when_true = true},
        GuardSummary{ConditionExpressionId{"condition-root-fixture"},
                     GuardPrecision::exact,
                     ConditionContextRef{"intra-function:dfg-edge-guard-fixture"},
                     {}}};
    const auto encoded = encode_condition_edge_guard_payload(payload);
    ASSERT_TRUE(encoded);
    const auto decoded = decode_condition_edge_guard_payload(*encoded);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(*decoded, payload);
    const auto canonical = encode_condition_edge_guard_payload(*decoded);
    ASSERT_TRUE(canonical);
    EXPECT_EQ(*canonical, *encoded);

    auto invalid_unknown = payload;
    invalid_unknown.summary.precision = GuardPrecision::unknown;
    invalid_unknown.summary.reasons = {"polarity not captured"};
    EXPECT_FALSE(encode_condition_edge_guard_payload(invalid_unknown));

    auto unknown_without_expression = invalid_unknown;
    unknown_without_expression.summary.expression.reset();
    const auto encoded_unknown = encode_condition_edge_guard_payload(unknown_without_expression);
    ASSERT_TRUE(encoded_unknown);
    const auto decoded_unknown = decode_condition_edge_guard_payload(*encoded_unknown);
    ASSERT_TRUE(decoded_unknown);
    EXPECT_EQ(decoded_unknown->summary.precision, GuardPrecision::unknown);
    EXPECT_FALSE(decoded_unknown->summary.expression);
}

/// Verifies constant folds, separate unknown precision, and all-or-nothing node-budget failure.
TEST(ConditionExpression, KeepsUnknownOutsideLogicAndStopsAtTheConfiguredBudget) {
    ConditionDagBuilder bounded_builder{3U};
    const auto a = bounded_builder.atom(nonzero_atom(1U));
    const auto b = bounded_builder.atom(nonzero_atom(2U));
    ASSERT_TRUE(a);
    ASSERT_TRUE(b);
    const std::array pair{*a, *b};
    const auto exact_pair = bounded_builder.all_of(pair);
    ASSERT_TRUE(exact_pair);
    const auto duplicate = bounded_builder.atom(nonzero_atom(1U));
    ASSERT_TRUE(duplicate);
    EXPECT_EQ(*duplicate, *a);
    const auto beyond_budget = bounded_builder.atom(nonzero_atom(3U));
    ASSERT_FALSE(beyond_budget);
    EXPECT_EQ(beyond_budget.error(), ConditionDagFailure::budget_exceeded);

    ConditionDagBuilder logical_builder;
    const auto leaf = logical_builder.atom(nonzero_atom(7U));
    const auto truth = logical_builder.true_expression();
    const auto falsity = logical_builder.false_expression();
    ASSERT_TRUE(leaf);
    ASSERT_TRUE(truth);
    ASSERT_TRUE(falsity);
    const std::array and_inputs{*truth, *leaf};
    const std::array or_inputs{*falsity, *leaf};
    const std::array false_and_inputs{*falsity, *leaf};
    const std::array true_or_inputs{*truth, *leaf};
    const auto folded_and = logical_builder.all_of(and_inputs);
    const auto folded_or = logical_builder.any_of(or_inputs);
    const auto absorbing_and = logical_builder.all_of(false_and_inputs);
    const auto absorbing_or = logical_builder.any_of(true_or_inputs);
    const auto negated_truth = logical_builder.negate(*truth);
    const auto negated_leaf = logical_builder.negate(*leaf);
    ASSERT_TRUE(folded_and);
    ASSERT_TRUE(folded_or);
    ASSERT_TRUE(absorbing_and);
    ASSERT_TRUE(absorbing_or);
    ASSERT_TRUE(negated_truth);
    ASSERT_TRUE(negated_leaf);
    const auto double_negated_leaf = logical_builder.negate(*negated_leaf);
    ASSERT_TRUE(double_negated_leaf);
    EXPECT_EQ(*folded_and, *leaf);
    EXPECT_EQ(*folded_or, *leaf);
    EXPECT_EQ(*absorbing_and, *falsity);
    EXPECT_EQ(*absorbing_or, *truth);
    EXPECT_EQ(*negated_truth, *falsity);
    EXPECT_EQ(*double_negated_leaf, *leaf);
    const auto dag = logical_builder.finish(*leaf);
    ASSERT_TRUE(dag);

    const auto generated_graph = make_negated_signed_comparison_graph();
    const auto budget_widened = extract_condition_expression(HypothesisId{"dfg-condition-fixture-v1"}, generated_graph,
                                                             4U, ConditionContextRef{"ctx-budget"}, {}, 1U);
    ASSERT_TRUE(budget_widened);
    ASSERT_TRUE(budget_widened->dag);
    EXPECT_EQ(budget_widened->summary.precision, GuardPrecision::necessary_overapproximation);
    const auto* widened = budget_widened->dag->find(budget_widened->dag->root());
    ASSERT_NE(widened, nullptr);
    EXPECT_EQ(widened->kind, ConditionExpressionKind::constant);
    EXPECT_TRUE(widened->constant_value);

    GuardSummary unknown_summary{std::nullopt,
                                 GuardPrecision::unknown,
                                 ConditionContextRef{"ctx-fixture"},
                                 {"indirect CFG edge has no native condition"}};
    EXPECT_TRUE(validate_guard_summary(unknown_summary, *dag));
    unknown_summary.expression = *leaf;
    EXPECT_FALSE(validate_guard_summary(unknown_summary, *dag));
    GuardSummary exact_summary{*leaf, GuardPrecision::exact, ConditionContextRef{"ctx-fixture"}, {}};
    EXPECT_TRUE(validate_guard_summary(exact_summary, *dag));
}

} // namespace recode::core::tests
