// Module purpose: Validates runtime-patch artifacts preserve scoped type names and rewrite unqualified generated calls safely.
// It uses a dedicated temporary-directory owner so SDK and generated-file cleanup stays outside rendering assertions.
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
    const std::string editable_header{std::istreambuf_iterator<char>{header_input},
                                      std::istreambuf_iterator<char>{}};
    EXPECT_NE(editable_header.find("snapshot_damage(engine::Ped* param_1)"), std::string::npos) << editable_header;
}
} // namespace
} // namespace recode::runtime::rpc::tests
