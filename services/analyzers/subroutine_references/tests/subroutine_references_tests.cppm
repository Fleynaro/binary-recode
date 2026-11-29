// Module purpose: This test module validates the Subroutine References analyzer against small Ghidra-derived PE
// function and call fixtures, plus synthetic Listing states that isolate scheduling, thunk, and overlap contracts.
// Tests intentionally keep each instruction/call graph small so Ghidra/native differences are reproducible.
module;

#include <gtest/gtest.h>

export module subroutine_references_tests;

import analyzer;
import analyzer_disassemble_entry_points;
import analyzer_create_thunks_early;
import analyzer_subroutine_references;
import analyzer_test_support;
import recode.core.contracts.project_query;
import recode.core.instruction;
import recode.core.reference;
import std;

namespace recode::analyzer::tests {
namespace {

/// Returns the complete post-analysis body oracle copied from the Ghidra
/// Delta for `tests/data/test_subroutine_references.exe`.
[[nodiscard]] std::vector<ExpectedFunctionBody> expected_fixture_bodies() {
    return {{0x140001000, {{0x140001000, 0x14000100A}}},
            {0x140001014, {{0x140001014, 0x14000101E}}},
            {0x140001028, {{0x140001028, 0x140001032}}},
            {0x14000103C, {{0x14000103C, 0x140001046}}},
            {0x140001050, {{0x140001050, 0x14000105F}}},
            {0x140001068, {{0x140001068, 0x140001077}}},
            {0x140001098, {{0x140001098, 0x1400010D9}}},
            {0x1400010E0, {{0x140001080, 0x14000108F}, {0x1400010E0, 0x140001114}}},
            {0x14000111C, {{0x14000111C, 0x14000113C}}},
            {0x140001144, {{0x140001144, 0x140001148}}},
            {0x140001150, {{0x140001150, 0x140001161}}},
            {0x140001168, {{0x140001168, 0x140001179}}},
            {0x140001180, {{0x140001180, 0x1400011A6}}},
            {0x1400011B0, {{0x1400011B0, 0x1400011D4}}},
            {0x1400011DC, {{0x1400011DC, 0x1400011FE}}},
            {0x140001208, {{0x140001208, 0x14000120C}}},
            {0x14000122C, {{0x140001214, 0x140001225}, {0x14000122C, 0x140001293}}},
            {0x14000129C, {{0x14000129C, 0x14000129C}}},
            {0x1400012C4, {{0x1400012C4, 0x1400012C4}}}};
}

/// Returns the eleven provider/importer function entries present before the
/// Subroutine References task, copied from the Ghidra before-analysis table.
[[nodiscard]] std::set<Address> expected_initial_entries() {
    return {0x140001098, 0x1400010E0, 0x14000111C, 0x140001150, 0x140001168, 0x140001180,
            0x1400011B0, 0x1400011DC, 0x14000122C, 0x14000129C, 0x1400012C4};
}

/// Returns the eight entries added by FunctionAnalyzer in the Ghidra Delta.
[[nodiscard]] std::set<Address> expected_created_entries() {
    return {0x140001000, 0x140001014, 0x140001028, 0x14000103C, 0x140001050, 0x140001068, 0x140001144, 0x140001208};
}

/// Returns the thunk-entry to thunk-destination pairs recorded by the default-on Ghidra early-thunk fixture run.
[[nodiscard]] std::map<Address, Address> expected_fixture_thunk_targets() {
    return {{0x140001144, 0x140001050}, {0x140001208, 0x140001068}};
}

/// Describes one direct call row from the immutable Ghidra fixture oracle.
struct ExpectedCall {
    Address source{};
    Address target{};
    Address fallthrough{};
};

/// Returns every direct call reference observed before Ghidra analysis.
[[nodiscard]] std::array<ExpectedCall, 23> expected_calls() {
    return {{{0x14000109C, 0x140001000, 0x1400010A1}, {0x1400010AF, 0x140001014, 0x1400010B4},
             {0x1400010CC, 0x14000103C, 0x1400010D1}, {0x1400010E4, 0x140001000, 0x1400010E9},
             {0x1400010F8, 0x140001028, 0x1400010FD}, {0x140001120, 0x140001000, 0x140001125},
             {0x140001154, 0x140001144, 0x140001159}, {0x14000116C, 0x140001150, 0x140001171},
             {0x14000118E, 0x140001180, 0x140001193}, {0x1400011BA, 0x1400011DC, 0x1400011BF},
             {0x1400011E6, 0x1400011B0, 0x1400011EB}, {0x140001234, 0x140001028, 0x140001239},
             {0x140001248, 0x14000103C, 0x14000124D}, {0x140001267, 0x140001000, 0x14000126C},
             {0x140001277, 0x140001014, 0x14000127C}, {0x1400012C8, 0x140001098, 0x1400012CD},
             {0x1400012CD, 0x1400010E0, 0x1400012D2}, {0x1400012D2, 0x14000111C, 0x1400012D7},
             {0x1400012D7, 0x140001168, 0x1400012DC}, {0x1400012E1, 0x140001180, 0x1400012E6},
             {0x1400012EB, 0x1400011DC, 0x1400012F0}, {0x1400012F0, 0x140001208, 0x1400012F5},
             {0x1400012FA, 0x14000122C, 0x1400012FF}}};
}

/// Converts a function map into a stable body snapshot for idempotency checks.
[[nodiscard]] std::map<Address, std::vector<AddressRange>> body_snapshot(const AnalysisContext& context) {
    std::map<Address, std::vector<AddressRange>> result;
    for (const auto& [entry, function] : context.functions()) {
        result.emplace(entry, function.body_ranges);
    }
    return result;
}

/// Returns whether a native reference is one of the call-reference categories
/// that FunctionAnalyzer's ReferenceType.isCall() accepts.
[[nodiscard]] bool is_call_reference(const Reference& reference) {
    return reference.kind == ReferenceKind::conditional_call || reference.kind == ReferenceKind::unconditional_call ||
           reference.kind == ReferenceKind::computed_call || reference.kind == ReferenceKind::external;
}

/// Verifies the complete direct-call inventory and ensures duplicate discovery
/// did not create duplicate native references.
void expect_fixture_calls(const AnalysisContext& context) {
    std::vector<ExpectedCall> actual;
    for (const auto& reference : context.references()) {
        if (!is_call_reference(reference) || !reference.fallthrough) {
            continue;
        }
        actual.push_back(ExpectedCall{reference.source, reference.target, *reference.fallthrough});
    }
    std::sort(actual.begin(), actual.end(), [](const ExpectedCall& left, const ExpectedCall& right) {
        return std::tie(left.source, left.target, left.fallthrough) <
               std::tie(right.source, right.target, right.fallthrough);
    });
    const auto expected = expected_calls();
    ASSERT_EQ(actual.size(), expected.size());
    for (const auto& call : expected) {
        EXPECT_NE(std::find_if(actual.begin(), actual.end(),
                               [&](const ExpectedCall& candidate) {
                                   return candidate.source == call.source && candidate.target == call.target &&
                                          candidate.fallthrough == call.fallthrough;
                               }),
                  actual.end())
            << "missing call reference from 0x" << std::hex << call.source << " to 0x" << call.target;
    }
}

/// Builds a minimal synthetic instruction with an explicit flow for tests that
/// isolate FunctionAnalyzer branches not expressible as x64 machine code.
[[nodiscard]] sleigh_runtime::Instruction synthetic_instruction(Address address, sleigh_runtime::FlowKind kind,
                                                                std::optional<Address> target, bool has_fallthrough,
                                                                bool terminal) {
    sleigh_runtime::Instruction instruction;
    instruction.address = address;
    instruction.length = 1;
    instruction.flow = {kind, target ? std::optional{sleigh_runtime::Varnode{"ram", *target, 8}} : std::nullopt,
                        has_fallthrough, terminal};
    return instruction;
}

/// Adds a direct call only after the priority-399 analyzer has drained its initial work.
class LateCallCodeProducerAnalyzer final : public Analyzer {
public:
    /// Creates the priority-402 code producer used to exercise late code callbacks.
    LateCallCodeProducerAnalyzer(Address source, Address target) : source_(source), target_(target) {}

