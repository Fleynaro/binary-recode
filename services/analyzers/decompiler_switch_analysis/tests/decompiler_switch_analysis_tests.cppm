/// This module exercises decompiler-driven switch recovery and its direct analyzer event contract using stable PE fixtures.
module;

#include <gtest/gtest.h>

export module analyzer_decompiler_switch_analysis_tests;

import analyzer_decompiler_switch_analysis;
import analyzer_manager;
import analyzer_test_support;
import decompiler;
import sleigh_runtime;
import std;

namespace {

/// Verifies switch recovery runs at Ghidra's CODE_ANALYSIS priority before late speculative byte analysis.
TEST(DecompilerSwitchAnalysis, UsesGhidraCodeAnalysisPriority) {
    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    EXPECT_EQ(analyzer.descriptor().priority, 400);
    EXPECT_EQ(analyzer.descriptor().triggers,
              (std::set{recode::analyzer::EventKind::code_added, recode::analyzer::EventKind::flow_changed}));
}

/// Supplies analyzed PE bytes to a direct native decompiler probe in switch recovery tests.
class AnalysisContextMemory final : public recode::decompiler::MemoryProvider {
public:
    /// Borrows the image for the synchronous decompilation call and optionally exposes immutable PE sections.
    /// @param context Analysis context that owns the mapped PE image.
    /// @param expose_readonly Whether mapped readable, non-writable image ranges should be constant-propagated.
    /// @param dynamic_pointer_slots Read-only pointer cells whose runtime control-flow values must stay unresolved.
    explicit AnalysisContextMemory(const recode::analyzer::AnalysisContext& context, bool expose_readonly = false,
                                   std::vector<std::uint64_t> dynamic_pointer_slots = {})
        : context_(context), expose_readonly_(expose_readonly), dynamic_pointer_slots_(std::move(dynamic_pointer_slots)) {
        std::ranges::sort(dynamic_pointer_slots_);
        dynamic_pointer_slots_.erase(std::unique(dynamic_pointer_slots_.begin(), dynamic_pointer_slots_.end()),
                                     dynamic_pointer_slots_.end());
    }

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

