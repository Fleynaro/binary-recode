module;
#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.backend_source_rpc_architecture;

import std;

namespace recode::runtime::rpc::tests {
namespace {

/// Keeps source RPC transport adapters from taking direct ownership of storage, SQL, or generated-file writes.
TEST(BackendSourceRpcArchitecture, UsesRuntimeProvidersForStorageAndPublication) {
    const auto rpc_directory = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "runtime" / "rpc";
    ASSERT_TRUE(std::filesystem::is_directory(rpc_directory)) << rpc_directory.string();

    constexpr std::array forbidden_patterns{
        std::string_view{"import recode.runtime.storage"},
        std::string_view{"import recode.runtime.decompilation_index"},
        std::string_view{"dependency_index()"},
        std::string_view{"GeneratedSourceFilePublisher"},
        std::string_view{"GeneratedSourceRepository::remove_generated_file"},
        std::string_view{"GeneratedSourceRepository::remove_stale_files"},
        std::string_view{"GeneratedSourceRepository::global_shard_index_from_path"},
        std::string_view{"std::ofstream"},
        std::string_view{"std::filesystem::remove("},
        std::string_view{"std::filesystem::remove_all("},
        std::string_view{"std::filesystem::create_directories("},
        std::string_view{"query->function_"},
        std::string_view{"query->data_type"},
        std::string_view{"query->symbol_"},
        std::string_view{"query->references_"},
        std::string_view{"query->generated_source_file"},
    };

    std::size_t inspected_partitions{};
    for (const auto& entry : std::filesystem::directory_iterator{rpc_directory}) {
        const auto filename = entry.path().filename().string();
        if (!entry.is_regular_file() || !filename.starts_with("backend_source_rpc_") ||
            entry.path().extension() != ".cppm")
            continue;

        std::ifstream input{entry.path(), std::ios::binary};
        ASSERT_TRUE(input.is_open()) << entry.path().string();
        const std::string source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
        ++inspected_partitions;
        for (const auto pattern : forbidden_patterns)
            EXPECT_EQ(source.find(pattern), std::string::npos)
                << entry.path().filename().string() << " contains forbidden direct dependency/call: " << pattern;
    }
    EXPECT_GT(inspected_partitions, 0U);
}

/// Keeps structure-method collection's indexed ownership reads behind the runtime provider boundary.
TEST(BackendSourceRpcArchitecture, StructureGroupingDelegatesOwnerCaptureToRuntime) {
    const auto source_path = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "runtime" / "rpc" /
                             "backend_source_rpc_structure.cppm";
    std::ifstream input{source_path, std::ios::binary};
    ASSERT_TRUE(input.is_open()) << source_path.string();
    const std::string source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};

    EXPECT_NE(source.find("capture_structure_method_file_owners"), std::string::npos);
    EXPECT_EQ(source.find("generated_source_member_owners"), std::string::npos);
    EXPECT_EQ(source.find("generated_source_files_by_identity"), std::string::npos);
}

/// Keeps selected implementation-line ownership on persisted generated source-map metadata.
TEST(BackendSourceRpcArchitecture, ImplementationLineOwnerLookupDoesNotScanGeneratedCpp) {
    const auto source_path = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "runtime" / "rpc" /
                             "backend_source_rpc_mapping.cppm";
    std::ifstream input{source_path, std::ios::binary};
    ASSERT_TRUE(input.is_open()) << source_path.string();
    const std::string source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};

    EXPECT_NE(source.find("source_map_function_owners_for_lines"), std::string::npos);
    EXPECT_EQ(source.find("functions_covering_source_lines"), std::string::npos);
    EXPECT_EQ(source.find("source.map.generated_file_line_owner_selection"), std::string::npos);
}

/// Keeps switch-table slot proof and Listing-tail eligibility in the deterministic MASM materialization service.
TEST(BackendSourceRpcArchitecture, MasmSwitchTablePolicyDelegatesToMaterializationService) {
    const auto source_path = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "runtime" / "rpc" /
                             "backend_source_rpc_masm.cppm";
    std::ifstream input{source_path, std::ios::binary};
    ASSERT_TRUE(input.is_open()) << source_path.string();
    const std::string source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};

    EXPECT_NE(source.find("resolve_switch_table_slots"), std::string::npos);
    EXPECT_NE(source.find("capture_switch_table_case_body"), std::string::npos);
    EXPECT_NE(source.find("address_taken_code_target_listing_has_terminal"), std::string::npos);
    EXPECT_NE(source.find("address_taken_code_target_listing_matches_decoded_prefix"), std::string::npos);
    EXPECT_EQ(source.find("const auto rva = masm::read_little_endian_dword"), std::string::npos);
}

/// Keeps invalid persisted Listing instructions recoverable from the original image instead of emitting UNKNOWN.
TEST(BackendSourceRpcArchitecture, MasmUnknownListingInstructionsAreRedecodedFromImageBytes) {
    const auto source_path = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "runtime" / "rpc" /
                             "backend_source_rpc_masm.cppm";
    std::ifstream input{source_path, std::ios::binary};
    ASSERT_TRUE(input.is_open()) << source_path.string();
    const std::string source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};

    EXPECT_NE(source.find("has_unknown_masm_instruction_text"), std::string::npos);
    EXPECT_NE(source.find("decode_unknown_masm_instruction"), std::string::npos);
    EXPECT_NE(source.find("provider.read_project_memory"), std::string::npos);
    EXPECT_NE(source.find("provider.decode_instruction"), std::string::npos);
    EXPECT_NE(source.find("unknown_instruction_redecoded"), std::string::npos);
    EXPECT_EQ(source.find("0x140010ffd"), std::string::npos);
}

/// Keeps indexed reference paging and range probes behind the runtime MASM provider.
TEST(BackendSourceRpcArchitecture, MasmReferenceRangeReadsUseRuntimeProvider) {
    const auto source_path = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "runtime" / "rpc" /
                             "backend_source_rpc_masm.cppm";
    std::ifstream input{source_path, std::ios::binary};
    ASSERT_TRUE(input.is_open()) << source_path.string();
    const std::string source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};

    EXPECT_NE(source.find("capture_masm_references_in_range"), std::string::npos);
    EXPECT_NE(source.find("has_masm_references_in_range"), std::string::npos);
    EXPECT_NE(source.find("attach_instruction_references"), std::string::npos);
    EXPECT_EQ(source.find("local_function_link_name"), std::string::npos);
    EXPECT_EQ(source.find("unresolved_function_stubs"), std::string::npos);
    EXPECT_EQ(source.find("references_from_range_page_checked"), std::string::npos);
}

/// Keeps copied-memory relocation recognition, conflict handling, and overlap policy in the materialization service.
TEST(BackendSourceRpcArchitecture, MasmMemoryCopyRelocationPolicyDelegatesToService) {
    const auto source_path = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "runtime" / "rpc" /
                             "backend_source_rpc_masm.cppm";
    std::ifstream input{source_path, std::ios::binary};
    ASSERT_TRUE(input.is_open()) << source_path.string();
    const std::string source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};

    EXPECT_NE(source.find("plan_memory_copy_relocations"), std::string::npos);
    EXPECT_EQ(source.find("match_reference_field_encoding"), std::string::npos);
    EXPECT_EQ(source.find("masm::read_little_endian_dword"), std::string::npos);
    EXPECT_EQ(source.find("edge.location_kind == core::ReferenceLocationKind::offset_memory"),
              std::string::npos);
}

} // namespace
} // namespace recode::runtime::rpc::tests