    /// Runs once on the initial memory event, after Subroutine References' normal-priority turn.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Late Call Code Producer Fixture", 402, {EventKind::memory_added}, {}};
    }

    /// Inserts the new direct-call instruction, which must cause Subroutine References to reenter.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override {
        if (cancellation.is_cancelled() || instruction_added_ ||
            std::none_of(events.begin(), events.end(),
                         [](const AnalysisEvent& event) { return event.kind == EventKind::memory_added; })) {
            return;
        }
        instruction_added_ = context.define_instruction(
            synthetic_instruction(source_, sleigh_runtime::FlowKind::call, target_, true, false));
    }

    /// Reports whether the late call instruction was inserted.
    [[nodiscard]] bool instruction_added() const noexcept { return instruction_added_; }

private:
    Address source_{};
    Address target_{};
    bool instruction_added_{};
};

/// Converts a pre-existing jump to a call-return flow only after the priority-202 thunk pass has completed.
class LateFlowOverrideProducerAnalyzer final : public Analyzer {
public:
    /// Creates the priority-402 producer for one existing jump reference.
    LateFlowOverrideProducerAnalyzer(Address source, Address target) : source_(source), target_(target) {}

    /// Runs once on initial memory, after the early thunk pass has already inspected the jump source.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Late Flow Override Producer Fixture", 402, {EventKind::memory_added}, {}};
    }

    /// Changes the jump's reference to call-return flow so the earlier thunk pass must re-enter.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override {
        if (cancellation.is_cancelled() || changed_ ||
            std::none_of(events.begin(), events.end(),
                         [](const AnalysisEvent& event) { return event.kind == EventKind::memory_added; })) {
            return;
        }
        changed_ = context.set_flow_override(source_, FlowOverride::call_return, target_);
    }

    /// Reports whether the flow override changed.
    [[nodiscard]] bool changed() const noexcept { return changed_; }

private:
    Address source_{};
    Address target_{};
    bool changed_{};
};

/// Verifies the real PE fixture against hardcoded Ghidra bodies, existing-entry
/// filtering, call fan-in, and the absence of the repository-only body pass.
TEST(SubroutineReferencesIntegrationTest, MatchesGhidraDeltaAndCreatesBodiesSynchronously) {
    auto context = load_fixture("subroutine_references");
    auto& options = context.options();
    options.function_start_search = false;
    options.reference = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    options.known_non_returning_functions = false;
    options.discovered_non_returning_functions = false;
    prepare_fixture_listing(context);

    AutoAnalysisManager manager(context);
    // Seed provider functions without running EntryPointAnalyzer, which the matching Ghidra harness leaves disabled.
    ASSERT_TRUE(manager.analyze().completed);

    // This is the exact pre-target boundary used by run_ghidra.py.  The first
    // pass intentionally has no FunctionAnalyzer, so it proves provider seeds
    // and disassembly are not being mistaken for call-driven creation.
    std::set<Address> initial_entries;
    for (const auto& [entry, function] : context.functions()) {
        static_cast<void>(function);
        initial_entries.insert(entry);
    }
    EXPECT_EQ(initial_entries, expected_initial_entries());

    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    const auto result = manager.re_analyze_all();
    ASSERT_TRUE(result.completed);

    const auto expected_bodies = expected_fixture_bodies();
    ASSERT_EQ(context.functions().size(), expected_bodies.size());
    expect_function_bodies(context, expected_bodies);
    expect_fixture_calls(context);

    const auto created = expected_created_entries();
    for (const Address entry : created) {
        EXPECT_TRUE(context.functions().contains(entry));
    }
    for (const Address entry : expected_initial_entries()) {
        EXPECT_TRUE(context.functions().contains(entry));
    }
    EXPECT_FALSE(context.function_at(0x140001000)->thunk);
    for (const auto& [entry, destination] : expected_fixture_thunk_targets()) {
        const auto* thunk = context.function_at(entry);
        ASSERT_NE(thunk, nullptr) << std::hex << entry;
        EXPECT_TRUE(thunk->thunk) << std::hex << entry;
        ASSERT_NE(thunk->thunk_target, std::nullopt) << std::hex << entry;
        EXPECT_EQ(*thunk->thunk_target, destination) << std::hex << entry;
    }

    // FunctionBodyAnalyzer is not an upstream Ghidra component and is not in
    // this pipeline. Function creation itself already supplied the complete
    // bodies and CFGs before the manager drained this pass.
    EXPECT_EQ(std::find_if(manager.registry().analyzers().begin(), manager.registry().analyzers().end(),
                           [](const auto& analyzer) { return analyzer->descriptor().name == "Function Body"; }),
              manager.registry().analyzers().end());
    EXPECT_TRUE(std::all_of(created.begin(), created.end(),
                            [&](Address entry) { return !context.functions().at(entry).blocks.empty(); }));
}

/// Verifies repeated AutoAnalysisManager scheduling is idempotent and does not
/// duplicate either calls, functions, or body ranges.
TEST(SubroutineReferencesIntegrationTest, RepeatedAnalysisIsIdempotent) {
    auto context = load_fixture("subroutine_references");
    context.options().function_start_search = false;
    context.options().reference = false;
    context.options().data_reference = false;
    context.options().scalar_operand_references = false;
    context.options().stack = false;
    context.options().constant_propagation = false;
    context.options().non_returning_functions = false;
    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = false;
    prepare_fixture_listing(context);

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);
    const auto first_bodies = body_snapshot(context);
    const auto first_reference_count = context.references().size();
    const auto first_function_count = context.functions().size();

    ASSERT_TRUE(manager.re_analyze_all().completed);
    EXPECT_EQ(body_snapshot(context), first_bodies);
    EXPECT_EQ(context.references().size(), first_reference_count);
    EXPECT_EQ(context.functions().size(), first_function_count);
    expect_fixture_calls(context);
}

