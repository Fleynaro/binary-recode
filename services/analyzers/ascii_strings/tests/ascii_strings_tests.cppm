module;

#include <gtest/gtest.h>

export module ascii_strings_tests;

import analyzer_ascii_strings;
import analyzer_ascii_string_model;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Loads the same optional installation model that production uses so fixture expectations track Ghidra's scoring path.
/// @return Parsed Ghidra model when GHIDRA_INSTALL_DIR contains StringModel.sng; an empty optional selects fallback.
[[nodiscard]] std::optional<AsciiStringModel> load_installed_test_model() {
    const char* install_directory = std::getenv("GHIDRA_INSTALL_DIR");
    return AsciiStringModel::load("StringModel.sng",
                                  install_directory == nullptr ? std::string_view{}
                                                               : std::string_view{install_directory});
}

/// Verifies the ASCII candidates and linker spellings accepted by Ghidra's configured model.
TEST(AsciiStringsAnalyzerTest, CreatesExpectedTerminatedStrings) {
    auto context = load_fixture("ascii_strings");
    const auto model = load_installed_test_model();
    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    // Ghidra's import stage contributes linker/export names; the native fixture starts with an empty listing.
    ASSERT_EQ(context.strings().size(), model.has_value() ? 16U : 4U);
    const auto find_string = [&](Address address) {
        return std::find_if(context.strings().begin(), context.strings().end(),
                            [&](const StringRecord& item) { return item.address == address; });
    };
    const auto find_string_value = [&](std::string_view value) {
        return std::find_if(context.strings().begin(), context.strings().end(),
                            [&](const StringRecord& item) { return item.value == value; });
    };
    const auto welcome = find_string(0x140002000ULL);
    ASSERT_NE(welcome, context.strings().end());
    EXPECT_EQ(welcome->size, 44U);
    EXPECT_EQ(welcome->value, "The quick brown fox jumps over the lazy dog");
    const auto protocol_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_protocol"; });
    ASSERT_NE(protocol_symbol, context.image().exported_symbols().end());
    const auto protocol = find_string(protocol_symbol->address_va);
    ASSERT_NE(protocol, context.strings().end());
    // The requested end alignment is retained when the complete zero run after the terminator is undefined.
    EXPECT_EQ(protocol->size, 56U);
    EXPECT_EQ(protocol->value, "Ghidra ASCII string analysis discovers readable data");
    const auto alignment_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_alignment_probe"; });
    ASSERT_NE(alignment_symbol, context.image().exported_symbols().end());
    const auto alignment_probe = find_string(alignment_symbol->address_va);
    ASSERT_NE(alignment_probe, context.strings().end());
    EXPECT_EQ(alignment_probe->size, 8U);
    if (model.has_value()) {
        // Export-table strings move when fixture exports change, so identify these model-accepted names by value.
        EXPECT_NE(find_string_value("ascii_welcome"), context.strings().end());
        EXPECT_NE(find_string_value("ascii_protocol"), context.strings().end());
        EXPECT_NE(find_string_value("ascii_wide_text"), context.strings().end());
    }
    const auto short_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_short"; });
    ASSERT_NE(short_symbol, context.image().exported_symbols().end());
    EXPECT_EQ(find_string(short_symbol->address_va), context.strings().end());
}

/// Verifies model-accepted GTA5 spellings remain discoverable by the native scan.
TEST(AsciiStringsAnalyzerTest, FindsGhidraAcceptedGta5MismatchSpellings) {
    auto context = load_fixture("ascii_strings", "test_ascii_model_candidates.exe");
    ASSERT_TRUE(load_installed_test_model().has_value())
        << "The Ghidra StringModel.sng file is required to compare these exact candidate decisions";
    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    // Each exported symbol isolates one exact GTA5 preview from data references and earlier Listing mutations.
    constexpr std::array<std::tuple<std::string_view, std::string_view, std::uint32_t>, 6> candidates{{
        {"ascii_unknown_upper", "Unknown", 8U},
        {"ascii_unknown_repeat", "Unknown", 8U},
        {"ascii_balance", "balance", 8U},
        {"ascii_unknown_lower", "unknown", 8U},
        {"ascii_repeated_d", "TDDDDDDDDDDDDDDEP", 20U},
        {"ascii_repeated_f", "8fffffffffffffffffffffffS", 28U},
    }};
    for (const auto& [symbol_name, expected_value, expected_size] : candidates) {
        const auto symbol = std::find_if(context.image().exported_symbols().begin(),
                                         context.image().exported_symbols().end(), [&](const auto& candidate) {
                                             return candidate.name && *candidate.name == symbol_name;
                                         });
        const std::string symbol_label{symbol_name};
        ASSERT_NE(symbol, context.image().exported_symbols().end()) << symbol_label;
        const auto string = std::find_if(context.strings().begin(), context.strings().end(), [&](const auto& item) {
            return item.address == symbol->address_va;
        });
        ASSERT_NE(string, context.strings().end()) << "Ghidra accepts the candidate at " << symbol_label;
        EXPECT_EQ(string->value, expected_value) << symbol_label;
        EXPECT_EQ(string->size, expected_size) << symbol_label;
    }
}

