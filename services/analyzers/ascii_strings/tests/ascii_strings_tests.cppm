module;

#include <gtest/gtest.h>

export module ascii_strings_tests;

import analyzer_ascii_strings;
import analyzer_ascii_string_model;
import analyzer_test_support;
import analyzer_types;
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

/// Formats the complete accepted set when a fixture's exact-count assertion fails, exposing unexpected header strings.
/// @param strings Native string records produced by the analyzer.
/// @param model Optional Ghidra scoring model used to report whether each value meets the Java score threshold.
/// @return One address, byte size, value, and optional model decision per record, suitable for a GoogleTest failure.
[[nodiscard]] std::string describe_string_records(const std::vector<StringRecord>& strings,
                                                   const std::optional<AsciiStringModel>& model) {
    std::ostringstream output;
    for (const auto& string : strings) {
        output << "  address=0x" << std::hex << string.address << std::dec << " size=" << string.size << " value="
               << std::quoted(string.value);
        if (model.has_value()) {
            output << " model_accepts=" << std::boolalpha << model->accepts(string.value) << std::noboolalpha;
        } else {
            output << " model_accepts=unavailable";
        }
        output << '\n';
    }
    return output.str();
}

/// Owns a valid temporary sparse model tailored to a punctuation-only candidate.
class TemporaryPunctuationModel final {
public:
    /// Writes high counts for the exact boundary/trigram sequence that scores five exclamation marks above threshold.
    TemporaryPunctuationModel() {
        const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() /
                ("recode_ascii_punctuation_model_" + std::to_string(unique) + ".sng");
        std::ofstream output{path_, std::ios::binary};
        if (!output) {
            throw std::runtime_error{"Could not create the temporary ASCII punctuation model."};
        }
        output << "# Model Type: lowercase\n"
                  "[^]\t!\t!\t1000000000000\n"
                  "!\t!\t!\t1000000000000\n"
                  "!\t!\t[$]\t1000000000000\n";
        if (!output) {
            throw std::runtime_error{"Could not write the temporary ASCII punctuation model."};
        }
    }

    /// Removes the temporary model so test runs do not leave generated files behind.
    ~TemporaryPunctuationModel() {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }

    /// Returns the absolute path consumed by the model loader and ASCII analyzer option.
    /// @return Temporary model path, valid until this owner is destroyed.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Model file removed on destruction.
    std::filesystem::path path_;
};

/// Verifies the ASCII candidates and linker spellings accepted by Ghidra's configured model.
/// StringsAnalyzer is one-time BYTE analysis; listing data additions are not a Ghidra trigger.
TEST(AsciiStringsAnalyzerTest, UsesGhidraOneTimeByteSchedule) {
    const AsciiStringsAnalyzer analyzer;
    const auto descriptor = analyzer.descriptor();
    EXPECT_EQ(descriptor.priority, 905);
    EXPECT_EQ(descriptor.triggers, (std::set<EventKind>{EventKind::memory_added, EventKind::external_added}));
    EXPECT_TRUE(descriptor.one_time);
}

/// Verifies the accepted terminated strings and byte extents on the checked-in native fixture.
TEST(AsciiStringsAnalyzerTest, CreatesExpectedTerminatedStrings) {
    auto context = load_fixture("ascii_strings");
    const auto model = load_installed_test_model();
    const auto before_string_count = context.strings().size();
    const auto before_data_count = context.data().size();
    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    if (!model.has_value()) {
        EXPECT_EQ(context.strings().size(), before_string_count);
        EXPECT_EQ(context.data().size(), before_data_count);
        return;
    }
    ASSERT_EQ(context.strings().size(), 16U)
        << "The internal typed-header fixture inventory remains 16; accepted records:\n"
        << describe_string_records(context.strings(), model);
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

/// Ensures an ASCII candidate overlapping a persisted selected data object is rejected on a repeat run.
TEST(AsciiStringsAnalyzerTest, PreservesPersistedDefinedDataOverlap) {
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "String materialization requires Ghidra's statistical model";
    }
    auto context = load_fixture("ascii_strings");
    const auto welcome_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_welcome"; });
    ASSERT_NE(welcome_symbol, context.image().exported_symbols().end());
    const Address welcome = welcome_symbol->address_va;
    auto source = std::make_shared<ProjectModelReadSource>();
    source->data_objects_covering_addresses = [](std::span<const recode::core::Address>)
        -> std::expected<std::vector<recode::core::DataObject>, std::string> {
        return std::vector<recode::core::DataObject>{};
    };
    source->data_object_range_page = [welcome](recode::core::AddressRange range,
                                               std::optional<recode::core::Address> cursor, std::size_t limit)
        -> std::expected<recode::core::contracts::ProjectModelDataObjectRangePage, std::string> {
        if (limit == 0U || limit > 512U)
            return std::unexpected(std::string{"ASCII test received an invalid page limit"});
        recode::core::contracts::ProjectModelDataObjectRangePage page;
        const recode::core::Address root{recode::core::AddressSpaceId{"ram"}, welcome};
        if (range.contains(root) && (!cursor || root > *cursor)) {
            recode::core::DataObject object;
            object.id = recode::core::EntityId{"persisted-welcome-string"};
            object.range = recode::core::AddressRange{
                root, recode::core::Address{root.space, welcome + 43U}};
            object.type_state = recode::core::FactState::present;
            object.type = recode::core::DataTypeId{"type.string"};
            object.selection = recode::core::CandidateSelectionState::selected;
            page.objects.push_back(std::move(object));
            page.next_cursor = root;
        }
        return page;
    };
    context.set_project_model_read_source(std::move(source));
    context.options().ascii_allow_existing_substrings = false;

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(std::ranges::any_of(context.strings(), [welcome](const StringRecord& string) {
        return string.address == welcome;
    })) << "The persisted Listing row must remain the owner of its string bytes";
}