/// Verifies a repeat pass can discover a callee from persisted Listing/reference rows without hydrating the local
/// compatibility instruction or reference maps.
TEST(SubroutineReferencesIntegrationTest, RepeatedPassReadsPersistedCallEdgesAndCreatesMissingTarget) {
    auto context = load_fixture("subroutine_references");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().create_only_thunks = false;
    constexpr Address source_address = 0x14000109CU;
    constexpr Address target_address = 0x140001000U;
    auto read_source = std::make_shared<ProjectModelReadSource>();
    std::size_t persisted_listing_scans{};
    std::size_t persisted_reference_page_scans{};
    read_source->visit_listing_record_batches =
        [source_address, &persisted_listing_scans](const ProjectListingRecordBatchVisitor& visitor)
            -> std::expected<void, std::string> {
        ++persisted_listing_scans;
        std::array<recode::core::contracts::ListingQueryRecord, 1> rows;
        auto& instruction = rows.front().instruction;
        instruction.key = recode::core::InstructionKey{
            recode::core::EntityId{"persisted-instruction"},
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, source_address}};
        instruction.length = 5U;
        instruction.flow.kind = recode::core::FlowKind::call;
        instruction.flow.has_fallthrough = true;
        return visitor(rows);
    };
    read_source->references_from_pages =
        [source_address, target_address, &persisted_reference_page_scans](
            std::span<const recode::core::Address> sources, std::size_t offset, std::size_t limit)
            -> std::expected<std::vector<recode::core::ReferencePage>, std::string> {
        ++persisted_reference_page_scans;
        if (limit != 16U)
            return std::unexpected(std::string{"unexpected outgoing-reference page size"});
        std::vector<recode::core::ReferencePage> pages(sources.size());
        for (std::size_t index = 0; index < sources.size(); ++index) {
            auto& page = pages[index];
            page.offset = offset;
            page.total_count = sources[index].offset == source_address ? 1U : 0U;
            if (offset == 0U && page.total_count != 0U) {
                recode::core::Reference reference;
                reference.id = recode::core::EntityId{"persisted-call"};
                reference.source = sources[index];
                reference.target = recode::core::Address{recode::core::AddressSpaceId{"ram"}, target_address};
                reference.kind = recode::core::ReferenceKind::unconditional_call;
                page.references.push_back(std::move(reference));
            }
        }
        return pages;
    };
    read_source->has_function_entry =
        [](std::span<const Address> addresses) -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size());
    };
    read_source->has_listing_instruction =
        [target_address](std::span<const Address> addresses) -> std::expected<std::vector<std::uint8_t>, std::string> {
        std::vector<std::uint8_t> flags;
        flags.reserve(addresses.size());
        for (const Address address : addresses)
            flags.push_back(address == target_address ? 1U : 0U);
        return flags;
    };
    context.set_project_model_read_source(std::move(read_source));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    EXPECT_EQ(persisted_listing_scans, 1U) << "the initial full-set callback should scan persisted Listing once";
    EXPECT_EQ(persisted_reference_page_scans, 1U)
        << "the persisted Listing batch should fetch outgoing references in one set-oriented call";
    EXPECT_TRUE(context.functions().contains(target_address));
    EXPECT_FALSE(context.instructions().contains(source_address))
        << "persisted source Listing rows should not be copied into the mutable context";
}

/// Verifies a late reference and a newly decoded call each trigger target discovery for only their changed source.
TEST(SubroutineReferencesIntegrationTest, DiscoversTargetsFromCodeAndLateReferenceEvents) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().subroutine_references = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address late_call_source = region->start + 0x180U;
    const Address late_target = late_call_source + 0x20U;
    const Address new_code_call_source = region->start + 0x190U;
    const Address new_code_target = new_code_call_source + 0x20U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(late_call_source, sleigh_runtime::FlowKind::call, late_target, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(late_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(new_code_call_source, sleigh_runtime::FlowKind::call, new_code_target, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(new_code_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == late_call_source && reference.target == late_target &&
               reference.kind == ReferenceKind::unconditional_call;
    }));
    ASSERT_FALSE(context.function_at(late_target));
    ASSERT_FALSE(context.function_at(new_code_target));

    SubroutineReferencesAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array late_reference_event{AnalysisEvent{EventKind::reference_added, {late_call_source}}};
    analyzer.analyze(context, late_reference_event, cancellation);
    EXPECT_NE(context.function_at(late_target), nullptr)
        << "a call reference resolved after its source was decoded must still create the Ghidra-visible target";

    const std::array code_added_event{AnalysisEvent{EventKind::code_added, {new_code_call_source}}};
    analyzer.analyze(context, code_added_event, cancellation);
    EXPECT_NE(context.function_at(new_code_target), nullptr)
        << "a code-added event must still discover a materialized direct call target";
    EXPECT_EQ(analyzer.descriptor().triggers,
              (std::set<EventKind>{EventKind::memory_added, EventKind::code_added, EventKind::flow_changed}));
    EXPECT_EQ(analyzer.descriptor().priority_reentry_triggers,
              (std::set<EventKind>{EventKind::code_added, EventKind::reference_added}));
}

/// Verifies late code from a higher-priority analyzer requeues Subroutine References as in Ghidra's analyzer queue.
TEST(SubroutineReferencesSchedulingTest, ReentersAfterLaterCodeAddition) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().function_start_search = false;
    context.options().subroutine_references = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address late_source = region->start + 0x180U;
    const Address late_target = late_source + 0x20U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(late_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_FALSE(context.function_at(late_target));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    auto late_producer = std::make_unique<LateCallCodeProducerAnalyzer>(late_source, late_target);
    auto* late_producer_state = late_producer.get();
    manager.register_analyzer(std::move(late_producer));

    const AnalysisResult result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    EXPECT_TRUE(result.errors.empty());
    ASSERT_TRUE(late_producer_state->instruction_added());
    EXPECT_NE(context.function_at(late_target), nullptr)
        << "Ghidra reruns Subroutine References for code added by a later-priority analyzer";

    const auto producer_call = std::find(result.executed_analyzers.begin(), result.executed_analyzers.end(),
                                         "Late Call Code Producer Fixture");
    ASSERT_NE(producer_call, result.executed_analyzers.end());
    const auto reentered_subroutine_references = std::find(producer_call + 1, result.executed_analyzers.end(),
                                                           "Subroutine References");
    EXPECT_NE(reentered_subroutine_references, result.executed_analyzers.end());
}

