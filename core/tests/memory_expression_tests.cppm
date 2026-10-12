// Module purpose: This test module checks graph-scoped affine memory expressions, modular arithmetic, conservative
// same-block reaching-write effects, unknown cases, and typed graph paging. Reviewed report goldens make both address
// normalization and write-to-load certainty reviewable without treating symbolic equality as general alias evidence.
module;

#include <gtest/gtest.h>

export module recode.core.tests.memory_expression;

import std;
import recode.core;

namespace recode::core::tests {
namespace {

/// Creates one small affine graph with reordered add terms, a repeated term, and different access widths.
/// @return Deterministic graph input whose first two LOAD addresses normalize equally.
MemoryExpressionGraphInput make_affine_memory_graph() {
    MemoryExpressionGraphInput graph;
    graph.graph_scope = "dfg.memory-affine.fixture";
    graph.values = {{0U, "const", 1U, 4U},    {1U, "register", 8U, 8U}, {2U, "unique", 16U, 8U},
                    {3U, "const", 3U, 8U},    {5U, "unique", 0U, 8U},   {6U, "unique", 0U, 8U},
                    {7U, "unique", 0U, 8U},   {8U, "unique", 0U, 8U},   {9U, "unique", 0U, 8U},
                    {10U, "unique", 0U, 4U},  {11U, "unique", 0U, 8U},  {12U, "unique", 0U, 1U},
                    {13U, "unique", 0U, 16U}, {14U, "unique", 0U, 2U}};
    graph.operations = {{10U, "INT_ADD", "ram", 0x1000U, 5U, {1U, 2U}, std::nullopt},
                        {11U, "INT_ADD", "ram", 0x1001U, 6U, {2U, 1U}, std::nullopt},
                        {12U, "INT_ADD", "ram", 0x1002U, 7U, {1U, 1U}, std::nullopt},
                        {13U, "INT_MULT", "ram", 0x1003U, 8U, {3U, 1U}, std::nullopt},
                        {14U, "INT_ADD", "ram", 0x1004U, 9U, {8U, 2U}, std::nullopt},
                        {100U, "LOAD", "ram", 0x1010U, 10U, {0U, 5U}, AddressSpaceId{"ram"}},
                        {101U, "load", "ram", 0x1011U, 11U, {0U, 6U}, AddressSpaceId{"ram"}},
                        {102U, "STORE", "ram", 0x1012U, std::nullopt, {0U, 7U, 2U}, AddressSpaceId{"ram"}},
                        {103U, "LOAD", "ram", 0x1013U, 12U, {0U, 9U}, AddressSpaceId{"ram"}},
                        {104U, "LOAD", "ram", 0x1014U, 13U, {0U, 5U}, AddressSpaceId{"ram"}},
                        {105U, "LOAD", "ram", 0x1015U, 14U, {0U, 5U}, AddressSpaceId{"ram"}},
                        {106U, "STORE", "ram", 0x1016U, std::nullopt, {0U, 5U, 2U}, AddressSpaceId{"ram"}}};
    return graph;
}

/// Finds one exact memory operation observation from the graph-derived list.
/// @param observations Derived access records in native operation order.
/// @param operation_id Graph-local native operation identity to find.
/// @return Matching observation or null when the fixture did not retain that site.
const MemoryAccessObservation* find_access(const std::vector<MemoryAccessObservation>& observations,
                                           std::uint64_t operation_id) {
    const auto found = std::ranges::find(observations, operation_id, &MemoryAccessObservation::operation_id);
    return found == observations.end() ? nullptr : &*found;
}

/// Finds one exact LOAD flow result from the graph-derived ordered observations.
/// @param observations Derived same-block memory-flow rows in native LOAD order.
/// @param operation_id Graph-local LOAD identity to find.
/// @return Matching observation or null when the fixture did not retain that load.
const MemoryFlowObservation* find_flow(const std::vector<MemoryFlowObservation>& observations,
                                       std::uint64_t operation_id) {
    const auto found = std::ranges::find(observations, operation_id, &MemoryFlowObservation::load_operation_id);
    return found == observations.end() ? nullptr : &*found;
}

/// Creates one ordered High P-Code row with an optional target memory selector for flow fixtures.
/// @param id Stable graph-local operation sequence identity.
/// @param opcode Exact P-Code spelling whose effects are classified without rewriting the stored text.
/// @param output_value Optional result Varnode defined by the operation.
/// @param input_values Ordered graph-local Varnode operands, including memory selector operand zero.
/// @param parent_block Exact basic block used for within-block reaching-write order, or absent when the operation is
/// unlocated.
/// @param memory_space Target address space for LOAD/STORE, absent for non-memory operations.
/// @return A complete operation record suitable for DFG encoding and pure flow analysis.
HighPcodeOperation make_memory_flow_operation(std::uint64_t id, std::string opcode,
                                              std::optional<std::uint32_t> output_value,
                                              std::vector<std::uint32_t> input_values,
                                              std::optional<std::uint32_t> parent_block,
                                              std::optional<AddressSpaceId> memory_space = std::nullopt) {
    return HighPcodeOperation{
        id, std::move(opcode),      0U, "ram", id + 0x1000U, output_value, std::move(input_values), parent_block, {},
        {}, std::move(memory_space)};
}

/// Writes and compares the complete deterministic memory-expression report against its reviewed source baseline.
/// @param actual Complete generated report text for the affine fixture.
/// @return No value when canonical report text matches; otherwise a filesystem or comparison diagnostic.
std::optional<std::string> verify_memory_expression_report(std::string_view actual) {
    const auto generated_path =
        std::filesystem::path{RECODE_HYPOTHESIS_CORE_REPORT_DIR} / "memory-expression-inventory.md";
    std::error_code error;
    std::filesystem::create_directories(generated_path.parent_path(), error);
    if (error)
        return error.message();
    std::ofstream generated(generated_path, std::ios::binary | std::ios::trunc);
    if (!generated)
        return "unable to open generated memory-expression report";
    generated.write(actual.data(), static_cast<std::streamsize>(actual.size()));
    generated.close();
    if (!generated)
        return "unable to write generated memory-expression report";
    const auto baseline_path =
        std::filesystem::path{RECODE_CORE_TEST_SOURCE_DIR} / "reports" / "memory-expression-inventory.md";
    // Report content is text; text mode normalizes CRLF checkouts before preserving the full-content comparison.
    std::ifstream baseline(baseline_path);
    if (!baseline)
        return "reviewed memory-expression report baseline is missing";
    const std::string expected{std::istreambuf_iterator<char>{baseline}, std::istreambuf_iterator<char>{}};
    if (expected != actual)
        return "generated report differs from the complete reviewed baseline at " + generated_path.string();
    return std::nullopt;
}

/// Writes and compares the complete deterministic reaching-write report with its reviewed source baseline.
/// @param actual Complete generated report text for the same-block memory-flow fixture.
/// @return No value when canonical report text matches; otherwise a filesystem or comparison diagnostic.
std::optional<std::string> verify_memory_flow_report(std::string_view actual) {
    const auto generated_path = std::filesystem::path{RECODE_HYPOTHESIS_CORE_REPORT_DIR} / "memory-flow.md";
    std::error_code error;
    std::filesystem::create_directories(generated_path.parent_path(), error);
    if (error)
        return error.message();
    std::ofstream generated(generated_path, std::ios::binary | std::ios::trunc);
    if (!generated)
        return "unable to open generated memory-flow report";
    generated.write(actual.data(), static_cast<std::streamsize>(actual.size()));
    generated.close();
    if (!generated)
        return "unable to write generated memory-flow report";
    const auto baseline_path = std::filesystem::path{RECODE_CORE_TEST_SOURCE_DIR} / "reports" / "memory-flow.md";
    // Report content is text; text mode normalizes CRLF checkouts before preserving the full-content comparison.
    std::ifstream baseline(baseline_path);
    if (!baseline)
        return "reviewed memory-flow report baseline is missing";
    const std::string expected{std::istreambuf_iterator<char>{baseline}, std::istreambuf_iterator<char>{}};
    if (expected != actual)
        return "generated memory-flow report differs from the complete reviewed baseline at " + generated_path.string();
    return std::nullopt;
}

/// Verifies affine expressions from a graph payload can be paged through the same typed API as retained operations.
TEST(MemoryExpression, PagesDerivedAccessSitesFromTheExactDfg) {
    const auto cfg = HighControlFlowGraphPayload{std::string(64U, 'a'), {{0U, "ram", 0x1000U}}, {}};
    const auto encoded_cfg = encode_high_control_flow_graph_payload(cfg);
    ASSERT_TRUE(encoded_cfg) << encoded_cfg.error().message;
    const auto cfg_digest = graph_payload_sha256(*encoded_cfg);
    ASSERT_TRUE(cfg_digest) << cfg_digest.error().message;

    auto dfg = FunctionDataFlowGraphPayload{};
    dfg.export_fingerprint = cfg.export_fingerprint;
    dfg.high_cfg_digest = *cfg_digest;
    const auto fixture = make_affine_memory_graph();
    for (const auto& value : fixture.values)
        dfg.values.push_back(
            HighPcodeValue{value.id, value.address_space, value.offset, value.width_bytes, std::nullopt, {}});
    for (const auto& operation : fixture.operations)
        dfg.operations.push_back(HighPcodeOperation{operation.id,
                                                    operation.opcode,
                                                    0U,
                                                    operation.address_space,
                                                    operation.address,
                                                    operation.output_value,
                                                    operation.input_values,
                                                    std::nullopt,
                                                    {},
                                                    {},
                                                    operation.memory_space});
    for (const auto& operation : dfg.operations)
        if (operation.output_value)
            for (auto& value : dfg.values)
                if (value.id == *operation.output_value)
                    value.defining_operation = operation.id;

    const auto encoded_dfg = encode_function_data_flow_graph_payload(dfg);
    ASSERT_TRUE(encoded_dfg) << encoded_dfg.error().message;
    const auto page = page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded_dfg,
                                                    HighPcodeGraphSection::memory_accesses, 0U, 2U);
    ASSERT_TRUE(page) << page.error().message;
    EXPECT_EQ(page->total_items, 7U);
    ASSERT_EQ(page->items.size(), 2U);
    const auto* first = std::get_if<MemoryAccessObservation>(&page->items[0]);
    const auto* second = std::get_if<MemoryAccessObservation>(&page->items[1]);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    EXPECT_EQ(first->operation_id, 100U);
    EXPECT_EQ(second->operation_id, 101U);
    EXPECT_EQ(first->graph_scope, cfg.export_fingerprint);
    EXPECT_EQ(page->offset, 0U);
}

/// Verifies commutative equal-width address arithmetic canonicalizes while access sites and widths stay distinct.
TEST(MemoryExpression, CanonicalizesAddOrdersAndRetainsSeparateAccessRanges) {
    const auto result = derive_memory_access_observations(make_affine_memory_graph());
    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->size(), 7U);
    const auto* first = find_access(*result, 100U);
    const auto* reordered = find_access(*result, 101U);
    const auto* repeated = find_access(*result, 102U);
    const auto* scaled = find_access(*result, 103U);
    const auto* wide = find_access(*result, 104U);
    const auto* narrow = find_access(*result, 105U);
    const auto* same_address_store = find_access(*result, 106U);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(reordered, nullptr);
    ASSERT_NE(repeated, nullptr);
    ASSERT_NE(scaled, nullptr);
    ASSERT_NE(wide, nullptr);
    ASSERT_NE(narrow, nullptr);
    ASSERT_NE(same_address_store, nullptr);
    ASSERT_TRUE(first->address_expression);
    ASSERT_TRUE(reordered->address_expression);
    ASSERT_TRUE(repeated->address_expression);
    ASSERT_TRUE(scaled->address_expression);
    ASSERT_TRUE(wide->address_expression);
    ASSERT_TRUE(narrow->address_expression);
    ASSERT_TRUE(same_address_store->address_expression);
    EXPECT_TRUE(memory_expressions_equivalent(*first->address_expression, *reordered->address_expression));
    EXPECT_TRUE(memory_expressions_equivalent(*first->address_expression, *wide->address_expression));
    EXPECT_TRUE(memory_expressions_equivalent(*first->address_expression, *narrow->address_expression));
    EXPECT_TRUE(memory_expressions_equivalent(*first->address_expression, *same_address_store->address_expression));
    EXPECT_FALSE(memory_expressions_equivalent(*first->address_expression, *repeated->address_expression));
    EXPECT_FALSE(memory_expressions_equivalent(*first->address_expression, *scaled->address_expression));
    EXPECT_EQ(first->access_width_bytes, 4U);
    EXPECT_EQ(reordered->access_width_bytes, 8U);
    EXPECT_EQ(wide->access_width_bytes, 16U);
    EXPECT_EQ(narrow->access_width_bytes, 2U);
    EXPECT_EQ(same_address_store->direction, MemoryAccessDirection::write);
    EXPECT_EQ(same_address_store->access_width_bytes, 8U);
    EXPECT_EQ(first->direction, MemoryAccessDirection::read);
    EXPECT_EQ(repeated->direction, MemoryAccessDirection::write);
    EXPECT_EQ(repeated->value_id, 2U);
    ASSERT_EQ(repeated->address_expression->terms.size(), 1U);
    EXPECT_EQ(repeated->address_expression->terms.front().value_id, 1U);
    EXPECT_EQ(repeated->address_expression->terms.front().coefficient, 2U);

