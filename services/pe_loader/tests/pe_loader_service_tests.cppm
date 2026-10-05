// Module purpose: This module verifies architecture metadata at the PE service boundary, where human-readable parser
// labels must become canonical language identifiers before project loading configures Sleigh or compiler-specific
// ABI processing.
module;

#include <gtest/gtest.h>

export module recode.service.pe_loader.tests.architecture;

import std;
import recode.core;
import recode.service.pe_loader;

/// Confirms an AMD64 PE display label maps to the canonical Windows x64 Sleigh language ID.
TEST(PeLoaderServiceArchitecture, UsesCoffMachineForCanonicalX64Language) {
    // The fixture's display string includes both vendor and architecture names, so this guards the enum-to-language
    // mapping against accidental string comparison with a shorter architecture token.
    recode::core::BinaryArtifact artifact;
    artifact.id = recode::core::ArtifactId{"pe-loader-architecture-fixture"};
    artifact.display_name = "PE loader architecture fixture";
    artifact.format = "pe";
    artifact.locator = PE_LOADER_TEST_FIXTURE;
    artifact.primary = true;

    recode::services::pe_loader::PeLoaderService service;
    const auto result = service.load(artifact, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    EXPECT_EQ(result->details.machine, "AMD64 / x86-64");
    EXPECT_EQ(result->architecture.language_id, "x86:LE:64:default");
    EXPECT_EQ(result->architecture.compiler_spec_id, "windows");
    EXPECT_EQ(result->architecture.pointer_size, 8U);
    EXPECT_FALSE(result->architecture.big_endian);
}
