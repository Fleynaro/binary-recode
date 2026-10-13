// Module purpose: This test module verifies that known P-Code instructions receive stable analyzer-facing families,
// comparison domains, and conservative effects while unknown instructions remain explicit barriers. Its report golden
// makes the allowed normalized meanings readable without erasing each original opcode identity.
module;

#include <gtest/gtest.h>

export module recode.core.tests.pcode_semantics;

import std;
import recode.core;

namespace recode::core::tests {
namespace {

/// Captures the exact semantic output expected to remain visible for one original opcode.
struct PcodeSemanticsReportRow final {
    /// Native or provider opcode spelling that remains authoritative in the graph.
    std::string_view opcode;
    /// Stable analyzer-facing family derived without rewriting the opcode.
    PcodeSemanticKind kind{};
    /// Signedness or comparison domain retained for predicate analysis.
    PcodeComparisonDomain comparison_domain{};
    /// Known direct memory-read effect for the operation.
    bool reads_memory{};
    /// Known direct memory-write effect for the operation.
    bool writes_memory{};
    /// Whether the operation invokes a known direct callee.
    bool may_call{};
    /// Whether the operation selects a different control-flow path.
    bool changes_control_flow{};
    /// Whether some inputs may prevent an ordinary operation result.
    bool may_trap{};
    /// Whether additional unmodeled effects require a conservative barrier.
    bool unknown_effect{};
};

/// Enumerates every assigned portable opcode in its stable numeric order, omitting only reserved holes.
/// @return All known enum values through the current final opcode, independent of sparse numeric gaps.
[[nodiscard]] std::vector<PcodeOpcode> declared_pcode_opcodes() {
    std::vector<PcodeOpcode> result;
    const auto final_value = std::to_underlying(PcodeOpcode::spull);
    for (std::uint32_t raw_value = 1U; raw_value <= final_value; ++raw_value) {
        const auto opcode = static_cast<PcodeOpcode>(raw_value);
        if (pcode_opcode_name(opcode) != "UNKNOWN")
            result.push_back(opcode);
    }
    return result;
}

/// Renders a complete deterministic report for every declared opcode and unknown-operation barriers.
/// @return Canonical English Markdown with every non-applicable semantic layer stated explicitly.
[[nodiscard]] std::string render_pcode_semantics_report() {
    const auto opcodes = declared_pcode_opcodes();
    std::vector<PcodeSemanticsReportRow> rows;
    rows.reserve(opcodes.size() + 2U);
    for (const auto opcode : opcodes) {
        const auto spelling = pcode_opcode_name(opcode);
        const auto semantics = pcode_operation_semantics(opcode);
        rows.push_back(PcodeSemanticsReportRow{spelling, semantics.kind, semantics.comparison_domain,
                                               semantics.effects.reads_memory, semantics.effects.writes_memory,
                                               semantics.effects.may_call, semantics.effects.changes_control_flow,
                                               semantics.effects.may_trap, semantics.effects.unknown_effect});
    }
    rows.push_back(PcodeSemanticsReportRow{"UNKNOWN", PcodeSemanticKind::opaque, PcodeComparisonDomain::none, false,
                                           false, false, false, false, true});
    rows.push_back(PcodeSemanticsReportRow{"VENDOR_FENCE", PcodeSemanticKind::opaque, PcodeComparisonDomain::none,
                                           false, false, false, false, false, true});

    std::string report;
    report += "# IR-03 / F21 — P-Code Semantic Families and Conservative Effects\n\n";
    report += "## 1. Scenario and contract\n\n";
    report += "Classify stable opcode families while retaining the original instruction spelling and exact operand "
              "graph. Unknown operations and native effect boundaries must remain conservative.\n\n";
    report += "Normalization schema: `" + std::string{pcode_semantics_version} + "`.\n\n";
    report += "## 2. Inputs\n\n";
    report += "| Numeric value | Original opcode |\n|---:|---|\n";
    for (const auto opcode : opcodes)
        report += "| `" + std::to_string(std::to_underlying(opcode)) + "` | `" +
                  std::string{pcode_opcode_name(opcode)} + "` |\n";
    report += "| `0` | `UNKNOWN` |\n| `outside declared range` | `VENDOR_FENCE` |\n";
    report +=
        "\nPure core vocabulary test; no binary, ABI model, prototype, or seeded semantic hypothesis is supplied.\n\n";
    report += "## 3. Snapshot ledger\n\nNot applicable: classification is a pure deterministic mapping with no project "
              "history.\n\n";
    report += "## 4. Decoded CFG and matching High CFG\n\n"
              "Not applicable: the test classifies operations and does not construct a function graph.\n\n";
    report += "## 5. DFG semantic inventory\n\n";
    report += "| Opcode | Family | Comparison domain | Read | Write | Call | Control | Trap | Unknown effect |\n";
    report += "|---|---|---|---:|---:|---:|---:|---:|---:|\n";
    for (const auto& row : rows) {
        report += "| `" + std::string{row.opcode} + "` | `" + std::string{pcode_semantic_kind_name(row.kind)} +
                  "` | `" + std::string{pcode_comparison_domain_name(row.comparison_domain)} + "` | " +
                  (row.reads_memory ? "yes" : "no") + " | " + (row.writes_memory ? "yes" : "no") + " | " +
                  (row.may_call ? "yes" : "no") + " | " + (row.changes_control_flow ? "yes" : "no") + " | " +
                  (row.may_trap ? "yes" : "no") + " | " + (row.unknown_effect ? "yes" : "no") + " |\n";
    }
    report += "\nThe family never replaces the exact opcode or implies equal operand widths, types, addresses, or "
              "values.\n\n";
    report +=
        "## 6. Memory observations\n\n"
        "`LOAD` and `STORE` expose direct read/write effects only; address expressions, alias proofs, access "
        "ranges, and reaching definitions are not inferred here. Effect barriers may invalidate memory facts.\n\n";
    report += "## 7. Conditions and occurrences\n\n"
              "Signed, unsigned, floating-point, and bit-pattern comparisons stay distinguishable. No condition "
              "expression, guard precision, or route feasibility is inferred.\n\n";
    report += "## 8. Hypotheses and support graph\n\n"
              "Not applicable: this portable opcode table publishes no hypotheses or support recipes.\n\n";
    report += "## 9. Type relationships\n\nNot applicable: opcode families provide no type relationship evidence.\n\n";
    report += "## 10. Recovered fields, layouts, prototypes, and tags\n\n"
              "Not applicable: normalized categories do not recover declarations or semantic tags.\n\n";
    report += "## 11. Resolution and selected outputs\n\n"
              "Not applicable: the test selects no hypothesis or compatibility projection.\n\n";
    report += "## 12. Query transcript\n\nNot applicable: no runtime query API is invoked.\n\n";
    report += "## 13. BEFORE / AFTER / DELTA\n\n"
              "Not applicable: classification is read-only and has no publication lifecycle.\n\n";
    report += "## 14. Invariant and oracle results\n\n";
    report += "- The original opcode spelling is retained in every report row.\n";
    report += "- Signed and unsigned integer ordering use distinct comparison domains.\n";
    report += "- Direct loads/stores are separated from unknown call and processor effects.\n";
    report += "- Unknown operations are opaque and carry a conservative effect barrier.\n";
    return report;
}

/// Writes a generated report and reads its checked-in baseline without replacing that baseline.
/// @param report Complete deterministic report body generated by the semantic table.
/// @return Pair of generated output and baseline text, or the first file-system diagnostic.
[[nodiscard]] std::expected<std::pair<std::string, std::string>, std::string>
write_and_read_pcode_semantics_report(std::string report) {
    const auto generated_path = std::filesystem::path{RECODE_HYPOTHESIS_CORE_REPORT_DIR} / "pcode-semantics.md";
    std::error_code error;
    std::filesystem::create_directories(generated_path.parent_path(), error);
    if (error)
        return std::unexpected("Unable to create generated P-Code semantics report directory: " + error.message());
    std::ofstream generated(generated_path, std::ios::binary | std::ios::trunc);
    if (!generated)
        return std::unexpected("Unable to open generated P-Code semantics report.");
    generated.write(report.data(), static_cast<std::streamsize>(report.size()));
    generated.close();
    if (!generated)
        return std::unexpected("Unable to finish generated P-Code semantics report.");

    const auto baseline_path = std::filesystem::path{RECODE_CORE_TEST_SOURCE_DIR} / "reports" / "pcode-semantics.md";
    // The contract is Markdown text; text mode normalizes checkout line endings without relaxing content equality.
    std::ifstream baseline(baseline_path);
    if (!baseline)
        return std::unexpected("Reviewed P-Code semantics golden is missing: " + baseline_path.string());
    return std::pair{std::move(report),
                     std::string{std::istreambuf_iterator<char>{baseline}, std::istreambuf_iterator<char>{}}};
}

} // namespace

/// Verifies every declared opcode has a deliberate family instead of silently falling into unknown semantics.
TEST(PcodeSemantics, EveryDeclaredOpcodeHasARecognizedFamily) {
    const auto known_opcodes = declared_pcode_opcodes();
    ASSERT_EQ(known_opcodes.size(), 73U);
    for (const auto opcode : known_opcodes) {
        const auto spelling = pcode_opcode_name(opcode);
        const auto semantics = pcode_operation_semantics(opcode);
        EXPECT_NE(spelling, "UNKNOWN") << std::to_underlying(opcode);
        EXPECT_NE(semantics.kind, PcodeSemanticKind::opaque) << spelling;
    }
}

/// Verifies comparison ordering and direct memory/call effects remain distinct and unknown operations fail closed.
TEST(PcodeSemantics, KeepsOrderingDomainsAndUnknownEffectsConservative) {
    const auto signed_less = pcode_operation_semantics("INT_SLESS");
    const auto unsigned_less = pcode_operation_semantics("INT_LESS");
    const auto float_less = pcode_operation_semantics("FLOAT_LESS");
    EXPECT_EQ(signed_less.comparison_domain, PcodeComparisonDomain::signed_integer);
    EXPECT_EQ(unsigned_less.comparison_domain, PcodeComparisonDomain::unsigned_integer);
    EXPECT_EQ(float_less.comparison_domain, PcodeComparisonDomain::floating_point);
    EXPECT_EQ(pcode_operation_semantics("BOOL_AND").kind, PcodeSemanticKind::boolean_logic);
    EXPECT_EQ(pcode_operation_semantics("INT_ZEXT").kind, PcodeSemanticKind::conversion);
    EXPECT_EQ(pcode_operation_semantics("PIECE").kind, PcodeSemanticKind::bit_slice);
    EXPECT_EQ(pcode_operation_semantics("PTRADD").kind, PcodeSemanticKind::pointer_arithmetic);
    EXPECT_EQ(pcode_operation_semantics("MULTIEQUAL").kind, PcodeSemanticKind::merge);

    const auto load = pcode_operation_semantics("LOAD");
    const auto store = pcode_operation_semantics("STORE");
    EXPECT_TRUE(load.effects.reads_memory);
    EXPECT_FALSE(load.effects.writes_memory);
    EXPECT_TRUE(load.effects.may_trap);
    EXPECT_FALSE(load.effects.unknown_effect);
    EXPECT_FALSE(store.effects.reads_memory);
    EXPECT_TRUE(store.effects.writes_memory);
    EXPECT_TRUE(store.effects.may_trap);
    EXPECT_FALSE(store.effects.unknown_effect);
    EXPECT_TRUE(pcode_operation_semantics("INT_SDIV").effects.may_trap);
    EXPECT_FALSE(pcode_operation_semantics("INT_ADD").effects.may_trap);

    const auto call = pcode_operation_semantics("CALLIND");
    EXPECT_EQ(call.kind, PcodeSemanticKind::indirect_call);
    EXPECT_TRUE(call.effects.may_call);
    EXPECT_TRUE(call.effects.changes_control_flow);
    EXPECT_TRUE(call.effects.unknown_effect);
    EXPECT_FALSE(call.effects.reads_memory);
    EXPECT_FALSE(call.effects.writes_memory);
    for (const auto opcode : {"INDIRECT", "CALLOTHER", "VENDOR_FENCE"}) {
        const auto barrier = pcode_operation_semantics(opcode);
        EXPECT_TRUE(barrier.effects.unknown_effect) << opcode;
        EXPECT_FALSE(barrier.effects.may_call) << opcode;
        EXPECT_FALSE(barrier.effects.writes_memory) << opcode;
    }
    EXPECT_EQ(pcode_operation_semantics("COPY").effects, PcodeEffectSummary{});
}

/// Verifies lowercase native Ghidra mnemonics receive the same analyzer family without rewriting their stored names.
TEST(PcodeSemantics, ClassifiesNativeLowercaseMnemonicsLikeProviderSpellings) {
    for (const auto& [native_name, provider_name] : std::array<std::pair<std::string_view, std::string_view>, 4>{
             {{"load", "LOAD"}, {"store", "STORE"}, {"int_sless", "INT_SLESS"}, {"callind", "CALLIND"}}})
        EXPECT_EQ(pcode_operation_semantics(native_name), pcode_operation_semantics(provider_name)) << native_name;
}

/// Compares the full opcode/effect inventory against the reviewed Markdown contract.
TEST(PcodeSemantics, ReportMatchesReviewedCompleteGolden) {
    const auto report = write_and_read_pcode_semantics_report(render_pcode_semantics_report());
    ASSERT_TRUE(report) << (report ? "" : report.error());
    EXPECT_EQ(report->first, report->second);
}

} // namespace recode::core::tests
