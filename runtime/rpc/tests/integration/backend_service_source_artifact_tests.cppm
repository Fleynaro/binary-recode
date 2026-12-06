// Module purpose: Covers generated headers, runtime-patch artifacts, type dependencies, and primitive aliases.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.source_artifact_integration_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.core;
import recode.core.debugger;
import recode.core.pcode_opcode;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.observability.telemetry;
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace {
namespace telemetry = recode::observability::telemetry;

/// Exercises real indexed section capture, MASM rendering, and atomic artifact publication through the durable queue.
TEST_F(BackendServiceIntegrationTest, MaterializesStandaloneMasmDataSections) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    static_cast<void>(wait_for_generated_source_tree());

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    const auto asm_directory = project_root_ / "recode" / "asm";
    std::filesystem::path artifact_path;
    std::string assembly;
    do {
        if (std::filesystem::is_directory(asm_directory)) {
            for (const auto& entry : std::filesystem::directory_iterator{asm_directory}) {
                if (entry.is_regular_file() && entry.path().filename() == "data.asm") {
                    artifact_path = entry.path();
                    std::ifstream artifact{artifact_path, std::ios::binary};
                    if (artifact)
                        assembly.assign(std::istreambuf_iterator<char>{artifact},
                                        std::istreambuf_iterator<char>{});
                    if (assembly.find("engine_state") != std::string::npos)
                        break;
                }
            }
        }
        if ((!artifact_path.empty() && assembly.find("engine_state") != std::string::npos) ||
            std::chrono::steady_clock::now() >= deadline)
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    } while (true);
    ASSERT_FALSE(artifact_path.empty()) << "Background source-tree generation published no data-section artifact";
    ASSERT_NE(assembly.find("engine_state"), std::string::npos)
        << "The finalized data-section artifact omitted the fixture global after global-source publication.\n"
        << artifact_path.string() << "\n"
        << assembly;
    EXPECT_NE(assembly.find("OPTION CASEMAP:NONE"), std::string::npos) << artifact_path.string();
    EXPECT_NE(assembly.find("END\n"), std::string::npos) << artifact_path.string();
    EXPECT_EQ(assembly.find("INCLUDE "), std::string::npos) << artifact_path.string();
    EXPECT_EQ(assembly.find("PUBLIC __imp_"), std::string::npos) << artifact_path.string();
}

/// Verifies generated layout members expose the same fully qualified C++ name for declaration and definition files.
TEST_F(BackendServiceIntegrationTest, GeneratedFunctionLayoutDisplaysItsQualifiedCppName) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const std::array<std::string_view, 1> pdb_targets{"engine::Asset::Asset"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("engine::Asset::Asset");
    const auto function_metadata = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(function_metadata.at("namespace").string(), "engine::Asset") << function_metadata.stringify();
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto source_tree = wait_for_function_source_files(function_id);
    for (const auto [role, file_kind] :
         {std::pair{std::string_view{"declaration"}, std::string_view{"header"}},
          std::pair{std::string_view{"definition"}, std::string_view{"implementation"}}}) {
        const auto file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
            return candidate.at("kind").string() == file_kind &&
                   source_file_has_member(candidate, "function", function_id, role);
        });
        ASSERT_NE(file, source_tree.at("files").array().end()) << source_tree.stringify();
        const auto layout = service().handle(
            "source/file/get", object({{"relativePath", file->at("relativePath").string()}}));
        const auto member = std::ranges::find_if(layout.at("members").array(), [&](const auto& candidate) {
            return candidate.at("entityKind").string() == "function" &&
                   candidate.at("entityId").string() == function_id && candidate.at("role").string() == role;
        });
        ASSERT_NE(member, layout.at("members").array().end()) << layout.stringify();
        ASSERT_NE(member->find("displayName"), nullptr) << layout.stringify();
        EXPECT_NE(member->at("displayName").string(), function_id) << layout.stringify();
        EXPECT_NE(member->at("displayName").string().find("::"), std::string::npos)
            << layout.stringify() << function_metadata.stringify();
        EXPECT_TRUE(member->at("displayName").string().ends_with("::Asset"))
            << layout.stringify() << function_metadata.stringify();
    }
}

/// Verifies real caller/callee artifacts keep root-relative includes and emit a compilable unknown-convention header.
TEST_F(BackendServiceIntegrationTest, GeneratedCallerAndCalleeHeadersOmitUnknownCallingConvention) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto caller_entry = fixture_function_entry("mutual_beta");
    const auto callee_entry = fixture_function_entry("mutual_alpha");
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("entry").string() == caller_entry;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "PDB-named caller is not projected";
    const auto callee = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("entry").string() == callee_entry;
    });
    ASSERT_NE(callee, snapshot.at("functions").array().end()) << "PDB-named callee is not projected";
    const auto caller_function_id = function->at("id").string();
    const auto callee_function_id = callee->at("id").string();
    // Project analysis may have admitted a background presentation before this test starts. Materialize the callee
    // declaration and refresh only this caller so the assertion observes the current dependency graph.
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", callee_function_id}})));
    static_cast<void>(wait_for_function_source_files(callee_function_id));
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", caller_function_id}})));
    const auto source_tree = wait_for_function_source_files(caller_function_id);
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "implementation" && source_file_has_member(candidate, "function", function->at("id").string(), "definition");
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end()) << "generated caller source is missing";
    std::ifstream file(source_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(file) << "Unable to read generated caller source";
    const std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const auto caller_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "header" && source_file_has_member(candidate, "function", function->at("id").string(), "declaration");
    });
    ASSERT_NE(caller_header, source_tree.at("files").array().end()) << "generated caller header is missing";
    EXPECT_NE(source.find(std::format("#include \"{}\"", caller_header->at("relativePath").string())),
              std::string::npos)
        << source;
    EXPECT_EQ(source.find("../"), std::string::npos) << source;

    const auto callee_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "header" && source_file_has_member(candidate, "function", callee->at("id").string(), "declaration");
    });
    ASSERT_NE(callee_header, source_tree.at("files").array().end()) << "generated callee header is missing";
    EXPECT_NE(source.find(std::format("#include \"{}\"", callee_header->at("relativePath").string())),
              std::string::npos)
        << source;
    std::ifstream header_file(callee_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(header_file) << "Unable to read generated callee header";
    const std::string header((std::istreambuf_iterator<char>(header_file)), std::istreambuf_iterator<char>());
    EXPECT_NE(header.find(callee->at("name").string() + "("), std::string::npos) << header;
    EXPECT_EQ(header.find(" default "), std::string::npos) << header;
}

