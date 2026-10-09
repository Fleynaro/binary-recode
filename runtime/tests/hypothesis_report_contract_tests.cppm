// Module purpose: This test-only module verifies deterministic hypothesis-report rendering, independent support
// oracles, and snapshot invariants against the real runtime registry. It isolates test documentation mechanics from
// production semantics while keeping each generated contract report reviewable beside the runtime test suite.
module;

#include <gtest/gtest.h>

export module recode.runtime.hypothesis_report_contract_tests;

import std;
import recode.core;
import recode.runtime.hypotheses.store;

namespace recode::runtime::tests {
namespace {

/// Describes one hypothesis row whose identity and support metadata must remain visible in a report.
struct ReportHypothesis {
    /// Stable row identity used only for deterministic display ordering.
    std::string id;
    /// Readable fixture name that explains the proposition's role.
    std::string label;
    /// Exact owner identity, or an empty value when the proposition has no required owner.
    std::string owner;
    /// Evidence precision that must not disappear during rendering.
    std::string precision;
    /// Active support activation displayed for lifecycle review.
    std::string activation;
};

/// Describes one sufficient recipe while preserving AND premises and OR alternatives as separate concepts.
struct ReportRecipe {
    /// Stable recipe identity used for deterministic display ordering.
    std::string id;
    /// Readable name of the proposition established by this recipe.
    std::string conclusion;
    /// All evidence premises required together by this recipe.
    std::vector<std::string> premises;
    /// Current support activation label, or empty when the recipe is inactive.
    std::string activation;
    /// Whether the fixture's independently known proof state considers this recipe grounded.
    bool eligible{};
};

/// Describes a node whose short local identifier is meaningful only inside its owning graph.
struct ReportNode {
    /// Stable parent graph identity that scopes the local value identity.
    std::string graph_id;
    /// Graph-local SSA or semantic value identifier.
    std::string local_id;
    /// Human-readable value description displayed in the graph and node table.
    std::string label;
};

/// Describes one ordered graph relation, including duplicate semantic operands.
struct ReportEdge {
    /// Stable graph identity containing both endpoint nodes.
    std::string graph_id;
    /// Local source node identifier in the containing graph.
    std::string source;
    /// Local destination node identifier in the containing graph.
    std::string destination;
    /// Stable edge identity that distinguishes repeated endpoint pairs.
    std::string edge_id;
    /// Semantic role such as data, control, ownership, or phi-input.
    std::string role;
    /// Original operand or input ordinal whose ordering must be preserved.
    std::uint32_t operand_ordinal{};
    /// Precision or evidence status attached to this relation.
    std::string precision;
};

/// Describes a path condition without converting missing evidence into an exact truth value.
struct ReportCondition {
    /// Stable condition identity used for deterministic row ordering.
    std::string id;
    /// Human-readable predicate expression, or an explicit unknown description.
    std::string expression;
    /// Condition knowledge state such as exact, approximate, or unknown.
    std::string state;
};

/// Describes one diagnostic whose code and complete message are part of the report contract.
struct ReportDiagnostic {
    /// Stable diagnostic category used for deterministic row ordering.
    std::string code;
    /// Full diagnostic text, including embedded newlines or invalid UTF-8 bytes when present.
    std::string message;
};

/// Holds one complete small report fixture with ordered deltas and independently supplied semantic rows.
struct ReportModel {
    /// Stable case identifier that appears in the Markdown heading.
    std::string case_id;
    /// Short English title explaining the behavior represented by the fixture.
    std::string title;
    /// Hypothesis propositions included in the support table.
    std::vector<ReportHypothesis> hypotheses;
    /// Sufficient proof recipes; each recipe is AND and alternatives are OR.
    std::vector<ReportRecipe> recipes;
    /// Nodes from one or more graph-local identity domains.
    std::vector<ReportNode> nodes;
    /// Relations whose repeated edge IDs and operand ordinals are significant.
    std::vector<ReportEdge> edges;
    /// Exact, approximate, and unknown conditions relevant to this fixture.
    std::vector<ReportCondition> conditions;
    /// Errors and diagnostics produced by the scenario.
    std::vector<ReportDiagnostic> diagnostics;
    /// User-visible or lifecycle changes in causal order.
    std::vector<std::string> delta_steps;
};

/// Checks whether text is valid UTF-8 so malformed diagnostic bytes cannot corrupt a Markdown report.
/// @param text Byte sequence to validate without assuming that it is null-terminated.
/// @return True only when every encoded scalar is canonical UTF-8 and outside the surrogate range.
[[nodiscard]] bool is_valid_utf8(std::string_view text) {
    std::size_t index = 0;
    while (index < text.size()) {
        const auto first = static_cast<unsigned char>(text[index]);
        if (first <= 0x7fU) {
            ++index;
            continue;
        }

        std::size_t sequence_length{};
        unsigned char second_min = 0x80U;
        unsigned char second_max = 0xbfU;
        if (first >= 0xc2U && first <= 0xdfU) {
            sequence_length = 2U;
        } else if (first >= 0xe0U && first <= 0xefU) {
            sequence_length = 3U;
            if (first == 0xe0U)
                second_min = 0xa0U;
            if (first == 0xedU)
                second_max = 0x9fU;
        } else if (first >= 0xf0U && first <= 0xf4U) {
            sequence_length = 4U;
            if (first == 0xf0U)
                second_min = 0x90U;
            if (first == 0xf4U)
                second_max = 0x8fU;
        } else {
            return false;
        }
        if (index + sequence_length > text.size())
            return false;
        const auto second = static_cast<unsigned char>(text[index + 1U]);
        if (second < second_min || second > second_max)
            return false;
        for (std::size_t offset = 2U; offset < sequence_length; ++offset) {
            const auto continuation = static_cast<unsigned char>(text[index + offset]);
            if (continuation < 0x80U || continuation > 0xbfU)
                return false;
        }
        index += sequence_length;
    }
    return true;
}

/// Escapes one report value while preserving line breaks as safe visible Markdown separators.
/// @param text Arbitrary user-facing UTF-8 value to place in a Markdown table cell.
/// @return HTML-safe text with Markdown pipes escaped and newlines rendered as explicit breaks.
[[nodiscard]] std::string escape_markdown_cell(std::string_view text) {
    if (!is_valid_utf8(text))
        return "[invalid UTF-8 omitted]";
    std::string escaped;
    for (std::size_t index = 0; index < text.size(); ++index) {
        const auto character = text[index];
        if (character == '\r') {
            if (index + 1U < text.size() && text[index + 1U] == '\n')
                ++index;
            escaped += "<br/>";
        } else if (character == '\n') {
            escaped += "<br/>";
        } else if (character == '\\') {
            escaped += "\\\\";
        } else if (character == '|') {
            escaped += "\\|";
        } else if (character == '&') {
            escaped += "&amp;";
        } else if (character == '<') {
            escaped += "&lt;";
        } else if (character == '>') {
            escaped += "&gt;";
        } else if (character == '"') {
            escaped += "&quot;";
        } else if (character == '\'') {
            escaped += "&#39;";
        } else if (character == '`') {
            escaped += "&#96;";
        } else {
            escaped.push_back(character);
        }
    }
    return escaped;
}

/// Escapes text placed inside a quoted Mermaid node label.
/// @param text Arbitrary node label supplied by the report fixture.
/// @return UTF-8-safe label with Mermaid delimiters represented as entities.
[[nodiscard]] std::string escape_mermaid_label(std::string_view text) {
    if (!is_valid_utf8(text))
        return "[invalid UTF-8 omitted]";
    std::string escaped;
    for (const auto character : text) {
        if (character == '&')
            escaped += "&amp;";
        else if (character == '<')
            escaped += "&lt;";
        else if (character == '>')
            escaped += "&gt;";
        else if (character == '"')
            escaped += "&quot;";
        else if (character == '|')
            escaped += "&#124;";
        else if (character == '\r' || character == '\n')
            escaped += "&#10;";
        else
            escaped.push_back(character);
    }
    return escaped;
}

/// Rejects graph identities that could inject Mermaid structure into a report.
/// @param identity Graph or graph-local node identifier supplied by a fixture.
/// @return True when the identifier contains only ASCII letters, digits, and underscores.
[[nodiscard]] bool is_safe_graph_identifier(std::string_view identity) {
    if (identity.empty())
        return false;
    return std::ranges::all_of(identity, [](char character) {
        return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
               (character >= '0' && character <= '9') || character == '_';
    });
}

/// Sanitizes a diagnostic according to the report policy without hiding its error category.
/// @param diagnostic Complete raw diagnostic text from the scenario.
/// @return Original valid UTF-8 text, or a deterministic byte-count marker for malformed input.
[[nodiscard]] std::string diagnostic_text(std::string_view diagnostic) {
    if (is_valid_utf8(diagnostic))
        return escape_markdown_cell(diagnostic);
    return "[invalid UTF-8 diagnostic omitted; byte-count=" + std::to_string(diagnostic.size()) + "]";
}

/// Produces a deterministic Markdown report for the test-owned semantic model.
/// @param model Complete report fixture containing graph, support, condition, diagnostic, and delta sections.
/// @return Full report bytes, or a diagnostic when graph identity or endpoint invariants fail.
[[nodiscard]] std::expected<std::string, std::string> render_report(const ReportModel& model) {
    std::map<std::string, std::map<std::string, const ReportNode*>> nodes_by_graph;
    for (const auto& node : model.nodes) {
        if (!is_safe_graph_identifier(node.graph_id) || !is_safe_graph_identifier(node.local_id))
            return std::unexpected("Graph and node IDs may contain only ASCII letters, digits, and underscores.");
        if (!nodes_by_graph[node.graph_id].emplace(node.local_id, &node).second)
            return std::unexpected("Duplicate graph-local node identity: " + node.graph_id + "/" + node.local_id);
    }
    std::set<std::pair<std::string, std::string>> edge_identities;
    for (const auto& edge : model.edges) {
        if (!edge_identities.emplace(edge.graph_id, edge.edge_id).second)
            return std::unexpected("Duplicate stable edge identity: " + edge.graph_id + "/" + edge.edge_id);
        const auto graph = nodes_by_graph.find(edge.graph_id);
        if (graph == nodes_by_graph.end() || !graph->second.contains(edge.source) ||
            !graph->second.contains(edge.destination))
            return std::unexpected("Edge " + edge.edge_id + " references a node outside its graph-local snapshot.");
    }

    std::string report =
        "# " + escape_markdown_cell(model.case_id) + " - " + escape_markdown_cell(model.title) + "\n\n";
    report += "## Hypotheses\n\n| ID | Label | Required owner | Precision | Active support |\n|---|---|---|---|---|\n";
    auto hypotheses = model.hypotheses;
    std::ranges::sort(hypotheses, {}, &ReportHypothesis::id);
    if (hypotheses.empty())
        report += "| None | None | None | None | None |\n";
    for (const auto& hypothesis : hypotheses)
        report += "| " + escape_markdown_cell(hypothesis.id) + " | " + escape_markdown_cell(hypothesis.label) + " | " +
                  (hypothesis.owner.empty() ? "None" : escape_markdown_cell(hypothesis.owner)) + " | " +
                  (hypothesis.precision.empty() ? "unknown" : escape_markdown_cell(hypothesis.precision)) + " | " +
                  (hypothesis.activation.empty() ? "None" : escape_markdown_cell(hypothesis.activation)) + " |\n";

    report += "\n| Recipe | Conclusion | Premise logic | Active support | Eligible |\n|---|---|---|---|---|\n";
    auto recipes = model.recipes;
    std::ranges::sort(recipes, {}, &ReportRecipe::id);
    if (recipes.empty())
        report += "| None | None | None | None | None |\n";
    for (const auto& recipe : recipes) {
        std::vector<std::string> premises;
        for (const auto& premise : recipe.premises)
            premises.push_back(escape_markdown_cell(premise));
        std::ranges::sort(premises);
        std::string premise_text = recipe.premises.empty() ? "None (root recipe)" : premises.front();
        for (std::size_t index = 1U; index < premises.size(); ++index)
            premise_text += " AND " + premises[index];
        report += "| " + escape_markdown_cell(recipe.id) + " | " + escape_markdown_cell(recipe.conclusion) + " | " +
                  premise_text + " | " +
                  (recipe.activation.empty() ? "None" : escape_markdown_cell(recipe.activation)) + " | " +
                  (recipe.eligible ? "yes" : "no") + " |\n";
    }
    report += "- Recipes for the same conclusion are OR alternatives; premises in one recipe are AND requirements.\n";

    report += "\n## Graphs\n\n";
    if (nodes_by_graph.empty()) {
        report += "None\n";
    } else {
        for (const auto& [graph_id, graph_nodes] : nodes_by_graph) {
            report += "### " + escape_markdown_cell(graph_id) + "\n\n```mermaid\nflowchart TD\n";
            std::map<std::string, std::string> rendered_ids;
            std::size_t node_index{};
            for (const auto& [local_id, node] : graph_nodes) {
                const auto rendered_id = "N" + std::to_string(node_index++);
                rendered_ids.emplace(local_id, rendered_id);
                report += "  " + rendered_id + "[\"" + escape_mermaid_label(node->label) + "\"]\n";
            }
            std::vector<const ReportEdge*> graph_edges;
            for (const auto& edge : model.edges)
                if (edge.graph_id == graph_id)
                    graph_edges.push_back(&edge);
            std::ranges::stable_sort(graph_edges, [](const auto* left, const auto* right) {
                return std::tie(left->operand_ordinal, left->edge_id) <
                       std::tie(right->operand_ordinal, right->edge_id);
            });
            for (const auto* edge : graph_edges)
                report += "  " + rendered_ids.at(edge->source) + " -->|" +
                          escape_mermaid_label(edge->role + " operand " + std::to_string(edge->operand_ordinal)) +
                          "| " + rendered_ids.at(edge->destination) + "\n";
            report += "```\n\n| Edge | Source | Destination | Role | Operand ordinal | Precision |\n";
            report += "|---|---|---|---|---:|---|\n";
            if (graph_edges.empty())
                report += "| None | None | None | None | None | None |\n";
            for (const auto* edge : graph_edges)
                report += "| " + escape_markdown_cell(edge->edge_id) + " | " + escape_markdown_cell(edge->source) +
                          " | " + escape_markdown_cell(edge->destination) + " | " + escape_markdown_cell(edge->role) +
                          " | " + std::to_string(edge->operand_ordinal) + " | " +
                          (edge->precision.empty() ? "unknown" : escape_markdown_cell(edge->precision)) + " |\n";
            report += "\n| Node | Local identity | Label |\n|---|---|---|\n";
            for (const auto& [local_id, node] : graph_nodes)
                report += "| " + rendered_ids.at(local_id) + " | " + escape_markdown_cell(local_id) + " | " +
                          escape_markdown_cell(node->label) + " |\n";
            report += "\n";
        }
    }

    report += "## Conditions\n\n| ID | Expression | Knowledge state |\n|---|---|---|\n";
    auto conditions = model.conditions;
    std::ranges::sort(conditions, {}, &ReportCondition::id);
    if (conditions.empty())
        report += "| None | None | None |\n";
    for (const auto& condition : conditions)
        report += "| " + escape_markdown_cell(condition.id) + " | " + escape_markdown_cell(condition.expression) +
                  " | " + escape_markdown_cell(condition.state) + " |\n";

    report += "\n## Diagnostics\n\n| Code | Complete message |\n|---|---|\n";
    auto diagnostics = model.diagnostics;
    std::ranges::sort(diagnostics, {}, &ReportDiagnostic::code);
    if (diagnostics.empty())
        report += "| None | None |\n";
    for (const auto& diagnostic : diagnostics)
        report += "| " + escape_markdown_cell(diagnostic.code) + " | " + diagnostic_text(diagnostic.message) + " |\n";

    report += "\n## BEFORE / AFTER / DELTA\n\n";
    if (model.delta_steps.empty()) {
        report += "None\n";
    } else {
        for (std::size_t index = 0; index < model.delta_steps.size(); ++index)
            report +=
                "- Step " + std::to_string(index + 1U) + ": " + escape_markdown_cell(model.delta_steps[index]) + "\n";
    }
    return report;
}

/// Returns a tiny report fixture that exercises an important renderer or graph-contract edge case.
/// @param case_id Stable test case identifier.
/// @param title English heading shown in the generated report.
/// @return A new empty fixture carrying the requested case identity.
[[nodiscard]] ReportModel empty_report(std::string case_id, std::string title) {
    return ReportModel{std::move(case_id), std::move(title), {}, {}, {}, {}, {}, {}, {}};
}

/// Resolves the first differing report line to a section and a compact unified-diff-style diagnostic.
/// @param expected Reviewed source baseline bytes.
/// @param actual Newly rendered report bytes.
/// @return Difference line, current Markdown section, and the differing old/new text.
[[nodiscard]] std::tuple<std::size_t, std::string, std::string> report_difference(std::string_view expected,
                                                                                  std::string_view actual) {
    const auto lines = [](std::string_view document) {
        std::vector<std::string_view> result;
        while (true) {
            const auto newline = document.find('\n');
            result.push_back(document.substr(0, newline));
            if (newline == std::string_view::npos)
                return result;
            document.remove_prefix(newline + 1U);
        }
    };
    const auto expected_lines = lines(expected);
    const auto actual_lines = lines(actual);
    std::string section{"document heading"};
    for (std::size_t index = 0; index < std::max(expected_lines.size(), actual_lines.size()); ++index) {
        const auto old_line = index < expected_lines.size() ? expected_lines[index] : std::string_view{};
        const auto new_line = index < actual_lines.size() ? actual_lines[index] : std::string_view{};
        if (old_line != new_line)
            return {index + 1U, section,
                    "--- fixed\n- " + std::string{old_line} + "\n+++ generated\n+ " + std::string{new_line}};
        if (old_line.starts_with("## ") || old_line.starts_with("### "))
            section = std::string{old_line};
    }
    return {0U, "identical", ""};
}

/// Compares a generated report to its fixed source baseline and retains the generated artifact under the build tree.
/// @param report_name Safe fixed filename in the report-contracts directory.
/// @param actual Complete generated report to write and compare as canonical Markdown text.
void expect_fixed_report(std::string_view report_name, std::string_view actual) {
    const auto source_path =
        std::filesystem::path{RECODE_RUNTIME_TEST_SOURCE_DIR} / "reports" / "report-contracts" / report_name;
    const auto generated_path =
        std::filesystem::path{RECODE_HYPOTHESIS_TEST_REPORT_DIR} / "report-contracts" / report_name;
    std::error_code filesystem_error;
    std::filesystem::create_directories(generated_path.parent_path(), filesystem_error);
    ASSERT_FALSE(filesystem_error) << "Unable to create report output directory: " << filesystem_error.message();
    {
        std::ofstream output(generated_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(output) << "Unable to open generated report: " << generated_path.string();
        output.write(actual.data(), static_cast<std::streamsize>(actual.size()));
        output.flush();
        ASSERT_TRUE(output) << "Unable to write generated report: " << generated_path.string();
    }
    // Text mode removes checkout-only CRLF conversion so the golden protects report content across platforms.
    std::ifstream input(source_path);
    ASSERT_TRUE(input) << "Missing reviewed report baseline: " << source_path.string()
                       << "; generated output is available under the build report directory.";
    const std::string expected{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    if (actual != expected) {
        const auto [line, section, difference] = report_difference(expected, actual);
        ADD_FAILURE() << "Report differs in " << section << " at line " << line << ".\n"
                      << difference << "\nFixed: " << source_path.string()
                      << "\nGenerated: " << generated_path.string();
    }
}

/// Reads one existing baseline for mutation checks without regenerating or replacing it.
/// @param report_name Safe fixed filename in the report-contracts directory.
/// @return Fixed report text with platform newline conversion applied, or an empty optional when unavailable.
[[nodiscard]] std::optional<std::string> fixed_report(std::string_view report_name) {
    const auto path =
        std::filesystem::path{RECODE_RUNTIME_TEST_SOURCE_DIR} / "reports" / "report-contracts" / report_name;
    std::ifstream input(path);
    if (!input)
        return std::nullopt;
    return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
}

/// Creates the AND/OR fixture used to prove that semantic columns participate in complete report comparison.
/// @return Two alternative field recipes with distinct evidence, owner, precision, and activation metadata.
[[nodiscard]] ReportModel and_or_report() {
    auto model = empty_report("REPORT-AND-OR", "Alternative proof recipes retain AND premises");
    model.hypotheses = {{"H_owner", "Function body", "", "exact", "body-active"},
                        {"H_a", "Load evidence", "owner:fn-A", "exact", "read-activation"},
                        {"H_b", "Store evidence", "owner:fn-A", "approximate", "write-activation"},
                        {"H_field", "Field at offset 0x20", "owner:fn-A", "bounded", "field-activation"}};
    model.recipes = {{"R_and", "H_field", {"H_a", "H_b"}, "and-activation", true},
                     {"R_or", "H_field", {"H_owner"}, "or-activation", true}};
    model.nodes = {{"DFG_A", "v0", "load u32"}, {"DFG_A", "v1", "field result"}};
    model.edges = {{"DFG_A", "v0", "v1", "E0", "data", 0U, "exact"}};
    model.delta_steps = {"BEFORE: both sufficient recipes are active.",
                         "AFTER: withdrawing R_and still leaves the R_or support.",
                         "DELTA: H_field remains eligible through one complete alternative."};
    return model;
}

/// Holds one independent finite model of propositions, sufficient recipes, and current support tags.
struct ReferenceSupportSnapshot {
    /// Immutable propositions in the finite fixture.
    std::vector<core::HypothesisRecord> hypotheses;
    /// Immutable derivation recipes in the finite fixture.
    std::vector<core::DerivationRecord> recipes;
    /// Recipe IDs with at least one active support activation in this fixture state.
    std::set<core::DerivationId> active_recipes;
};

/// Holds the independently evaluated grounded propositions and sufficient recipes.
struct ReferenceSupportResult {
    /// Propositions grounded by an active OR alternative with all AND premises and owners grounded.
    std::set<core::HypothesisId> hypotheses;
    /// Active recipes whose full premise set and conclusion owners are grounded.
    std::set<core::DerivationId> recipes;
};

/// Evaluates finite support semantics by repeated whole-set scans rather than using the production worklist/cache.
/// @param snapshot Immutable hypotheses, recipes, and active recipe identities from one fixture step.
/// @return Least fixed point of hypotheses and recipes justified by the current support state.
[[nodiscard]] ReferenceSupportResult evaluate_reference_support(const ReferenceSupportSnapshot& snapshot) {
    ReferenceSupportResult result;
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& hypothesis : snapshot.hypotheses) {
            if (result.hypotheses.contains(hypothesis.id))
                continue;
            const bool owners_grounded =
                std::ranges::all_of(hypothesis.identity.required_references,
                                    [&](const auto& owner) { return result.hypotheses.contains(owner); });
            if (!owners_grounded)
                continue;
            const bool has_sufficient_recipe = std::ranges::any_of(snapshot.recipes, [&](const auto& recipe) {
                return recipe.conclusion == hypothesis.id && snapshot.active_recipes.contains(recipe.id) &&
                       std::ranges::all_of(recipe.premises,
                                           [&](const auto& premise) { return result.hypotheses.contains(premise); });
            });
            if (has_sufficient_recipe)
                changed |= result.hypotheses.insert(hypothesis.id).second;
        }
        for (const auto& recipe : snapshot.recipes) {
            if (result.recipes.contains(recipe.id) || !snapshot.active_recipes.contains(recipe.id))
                continue;
            const auto conclusion =
                std::ranges::find(snapshot.hypotheses, recipe.conclusion, &core::HypothesisRecord::id);
            if (conclusion == snapshot.hypotheses.end())
                continue;
            const bool owners_grounded =
                std::ranges::all_of(conclusion->identity.required_references,
                                    [&](const auto& owner) { return result.hypotheses.contains(owner); });
            const bool premises_grounded = std::ranges::all_of(
                recipe.premises, [&](const auto& premise) { return result.hypotheses.contains(premise); });
            if (owners_grounded && premises_grounded)
                changed |= result.recipes.insert(recipe.id).second;
        }
    }
    return result;
}

/// Holds a complete enumerated snapshot of the known fixture rows and selected public index results.
struct RegistryInvariantSnapshot {
    /// Every proposition in the fixture epoch.
    std::vector<core::HypothesisRecord> hypotheses;
    /// Every sufficient recipe in the fixture epoch.
    std::vector<core::DerivationRecord> recipes;
    /// Active recipe identities read from activation tags, independently of production eligibility.
    std::set<core::DerivationId> active_recipes;
    /// Production eligibility returned by the real read view for comparison with the reference evaluator.
    std::set<core::HypothesisId> actual_eligible_hypotheses;
    /// Production recipe eligibility returned by the real read view.
    std::set<core::DerivationId> actual_eligible_recipes;
    /// Public subject-index pages captured for brute-force parity validation.
    std::map<core::SubjectRef, std::vector<core::HypothesisId>> subject_index;
};

/// Collects all fixture records and indexed subject partitions from one locked production registry epoch.
/// @param store Real hypothesis registry used by production runtime queries.
/// @param hypothesis_ids Full known fixture proposition inventory.
/// @param recipe_ids Full known fixture sufficient-recipe inventory.
/// @return Copied immutable rows, active support state, production eligibility, and subject-index pages.
[[nodiscard]] RegistryInvariantSnapshot collect_registry_snapshot(const hypotheses::HypothesisStore& store,
                                                                  const std::vector<core::HypothesisId>& hypothesis_ids,
                                                                  const std::vector<core::DerivationId>& recipe_ids) {
    RegistryInvariantSnapshot snapshot;
    const auto view = store.read_view();
    for (const auto& id : hypothesis_ids) {
        if (auto record = view.get(id))
            snapshot.hypotheses.push_back(std::move(*record));
    }
    for (const auto& id : recipe_ids) {
        if (auto recipe = view.get_derivation(id))
            snapshot.recipes.push_back(std::move(*recipe));
        if (!view.active_activations_of(id).empty())
            snapshot.active_recipes.insert(id);
    }
    const auto eligible_hypotheses = view.eligible_hypotheses();
    snapshot.actual_eligible_hypotheses.insert(eligible_hypotheses.begin(), eligible_hypotheses.end());
    const auto eligible_recipes = view.eligible_derivations();
    snapshot.actual_eligible_recipes.insert(eligible_recipes.begin(), eligible_recipes.end());
    for (const auto& hypothesis : snapshot.hypotheses)
        snapshot.subject_index.try_emplace(hypothesis.identity.subject, view.for_subject(hypothesis.identity.subject));
    return snapshot;
}

/// Checks registry identity, owner and premise references, acyclicity, index parity, and independent support parity.
/// @param snapshot Complete copied view of the fixture's known registry epoch.
/// @return Stable English invariant violations; an empty vector means all checked contracts held.
[[nodiscard]] std::vector<std::string> check_registry_invariants(const RegistryInvariantSnapshot& snapshot) {
    std::vector<std::string> violations;
    std::map<core::HypothesisId, const core::HypothesisRecord*> hypotheses_by_id;
    for (const auto& hypothesis : snapshot.hypotheses) {
        if (!hypotheses_by_id.emplace(hypothesis.id, &hypothesis).second)
            violations.push_back("duplicate hypothesis identity: " + hypothesis.id.value());
        if (core::hypothesis_id_for(core::canonical_hypothesis_key(hypothesis.identity)) != hypothesis.id)
            violations.push_back("non-canonical hypothesis identity: " + hypothesis.id.value());
        for (const auto& owner : hypothesis.identity.required_references)
            if (!hypotheses_by_id.contains(owner) &&
                std::ranges::none_of(snapshot.hypotheses, [&](const auto& item) { return item.id == owner; }))
                violations.push_back("missing exact owner/reference: " + owner.value());
    }

    std::map<core::DerivationId, const core::DerivationRecord*> recipes_by_id;
    std::map<core::HypothesisId, std::vector<core::HypothesisId>> proof_edges;
    for (const auto& recipe : snapshot.recipes) {
        if (!recipes_by_id.emplace(recipe.id, &recipe).second)
            violations.push_back("duplicate derivation identity: " + recipe.id.value());
        if (!hypotheses_by_id.contains(recipe.conclusion))
            violations.push_back("missing recipe conclusion: " + recipe.conclusion.value());
        for (const auto& premise : recipe.premises) {
            if (!hypotheses_by_id.contains(premise))
                violations.push_back("missing AND premise: " + premise.value());
            proof_edges[recipe.conclusion].push_back(premise);
        }
    }

    std::map<core::HypothesisId, unsigned char> color;
    std::function<bool(const core::HypothesisId&)> contains_cycle = [&](const auto& id) {
        if (color[id] == 1U)
            return true;
        if (color[id] == 2U)
            return false;
        color[id] = 1U;
        for (const auto& premise : proof_edges[id])
            if (contains_cycle(premise))
                return true;
        color[id] = 2U;
        return false;
    };
    for (const auto& hypothesis : snapshot.hypotheses)
        if (contains_cycle(hypothesis.id)) {
            violations.push_back("proof dependency cycle detected");
            break;
        }

    for (const auto& [subject, indexed] : snapshot.subject_index) {
        std::vector<core::HypothesisId> brute_force;
        for (const auto& hypothesis : snapshot.hypotheses)
            if (hypothesis.identity.subject == subject)
                brute_force.push_back(hypothesis.id);
        std::ranges::sort(brute_force);
        if (indexed != brute_force)
            violations.push_back("subject index disagrees with bounded brute-force scan: " + subject.value());
    }

    const ReferenceSupportSnapshot reference_input{snapshot.hypotheses, snapshot.recipes, snapshot.active_recipes};
    const auto reference = evaluate_reference_support(reference_input);
    if (reference.hypotheses != snapshot.actual_eligible_hypotheses)
        violations.push_back("production hypothesis eligibility differs from independent reference model");
    if (reference.recipes != snapshot.actual_eligible_recipes)
        violations.push_back("production recipe eligibility differs from independent reference model");
    return violations;
}

/// Converts a report-render failure into a test artifact that preserves the expected failure contract.
/// @param error Exact structured failure returned by the report renderer.
/// @return Deterministic Markdown text documenting that no success-shaped report was emitted.
[[nodiscard]] std::string render_failure_outcome(std::string_view error) {
    return "# REPORT-RENDER-FAILURE - Invalid graph endpoint\n\n## Renderer outcome\n\n"
           "- Result: expected failure\n- Error: " +
           escape_markdown_cell(error) + "\n- Report body: not emitted\n";
}

/// Verifies an empty graph remains explicit and produces byte-identical reports across repeated rendering.
TEST(HypothesisReportContract, EmptyGraphIsExplicitAndDeterministic) {
    const auto model = empty_report("REPORT-EMPTY", "An empty graph is a visible result");
    const auto first = render_report(model);
    const auto second = render_report(model);
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    EXPECT_EQ(*first, *second);
    expect_fixed_report("empty-graph.md", *first);
}

/// Verifies repeated graph edges keep distinct identities and their original operand ordering.
TEST(HypothesisReportContract, RepeatedEdgesRetainIdentityAndOperandOrdinal) {
    auto model = empty_report("REPORT-REPEATED-EDGE", "Repeated operands remain separate graph edges");
    model.nodes = {{"DFG_REPEAT", "v0", "same value"}, {"DFG_REPEAT", "v1", "phi result"}};
    model.edges = {{"DFG_REPEAT", "v0", "v1", "edge-1", "phi-input", 1U, "exact"},
                   {"DFG_REPEAT", "v0", "v1", "edge-0", "phi-input", 0U, "exact"}};
    const auto actual = render_report(model);
    ASSERT_TRUE(actual);
    expect_fixed_report("repeated-edge.md", *actual);
}

/// Verifies recipes render AND-premises and OR-alternatives with their owner and precision metadata intact.
TEST(HypothesisReportContract, AndOrRecipesKeepOwnersPrecisionAndActivations) {
    const auto actual = render_report(and_or_report());
    ASSERT_TRUE(actual);
    expect_fixed_report("and-or-recipes.md", *actual);

    const auto baseline = fixed_report("and-or-recipes.md");
    ASSERT_TRUE(baseline);
    const auto must_reject_mutation = [&](std::string_view mutation, const auto& change) {
        auto mutated = and_or_report();
        change(mutated);
        const auto rendered = render_report(mutated);
        ASSERT_TRUE(rendered) << mutation;
        EXPECT_NE(*rendered, *baseline) << "The complete report failed to expose mutation " << mutation;
    };
    must_reject_mutation("operand", [](ReportModel& value) { value.edges.front().operand_ordinal = 7U; });
    must_reject_mutation("owner", [](ReportModel& value) { value.hypotheses.back().owner = "owner:fn-B"; });
    must_reject_mutation("precision", [](ReportModel& value) { value.edges.front().precision = "approximate"; });
    must_reject_mutation("activation", [](ReportModel& value) { value.recipes.front().activation = "withdrawn"; });
}

/// Verifies equal local value IDs remain separate when they belong to different graph snapshots.
TEST(HypothesisReportContract, GraphLocalIdsRemainScopedToTheirGraph) {
    auto model = empty_report("REPORT-GRAPH-LOCAL-ID", "Local IDs are interpreted with graph identity");
    model.nodes = {{"DFG_A", "v0", "graph A value"}, {"DFG_B", "v0", "graph B value"}};
    model.edges = {{"DFG_A", "v0", "v0", "edge-A", "self-reference", 0U, "exact"},
                   {"DFG_B", "v0", "v0", "edge-B", "self-reference", 0U, "exact"}};
    const auto actual = render_report(model);
    ASSERT_TRUE(actual);
    expect_fixed_report("graph-local-id-collision.md", *actual);
}

/// Verifies an unknown condition stays explicitly unknown instead of being simplified to true.
TEST(HypothesisReportContract, UnknownConditionIsPreserved) {
    auto model = empty_report("REPORT-UNKNOWN-CONDITION", "Missing path evidence remains unknown");
    model.conditions = {{"COND_0", "branch predicate was not retained", "unknown; neither true nor false"}};
    const auto actual = render_report(model);
    ASSERT_TRUE(actual);
    expect_fixed_report("unknown-condition.md", *actual);
}

/// Verifies Markdown and Mermaid escaping keeps quotes, pipes, and HTML-sensitive labels inert and readable.
TEST(HypothesisReportContract, EscapesQuotesPipesAndHtmlSensitiveLabels) {
    auto model = empty_report("REPORT-ESCAPING", "Markup-sensitive evidence remains literal");
    model.nodes = {{"DFG_SAFE", "v0", "value \"left|right\" <script>& 'tag' `tick`"}, {"DFG_SAFE", "v1", "result"}};
    model.edges = {{"DFG_SAFE", "v0", "v1", "edge|0", "data|flow", 0U, "exact"}};
    model.diagnostics = {{"DIAG|HTML", "quote \" pipe | tag <danger> & apostrophe '"}};
    const auto actual = render_report(model);
    ASSERT_TRUE(actual);
    expect_fixed_report("escaping-sensitive-labels.md", *actual);
}

/// Verifies malformed diagnostic bytes are replaced by a stable length marker rather than invalid report text.
TEST(HypothesisReportContract, InvalidUtf8DiagnosticUsesExplicitByteCountPolicy) {
    auto model = empty_report("REPORT-INVALID-UTF8", "Malformed diagnostic bytes remain observable safely");
    std::string invalid{"bad"};
    invalid.push_back(static_cast<char>(0xc0));
    invalid.push_back(static_cast<char>(0xaf));
    model.diagnostics = {{"DIAG-UTF8", invalid}};
    const auto actual = render_report(model);
    ASSERT_TRUE(actual);
    expect_fixed_report("invalid-utf8-diagnostic.md", *actual);
}

/// Verifies complete multiline errors remain in one table row with each line visibly separated.
TEST(HypothesisReportContract, MultilineErrorRetainsEveryLine) {
    auto model = empty_report("REPORT-MULTILINE-ERROR", "A diagnostic retains its full multiline cause");
    model.diagnostics = {{"DIAG-IO", "append failed\nflush failed\r\nreopen required"}};
    const auto actual = render_report(model);
    ASSERT_TRUE(actual);
    expect_fixed_report("multiline-error.md", *actual);
}

/// Verifies a malformed edge returns an error instead of a partial success-shaped report.
TEST(HypothesisReportContract, FailedRendererReturnsNoReportBody) {
    auto model = empty_report("REPORT-RENDER-FAILURE", "Invalid graph endpoints fail closed");
    model.nodes = {{"DFG_A", "v0", "source"}};
    model.edges = {{"DFG_A", "v0", "missing", "edge-bad", "data", 0U, "exact"}};
    const auto actual = render_report(model);
    ASSERT_FALSE(actual);
    EXPECT_TRUE(actual.error().find("outside its graph-local snapshot") != std::string::npos);
    expect_fixed_report("failed-renderer.md", render_failure_outcome(actual.error()));
}

/// Verifies before/after events render in causal order and do not collapse a multi-step delta.
TEST(HypothesisReportContract, MultiStepDeltaPreservesCausalOrder) {
    auto model = empty_report("REPORT-MULTI-STEP-DELTA", "Support mutation exposes each causal milestone");
    model.delta_steps = {"BEFORE: one root activation supports the owner.",
                         "AFTER: a second activation is added by an independent producer.",
                         "DELTA: withdrawing the first activation leaves the candidate grounded.",
                         "FINAL: withdrawing the last activation removes eligibility."};
    const auto actual = render_report(model);
    ASSERT_TRUE(actual);
    expect_fixed_report("multi-step-delta.md", *actual);
}

/// Verifies support invariants on a complete production registry fixture and detects representative copied-snapshot
/// defects.
TEST(HypothesisReportContract, RegistryInvariantCheckerFindsSnapshotMutations) {
    hypotheses::HypothesisStore store;
    std::vector<core::HypothesisRecord> records;
    records.push_back(core::HypothesisRecord::create(
        core::HypothesisIdentity{"OracleHypothesis.v1", core::SubjectRef{"invariant:root"}, "root", {}, {}}));
    records.push_back(core::HypothesisRecord::create(core::HypothesisIdentity{
        "OracleHypothesis.v1", core::SubjectRef{"invariant:child"}, "child", {}, {records.front().id}}));
    for (const auto& record : records)
        ASSERT_TRUE(store.add_hypothesis(record));
    auto root_recipe = store.add_derivation(core::DerivationRecord::create(records[0].id, "root-rule", {}));
    auto child_recipe =
        store.add_derivation(core::DerivationRecord::create(records[1].id, "child-rule", {records[0].id}));
    ASSERT_TRUE(root_recipe);
    ASSERT_TRUE(child_recipe);
    ASSERT_TRUE(store.activate(*root_recipe, core::SupportActivationId{"root-support"}));
    ASSERT_TRUE(store.activate(*child_recipe, core::SupportActivationId{"child-support"}));
    const std::vector<core::HypothesisId> hypothesis_ids{records[0].id, records[1].id};
    const std::vector<core::DerivationId> recipe_ids{*root_recipe, *child_recipe};
    const auto clean = collect_registry_snapshot(store, hypothesis_ids, recipe_ids);
    const auto clean_violations = check_registry_invariants(clean);
    ASSERT_TRUE(clean_violations.empty());

    auto missing_owner = clean;
    missing_owner.hypotheses.back().identity.required_references.push_back(core::HypothesisId{"hyp-missing-owner"});
    const auto owner_violations = check_registry_invariants(missing_owner);

    auto cycle = clean;
    cycle.recipes.back().premises.push_back(cycle.recipes.back().conclusion);
    const auto cycle_violations = check_registry_invariants(cycle);

    auto bad_index = clean;
    bad_index.subject_index.begin()->second.clear();
    const auto index_violations = check_registry_invariants(bad_index);

    auto bad_eligibility = clean;
    bad_eligibility.actual_eligible_hypotheses.clear();
    const auto eligibility_violations = check_registry_invariants(bad_eligibility);

    const bool all_mutations_detected = !owner_violations.empty() && !cycle_violations.empty() &&
                                        !index_violations.empty() && !eligibility_violations.empty();
    EXPECT_TRUE(clean_violations.empty() && all_mutations_detected)
        << "Clean snapshot violations=" << clean_violations.size()
        << ", mutation detections=" << owner_violations.size() << "/" << cycle_violations.size() << "/"
        << index_violations.size() << "/" << eligibility_violations.size();

    std::string report = "# REPORT-SNAPSHOT-INVARIANTS - Complete registry contract\n\n";
    report += "| Check | Violations | Result |\n|---|---:|---|\n";
    report += "| Complete real registry snapshot | " + std::to_string(clean_violations.size()) + " | clean |\n";
    report += "| Missing owner mutation | " + std::to_string(owner_violations.size()) + " | detected |\n";
    report += "| Proof cycle mutation | " + std::to_string(cycle_violations.size()) + " | detected |\n";
    report += "| Subject-index mutation | " + std::to_string(index_violations.size()) + " | detected |\n";
    report += "| Eligibility mutation | " + std::to_string(eligibility_violations.size()) + " | detected |\n";
    expect_fixed_report("snapshot-invariants.md", report);
}

/// Verifies an independent finite reference model agrees with production after deterministic support mutations.
TEST(HypothesisReportContract, ReferenceSupportOracleTracksAndOrAndWithdrawals) {
    hypotheses::HypothesisStore store;
    auto owner = core::HypothesisRecord::create(
        core::HypothesisIdentity{"OracleHypothesis.v1", core::SubjectRef{"oracle:owner"}, "owner", {}, {}});
    auto left = core::HypothesisRecord::create(
        core::HypothesisIdentity{"OracleHypothesis.v1", core::SubjectRef{"oracle:left"}, "left", {}, {}});
    auto right = core::HypothesisRecord::create(
        core::HypothesisIdentity{"OracleHypothesis.v1", core::SubjectRef{"oracle:right"}, "right", {}, {}});
    auto alternate = core::HypothesisRecord::create(
        core::HypothesisIdentity{"OracleHypothesis.v1", core::SubjectRef{"oracle:alternate"}, "alternate", {}, {}});
    auto field = core::HypothesisRecord::create(
        core::HypothesisIdentity{"OracleHypothesis.v1", core::SubjectRef{"oracle:field"}, "field", {}, {owner.id}});
    const std::vector<core::HypothesisRecord> records{owner, left, right, alternate, field};
    for (const auto& record : records)
        ASSERT_TRUE(store.add_hypothesis(record));
    auto owner_recipe = store.add_derivation(core::DerivationRecord::create(owner.id, "owner-root", {}));
    auto left_recipe = store.add_derivation(core::DerivationRecord::create(left.id, "left-root", {}));
    auto right_recipe = store.add_derivation(core::DerivationRecord::create(right.id, "right-root", {}));
    auto alternate_recipe = store.add_derivation(core::DerivationRecord::create(alternate.id, "alternate-root", {}));
    auto and_recipe = store.add_derivation(core::DerivationRecord::create(field.id, "and-proof", {left.id, right.id}));
    auto or_recipe = store.add_derivation(core::DerivationRecord::create(field.id, "or-proof", {alternate.id}));
    ASSERT_TRUE(owner_recipe);
    ASSERT_TRUE(left_recipe);
    ASSERT_TRUE(right_recipe);
    ASSERT_TRUE(alternate_recipe);
    ASSERT_TRUE(and_recipe);
    ASSERT_TRUE(or_recipe);
    const std::vector<core::HypothesisId> hypothesis_ids{owner.id, left.id, right.id, alternate.id, field.id};
    const std::vector<core::DerivationId> recipe_ids{*owner_recipe,     *left_recipe, *right_recipe,
                                                     *alternate_recipe, *and_recipe,  *or_recipe};
    ASSERT_TRUE(store.activate(*owner_recipe, core::SupportActivationId{"owner-active"}));
    ASSERT_TRUE(store.activate(*left_recipe, core::SupportActivationId{"left-active"}));
    ASSERT_TRUE(store.activate(*right_recipe, core::SupportActivationId{"right-active"}));
    ASSERT_TRUE(store.activate(*alternate_recipe, core::SupportActivationId{"alternate-root"}));
    ASSERT_TRUE(store.activate(*and_recipe, core::SupportActivationId{"and-active"}));

    std::string report = "# REPORT-REFERENCE-SUPPORT - Independent whole-set oracle\n\n";
    report += "The evaluator repeatedly scans declared records; it does not call the registry eligibility routine.\n\n";
    bool all_stages_match = true;
    const auto check_stage = [&](std::string_view stage) {
        const auto snapshot = collect_registry_snapshot(store, hypothesis_ids, recipe_ids);
        const auto reference = evaluate_reference_support(
            ReferenceSupportSnapshot{snapshot.hypotheses, snapshot.recipes, snapshot.active_recipes});
        const bool hypotheses_match = reference.hypotheses == snapshot.actual_eligible_hypotheses;
        const bool recipes_match = reference.recipes == snapshot.actual_eligible_recipes;
        all_stages_match &= hypotheses_match && recipes_match;
        report +=
            "### " + std::string{stage} + "\n\n| Hypothesis | Reference eligible | Production eligible | Match |\n";
        report += "|---|---|---|---|\n";
        for (std::size_t index = 0; index < snapshot.hypotheses.size(); ++index) {
            const auto& hypothesis = snapshot.hypotheses[index];
            const bool expected = reference.hypotheses.contains(hypothesis.id);
            const bool actual = snapshot.actual_eligible_hypotheses.contains(hypothesis.id);
            report += "| H" + std::to_string(index) + " (" + hypothesis.id.value() + ") | " +
                      (expected ? "yes" : "no") + " | " + (actual ? "yes" : "no") + " | " +
                      (expected == actual ? "match" : "mismatch") + " |\n";
        }
        report += "\n| Recipe | Reference eligible | Production eligible | Match |\n|---|---|---|---|\n";
        for (std::size_t index = 0; index < snapshot.recipes.size(); ++index) {
            const auto& recipe = snapshot.recipes[index];
            const bool expected = reference.recipes.contains(recipe.id);
            const bool actual = snapshot.actual_eligible_recipes.contains(recipe.id);
            report += "| R" + std::to_string(index) + " (" + recipe.id.value() + ") | " + (expected ? "yes" : "no") +
                      " | " + (actual ? "yes" : "no") + " | " + (expected == actual ? "match" : "mismatch") + " |\n";
        }
        report += "\n";
    };
    check_stage("initial AND support");

    ASSERT_TRUE(store.activate(*or_recipe, core::SupportActivationId{"or-active"}));
    check_stage("activate OR alternative");
    ASSERT_TRUE(store.withdraw(core::SupportActivationId{"left-active"}));
    check_stage("withdraw one AND premise");
    ASSERT_TRUE(store.withdraw(core::SupportActivationId{"alternate-root"}));
    check_stage("withdraw OR premise support");
    ASSERT_TRUE(store.withdraw(core::SupportActivationId{"or-active"}));
    check_stage("withdraw final OR proof");
    const auto retired_retry = store.activate(*or_recipe, core::SupportActivationId{"or-active"});
    all_stages_match &= !retired_retry;
    EXPECT_TRUE(all_stages_match)
        << "Independent reference mismatch or retired support activation incorrectly resurrected.";
    report += "- Retired activation retry: " + std::string{retired_retry ? "unexpectedly accepted" : "rejected"} +
              "; the one-shot tag cannot resurrect support.\n";
    expect_fixed_report("reference-support-oracle.md", report);
}

/// Verifies a fixed-seed family of acyclic registries against the independent whole-set support evaluator.
TEST(HypothesisReportContract, RandomizedAcyclicSupportGraphsMatchReferenceModel) {
    constexpr std::size_t fixture_count = 24U;
    constexpr std::size_t hypotheses_per_fixture = 8U;
    std::mt19937 generator{0x5eedU};
    bool every_fixture_matches = true;
    std::size_t hypothesis_comparisons{};
    std::size_t recipe_comparisons{};
    std::string report = "# REPORT-REFERENCE-RANDOMIZED - Fixed-seed acyclic support oracle\n\n";
    report += "| Fixture | Row kind | Stable identity | Reference eligible | Production eligible | Result |\n";
    report += "|---:|---|---|---|---|---|\n";

    for (std::size_t fixture_index = 0; fixture_index < fixture_count; ++fixture_index) {
        hypotheses::HypothesisStore store;
        std::vector<core::HypothesisRecord> records;
        records.reserve(hypotheses_per_fixture);
        for (std::size_t hypothesis_index = 0; hypothesis_index < hypotheses_per_fixture; ++hypothesis_index) {
            std::vector<core::HypothesisId> owners;
            // Owner links point only to already registered fixture rows, keeping generated references exact.
            if (hypothesis_index > 1U && generator() % 4U == 0U) {
                const auto owner_index = static_cast<std::size_t>(generator()) % hypothesis_index;
                owners.push_back(records[owner_index].id);
            }
            const auto subject = "random:" + std::to_string(fixture_index) + ":" + std::to_string(hypothesis_index);
            records.push_back(core::HypothesisRecord::create(core::HypothesisIdentity{
                "OracleHypothesis.v1", core::SubjectRef{subject}, "payload:" + subject, {}, std::move(owners)}));
            ASSERT_TRUE(store.add_hypothesis(records.back()));
        }

        std::vector<core::DerivationId> recipe_ids;
        for (std::size_t hypothesis_index = 0; hypothesis_index < hypotheses_per_fixture; ++hypothesis_index) {
            const auto recipe_count = hypothesis_index == 0U ? 1U : static_cast<std::size_t>(generator() % 3U);
            for (std::size_t recipe_index = 0; recipe_index < recipe_count; ++recipe_index) {
                std::vector<core::HypothesisId> premises;
                if (hypothesis_index > 0U) {
                    // Restrict proof inputs to earlier rows so these generated cases exercise support semantics,
                    // while cycle rejection remains a separate invariant mutation.
                    const auto maximum_premises = std::min<std::size_t>(3U, hypothesis_index);
                    const auto premise_count = 1U + static_cast<std::size_t>(generator()) % maximum_premises;
                    std::set<std::size_t> premise_indexes;
                    while (premise_indexes.size() < premise_count)
                        premise_indexes.insert(static_cast<std::size_t>(generator()) % hypothesis_index);
                    for (const auto premise_index : premise_indexes)
                        premises.push_back(records[premise_index].id);
                }
                const auto recipe_key = "random:" + std::to_string(fixture_index) + ":" +
                                        std::to_string(hypothesis_index) + ":" + std::to_string(recipe_index);
                auto recipe = store.add_derivation(
                    core::DerivationRecord::create(records[hypothesis_index].id, recipe_key, std::move(premises)));
                ASSERT_TRUE(recipe);
                recipe_ids.push_back(*recipe);
                // Keep one grounded seed in every fixture; all later random activation choices can still be inert.
                if (hypothesis_index == 0U || generator() % 2U == 0U)
                    ASSERT_TRUE(store.activate(*recipe, core::SupportActivationId{recipe_key + ":active"}));
            }
        }

        std::vector<core::HypothesisId> hypothesis_ids;
        for (const auto& record : records)
            hypothesis_ids.push_back(record.id);
        const auto snapshot = collect_registry_snapshot(store, hypothesis_ids, recipe_ids);
        const auto reference = evaluate_reference_support(
            ReferenceSupportSnapshot{snapshot.hypotheses, snapshot.recipes, snapshot.active_recipes});
        const bool hypotheses_match = reference.hypotheses == snapshot.actual_eligible_hypotheses;
        const bool recipes_match = reference.recipes == snapshot.actual_eligible_recipes;
        every_fixture_matches &= hypotheses_match && recipes_match;
        hypothesis_comparisons += snapshot.hypotheses.size();
        recipe_comparisons += snapshot.recipes.size();
        for (std::size_t hypothesis_index = 0; hypothesis_index < snapshot.hypotheses.size(); ++hypothesis_index) {
            const auto& hypothesis = snapshot.hypotheses[hypothesis_index];
            const bool expected = reference.hypotheses.contains(hypothesis.id);
            const bool actual = snapshot.actual_eligible_hypotheses.contains(hypothesis.id);
            report += "| " + std::to_string(fixture_index) + " | hypothesis | H" + std::to_string(hypothesis_index) +
                      " (" + hypothesis.id.value() + ") | " + (expected ? "yes" : "no") + " | " +
                      (actual ? "yes" : "no") + " | " + (expected == actual ? "match" : "mismatch") + " |\n";
        }
        for (std::size_t recipe_index = 0; recipe_index < snapshot.recipes.size(); ++recipe_index) {
            const auto& recipe = snapshot.recipes[recipe_index];
            const bool expected = reference.recipes.contains(recipe.id);
            const bool actual = snapshot.actual_eligible_recipes.contains(recipe.id);
            report += "| " + std::to_string(fixture_index) + " | recipe | R" + std::to_string(recipe_index) + " (" +
                      recipe.id.value() + ") | " + (expected ? "yes" : "no") + " | " + (actual ? "yes" : "no") + " | " +
                      (expected == actual ? "match" : "mismatch") + " |\n";
        }
    }

    EXPECT_TRUE(every_fixture_matches) << "A deterministic generated support graph disagreed with the independent "
                                          "whole-set evaluator.";
    report += "\n- Fixed generator seed: 0x5eed.\n";
    report += "- Proposition membership comparisons: " + std::to_string(hypothesis_comparisons) + ".\n";
    report += "- Recipe membership comparisons: " + std::to_string(recipe_comparisons) + ".\n";
    report +=
        "- Generated graph result: " + std::string{every_fixture_matches ? "all matched" : "mismatch detected"} + ".\n";
    expect_fixed_report("randomized-support-oracle.md", report);
}

} // namespace
} // namespace recode::runtime::tests
