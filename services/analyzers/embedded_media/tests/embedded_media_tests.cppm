module;

#include <gtest/gtest.h>

export module embedded_media_tests;

import analyzer_embedded_media;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies the native prefilter honors the exact signatures and minimum byte counts registered by Ghidra.
TEST(EmbeddedMediaParserTest, MatchesOriginalMediaSearchSignatureMasksAndMinimumLengths) {
    const std::array<std::uint8_t, 6> gif{'G', 'I', 'F', '8', '9', 'a'};
    EXPECT_TRUE(EmbeddedMediaAnalyzer::matches_media_search_signature(gif));
    EXPECT_FALSE(EmbeddedMediaAnalyzer::matches_media_search_signature(std::span{gif}.first(5U)));

    const std::array<std::uint8_t, 8> png{0x89U, 'P', 'N', 'G', 0x0dU, 0x0aU, 0x1aU, 0x0aU};
    EXPECT_TRUE(EmbeddedMediaAnalyzer::matches_media_search_signature(png));
    EXPECT_FALSE(EmbeddedMediaAnalyzer::matches_media_search_signature(std::span{png}.first(7U)));

    // JPEGDataType's mask deliberately ignores offsets 2..5, while requiring all eleven pattern bytes.
    const std::array<std::uint8_t, 11> jpeg{0xffU, 0xd8U, 0x12U, 0x34U, 0x56U, 0x78U, 'J', 'F', 'I', 'F', 0U};
    EXPECT_TRUE(EmbeddedMediaAnalyzer::matches_media_search_signature(jpeg));
    EXPECT_FALSE(EmbeddedMediaAnalyzer::matches_media_search_signature(std::span{jpeg}.first(10U)));

    std::array<std::uint8_t, 18> wave{};
    std::memcpy(wave.data(), "RIFF", 4U);
    std::memcpy(wave.data() + 8U, "WAVEfmt", 7U);
    EXPECT_TRUE(EmbeddedMediaAnalyzer::matches_media_search_signature(std::span{wave}.first(15U)));
    EXPECT_FALSE(EmbeddedMediaAnalyzer::matches_media_search_signature(std::span{wave}.first(14U)));

    const std::array<std::uint8_t, 18> midi{'M',  'T',  'h',  'd', 0, 0,    0, 6, 0,
                                           0,    0,    1,    0,   0x60, 'M', 'T', 'r', 'k'};
    EXPECT_TRUE(EmbeddedMediaAnalyzer::matches_media_search_signature(midi));
    EXPECT_FALSE(EmbeddedMediaAnalyzer::matches_media_search_signature(std::span{midi}.first(17U)));

    const std::array<std::uint8_t, 4> au{'.', 's', 'n', 'd'};
    EXPECT_TRUE(EmbeddedMediaAnalyzer::matches_media_search_signature(au));
    EXPECT_FALSE(EmbeddedMediaAnalyzer::matches_media_search_signature(std::span{au}.first(3U)));

    const std::array<std::uint8_t, 12> aiff{'F', 'O', 'R', 'M', 1, 2, 3, 4, 'A', 'I', 'F', 'F'};
    EXPECT_TRUE(EmbeddedMediaAnalyzer::matches_media_search_signature(aiff));
    EXPECT_FALSE(EmbeddedMediaAnalyzer::matches_media_search_signature(std::span{aiff}.first(11U)));
}

/// Verifies AIFF's signed Java int field and checked header addition reject values that would fail CreateDataCmd.
TEST(EmbeddedMediaParserTest, MatchesGhidraAiffSignedLengthAndOverflowRules) {
    EXPECT_EQ(EmbeddedMediaAnalyzer::checked_aiff_total_length(12U), 20U);
    EXPECT_EQ(EmbeddedMediaAnalyzer::checked_aiff_total_length(0x7ffffff7U), 0x7fffffffU);
    EXPECT_FALSE(EmbeddedMediaAnalyzer::checked_aiff_total_length(0U));
    EXPECT_FALSE(EmbeddedMediaAnalyzer::checked_aiff_total_length(0x80000000U));
    EXPECT_FALSE(EmbeddedMediaAnalyzer::checked_aiff_total_length(0xffffffffU));
    EXPECT_FALSE(EmbeddedMediaAnalyzer::checked_aiff_total_length(0x7ffffff8U));

    const std::array<std::uint8_t, 20> aiff{'F', 'O', 'R', 'M', 12, 0, 0, 0, 'A', 'I', 'F', 'F'};
    EXPECT_EQ(EmbeddedMediaAnalyzer::aiff_dynamic_length(aiff), 20U);
    EXPECT_FALSE(EmbeddedMediaAnalyzer::aiff_dynamic_length(std::span{aiff}.first(19U)));
}