    std::ostringstream report;
    report << "# Memory Expression and Access Inventory\n\n"
              "The table preserves each native memory operation while equal-width modular address arithmetic is "
              "canonicalized within one exact graph. Access widths remain per-site facts.\n\n"
              "| Operation | Direction | Memory space | Address expression | Access width (bytes) | Value |\n"
              "|---:|---|---|---|---:|---:|\n";
    for (const auto& access : *result) {
        report << "| " << access.operation_id << " | " << memory_access_direction_name(access.direction) << " | `"
               << access.memory_space->name() << "` | `" << memory_expression_text(*access.address_expression) << "` | "
               << *access.access_width_bytes << " | " << *access.value_id << " |\n";
    }
    report << "\nOperations 100, 101, 104, 105, and 106 share one canonical address expression across read/write "
              "sites and 2/4/8/16-byte access widths. "
              "Operation 102 retains the repeated-term address `2*v1`; operation 103 retains the scaled term "
              "`3*v1`. These symbolic expressions are not alias, type, or reaching-store proofs.\n";
    const auto report_error = verify_memory_expression_report(report.str());
    ASSERT_FALSE(report_error) << report_error.value_or("");
}

/// Expands a width-preserving native cast after integer pointer addition and leaves narrowing casts opaque.
TEST(MemoryExpression, UsesNumericPcodeIdentityForNativeCastAndArithmeticSpellings) {
    MemoryExpressionGraphInput graph;
    graph.graph_scope = "dfg.native-cast-field.fixture";
    graph.values = {{0U, "register", 8U, 8U}, {1U, "const", 0x20U, 8U},  {2U, "unique", 0U, 8U},
                    {3U, "unique", 0U, 8U},   {4U, "const", 0x100U, 8U}, {5U, "unique", 0U, 4U}};
    graph.operations = {
        {10U, "+", "ram", 0x1000U, 2U, {0U, 1U}, std::nullopt, std::to_underlying(PcodeOpcode::int_add)},
        {11U, "(cast)", "ram", 0x1000U, 3U, {2U}, std::nullopt, std::to_underlying(PcodeOpcode::cast)},
        {12U, "load", "ram", 0x1000U, 5U, {4U, 3U}, AddressSpaceId{"ram"}, std::to_underlying(PcodeOpcode::load)}};

    const auto accesses = derive_memory_access_observations(graph);
    ASSERT_TRUE(accesses) << (accesses ? "" : accesses.error().message);
    ASSERT_EQ(accesses->size(), 1U);
    ASSERT_TRUE(accesses->front().address_expression);
    EXPECT_EQ(accesses->front().address_expression->displacement_bits, 0x20U);
    ASSERT_EQ(accesses->front().address_expression->terms.size(), 1U);
    EXPECT_EQ(accesses->front().address_expression->terms.front().value_id, 0U);
    EXPECT_EQ(accesses->front().access_width_bytes, 4U);

    // A narrowing cast is not a same-width bit-preserving address step, so its source offset cannot be carried through.
    auto narrowed = graph;
    narrowed.values[3U].width_bytes = 4U;
    const auto narrowed_accesses = derive_memory_access_observations(narrowed);
    ASSERT_TRUE(narrowed_accesses) << (narrowed_accesses ? "" : narrowed_accesses.error().message);
    ASSERT_EQ(narrowed_accesses->size(), 1U);
    ASSERT_TRUE(narrowed_accesses->front().address_expression);
    EXPECT_EQ(narrowed_accesses->front().address_expression->displacement_bits, 0U);
    ASSERT_EQ(narrowed_accesses->front().address_expression->terms.size(), 1U);
    EXPECT_EQ(narrowed_accesses->front().address_expression->terms.front().value_id, 3U);
    EXPECT_EQ(narrowed_accesses->front().address_expression->terms.front().atom_kind,
              MemoryExpressionAtomKind::residual);
}