/// Verifies Edit Function uses a prepared selected-function artifact without building the project-wide source tree,
/// and Create Tests remains backend-owned, uses this checkout's SDK, and preserves callback/global behavior. It
/// imports the selected PDB procedure first so generated paths use its canonical name instead of a PE-seed fallback.
TEST_F(BackendServiceIntegrationTest, RuntimePatchArtifactRpcCreatesCallbackSourceAndSnapshotAdapter) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const std::array<std::string_view, 1> pdb_targets{"update_entity"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("update_entity");
    // Runtime-patch editing consumes the canonical generated file. Prepare only this function through the normal
    // asynchronous source queue, then verify the editor RPC itself does not scan/materialize the whole source tree.
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    static_cast<void>(wait_for_function_source_files(function_id));
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto function_name = function.at("name").string();
    const auto function_test_directory = test_directory_for_function(function_id);
    const auto function_directory = function_test_directory.parent_path().parent_path();
    const auto build_directory = function_directory / "build";
    const auto generated_stem = function_directory.filename().string();
    const auto generated_source = build_directory / (generated_stem + ".cpp");
    const auto canonical_source = function_directory / (generated_stem + ".cpp");
    ASSERT_TRUE(std::filesystem::exists(canonical_source)) << canonical_source.string();
    const auto canonical_layout = service().handle(
        "source/file/get", object({{"relativePath", canonical_source.lexically_relative(project_root_ / "recode")
                                                        .generic_string()}}));
    {
        std::ifstream canonical_file{canonical_source, std::ios::binary};
        ASSERT_TRUE(canonical_file) << canonical_source.string();
        const std::string canonical_text{std::istreambuf_iterator<char>{canonical_file},
                                         std::istreambuf_iterator<char>{}};
        const auto marker = "// <recode-function id=\"" + function_id + "\">";
        const auto marker_position = canonical_text.find(marker);
        ASSERT_NE(marker_position, std::string::npos) << canonical_text;
        ASSERT_NE(canonical_text.find("// </recode-function>", marker_position + marker.size()),
                  std::string::npos)
            << "The regenerated implementation file is missing its closing function marker. "
            << "layout=" << canonical_layout.stringify() << "\nsource=" << canonical_text;
    }

    JsonValue selection;
    {
        telemetry::SpanCaptureScope captured_spans;
        try {
            selection = service().handle("runtimePatch/editFunction", object({{"functionId", function_id}}));
        } catch (const std::exception& error) {
            std::ifstream canonical_file{canonical_source, std::ios::binary};
            const std::string current_source{std::istreambuf_iterator<char>{canonical_file},
                                             std::istreambuf_iterator<char>{}};
            const auto file_tasks = service().handle(
                "taskQueue/list", object({{"taskKind", "regenerate_source_file"}, {"status", "all"},
                                          {"query", canonical_layout.at("fileId")}, {"limit", std::int64_t{20}}}));
            FAIL() << "Runtime-patch source selection failed: " << error.what() << "\ncurrent source="
                   << current_source << "\nsource-file tasks=" << file_tasks.stringify();
            return;
        }
        const auto source_tree_span_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "source.tree";
        });
        const auto targeted_refresh_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "source.function.refresh.enqueue";
        });
        // The editor may enqueue a selected-function refresh, but must never synchronously build the full inventory.
        EXPECT_EQ(source_tree_span_count, 0U);
        EXPECT_EQ(targeted_refresh_count, 1U);
    }
    const auto selection_status = selection.at("status").string();
    ASSERT_TRUE(selection_status == "implementation-required" || selection_status == "existing")
        << selection.stringify();
    EXPECT_FALSE(selection.at("createdSource").boolean());

    const auto edit = service().handle("runtimePatch/editFunction",
                                       object({{"functionId", function_id}, {"implementation", "replacement"}}));
    const auto edit_status = edit.at("status").string();
    ASSERT_TRUE(edit_status == "created" || edit_status == "existing") << edit.stringify();
    EXPECT_EQ(edit.at("createdSource").boolean(), edit_status == "created");
    const auto editable_path = std::filesystem::path{edit.at("sourcePath").string()};
    const auto editable_header_path = std::filesystem::path{edit.at("headerPath").string()};
    EXPECT_EQ(editable_header_path, build_directory / (generated_stem + ".h"));
    EXPECT_EQ(edit.at("createdHeader").boolean(), edit_status == "created");
    std::ifstream editable_file{editable_path, std::ios::binary};
    ASSERT_TRUE(editable_file) << editable_path.string();
    const std::string editable_source{std::istreambuf_iterator<char>{editable_file}, std::istreambuf_iterator<char>{}};
    // Generated paths follow the stable entry-based stem even when the body exposes a PDB-backed source name.
    EXPECT_EQ(editable_path, generated_source);
    // Preserve both vtable calls as indirect calls; the typed displacement reflects the current native body facts.
    EXPECT_NE(editable_source.find("iVar1 ="), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("reinterpret_cast<int4 (*)(engine::Entity_*,uint8)>"), std::string::npos)
        << editable_source;
    EXPECT_NE(editable_source.find("pcVar2 ="), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("reinterpret_cast<undefined8 (*)(engine::Entity_*)>"), std::string::npos)
        << editable_source;
    EXPECT_NE(editable_source.find("*(int8 *)param_1 + 8"), std::string::npos)
        << editable_source;
    EXPECT_EQ(editable_source.find("invoke_indirect_call"), std::string::npos) << editable_source;
    EXPECT_EQ(editable_source.find("recode_snapshot_call_args"), std::string::npos) << editable_source;
    // The source map resolves the exported semantic global to its address, and the editable copy routes both uses
    // through one typed SDK reference alias.
    EXPECT_NE(editable_source.find("engine_state_reference.get() = engine_state_reference.get() ^ (int4)*pcVar2;"),
              std::string::npos)
        << editable_source;
    EXPECT_EQ(editable_source.find("recode_global_reference_0"), std::string::npos) << editable_source;
    EXPECT_EQ(editable_source.find("recode_materialized_assignment_detail"), std::string::npos) << editable_source;
    EXPECT_EQ(editable_source.find("DAT_"), std::string::npos) << editable_source;
    std::ifstream editable_header_file{editable_header_path, std::ios::binary};
    ASSERT_TRUE(editable_header_file) << editable_header_path.string();
    const std::string editable_header{std::istreambuf_iterator<char>{editable_header_file},
                                      std::istreambuf_iterator<char>{}};
    EXPECT_NE(editable_header.find(function_name + "("), std::string::npos) << editable_header;

    const auto user_marker = std::string{"// preserved user edit"};
    {
        std::ofstream user_edit{editable_path, std::ios::binary | std::ios::app};
        ASSERT_TRUE(user_edit);
        user_edit << "\n" << user_marker << "\n";
    }
    const auto reused = service().handle("runtimePatch/editFunction",
                                         object({{"functionId", function_id}, {"implementation", "hook-only"}}));
    EXPECT_EQ(reused.at("status").string(), "existing") << reused.stringify();
    EXPECT_FALSE(reused.at("createdSource").boolean());
    {
        std::ifstream preserved_file{editable_path, std::ios::binary};
        ASSERT_TRUE(preserved_file);
        const std::string preserved{std::istreambuf_iterator<char>{preserved_file}, std::istreambuf_iterator<char>{}};
        EXPECT_NE(preserved.find(user_marker), std::string::npos);
    }

    const auto tests = service().handle("runtimePatch/createTests", object({{"functionId", function_id}}));
    ASSERT_TRUE(tests.at("adapterPath").is_string()) << tests.stringify();
    ASSERT_TRUE(tests.at("runnerPath").is_string()) << tests.stringify();
    EXPECT_FALSE(tests.at("createdSource").boolean());
    EXPECT_TRUE(tests.at("createdAdapter").boolean() ||
                std::filesystem::is_regular_file(tests.at("adapterPath").string()))
        << tests.stringify();
    const auto adapter_path = std::filesystem::path{tests.at("adapterPath").string()};
    const auto runner_path = std::filesystem::path{tests.at("runnerPath").string()};
    // The adapter filename is keyed by the stable entry-based function stem, while its module calls the canonical name.
    EXPECT_EQ(adapter_path, build_directory / "tests" / (function_directory.filename().string() + "_snapshot_tests.cppm"));
    EXPECT_EQ(runner_path, build_directory / "tests" / (function_directory.filename().string() + "_snapshot_runner.cppm"));
    EXPECT_TRUE(std::filesystem::is_directory(build_directory / "tests" / "snapshots"));
    std::ifstream adapter_file{adapter_path, std::ios::binary};
    ASSERT_TRUE(adapter_file) << adapter_path.string();
    const std::string adapter{std::istreambuf_iterator<char>{adapter_file}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(adapter.find("import recode.generated.snapshot_runner." + function_directory.filename().string()),
              std::string::npos);
    EXPECT_EQ(adapter.find("canonical_header_relative_path"), std::string::npos);
    std::ifstream runner_file{runner_path, std::ios::binary};
    ASSERT_TRUE(runner_file) << runner_path.string();
    const std::string runner{std::istreambuf_iterator<char>{runner_file}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(runner.find("import recode.patch.snapshot_test_runtime;"), std::string::npos);
    EXPECT_NE(runner.find("run_all_snapshots<recode_snapshot_target>"), std::string::npos);
    EXPECT_TRUE(std::filesystem::is_regular_file(runner_path));

    // Rebuilding generated siblings must leave nested developer-owned sources and test adapters intact.
    static_cast<void>(service().handle("source/tree", object({})));
    EXPECT_TRUE(std::filesystem::is_regular_file(editable_path))
        << "Publishing generated siblings must preserve the editable function implementation.";
    EXPECT_TRUE(std::filesystem::is_regular_file(adapter_path))
        << "Publishing generated siblings must preserve the snapshot test adapter.";
    EXPECT_TRUE(std::filesystem::is_regular_file(runner_path))
        << "Publishing generated siblings must preserve the snapshot test runner.";

    const auto expected_sdk = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "sdk" / "patch" / "VERSION";
    const auto copied_sdk = project_root_ / "recode" / "sdk" / "patch" / "VERSION";
    std::ifstream expected_version_file{expected_sdk, std::ios::binary};
    std::ifstream copied_version_file{copied_sdk, std::ios::binary};
    ASSERT_TRUE(expected_version_file) << expected_sdk.string();
    ASSERT_TRUE(copied_version_file) << copied_sdk.string();
    const std::string expected_version{std::istreambuf_iterator<char>{expected_version_file},
                                       std::istreambuf_iterator<char>{}};
    const std::string copied_version{std::istreambuf_iterator<char>{copied_version_file},
                                     std::istreambuf_iterator<char>{}};
    EXPECT_EQ(copied_version, expected_version);
}

/// Verifies a recursive call is mapped to its own stable function identity and replaced by an SDK reference.
TEST_F(BackendServiceIntegrationTest, RuntimePatchArtifactRpcRewritesRecursiveSelfCalls) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const std::array<std::string_view, 1> pdb_targets{"recursive_score"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("recursive_score");
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    static_cast<void>(wait_for_function_source_files(function_id));

    const auto edit = service().handle("runtimePatch/editFunction",
                                       object({{"functionId", function_id}, {"implementation", "replacement"}}));
    const auto editable_path = std::filesystem::path{edit.at("sourcePath").string()};
    std::ifstream editable_file{editable_path, std::ios::binary};
    ASSERT_TRUE(editable_file) << editable_path.string();
    const std::string editable_source{std::istreambuf_iterator<char>{editable_file},
                                      std::istreambuf_iterator<char>{}};

    EXPECT_NE(editable_source.find("function_reference<"), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("recursive_score_reference("), std::string::npos) << editable_source;
    EXPECT_EQ(editable_source.find("recursive_score(param_1"), std::string::npos) << editable_source;
}

/// Verifies a namespaced constructor call is replaced as one token range and a markup-free PDB vftable is mapped by
/// its resolved address-backed global identity before Edit Source emits Patch SDK references.
TEST_F(BackendServiceIntegrationTest, RuntimePatchArtifactRpcRewritesConstructorAndVtableGlobal) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const std::array<std::string_view, 2> pdb_targets{"engine::Ped::Ped", "engine::Entity::Entity"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("engine::Ped::Ped");
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto source_tree = wait_for_function_source_files(function_id);
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "implementation" &&
               source_file_has_member(candidate, "function", function_id, "definition");
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end()) << source_tree.stringify();
    const auto source_map = service().handle(
        "source/map", object({{"documentPath", source_file->at("relativePath").string()}}));
    ASSERT_TRUE(std::ranges::any_of(source_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "function" &&
               entry.at("name").string() == "engine::Entity::Entity";
    })) << source_map.stringify();
    ASSERT_TRUE(std::ranges::any_of(source_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "global" &&
               entry.at("name").string() == "vftable";
    })) << source_map.stringify();

    const auto edit = service().handle("runtimePatch/editFunction",
                                       object({{"functionId", function_id}, {"implementation", "replacement"}}));
    const auto editable_path = std::filesystem::path{edit.at("sourcePath").string()};
    std::ifstream editable_file{editable_path, std::ios::binary};
    ASSERT_TRUE(editable_file) << editable_path.string();
    const std::string editable_source{std::istreambuf_iterator<char>{editable_file},
                                      std::istreambuf_iterator<char>{}};
    EXPECT_NE(editable_source.find("engine_Entity_Entity_reference((engine::Entity_*)this_,param_1,param_2);"),
              std::string::npos)
        << editable_source;
    EXPECT_NE(editable_source.find("function_reference<void (__thiscall *)"), std::string::npos)
        << editable_source;
    EXPECT_EQ(editable_source.find("engine_Entity_Entity_referenceEntity_reference"), std::string::npos)
        << editable_source;
    EXPECT_NE(editable_source.find("engine_Ped_vftable_reference = recode::patch::data_reference<"),
              std::string::npos)
        << editable_source;
    EXPECT_NE(editable_source.find("engine_Ped_vftable_reference.get())"), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("reinterpret_cast<std::remove_reference_t<decltype(("), std::string::npos)
        << editable_source;
    EXPECT_EQ(editable_source.find("#include \"globals/default.h\""), std::string::npos) << editable_source;
    EXPECT_EQ(editable_source.find(" vftable[2];"), std::string::npos) << editable_source;
    EXPECT_EQ(editable_source.find("extern ::PdbFunctionType_"), std::string::npos) << editable_source;
    std::ifstream editable_header_file{std::filesystem::path{edit.at("headerPath").string()}, std::ios::binary};
    ASSERT_TRUE(editable_header_file);
    const std::string editable_header{std::istreambuf_iterator<char>{editable_header_file},
                                      std::istreambuf_iterator<char>{}};
    EXPECT_NE(editable_header.find("namespace engine {"), std::string::npos) << editable_header;
    EXPECT_NE(editable_header.find("namespace Ped {"), std::string::npos) << editable_header;
}