/// Verifies the priority-202 thunk-only callback revisits calls exposed by a later code-producing analyzer.
TEST(SubroutineReferencesSchedulingTest, EarlyThunkPassReentersAfterLaterCodeAddition) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().function_start_search = false;
    context.options().subroutine_references = true;
    context.options().create_thunks_early = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address late_source = region->start + 0x180U;
    const Address thunk_entry = late_source + 0x20U;
    const Address thunk_destination = late_source + 0x30U;
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        thunk_entry, sleigh_runtime::FlowKind::branch, thunk_destination, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        thunk_destination, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateThunksEarlyAnalyzer>());
    auto late_producer = std::make_unique<LateCallCodeProducerAnalyzer>(late_source, thunk_entry);
    auto* late_producer_state = late_producer.get();
    manager.register_analyzer(std::move(late_producer));

    const AnalysisResult result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    EXPECT_TRUE(result.errors.empty());
    ASSERT_TRUE(late_producer_state->instruction_added());
    const Function* thunk = context.function_at(thunk_entry);
    ASSERT_NE(thunk, nullptr)
        << "Ghidra's priority-202 CreateThunkAnalyzer is requeued for code discovered after its first callback";
    EXPECT_TRUE(thunk->thunk);
    ASSERT_NE(thunk->thunk_target, std::nullopt);
    EXPECT_EQ(*thunk->thunk_target, thunk_destination);

    const auto producer_call = std::find(result.executed_analyzers.begin(), result.executed_analyzers.end(),
                                         "Late Call Code Producer Fixture");
    ASSERT_NE(producer_call, result.executed_analyzers.end());
    const auto reentered_early_thunks = std::find(producer_call + 1, result.executed_analyzers.end(),
                                                  "Create Thunks Early");
    EXPECT_NE(reentered_early_thunks, result.executed_analyzers.end());
}

/// Verifies a flow override makes a pre-existing jump thunk-call visible to the priority-202 pass.
TEST(SubroutineReferencesSchedulingTest, EarlyThunkPassReentersAfterLaterFlowOverride) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().function_start_search = false;
    context.options().subroutine_references = true;
    context.options().create_thunks_early = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address late_source = region->start + 0x180U;
    const Address thunk_entry = late_source + 0x20U;
    const Address thunk_destination = late_source + 0x30U;
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        thunk_entry, sleigh_runtime::FlowKind::branch, thunk_destination, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        thunk_destination, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        late_source, sleigh_runtime::FlowKind::branch, thunk_entry, false, true)));
    ASSERT_FALSE(context.function_at(thunk_entry));
    ASSERT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == late_source && reference.target == thunk_entry &&
               reference.kind == ReferenceKind::unconditional_jump;
    }));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateThunksEarlyAnalyzer>());
    auto producer = std::make_unique<LateFlowOverrideProducerAnalyzer>(late_source, thunk_entry);
    auto* producer_state = producer.get();
    manager.register_analyzer(std::move(producer));

    const AnalysisResult result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    EXPECT_TRUE(result.errors.empty());
    ASSERT_TRUE(producer_state->changed());
    const Function* thunk = context.function_at(thunk_entry);
    ASSERT_NE(thunk, nullptr)
        << "Ghidra reruns CreateThunkAnalyzer after a flow override exposes a jump target as a call target";
    EXPECT_TRUE(thunk->thunk);
    ASSERT_NE(thunk->thunk_target, std::nullopt);
    EXPECT_EQ(*thunk->thunk_target, thunk_destination);
}

/// Verifies Ghidra's two independent execute-memory policies: entry seeds obey EntryPointAnalyzer's flag, while
/// direct flow can still decode and promote an initialized non-executable target unless the program Disassembler
/// restriction is enabled.
TEST(SubroutineReferencesIntegrationTest, FollowsDirectCallIntoInitializedNonExecutableMemoryByDefault) {
    auto context = load_shared_fixture("body_ranges");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) { return symbol.name == name; });
    };
    const auto caller_export = find_export("body_nonexec_caller");
    ASSERT_NE(caller_export, context.image().exported_symbols().end());
    const Address caller = caller_export->address_va;
    const auto caller_instruction = context.decode(caller);
    ASSERT_TRUE(caller_instruction.has_value()) << caller_instruction.error().message;
    ASSERT_TRUE(caller_instruction->flow.target.has_value());
    ASSERT_EQ(caller_instruction->flow.target->space, "ram");
    const Address callee = caller_instruction->flow.target->offset;
    ASSERT_FALSE(context.image().is_executable(callee));
    EXPECT_TRUE(context.can_disassemble_entry_seed(caller));
    EXPECT_FALSE(context.can_disassemble_entry_seed(callee));
    EXPECT_TRUE(context.can_disassemble(callee))
        << "the default Ghidra Disassembler accepts initialized non-executable memory";

    context.options().seed_provider_functions = false;
    context.options().function_start_search = false;
    context.options().restrict_disassembly_to_execute_memory = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    const std::array<Address, 1> seeds{caller};
    const auto result = manager.analyze(seeds);

    ASSERT_TRUE(result.completed);
    ASSERT_TRUE(context.instructions().contains(callee));
    const auto function = context.function_at(callee);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->body_ranges, (std::vector<AddressRange>{{callee, callee}}));

    // The program-level restriction is distinct from EntryPointAnalyzer's seed option and must stop the same edge.
    auto restricted_context = load_shared_fixture("body_ranges");
    restricted_context.options().seed_provider_functions = false;
    restricted_context.options().function_start_search = false;
    restricted_context.options().restrict_disassembly_to_execute_memory = true;
    AutoAnalysisManager restricted_manager(restricted_context);
    restricted_manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    restricted_manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    const std::array<Address, 1> restricted_seeds{caller};
    const auto restricted_result = restricted_manager.analyze(restricted_seeds);

    ASSERT_TRUE(restricted_result.completed);
    EXPECT_FALSE(restricted_context.instructions().contains(callee));
    EXPECT_EQ(restricted_context.function_at(callee), nullptr);
}

/// Verifies computed calls with concrete destinations, conditional calls, and
/// unresolved indirect calls independently of x64's lack of a conditional-call
/// opcode. The construction maps directly to FunctionAnalyzer's `isCall()`
/// branch and to FollowFlow's call exclusion list.
TEST(SubroutineReferencesIntegrationTest, HandlesComputedConditionalAndUnresolvedCalls) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().subroutine_references = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address base = region->start + 0x100U;
    const Address computed_target = base + 0x10U;
    const Address conditional_target = base + 0x20U;
    const Address unresolved_call = base + 0x30U;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(base, sleigh_runtime::FlowKind::indirect_call, computed_target, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(computed_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(base + 1U, sleigh_runtime::FlowKind::conditional_call, conditional_target, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(conditional_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(unresolved_call, sleigh_runtime::FlowKind::indirect_call, std::nullopt, true, false)));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_TRUE(context.function_at(computed_target));
    ASSERT_TRUE(context.function_at(conditional_target));
    EXPECT_FALSE(context.function_at(unresolved_call));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == base && reference.target == computed_target &&
               reference.kind == ReferenceKind::computed_call;
    }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == base + 1U && reference.target == conditional_target &&
               reference.kind == ReferenceKind::conditional_call;
    }));
}