/// Verifies High P-Code PTRADD and PTRSUB normalize by their numeric pointer semantics, not their rendered shape.
TEST(MemoryExpression, ExpandsScaledPointerArithmeticAndKeepsVariableIndexesAffine) {
    MemoryExpressionGraphInput graph;
    graph.graph_scope = "dfg.pointer-arithmetic-field.fixture";
    // Native High P-Code may carry a 32-bit index and element size alongside a 64-bit pointer result.
    graph.values = {{0U, "const", 1U, 4U},       {1U, "register", 8U, 8U}, {2U, "const", 2U, 4U},
                    {3U, "const", 8U, 4U},       {4U, "unique", 0U, 8U},   {5U, "unique", 0U, 4U},
                    {6U, "register", 0x18U, 4U}, {7U, "unique", 0U, 8U},   {8U, "unique", 0U, 4U},
                    {9U, "const", 0x20U, 4U},     {10U, "unique", 0U, 8U},  {11U, "unique", 0U, 4U}};
    graph.operations = {
        {10U, "PTRADD", "ram", 0x4000U, 4U, {1U, 2U, 3U}, std::nullopt,
         std::to_underlying(PcodeOpcode::ptradd)},
        {11U, "LOAD", "ram", 0x4001U, 5U, {0U, 4U}, AddressSpaceId{"ram"},
         std::to_underlying(PcodeOpcode::load)},
        {12U, "PTRADD", "ram", 0x4002U, 7U, {1U, 6U, 3U}, std::nullopt,
         std::to_underlying(PcodeOpcode::ptradd)},
        {13U, "LOAD", "ram", 0x4003U, 8U, {0U, 7U}, AddressSpaceId{"ram"},
         std::to_underlying(PcodeOpcode::load)},
        {14U, "PTRSUB", "ram", 0x4004U, 10U, {4U, 9U}, std::nullopt,
         std::to_underlying(PcodeOpcode::ptrsub)},
        {15U, "LOAD", "ram", 0x4005U, 11U, {0U, 10U}, AddressSpaceId{"ram"},
         std::to_underlying(PcodeOpcode::load)},
    };

    const auto accesses = derive_memory_access_observations(graph);
    ASSERT_TRUE(accesses) << (accesses ? "" : accesses.error().message);
    ASSERT_EQ(accesses->size(), 3U);
    const auto* fixed_scaled = find_access(*accesses, 11U);
    const auto* variable_scaled = find_access(*accesses, 13U);
    const auto* subfield = find_access(*accesses, 15U);
    ASSERT_NE(fixed_scaled, nullptr);
    ASSERT_NE(variable_scaled, nullptr);
    ASSERT_NE(subfield, nullptr);
    ASSERT_TRUE(fixed_scaled->address_expression);
    EXPECT_EQ(fixed_scaled->address_expression->displacement_bits, 0x10U);
    ASSERT_EQ(fixed_scaled->address_expression->terms.size(), 1U);
    EXPECT_EQ(fixed_scaled->address_expression->terms.front().value_id, 1U);
    EXPECT_EQ(fixed_scaled->address_expression->terms.front().coefficient, 1U);

    // A variable PTRADD index stays visible with its scale so array analysis can consider it without forcing a field.
    ASSERT_TRUE(variable_scaled->address_expression);
    EXPECT_EQ(variable_scaled->address_expression->displacement_bits, 0U);
    ASSERT_EQ(variable_scaled->address_expression->terms.size(), 2U);
    const auto scaled_index = std::ranges::find(variable_scaled->address_expression->terms, 6U,
                                                &MemoryExpressionTerm::value_id);
    ASSERT_NE(scaled_index, variable_scaled->address_expression->terms.end());
    EXPECT_EQ(scaled_index->coefficient, 8U);
    EXPECT_EQ(scaled_index->atom_kind, MemoryExpressionAtomKind::value);

    // PTRSUB is Ghidra's pointer-to-subfield operation, whose exact transfer adds its byte offset.
    ASSERT_TRUE(subfield->address_expression);
    EXPECT_EQ(subfield->address_expression->displacement_bits, 0x30U);
    ASSERT_EQ(subfield->address_expression->terms.size(), 1U);
    EXPECT_EQ(subfield->address_expression->terms.front().value_id, 1U);
}