/// Verifies a GTA5 Ghidra row produced during wider analysis is not a false positive in standalone ASCII Strings.
TEST(AsciiStringsAnalyzerTest, RejectsGta5ReferenceCreatedQuestionMarkCandidate) {
    auto context = load_fixture("ascii_strings", "test_ascii_model_candidates.exe");
    ASSERT_TRUE(load_installed_test_model().has_value())
        << "The Ghidra StringModel.sng file is required to reproduce the standalone Ghidra rejection";
    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    // Standalone Ghidra StringsAnalyzer rejects this exact GTA5 spelling; its saved oracle row comes from earlier
    // analysis context, so this assertion prevents misattributing that row to the ASCII scanner or its n-gram model.
    const auto symbol = std::find_if(context.image().exported_symbols().begin(),
                                     context.image().exported_symbols().end(), [](const auto& candidate) {
                                         return candidate.name && *candidate.name == "ascii_gta5_33s_question";
                                     });
    ASSERT_NE(symbol, context.image().exported_symbols().end());
    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& item) {
        return item.address == symbol->address_va;
    }));
}

/// Verifies ASCII Strings does not reinterpret bytes already owned by an imported PE resource payload.
TEST(AsciiStringsAnalyzerTest, SkipsStringsInsideResourcePayloads) {
    auto context = load_fixture("ascii_strings", "test_ascii_resource.exe");
    ASSERT_TRUE(context.image().resources().has_value())
        << "The resource fixture must expose its parsed PE resource tree";
    const auto& leaves = context.image().resources()->leaves;
    const auto resource = std::ranges::find_if(leaves, [](const pe::ResourceLeaf& leaf) {
        return !leaf.type.named && leaf.type.id == 10U;
    });
    ASSERT_NE(resource, leaves.end()) << "The fixture must contain an RCDATA payload";
    ASSERT_EQ(resource->size, 16U)
        << "RCDATA integer literals are emitted as eight little-endian words by the resource compiler";
    const auto payload = context.image().read_resource_payload(*resource);
    ASSERT_TRUE(payload.has_value());
    ASSERT_EQ(payload->size(), 16U);
    constexpr std::array<std::uint8_t, 16> expected_payload{
        'U', 0U, 'n', 0U, 'k', 0U, 'n', 0U, 'o', 0U, 'w', 0U, 'n', 0U, 0U, 0U};
    EXPECT_TRUE(std::ranges::equal(*payload, expected_payload));
    const auto payload_start = context.image().rva_to_va(resource->data_rva);
    ASSERT_TRUE(payload_start.has_value());
    const Address payload_end = *payload_start + resource->size - 1U;

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(std::ranges::any_of(context.strings(), [&](const StringRecord& string) {
        const Address string_end = string.address + string.size - 1U;
        return string.address <= payload_end && *payload_start <= string_end;
    })) << "Ghidra imports the RCDATA bytes as defined resource data, so ASCII Strings must leave them intact";
}