    /// Exposes immutable PE ranges to reproduce the service's read-only propagation contract.
    /// @return Readable non-writable mapped ranges, or an empty list when the test keeps memory dynamic.
    [[nodiscard]] std::vector<recode::decompiler::MemoryRangeDescription> readonly_ranges() const override {
        std::vector<recode::decompiler::MemoryRangeDescription> ranges;
        if (!expose_readonly_)
            return ranges;
        for (const auto& region : context_.image().memory_regions()) {
            if (!region.readable || region.writable || region.size == 0U ||
                region.start > std::numeric_limits<std::uint64_t>::max() - (region.size - 1U))
                continue;
            const std::uint64_t region_end = region.start + region.size - 1U;
            const auto append_range = [&](std::uint64_t first, std::uint64_t last) {
                if (last >= first)
                    ranges.push_back(
                        recode::decompiler::MemoryRangeDescription{"ram", first, last - first + 1U});
            };
            std::uint64_t next = region.start;
            bool exhausted = false;
            for (const std::uint64_t pointer_slot : dynamic_pointer_slots_) {
                constexpr std::uint64_t pointer_size = 8U;
                if (pointer_slot > std::numeric_limits<std::uint64_t>::max() - (pointer_size - 1U))
                    continue;
                const std::uint64_t pointer_end = pointer_slot + pointer_size - 1U;
                if (pointer_end < next || pointer_slot > region_end)
                    continue;
                if (pointer_slot > next)
                    append_range(next, std::min(region_end, pointer_slot - 1U));
                if (pointer_end >= region_end) {
                    exhausted = true;
                    break;
                }
                next = std::max(next, pointer_end + 1U);
            }
            if (!exhausted && next <= region_end)
                append_range(next, region_end);
        }
        return ranges;
    }

private:
    /// Borrowed PE image source used for all reads during one test invocation.
    const recode::analyzer::AnalysisContext& context_;
    /// Keeps immutable-byte propagation opt-in so unrelated recovery tests retain dynamic memory by default.
    bool expose_readonly_{};
    /// Excludes exact indirect pointer cells from immutable propagation like the RPC decompiler adapter does.
    std::vector<std::uint64_t> dynamic_pointer_slots_;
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

/// Builds the bounded INSTRUCTION event used by Ghidra's DecompilerSwitchAnalyzer after a function is decoded.
/// @param context Listing with the target function and its incrementally indexed indirect branches.
/// @param entry Exact function entry whose switch branches are represented in the test callback set.
/// @return A code-added event containing only this function's current indirect-branch instruction starts.
[[nodiscard]] recode::analyzer::AnalysisEvent code_event_for_indirect_branches(
    const recode::analyzer::AnalysisContext& context, recode::analyzer::Address entry) {
    const auto* function = context.function_at(entry);
    if (function == nullptr) {
        return {recode::analyzer::EventKind::code_added, {}, 1U, false};
    }
    std::vector<recode::analyzer::AddressRange> fallback_range;
    std::span<const recode::analyzer::AddressRange> ranges = function->body_ranges;
    if (ranges.empty() && !function->body.empty()) {
        fallback_range.push_back(
            recode::analyzer::AddressRange{*function->body.begin(), *function->body.rbegin()});
        ranges = fallback_range;
    }
    auto branches = context.indirect_branch_addresses_in_ranges(ranges);
    std::erase_if(branches, [&](recode::analyzer::Address branch) { return !function->body.contains(branch); });
    return {recode::analyzer::EventKind::code_added, std::move(branches), 1U, false};
}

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

/// Verifies recovery persists all case references, expands the owner body, and publishes bounded candidate progress.
TEST(DecompilerSwitchAnalysis, RecoversFixtureSwitchTargets) {
    auto context = recode::analyzer::tests::load_fixture("decompiler_switch_analysis");
    context.options().decompiler_switch_analysis = true;
    ASSERT_TRUE(context.disassemble_flow(0x140001000ULL));
    ASSERT_TRUE(context.create_function(0x140001000ULL, "switch_target"));
    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    // The instruction analyzer receives switch instruction addresses, not a function-add notification.
    const auto code_added = code_event_for_indirect_branches(context, 0x140001000ULL);
    std::vector<recode::analyzer::AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler([&](const auto& snapshot) { progress.push_back(snapshot); });
    analyzer.analyze(context, std::span<const recode::analyzer::AnalysisEvent>{&code_added, 1U}, cancellation);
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
    ASSERT_FALSE(progress.empty());
    EXPECT_EQ(progress.back().analyzer, "Decompiler Switch Analysis");
    EXPECT_EQ(progress.back().phase, "checking candidate function bodies");
    EXPECT_EQ(progress.back().completed, 1U);
    EXPECT_EQ(progress.back().total, 1U);
    EXPECT_EQ(progress.back().functions_examined, 1U);
    EXPECT_GT(progress.back().instructions_examined, 0U);
}

/// Verifies a short dispatch body can recover a separate switch case that contains a call.
TEST(DecompilerSwitchAnalysis, RecoversSwitchCaseCallOutsideDispatchBodyRange) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "decompiler_switch_analysis" / "tests" / "data" /
                      "test_switch_call_gap.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().decompiler_switch_analysis = true;

    constexpr recode::analyzer::Address entry = 0x140001000ULL;
    constexpr recode::analyzer::Address dispatch = 0x140001019ULL;
    constexpr recode::analyzer::Address call_case = 0x140001033ULL;
    constexpr recode::analyzer::Address case_call = 0x140001037ULL;
    constexpr recode::analyzer::Address call_target = 0x14000105BULL;
    const auto decoded_before = context.disassemble_flow(entry);
    ASSERT_GT(decoded_before, 0U);
    if (context.function_at(entry) == nullptr)
        ASSERT_TRUE(context.create_function(entry, "switch_call_gap_entry"));