/// Verifies negative displacement and wraparound remain bit-vector facts at their original address width.
TEST(MemoryExpression, PreservesNegativeDisplacementAndAddressWraparound) {
    MemoryExpressionGraphInput graph;
    graph.graph_scope = "dfg.memory-wrap.fixture";
    graph.values = {{0U, "const", 1U, 4U},  {1U, "register", 4U, 4U}, {2U, "const", 0xfffffffcU, 4U},
                    {3U, "const", 4U, 4U},  {4U, "unique", 0U, 4U},   {5U, "unique", 0U, 4U},
                    {6U, "unique", 0U, 4U}, {7U, "unique", 0U, 4U}};
    graph.operations = {{10U, "INT_ADD", "ram", 0x2000U, 4U, {1U, 2U}, std::nullopt},
                        {11U, "INT_ADD", "ram", 0x2001U, 5U, {4U, 3U}, std::nullopt},
                        {20U, "LOAD", "ram", 0x2010U, 6U, {0U, 4U}, AddressSpaceId{"ram"}},
                        {21U, "LOAD", "ram", 0x2011U, 7U, {0U, 5U}, AddressSpaceId{"ram"}}};
    const auto result = derive_memory_access_observations(graph);
    ASSERT_TRUE(result) << result.error().message;
    const auto* negative = find_access(*result, 20U);
    const auto* wrapped = find_access(*result, 21U);
    ASSERT_NE(negative, nullptr);
    ASSERT_NE(wrapped, nullptr);
    ASSERT_TRUE(negative->address_expression);
    ASSERT_TRUE(wrapped->address_expression);
    EXPECT_EQ(memory_expression_signed_displacement(*negative->address_expression), -4);
    EXPECT_EQ(memory_expression_signed_displacement(*wrapped->address_expression), 0);
    EXPECT_FALSE(memory_expressions_equivalent(*negative->address_expression, *wrapped->address_expression));
}

