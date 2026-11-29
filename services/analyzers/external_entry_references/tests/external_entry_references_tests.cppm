// Module purpose: Verifies external-entry function creation follows Ghidra's pre-existing-instruction, event-scope,
// and no-fall-through contract without letting the analyzer perform unrelated disassembly.

module;

#include <gtest/gtest.h>

export module external_entry_references_tests;

import analyzer_external_entry_references;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies all fixture export entries are marked while a fall-through entry is not made a function.
TEST(ExternalEntryReferencesAnalyzerTest, CreatesOnlyGoodExportFunctionStarts) {
    auto context = load_fixture("external_entry_references");
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
        }
    }
    CancellationToken cancellation;
    ExternalEntryReferencesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    // The native PE loader exposes three named executable exports; the entry point is one of them.
    EXPECT_EQ(context.external_entries().size(), 3U);
    EXPECT_NE(context.function_at(0x140001000ULL), nullptr);
    EXPECT_NE(context.function_at(0x140001014ULL), nullptr);
    EXPECT_NE(context.function_at(0x140001028ULL), nullptr);
    EXPECT_EQ(context.function_at(0x140001054ULL), nullptr);
}

/// Verifies an undecoded external entry does not cause the analyzer to disassemble code or synthesize a function.
TEST(ExternalEntryReferencesAnalyzerTest, RequiresAnExistingInstructionAtTheEntry) {
    auto context = load_fixture("external_entry_references");
    context.options().seed_provider_functions = false;
    const auto code_region =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(code_region, context.image().memory_regions().end());
    const auto instruction_count = context.instructions().size();
    const auto function_count = context.functions().size();
    const AnalysisEvent memory_event{EventKind::memory_added, {code_region->start}, 1U, false};

    CancellationToken cancellation;
    ExternalEntryReferencesAnalyzer analyzer;
    analyzer.analyze(context, std::span<const AnalysisEvent>{&memory_event, 1U}, cancellation);

    EXPECT_EQ(context.instructions().size(), instruction_count);
    EXPECT_EQ(context.functions().size(), function_count);
}

/// Verifies a reopened-project Listing row can qualify an entry through a bounded provider read.
TEST(ExternalEntryReferencesAnalyzerTest, UsesPersistedListingAndFunctionFlagsOnRepeatedRuns) {
    auto context = load_fixture("external_entry_references");
    context.options().seed_provider_functions = false;
    const auto candidate = std::find_if(context.image().exported_symbols().begin(),
                                        context.image().exported_symbols().end(), [&](const auto& exported) {
                                            return !exported.forwarded && context.image().is_executable(exported.address_va) &&
                                                   !context.instructions().contains(exported.address_va) &&
                                                   !context.functions().contains(exported.address_va);
                                        });
    ASSERT_NE(candidate, context.image().exported_symbols().end());
    const Address persisted_entry = candidate->address_va;

    bool queried_persisted_entry = false;
    auto project_state = std::make_shared<ProjectModelReadSource>();
    project_state->has_listing_instruction = [persisted_entry, &queried_persisted_entry](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        std::vector<std::uint8_t> flags;
        flags.reserve(addresses.size());
        for (const Address address : addresses) {
            queried_persisted_entry = queried_persisted_entry || address == persisted_entry;
            flags.push_back(static_cast<std::uint8_t>(address == persisted_entry));
        }
        return flags;
    };
    project_state->has_function_entry = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    project_state->visit_instruction_batches = [persisted_entry](const ProjectCoverageInstructionBatchVisitor& visitor)
        -> std::expected<void, std::string> {
        const std::array rows{ProjectCoverageInstruction{persisted_entry, 1U, false, std::nullopt}};
        return visitor(rows);
    };
    context.set_project_model_read_source(std::move(project_state));

    CancellationToken cancellation;
    ExternalEntryReferencesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_NE(context.function_at(persisted_entry), nullptr);
    EXPECT_TRUE(queried_persisted_entry);
}

