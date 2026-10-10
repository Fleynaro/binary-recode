/// This module exercises decompiler-driven switch recovery and its direct analyzer event contract using stable PE fixtures.
module;

#include <gtest/gtest.h>

export module analyzer_decompiler_switch_analysis_tests;

import analyzer_decompiler_switch_analysis;
import analyzer_test_support;
import decompiler;
import std;

namespace {

/// Supplies analyzed PE bytes to a direct native decompiler probe in switch recovery tests.
class AnalysisContextMemory final : public recode::decompiler::MemoryProvider {
public:
    /// Borrows the image for the synchronous decompilation call.
    /// @param context Analysis context that owns the mapped PE image.
    explicit AnalysisContextMemory(const recode::analyzer::AnalysisContext& context) : context_(context) {}

    /// Reads the requested preferred-image interval without changing image state.
    /// @param address First virtual address to read.
    /// @param size Requested byte count.
    /// @return The mapped bytes, or a provider error when the image does not cover the interval.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, recode::decompiler::ProviderError>
    read(std::uint64_t address, std::size_t size) const override {
        const auto bytes = context_.image().read_memory(address, size);
        return bytes ? std::expected<std::vector<std::uint8_t>, recode::decompiler::ProviderError>{*bytes}
                     : std::unexpected(recode::decompiler::ProviderError{bytes.error().message});
    }

private:
    /// Borrowed PE image source used for all reads during one test invocation.
    const recode::analyzer::AnalysisContext& context_;
};

/// Supplies production Sleigh p-code to a direct native decompiler probe in switch recovery tests.
class AnalysisContextPcode final : public recode::decompiler::PcodeProvider {
public:
    /// Borrows the decoder context for the synchronous decompilation call.
    /// @param context Analysis context whose production Sleigh decoder owns architecture state.
    explicit AnalysisContextPcode(const recode::analyzer::AnalysisContext& context) : context_(context) {}

    /// Decodes one instruction without mutating the analyzer listing.
    /// @param address Virtual address of the instruction to decode.
    /// @return Decoded p-code instruction, or a provider error when Sleigh rejects the address.
    [[nodiscard]] std::expected<recode::decompiler::Instruction, recode::decompiler::ProviderError>
    decode(std::uint64_t address) const override {
        const auto instruction = context_.decode(address);
        if (!instruction)
            return std::unexpected(recode::decompiler::ProviderError{instruction.error().message});
        auto normalized = *instruction;
        for (auto& operation : normalized.pcode) {
            // Keep this probe on the same canonical memory-space contract as the production switch adapter.
            const bool load = operation.opcode == recode::decompiler::PcodeOpcode::load &&
                              operation.inputs.size() == 2U;
            const bool store = operation.opcode == recode::decompiler::PcodeOpcode::store &&
                               operation.inputs.size() == 3U;
            if (operation.memory_space.has_value() && (load || store) &&
                operation.inputs.front().space.name() == "const")
                operation.inputs.erase(operation.inputs.begin());
        }
        return normalized;
    }

private:
    /// Borrowed decoder and image context used for each requested instruction.
    const recode::analyzer::AnalysisContext& context_;
};

} // namespace

/// Verifies stable parsing of native control-flow addresses used by switch recovery.
TEST(DecompilerSwitchAnalysis, ParsesControlFlowAddresses) {
    const auto addresses =
        recode::analyzer::decompiler_control_flow_addresses("block 0x140001019 -> 0x14000101b; block 0x140001021");
    ASSERT_EQ(addresses.size(), 3U);
    EXPECT_EQ(addresses[0], 0x140001019ULL);
    EXPECT_EQ(addresses[1], 0x14000101bULL);
    EXPECT_EQ(addresses[2], 0x140001021ULL);
}