/// Verifies a late `CALL_RETURN` flow override makes an existing jump reference eligible for FunctionAnalyzer.
/// @remarks Ghidra's `Instruction.setFlowOverride(CALL_RETURN)` exposes the jump through `getFlowType().isCall()`;
///          the native instruction retains its decode-time branch kind, so the analyzer must use the override event.
TEST(SubroutineReferencesIntegrationTest, CreatesFunctionForCallReturnOverriddenJump) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "subroutine_references" / "tests" / "data" /
                      "call_return_override.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().subroutine_references = true;

    constexpr Address source = 0x140001000ULL;
    constexpr Address target = 0x140001010ULL;
    ASSERT_GT(context.disassemble_flow(source), 0U);
    ASSERT_TRUE(context.instructions().contains(source));
    ASSERT_TRUE(context.instructions().contains(target));
    ASSERT_FALSE(context.function_at(target));
    ASSERT_EQ(context.instructions().at(source).instruction.flow.kind, sleigh_runtime::FlowKind::branch);

    recode::analyzer::SubroutineReferencesAnalyzer analyzer;
    const auto descriptor = analyzer.descriptor();
    EXPECT_TRUE(descriptor.triggers.contains(EventKind::flow_changed));

    // This is the late mutation emitted by Shared Return Calls/Call-Fixup after the first code-added pass.
    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::call_return, target));
    const auto edge = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& ref) {
        return ref.source == source && ref.target == target;
    });
    ASSERT_NE(edge, context.references().end());
    EXPECT_EQ(edge->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(edge->flow_override, FlowOverride::call_return);
    ASSERT_EQ(context.instructions().at(source).instruction.flow.kind, sleigh_runtime::FlowKind::branch);

    const recode::analyzer::AnalysisEvent flow_changed{EventKind::flow_changed, {source}, 1U, false};
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, std::span<const recode::analyzer::AnalysisEvent>{&flow_changed, 1U}, cancellation);
    EXPECT_NE(context.function_at(target), nullptr);
}

/// Verifies FunctionAnalyzer.fallthroughCall() rejects a call destination that
/// equals the instruction's actual fall-through, including the no-zero-target
/// edge that the previous native value_or(0) implementation mishandled.
TEST(SubroutineReferencesIntegrationTest, IgnoresCallToActualFallthroughOnly) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address call = region->start + 0x180U;
    const Address fallthrough = call + 1U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(call, sleigh_runtime::FlowKind::call, fallthrough, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(fallthrough, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

    using CandidateDecision = std::tuple<Address, std::string, std::string, std::string>;
    std::vector<CandidateDecision> decisions;
    context.set_function_candidate_decision_handler(
        [&](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address>) { decisions.emplace_back(entry, producer, outcome, reason); });

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);
    EXPECT_FALSE(context.function_at(fallthrough));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == call && reference.target == fallthrough &&
               reference.kind == ReferenceKind::unconditional_call;
    }));
    EXPECT_TRUE(std::any_of(decisions.begin(), decisions.end(), [&](const CandidateDecision& decision) {
        return std::get<0>(decision) == fallthrough && std::get<1>(decision) == "Subroutine References" &&
               std::get<2>(decision) == "rejected" && std::get<3>(decision) == "call_target_is_call_fallthrough";
    }));
    EXPECT_FALSE(std::any_of(decisions.begin(), decisions.end(), [&](const CandidateDecision& decision) {
        return std::get<0>(decision) == fallthrough &&
               std::get<3>(decision) == "call_instruction_reference_kind_is_not_call";
    })) << "Implicit instruction fallthrough is not a FunctionAnalyzer flow-reference candidate.";
}

/// Verifies CALL_RETURN preserves the Ghidra fallthrough semantics of an overridden unconditional jump.
/// @remarks Ghidra reports CALL_TERMINATOR with no fallthrough for a converted JMP; the native model must not invent
///          a fallthrough at the instruction end, even when the jump target equals that address.
TEST(SubroutineReferencesIntegrationTest, OverriddenJumpDoesNotInventCallFallthrough) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address source = region->start + 0x180U;
    const Address target = source + 1U;
    const Address empty_source = source + 0x40U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(source, sleigh_runtime::FlowKind::branch, target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(empty_source, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

    const auto jump = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& ref) {
        return ref.source == source && ref.target == target && ref.kind == ReferenceKind::unconditional_jump;
    });
    ASSERT_NE(jump, context.references().end());
    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::call_return, target));
    const auto call = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& ref) {
        return ref.source == source && ref.target == target && ref.kind == ReferenceKind::unconditional_call;
    });
    ASSERT_NE(call, context.references().end());
    EXPECT_EQ(call->flow_override, FlowOverride::call_return);
    EXPECT_EQ(call->fallthrough, std::nullopt);

    using CandidateDecision = std::tuple<Address, std::string, std::string, std::string>;
    std::vector<CandidateDecision> decisions;
    std::vector<std::pair<Address, FunctionCandidateDecisionFacts>> decision_facts;
    context.set_function_candidate_decision_handler(
        [&](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address>) { decisions.emplace_back(entry, producer, outcome, reason); });
    static_cast<void>(context.exchange_function_candidate_decision_facts_handler(
        [&](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address> conflicting_owner, const FunctionCandidateDecisionFacts& facts) {
            static_cast<void>(producer);
            static_cast<void>(outcome);
            static_cast<void>(reason);
            static_cast<void>(conflicting_owner);
            decision_facts.emplace_back(entry, facts);
        }));
    SubroutineReferencesAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent flow_changed{EventKind::flow_changed, {source, empty_source}, 1U, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&flow_changed, 1U}, cancellation);

    EXPECT_TRUE(std::any_of(decisions.begin(), decisions.end(), [&](const CandidateDecision& decision) {
        return std::get<0>(decision) == target && std::get<1>(decision) == "Subroutine References" &&
               std::get<2>(decision) == "observed" &&
               std::get<3>(decision) == "direct_call_reference_targets_entry";
    }));
    EXPECT_FALSE(std::any_of(decisions.begin(), decisions.end(), [&](const CandidateDecision& decision) {
        return std::get<0>(decision) == target && std::get<3>(decision) == "call_target_is_call_fallthrough";
    }));
    EXPECT_TRUE(std::any_of(decision_facts.begin(), decision_facts.end(), [&](const auto& decision) {
        const auto source_fact = decision.second.find("source_address");
        const auto type_fact = decision.second.find("reference_type");
        return decision.first == target && source_fact != decision.second.end() &&
               source_fact->second == std::format("{:x}", source) && type_fact != decision.second.end() &&
               type_fact->second == "UNCONDITIONAL_CALL";
    })) << "Differential decision rows should preserve Ghidra's call-source and reference-type facts.";
    EXPECT_FALSE(std::any_of(decision_facts.begin(), decision_facts.end(), [&](const auto& decision) {
        const auto instruction_fact = decision.second.find("instruction_available");
        const auto reference_count_fact = decision.second.find("outgoing_reference_count");
        return decision.first == empty_source && instruction_fact != decision.second.end() &&
               instruction_fact->second == "true" && reference_count_fact != decision.second.end() &&
               reference_count_fact->second == "0";
    })) << "FunctionAnalyzer iterates reference sources; an empty source is not a candidate decision.";
}