/// Verifies nonlinear or width-changing producers remain explicit residual SSA atoms and never merge graph scopes.
TEST(MemoryExpression, KeepsUnsupportedProducersAsResidualAndGraphScoped) {
    MemoryExpressionGraphInput graph;
    graph.graph_scope = "dfg.memory-residual.fixture";
    graph.values = {{0U, "const", 1U, 4U},  {1U, "register", 8U, 8U}, {2U, "unique", 16U, 8U}, {3U, "unique", 0U, 8U},
                    {4U, "unique", 0U, 8U}, {5U, "unique", 0U, 4U},   {6U, "unique", 0U, 8U},  {7U, "unique", 0U, 8U},
                    {8U, "unique", 0U, 8U}, {9U, "unique", 0U, 4U},   {10U, "unique", 0U, 4U}};
    graph.operations = {{10U, "INT_MULT", "ram", 0x3000U, 3U, {1U, 2U}, std::nullopt},
                        {11U, "INT_ADD", "ram", 0x3001U, 4U, {1U, 3U}, std::nullopt},
                        {12U, "INT_SEXT", "ram", 0x3002U, 7U, {9U}, std::nullopt},
                        {13U, "INT_ADD", "ram", 0x3003U, 8U, {6U, 7U}, std::nullopt},
                        {20U, "LOAD", "ram", 0x3010U, 5U, {0U, 4U}, AddressSpaceId{"ram"}},
                        {21U, "LOAD", "ram", 0x3011U, 10U, {0U, 8U}, AddressSpaceId{"ram"}}};
    const auto result = derive_memory_access_observations(graph);
    ASSERT_TRUE(result) << result.error().message;
    const auto* nonlinear = find_access(*result, 20U);
    const auto* extended = find_access(*result, 21U);
    ASSERT_NE(nonlinear, nullptr);
    ASSERT_NE(extended, nullptr);
    ASSERT_TRUE(nonlinear->address_expression);
    ASSERT_TRUE(extended->address_expression);
    ASSERT_EQ(nonlinear->address_expression->terms.size(), 2U);
    EXPECT_EQ(nonlinear->address_expression->terms[1].atom_kind, MemoryExpressionAtomKind::residual);
    EXPECT_EQ(nonlinear->address_expression->terms[1].value_id, 3U);
    ASSERT_EQ(extended->address_expression->terms.size(), 2U);
    EXPECT_EQ(extended->address_expression->terms[1].atom_kind, MemoryExpressionAtomKind::residual);
    EXPECT_EQ(extended->address_expression->terms[1].value_id, 7U);

    auto other_scope = graph;
    other_scope.graph_scope += ".second";
    const auto other_result = derive_memory_access_observations(other_scope);
    ASSERT_TRUE(other_result) << other_result.error().message;
    const auto* other = find_access(*other_result, 20U);
    ASSERT_NE(other, nullptr);
    ASSERT_TRUE(other->address_expression);
    EXPECT_FALSE(memory_expressions_equivalent(*nonlinear->address_expression, *other->address_expression));
}

/// Verifies missing selectors and malformed address operands stay visible without becoming expression equalities.
TEST(MemoryExpression, PreservesUnknownSpaceAndMalformedAccessSites) {
    MemoryExpressionGraphInput graph;
    graph.graph_scope = "dfg.memory-unknown.fixture";
    graph.values = {{0U, "const", 1U, 4U}, {1U, "register", 0U, 8U}, {2U, "unique", 0U, 4U}, {3U, "unique", 0U, 4U}};
    graph.operations = {{20U, "LOAD", "ram", 0x4000U, 2U, {0U, 1U}, std::nullopt},
                        {21U, "LOAD", "ram", 0x4001U, 3U, {0U, 1U}, std::nullopt},
                        {22U, "STORE", "ram", 0x4002U, std::nullopt, {0U}, std::nullopt}};
    const auto result = derive_memory_access_observations(graph);
    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->size(), 3U);
    const auto* first = find_access(*result, 20U);
    const auto* second = find_access(*result, 21U);
    const auto* malformed = find_access(*result, 22U);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    ASSERT_NE(malformed, nullptr);
    ASSERT_TRUE(first->address_expression);
    ASSERT_TRUE(second->address_expression);
    EXPECT_FALSE(memory_expressions_equivalent(*first->address_expression, *second->address_expression));
    EXPECT_FALSE(first->memory_space.has_value());
    EXPECT_EQ(malformed->direction, MemoryAccessDirection::write);
    EXPECT_FALSE(malformed->address_value_id.has_value());
    EXPECT_FALSE(malformed->address_expression.has_value());
    EXPECT_TRUE(malformed->expression_unknown_reason.has_value());
}

