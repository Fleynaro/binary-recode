// Module purpose: Validates runtime-patch artifacts preserve scoped type names and rewrite unqualified generated calls
// safely. It uses a dedicated temporary-directory owner so SDK and generated-file cleanup stays outside rendering
// assertions.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.runtime_patch_artifact;

import recode.runtime.rpc.tests;
import recode.runtime.rpc.tests.runtime_patch_test_directory;
import std;

namespace recode::runtime::rpc::tests {
namespace protocol = recode::runtime::rpc::protocol;
namespace core = recode::core;
namespace source = recode::runtime::rpc::service::source;
namespace debugger_dto = recode::runtime::rpc::debugger::dto;
namespace debugger_model = recode::core::debugger;
namespace http = recode::runtime::rpc::http;
namespace rpc_service = recode::runtime::rpc::service;

namespace {

/// Verifies migration creates the full read-only source executable workflow beside the runtime-patch project.
TEST(RuntimePatchArtifact, InitializesReadOnlySourceExecutableBuildAndBatchScript) {
    ScopedRuntimePatchTestDirectory project;
    const auto root = project.root();
    const auto sdk_source_root = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "sdk" / "patch";

    ASSERT_NO_THROW(rpc_service::RuntimePatchArtifactService::initialize_project(root, sdk_source_root));

    const auto recode_root = root / "recode";
    const auto build_root = recode_root / "build";
    const auto cmake_path = build_root / "CMakeLists.txt";
    const auto selection_config_path = build_root / "materialized_sources.json";
    const auto batch_path = build_root / "build_materialized_sources.bat";
    const auto materialized_target = recode_root / "sdk" / "patch" / "recode_materialized_sources.cmake";
    const auto entry_source = recode_root / "sdk" / "patch" / "recode_materialized_entry.cpp";

    ASSERT_TRUE(std::filesystem::is_regular_file(cmake_path));
    ASSERT_TRUE(std::filesystem::is_regular_file(selection_config_path));
    ASSERT_TRUE(std::filesystem::is_regular_file(batch_path));
    ASSERT_TRUE(std::filesystem::is_regular_file(materialized_target));
    ASSERT_TRUE(std::filesystem::is_regular_file(entry_source));

    std::ifstream cmake_input{cmake_path, std::ios::binary};
    std::string cmake_text{std::istreambuf_iterator<char>{cmake_input}, std::istreambuf_iterator<char>{}};
    constexpr std::string_view target_marker{"# ReCode managed read-only source executable"};
    const auto marker_position = cmake_text.find(target_marker);
    ASSERT_NE(marker_position, std::string::npos) << cmake_text;
    cmake_text.erase(marker_position, target_marker.size());
    {
        std::ofstream legacy_cmake_output{cmake_path, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(legacy_cmake_output) << cmake_path.string();
        legacy_cmake_output.write(cmake_text.data(), static_cast<std::streamsize>(cmake_text.size()));
    }

    // Re-initialize a template-era project that already contains the managed include but lacks its idempotence marker.
    ASSERT_NO_THROW(rpc_service::RuntimePatchArtifactService::initialize_project(root, sdk_source_root));
    std::ifstream upgraded_cmake_input{cmake_path, std::ios::binary};
    cmake_text.assign(std::istreambuf_iterator<char>{upgraded_cmake_input}, std::istreambuf_iterator<char>{});
    EXPECT_NE(cmake_text.find("RECODE_BUILD_READONLY_SOURCES_ONLY"), std::string::npos) << cmake_text;
    EXPECT_NE(cmake_text.find("recode_materialized_sources.cmake"), std::string::npos) << cmake_text;
    EXPECT_EQ(cmake_text.find("if(NOT RECODE_BUILD_READONLY_SOURCES_ONLY)",
                              cmake_text.find("if(NOT RECODE_BUILD_READONLY_SOURCES_ONLY)") + 1),
              std::string::npos)
        << cmake_text;
    EXPECT_EQ(
        cmake_text.find("recode_materialized_sources.cmake", cmake_text.find("recode_materialized_sources.cmake") + 1),
        std::string::npos)
        << cmake_text;

    {
        std::ifstream config_input{selection_config_path, std::ios::binary};
        const std::string config_text{std::istreambuf_iterator<char>{config_input}, std::istreambuf_iterator<char>{}};
        EXPECT_NE(config_text.find("\"mode\": \"selected\""), std::string::npos) << config_text;
        EXPECT_NE(config_text.find("\"includeAllHeaders\": true"), std::string::npos) << config_text;
        EXPECT_NE(config_text.find("\"pathRules\": ["), std::string::npos) << config_text;
        for (const auto path : {"functions/FUN_140001000/FUN_140001000.cpp",
                                "functions/FUN_140001070/FUN_140001070.cpp",
                                "functions/FUN_140001090/FUN_140001090.cpp",
                                "functions/FUN_140001150/FUN_140001150.cpp",
                                "functions/FUN_140001180/FUN_140001180.cpp",
                                "functions/FUN_1400011B0/FUN_1400011B0.cpp"})
            EXPECT_NE(config_text.find("\"path\": \"" + std::string{path} + "\", \"action\": \"include\""),
                      std::string::npos)
                << config_text;
        const std::string user_config{
            "{\n  \"mode\": \"types\",\n  \"includeAllHeaders\": true,\n  \"pathRules\": []\n}\n"};
        std::ofstream config_output{selection_config_path, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(config_output) << selection_config_path.string();
        config_output.write(user_config.data(), static_cast<std::streamsize>(user_config.size()));
    }

    std::ifstream target_input{materialized_target, std::ios::binary};
    const std::string target_text{std::istreambuf_iterator<char>{target_input}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(target_text.find("materialized_sources.json"), std::string::npos) << target_text;
    EXPECT_NE(target_text.find("fallback mode 'all'"), std::string::npos) << target_text;
    EXPECT_NE(target_text.find("^(all|types|selected)$"), std::string::npos) << target_text;
    EXPECT_NE(target_text.find("pathRules"), std::string::npos) << target_text;
    EXPECT_NE(target_text.find("types/*.h"), std::string::npos) << target_text;
    EXPECT_NE(target_text.find("materialized-${category}-headers"), std::string::npos) << target_text;
    EXPECT_NE(target_text.find("functions/*.h"), std::string::npos) << target_text;
    EXPECT_NE(target_text.find("ReCodeMaterializedHeaders"), std::string::npos) << target_text;
    EXPECT_NE(target_text.find("EXCLUDE_FROM_ALL TRUE"), std::string::npos) << target_text;
    EXPECT_EQ(target_text.find("RECODE_MATERIALIZED_TOOLCHAIN_GLOBALS"), std::string::npos) << target_text;
    EXPECT_EQ(target_text.find("materialized-global-storage"), std::string::npos) << target_text;
    EXPECT_EQ(target_text.find("toolchain_global"), std::string::npos) << target_text;
    EXPECT_EQ(target_text.find("global_declaration MATCHES"), std::string::npos) << target_text;

    std::ifstream preserved_config_input{selection_config_path, std::ios::binary};
    const std::string preserved_config_text{std::istreambuf_iterator<char>{preserved_config_input},
                                            std::istreambuf_iterator<char>{}};
    EXPECT_NE(preserved_config_text.find("\"mode\": \"types\""), std::string::npos)
        << preserved_config_text;

    std::ifstream batch_input{batch_path, std::ios::binary};
    const std::string batch_text{std::istreambuf_iterator<char>{batch_input}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(batch_text.find("BUILD_SOURCE=%~dp0."), std::string::npos) << batch_text;
    EXPECT_NE(batch_text.find("RECODE_BUILD_READONLY_SOURCES_ONLY=ON"), std::string::npos) << batch_text;
    EXPECT_NE(batch_text.find("ReCodeMaterializedSources"), std::string::npos) << batch_text;
}

/// Verifies patch rewriting preserves a qualified PDB type even when a binary function has the same basename.
TEST(RuntimePatchArtifact, PreservesNamespacedTypesAndRewritesUnqualifiedFunctionCalls) {
    ScopedRuntimePatchTestDirectory project;
    const auto root = project.root();
    const auto recode_root = root / "recode";
    const auto function_directory = recode_root / "functions" / "FUN_140001320";
    const auto type_directory = recode_root / "types";
    std::error_code filesystem_error;
    std::filesystem::create_directories(function_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    std::filesystem::create_directories(type_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    const auto type_header = type_directory / "pdb_imported.h";
    {
        std::ofstream output{type_header, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(output) << type_header.string();
        output << "namespace engine { struct Ped { int health; }; }\n";
    }
    const auto function_header = function_directory / "FUN_140001320.h";
    {
        std::ofstream output{function_header, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(output) << function_header.string();
        output << "#pragma once\n#include \"types/pdb_imported.h\"\n"
                  "namespace engine { struct Ped; }\nint4 Ped();\n"
                  "int4 __cdecl snapshot_damage(engine::Ped* param_1);\n";
    }

    rpc_service::RuntimePatchFunctionSource function{
        .function_name = "snapshot_damage",
        .function_stem = "FUN_140001320",
        .canonical_header_relative_path = "functions/FUN_140001320/FUN_140001320.h",
        .canonical_source_relative_path = "functions/FUN_140001320/FUN_140001320.cpp",
        .canonical_source = "#include \"FUN_140001320.h\"\n"
                            "int4 __cdecl snapshot_damage(engine::Ped* param_1) {\n"
                            "    if (param_1 == (engine::Ped*)0) return 0;\n"
                            "    return Ped();\n"
                            "}\n",
        .canonical_header_source = "#pragma once\n#include \"types/pdb_imported.h\"\n"
                                   "int4 __cdecl snapshot_damage(engine::Ped* param_1);\n",
        .editable_relative_directory = "functions/FUN_140001320/build",
        .entry_address = 0x140001320ULL,
        .preferred_image_base = 0x140000000ULL,
        .module_name = "pdb-type-fixture.exe",
        .relative_entry = "4896",
        .prototype_fingerprint = "pdb-type-fixture-prototype",
        .return_type = "int4",
        .parameter_names = {"param_1"},
        .function_addresses = {{"Ped", 0x140001ed0ULL}},
    };
    const auto sdk_source_root = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "sdk" / "patch";
    const auto created = rpc_service::RuntimePatchArtifactService::edit_function(
        function, root, sdk_source_root, rpc_service::RuntimePatchImplementation::replacement);
    ASSERT_EQ(created.at("status").string(), "created") << created.stringify();

    const auto editable_path = std::filesystem::path{created.at("sourcePath").string()};
    const auto editable_header_path = std::filesystem::path{created.at("headerPath").string()};
    std::ifstream input{editable_path, std::ios::binary};
    ASSERT_TRUE(input) << editable_path.string();
    const std::string editable_source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(editable_source.find("engine::Ped* param_1"), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("(engine::Ped*)0"), std::string::npos) << editable_source;
    EXPECT_EQ(editable_source.find("engine::Ped_*"), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("function_reference<decltype(&Ped)>"), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("return Ped_();"), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("#include \"FUN_140001320.h\""), std::string::npos) << editable_source;
    EXPECT_TRUE(created.at("createdHeader").boolean());
    std::ifstream header_input{editable_header_path, std::ios::binary};
    ASSERT_TRUE(header_input) << editable_header_path.string();
    const std::string editable_header{std::istreambuf_iterator<char>{header_input}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(editable_header.find("snapshot_damage(engine::Ped* param_1)"), std::string::npos) << editable_header;
}
} // namespace
} // namespace recode::runtime::rpc::tests