/// Verifies CreateFunctionCmd's thunk handoff: a newly discovered entry whose
/// first flow is a resolved unconditional jump creates its referenced function,
/// marks the entry as a thunk, and keeps the thunk body limited to its own
/// instruction instead of absorbing the destination body.
TEST(SubroutineReferencesIntegrationTest, CreatesSimpleThunkAndReferencedFunction) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().create_only_thunks = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address caller = region->start + 0x100U;
    const Address thunk = caller + 0x10U;
    const Address target = caller + 0x20U;
    ASSERT_TRUE(
        context.define_instruction(synthetic_instruction(caller, sleigh_runtime::FlowKind::call, thunk, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(thunk, sleigh_runtime::FlowKind::branch, target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    const auto thunk_function = context.function_at(thunk);
    ASSERT_NE(thunk_function, nullptr);
    ASSERT_NE(thunk_function->thunk_target, std::nullopt);
    EXPECT_EQ(*thunk_function->thunk_target, target);
    EXPECT_TRUE(thunk_function->thunk);
    EXPECT_EQ(thunk_function->body_ranges, (std::vector<AddressRange>{{thunk, thunk}}));
    EXPECT_TRUE(context.function_at(target));
    EXPECT_FALSE(context.function_at(target)->thunk);
}

/// Verifies the default-on Ghidra early-thunk callback filters call targets before the ordinary Subroutine References
/// pass: a recognized jump wrapper is created with its destination, while an ordinary direct-call destination is left
/// for the later callback.
TEST(SubroutineReferencesIntegrationTest, EarlyThunkPassCreatesOnlyRecognizedThunkTargets) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().subroutine_references = true;
    context.options().create_thunks_early = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address call_to_thunk = region->start + 0x100U;
    const Address thunk = call_to_thunk + 0x10U;
    const Address thunk_destination = call_to_thunk + 0x20U;
    const Address call_to_ordinary = call_to_thunk + 0x40U;
    const Address ordinary_destination = call_to_thunk + 0x50U;
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        call_to_thunk, sleigh_runtime::FlowKind::call, thunk, true, false)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        call_to_ordinary, sleigh_runtime::FlowKind::call, ordinary_destination, true, false)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        thunk, sleigh_runtime::FlowKind::branch, thunk_destination, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        thunk_destination, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        ordinary_destination, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

    AutoAnalysisManager manager(context);
    auto early_thunks = std::make_unique<CreateThunksEarlyAnalyzer>();
    EXPECT_EQ(early_thunks->descriptor().priority, 202);
    manager.register_analyzer(std::move(early_thunks));
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    const auto thunk_function = context.function_at(thunk);
    ASSERT_NE(thunk_function, nullptr);
    EXPECT_TRUE(thunk_function->thunk);
    ASSERT_NE(thunk_function->thunk_target, std::nullopt);
    EXPECT_EQ(*thunk_function->thunk_target, thunk_destination);
    EXPECT_TRUE(context.function_at(thunk_destination));
    EXPECT_FALSE(context.function_at(ordinary_destination));
}

/// Verifies priority-202 call references are visited in Ghidra AddressSet order even if native mutation batches arrive
/// in a different discovery order.
TEST(SubroutineReferencesIntegrationTest, EarlyThunkPassVisitsCallSourcesInAddressOrder) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().subroutine_references = true;
    context.options().create_thunks_early = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address earlier_source = region->start + 0x100U;
    const Address later_source = region->start + 0x120U;
    const Address earlier_target = region->start + 0x300U;
    const Address later_target = region->start + 0x320U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(earlier_source, sleigh_runtime::FlowKind::call, earlier_target, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(later_source, sleigh_runtime::FlowKind::call, later_target, true, false)));
    ASSERT_TRUE(context.add_reference(Reference{earlier_source, earlier_target, ReferenceKind::unconditional_call,
                                                std::nullopt, earlier_source + 1U, FlowOverride::none, false}));
    ASSERT_TRUE(context.add_reference(Reference{later_source, later_target, ReferenceKind::unconditional_call,
                                                std::nullopt, later_source + 1U, FlowOverride::none, false}));

    std::vector<Address> observed_targets;
    context.set_function_candidate_decision_handler(
        [&](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address>) {
            if (producer == "Subroutine References" && outcome == "observed" &&
                reason == "direct_call_reference_targets_entry") {
                observed_targets.push_back(entry);
            }
        });

    CreateThunksEarlyAnalyzer analyzer;
    const AnalysisEvent reversed_code_batch{EventKind::code_added, {later_source, earlier_source}, 1U, false};
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{&reversed_code_batch, 1U}, cancellation);

    EXPECT_EQ(observed_targets, (std::vector<Address>{earlier_target, later_target}));
}

/// Verifies existing function entries are removed before Ghidra's later thunk-only target filter runs.
TEST(SubroutineReferencesIntegrationTest, EarlyThunkPassFiltersExistingFunctionsBeforeNonThunkTargets) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().subroutine_references = true;
    context.options().create_thunks_early = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address first_source = region->start + 0x100U;
    const Address second_source = region->start + 0x120U;
    const Address missing_non_thunk = region->start + 0x300U;
    const Address existing_non_thunk = region->start + 0x320U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(first_source, sleigh_runtime::FlowKind::call, missing_non_thunk, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(second_source, sleigh_runtime::FlowKind::call, existing_non_thunk, true, false)));
    ASSERT_TRUE(context.add_reference(Reference{first_source, missing_non_thunk, ReferenceKind::unconditional_call,
                                                std::nullopt, first_source + 1U, FlowOverride::none, false}));
    ASSERT_TRUE(context.add_reference(Reference{second_source, existing_non_thunk, ReferenceKind::unconditional_call,
                                                std::nullopt, second_source + 1U, FlowOverride::none, false}));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(missing_non_thunk, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(existing_non_thunk, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(existing_non_thunk));

    std::vector<std::pair<Address, std::string>> filter_decisions;
    context.set_function_candidate_decision_handler(
        [&](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address>) {
            if (producer == "Subroutine References" && outcome == "rejected" &&
                (reason == "exact_function_entry_already_exists" ||
                 reason == "create_only_thunks_rejected_non_thunk_target")) {
                filter_decisions.emplace_back(entry, reason);
            }
        });

    CreateThunksEarlyAnalyzer analyzer;
    const std::array sources{first_source, second_source};
    const std::vector<Address> event_sources(sources.begin(), sources.end());
    const AnalysisEvent code_batch{EventKind::code_added, event_sources, 1U, false};
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{&code_batch, 1U}, cancellation);

    EXPECT_EQ(filter_decisions,
              (std::vector<std::pair<Address, std::string>>{
                  {existing_non_thunk, "exact_function_entry_already_exists"},
                  {missing_non_thunk, "create_only_thunks_rejected_non_thunk_target"}}));
}