/// Verifies the analyzer creates only the in-scope decoded export and leaves unrelated entries and code untouched.
TEST(ExternalEntryReferencesAnalyzerTest, HonorsEventScopeAndDoesNotDisassembleEntries) {
    auto context = load_fixture("external_entry_references");
    context.options().seed_provider_functions = false;
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && exported.name && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
        }
    }
    const auto candidate = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [&](const auto& exported) {
            if (exported.forwarded || !exported.name || !context.instructions().contains(exported.address_va)) {
                return false;
            }
            return std::none_of(context.instructions().begin(), context.instructions().end(), [&](const auto& item) {
                return item.second.instruction.flow.has_fallthrough &&
                       item.first + item.second.instruction.length == exported.address_va;
            });
        });
    ASSERT_NE(candidate, context.image().exported_symbols().end());
    const auto instruction_count = context.instructions().size();
    const AnalysisEvent code_event{EventKind::code_added, {candidate->address_va}, 1U, false};

    CancellationToken cancellation;
    ExternalEntryReferencesAnalyzer analyzer;
    analyzer.analyze(context, std::span<const AnalysisEvent>{&code_event, 1U}, cancellation);

    EXPECT_NE(context.function_at(candidate->address_va), nullptr);
    EXPECT_EQ(context.instructions().size(), instruction_count);
    for (const auto& exported : context.image().exported_symbols()) {
        if (exported.address_va != candidate->address_va) {
            EXPECT_EQ(context.function_at(exported.address_va), nullptr);
        }
    }
}

/// Verifies a data-only external-entry seed cannot become a function even when explicitly present in shared analysis
/// state. Ghidra's eligibility checks require an executable code address before function creation.
TEST(ExternalEntryReferencesAnalyzerTest, RejectsDataOnlyExternalEntries) {
    auto context = load_fixture("external_entry_references");
    constexpr Address data_entry = 0x140002000ULL;
    ASSERT_FALSE(context.image().is_executable(data_entry));
    ASSERT_TRUE(context.add_external_entry(data_entry));
    const auto function_count = context.functions().size();
    CancellationToken cancellation;
    ExternalEntryReferencesAnalyzer analyzer;

    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(context.functions().size(), function_count);
    EXPECT_EQ(context.function_at(data_entry), nullptr);
}

/// Verifies an already existing function at an external entry is preserved with its original user name.
TEST(ExternalEntryReferencesAnalyzerTest, PreservesPreexistingFunctionAtExternalEntry) {
    auto context = load_fixture("external_entry_references");
    const auto candidate = std::find_if(context.image().exported_symbols().begin(),
                                        context.image().exported_symbols().end(), [&](const auto& exported) {
                                            return !exported.forwarded && exported.name &&
                                                   context.image().is_executable(exported.address_va);
                                        });
    ASSERT_NE(candidate, context.image().exported_symbols().end());
    ASSERT_TRUE(context.disassemble_flow(candidate->address_va));
    ASSERT_TRUE(context.create_function(candidate->address_va, "user_owned_entry"));
    const AnalysisEvent code_event{EventKind::code_added, {candidate->address_va}, 1U, false};
    CancellationToken cancellation;
    ExternalEntryReferencesAnalyzer analyzer;

    analyzer.analyze(context, std::span<const AnalysisEvent>{&code_event, 1U}, cancellation);

    ASSERT_NE(context.function_at(candidate->address_va), nullptr);
    EXPECT_EQ(context.function_at(candidate->address_va)->name, "user_owned_entry");
}

/// Verifies a caller-provided external-entry seed creates a function even when no PE export supplies that address.
TEST(ExternalEntryReferencesAnalyzerTest, CreatesUserAddedNonExportEntry) {
    auto context = load_fixture("external_entry_references");
    context.options().seed_provider_functions = false;
    const auto code_region =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size > 0U; });
    ASSERT_NE(code_region, context.image().memory_regions().end());
    const Address user_entry = code_region->start + code_region->size - 1U;
    ASSERT_FALSE(std::any_of(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                             [user_entry](const auto& symbol) { return symbol.address_va == user_entry; }));

    // The adapter models an already-decoded user-created entry; the analyzer must not require PE export metadata.
    sleigh_runtime::Instruction instruction;
    instruction.address = user_entry;
    instruction.length = 1U;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.add_external_entry(user_entry));
    ASSERT_EQ(context.function_at(user_entry), nullptr);
    const AnalysisEvent code_event{EventKind::code_added, {user_entry}, 1U, false};

    CancellationToken cancellation;
    ExternalEntryReferencesAnalyzer analyzer;
    analyzer.analyze(context, std::span<const AnalysisEvent>{&code_event, 1U}, cancellation);

    EXPECT_NE(context.function_at(user_entry), nullptr);
    EXPECT_TRUE(context.image().is_executable(user_entry));
    EXPECT_FALSE(std::any_of(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                             [user_entry](const auto& symbol) { return symbol.address_va == user_entry; }));
}
/// Verifies the original analyzer identity and priority are stable for scheduler integration.
TEST(ExternalEntryReferencesAnalyzerTest, PreservesAnalyzerDescriptor) {
    const auto descriptor = ExternalEntryReferencesAnalyzer{}.descriptor();
    EXPECT_EQ(descriptor.name, "External Entry References");
    EXPECT_EQ(descriptor.priority, 398);
}

} // namespace
} // namespace recode::analyzer::tests