/// Verifies exact same-block writes, disjoint spaces, overwrite, partial range, ordering, and effect barriers.
TEST(MemoryFlow, ReportsOnlyUnclobberedFullRangeWritesAsMust) {
    const std::string graph_scope = "hyp_graph.memory-flow.fixture";
    const std::vector<HighPcodeValue> values{
        {0U, "const", 1U, 4U, std::nullopt, {}},
        {1U, "register", 0x20U, 8U, std::nullopt, {}},
        {2U, "const", 0x20U, 8U, std::nullopt, {}},
        {3U, "register", 0x100U, 4U, std::nullopt, {}},
        {4U, "unique", 0U, 8U, 10U, {}},
        {5U, "register", 0x300U, 8U, std::nullopt, {}},
        {6U, "unique", 0U, 4U, 12U, {}},
        {7U, "unique", 0U, 4U, 14U, {}},
        {8U, "unique", 0U, 4U, 16U, {}},
        {9U, "unique", 0U, 4U, 19U, {}},
        {10U, "unique", 0U, 4U, 21U, {}},
        {11U, "unique", 0U, 4U, 22U, {}},
        {12U, "unique", 0U, 4U, 26U, {}},
        {13U, "register", 0x104U, 2U, std::nullopt, {}},
        {14U, "const", 0x1000U, 8U, std::nullopt, {}},
        {15U, "const", 0x2000U, 8U, std::nullopt, {}},
        {16U, "unique", 0U, 4U, 29U, {}},
        {17U, "const", 8U, 8U, std::nullopt, {}},
        {18U, "unique", 0U, 8U, 30U, {}},
        {19U, "unique", 0U, 4U, 33U, {}},
    };
    const std::vector<HighPcodeOperation> operations{
        make_memory_flow_operation(10U, "INT_ADD", 4U, {1U, 2U}, 1U),
        make_memory_flow_operation(11U, "STORE", std::nullopt, {0U, 4U, 3U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(12U, "LOAD", 6U, {0U, 4U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(13U, "STORE", std::nullopt, {0U, 4U, 3U}, 1U, AddressSpaceId{"rom"}),
        make_memory_flow_operation(14U, "LOAD", 7U, {0U, 4U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(15U, "STORE", std::nullopt, {0U, 5U, 3U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(16U, "LOAD", 8U, {0U, 4U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(17U, "STORE", std::nullopt, {0U, 4U, 3U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(18U, "STORE", std::nullopt, {0U, 4U, 3U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(19U, "LOAD", 9U, {0U, 4U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(20U, "STORE", std::nullopt, {0U, 4U, 13U}, 2U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(21U, "LOAD", 10U, {0U, 4U}, 2U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(22U, "LOAD", 11U, {0U, 4U}, 3U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(23U, "STORE", std::nullopt, {0U, 4U, 3U}, 3U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(24U, "STORE", std::nullopt, {0U, 4U, 3U}, 4U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(25U, "CALL", std::nullopt, {}, 4U),
        make_memory_flow_operation(26U, "LOAD", 12U, {0U, 4U}, 4U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(27U, "STORE", std::nullopt, {0U, 14U, 3U}, 5U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(28U, "STORE", std::nullopt, {0U, 15U, 3U}, 5U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(29U, "LOAD", 16U, {0U, 14U}, 5U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(30U, "INT_ADD", 18U, {4U, 17U}, 6U),
        make_memory_flow_operation(31U, "STORE", std::nullopt, {0U, 4U, 3U}, 6U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(32U, "STORE", std::nullopt, {0U, 18U, 3U}, 6U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(33U, "LOAD", 19U, {0U, 4U}, 6U, AddressSpaceId{"ram"}),
    };

    const auto flow = derive_memory_flow_observations(graph_scope, values, operations);
    ASSERT_TRUE(flow) << flow.error().message;
    ASSERT_EQ(flow->size(), 9U);
    const auto* first = find_flow(*flow, 12U);
    const auto* after_disjoint_space = find_flow(*flow, 14U);
    const auto* after_unknown_alias = find_flow(*flow, 16U);
    const auto* after_overwrite = find_flow(*flow, 19U);
    const auto* partial_store = find_flow(*flow, 21U);
    const auto* before_store = find_flow(*flow, 22U);
    const auto* after_call = find_flow(*flow, 26U);
    const auto* after_disjoint_range = find_flow(*flow, 29U);
    const auto* after_disjoint_affine_range = find_flow(*flow, 33U);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(after_disjoint_space, nullptr);
    ASSERT_NE(after_unknown_alias, nullptr);
    ASSERT_NE(after_overwrite, nullptr);
    ASSERT_NE(partial_store, nullptr);
    ASSERT_NE(before_store, nullptr);
    ASSERT_NE(after_call, nullptr);
    ASSERT_NE(after_disjoint_range, nullptr);
    ASSERT_NE(after_disjoint_affine_range, nullptr);

    // Equal full ranges transfer definitely until an intervening may-alias write appears.
    EXPECT_EQ(first->certainty, MemoryFlowCertainty::must);
    EXPECT_EQ(first->must_reaching_store_id, 11U);
    EXPECT_EQ(after_disjoint_space->certainty, MemoryFlowCertainty::must);
    EXPECT_EQ(after_disjoint_space->must_reaching_store_id, 11U);
    EXPECT_EQ(after_unknown_alias->certainty, MemoryFlowCertainty::may);
    EXPECT_FALSE(after_unknown_alias->must_reaching_store_id.has_value());
    EXPECT_EQ(after_unknown_alias->may_reaching_store_ids, (std::vector<std::uint64_t>{11U, 15U}));
    EXPECT_EQ(after_overwrite->certainty, MemoryFlowCertainty::must);
    EXPECT_EQ(after_overwrite->must_reaching_store_id, 18U);
    EXPECT_EQ(after_overwrite->may_reaching_store_ids, (std::vector<std::uint64_t>{18U}));

    // A partial byte range, a load preceding its write, and a call each block a whole-value must claim.
    EXPECT_EQ(partial_store->certainty, MemoryFlowCertainty::may);
    EXPECT_FALSE(partial_store->must_reaching_store_id.has_value());
    EXPECT_EQ(partial_store->may_reaching_store_ids, (std::vector<std::uint64_t>{20U}));
    EXPECT_EQ(before_store->certainty, MemoryFlowCertainty::unknown);
    EXPECT_TRUE(before_store->may_reaching_store_ids.empty());
    EXPECT_EQ(after_call->certainty, MemoryFlowCertainty::may);
    EXPECT_FALSE(after_call->must_reaching_store_id.has_value());
    EXPECT_TRUE(after_call->effect_barrier_after_candidate);
    EXPECT_EQ(after_disjoint_range->certainty, MemoryFlowCertainty::must);
    EXPECT_EQ(after_disjoint_range->must_reaching_store_id, 27U);
    EXPECT_EQ(after_disjoint_range->may_reaching_store_ids, (std::vector<std::uint64_t>{27U}));
    EXPECT_EQ(after_disjoint_affine_range->certainty, MemoryFlowCertainty::must);
    EXPECT_EQ(after_disjoint_affine_range->must_reaching_store_id, 31U);
    EXPECT_EQ(after_disjoint_affine_range->may_reaching_store_ids, (std::vector<std::uint64_t>{31U}));

    const auto cfg = HighControlFlowGraphPayload{
        std::string(64U, 'b'),
        {{1U, "ram", 0x5000U}, {2U, "ram", 0x5010U}, {3U, "ram", 0x5020U}, {4U, "ram", 0x5030U}, {5U, "ram", 0x5040U}},
        {}};
    const auto encoded_cfg = encode_high_control_flow_graph_payload(cfg);
    ASSERT_TRUE(encoded_cfg) << encoded_cfg.error().message;
    const auto cfg_digest = graph_payload_sha256(*encoded_cfg);
    ASSERT_TRUE(cfg_digest) << cfg_digest.error().message;
    FunctionDataFlowGraphPayload dfg;
    dfg.export_fingerprint = cfg.export_fingerprint;
    dfg.high_cfg_digest = *cfg_digest;
    dfg.values = values;
    dfg.operations = operations;
    const auto encoded_dfg = encode_function_data_flow_graph_payload(dfg);
    ASSERT_TRUE(encoded_dfg) << encoded_dfg.error().message;
    for (std::size_t offset = 0U; offset < flow->size(); offset += 3U) {
        const auto page = page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded_dfg,
                                                        HighPcodeGraphSection::memory_flow, offset, 3U, graph_scope);
        ASSERT_TRUE(page) << page.error().message;
        EXPECT_EQ(page->total_items, flow->size());
        const auto expected_count = std::min(std::size_t{3U}, flow->size() - offset);
        ASSERT_EQ(page->items.size(), expected_count);
        for (std::size_t index = 0U; index < expected_count; ++index) {
            const auto* row = std::get_if<MemoryFlowObservation>(&page->items[index]);
            ASSERT_NE(row, nullptr);
            EXPECT_EQ(*row, (*flow)[offset + index]);
        }
    }

    std::ostringstream report;
    report << "# Same-Block Memory Flow\n\n"
              "Analysis version: `memory-flow.v1`.\n\n"
              "Only a same-block exact full-range write with no later possible clobber is `must`. Other routes stay "
              "may or unknown because predecessor memory, joins, and full memory SSA are not modeled.\n\n"
              "| LOAD | Certainty | Must writer | Candidate writers | Barrier after candidate | Reason |\n"
              "|---:|---|---:|---|---|---|\n";
    for (const auto& row : *flow) {
        report << "| " << row.load_operation_id << " | " << memory_flow_certainty_name(row.certainty) << " | ";
        if (row.must_reaching_store_id)
            report << *row.must_reaching_store_id;
        else
            report << "-";
        report << " | ";
        if (row.may_reaching_store_ids.empty())
            report << "-";
        else
            for (std::size_t index = 0U; index < row.may_reaching_store_ids.size(); ++index) {
                if (index != 0U)
                    report << ", ";
                report << row.may_reaching_store_ids[index];
            }
        report << " | " << (row.effect_barrier_after_candidate ? "yes" : "no") << " | ";
        if (row.reason)
            report << *row.reason;
        else
            report << "-";
        report << " |\n";
    }
    report
        << "\nThe ROM-space write and the same-base RAM write at offset +8 are disjoint from their respective loads. "
           "The unknown RAM address, partial write, load-before-write, and CALL barrier never become definite "
           "full-value transfers. These facts remain intra-block candidates, not tag propagation or whole-function "
           "memory SSA.\n";
    const auto report_error = verify_memory_flow_report(report.str());
    ASSERT_FALSE(report_error) << report_error.value_or("");
}

/// Checks nonoverlapping and overlapping byte intervals at the modular address-space boundary.
TEST(MemoryFlow, ProvesModularIntervalsAndRetainsWrappingOverlapAsMay) {
    const std::string graph_scope = "hyp_graph.memory-flow-modular.fixture";
    const std::vector<HighPcodeValue> values{
        {0U, "const", 1U, 1U, std::nullopt, {}},    {1U, "const", 0xfeU, 1U, std::nullopt, {}},
        {2U, "const", 1U, 2U, std::nullopt, {}},    {3U, "unique", 0U, 2U, 102U, {}},
        {4U, "const", 0xffU, 1U, std::nullopt, {}}, {5U, "const", 0U, 1U, std::nullopt, {}},
        {6U, "unique", 0U, 2U, 104U, {}},
    };
    const std::vector<HighPcodeOperation> operations{
        make_memory_flow_operation(101U, "STORE", std::nullopt, {0U, 1U, 2U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(102U, "LOAD", 3U, {0U, 5U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(103U, "STORE", std::nullopt, {0U, 4U, 2U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(104U, "LOAD", 6U, {0U, 5U}, 1U, AddressSpaceId{"ram"}),
    };

    const auto flow = derive_memory_flow_observations(graph_scope, values, operations);
    ASSERT_TRUE(flow) << flow.error().message;
    ASSERT_EQ(flow->size(), 2U);

    // The range at 0xFE..0xFF ends immediately before the 0x00..0x01 load interval on an 8-bit ring.
    const auto* disjoint = find_flow(*flow, 102U);
    ASSERT_NE(disjoint, nullptr);
    EXPECT_EQ(disjoint->certainty, MemoryFlowCertainty::unknown);
    EXPECT_TRUE(disjoint->may_reaching_store_ids.empty());

    // The range at 0xFF wraps through zero and overlaps the second load's first byte.
    const auto* overlap = find_flow(*flow, 104U);
    ASSERT_NE(overlap, nullptr);
    EXPECT_EQ(overlap->certainty, MemoryFlowCertainty::may);
    EXPECT_EQ(overlap->may_reaching_store_ids, (std::vector<std::uint64_t>{103U}));
}

/// Proves exact writes can restore certainty while calls, opaque effects, and unlocated writes remain barriers.
TEST(MemoryFlow, KeepsCallsOpaqueEffectsMalformedStoresAndUnlocatedEventsConservative) {
    const std::string graph_scope = "hyp_graph.memory-flow-barriers.fixture";
    const std::vector<HighPcodeValue> values{
        {0U, "const", 1U, 4U, std::nullopt, {}}, {1U, "const", 0x100U, 8U, std::nullopt, {}},
        {2U, "unique", 0U, 4U, 3U, {}},          {3U, "unique", 0U, 4U, 5U, {}},
        {4U, "unique", 0U, 4U, 7U, {}},          {5U, "unique", 0U, 4U, 10U, {}},
        {6U, "unique", 0U, 4U, 12U, {}},         {7U, "unique", 0U, 4U, 13U, {}},
        {8U, "unique", 0U, 4U, 16U, {}},         {9U, "unique", 0U, 4U, 19U, {}},
        {10U, "unique", 0U, 4U, 22U, {}},
    };
    const std::vector<HighPcodeOperation> operations{
        make_memory_flow_operation(1U, "CALL", std::nullopt, {}, 1U),
        make_memory_flow_operation(2U, "STORE", std::nullopt, {0U, 1U, 0U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(3U, "LOAD", 2U, {0U, 1U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(4U, "CALL", std::nullopt, {}, 1U),
        make_memory_flow_operation(5U, "LOAD", 3U, {0U, 1U}, 1U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(6U, "STORE", std::nullopt, {}, 2U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(7U, "LOAD", 4U, {0U, 1U}, 2U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(8U, "STORE", std::nullopt, {0U, 1U, 0U}, 3U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(9U, "STORE", std::nullopt, {0U, 1U, 0U}, std::nullopt, AddressSpaceId{"ram"}),
        make_memory_flow_operation(10U, "LOAD", 5U, {0U, 1U}, 3U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(11U, "STORE", std::nullopt, {0U, 1U, 0U}, 4U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(12U, "LOAD", 6U, {0U, 1U}, 5U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(13U, "LOAD", 7U, {0U, 1U}, std::nullopt, AddressSpaceId{"ram"}),
        make_memory_flow_operation(14U, "STORE", std::nullopt, {0U, 1U, 0U}, 6U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(15U, "CALLOTHER", std::nullopt, {}, 6U),
        make_memory_flow_operation(16U, "LOAD", 8U, {0U, 1U}, 6U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(17U, "STORE", std::nullopt, {0U, 1U, 0U}, 7U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(18U, "INDIRECT", std::nullopt, {}, 7U),
        make_memory_flow_operation(19U, "LOAD", 9U, {0U, 1U}, 7U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(20U, "STORE", std::nullopt, {0U, 1U, 0U}, 8U, AddressSpaceId{"ram"}),
        make_memory_flow_operation(21U, "FUTURE_EFFECT", std::nullopt, {}, 8U),
        make_memory_flow_operation(22U, "LOAD", 10U, {0U, 1U}, 8U, AddressSpaceId{"ram"}),
    };

    const auto flow = derive_memory_flow_observations(graph_scope, values, operations);
    ASSERT_TRUE(flow) << flow.error().message;
    ASSERT_EQ(flow->size(), 9U);

    // A later exact write reestablishes the complete range after earlier unknown incoming state.
    const auto* restored = find_flow(*flow, 3U);
    ASSERT_NE(restored, nullptr);
    EXPECT_EQ(restored->certainty, MemoryFlowCertainty::must);
    EXPECT_EQ(restored->must_reaching_store_id, 2U);

    // A call after the writer weakens the result, and an address-less store remains a possible clobber.
    const auto* after_call = find_flow(*flow, 5U);
    ASSERT_NE(after_call, nullptr);
    EXPECT_EQ(after_call->certainty, MemoryFlowCertainty::may);
    EXPECT_TRUE(after_call->effect_barrier_after_candidate);
    const auto* after_malformed_store = find_flow(*flow, 7U);
    ASSERT_NE(after_malformed_store, nullptr);
    EXPECT_EQ(after_malformed_store->certainty, MemoryFlowCertainty::may);
    EXPECT_EQ(after_malformed_store->may_reaching_store_ids, (std::vector<std::uint64_t>{6U}));

    // An unlocated write can cross block boundaries as a barrier, but a write in another exact block is not a
    // candidate.
    const auto* after_unlocated_store = find_flow(*flow, 10U);
    ASSERT_NE(after_unlocated_store, nullptr);
    EXPECT_EQ(after_unlocated_store->certainty, MemoryFlowCertainty::may);
    EXPECT_TRUE(after_unlocated_store->effect_barrier_after_candidate);
    const auto* other_block = find_flow(*flow, 12U);
    ASSERT_NE(other_block, nullptr);
    EXPECT_EQ(other_block->certainty, MemoryFlowCertainty::unknown);
    EXPECT_TRUE(other_block->may_reaching_store_ids.empty());
    const auto* unlocated_load = find_flow(*flow, 13U);
    ASSERT_NE(unlocated_load, nullptr);
    EXPECT_EQ(unlocated_load->certainty, MemoryFlowCertainty::unknown);

    // Userops, indirect effects, and unknown future opcodes cannot transparently preserve the earlier writer.
    for (const std::uint64_t load_id : {16U, 19U, 22U}) {
        const auto* after_opaque_effect = find_flow(*flow, load_id);
        ASSERT_NE(after_opaque_effect, nullptr);
        EXPECT_EQ(after_opaque_effect->certainty, MemoryFlowCertainty::may);
        EXPECT_TRUE(after_opaque_effect->effect_barrier_after_candidate);
    }
}

} // namespace
} // namespace recode::core::tests