    const auto* before = context.function_at(entry);
    ASSERT_NE(before, nullptr);
    const auto dispatch_range = std::ranges::find_if(before->body_ranges, [dispatch](const auto& range) {
        return range.contains(dispatch);
    });
    ASSERT_NE(dispatch_range, before->body_ranges.end());
    EXPECT_EQ(dispatch_range->end, dispatch + 1U);
    EXPECT_FALSE(before->body.contains(call_case));
    EXPECT_FALSE(context.instructions().contains(case_call));

    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    const auto code_added = code_event_for_indirect_branches(context, entry);
    analyzer.analyze(context, std::span<const recode::analyzer::AnalysisEvent>{&code_added, 1U}, cancellation);

    const auto* after = context.function_at(entry);
    ASSERT_NE(after, nullptr);
    EXPECT_TRUE(after->switch_recovered);
    EXPECT_TRUE(after->body.contains(call_case));
    EXPECT_TRUE(context.instructions().contains(case_call));
    const auto call_reference = std::ranges::find_if(context.references(), [=](const auto& reference) {
        return reference.source == case_call && reference.target == call_target &&
               reference.kind == recode::analyzer::ReferenceKind::unconditional_call;
    });
    EXPECT_NE(call_reference, context.references().end());

    const std::set<recode::analyzer::Address> expected_cases{
        0x14000101BULL, 0x140001021ULL, 0x140001027ULL, 0x14000102DULL,
        0x140001033ULL, 0x140001046ULL, 0x14000104CULL, 0x140001052ULL};
    std::set<recode::analyzer::Address> actual_cases;
    for (const auto& reference : context.references())
        if (reference.source == dispatch && reference.kind == recode::analyzer::ReferenceKind::computed_jump)
            actual_cases.insert(reference.target);
    EXPECT_EQ(actual_cases, expected_cases);
}

/// Verifies a GTA5-sized switch table recovers all unique targets and the call-bearing case beyond dispatch flow.
TEST(DecompilerSwitchAnalysis, Recovers127EntrySwitchCaseCallThroughManagerQueue) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "decompiler_switch_analysis" / "tests" / "data" /
                      "test_switch_call_gap_127.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().decompiler_switch_analysis = true;
    const auto entry_symbol = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name == "switch_call_gap_127_entry" && !symbol.forwarded;
    });
    ASSERT_NE(entry_symbol, context.image().exported_symbols().end());
    const recode::analyzer::Address entry = entry_symbol->address_va;

    ASSERT_GT(context.disassemble_flow(entry), 0U);
    if (context.function_at(entry) == nullptr)
        ASSERT_TRUE(context.create_function(entry, "switch_call_gap_127_entry"));
    const auto* before = context.function_at(entry);
    ASSERT_NE(before, nullptr);
    const auto dispatch_instruction = std::ranges::find_if(context.instructions(), [before](const auto& item) {
        return before->body.contains(item.first) &&
               item.second.instruction.flow.kind == sleigh_runtime::FlowKind::indirect_branch;
    });
    ASSERT_NE(dispatch_instruction, context.instructions().end());
    const recode::analyzer::Address dispatch = dispatch_instruction->first;
    const auto dispatch_range = std::ranges::find_if(before->body_ranges, [dispatch](const auto& range) {
        return range.contains(dispatch);
    });
    ASSERT_NE(dispatch_range, before->body_ranges.end());
    EXPECT_EQ(dispatch_range->end, dispatch + 1U);
    EXPECT_FALSE(std::ranges::any_of(context.references(), [](const auto& reference) {
        return reference.kind == recode::analyzer::ReferenceKind::unconditional_call;
    }));

    recode::analyzer::AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<recode::analyzer::DecompilerSwitchAnalysisAnalyzer>());
    const auto analysis = manager.analyze(std::span<const recode::analyzer::Address>{});
    ASSERT_TRUE(analysis.completed) << (analysis.errors.empty() ? "" : analysis.errors.front());
    EXPECT_NE(std::ranges::find(analysis.executed_analyzers, "Decompiler Switch Analysis"),
              analysis.executed_analyzers.end());

    const auto* after = context.function_at(entry);
    ASSERT_NE(after, nullptr);
    EXPECT_TRUE(after->switch_recovered);
    std::set<recode::analyzer::Address> switch_targets;
    for (const auto& reference : context.references())
        if (reference.source == dispatch && reference.kind == recode::analyzer::ReferenceKind::computed_jump)
            switch_targets.insert(reference.target);
    EXPECT_EQ(switch_targets.size(), 126U);
    EXPECT_TRUE(std::ranges::all_of(switch_targets, [after](auto target) { return after->body.contains(target); }));

    const auto call_reference = std::ranges::find_if(context.references(), [after](const auto& reference) {
        return reference.kind == recode::analyzer::ReferenceKind::unconditional_call &&
               after->body.contains(reference.source);
    });
    ASSERT_NE(call_reference, context.references().end());
    EXPECT_TRUE(context.instructions().contains(call_reference->source));
    EXPECT_TRUE(context.image().is_executable(call_reference->target));
}

