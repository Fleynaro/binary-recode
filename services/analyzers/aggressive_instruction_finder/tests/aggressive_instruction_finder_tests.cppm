module;

#include <gtest/gtest.h>

export module aggressive_instruction_finder_tests;

import analyzer_aggressive_instruction_finder;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Seeds the twenty-four repeated function starts while leaving the candidate bytes undefined.
void seed_repeated_functions(AnalysisContext& context) {
    for (std::uint64_t index = 0; index < 24U; ++index) {
        const Address entry = 0x140001000ULL + index * 0x20U;
        static_cast<void>(context.disassemble_flow(entry));
        ASSERT_TRUE(context.create_function(entry));
    }
}

/// Resolves one fixture export by its exact name so tests do not depend on linker-selected code addresses.
/// @param context PE-backed fixture state that owns the parsed export directory.
/// @param name Exact export spelling declared by the MASM fixture.
/// @return The preferred virtual address of the named export, or no value when the fixture omitted it.
[[nodiscard]] std::optional<Address> exported_address(const AnalysisContext& context, std::string_view name) {
    const auto& exports = context.image().exported_symbols();
    const auto found = std::ranges::find_if(exports, [&](const auto& symbol) {
        return symbol.name && *symbol.name == name && !symbol.forwarded;
    });
    return found == exports.end() ? std::nullopt : std::optional<Address>{found->address_va};
}

/// Captures the ordered Listing bytes so serial and worker-decoded scans can be compared without pointer identity.
/// @param context Completed fixture analysis whose instruction records form the observable AIF output.
/// @return Address-ordered instruction starts and exact bytes, suitable for deterministic differential assertions.
[[nodiscard]] std::vector<std::pair<Address, std::vector<std::uint8_t>>>
instruction_listing_snapshot(const AnalysisContext& context) {
    std::vector<std::pair<Address, std::vector<std::uint8_t>>> snapshot;
    snapshot.reserve(context.instructions().size());
    for (const auto& [address, record] : context.instructions()) {
        snapshot.emplace_back(address, record.instruction.bytes);
    }
    return snapshot;
}