/// Verifies FunctionAnalyzer reports existing function targets before submitting the remaining new target set.
TEST(SubroutineReferencesIntegrationTest, SubroutineReferencesFiltersExistingFunctionsBeforeSchedulingNewTargets) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().subroutine_references = true;
    context.options().create_only_thunks = false;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address first_source = region->start + 0x100U;
    const Address second_source = region->start + 0x120U;
    const Address missing_target = region->start + 0x300U;
    const Address existing_target = region->start + 0x320U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(first_source, sleigh_runtime::FlowKind::call, missing_target, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(second_source, sleigh_runtime::FlowKind::call, existing_target, true, false)));
    ASSERT_TRUE(context.add_reference(Reference{first_source, missing_target, ReferenceKind::unconditional_call,
                                                std::nullopt, first_source + 1U, FlowOverride::none, false}));
    ASSERT_TRUE(context.add_reference(Reference{second_source, existing_target, ReferenceKind::unconditional_call,
                                                std::nullopt, second_source + 1U, FlowOverride::none, false}));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(missing_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(existing_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(existing_target));

    std::vector<std::pair<Address, std::string>> filter_decisions;
    context.set_function_candidate_decision_handler(
        [&](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address>) {
            if (producer == "Subroutine References" &&
                ((outcome == "rejected" && reason == "exact_function_entry_already_exists") ||
                 (outcome == "scheduled" && reason == "subroutine_call_target_queued_for_function_creation"))) {
                filter_decisions.emplace_back(entry, reason);
            }
        });

    SubroutineReferencesAnalyzer analyzer;
    const AnalysisEvent code_batch{EventKind::code_added, {first_source, second_source}, 1U, false};
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{&code_batch, 1U}, cancellation);

    EXPECT_EQ(filter_decisions,
              (std::vector<std::pair<Address, std::string>>{
                  {existing_target, "exact_function_entry_already_exists"},
                  {missing_target, "subroutine_call_target_queued_for_function_creation"}}));
}

/// Verifies FunctionAnalyzer's exact-function filtering happens before the early thunk-only check. Ghidra's
/// CreateThunkAnalyzer first removes existing non-placeholder function entries, so a one-instruction, multi-byte
/// thunk body must not be reclassified as a one-byte importer placeholder or repaired a second time.
TEST(SubroutineReferencesIntegrationTest, EarlyThunkPassSkipsExistingMultiByteThunkBeforeThunkFilter) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().subroutine_references = true;
    context.options().create_thunks_early = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address caller = region->start + 0x280U;
    const Address thunk = caller + 0x10U;
    const Address target = caller + 0x20U;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(caller, sleigh_runtime::FlowKind::call, thunk, true, false)));
    ASSERT_TRUE(context.add_reference(Reference{caller, thunk, ReferenceKind::unconditional_call, std::nullopt,
                                                caller + 1U, FlowOverride::none, false}));
    auto thunk_instruction = synthetic_instruction(thunk, sleigh_runtime::FlowKind::branch, target, false, true);
    thunk_instruction.length = 5U;
    ASSERT_TRUE(context.define_instruction(std::move(thunk_instruction)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(thunk, {}, "existing-thunk-fixture"));

    const Function* existing_thunk = context.function_at(thunk);
    ASSERT_NE(existing_thunk, nullptr);
    ASSERT_EQ(existing_thunk->body_ranges.size(), 1U);
    ASSERT_EQ(existing_thunk->body_ranges.front().start, thunk);
    ASSERT_EQ(existing_thunk->body_ranges.front().end, thunk + 4U);
    const auto original_body = existing_thunk->body_ranges;
    const std::size_t original_function_count = context.functions().size();

    using CandidateDecision = std::tuple<Address, std::string, std::string, std::string>;
    std::vector<CandidateDecision> decisions;
    context.set_function_candidate_decision_handler(
        [&](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address>) {
            decisions.emplace_back(entry, producer, outcome, reason);
        });
    CreateThunksEarlyAnalyzer analyzer;
    AnalysisEvent event{EventKind::code_added, {caller}, 1U, false};
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{&event, 1U}, cancellation);

    EXPECT_EQ(context.functions().size(), original_function_count);
    ASSERT_NE(context.function_at(thunk), nullptr);
    EXPECT_EQ(context.function_at(thunk)->body_ranges, original_body);
    EXPECT_NE(std::ranges::find(decisions,
                                CandidateDecision{thunk, "Subroutine References", "observed",
                                                  "direct_call_reference_targets_entry"}),
              decisions.end());
    EXPECT_NE(std::ranges::find(decisions,
                                CandidateDecision{thunk, "Subroutine References", "rejected",
                                                  "exact_function_entry_already_exists"}),
              decisions.end());
    EXPECT_EQ(std::ranges::count_if(decisions, [thunk](const CandidateDecision& decision) {
                  return std::get<0>(decision) == thunk &&
                         (std::get<3>(decision) == "thunk_target_resolved" ||
                          std::get<3>(decision) == "existing_placeholder_function_body_needs_repair");
              }),
              0);
}