/// Preserves Ghidra's body when its decompiler rejects the GTA5-shaped selector map as incomplete.
TEST(DecompilerSwitchAnalysis, RejectsIncompleteGtaSwitchMapFixture) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "decompiler_switch_analysis" / "tests" / "data" /
                      "test_switch_map_fixture.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().decompiler_switch_analysis = true;
    constexpr recode::analyzer::Address entry = 0x14069A0B0ULL;
    constexpr recode::analyzer::Address dispatch = 0x14069A0DEULL;
    ASSERT_GT(context.disassemble_flow(entry), 0U);
    if (context.function_at(entry) == nullptr)
        ASSERT_TRUE(context.create_function(entry, "fixture_entry"));

    const auto* before = context.function_at(entry);
    ASSERT_NE(before, nullptr);
    ASSERT_EQ(before->body_ranges.size(), 2U);
    ASSERT_EQ(before->body_ranges[0].start, entry);
    ASSERT_EQ(before->body_ranges[0].end, 0x14069A0DFULL);
    ASSERT_EQ(before->body_ranges[1].start, 0x14069A0EBULL);
    ASSERT_EQ(before->body_ranges[1].end, 0x14069A0EDULL);
    const auto expected_body_ranges = before->body_ranges;

    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    // The CLI scheduler supplies code-defined instruction addresses to this instruction-type analyzer.
    const auto code_added = code_event_for_indirect_branches(context, entry);
    analyzer.analyze(context, std::span<const recode::analyzer::AnalysisEvent>{&code_added, 1U}, cancellation);

    const auto* after = context.function_at(entry);
    ASSERT_NE(after, nullptr);
    EXPECT_FALSE(after->switch_recovered);
    ASSERT_EQ(after->body_ranges.size(), expected_body_ranges.size());
    for (std::size_t index = 0; index < expected_body_ranges.size(); ++index) {
        EXPECT_EQ(after->body_ranges[index].start, expected_body_ranges[index].start);
        EXPECT_EQ(after->body_ranges[index].end, expected_body_ranges[index].end);
    }
    EXPECT_FALSE(std::ranges::any_of(context.references(), [dispatch](const auto& reference) {
        return reference.source == dispatch && reference.kind == recode::analyzer::ReferenceKind::computed_jump;
    }));
}