/// Verifies the repeated-start hash rediscovers the undefined candidate and emits only its bookmark.
/// The candidate repeats one decoded load identity non-consecutively, and its mapped CALL target contains a NOP run.
/// Ghidra follows the candidate's fallthrough after CALL rather than including the callee body in the candidate proof.
TEST(AggressiveInstructionFinderIntegrationTest, FindsUndefinedRepeatedStartCandidate) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);
    const auto second_candidate = exported_address(context, "aggressive_second_candidate");
    ASSERT_TRUE(second_candidate);
    // This baseline case isolates the first candidate; the dedicated batch case leaves both entries undefined.
    ASSERT_GT(context.disassemble_flow(*second_candidate), 0U);
    const auto function_count_before = context.functions().size();

    // The five separated loads share a native decoded identity but do not form consecutive repeated-byte instructions.
    const std::array<Address, 5> repeated_load_addresses{
        0x1400013EDULL, 0x1400013F8ULL, 0x140001403ULL, 0x14000140EULL, 0x140001419ULL};
    std::optional<std::string> repeated_load_identity;
    std::array<std::vector<std::uint8_t>, repeated_load_addresses.size()> repeated_load_encodings;
    for (std::size_t index = 0; index < repeated_load_addresses.size(); ++index) {
        const auto decoded = context.decode(repeated_load_addresses[index]);
        ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
        const auto identity = std::format("{}:{}:{}", decoded->mnemonic, decoded->assembly, decoded->length);
        if (repeated_load_identity) {
            EXPECT_EQ(identity, *repeated_load_identity);
        } else {
            repeated_load_identity = identity;
        }
        repeated_load_encodings[index] = decoded->bytes;
        for (std::size_t prior = 0; prior < index; ++prior) {
            EXPECT_NE(repeated_load_encodings[index], repeated_load_encodings[prior]);
        }
    }

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(context.functions().size(), function_count_before);
    EXPECT_TRUE(context.instructions().contains(0x1400013D0ULL));
    // Match Ghidra's observed Listing rows so a passing bookmark check cannot hide a disassembly difference.
    const std::array<std::tuple<Address, std::string_view, std::vector<std::uint8_t>>, 18> expected_instructions{{
        {0x1400013D0ULL, "MOV", {0x8B, 0x05, 0x2A, 0x1C, 0x00, 0x00}},
        {0x1400013D6ULL, "MOV", {0x89, 0x05, 0x24, 0x1C, 0x00, 0x00}},
        {0x1400013DCULL, "MOV", {0x8B, 0x05, 0x1E, 0x1C, 0x00, 0x00}},
        {0x1400013E2ULL, "MOV", {0x89, 0x05, 0x18, 0x1C, 0x00, 0x00}},
        {0x1400013E8ULL, "MOV", {0xB9, 0x01, 0x00, 0x00, 0x00}},
        {0x1400013EDULL, "MOV", {0x8B, 0x05, 0x0D, 0x1C, 0x00, 0x00}},
        {0x1400013F3ULL, "MOV", {0xB9, 0x02, 0x00, 0x00, 0x00}},
        {0x1400013F8ULL, "MOV", {0x8B, 0x05, 0x02, 0x1C, 0x00, 0x00}},
        {0x1400013FEULL, "MOV", {0xB9, 0x03, 0x00, 0x00, 0x00}},
        {0x140001403ULL, "MOV", {0x8B, 0x05, 0xF7, 0x1B, 0x00, 0x00}},
        {0x140001409ULL, "MOV", {0xB9, 0x04, 0x00, 0x00, 0x00}},
        {0x14000140EULL, "MOV", {0x8B, 0x05, 0xEC, 0x1B, 0x00, 0x00}},
        {0x140001414ULL, "MOV", {0xB9, 0x05, 0x00, 0x00, 0x00}},
        {0x140001419ULL, "MOV", {0x8B, 0x05, 0xE1, 0x1B, 0x00, 0x00}},
        {0x14000141FULL, "SUB", {0x48, 0x83, 0xEC, 0x28}},
        {0x140001423ULL, "CALL", {0xE8, 0x56, 0x00, 0x00, 0x00}},
        {0x140001428ULL, "ADD", {0x48, 0x83, 0xC4, 0x28}},
        {0x14000142CULL, "RET", {0xC3}},
    }};
    for (const auto& [address, mnemonic, bytes] : expected_instructions) {
        const auto instruction = context.instructions().find(address);
        ASSERT_NE(instruction, context.instructions().end()) << std::format("missing instruction at 0x{:X}", address);
        EXPECT_EQ(instruction->second.instruction.mnemonic, mnemonic) << std::format("address 0x{:X}", address);
        EXPECT_EQ(instruction->second.instruction.bytes, bytes) << std::format("address 0x{:X}", address);
    }
    const auto call = context.decode(0x140001423ULL);
    ASSERT_TRUE(call);
    ASSERT_EQ(call->flow.kind, sleigh_runtime::FlowKind::call);
    ASSERT_TRUE(call->flow.target);
    EXPECT_EQ(call->flow.target->offset, 0x14000147EULL);
    for (std::uint64_t nop_index = 0; nop_index < 8U; ++nop_index) {
        const auto nop = context.decode(0x14000147EULL + nop_index);
        ASSERT_TRUE(nop);
        EXPECT_EQ(nop->bytes, (std::vector<std::uint8_t>{0x90U}));
    }
    EXPECT_FALSE(context.instructions().contains(0x14000142DULL));
    ASSERT_EQ(
        std::count_if(context.bookmarks().begin(), context.bookmarks().end(),
                      [](const Bookmark& bookmark) { return bookmark.category == "Aggressive Instruction Finder"; }),
        1U);
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.address == 0x1400013D0ULL && bookmark.comment == "Found code";
    }));
}

/// Verifies one AIF callback can materialize multiple ordered candidates before yielding to downstream analyzers.
/// The independent fixture entries share only the repeated signature; Ghidra must bookmark both when both are undefined.
/// The exact bookmark set also ensures newly decoded bytes inside the first candidate are skipped as the scan advances.
TEST(AggressiveInstructionFinderIntegrationTest, BatchesMultipleCandidatesBeforeYielding) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);
    const auto first_candidate = exported_address(context, "aggressive_candidate");
    const auto second_candidate = exported_address(context, "aggressive_second_candidate");
    ASSERT_TRUE(first_candidate);
    ASSERT_TRUE(second_candidate);

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(context.instructions().contains(*first_candidate));
    EXPECT_TRUE(context.instructions().contains(*second_candidate));
    std::vector<Address> discovered_bookmarks;
    for (const auto& bookmark : context.bookmarks()) {
        if (bookmark.category == "Aggressive Instruction Finder") {
            discovered_bookmarks.push_back(bookmark.address);
        }
    }
    std::vector<Address> expected{*first_candidate, *second_candidate};
    EXPECT_EQ(discovered_bookmarks, expected);
}