/// Verifies recovery persists all eight case references and expands the owning body to include each case block.
TEST(DecompilerSwitchAnalysis, RecoversFixtureSwitchTargets) {
    auto context = recode::analyzer::tests::load_fixture("decompiler_switch_analysis");
    context.options().decompiler_switch_analysis = true;
    ASSERT_TRUE(context.disassemble_flow(0x140001000ULL));
    ASSERT_TRUE(context.create_function(0x140001000ULL, "switch_target"));
    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    // Direct analyzer tests must provide the event the runtime scheduler normally emits after function creation.
    const recode::analyzer::AnalysisEvent function_added{
        recode::analyzer::EventKind::function_added, {0x140001000ULL}, 1U, false};
    analyzer.analyze(context, std::span<const recode::analyzer::AnalysisEvent>{&function_added, 1U}, cancellation);
    const auto* function = context.function_at(0x140001000ULL);
    ASSERT_NE(function, nullptr);
    EXPECT_TRUE(function->switch_recovered);
    const std::set<recode::analyzer::Address> expected{0x14000101bULL, 0x140001021ULL, 0x140001027ULL, 0x14000102dULL,
                                                       0x140001033ULL, 0x140001039ULL, 0x14000103fULL, 0x140001045ULL};
    std::set<recode::analyzer::Address> actual;
    for (const auto& reference : context.references())
        if (reference.source == 0x140001019ULL && reference.kind == recode::analyzer::ReferenceKind::computed_jump)
            actual.insert(reference.target);
    EXPECT_EQ(actual, expected);
    for (const auto target : expected)
        EXPECT_TRUE(function->body.contains(target)) << std::hex << target;
}

/// Verifies a compiler helper's jump-table cases are decoded and added to its owner despite fragmented provider rows.
TEST(DecompilerSwitchAnalysis, RecoversMemsetCaseBlocksFromNativeJumpTable) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().decompiler_switch_analysis = true;
    constexpr recode::analyzer::Address entry = 0x140005C80ULL;
    ASSERT_GT(context.disassemble_flow(entry), 0U);
    if (context.function_at(entry) == nullptr)
        ASSERT_TRUE(context.create_function(entry, "memset"));

    const auto* function_before_recovery = context.function_at(entry);
    ASSERT_NE(function_before_recovery, nullptr);
    constexpr recode::analyzer::Address branch = 0x140005CBEULL;
    const auto branch_range = std::ranges::find_if(function_before_recovery->body_ranges, [branch](const auto& range) {
        return range.contains(branch);
    });
    ASSERT_NE(branch_range, function_before_recovery->body_ranges.end());
    // Match the analyzer's full body bound so table destinations outside the dispatch fragment remain admissible.
    recode::decompiler::FunctionDescription description;
    description.name = function_before_recovery->name;
    description.entry = entry;
    description.end = function_before_recovery->body_ranges.back().end + 1U;
    recode::decompiler::Decompiler frontend(recode::decompiler::make_x86_64_architecture(),
                                             std::make_shared<AnalysisContextPcode>(context),
                                             std::make_shared<AnalysisContextMemory>(context));
    const auto exploratory = frontend.decompile(description);
    ASSERT_FALSE(exploratory.recovered_jump_tables.empty()) << exploratory.c_source;
    const auto table = std::ranges::find_if(exploratory.recovered_jump_tables, [branch](const auto& candidate) {
        return candidate.branch_address == branch;
    });
    ASSERT_NE(table, exploratory.recovered_jump_tables.end()) << exploratory.c_source;

    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    const recode::analyzer::AnalysisEvent function_added{recode::analyzer::EventKind::function_added, {entry}, 1U,
                                                         false};
    analyzer.analyze(context, std::span<const recode::analyzer::AnalysisEvent>{&function_added, 1U}, cancellation);

    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    std::string range_summary;
    for (const auto& range : function->body_ranges) {
        if (!range_summary.empty())
            range_summary += ", ";
        range_summary += std::to_string(range.start) + "-" + std::to_string(range.end);
    }
    SCOPED_TRACE("switch_recovered=" + std::to_string(function->switch_recovered) + ", provider_end=" +
                 (function->provider_end ? std::to_string(*function->provider_end) : "none") + ", ranges=" +
                 range_summary);
    EXPECT_TRUE(function->switch_recovered);
    const std::set<recode::analyzer::Address> expected{0x140005CD2ULL, 0x140005CCEULL, 0x140005CDBULL,
                                                       0x140005CC9ULL, 0x140005D04ULL, 0x140005CF4ULL,
                                                       0x140005CD7ULL, 0x140005D2AULL, 0x140005D17ULL,
                                                       0x140005D20ULL, 0x140005D09ULL, 0x140005D00ULL,
                                                       0x140005CF0ULL, 0x140005CD3ULL};
    for (const auto target : expected)
        EXPECT_TRUE(function->body.contains(target)) << std::hex << target;
}

/// Verifies that one unsupported integration body cannot escape switch
/// recovery and prevent later functions from being considered.
TEST(DecompilerSwitchAnalysis, IsolatesUnsupportedIntegrationBodies) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration_core.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().decompiler_switch_analysis = true;
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    EXPECT_NO_THROW(analyzer.analyze(context, {}, cancellation));
    EXPECT_FALSE(context.functions().empty());
}