/// Verifies every indirect jump table in a fragmented CRT helper adds its case blocks to the owning function body.
TEST(DecompilerSwitchAnalysis, RecoversEveryMemsetCaseTableFromNativeJumpTables) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().decompiler_switch_analysis = true;
    const auto entry = recode::analyzer::tests::find_pdb_function_address(context, "memset");
    ASSERT_TRUE(entry.has_value());
    ASSERT_GT(context.disassemble_flow(*entry), 0U);
    if (context.function_at(*entry) == nullptr)
        ASSERT_TRUE(context.create_function(*entry, "memset"));

    const auto* function_before_recovery = context.function_at(*entry);
    ASSERT_NE(function_before_recovery, nullptr);
    constexpr recode::analyzer::Address old_memset_entry = 0x140005C80ULL;
    const auto relocate = [&](recode::analyzer::Address address) {
        return *entry + (address - old_memset_entry);
    };
    const auto first_branch = relocate(0x140005CBEULL);
    const auto second_branch = relocate(0x140005ED4ULL);
    ASSERT_TRUE(function_before_recovery->body.contains(first_branch));
    ASSERT_TRUE(function_before_recovery->body.contains(second_branch));
    const auto branch_range =
        std::ranges::find_if(function_before_recovery->body_ranges, [first_branch](const auto& range) {
            return range.contains(first_branch);
        });
    ASSERT_NE(branch_range, function_before_recovery->body_ranges.end());
    const auto second_branch_range =
        std::ranges::find_if(function_before_recovery->body_ranges, [second_branch](const auto& range) {
            return range.contains(second_branch);
        });
    ASSERT_NE(second_branch_range, function_before_recovery->body_ranges.end());
    // Match the analyzer's full body bound so table destinations outside the dispatch fragment remain admissible.
    recode::decompiler::FunctionDescription description;
    description.name = function_before_recovery->name;
    description.entry = *entry;
    description.end = function_before_recovery->body_ranges.back().end + 1U;
    recode::decompiler::Decompiler frontend(recode::decompiler::make_x86_64_architecture(),
                                             std::make_shared<AnalysisContextPcode>(context),
                                             std::make_shared<AnalysisContextMemory>(context));
    const auto exploratory = frontend.decompile(description);
    ASSERT_FALSE(exploratory.recovered_jump_tables.empty()) << exploratory.c_source;
    const auto table =
        std::ranges::find_if(exploratory.recovered_jump_tables, [first_branch](const auto& candidate) {
            return candidate.branch_address == first_branch;
        });
    ASSERT_NE(table, exploratory.recovered_jump_tables.end()) << exploratory.c_source;
    // Match the analyzer's interval bound because a whole-function probe can merge the unrelated tables first.
    recode::decompiler::FunctionDescription second_description;
    second_description.name = function_before_recovery->name;
    second_description.entry = *entry;
    second_description.end = second_branch_range->end + 1U;
    // Each exploratory pass receives a fresh frontend so its transient flow state cannot leak from the first table.
    recode::decompiler::Decompiler second_frontend(recode::decompiler::make_x86_64_architecture(),
                                                    std::make_shared<AnalysisContextPcode>(context),
                                                    std::make_shared<AnalysisContextMemory>(context));
    const auto second_exploratory = second_frontend.decompile(second_description);
    const auto second_table =
        std::ranges::find_if(second_exploratory.recovered_jump_tables, [second_branch](const auto& candidate) {
            return candidate.branch_address == second_branch;
        });
    ASSERT_NE(second_table, second_exploratory.recovered_jump_tables.end()) << second_exploratory.c_source;

    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    const auto code_added = code_event_for_indirect_branches(context, *entry);
    analyzer.analyze(context, std::span<const recode::analyzer::AnalysisEvent>{&code_added, 1U}, cancellation);

    const auto* function = context.function_at(*entry);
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
    const std::set<recode::analyzer::Address> expected{relocate(0x140005CD2ULL), relocate(0x140005CCEULL), relocate(0x140005CDBULL),
                                                       relocate(0x140005CC9ULL), relocate(0x140005D04ULL), relocate(0x140005CF4ULL),
                                                       relocate(0x140005CD7ULL), relocate(0x140005D2AULL), relocate(0x140005D17ULL),
                                                       relocate(0x140005D20ULL), relocate(0x140005D09ULL), relocate(0x140005D00ULL),
                                                       relocate(0x140005CF0ULL), relocate(0x140005CD3ULL)};
    // The second table dispatches nine bulk-fill blocks that are inside the Ghidra body but in a native gap.
    const std::set<recode::analyzer::Address> expected_second_table{
        relocate(0x140005F1BULL), relocate(0x140005F14ULL), relocate(0x140005F0DULL), relocate(0x140005F06ULL), relocate(0x140005EFFULL),
        relocate(0x140005EF5ULL), relocate(0x140005EEBULL), relocate(0x140005EE1ULL), relocate(0x140005ED7ULL)};
    for (const auto target : expected_second_table)
        EXPECT_NE(std::ranges::find(second_table->target_addresses, target), second_table->target_addresses.end())
            << std::hex << target;
    for (const auto target : expected)
        EXPECT_TRUE(function->body.contains(target)) << std::hex << target;
    for (const auto target : expected_second_table)
        EXPECT_TRUE(function->body.contains(target)) << std::hex << target;
    std::set<recode::analyzer::Address> actual_second_table;
    for (const auto& reference : context.references())
        if (reference.source == second_branch && reference.kind == recode::analyzer::ReferenceKind::computed_jump)
            actual_second_table.insert(reference.target);
    EXPECT_EQ(actual_second_table, expected_second_table);
}