/// Verifies parallel shape decoding preserves serial Listing bytes and candidate bookmarks on the same PE fixture.
/// Independent Sleigh runtimes perform only immutable byte decoding; proof and Listing changes stay on the caller.
TEST(AggressiveInstructionFinderIntegrationTest, ParallelShapeScanMatchesSerialFixtureResults) {
    auto serial_context = load_fixture("aggressive_instruction_finder");
    auto parallel_context = load_fixture("aggressive_instruction_finder");
    for (AnalysisContext* context : {&serial_context, &parallel_context}) {
        context->options().seed_provider_functions = false;
        context->options().aggressive_instruction_finder = true;
        context->options().create_analysis_bookmarks = true;
        seed_repeated_functions(*context);
    }

    std::vector<AnalyzerWorkProgressSnapshot> parallel_progress;
    parallel_context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& snapshot) {
        if (snapshot.analyzer == "Aggressive Instruction Finder") {
            parallel_progress.push_back(snapshot);
        }
    });
    CancellationToken serial_cancellation;
    CancellationToken parallel_cancellation;
    AggressiveInstructionFinderAnalyzer serial_analyzer{128U, 1U};
    AggressiveInstructionFinderAnalyzer parallel_analyzer{128U, 4U};
    serial_analyzer.analyze(serial_context, {}, serial_cancellation);
    parallel_analyzer.analyze(parallel_context, {}, parallel_cancellation);

    EXPECT_EQ(instruction_listing_snapshot(parallel_context), instruction_listing_snapshot(serial_context));
    std::vector<Address> serial_candidates;
    std::vector<Address> parallel_candidates;
    for (const auto& bookmark : serial_context.bookmarks()) {
        if (bookmark.category == "Aggressive Instruction Finder") {
            serial_candidates.push_back(bookmark.address);
        }
    }
    for (const auto& bookmark : parallel_context.bookmarks()) {
        if (bookmark.category == "Aggressive Instruction Finder") {
            parallel_candidates.push_back(bookmark.address);
        }
    }
    EXPECT_EQ(parallel_candidates, serial_candidates);
    ASSERT_FALSE(parallel_progress.empty());
    EXPECT_NE(parallel_progress.back().phase.find("parallel windows/addresses/workers"), std::string::npos);
    EXPECT_FALSE(parallel_progress.back().phase.contains("parallel windows/addresses/workers 0/"));
}

/// Verifies that jumping across an existing data interval preserves the first undefined AIF candidate after it.
/// The data span occupies a long executable gap so a range-skip optimization cannot silently hop over the candidate.
TEST(AggressiveInstructionFinderIntegrationTest, SkipsDefinedDataRangeAndFindsFollowingCandidate) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);
    const auto candidate = exported_address(context, "aggressive_candidate");
    ASSERT_TRUE(candidate);

    // The final seed is below 0x140001300, leaving this range free for a realistic data-owned scan gap.
    constexpr Address defined_gap_start = 0x140001300ULL;
    ASSERT_GT(*candidate, defined_gap_start);
    ASSERT_TRUE(context.add_data(DataObject{defined_gap_start,
                                            static_cast<std::uint32_t>(*candidate - defined_gap_start),
                                            "aif_defined_scan_gap"}));

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(context.instructions().contains(defined_gap_start));
    EXPECT_TRUE(context.instructions().contains(*candidate));
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.category == "Aggressive Instruction Finder" && bookmark.address == *candidate;
    }));
}