/// Ensures a persisted string produced by this analyzer does not block its own deterministic repeated result.
TEST(AsciiStringsAnalyzerTest, RecomputesItsOwnPersistedStringOutput) {
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "String materialization requires Ghidra's statistical model";
    }
    auto context = load_fixture("ascii_strings");
    const auto welcome_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_welcome"; });
    ASSERT_NE(welcome_symbol, context.image().exported_symbols().end());
    const Address welcome = welcome_symbol->address_va;
    auto source = std::make_shared<ProjectModelReadSource>();
    source->data_objects_covering_addresses = [](std::span<const recode::core::Address>)
        -> std::expected<std::vector<recode::core::DataObject>, std::string> {
        return std::vector<recode::core::DataObject>{};
    };
    source->data_object_range_page = [welcome](recode::core::AddressRange range,
                                               std::optional<recode::core::Address> cursor, std::size_t limit)
        -> std::expected<recode::core::contracts::ProjectModelDataObjectRangePage, std::string> {
        recode::core::contracts::ProjectModelDataObjectRangePage page;
        const recode::core::Address root{recode::core::AddressSpaceId{"ram"}, welcome};
        if (limit == 0U || limit > 512U)
            return std::unexpected(std::string{"ASCII test received an invalid page limit"});
        if (range.contains(root) && (!cursor || root > *cursor)) {
            recode::core::DataObject object;
            object.id = recode::core::EntityId{"data.analysis.string.persisted-self-output"};
            object.range = recode::core::AddressRange{root, recode::core::Address{root.space, welcome + 43U}};
            object.type_state = recode::core::FactState::present;
            object.type = recode::core::DataTypeId{"type.string"};
            object.selection = recode::core::CandidateSelectionState::selected;
            object.provenance = "legacy-analysis:13:ASCII Strings";
            page.objects.push_back(std::move(object));
            page.next_cursor = root;
        }
        return page;
    };
    context.set_project_model_read_source(std::move(source));
    context.options().ascii_allow_existing_substrings = false;

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::ranges::any_of(context.strings(), [welcome](const StringRecord& string) {
        return string.address == welcome && string.value == "The quick brown fox jumps over the lazy dog";
    })) << "The prior selected output from ASCII Strings must not prevent recomputation";
}