/// Verifies the standalone Ghidra StringsAnalyzer can replace one Reference-created interior string with its
/// larger same-ending parent string and then extend the parent through valid zero padding.
TEST(AsciiStringsAnalyzerTest, ReplacesContainedReferenceStringWithAlignedParent) {
    auto context = load_fixture("reference");
    constexpr std::string_view parent_value = "prefix--interior-reference-probe";
    constexpr std::string_view interior_value = "interior-reference-probe";
    std::vector<std::uint8_t> parent_bytes;
    parent_bytes.reserve(parent_value.size() + 1U);
    for (const unsigned char character : parent_value) {
        parent_bytes.push_back(character);
    }
    parent_bytes.push_back(0U);

    std::optional<Address> parent_address;
    for (const auto& region : context.image().memory_regions()) {
        if (!region.readable || region.size < parent_bytes.size()) {
            continue;
        }
        const auto bytes = context.image().read_memory_window(region.start, region.size);
        if (!bytes) {
            continue;
        }
        const auto found = std::search(bytes->begin(), bytes->end(), parent_bytes.begin(), parent_bytes.end());
        if (found != bytes->end()) {
            parent_address = region.start + static_cast<Address>(std::distance(bytes->begin(), found));
            break;
        }
    }
    ASSERT_TRUE(parent_address.has_value()) << "the fixture must contain the overlapping referenced literal";

    // Reference runs first and can define only the interior suffix because another instruction targets that byte.
    const Address interior_address = *parent_address + (parent_value.size() - interior_value.size());
    ASSERT_TRUE(context.add_string(StringRecord{interior_address,
                                                static_cast<std::uint32_t>(interior_value.size() + 1U),
                                                1U,
                                                std::string(interior_value),
                                                "string",
                                                true,
                                                false,
                                                false}));
    const auto& suffix_before = context.strings().back();
    EXPECT_EQ(suffix_before.address, interior_address);
    EXPECT_EQ(suffix_before.size, 25U);

    auto& options = context.options();
    options.ascii_strings = true;
    options.ascii_minimum_length = 5U;
    options.ascii_alignment = 1U;
    options.ascii_end_alignment = 4U;
    options.ascii_require_null_termination = true;
    options.ascii_allow_existing_substrings = true;
    options.ascii_allow_middle_references = true;
    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto parent = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
        return string.address == *parent_address;
    });
    ASSERT_NE(parent, context.strings().end())
        << "Ghidra permits a contained same-ending string to be replaced by its parent candidate";
    EXPECT_EQ(parent->value, parent_value);
    EXPECT_EQ(parent->size, 36U) << "the standalone pass extends the parent through three zero padding bytes";
    EXPECT_EQ(parent->type, "string");
    EXPECT_TRUE(parent->aligned);
    EXPECT_EQ(std::ranges::count_if(context.strings(), [&](const StringRecord& string) {
                  return string.address == interior_address;
              }), 0);
}

/// Verifies the exported two-byte candidate is created with Ghidra's Unicode datatype and aligned byte extent.
TEST(AsciiStringsAnalyzerTest, FindsUtf16StringUsingGhidraWideCharacterRules) {
    auto context = load_fixture("ascii_strings");
    const auto wide_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_wide_text"; });
    ASSERT_NE(wide_symbol, context.image().exported_symbols().end());

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto found = std::find_if(context.strings().begin(), context.strings().end(),
                                    [&](const StringRecord& item) { return item.address == wide_symbol->address_va; });
    ASSERT_NE(found, context.strings().end());
    EXPECT_EQ(found->address, wide_symbol->address_va);
    EXPECT_EQ(found->size, 76U);
    EXPECT_EQ(found->character_width, 2U);
    EXPECT_EQ(found->value, "Wide strings use two-byte characters");
    EXPECT_EQ(found->type, "unicode");
    EXPECT_TRUE(found->terminated);
}

/// Verifies alignment padding cannot extend a string across a previously defined data object.
TEST(AsciiStringsAnalyzerTest, StopsEndAlignmentPaddingAtDefinedData) {
    auto context = load_fixture("ascii_strings");
    const auto protocol_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_protocol"; });
    ASSERT_NE(protocol_symbol, context.image().exported_symbols().end());

    // Ghidra's getValidPadLength stops when the zero padding touches defined data; model that listing state directly.
    constexpr std::string_view protocol_value = "Ghidra ASCII string analysis discovers readable data";
    const Address padding_start = protocol_symbol->address_va + protocol_value.size() + 1U;
    ASSERT_TRUE(context.add_data(DataObject{padding_start, 1U, "byte", {}, false, false, false}));

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto found = std::find_if(context.strings().begin(), context.strings().end(),
                                    [&](const StringRecord& item) { return item.address == protocol_symbol->address_va; });
    ASSERT_NE(found, context.strings().end());
    EXPECT_EQ(found->size, protocol_value.size() + 1U);
    EXPECT_EQ(context.data().at(padding_start).type, "byte");
}

/// Verifies Ghidra's ASCII Strings analyzer may consume existing undefined code units as end-alignment padding.
TEST(AsciiStringsAnalyzerTest, ReplacesUndefinedPaddingUnitsWhenAligningString) {
    auto context = load_fixture("ascii_strings");
    const auto alignment_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_alignment_probe"; });
    ASSERT_NE(alignment_symbol, context.image().exported_symbols().end());

    // Ghidra's Listing can contain explicit undefined1 units in zero padding; model one so padding behavior is tested
    // independently from the fixture loader's more compact absence-of-data representation.
    const Address padding_start = alignment_symbol->address_va + 7U;
    ASSERT_TRUE(context.add_data(DataObject{padding_start, 1U, "undefined", {}, false, false, false}));

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto found = std::find_if(context.strings().begin(), context.strings().end(),
                                    [&](const StringRecord& item) { return item.address == alignment_symbol->address_va; });
    ASSERT_NE(found, context.strings().end());
    EXPECT_EQ(found->size, 8U);
    EXPECT_EQ(context.data().at(alignment_symbol->address_va).size, 8U);
    EXPECT_FALSE(context.data().contains(padding_start));
}

