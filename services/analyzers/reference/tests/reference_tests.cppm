module;

#include <gtest/gtest.h>

export module reference_tests;

import analyzer_constant_propagation;
import analyzer_disassemble_entry_points;
import analyzer_reference;
import analyzer_subroutine_references;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Loads the prologue-free late-call fixture used to compare Reference operand gating with Ghidra's Listing references.
/// @return PE-backed analysis context for `test_reference_discovered_calls.exe`.
/// @throws std::runtime_error when the fixture is missing or rejected by the production PE loader.
[[nodiscard]] AnalysisContext load_reference_discovered_calls_fixture() {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "reference" / "tests" / "data" /
                      "test_reference_discovered_calls.exe";
    auto image = pe::PeLoader::load_file(path);
    if (!image) {
        throw std::runtime_error(image.error().message);
    }
    return AnalysisContext(std::move(*image), "x86-64.sla");
}

/// Verifies p-code LOAD/STORE references match the four keyed rows in the Reference fixture.
TEST(AnalyzerPipelineTest, MaterializesMemoryReferences) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    // Copied from the exact Ghidra operand rows. The set assertion verifies
    // source, target, and operand identity instead of hiding regressions behind
    // a reference count.
    std::set<std::tuple<Address, Address, std::size_t, ReferenceAccess>> actual;
    for (const auto& reference : context.references()) {
        if (reference.kind == ReferenceKind::data) {
            actual.emplace(reference.source, reference.target, reference.operand_index.value_or(99U), reference.access);
        }
    }
    const std::set<std::tuple<Address, Address, std::size_t, ReferenceAccess>> expected{
        {0x140001000, 0x140003000, 1, ReferenceAccess::read}, {0x140001015, 0x140003000, 0, ReferenceAccess::write},
        {0x14000101C, 0x140003000, 1, ReferenceAccess::read}, {0x140001069, 0x140003000, 0, ReferenceAccess::write},
        {0x140001070, 0x140003000, 1, ReferenceAccess::read}, {0x14000107C, 0x140003000, 1, ReferenceAccess::read},
        {0x140001086, 0x140003000, 0, ReferenceAccess::write}};
    EXPECT_EQ(actual, expected);
}

/// Verifies benchmark compaction releases retained p-code without changing Reference's exact Ghidra-derived rows.
TEST(AnalyzerPipelineTest, CompactPcodeModePreservesMemoryReferences) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.retain_decoded_pcode = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    // Stored instructions must be compact while re-decoded candidate p-code still yields the complete keyed oracle set.
    EXPECT_TRUE(std::ranges::all_of(context.instructions(), [](const auto& entry) {
        return entry.second.instruction.pcode.empty();
    }));
    EXPECT_TRUE(std::ranges::any_of(context.instructions(), [](const auto& entry) {
        return entry.second.has_load_store_pcode;
    }));
    std::set<std::tuple<Address, Address, std::size_t, ReferenceAccess>> actual;
    for (const auto& reference : context.references()) {
        if (reference.kind == ReferenceKind::data) {
            actual.emplace(reference.source, reference.target, reference.operand_index.value_or(99U), reference.access);
        }
    }
    const std::set<std::tuple<Address, Address, std::size_t, ReferenceAccess>> expected{
        {0x140001000, 0x140003000, 1, ReferenceAccess::read}, {0x140001015, 0x140003000, 0, ReferenceAccess::write},
        {0x14000101C, 0x140003000, 1, ReferenceAccess::read}, {0x140001069, 0x140003000, 0, ReferenceAccess::write},
        {0x140001070, 0x140003000, 1, ReferenceAccess::read}, {0x14000107C, 0x140003000, 1, ReferenceAccess::read},
        {0x140001086, 0x140003000, 0, ReferenceAccess::write}};
    EXPECT_EQ(actual, expected);
}

/// Verifies p-code resolution keeps reverse-append precedence and falls back past unmapped or future facts.
TEST(ReferenceAnalyzerTest, ResolvesOnlyIndexedPrecedingPathStableFacts) {
    auto context = load_fixture("disassemble_entry_points");
    context.options() = {};
    context.options().reference = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size > 0x20U; });
    const auto data_region =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.readable && !region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    ASSERT_NE(data_region, context.image().memory_regions().end());
    const Address source = executable->start + 0x10U;
    const Address expected_target = data_region->start;
    const sleigh_runtime::Varnode location{"register", 0x28U, 8U};

    sleigh_runtime::Instruction instruction;
    instruction.address = source;
    instruction.length = 1U;
    instruction.pcode.push_back(sleigh_runtime::PcodeOp{
        sleigh_runtime::PcodeOpcode::load, std::nullopt, {location}, std::nullopt});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(source));

    // The newest eligible observation is unmapped, so the older mapped observation remains the usable answer.
    ASSERT_TRUE(context.add_constant_fact(ConstantFact{source, location, expected_target, true, source}));
    ASSERT_TRUE(context.add_constant_fact(
        ConstantFact{source - 1U, location, std::numeric_limits<Address>::max(), true, source}));
    // Later instructions and unstable path joins cannot override the eligible mapped fact at this source.
    ASSERT_TRUE(context.add_constant_fact(ConstantFact{source + 1U, location, expected_target + 1U, true, source}));
    ASSERT_TRUE(context.add_constant_fact(ConstantFact{source - 2U, location, expected_target + 2U, false, source}));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == expected_target &&
               reference.kind == ReferenceKind::data && reference.access == ReferenceAccess::read;
    }));
}