/// Verifies Ghidra's function-start hash retains fixed instruction bytes and ignores masked operand bits.
TEST(AggressiveInstructionFinderIntegrationTest, UsesMaskedInstructionBytesForStartSignatures) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    seed_repeated_functions(context);
    const auto& instruction = context.instructions().at(0x140001000ULL).instruction;
    ASSERT_FALSE(instruction.bytes.empty());

    const auto original_signature = AggressiveInstructionFinderAnalyzer::masked_instruction_bytes(instruction);
    auto fixed_bit_variant = instruction;
    std::size_t fixed_byte_index = 0U;
    std::uint8_t fixed_bit = 0x01U;
    if (instruction.instruction_mask.size() == instruction.bytes.size()) {
        const auto fixed = std::ranges::find_if(instruction.instruction_mask, [](std::uint8_t mask) {
            return mask != 0U;
        });
        ASSERT_NE(fixed, instruction.instruction_mask.end());
        fixed_byte_index = static_cast<std::size_t>(fixed - instruction.instruction_mask.begin());
        fixed_bit = static_cast<std::uint8_t>(*fixed & static_cast<std::uint8_t>(~(*fixed - 1U)));
    }
    fixed_bit_variant.bytes[fixed_byte_index] ^= fixed_bit;
    EXPECT_NE(original_signature, AggressiveInstructionFinderAnalyzer::masked_instruction_bytes(fixed_bit_variant));

    if (instruction.instruction_mask.size() == instruction.bytes.size()) {
        const auto ignored = std::ranges::find(instruction.instruction_mask, 0U);
        if (ignored != instruction.instruction_mask.end()) {
            auto ignored_bit_variant = instruction;
            const auto index = static_cast<std::size_t>(ignored - instruction.instruction_mask.begin());
            ignored_bit_variant.bytes[index] ^= 0x01U;
            EXPECT_EQ(original_signature,
                      AggressiveInstructionFinderAnalyzer::masked_instruction_bytes(ignored_bit_variant));
        }
    }
}

/// Verifies Ghidra rejects an otherwise repeated zero-filled start before pseudo-flow can approve its mapped call.
/// The four seed exports reproduce the candidate's zero-byte signature, making the source-level early guard observable.
TEST(AggressiveInstructionFinderIntegrationTest, RejectsAllZeroCandidateStart) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);

    std::size_t zero_seed_count = 0U;
    for (const auto& symbol : context.image().exported_symbols()) {
        if (!symbol.name || !symbol.name->starts_with("seed_zero_") || symbol.forwarded) {
            continue;
        }
        ASSERT_GT(context.disassemble_flow(symbol.address_va), 0U) << *symbol.name;
        ASSERT_TRUE(context.create_function(symbol.address_va)) << *symbol.name;
        ++zero_seed_count;
    }
    ASSERT_EQ(zero_seed_count, 4U);

    const auto candidate = exported_address(context, "aggressive_zero_candidate");
    ASSERT_TRUE(candidate);
    const auto positive_candidate = exported_address(context, "aggressive_candidate");
    ASSERT_TRUE(positive_candidate);
    // Keep the existing positive candidate defined so the zero-filled candidate is the only valid repeated-start gap.
    EXPECT_GT(context.disassemble_flow(*positive_candidate), 0U);
    const auto candidate_bytes = context.image().read_memory_window(*candidate, 8U);
    ASSERT_TRUE(candidate_bytes);
    ASSERT_EQ(candidate_bytes->size(), 8U);
    EXPECT_TRUE(std::ranges::all_of(*candidate_bytes, [](std::uint8_t byte) { return byte == 0U; }));

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    // Ghidra's PseudoDisassembler checks its first eight bytes before following otherwise valid flow.
    EXPECT_FALSE(context.instructions().contains(*candidate));
    EXPECT_FALSE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.category == "Aggressive Instruction Finder" && bookmark.address == *candidate;
    }));
}

