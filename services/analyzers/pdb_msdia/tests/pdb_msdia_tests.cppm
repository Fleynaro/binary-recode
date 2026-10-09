module;

#include <gtest/gtest.h>

export module analyzer_pdb_msdia_tests;

import analyzer_pdb_msdia;
import pe_loader;
import std;

namespace {

/// Returns the checked-in DIA fixture path.
[[nodiscard]] std::filesystem::path fixture_path() {
    return std::filesystem::path(ANALYZER_FIXTURE_DIR) / "pdb_msdia" / "tests" / "data" / "test_pdb_msdia.pdb";
}

/// Returns the executable whose CodeView identity belongs to the checked-in DIA PDB.
/// @return Absolute fixture PE path, independent of the test process working directory.
[[nodiscard]] std::filesystem::path fixture_executable_path() {
    return std::filesystem::path(ANALYZER_FIXTURE_DIR) / "pdb_msdia" / "tests" / "data" / "test_pdb_msdia.exe";
}

} // namespace

/// Verifies the real Windows DIA boundary enumerates hardcoded fixture symbols.
TEST(PdbMsdia, OpensThroughDiaProvider) {
#ifdef _WIN32
    const auto image = pe::PeLoader::load_file(fixture_executable_path());
    ASSERT_TRUE(image) << (image ? "" : image.error().message);
    const auto session = recode::pdb::msdia::MsdiaSession::open(fixture_path(), image->debug_entries());
    if (!session) {
        // Windows without the registered DIA COM class must report the
        // provider boundary rather than silently substituting another parser.
        if (session.error().message.find("0x80040154") != std::string::npos)
            GTEST_SKIP() << "Microsoft DIA COM class is not registered on this Windows host";
        FAIL() << session.error().message;
    }
    const auto function = std::find_if(session->symbols().begin(), session->symbols().end(),
                                       [](const auto& symbol) { return symbol.name == "pdb_msdia_compute"; });
    ASSERT_NE(function, session->symbols().end());
    EXPECT_TRUE(function->function);
    EXPECT_EQ(function->virtual_address, 0x140001000ULL);
#else
    EXPECT_FALSE(recode::pdb::msdia::MsdiaSession::platform_supported());
#endif
}

/// Verifies DIA's validated load rejects a PDB whose identity belongs to a different loaded PE before enumeration.
TEST(PdbMsdia, RejectsPdbForDifferentPeIdentity) {
#ifdef _WIN32
    const auto image = pe::PeLoader::load_file(fixture_executable_path());
    ASSERT_TRUE(image) << (image ? "" : image.error().message);
    const auto mismatched_pdb =
        std::filesystem::path(ANALYZER_FIXTURE_DIR) / "pdb_universal" / "tests" / "data" /
        "test_pdb_universal.pdb";
    const auto session = recode::pdb::msdia::MsdiaSession::open(mismatched_pdb, image->debug_entries());
    if (!session && session.error().message.find("0x80040154") != std::string::npos) {
        // Keep Windows hosts without an activated DIA COM class as an explicit provider-boundary skip.
        GTEST_SKIP() << "Microsoft DIA COM class is not registered on this Windows host";
    }
    EXPECT_FALSE(session);
    if (!session)
        EXPECT_NE(session.error().message.find("loadAndValidateDataFromPdb"), std::string::npos);
#else
    EXPECT_FALSE(recode::pdb::msdia::MsdiaSession::platform_supported());
#endif
}

/// Verifies non-Windows builds report a provider error instead of pretending to parse DIA records.
TEST(PdbMsdia, ReportsPlatformBoundary) {
#ifndef _WIN32
    const auto session = recode::pdb::msdia::MsdiaSession::open(fixture_path(), {});
    ASSERT_FALSE(session);
    EXPECT_NE(session.error().message.find("requires Windows"), std::string::npos);
#else
    EXPECT_TRUE(recode::pdb::msdia::MsdiaSession::platform_supported());
#endif
}
