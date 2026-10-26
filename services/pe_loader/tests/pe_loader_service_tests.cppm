// Module purpose: This module verifies PE service identities and architecture metadata at the parser boundary. It
// protects exact loaded-byte/memory-view fingerprints as well as human-readable machine labels that become canonical
// language identifiers before project loading configures Sleigh or compiler-specific ABI processing.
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

/// Verifies omitted artifact identity is filled from the exact immutable bytes retained by PE parsing.
TEST(PeLoaderServiceIdentity, DerivesMissingSourceIdentityFromExactPeBytes) {
    recode::services::pe_loader::PeLoaderService service;
    const auto image = service.open(PE_LOADER_TEST_FIXTURE);
    ASSERT_TRUE(image) << (image ? "" : image.error().message);
    const auto& source_bytes = (*image)->parsed_image().file_bytes();
    const auto expected_sha256 =
        recode::core::hypothesis_digest_hex(std::span<const std::uint8_t>{source_bytes});

    recode::core::BinaryArtifact artifact;
    artifact.id = recode::core::ArtifactId{"pe-loader-identity-fixture"};
    artifact.display_name = "PE loader identity fixture";
    artifact.format = "pe";
    artifact.locator = PE_LOADER_TEST_FIXTURE;
    artifact.primary = true;
    const auto result = service.load(artifact, {});

    ASSERT_TRUE(result) << (result ? "" : result.error().message);
    EXPECT_EQ(result->artifact.sha256, expected_sha256);
    EXPECT_EQ(result->artifact.byte_size, source_bytes.size());
}

/// Ensures an asserted artifact digest or byte count cannot silently describe different parsed PE bytes.
TEST(PeLoaderServiceIdentity, RejectsMismatchedCallerSuppliedSourceIdentity) {
    recode::core::BinaryArtifact artifact;
    artifact.id = recode::core::ArtifactId{"pe-loader-mismatched-identity-fixture"};
    artifact.display_name = "PE loader mismatched identity fixture";
    artifact.format = "pe";
    artifact.locator = PE_LOADER_TEST_FIXTURE;
    artifact.primary = true;

    recode::services::pe_loader::PeLoaderService service;
    artifact.sha256 = "caller-supplied-digest-does-not-match";
    const auto digest_mismatch = service.load(artifact, {});
    ASSERT_FALSE(digest_mismatch);
    EXPECT_EQ(digest_mismatch.error().code, recode::core::DiagnosticCode::conflict);

    artifact.sha256.clear();
    artifact.byte_size = 1U;
    const auto size_mismatch = service.load(artifact, {});
    ASSERT_FALSE(size_mismatch);
    EXPECT_EQ(size_mismatch.error().code, recode::core::DiagnosticCode::conflict);
}

/// Confirms section permissions distinguish exported data from executable exports at the canonical-symbol boundary.
TEST(PeLoaderServiceSymbols, MapsSectionPermissionsToFunctionAndDataSymbolKinds) {
    // The analyzer fixture exports both code and module data, allowing the loader contract to verify their kind
    // without relying on name prefixes or the consumer's later analysis heuristics.
    recode::core::BinaryArtifact artifact;
    artifact.id = recode::core::ArtifactId{"pe-loader-symbol-fixture"};
    artifact.display_name = "PE loader symbol fixture";
    artifact.format = "pe";
    artifact.locator = PE_LOADER_ANALYZER_FIXTURE;
    artifact.primary = true;

    recode::services::pe_loader::PeLoaderService service;
    const auto result = service.load(artifact, {});

    ASSERT_TRUE(result.has_value()) << result.error().message;
    const auto& symbols = result->exported_symbols;
    const auto data_symbol = std::ranges::find(symbols, "engine_state", &recode::core::Symbol::name);
    ASSERT_NE(data_symbol, symbols.end());
    EXPECT_EQ(data_symbol->kind, recode::core::SymbolKind::data);
    const auto function_symbol = std::ranges::find(symbols, "overloaded_sum", &recode::core::Symbol::name);
    ASSERT_NE(function_symbol, symbols.end());
    EXPECT_EQ(function_symbol->kind, recode::core::SymbolKind::function);
}