/// Verifies a residual scan resumes only when its own disassembly emits the one-time follow-up event.
TEST(AggressiveInstructionFinderIntegrationTest, ResumesOnlyForItsScheduledCodeAddition) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);

    // Observe committed code additions because the manager-owned pending-event queue is intentionally private.
    std::vector<Address> scheduled_code_addresses;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.kind == EventKind::code_added) {
            scheduled_code_addresses.push_back(mutation.address);
        }
    });

    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& snapshot) {
        if (snapshot.analyzer == "Aggressive Instruction Finder") {
            progress.push_back(snapshot);
        }
    });
    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer{1U};
    analyzer.analyze(context, {}, cancellation);
    ASSERT_EQ(progress.size(), 1U);
    ASSERT_TRUE(context.instructions().contains(0x1400013D0ULL));

    ASSERT_FALSE(scheduled_code_addresses.empty());
    const std::array unrelated_events{AnalysisEvent{.kind = EventKind::code_added,
                                                     .addresses = {0x140001000ULL}}};
    analyzer.analyze(context, unrelated_events, cancellation);
    EXPECT_EQ(progress.size(), 1U);

    const std::array scheduled_events{AnalysisEvent{.kind = EventKind::code_added,
                                                     .addresses = scheduled_code_addresses}};
    analyzer.analyze(context, scheduled_events, cancellation);
    ASSERT_EQ(progress.size(), 2U);
    EXPECT_GT(progress.back().completed, progress.front().completed);
}

/// Verifies that a valid pseudo-flow candidate is rejected when an unlisted instruction range overlaps defined data.
TEST(AggressiveInstructionFinderIntegrationTest, RejectsCandidateWhosePseudoFlowIntersectsDefinedData) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    seed_repeated_functions(context);

    constexpr Address candidate_entry = 0x1400013D0ULL;
    const auto first = context.decode(candidate_entry);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_GT(first->length, 0U);
    const Address overlapped_instruction = candidate_entry + first->length;
    const auto second = context.decode(overlapped_instruction);
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    ASSERT_GT(second->length, 0U);
    ASSERT_FALSE(context.instructions().contains(overlapped_instruction));
    ASSERT_TRUE(context.add_data(
        DataObject{overlapped_instruction, static_cast<std::uint32_t>(second->length), "test_defined_data"}));

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(context.instructions().contains(candidate_entry));
}

/// Verifies Ghidra rejects a candidate when an existing reference lands inside one pseudo-instruction's bytes.
/// PseudoDisassembler.checkPseudoBody treats references to non-instruction-start bytes as offcut-entry evidence.
TEST(AggressiveInstructionFinderIntegrationTest, RejectsCandidateWithOffcutReferenceIntoPseudoBody) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);

    constexpr Address candidate_entry = 0x1400013D0ULL;
    const auto first = context.decode(candidate_entry);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_GT(first->length, 1U);
    ASSERT_TRUE(context.add_reference(Reference{.source = 0x140001000ULL,
                                                .target = candidate_entry + 1U,
                                                .kind = ReferenceKind::data,
                                                .analysis_source = true}));

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(context.instructions().contains(candidate_entry));
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.address == candidate_entry && bookmark.category == "Aggressive Instruction Finder";
    }));
}

/// Verifies that a mapped terminal jump is still validated but does not satisfy Ghidra's adds-information gate.
TEST(AggressiveInstructionFinderIntegrationTest, RejectsTerminalJumpAsAdditionalInformation) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);

    constexpr Address terminal_candidate = 0x1400013B0ULL;
    const auto region = context.image().find_memory_region(terminal_candidate);
    ASSERT_TRUE(region.has_value());
    constexpr std::uint64_t terminal_candidate_size = 29U;
    const Address trailing_data = terminal_candidate + terminal_candidate_size;
    ASSERT_LT(trailing_data, region->start + region->size);
    const auto trailing_size = region->start + region->size - trailing_data;
    ASSERT_LE(trailing_size, std::numeric_limits<std::uint32_t>::max());
    ASSERT_TRUE(context.add_data(DataObject{trailing_data, static_cast<std::uint32_t>(trailing_size),
                                            "test_skip_later_code"}));

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(context.instructions().contains(terminal_candidate));
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.address == terminal_candidate && bookmark.category == "Aggressive Instruction Finder";
    }));
}