/// Verifies Ghidra's Address.NO_ADDRESS path still admits a side-effect-free register-indirect tail jump in the
/// priority-202 thunk-only pass. The created function remains ordinary because the destination cannot be resolved.
TEST(SubroutineReferencesIntegrationTest, EarlyThunkPassCreatesUnknownRegisterIndirectTargetAsOrdinaryFunction) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().subroutine_references = true;
    context.options().create_thunks_early = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address caller = region->start + 0x180U;
    const Address wrapper = caller + 0x10U;
    const Address jump = wrapper + 7U;
    const Address rax_offset = 0x10U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(caller, sleigh_runtime::FlowKind::call, wrapper, true, false)));
    const auto* caller_reference_indices = context.reference_indices_from(caller);
    const bool already_has_call_reference = caller_reference_indices != nullptr &&
        std::ranges::any_of(*caller_reference_indices, [&](std::size_t index) {
            if (index >= context.references().size()) {
                return false;
            }
            const Reference& reference = context.references()[index];
            return reference.target == wrapper && reference.kind == ReferenceKind::unconditional_call;
        });
    if (!already_has_call_reference) {
        ASSERT_TRUE(context.add_reference(Reference{caller, wrapper, ReferenceKind::unconditional_call, std::nullopt,
                                                    caller + 1U, FlowOverride::none, false}));
    }

    auto load = synthetic_instruction(wrapper, sleigh_runtime::FlowKind::none, std::nullopt, true, false);
    load.length = 7U;
    load.pcode = {
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::load, sleigh_runtime::Varnode{"unique", 1U, 8U},
                                {sleigh_runtime::Varnode{"const", 0x140002000U, 8U}}},
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, sleigh_runtime::Varnode{"register", rax_offset, 8U},
                                {sleigh_runtime::Varnode{"unique", 1U, 8U}}},
    };
    ASSERT_TRUE(context.define_instruction(std::move(load)));

    auto indirect_jump = synthetic_instruction(jump, sleigh_runtime::FlowKind::indirect_branch, std::nullopt, false,
                                               true);
    indirect_jump.flow.target = sleigh_runtime::Varnode{"register", rax_offset, 8U};
    indirect_jump.pcode = {sleigh_runtime::PcodeOp{
        sleigh_runtime::PcodeOpcode::branch_ind, std::nullopt,
        {sleigh_runtime::Varnode{"register", rax_offset, 8U}}}};
    ASSERT_TRUE(context.define_instruction(std::move(indirect_jump)));

    EXPECT_TRUE(context.is_thunk_candidate(wrapper));
    EXPECT_FALSE(context.thunk_target(wrapper).has_value());

    using CandidateDecision = std::tuple<Address, std::string, std::string, std::string>;
    std::vector<CandidateDecision> decisions;
    context.set_function_candidate_decision_handler(
        [&](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address>) {
            decisions.emplace_back(entry, producer, outcome, reason);
        });
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateThunksEarlyAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    EXPECT_NE(std::ranges::find(decisions,
                                CandidateDecision{wrapper, "Subroutine References", "scheduled",
                                                  "thunk_target_resolved"}),
              decisions.end());
    EXPECT_NE(std::ranges::find(decisions,
                                CandidateDecision{wrapper, "Subroutine References", "scheduled",
                                                  "subroutine_call_target_queued_for_function_creation"}),
              decisions.end());

    const Function* function = context.function_at(wrapper);
    ASSERT_NE(function, nullptr);
    EXPECT_FALSE(function->thunk);
    EXPECT_FALSE(function->thunk_target.has_value());
    EXPECT_EQ(function->body_ranges, (std::vector<AddressRange>{{wrapper, jump}}));
}

/// Verifies the optional FunctionAnalyzer thunk-only filter accepts the same unresolved-indirect sentinel as Ghidra.
TEST(SubroutineReferencesIntegrationTest, ThunkOnlyFilterAcceptsUnknownRegisterIndirectTarget) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;
    context.options().subroutine_references = true;
    context.options().create_only_thunks = true;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address caller = region->start + 0x1C0U;
    const Address wrapper = caller + 0x10U;
    const Address jump = wrapper + 7U;
    constexpr Address rax_offset = 0x10U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(caller, sleigh_runtime::FlowKind::call, wrapper, true, false)));

    auto load = synthetic_instruction(wrapper, sleigh_runtime::FlowKind::none, std::nullopt, true, false);
    load.length = 7U;
    load.pcode = {
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::load, sleigh_runtime::Varnode{"unique", 2U, 8U},
                                {sleigh_runtime::Varnode{"const", 0x140002000U, 8U}}},
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, sleigh_runtime::Varnode{"register", rax_offset, 8U},
                                {sleigh_runtime::Varnode{"unique", 2U, 8U}}},
    };
    ASSERT_TRUE(context.define_instruction(std::move(load)));

    auto indirect_jump = synthetic_instruction(jump, sleigh_runtime::FlowKind::indirect_branch, std::nullopt, false,
                                               true);
    indirect_jump.flow.target = sleigh_runtime::Varnode{"register", rax_offset, 8U};
    indirect_jump.pcode = {sleigh_runtime::PcodeOp{
        sleigh_runtime::PcodeOpcode::branch_ind, std::nullopt,
        {sleigh_runtime::Varnode{"register", rax_offset, 8U}}}};
    ASSERT_TRUE(context.define_instruction(std::move(indirect_jump)));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    const Function* function = context.function_at(wrapper);
    ASSERT_NE(function, nullptr);
    EXPECT_FALSE(function->thunk);
    EXPECT_FALSE(function->thunk_target.has_value());
}

/// Verifies Ghidra's early thunk fallback when a local jump destination has
/// not been disassembled yet. CreateThunkFunctionCmd cannot recursively create
/// an undecoded destination, so the wrapper remains an ordinary function even
/// after a later call discovers the target.
TEST(SubroutineReferencesIntegrationTest, KeepsUndecodedThunkTargetAsOrdinaryWrapper) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address caller = region->start + 0x100U;
    const Address wrapper = caller + 0x10U;
    const Address target = caller + 0x30U;
    const Address later_caller = caller + 0x50U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(caller, sleigh_runtime::FlowKind::call, wrapper, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(wrapper, sleigh_runtime::FlowKind::branch, target, false, true)));
    ASSERT_FALSE(context.instructions().contains(target));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    const auto initial_wrapper = context.function_at(wrapper);
    ASSERT_NE(initial_wrapper, nullptr);
    EXPECT_FALSE(initial_wrapper->thunk);
    EXPECT_EQ(initial_wrapper->body_ranges, (std::vector<AddressRange>{{wrapper, wrapper}}));
    EXPECT_FALSE(context.function_at(target));
    EXPECT_FALSE(context.instructions().contains(target));

    // A later decoded call can create the destination, but Ghidra does not revisit this already-materialized wrapper
    // as a thunk candidate; only the new target function should appear after the second analysis pass.
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(later_caller, sleigh_runtime::FlowKind::call, target, true, false)));
    ASSERT_TRUE(manager.re_analyze_all().completed);

    ASSERT_NE(context.function_at(target), nullptr);
    ASSERT_NE(context.function_at(wrapper), nullptr);
    EXPECT_FALSE(context.function_at(wrapper)->thunk);
}

/// Verifies FollowFlow does not turn undefined bytes between two reachable
/// instructions into a body range. This distinguishes real decoded Listing
/// code units from the materialized-code-unit expansion used for the PE oracle.
TEST(SubroutineReferencesIntegrationTest, PreservesUndefinedGapsBetweenFlowClusters) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    context.options().disassemble_entry_points = false;

    const auto region = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                     [](const pe::MemoryRegion& item) { return item.executable; });
    ASSERT_NE(region, context.image().memory_regions().end());
    const Address entry = region->start + 0x100U;
    const Address branch = entry + 1U;
    const Address target = entry + 0x20U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(entry, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(branch, sleigh_runtime::FlowKind::conditional_branch, target, false, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    // The raw fixture byte at this synthetic target is intentionally not used
    // as a decoder oracle.  Supplying the already-materialized jump reference
    // models Listing/ReferenceManager state exactly as FollowFlow consumes it.
    static_cast<void>(context.add_reference(Reference{branch, target, ReferenceKind::conditional_jump, std::nullopt,
                                                      std::nullopt, FlowOverride::none, false}));

    ASSERT_TRUE(context.create_function(entry));
    ASSERT_TRUE(context.function_at(entry));
    EXPECT_EQ(context.function_at(entry)->body_ranges, (std::vector<AddressRange>{{entry, branch}, {target, target}}));
}

} // namespace
} // namespace recode::analyzer::tests