/// Verifies an unavailable model reports failure before discovery and preserves pre-existing strings and DataObjects.
TEST(AsciiStringsAnalyzerTest, LeavesPreexistingListingUntouchedWhenModelUnavailable) {
    auto context = load_fixture("ascii_strings");
    const auto welcome_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_welcome"; });
    const auto short_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_short"; });
    ASSERT_NE(welcome_symbol, context.image().exported_symbols().end());
    ASSERT_NE(short_symbol, context.image().exported_symbols().end());

    const StringRecord existing_string{welcome_symbol->address_va, 44U, 1U,
                                       "The quick brown fox jumps over the lazy dog", "string", true, true, false};
    ASSERT_TRUE(context.add_string(existing_string));
    constexpr std::uint32_t existing_data_size = 1U;
    ASSERT_TRUE(context.add_data(DataObject{short_symbol->address_va, existing_data_size, "byte"}));
    const auto before_string_count = context.strings().size();
    const auto before_data_count = context.data().size();

    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto missing_model = std::filesystem::temp_directory_path() /
                               ("recode_missing_ascii_model_" + std::to_string(unique) + ".sng");
    ASSERT_FALSE(std::filesystem::exists(missing_model));
    context.options().ascii_model_file = missing_model;
    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(progress.empty()) << "model loading fails before any initialized-memory scan starts";
    ASSERT_EQ(context.strings().size(), before_string_count);
    ASSERT_EQ(context.data().size(), before_data_count);
    const auto retained_string = std::ranges::find_if(context.strings(), [&](const StringRecord& item) {
        return item.address == existing_string.address;
    });
    ASSERT_NE(retained_string, context.strings().end());
    EXPECT_EQ(retained_string->value, existing_string.value);
    EXPECT_EQ(retained_string->size, existing_string.size);
    EXPECT_EQ(context.data().at(existing_string.address).type, "string");
    EXPECT_EQ(context.data().at(short_symbol->address_va).type, "byte");
    EXPECT_EQ(context.data().at(short_symbol->address_va).size, existing_data_size);
}

/// Verifies model-accepted GTA5 spellings remain discoverable by the native scan.
TEST(AsciiStringsAnalyzerTest, FindsGhidraAcceptedGta5MismatchSpellings) {
    auto context = load_fixture("ascii_strings", "test_ascii_model_candidates.exe");
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "The Ghidra StringModel.sng file is required to compare exact candidate decisions";
    }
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

/// Verifies a valid model-accepted punctuation-only candidate reaches the analyzer without an alphanumeric prefilter.
TEST(AsciiStringsAnalyzerTest, AcceptsPunctuationOnlyCandidateWhenCustomModelScoresIt) {
    TemporaryPunctuationModel model_file;
    const auto model = AsciiStringModel::load(model_file.path().string(), {});
    ASSERT_TRUE(model.has_value());
    ASSERT_TRUE(model->accepts("!!!!!")) << "the custom sparse rows place this five-byte value above threshold";

    auto context = load_fixture("ascii_strings", "test_ascii_model_candidates.exe");
    context.options().ascii_model_file = model_file.path();
    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_NE(std::ranges::find_if(context.strings(), [](const StringRecord& item) {
                  return item.value == "!!!!!";
              }), context.strings().end())
        << "the sequence passes StringSearcher recognition, minimum length, and the configured model";
}

/// Verifies a GTA5 Ghidra row produced during wider analysis is not a false positive in standalone ASCII Strings.
TEST(AsciiStringsAnalyzerTest, RejectsGta5ReferenceCreatedQuestionMarkCandidate) {
    auto context = load_fixture("ascii_strings", "test_ascii_model_candidates.exe");
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "The Ghidra StringModel.sng file is required to reproduce this Ghidra rejection";
    }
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
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "String materialization requires Ghidra's statistical model";
    }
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
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "String materialization requires Ghidra's statistical model";
    }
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
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "String materialization requires Ghidra's statistical model";
    }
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
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "String materialization requires Ghidra's statistical model";
    }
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

/// Verifies Ghidra's end-alignment option is ignored when null termination is disabled.
TEST(AsciiStringsAnalyzerTest, DoesNotPadWhenNullTerminationIsDisabled) {
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "String materialization requires Ghidra's statistical model";
    }
    auto context = load_fixture("ascii_strings");
    const auto alignment_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_alignment_probe"; });
    ASSERT_NE(alignment_symbol, context.image().exported_symbols().end());
    context.options().ascii_require_null_termination = false;
    context.options().ascii_end_alignment = 4U;

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto found = std::ranges::find_if(context.strings(), [&](const StringRecord& item) {
        return item.address == alignment_symbol->address_va;
    });
    ASSERT_NE(found, context.strings().end());
    EXPECT_TRUE(found->terminated);
    EXPECT_EQ(found->size, 7U) << "Java applies end padding only when Require Null Termination is enabled";

    const auto wide_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_wide_text"; });
    ASSERT_NE(wide_symbol, context.image().exported_symbols().end());
    const auto wide = std::ranges::find_if(context.strings(), [&](const StringRecord& item) {
        return item.address == wide_symbol->address_va;
    });
    ASSERT_NE(wide, context.strings().end());
    EXPECT_EQ(wide->size, 74U) << "the UTF-16 path must also omit alignment-only bytes";
}