/// Verifies a PE memory fingerprint follows the exact loaded image and mapped-region view across opens.
TEST(PeLoaderServiceMemoryIdentity, FingerprintsSourceBytesAndMappingDeterministically) {
    recode::services::pe_loader::PeLoaderService service;
    const auto first = service.open(PE_LOADER_TEST_FIXTURE);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    const auto first_identity = (*first)->content_fingerprint();
    ASSERT_TRUE(first_identity) << (first_identity ? "" : first_identity.error().message);
    EXPECT_TRUE(first_identity->starts_with("pe-memory-view-sha256-v1-"));

    // Reopening identical bytes with identical defaults must produce the same semantic memory-view token.
    const auto repeated = service.open(PE_LOADER_TEST_FIXTURE);
    ASSERT_TRUE(repeated) << (repeated ? "" : repeated.error().message);
    const auto repeated_identity = (*repeated)->content_fingerprint();
    ASSERT_TRUE(repeated_identity) << (repeated_identity ? "" : repeated_identity.error().message);
    EXPECT_EQ(*repeated_identity, *first_identity);

    // A distinct valid binary must not reuse the first image's token even if both map the same architecture.
    const auto second = service.open(PE_LOADER_ANALYZER_FIXTURE);
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    const auto second_identity = (*second)->content_fingerprint();
    ASSERT_TRUE(second_identity) << (second_identity ? "" : second_identity.error().message);
    EXPECT_NE(*second_identity, *first_identity);
}

/// Confirms PE base-relocation metadata omits ABSOLUTE padding and reports each modeled fixup's real width.
TEST(PeLoaderServiceRelocations, OmitsPaddingAndPreservesKnownFieldWidths) {
    recode::services::pe_loader::PeLoaderService service;
    const auto image = service.open(PE_LOADER_TEST_FIXTURE);
    ASSERT_TRUE(image) << (image ? "" : image.error().message);

    recode::core::BinaryArtifact artifact;
    artifact.id = recode::core::ArtifactId{"pe-loader-relocation-fixture"};
    artifact.display_name = "PE loader relocation fixture";
    artifact.format = "pe";
    artifact.locator = PE_LOADER_TEST_FIXTURE;
    artifact.primary = true;
    const auto result = service.load(artifact, {});
    ASSERT_TRUE(result) << (result ? "" : result.error().message);

    std::size_t parser_entries{};
    std::size_t absolute_padding{};
    std::size_t modeled_fixups{};
    for (const auto& block : (*image)->parsed_image().relocations()) {
        for (const auto& entry : block.entries) {
            ++parser_entries;
            if (entry.type == 0U) {
                ++absolute_padding;
                continue;
            }
            ++modeled_fixups;
            const auto loaded = std::ranges::find_if(result->relocations, [&](const auto& relocation) {
                return relocation.target.offset == entry.target_va;
            });
            ASSERT_NE(loaded, result->relocations.end()) << "Missing effective PE relocation at RVA "
                                                        << entry.target_rva;
            EXPECT_EQ(loaded->type, "IMAGE_REL_BASED_" + std::to_string(entry.type));
            switch (entry.type) {
                case 1U:
                case 2U:
                case 4U:
                    EXPECT_EQ(loaded->width, 2U);
                    break;
                case 3U:
                    EXPECT_EQ(loaded->width, 4U);
                    break;
                case 10U:
                    EXPECT_EQ(loaded->width, 8U);
                    break;
                default:
                    EXPECT_EQ(loaded->width, 0U)
                        << "Machine-specific relocation width must remain explicitly unknown";
                    break;
            }
        }
    }

    EXPECT_GT(parser_entries, 0U);
    EXPECT_GT(absolute_padding, 0U);
    EXPECT_GT(modeled_fixups, 0U);
    EXPECT_EQ(result->relocations.size(), modeled_fixups);
    EXPECT_TRUE(std::ranges::none_of(result->relocations, [](const auto& relocation) {
        return relocation.type == "IMAGE_REL_BASED_0";
    }));
}