/// Verifies sparse n-gram scoring matches the installed Ghidra model's accepted and rejected fixture spellings.
TEST(AsciiStringsAnalyzerTest, GhidraModelScoresStringCandidates) {
    auto model = load_installed_test_model();
    if (!model.has_value()) {
        GTEST_SKIP() << "GHIDRA_INSTALL_DIR does not provide StringModel.sng";
    }

    EXPECT_TRUE(model->accepts("The quick brown fox jumps over the lazy dog"));
    EXPECT_TRUE(model->accepts(".rdata"));
    EXPECT_TRUE(model->accepts(".edata"));
    EXPECT_TRUE(model->accepts(".rdata$voltmd"));
    // Existing import strings can also be model-valid even though Ghidra does not recreate them as new data.
    EXPECT_TRUE(model->accepts("test_ascii_strings.exe"));
    EXPECT_TRUE(model->accepts("ascii_non_ascii"));
    EXPECT_FALSE(model->accepts(".text$mn"));
    EXPECT_FALSE(model->accepts(".rdata$zzzdbg"));
}

/// Verifies the late whole-image string pass preserves a function body already decoded from the same PE fixture.
TEST(AsciiStringsAnalyzerTest, StringDiscoveryDoesNotChangeExistingFunctionBody) {
    auto context = load_fixture("ascii_strings");
    const auto model = load_installed_test_model();
    const auto entry_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_strings_entry"; });
    ASSERT_NE(entry_symbol, context.image().exported_symbols().end());
    const Address entry = entry_symbol->address_va;
    ASSERT_TRUE(context.create_function(entry, "ascii_strings_entry", "fixture"));
    const Function* before = context.function_at(entry);
    ASSERT_NE(before, nullptr);
    const auto original_body = before->body;
    const auto original_body_ranges = before->body_ranges;
    const auto original_instruction_starts = before->instruction_starts;

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const Function* after = context.function_at(entry);
    ASSERT_NE(after, nullptr);
    EXPECT_EQ(context.functions().size(), 1U);
    EXPECT_EQ(after->body, original_body);
    EXPECT_EQ(after->body_ranges, original_body_ranges);
    EXPECT_EQ(after->instruction_starts, original_instruction_starts);
    EXPECT_EQ(context.strings().size(), model.has_value() ? 16U : 4U);
}

/// Verifies a whole-memory scan publishes bounded byte progress and terminates at the eligible memory total.
TEST(AsciiStringsAnalyzerTest, ReportsInitializedMemoryScanProgress) {
    auto context = load_fixture("ascii_strings");
    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_GE(progress.size(), 2U);
    EXPECT_EQ(progress.front().analyzer, "ASCII Strings");
    EXPECT_EQ(progress.front().phase, "scanning initialized string regions");
    EXPECT_EQ(progress.front().completed, 0U);
    EXPECT_GT(progress.front().total, 0U);
    EXPECT_EQ(progress.back().completed, progress.back().total);
}

/// Verifies a completed immutable-image scan is reused when later events only add listing data.
TEST(AsciiStringsAnalyzerTest, ReusesCompletedScanForLaterDataEvents) {
    auto context = load_fixture("ascii_strings");
    const auto model = load_installed_test_model();
    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    ASSERT_EQ(context.strings().size(), model.has_value() ? 16U : 4U);

    // A data event changes listing ownership but cannot make the immutable PE byte scan discover another candidate.
    AnalysisEvent data_event;
    data_event.kind = EventKind::data_added;
    data_event.addresses.push_back(context.strings().front().address);
    progress.clear();
    analyzer.analyze(context, std::span<const AnalysisEvent>{&data_event, 1U}, cancellation);

    ASSERT_EQ(progress.size(), 1U);
    EXPECT_EQ(progress.front().phase, "reusing completed initialized string scan");
    EXPECT_EQ(progress.front().completed, progress.front().total);
    EXPECT_EQ(context.strings().size(), model.has_value() ? 16U : 4U);
}

/// Verifies the public contract retains the original option defaults and late priority.
TEST(AsciiStringsAnalyzerTest, PreservesDefaultOptionsAndPriority) {
    const auto descriptor = AsciiStringsAnalyzer{}.descriptor();
    EXPECT_EQ(descriptor.name, "ASCII Strings");
    EXPECT_EQ(descriptor.priority, 905);
    EXPECT_TRUE(AnalysisOptions{}.ascii_strings);
    EXPECT_EQ(AnalysisOptions{}.ascii_minimum_length, 5U);
    EXPECT_TRUE(AnalysisOptions{}.ascii_require_null_termination);
}

} // namespace
} // namespace recode::analyzer::tests