/// Verifies oracle-owned blocks remain present and native recovery adopts two independently verified PE jump tables.
/// Ghidra reports these two dispatches as unrecoverable, while the actual RVA arrays enumerate executable case starts.
TEST(DecompilerSwitchAnalysis, PreservesOracleBodyAndAdoptsVerifiedNativeJumpTablesForIntegrationFunctions) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().decompiler_switch_analysis = true;
    // The real manager seeds PE exception-table entries before analyzers run; this neighboring entry must fence
    // memcpy's switch-body walk from the preceding memcpy_repmovs function in the focused context.
    const auto memcpy_repmovs_entry =
        recode::analyzer::tests::find_pdb_function_address(context, "memcpy_repmovs");
    const auto memcpy_entry = recode::analyzer::tests::find_pdb_function_address(context, "memcpy");
    const auto switch_mode_entry = recode::analyzer::tests::find_pdb_function_address(context, "switch_mode");
    ASSERT_TRUE(memcpy_repmovs_entry.has_value());
    ASSERT_TRUE(memcpy_entry.has_value());
    ASSERT_TRUE(switch_mode_entry.has_value());
    const auto relocate_memcpy = [&](recode::analyzer::Address address) {
        return *memcpy_entry + (address - 0x140006A70ULL);
    };
    ASSERT_TRUE(context.create_function(*memcpy_repmovs_entry, "memcpy_repmovs"));

    const std::vector<std::pair<recode::analyzer::Address, std::vector<recode::analyzer::AddressRange>>>
        expected_functions{
            {*switch_mode_entry, {{*switch_mode_entry, *switch_mode_entry + 0x50U}}},
            {*memcpy_entry,
             {{*memcpy_entry, *memcpy_entry + (0x140006A9EULL - 0x140006A70ULL)},
              {*memcpy_entry + (0x140006AA0ULL - 0x140006A70ULL), *memcpy_entry + (0x140006ADEULL - 0x140006A70ULL)},
              {*memcpy_entry + (0x140006AE0ULL - 0x140006A70ULL), *memcpy_entry + (0x140006B1EULL - 0x140006A70ULL)},
              {*memcpy_entry + (0x140006B20ULL - 0x140006A70ULL), *memcpy_entry + (0x140006B8EULL - 0x140006A70ULL)},
              {*memcpy_entry + (0x140006B90ULL - 0x140006A70ULL), *memcpy_entry + (0x140006CE4ULL - 0x140006A70ULL)},
              {*memcpy_entry + (0x140006D70ULL - 0x140006A70ULL), *memcpy_entry + (0x140006EA0ULL - 0x140006A70ULL)},
              {*memcpy_entry + (0x140006EB0ULL - 0x140006A70ULL), *memcpy_entry + (0x140006F88ULL - 0x140006A70ULL)},
              {*memcpy_entry + (0x140007000ULL - 0x140006A70ULL), *memcpy_entry + (0x140007042ULL - 0x140006A70ULL)},
              {*memcpy_entry + (0x140007050ULL - 0x140006A70ULL), *memcpy_entry + (0x1400070E4ULL - 0x140006A70ULL)}}}};

    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    for (const auto& [entry, expected_ranges] : expected_functions) {
        ASSERT_GT(context.disassemble_flow(entry), 0U);
        if (context.function_at(entry) == nullptr)
            ASSERT_TRUE(context.create_function(entry));
        const auto* initial_function = context.function_at(entry);
        ASSERT_NE(initial_function, nullptr);
        const auto initial_entry = initial_function->entry;
        std::string initial_ranges;
        for (const auto& range : initial_function->body_ranges) {
            if (!initial_ranges.empty())
                initial_ranges += ", ";
            initial_ranges += std::format("[0x{:X}-0x{:X}]", range.start, range.end);
        }

        const auto code_added = code_event_for_indirect_branches(context, entry);
        analyzer.analyze(context, std::span<const recode::analyzer::AnalysisEvent>{&code_added, 1U}, cancellation);

        const auto* function = context.function_at(entry);
        ASSERT_NE(function, nullptr);
        std::string actual_ranges;
        for (const auto& range : function->body_ranges) {
            if (!actual_ranges.empty())
                actual_ranges += ", ";
            actual_ranges += std::format("[0x{:X}-0x{:X}]", range.start, range.end);
        }
        std::string computed_targets;
        for (const auto& reference : context.references()) {
            if (reference.kind != recode::analyzer::ReferenceKind::computed_jump)
                continue;
            if (!computed_targets.empty())
                computed_targets += ", ";
            computed_targets += std::format("0x{:X}->0x{:X}", reference.source, reference.target);
        }
        SCOPED_TRACE(std::format("Ghidra function entry 0x{:X}; selected entry 0x{:X}; initial ranges: {}; "
                                 "native ranges: {}; computed targets: {}",
                                 entry, initial_entry, initial_ranges, actual_ranges, computed_targets));
        ASSERT_TRUE(function->switch_recovered);
        for (std::size_t index = 0; index < expected_ranges.size(); ++index) {
            const auto& expected = expected_ranges[index];
            EXPECT_TRUE(std::ranges::any_of(function->body_ranges, [&](const auto& actual) {
                return actual.start <= expected.start && actual.end >= expected.end;
            })) << "The native result must retain Ghidra's established interval " << index;
        }
        if (entry == *memcpy_entry) {
            // These tables are stored as nine 32-bit RVAs at image RVAs 0x1B0F0 and 0x1B114. Ghidra's
            // decompiler declines both with "Too many branches"; the native result is accepted only when every
            // emitted edge matches the executable case starts encoded by those PE tables.
            const std::array<std::pair<recode::analyzer::Address,
                                       std::array<recode::analyzer::Address, 9>>,
                              2> verified_tables{{
                {relocate_memcpy(0x140006CE2ULL),
                 {relocate_memcpy(0x140006CE5ULL), relocate_memcpy(0x140006CF9ULL),
                  relocate_memcpy(0x140006D0DULL), relocate_memcpy(0x140006D21ULL),
                  relocate_memcpy(0x140006D35ULL), relocate_memcpy(0x140006D43ULL),
                  relocate_memcpy(0x140006D51ULL), relocate_memcpy(0x140006D5FULL),
                  relocate_memcpy(0x140006D66ULL)}},
                {relocate_memcpy(0x140006E12ULL),
                 {relocate_memcpy(0x140006E15ULL), relocate_memcpy(0x140006E29ULL),
                  relocate_memcpy(0x140006E3DULL), relocate_memcpy(0x140006E51ULL),
                  relocate_memcpy(0x140006E65ULL), relocate_memcpy(0x140006E73ULL),
                  relocate_memcpy(0x140006E81ULL), relocate_memcpy(0x140006E8FULL),
                  relocate_memcpy(0x140006E96ULL)}},
            }};
            for (const auto& [branch, expected_targets] : verified_tables) {
                std::set<recode::analyzer::Address> actual_targets;
                for (const auto& reference : context.references())
                    if (reference.source == branch && reference.kind == recode::analyzer::ReferenceKind::computed_jump)
                        actual_targets.emplace(reference.target);
                EXPECT_EQ(actual_targets,
                          std::set<recode::analyzer::Address>(expected_targets.begin(), expected_targets.end()))
                    << "The native edges must exactly match the fixture's readonly RVA table at branch 0x"
                    << std::format("{:X}", branch);
                for (const recode::analyzer::Address target : expected_targets)
                    EXPECT_TRUE(function->body.contains(target))
                        << "Verified executable case 0x" << std::format("{:X}", target)
                        << " must be included in the recovered function body";
            }
        }
    }
}