/// Verifies an unrelated code event leaves a changed instruction untouched and its exact event creates the reference.
TEST(ReferenceAnalyzerTest, HonorsCodeAddedEventScope) {
    auto context = load_fixture("reference");
    context.options() = {};
    context.options().reference = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size > 2U; });
    const auto data_region = std::find_if(
        context.image().memory_regions().begin(), context.image().memory_regions().end(),
        [](const pe::MemoryRegion& region) { return region.readable && !region.executable && region.size > 0U; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    ASSERT_NE(data_region, context.image().memory_regions().end());
    const Address source = executable->start;
    const Address target = data_region->start;

    sleigh_runtime::Instruction instruction;
    instruction.address = source;
    instruction.length = 1U;
    instruction.operands.push_back(
        sleigh_runtime::Operand{"qword ptr [absolute]", sleigh_runtime::OperandKind::memory, target});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent unrelated{EventKind::code_added, {source + 1U}, 1U, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&unrelated, 1U}, cancellation);
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(),
                             [source](const Reference& reference) { return reference.source == source; }));

    const AnalysisEvent changed_instruction{EventKind::code_added, {source}, 2U, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&changed_instruction, 1U}, cancellation);
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == target && reference.kind == ReferenceKind::data;
    }));
}

/// Verifies a Ghidra-style address operand can seed delayed code disassembly without creating a function itself.
TEST(ReferenceAnalyzerTest, DisassemblesValidatedAddressTargetsWithoutCreatingFunctions) {
    auto context = load_fixture("reference");
    context.options() = {};
    context.options().reference = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size > 8U; });
    const auto data_region = std::find_if(
        context.image().memory_regions().begin(), context.image().memory_regions().end(),
        [](const pe::MemoryRegion& region) { return region.readable && !region.executable && region.size > 0U; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    ASSERT_NE(data_region, context.image().memory_regions().end());
    const Address target = executable->start;
    const Address source = data_region->start;
    ASSERT_TRUE(context.decode(target));
    ASSERT_FALSE(context.instructions().contains(target));

    // A synthetic code unit models the already-referenced instruction operand while keeping the target bytes undefined.
    sleigh_runtime::Instruction source_instruction;
    source_instruction.address = source;
    source_instruction.length = 1U;
    source_instruction.operands.push_back(
        sleigh_runtime::Operand{"function address", sleigh_runtime::OperandKind::address, target});
    ASSERT_TRUE(context.define_instruction(std::move(source_instruction)));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent event{EventKind::code_added, {source}, 1U, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&event, 1U}, cancellation);

    EXPECT_TRUE(context.instructions().contains(target));
    EXPECT_EQ(context.function_at(target), nullptr);
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == target && reference.kind == ReferenceKind::data &&
               reference.access == ReferenceAccess::unspecified;
    }));
}

/// Verifies Reference does not reinterpret mapped data as code when Ghidra's execute-set option is enabled.
TEST(ReferenceAnalyzerTest, RespectsExecuteFlagForPointerToCodeCandidates) {
    auto context = load_fixture("reference");
    context.options() = {};
    context.options().reference = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size > 0x20U; });
    const auto data_region = std::find_if(
        context.image().memory_regions().begin(), context.image().memory_regions().end(),
        [](const pe::MemoryRegion& region) { return region.readable && !region.executable && region.size > 0U; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    ASSERT_NE(data_region, context.image().memory_regions().end());
    ASSERT_TRUE(context.options().respect_execute_flag);

    const Address source = executable->start + 0x10U;
    const Address target = data_region->start;
    ASSERT_FALSE(context.image().is_executable(target));
    ASSERT_FALSE(context.instructions().contains(target));

    // Address-kind operands are the Reference path that probes possible pointer-to-code targets without a LOAD/STORE.
    sleigh_runtime::Instruction source_instruction;
    source_instruction.address = source;
    source_instruction.length = 1U;
    source_instruction.operands.push_back(
        sleigh_runtime::Operand{"data address", sleigh_runtime::OperandKind::address, target});
    ASSERT_TRUE(context.define_instruction(std::move(source_instruction)));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent event{EventKind::code_added, {source}, 1U, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&event, 1U}, cancellation);

    // The explicit address relation remains observable, but a non-executable target must not create Listing code.
    EXPECT_FALSE(context.instructions().contains(target));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == target && reference.kind == ReferenceKind::data &&
               reference.access == ReferenceAccess::unspecified;
    }));
}