/// Verifies WAVE's fifteen-byte search signature and Java signed-int addition semantics at boundaries.
TEST(EmbeddedMediaParserTest, MatchesGhidraWaveSignatureAndSignedLengthRules) {
    std::array<std::uint8_t, 15> wave{};
    std::memcpy(wave.data(), "RIFF", 4U);
    wave[4] = 7U;
    std::memcpy(wave.data() + 8U, "WAVEfmt", 7U);
    EXPECT_TRUE(EmbeddedMediaAnalyzer::matches_media_search_signature(wave));
    EXPECT_EQ(EmbeddedMediaAnalyzer::wave_dynamic_length(wave), 15U);

    // A signed payload of -7 produces a positive length of one in Java's unchecked int addition.
    wave[4] = 0xf9U;
    wave[5] = 0xffU;
    wave[6] = 0xffU;
    wave[7] = 0xffU;
    EXPECT_EQ(EmbeddedMediaAnalyzer::wave_dynamic_length(wave), 1U);

    wave[4] = 0xf8U; // -8 plus the eight-byte RIFF prefix produces a length rejected as zero.
    EXPECT_FALSE(EmbeddedMediaAnalyzer::wave_dynamic_length(wave));
    wave[4] = 0xf9U;
    EXPECT_FALSE(EmbeddedMediaAnalyzer::wave_dynamic_length(std::span{wave}.first(14U)));
    wave[4] = 0xf8U;
    wave[5] = 0xffU;
    wave[6] = 0xffU;
    wave[7] = 0x7fU; // INT32_MAX - 7 overflows when Java adds the eight-byte header.
    EXPECT_FALSE(EmbeddedMediaAnalyzer::wave_dynamic_length(wave));
}

/// Verifies the native PNG parser uses Ghidra's inclusive 10 MiB chunk boundary before reading payload bytes.
TEST(EmbeddedMediaParserTest, MatchesGhidraPngMaximumChunkLength) {
    constexpr std::uint32_t maximum_chunk_size = 10U * 1024U * 1024U;
    EXPECT_TRUE(EmbeddedMediaAnalyzer::is_png_chunk_length_supported(maximum_chunk_size));
    EXPECT_FALSE(EmbeddedMediaAnalyzer::is_png_chunk_length_supported(maximum_chunk_size + 1U));
}

/// Verifies every positive media container, including interleaved MIDI chunks and program-endian AIFF forms.
TEST(EmbeddedMediaIntegrationTest, MatchesAllSupportedFixtureMedia) {
    auto context = load_fixture("embedded_media");
    context.options().embedded_media = true;
    context.options().create_analysis_bookmarks = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<EmbeddedMediaAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    const std::map<Address, std::pair<std::string, std::uint32_t>> expected{
        {0x140002040ULL, {"GIF-Image", 35U}},  {0x140002068ULL, {"GIF-Image", 35U}},
        {0x140002090ULL, {"PNG-Image", 68U}},  {0x140002100ULL, {"JPEG-Image", 1345U}},
        {0x140002648ULL, {"WAVE-Sound", 44U}}, {0x140002678ULL, {"MIDI-Score", 26U}},
        {0x140002698ULL, {"MIDI-Score", 48U}}, {0x1400026F0ULL, {"AU-Sound", 24U}},
        {0x140002710ULL, {"AIFF-Sound", 20U}}, {0x140002728ULL, {"AIFF-Sound", 20U}},
    };
    ASSERT_EQ(context.embedded_media().size(), expected.size());
    ASSERT_EQ(std::count_if(context.bookmarks().begin(), context.bookmarks().end(),
                            [](const Bookmark& bookmark) { return bookmark.category == "Embedded Media"; }),
              expected.size());
    for (const auto& media : context.embedded_media()) {
        const auto expected_media = expected.find(media.address);
        ASSERT_NE(expected_media, expected.end());
        EXPECT_EQ(media.type, expected_media->second.first);
        EXPECT_EQ(media.size, expected_media->second.second);
        EXPECT_TRUE(media.validated);
        EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
            return bookmark.address == media.address && bookmark.category == "Embedded Media";
        }));
    }
}

/// Verifies overlapping defined data remains intact and blocks partial media application across its range.
TEST(EmbeddedMediaIntegrationTest, DoesNotOverwriteExistingData) {
    auto context = load_fixture("embedded_media");
    ASSERT_TRUE(context.add_data(DataObject{0x140002050ULL, 1U, "existing"}));
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<EmbeddedMediaAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);
    EXPECT_EQ(std::count_if(context.embedded_media().begin(), context.embedded_media().end(),
                            [](const EmbeddedMediaRecord& media) { return media.address == 0x140002040ULL; }),
              0U);
    ASSERT_TRUE(context.data().contains(0x140002050ULL));
    EXPECT_EQ(context.data().at(0x140002050ULL).type, "existing");
}

} // namespace
} // namespace recode::analyzer::tests