/// Verifies that an executable IAT destination outside a function's body envelope is not adopted as a switch case.
TEST(DecompilerSwitchAnalysis, DoesNotClaimExternalTailCallAsSwitchCase) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().decompiler_switch_analysis = true;
    const auto entry = recode::analyzer::tests::find_pdb_function_address(context, "__vcrt_FlsGetValue");
    ASSERT_TRUE(entry.has_value());
    constexpr recode::analyzer::Address branch = 0x140008A4FULL;
    const auto external_tail_target =
        recode::analyzer::tests::find_pdb_function_address(context, "_guard_dispatch_icall_nop");
    ASSERT_TRUE(external_tail_target.has_value());
    ASSERT_GT(context.disassemble_flow(*entry), 0U);
    if (context.function_at(*entry) == nullptr)
        ASSERT_TRUE(context.create_function(*entry, "__vcrt_FlsGetValue"));
    ASSERT_NE(context.function_at(*entry), nullptr);

    const auto* function_before_recovery = context.function_at(*entry);
    const auto body_end_range = std::ranges::max_element(function_before_recovery->body_ranges, {},
                                                        [](const auto& range) { return range.end; });
    const auto body_end = function_before_recovery->body_ranges.empty()
                              ? function_before_recovery->provider_end.value_or(*entry)
                              : body_end_range->end;
    std::vector<std::uint64_t> dynamic_pointer_slots;
    for (const auto& [instruction_address, record] : context.instructions()) {
        const bool belongs_to_body = std::ranges::any_of(function_before_recovery->body_ranges,
                                                         [instruction_address](const auto& range) {
                                                             return range.contains(instruction_address);
                                                         });
        if (!belongs_to_body || record.instruction.flow.kind != sleigh_runtime::FlowKind::indirect_branch ||
            !record.instruction.flow.target || record.instruction.flow.target->space.name() != "ram")
            continue;
        dynamic_pointer_slots.push_back(record.instruction.flow.target->offset);
    }
    recode::decompiler::FunctionDescription description;
    description.name = function_before_recovery->name;
    description.entry = *entry;
    description.end = body_end + 1U;
    // Read-only propagation is what exposes the stale native exit target in this fixture, so reproduce the runtime
    // provider while leaving the indirect branch cells symbolic as the service does.
    recode::decompiler::Decompiler frontend(recode::decompiler::make_x86_64_architecture(),
                                             std::make_shared<AnalysisContextPcode>(context),
                                             std::make_shared<AnalysisContextMemory>(context, true,
                                                                                     std::move(dynamic_pointer_slots)));
    const auto initial_decompilation = frontend.decompile(description);
    EXPECT_EQ(initial_decompilation.c_source.find("Function flows out of bounds"), std::string::npos)
        << initial_decompilation.c_source;
    EXPECT_EQ(initial_decompilation.c_source.find("halt_missing()"), std::string::npos)
        << initial_decompilation.c_source;

    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    const auto code_added = code_event_for_indirect_branches(context, *entry);
    analyzer.analyze(context, std::span<const recode::analyzer::AnalysisEvent>{&code_added, 1U}, cancellation);

    const auto* function = context.function_at(*entry);
    ASSERT_NE(function, nullptr);
    EXPECT_FALSE(function->switch_recovered);
    EXPECT_FALSE(function->body.contains(*external_tail_target));
    EXPECT_FALSE(std::ranges::any_of(context.references(), [branch, external_tail_target](const auto& reference) {
        return reference.source == branch && reference.target == *external_tail_target;
    }));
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