/// Verifies zero end alignment is normalized to one instead of reaching modulo arithmetic.
TEST(AsciiStringsAnalyzerTest, NormalizesZeroEndAlignmentToOne) {
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "String materialization requires Ghidra's statistical model";
    }
    auto context = load_fixture("ascii_strings");
    const auto alignment_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_alignment_probe"; });
    ASSERT_NE(alignment_symbol, context.image().exported_symbols().end());
    context.options().ascii_end_alignment = 0U;

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto found = std::ranges::find_if(context.strings(), [&](const StringRecord& item) {
        return item.address == alignment_symbol->address_va;
    });
    ASSERT_NE(found, context.strings().end());
    EXPECT_EQ(found->size, 7U) << "Java clamps non-positive end alignment to one";
}

/// Verifies Ghidra's ASCII Strings analyzer may consume existing undefined code units as end-alignment padding.
TEST(AsciiStringsAnalyzerTest, ReplacesUndefinedPaddingUnitsWhenAligningString) {
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "String materialization requires Ghidra's statistical model";
    }
    auto context = load_fixture("ascii_strings");
    const auto alignment_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_alignment_probe"; });
    ASSERT_NE(alignment_symbol, context.image().exported_symbols().end());

    // Explicit undefined records must remain replaceable, in addition to the fixture's implicit undefined memory.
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

/// Verifies mapped zero bytes without a stored data record represent Ghidra's virtual undefined Data unit.
TEST(AsciiStringsAnalyzerTest, PadsMappedImplicitUndefinedZeroBytes) {
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "String materialization requires Ghidra's statistical model";
    }
    auto context = load_fixture("ascii_strings");
    const auto alignment_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_alignment_probe"; });
    ASSERT_NE(alignment_symbol, context.image().exported_symbols().end());
    const Address padding_start = alignment_symbol->address_va + 7U;
    ASSERT_FALSE(context.data().contains(padding_start)) << "the fixture should rely on virtual undefined Data";
    const auto padding_byte = context.image().read_byte(padding_start);
    ASSERT_TRUE(padding_byte.has_value());
    ASSERT_EQ(*padding_byte, 0U) << "the implied undefined unit must contain the exact alignment byte";

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto found = std::ranges::find_if(context.strings(), [&](const StringRecord& item) {
        return item.address == alignment_symbol->address_va;
    });
    ASSERT_NE(found, context.strings().end());
    EXPECT_EQ(found->size, 8U)
        << "CodeManager synthesizes undefined Data for mapped bytes without stored instruction/data records";
}

/// Verifies the readable DOS stub remains owned by the importer's typed DOS Data and is not redefined as a string.
TEST(AsciiStringsAnalyzerTest, PreservesTypedDosStubData) {
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "Ghidra header conflict decisions require its statistical model";
    }
    auto context = load_fixture("ascii_strings");
    constexpr std::string_view dos_message = "This program cannot be run in DOS mode";
    std::optional<Address> candidate_address;
    bool candidate_accessible = false;
    for (const auto& region : context.image().memory_regions()) {
        if (!region.initialized || !region.headers) {
            continue;
        }
        const auto bytes = context.image().read_memory_window(region.start, region.size);
        if (!bytes) {
            continue;
        }
        const auto found = std::search(bytes->begin(), bytes->end(), dos_message.begin(), dos_message.end());
        if (found != bytes->end()) {
            auto candidate_start = found;
            while (candidate_start != bytes->begin()) {
                const auto previous = std::prev(candidate_start);
                const auto value = *previous;
                const bool recognized = (value >= static_cast<std::uint8_t>(' ') &&
                                         value <= static_cast<std::uint8_t>('~')) ||
                                        value == 0x09U || value == 0x0aU || value == 0x0dU;
                if (!recognized) {
                    break;
                }
                candidate_start = previous;
            }
            candidate_address = region.start + static_cast<Address>(std::distance(bytes->begin(), candidate_start));
            candidate_accessible = region.readable || region.writable || region.executable;
            break;
        }
    }
    ASSERT_TRUE(candidate_address.has_value()) << "the PE fixture must map its initialized DOS stub";
    ASSERT_TRUE(candidate_accessible) << "the loader gives the readable header block to accessible-only searching";
    const auto dos_header = context.data().upper_bound(*candidate_address);
    ASSERT_NE(dos_header, context.data().begin());
    const auto& owner = *std::prev(dos_header);
    ASSERT_EQ(owner.second.type, "IMAGE_DOS_HEADER");
    ASSERT_LE(owner.first, *candidate_address);
    ASSERT_LT(*candidate_address - owner.first, owner.second.size);
    context.options().ascii_search_accessible_memory = true;

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(std::ranges::find_if(context.strings(), [&](const StringRecord& item) {
                  return item.address == *candidate_address;
              }), context.strings().end())
        << "The initialized block is searchable, but Ghidra has already defined its DOS-stub byte range";
}

