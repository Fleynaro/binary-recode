module;

#include <gtest/gtest.h>

export module embedded_media_tests;

import analyzer_embedded_media;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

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