/// Verifies an address-only LEA with no Ghidra Listing reference cannot trigger Reference disassembly or invent a call target.
TEST(ReferenceAnalyzerTest, IgnoresReferenceFreeLeaAsSubroutineTarget) {
    auto context = load_reference_discovered_calls_fixture();
    context.options() = {};
    context.options().disassemble_entry_points = true;
    context.options().subroutine_references = true;
    context.options().reference = true;
    context.options().constant_propagation = false;
    context.options().seed_provider_functions = false;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    constexpr Address lea_source = 0x140001025U;
    constexpr Address hidden_call_source = 0x140001040U;
    constexpr Address hidden_call_target = 0x140001046U;
    ASSERT_TRUE(context.instructions().contains(lea_source));
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.source == lea_source && reference.target == hidden_call_source;
    })) << "Ghidra's Listing has no reference for this LEA operand, so Reference must not synthesize one";
    EXPECT_FALSE(context.instructions().contains(hidden_call_source))
        << "the reference-free LEA target must stay outside the Listing";
    EXPECT_EQ(context.function_at(hidden_call_target), nullptr)
        << "Subroutine References must not consume a CALL hidden behind a reference-free LEA";
}

/// Verifies a data read that points into executable bytes is not reclassified as a subroutine candidate.
TEST(ReferenceAnalyzerTest, DoesNotDisassembleReadAccessTargetsAsCode) {
    auto context = load_fixture("reference");
    context.options() = {};
    context.options().reference = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size > 8U; });
    const auto data_region = std::find_if(
        context.image().memory_regions().begin(), context.image().memory_regions().end(),
        [](const pe::MemoryRegion& region) { return region.readable && !region.executable && region.size > 0U; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    ASSERT_NE(data_region, context.image().memory_regions().end());
    const Address target = executable->start;
    const Address source = data_region->start;
    ASSERT_TRUE(context.decode(target));

    // LOAD p-code ties the operand to a read so the Ghidra read/write exclusion is exercised directly.
    sleigh_runtime::Instruction source_instruction;
    source_instruction.address = source;
    source_instruction.length = 1U;
    source_instruction.operands.push_back(
        sleigh_runtime::Operand{"qword ptr [function address]", sleigh_runtime::OperandKind::memory, target});
    source_instruction.pcode.push_back(sleigh_runtime::PcodeOp{
        sleigh_runtime::PcodeOpcode::load, std::nullopt, {sleigh_runtime::Varnode{"const", target, 8U}},
        std::nullopt, 0U, 0U});
    ASSERT_TRUE(context.define_instruction(std::move(source_instruction)));

    ReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent event{EventKind::code_added, {source}, 1U, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&event, 1U}, cancellation);

    EXPECT_FALSE(context.instructions().contains(target));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == target && reference.access == ReferenceAccess::read;
    }));
}
/// Verifies unrestricted repeat analysis requeues existing listing state and
/// remains idempotent instead of reseeding only the PE entry point.
TEST(AnalyzerPipelineTest, ReAnalyzeAllIsIdempotentForExistingListing) {
    auto context = load_fixture("reference");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);
    const auto instruction_count = context.instructions().size();
    const auto reference_count = context.references().size();
    const auto repeated = manager.re_analyze_all();
    ASSERT_TRUE(repeated.completed);
    EXPECT_EQ(context.instructions().size(), instruction_count);
    EXPECT_EQ(context.references().size(), reference_count);
}

/// Verifies a register-relative displacement is not mistaken for an absolute
/// image address when no typed operand value is available.
TEST(AnalyzerPipelineTest, IgnoresRegisterRelativeHexDisplacements) {
    auto context = load_fixture("disassemble_entry_points");
    context.options() = {};
    context.options().reference = true;
    context.options().constant_propagation = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    sleigh_runtime::Instruction instruction;
    instruction.address = executable->start + 0x300U;
    instruction.length = 1;
    instruction.operands.push_back(
        sleigh_runtime::Operand{"qword ptr [rsp + 0x8]", sleigh_runtime::OperandKind::memory, std::nullopt});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    const auto result = manager.analyze(std::array<Address, 1>{executable->start + 0x300U});
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(std::none_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == executable->start + 0x300U;
    }));
}

} // namespace
} // namespace recode::analyzer::tests