/// Verifies a model-valid section name cannot override Ghidra's defined IMAGE_SECTION_HEADER Listing object.
TEST(AsciiStringsAnalyzerTest, DoesNotCreateStringFromDefinedSectionHeaderName) {
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "Ghidra header conflict decisions require its statistical model";
    }
    auto context = load_fixture("ascii_strings");
    constexpr Address candidate_start = 0x1400001f7ULL;
    const auto header_region =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.headers; });
    ASSERT_NE(header_region, context.image().memory_regions().end());
    const auto rdata_section =
        std::find_if(context.image().sections().begin(), context.image().sections().end(),
                     [](const pe::Section& section) { return section.name == ".rdata"; });
    ASSERT_NE(rdata_section, context.image().sections().end());

    constexpr std::uint64_t section_header_size = 40U;
    const auto& optional = context.image().optional_header();
    const auto section_table_offset = optional.file_offset + optional.declared_size;
    const Address section_header_start = header_region->start + section_table_offset +
                                         static_cast<Address>(rdata_section->index) * section_header_size;
    ASSERT_EQ(section_header_start, candidate_start + 1U)
        << "the candidate begins one byte before the typed section Name[8] field";
    const auto section_data = context.data().find(section_header_start);
    ASSERT_NE(section_data, context.data().end());
    ASSERT_EQ(section_data->second.type, "IMAGE_SECTION_HEADER");
    constexpr std::array<std::uint8_t, 8> section_name_prefix{0x60U, '.', 'r', 'd', 'a', 't', 'a', 0U};
    const auto candidate_bytes = context.image().read_memory_window(candidate_start, section_name_prefix.size());
    ASSERT_TRUE(candidate_bytes.has_value());
    EXPECT_TRUE(std::ranges::equal(*candidate_bytes, section_name_prefix));

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(std::ranges::find_if(context.strings(), [](const StringRecord& item) {
                  return item.address == candidate_start;
              }), context.strings().end())
        << "Ghidra rejects the candidate because it overlaps the imported IMAGE_SECTION_HEADER Data";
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
    const auto before_string_count = context.strings().size();
    const auto before_data_count = context.data().size();

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const Function* after = context.function_at(entry);
    ASSERT_NE(after, nullptr);
    EXPECT_EQ(context.functions().size(), 1U);
    EXPECT_EQ(after->body, original_body);
    EXPECT_EQ(after->body_ranges, original_body_ranges);
    EXPECT_EQ(after->instruction_starts, original_instruction_starts);
    if (!model.has_value()) {
        EXPECT_EQ(context.strings().size(), before_string_count);
        EXPECT_EQ(context.data().size(), before_data_count);
        return;
    }
    EXPECT_EQ(context.strings().size(), 16U)
        << "Loader-defined DOS and section-header Data are not new String records";
}

/// Verifies a whole-memory scan publishes bounded byte progress and terminates at the eligible memory total.
TEST(AsciiStringsAnalyzerTest, ReportsInitializedMemoryScanProgress) {
    if (!load_installed_test_model().has_value()) {
        GTEST_SKIP() << "The scanner reports progress only after a valid Ghidra model is loaded";
    }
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
    const auto before_string_count = context.strings().size();
    const auto before_data_count = context.data().size();
    analyzer.analyze(context, {}, cancellation);
    if (!model.has_value()) {
        EXPECT_EQ(context.strings().size(), before_string_count);
        EXPECT_EQ(context.data().size(), before_data_count);
        EXPECT_TRUE(progress.empty()) << "model failure aborts before a scan or completed-scan cache is published";
        return;
    }
    ASSERT_EQ(context.strings().size(), 16U)
        << "Loader-defined DOS and section-header Data are not new String records";

    // A data event changes listing ownership but cannot make the immutable PE byte scan discover another candidate.
    AnalysisEvent data_event;
    data_event.kind = EventKind::data_added;
    data_event.addresses.push_back(context.strings().front().address);
    progress.clear();
    analyzer.analyze(context, std::span<const AnalysisEvent>{&data_event, 1U}, cancellation);

    ASSERT_EQ(progress.size(), 1U);
    EXPECT_EQ(progress.front().phase, "reusing completed initialized string scan");
    EXPECT_EQ(progress.front().completed, progress.front().total);
    EXPECT_EQ(context.strings().size(), 16U) << "A data-only reentry reuses the same accepted set";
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