/// Verifies cross-file MASM calls use the constructor's emitted ABI, including its explicit receiver, rather
/// than assembling a different MSVC symbol from the archived prototype stored on the reference target.
TEST_F(BackendServiceIntegrationTest, MasmCallUsesPublishedConstructorDefinitionIdentity) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const std::array<std::string_view, 2> pdb_targets{"engine::Ped::Ped", "engine::Entity::Entity"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    const auto callee_id = function_id_for_pdb_name(pdb_targets[1]);
    const auto caller_id = function_id_for_pdb_name(pdb_targets[0]);

    // Publish the callee before refreshing the caller so its current generated declaration is available.
    // The two must still occupy distinct objects for a mismatched identity to be observable.
    for (const auto& id : {callee_id, caller_id}) {
        static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", id}})));
        static_cast<void>(wait_for_function_source_files(id));
    }
    const auto read_companion = [&](const std::string& id) {
        const auto tree = wait_for_function_source_files(id);
        std::filesystem::path companion_path;
        std::string file_id;
        for (const auto& file : tree.at("files").array()) {
            if (!source_file_has_member(file, "function", id, "definition"))
                continue;
            companion_path = project_root_ / "recode" / file.at("relativePath").string();
            companion_path.replace_extension(".asm");
            file_id = file.at("fileId").string();
            break;
        }
        if (companion_path.empty())
            throw std::runtime_error("Generated source inventory has no implementation for function " + id);

        // MASM companions have their own durable queue task, independent of the C++ file publication above.
        // Wait for that bounded file task before reading the sidecar so this ABI assertion does not race it.
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
        std::string last_status;
        while (std::chrono::steady_clock::now() < deadline) {
            const auto tasks = service().handle(
                "taskQueue/list", object({{"queue", "masm_companion_generation"},
                                          {"taskKind", "regenerate_masm_companion"}, {"status", "all"},
                                          {"query", file_id}, {"limit", std::int64_t{20}}}));
            const auto task_name = "Regenerate MASM companion: " + file_id;
            const auto task = std::ranges::find_if(tasks.at("tasks").array(), [&](const auto& candidate) {
                return candidate.at("taskName").string() == task_name;
            });
            if (task != tasks.at("tasks").array().end()) {
                last_status = task->stringify();
                const auto status = task->at("status").string();
                if (status == "failed" || status == "cancelled" || status == "superseded")
                    throw std::runtime_error("MASM companion task ended as " + status + ": " + last_status);
                if (status == "pending" || status == "running" || status == "retry_wait") {
                    std::this_thread::sleep_for(std::chrono::milliseconds{25});
                    continue;
                }
            }

            std::error_code file_error;
            if (std::filesystem::is_regular_file(companion_path, file_error)) {
                std::ifstream source{companion_path, std::ios::binary};
                if (source)
                    return std::string{std::istreambuf_iterator<char>{source}, std::istreambuf_iterator<char>{}};
            } else if (file_error && file_error != std::errc::no_such_file_or_directory) {
                throw std::runtime_error("Unable to inspect generated MASM companion " + companion_path.string() +
                                         ": " + file_error.message());
            }
            if (task != tasks.at("tasks").array().end() && task->at("status").string() == "completed")
                throw std::runtime_error("MASM companion task completed without publishing " +
                                         companion_path.string() + ": " + last_status);
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        throw std::runtime_error("Timed out waiting for MASM companion " + companion_path.string() +
                                 (last_status.empty() ? std::string{} : "; task=" + last_status));
    };
    const auto callee = read_companion(callee_id);
    const auto caller = read_companion(caller_id);
    const auto public_position = callee.find("PUBLIC ?Entity@Entity@engine@@");
    ASSERT_NE(public_position, std::string::npos) << callee;
    const auto symbol_start = public_position + std::string_view{"PUBLIC "}.size();
    const auto identity = callee.substr(symbol_start, callee.find('\n', symbol_start) - symbol_start);
    EXPECT_NE(caller.find("EXTERN " + identity + ":PROC\n"), std::string::npos) << caller;
    EXPECT_NE(caller.find("CALL " + identity + '\n'), std::string::npos) << caller;
}

/// Verifies a caller-only source refresh publishes MASM for its newly materialized callees after their C++ linkage
/// metadata is ready. This protects the deferred dependency-refresh path from leaving called functions without ASM.
TEST_F(BackendServiceIntegrationTest, MasmCallRefreshesCalledFunctionCompanions) {
    const auto isolated_root = project_root_ / "masm-called-function-companions";
    ScopedRpcProjectDirectory isolated_project{isolated_root};
    BackendService isolated_service{DebuggerSessionHosting::managed_workers, runtime_rpc_test_sqlite_configuration()};
    const auto created = isolated_service.handle(
        "project/create", object({{"project", object({{"id", "rpc-masm-called-function-companions"},
                                                      {"name", "MASM called-function companions"},
                                                      {"rootPath", isolated_root.string()},
                                                      {"binaryPath", fixture_path_.string()},
                                                      {"architecture", "x86-64"},
                                                      {"compiler", "windows-msvc"},
                                                      {"fixtureProfile", "test-analyzers-integration"},
                                                      {"analysisComplete", false}})}}));
    ASSERT_EQ(created.at("state").string(), "open");

    const auto catalog = isolated_service.handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    for (const auto& analyzer : catalog.array())
        if (analyzer.at("id").string() != "pdb-msdia")
            analyzer_ids.emplace_back(analyzer.at("id").string());
    static_cast<void>(
        start_analysis_when_idle(isolated_service, object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}}})));

    const std::array<std::string_view, 2> names{"mutual_beta", "mutual_alpha"};
    std::string function_rvas;
    for (const auto name : names) {
        if (!function_rvas.empty())
            function_rvas.push_back(';');
        function_rvas += std::format("0x{:X}", fixture_symbols().function_rva(name));
    }
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    static_cast<void>(start_analysis_when_idle(
        isolated_service,
        object({{"analyzerIds", JsonValue{strings({"pdb-universal"})}},
                {"settings", object({{"pdb-universal",
                                      object({{"pdbPath", pdb_path.string()}, {"functionRvas", function_rvas}})}})}})));

    const auto caller_entry = fixture_function_entry("mutual_beta");
    const auto callee_entry = fixture_function_entry("mutual_alpha");
    const auto workspace = isolated_service.handle("workspace/load", object({}));
    const auto function_id_for_entry = [&](std::string_view entry) {
        const auto function = std::ranges::find_if(workspace.at("functions").array(), [&](const auto& candidate) {
            return candidate.at("entry").string() == entry;
        });
        if (function == workspace.at("functions").array().end())
            throw std::runtime_error("Isolated MASM fixture is missing function entry " + std::string{entry});
        return function->at("id").string();
    };
    const auto caller_id = function_id_for_entry(caller_entry);
    const auto callee_id = function_id_for_entry(callee_entry);

    // Deliberately refresh only the caller. Its MASM task must discover and materialize the callee on demand.
    static_cast<void>(isolated_service.handle("source/refreshEntity", object({{"entityId", caller_id}})));
    static_cast<void>(wait_for_function_source_files(isolated_service, caller_id));

    const auto read_companion = [&](const std::string& function_id) {
        const auto tree = wait_for_function_source_files(isolated_service, function_id);
        const auto source_file = std::ranges::find_if(tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "implementation" &&
                   source_file_has_member(file, "function", function_id, "definition");
        });
        if (source_file == tree.at("files").array().end())
            throw std::runtime_error("Generated source inventory has no implementation for function " + function_id);
        const auto layout = isolated_service.handle(
            "source/file/get", object({{"relativePath", source_file->at("relativePath").string()}}));
        auto companion_path = isolated_root / "recode" / source_file->at("relativePath").string();
        companion_path.replace_extension(".asm");
        const auto file_id = layout.at("fileId").string();
        const auto task_name = "Regenerate MASM companion: " + file_id;
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
        std::string last_task;
        while (std::chrono::steady_clock::now() < deadline) {
            const auto tasks =
                isolated_service.handle("taskQueue/list", object({{"queue", "masm_companion_generation"},
                                                                  {"taskKind", "regenerate_masm_companion"},
                                                                  {"status", "all"},
                                                                  {"query", file_id},
                                                                  {"limit", std::int64_t{20}}}));
            const auto task = std::ranges::find_if(tasks.at("tasks").array(), [&](const auto& candidate) {
                return candidate.at("taskName").string() == task_name;
            });
            if (task != tasks.at("tasks").array().end()) {
                last_task = task->stringify();
                const auto status = task->at("status").string();
                if (status == "failed" || status == "cancelled" || status == "superseded")
                    throw std::runtime_error("MASM companion ended as " + status + ": " + last_task);
                if (status == "completed") {
                    std::ifstream input{companion_path, std::ios::binary};
                    if (!input)
                        throw std::runtime_error("MASM companion task completed without publishing " +
                                                 companion_path.string() + ": " + last_task);
                    return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        throw std::runtime_error("Timed out waiting for MASM companion " + companion_path.string() +
                                 (last_task.empty() ? std::string{} : "; task=" + last_task));
    };

    const auto callee_assembly = read_companion(callee_id);
    const auto caller_assembly = read_companion(caller_id);
    // A companion may publish code-start/code-end boundary symbols before the function symbol.
    // The procedure label identifies the function itself without depending on PUBLIC ordering.
    const auto proc_position = callee_assembly.find(" PROC\n");
    ASSERT_NE(proc_position, std::string::npos) << callee_assembly;
    const auto preceding_newline = callee_assembly.rfind('\n', proc_position);
    const auto symbol_start = preceding_newline == std::string::npos ? 0U : preceding_newline + 1U;
    const auto identity = callee_assembly.substr(symbol_start, proc_position - symbol_start);
    EXPECT_NE(caller_assembly.find("EXTERN " + identity + ":PROC\n"), std::string::npos) << caller_assembly;
    EXPECT_NE(caller_assembly.find("CALL " + identity + '\n'), std::string::npos) << caller_assembly;
}

/// Verifies the artifact service leaves a stable stage label when a missing SDK source stops first-use generation.
TEST_F(BackendServiceIntegrationTest, RuntimePatchArtifactFailureReportsSdkValidationStage) {
    const auto isolated_project = project_root_ / "runtime-patch-stage-diagnostic";
    std::error_code filesystem_error;
    std::filesystem::create_directories(isolated_project, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    const RuntimePatchFunctionSource function{
        .function_name = "stage_diagnostic_target",
        .function_stem = "FUN_FFEE0100",
        .canonical_header_relative_path = "functions/FUN_FFEE0100/FUN_FFEE0100.h",
        .canonical_source = "void stage_diagnostic_target() {}\n",
        .entry_address = 0x140001000ULL,
        .preferred_image_base = 0x140000000ULL,
        .module_name = "test.exe",
        .relative_entry = "4096",
        .prototype_fingerprint = "fnv1a64:stage-test",
        .return_type = "void",
    };
    std::string_view failure_stage{"not_started"};
    const auto missing_sdk = isolated_project / "sdk-source-does-not-exist";

    try {
        static_cast<void>(RuntimePatchArtifactService::edit_function(
            function, isolated_project, missing_sdk, RuntimePatchImplementation::replacement, &failure_stage));
        FAIL() << "Expected runtime-patch creation to reject a missing SDK source root";
    } catch (const RpcError& error) {
        EXPECT_EQ(error.code(), -32001);
        EXPECT_NE(std::string_view{error.what()}.find("Patch SDK"), std::string_view::npos) << error.what();
    }

    EXPECT_EQ(failure_stage, "validate_sdk_source");
}

/// Verifies Windows drive-letter casing does not make an in-project editable-source path appear to escape its root.
TEST_F(BackendServiceIntegrationTest, RuntimePatchArtifactAcceptsWindowsDriveLetterCaseDifference) {
#ifdef _WIN32
    auto project_root_text = project_root_.string();
    ASSERT_GT(project_root_text.size(), 2U);
    ASSERT_EQ(project_root_text[1], ':');
    // Force the alternate drive spelling so this case remains meaningful whichever form the fixture starts with.
    const auto drive_letter = project_root_text[0];
    project_root_text[0] = drive_letter >= 'a' && drive_letter <= 'z' ? static_cast<char>(drive_letter - ('a' - 'A'))
                                                                      : static_cast<char>(drive_letter + ('a' - 'A'));
    const auto case_variant_root = std::filesystem::path{project_root_text} / "runtime-patch-drive-case";
    const auto recode_root = case_variant_root / "recode";
    std::error_code filesystem_error;
    std::filesystem::create_directories(recode_root, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    const RuntimePatchFunctionSource function{
        .function_name = "drive_case_target",
        .function_stem = "FUN_FFEE0101",
        .canonical_header_relative_path = "functions/FUN_FFEE0101/FUN_FFEE0101.h",
        .entry_address = 0x140001001ULL,
        .preferred_image_base = 0x140000000ULL,
        .module_name = "test.exe",
        .relative_entry = "4097",
        .prototype_fingerprint = "fnv1a64:drive-case-test",
        .return_type = "void",
    };
    std::string_view stage{"not_started"};

    const auto result =
        RuntimePatchArtifactService::edit_function(function, case_variant_root, {}, std::nullopt, &stage);

    EXPECT_EQ(result.at("status").string(), "implementation-required");
    EXPECT_EQ(stage, "complete");
#else
    GTEST_SKIP() << "Drive-letter path comparison is Windows-specific.";
#endif
}

/// Verifies generated type and function headers share the recode-root include namespace.
TEST_F(BackendServiceIntegrationTest, GeneratedTypeDependenciesUseRootRelativePaths) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "entity pointer function is not projected";
    static_cast<void>(decompiler_get_when_ready(service(), function_id));

    const auto structure = object({
        {"id", "type.rpc.rooted"},
        {"name", "RootedType"},
        {"kind", "struct"},
        {"size", std::int64_t{4}},
        {"alignment", std::int64_t{4}},
        {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.rooted.value"},
                                                      {"name", "value"},
                                                      {"typeId", "type.uint32"},
                                                      {"offset", std::int64_t{0}},
                                                      {"length", std::int64_t{4}},
                                                      {"ordinal", std::int64_t{0}}})}}},
    });
    static_cast<void>(service().handle("type/create", object({{"type", structure}})));
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", "type.rpc.rooted"}, {"role", "declaration"},
                {"relativePath", "types/rpc-rooted.h"}})));
    static_cast<void>(
        service().handle("source/setSymbolType", object({{"symbolId", function->at("id").string() + ".parameter.0"},
                                                         {"targetKind", "parameter"},
                                                         {"ownerTypeId", function->at("id").string()},
                                                         {"newTypeId", "type.rpc.rooted"}})));
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    static_cast<void>(wait_for_function_source_files(function_id));

    // Parameter edits publish their own file pair; the test only needs that target plus canonical type headers.
    const auto source_tree = service().handle("source/tree", object({}));
    const auto type_file = std::ranges::find_if(source_tree.at("files").array(), [](const auto& candidate) {
        return candidate.at("relativePath").string() == "types/rpc-rooted.h";
    });
    const auto function_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "header" && source_file_has_member(candidate, "function", function->at("id").string(), "declaration");
    });
    ASSERT_NE(type_file, source_tree.at("files").array().end()) << "generated custom type header is missing";
    ASSERT_NE(function_header, source_tree.at("files").array().end()) << "generated function header is missing";

    std::ifstream type_input(type_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(type_input) << "Unable to read generated custom type header";
    const std::string type_source((std::istreambuf_iterator<char>(type_input)), std::istreambuf_iterator<char>());
    type_input.close();
    EXPECT_NE(type_source.find("#include \"types/builtins.h\""), std::string::npos) << type_source;

    std::ifstream function_input(function_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(function_input) << "Unable to read generated function header";
    const std::string function_source((std::istreambuf_iterator<char>(function_input)),
                                      std::istreambuf_iterator<char>());
    function_input.close();
    EXPECT_NE(function_source.find("#include \"types/rpc-rooted.h\""), std::string::npos) << function_source;
    EXPECT_EQ(function_source.find("../"), std::string::npos) << function_source;

    JsonValue repeated_tree;
    repeated_tree = service().handle("source/tree", object({}));
    const auto generated_file_paths = [](const JsonValue& tree) {
        std::vector<std::string> paths;
        for (const auto& file : tree.at("files").array())
            paths.push_back(file.at("fileId").string() + ":" + file.at("relativePath").string());
        return paths;
    };
    EXPECT_EQ(generated_file_paths(repeated_tree), generated_file_paths(source_tree));

    const std::filesystem::path cached_type_header{type_file->at("absolutePath").string()};
    ASSERT_TRUE(recode::runtime::rpc::service::source::GeneratedSourceRepository::remove_generated_file(
        cached_type_header));
    static_cast<void>(service().handle("source/tree", object({})));
    EXPECT_TRUE(std::filesystem::is_regular_file(cached_type_header))
        << "A missing generated type header should be restored during tree publication";
}

/// Verifies generated headers map parameter names for rename and type-change actions as well as importing primitive
/// aliases.
TEST_F(BackendServiceIntegrationTest, GeneratedFunctionHeadersImportUsedPrimitiveAliases) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "entity pointer function is not projected";
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    recode::observability::telemetry::SpanCaptureScope captured_parameter_type;
    const auto typed = service().handle("source/setSymbolType", object({{"symbolId", function_id + ".parameter.0"},
                                                                          {"targetKind", "parameter"},
                                                                          {"ownerTypeId", function_id},
                                                                          {"newTypeId", "type.int4"}}));
    EXPECT_EQ(typed.at("entityId").string(), function_id + ".parameter.0");
    EXPECT_EQ(std::ranges::count_if(captured_parameter_type.spans(), [](const auto& span) {
                  return span.name == "source.tree";
              }),
              0U);
    EXPECT_EQ(std::ranges::count_if(captured_parameter_type.spans(), [](const auto& span) {
                  return span.name == "rpc.types.function_mutation_response";
              }),
              1U);
    EXPECT_TRUE(typed.at("changedFiles").array().empty());
    ASSERT_EQ(typed.at("invalidatedFiles").array().size(), 2U) << typed.stringify();
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    static_cast<void>(wait_for_function_source_files(function_id));
    const auto function_source_relative =
        std::ranges::find_if(typed.at("invalidatedFiles").array(), [](const auto& path) {
            return std::filesystem::path(path.string()).extension() == ".cpp";
        });
    ASSERT_NE(function_source_relative, typed.at("invalidatedFiles").array().end());
    auto function_header_path = std::filesystem::path(function_source_relative->string());
    function_header_path.replace_extension(".h");
    const auto function_header_path_absolute = project_root_ / "recode" / function_header_path;
    const auto primitive_header_path = project_root_ / "recode" / "types" / "builtins.h";
    ASSERT_TRUE(std::filesystem::exists(primitive_header_path)) << primitive_header_path;

    std::ifstream file(function_header_path_absolute, std::ios::binary);
    ASSERT_TRUE(file) << "Unable to read generated function header";
    std::string header((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    EXPECT_NE(header.find("#include \"types/builtins.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("int4 param_1"), std::string::npos) << header;

    const auto parameter_name = header.find("param_1");
    ASSERT_NE(parameter_name, std::string::npos) << header;
    const auto parameter_line = static_cast<std::int64_t>(
        std::count(header.begin(), header.begin() + static_cast<std::ptrdiff_t>(parameter_name), '\n'));
    const auto line_start = header.rfind('\n', parameter_name);
    const auto parameter_character =
        static_cast<std::int64_t>(parameter_name - (line_start == std::string::npos ? 0U : line_start + 1U));
    const auto first_symbol_request =
        object({{"documentPath", function_header_path_absolute.string()},
                {"line", parameter_line},
                {"character", parameter_character}});
    auto parameter_symbol = source_resolve_symbol_when_ready(service(), first_symbol_request, function_id);
    ASSERT_FALSE(parameter_symbol.is_null()) << "Header parameter name did not resolve";
    EXPECT_EQ(parameter_symbol.at("entityType").string(), "parameter");
    EXPECT_EQ(parameter_symbol.at("entityId").string(), function_id + ".parameter.0");
    EXPECT_EQ(parameter_symbol.at("name").string(), "param_1");

    const auto renamed = service().handle(
        "source/renameSymbol", object({{"symbolId", parameter_symbol.at("entityId")}, {"newName", "decodedValue"}}));
    EXPECT_EQ(renamed.at("entityId").string(), function_id + ".parameter.0");
    static_cast<void>(wait_for_function_source_files(function_id));

    std::ifstream renamed_file(function_header_path_absolute, std::ios::binary);
    ASSERT_TRUE(renamed_file) << "Unable to read regenerated function header";
    std::string renamed_header((std::istreambuf_iterator<char>(renamed_file)), std::istreambuf_iterator<char>());
    renamed_file.close();
    EXPECT_NE(renamed_header.find("int4 decodedValue"), std::string::npos) << renamed_header;

    const auto renamed_name = renamed_header.find("decodedValue");
    ASSERT_NE(renamed_name, std::string::npos) << renamed_header;
    const auto renamed_line = static_cast<std::int64_t>(
        std::count(renamed_header.begin(), renamed_header.begin() + static_cast<std::ptrdiff_t>(renamed_name), '\n'));
    const auto renamed_line_start = renamed_header.rfind('\n', renamed_name);
    const auto renamed_character = static_cast<std::int64_t>(
        renamed_name - (renamed_line_start == std::string::npos ? 0U : renamed_line_start + 1U));
    const auto renamed_symbol_request =
        object({{"documentPath", function_header_path_absolute.string()},
                {"line", renamed_line},
                {"character", renamed_character}});
    parameter_symbol = source_resolve_symbol_when_ready(service(), renamed_symbol_request, function_id);
    ASSERT_FALSE(parameter_symbol.is_null()) << "Renamed header parameter name did not resolve";
    EXPECT_EQ(parameter_symbol.at("entityId").string(), function_id + ".parameter.0");
    EXPECT_EQ(parameter_symbol.at("name").string(), "decodedValue");

    const auto retyped = service().handle("source/setSymbolType", object({{"symbolId", parameter_symbol.at("entityId")},
                                                                          {"targetKind", "parameter"},
                                                                          {"ownerTypeId", function_id},
                                                                          {"newTypeId", "type.int8"}}));
    EXPECT_EQ(retyped.at("entityId").string(), function_id + ".parameter.0");
    static_cast<void>(wait_for_function_source_files(function_id));

    std::ifstream retyped_file(function_header_path_absolute, std::ios::binary);
    ASSERT_TRUE(retyped_file) << "Unable to read regenerated function header after type change";
    const std::string retyped_header((std::istreambuf_iterator<char>(retyped_file)), std::istreambuf_iterator<char>());
    retyped_file.close();
    EXPECT_NE(retyped_header.find("int8 decodedValue"), std::string::npos) << retyped_header;

    // The RPC suite shares one project across scenarios, so restore its original parameter name and type.
    static_cast<void>(service().handle("source/setSymbolType", object({{"symbolId", function_id + ".parameter.0"},
                                                                       {"targetKind", "parameter"},
                                                                       {"ownerTypeId", function_id},
                                                                       {"newTypeId", "type.int4"}})));
    static_cast<void>(service().handle("source/renameSymbol",
                                       object({{"symbolId", function_id + ".parameter.0"}, {"newName", "param_1"}})));
}

/// Verifies the generated primitive header declares the variadic function type used by preserved indirect calls.
TEST_F(BackendServiceIntegrationTest, GeneratedPrimitiveHeaderDefinesDecompilerCodeFunctionType) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto source_tree = service().handle("source/tree", object({}));
    const auto primitive_header = std::ranges::find_if(source_tree.at("files").array(), [](const auto& candidate) {
        return candidate.at("relativePath").string() == "types/builtins.h";
    });
    ASSERT_NE(primitive_header, source_tree.at("files").array().end()) << "Generated primitive header is missing";

    std::ifstream file{primitive_header->at("absolutePath").string(), std::ios::binary};
    ASSERT_TRUE(file) << "Unable to read generated primitive header";
    const std::string source{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(source.find("using code = ::std::uint64_t(...);"), std::string::npos) << source;
    EXPECT_NE(source.find("using uint8 = ::std::uint64_t;"), std::string::npos) << source;
    EXPECT_NE(source.find("CONCAT44(High high, Low low) noexcept"), std::string::npos) << source;
    EXPECT_EQ(source.find("CONCAT44(::std::uint32_t high"), std::string::npos) << source;
}
} // namespace
} // namespace recode::runtime::rpc::tests