/// Verifies Ghidra's weak-flow gate: a fourfold-repeated start needs mapped nonterminal flow evidence.
TEST(AggressiveInstructionFinderIntegrationTest, RejectsWeaklyRepeatedCandidateWithoutAdditionalInformation) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);

    constexpr Address no_information_entry = 0x140001300ULL;
    constexpr Address informative_candidate_entry = 0x1400013B0ULL;
    const auto remaining_region = context.image().find_memory_region(informative_candidate_entry);
    ASSERT_TRUE(remaining_region.has_value());
    ASSERT_GE(remaining_region->start + remaining_region->size, informative_candidate_entry);
    const std::uint64_t remaining_size =
        remaining_region->start + remaining_region->size - informative_candidate_entry;
    ASSERT_GT(remaining_size, 0U);
    ASSERT_LE(remaining_size, std::numeric_limits<std::uint32_t>::max());
    ASSERT_TRUE(context.add_data(DataObject{informative_candidate_entry, static_cast<std::uint32_t>(remaining_size),
                                            "test_skip_later_code"}));

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(context.instructions().contains(no_information_entry));
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.address == no_information_entry && bookmark.category == "Aggressive Instruction Finder";
    }));
}

/// Verifies known-function frequency ignores raw suffix bytes when Listing has no following instruction.
/// Ghidra hashes one instruction for such a function, but still hashes two instructions when scanning an undefined
/// candidate. Counting the raw suffix would incorrectly make this informative CALL candidate pass AIF's start gate.
TEST(AggressiveInstructionFinderIntegrationTest, DoesNotCountUndisassembledFollowingBytesInFunctionStartFrequency) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);

    constexpr std::array<std::string_view, 4> sparse_seed_names{
        "aif_sparse_signature_seed_00",
        "aif_sparse_signature_seed_01",
        "aif_sparse_signature_seed_02",
        "aif_sparse_signature_seed_03",
    };
    const auto raw_signature = [&](Address entry) {
        const auto first = context.decode(entry);
        EXPECT_TRUE(first) << (first ? "" : first.error().message);
        if (!first || first->length == 0U) {
            return std::vector<std::uint8_t>{};
        }
        const auto second = context.decode(entry + first->length);
        EXPECT_TRUE(second) << (second ? "" : second.error().message);
        if (!second) {
            return std::vector<std::uint8_t>{};
        }
        auto signature = AggressiveInstructionFinderAnalyzer::masked_instruction_bytes(*first);
        const auto suffix = AggressiveInstructionFinderAnalyzer::masked_instruction_bytes(*second);
        signature.insert(signature.end(), suffix.begin(), suffix.end());
        return signature;
    };
    std::optional<std::vector<std::uint8_t>> expected_signature;
    for (const std::string_view name : sparse_seed_names) {
        const auto entry = exported_address(context, name);
        ASSERT_TRUE(entry) << name;
        const auto signature = raw_signature(*entry);
        ASSERT_FALSE(signature.empty());
        if (expected_signature) {
            EXPECT_EQ(signature, *expected_signature) << name;
        } else {
            expected_signature = signature;
        }
        ASSERT_TRUE(context.disassemble(*entry)) << std::format("failed to define CALL at 0x{:X}", *entry);
        ASSERT_TRUE(context.create_function_placeholder(*entry, std::string{name}));
        EXPECT_FALSE(context.instructions().contains(*entry + 5U))
            << std::format("fixture suffix unexpectedly became a Listing instruction at 0x{:X}", *entry + 5U);
        const auto suffix = context.decode(*entry + 5U);
        ASSERT_TRUE(suffix) << (suffix ? "" : suffix.error().message);
        EXPECT_EQ(suffix->bytes, (std::vector<std::uint8_t>{0x90U}));
    }

    const auto candidate = exported_address(context, "aif_sparse_suffix_candidate");
    ASSERT_TRUE(candidate);
    ASSERT_TRUE(expected_signature);
    EXPECT_EQ(raw_signature(*candidate), *expected_signature);
    EXPECT_FALSE(context.instructions().contains(*candidate));

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer{128U, 1U};
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(context.instructions().contains(*candidate));
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.address == *candidate && bookmark.category == "Aggressive Instruction Finder";
    }));
}

/// Verifies the Java minimum-function safety guard suppresses the heuristic on a small program.
TEST(AggressiveInstructionFinderIntegrationTest, RequiresTwentyKnownFunctions) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    for (std::uint64_t index = 0; index < 4U; ++index) {
        const Address entry = 0x140001000ULL + index * 0x20U;
        static_cast<void>(context.disassemble_flow(entry));
        ASSERT_TRUE(context.create_function(entry));
    }
    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_TRUE(context.bookmarks().empty());
    EXPECT_FALSE(context.instructions().contains(0x140001300ULL));
}

} // namespace
} // namespace recode::analyzer::tests
